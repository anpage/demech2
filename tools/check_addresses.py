#!/usr/bin/env python3
"""Check that every global the build defines has an address in the original.

datacmp compares the globals annotated for the target and says nothing of the others, and certify
compares code: a global without a `// GLOBAL:` marker for the target can hold any value (three of
the early Mercenaries build's menu settings had Ghost Bear's Legacy's key numbers while every
function was proven). This tool lists the rebuilt globals that no annotation matches.

A global is the game's when its name is (`g_...`, which tools/ncc enforces), not by its object: the
linker map has no static symbols, gives C's tentative definitions to `<common>`, and doesn't exist for
MECH2. So Miles Design VFX's labels and the C runtime's data are left out. A global the build
doesn't keep in its debug information can't be seen.

Known findings are listed in tools/check_addresses_expected.txt (<target> <global>  # reason), where
the reason says why the global has no address, or is "not yet checked". The check fails on a global
that isn't listed, and on a listed one that has an address now or is gone. A second global of
the same name (a static) is `name#2`, in the build's address order.

    python ../tools/check_addresses.py --target MW2MATROX [--write] [-v]    (from build/)
    python tools/check_addresses.py --ratchet BASE_EXPECTED [--expected FILE]

--write rewrites the target's lines: new findings as "not yet checked", the others' reasons kept.
--ratchet needs no build: it fails when a target has more globals "not yet checked" than in BASE_EXPECTED,
the base branch's list, unless the base lists nothing under any reason for the target and it isn't
in the base's `# targets:` line (a new target). A renamed global keeps the count.
"""

import argparse
import logging
import re
import sys
from collections import Counter
from pathlib import Path

from reccmp.compare import Compare
from reccmp.project.detect import (
    RecCmpProjectException,
    argparse_add_project_target_args,
    argparse_parse_project_target,
)
from reccmp.types import EntityType, ImageId

# Ignore all compare-db messages.
logging.getLogger("reccmp.compare").addHandler(logging.NullHandler())

logger = logging.getLogger()

DEFAULT_EXPECTED = Path(__file__).with_name("check_addresses_expected.txt")
UNCHECKED = "not yet checked"
TARGETS_LINE = "# targets:"

# util/decomp.cpp's, which keeps the linker from folding functions: the project's own.
PROJECT_GLOBALS = {"g_foldingDummyVariable"}

# g_name, _g_name (a C public symbol), Class::g_name, ?g_name@@3HA (a C++ public symbol)
_name_regex = re.compile(r"^[?_]*((?:\w+::)*g_\w+)")


def global_name(name: str | None) -> str | None:
    """The game global a symbol's name stands for, or None."""
    match = _name_regex.match(name or "")
    if match is None or match.group(1) in PROJECT_GLOBALS:
        return None
    return match.group(1)


def number_names(names: list[str]) -> list[str]:
    """Each name, its repeats told apart: g_x, g_x#2, ..."""
    seen: Counter[str] = Counter()
    keys = []
    for name in names:
        seen[name] += 1
        keys.append(name if seen[name] == 1 else f"{name}#{seen[name]}")
    return keys


def parse_line(line: str) -> tuple[str, str, str] | None:
    """A list line's target, global and reason; None for a comment or a blank line."""
    entry, separator, reason = line.partition("  # ")
    fields = entry.split()
    if not fields or line.startswith("#"):
        return None
    if len(fields) != 2 or not separator or not reason.strip():
        raise ValueError(f"not `<target> <global>  # reason`: {line.rstrip()}")
    return fields[0], fields[1], reason.strip()


def load_expected(text: str) -> dict[str, dict[str, str]]:
    """Each target's known globals and their reasons."""
    expected: dict[str, dict[str, str]] = {}
    for line in text.splitlines():
        if (entry := parse_line(line)) is not None:
            target, name, reason = entry
            if name in expected.setdefault(target, {}):
                raise ValueError(f"listed twice: {target} {name}")
            expected[target][name] = reason
    return expected


def load_targets(text: str) -> set[str]:
    """The targets the list covers, those without findings included."""
    for line in text.splitlines():
        if line.startswith(TARGETS_LINE):
            return set(line[len(TARGETS_LINE) :].split())
    return set()


def rewrite(text: str, target: str, names: list[str]) -> str:
    """The list with target's lines for names, in their order, reasons kept; the rest as it is."""
    reasons = load_expected(text).get(target, {})
    lines = text.splitlines()
    ours = [i for i, line in enumerate(lines) if (entry := parse_line(line)) is not None and entry[0] == target]
    place = ours[0] if ours else len(lines)
    new = [f"{target} {name}  # {reasons.get(name, UNCHECKED)}" for name in names]
    kept = [line for i, line in enumerate(lines) if i not in set(ours)]
    kept[place:place] = new
    covered = load_targets(text)
    if target not in covered:
        for i, line in enumerate(kept):
            if line.startswith(TARGETS_LINE):
                kept[i] = f"{line} {target}"
                break
        else:
            kept.insert(0, f"{TARGETS_LINE} {target}")
    return "\n".join(kept) + "\n"


def compare_lists(expected: dict[str, str], found: list[str]) -> tuple[list[str], list[str]]:
    """The globals found that aren't listed, and those listed that weren't found."""
    present = set(found)
    return [name for name in found if name not in expected], sorted(name for name in expected if name not in present)


def ratchet(base: str, current: str) -> list[str]:
    """What's wrong with the current list against the base branch's: a count that grew."""
    before, after = load_expected(base), load_expected(current)
    covered = load_targets(base) | set(before)
    problems = []
    for target, names in sorted(after.items()):
        if target not in covered:
            continue
        was = sum(reason == UNCHECKED for reason in before.get(target, {}).values())
        now = sum(reason == UNCHECKED for reason in names.values())
        if now > was:
            problems.append(f"{target}: {now} globals {UNCHECKED}, {was} in the base branch")
    return problems


def find_globals(compare: Compare) -> list[tuple[str, int, int, bool]]:
    """The build's game globals without an address in the original, in address order: key, address,
    size, and whether they hold anything but zeros."""
    found = []
    for entity in compare.get_all():
        if entity.recomp_addr is None or entity.orig_addr is not None or entity.entity_type == EntityType.FUNCTION:
            continue
        # The name, not best_name(): that numbers repeated names in reccmp's order.
        name = global_name(entity.get("name"))
        if name is not None:
            found.append((entity.recomp_addr, name, entity.size(ImageId.RECOMP) or 0))
    found.sort()
    keys = number_names([name for _, name, _ in found])
    result = []
    for key, (addr, _, size) in zip(keys, found):
        result.append((key, addr, size, has_value(compare.recomp_bin, addr, size)))
    return result


def has_value(image, addr: int, size: int) -> bool:
    try:
        return any(image.read(addr, max(size, 1)) or b"")
    except Exception:  # pylint: disable=broad-except
        return False  # uninitialized: no bytes in the file


def parse_args(argv: list[str]) -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--expected", type=Path, default=DEFAULT_EXPECTED, help="The known findings")
    if any(arg.split("=")[0] == "--ratchet" for arg in argv):
        parser.add_argument("--ratchet", type=Path, required=True, help="The base branch's known findings")
        return parser.parse_args(argv)
    argparse_add_project_target_args(parser)
    parser.add_argument("--write", action="store_true", help="Rewrite the target's known findings")
    parser.add_argument("-v", "--verbose", action="store_true", help="Also list the known findings")
    args = parser.parse_args(argv)
    args.ratchet = None
    return args


def main() -> int:
    args = parse_args(sys.argv[1:])
    text = args.expected.read_text(encoding="utf-8") if args.expected.exists() else ""

    if args.ratchet is not None:
        problems = ratchet(args.ratchet.read_text(encoding="utf-8"), text)
        for problem in problems:
            print(f"error: {problem}: annotate the new ones, or give the reason they have no address")
        print(f"{len(problems)} targets with more globals {UNCHECKED}")
        return 1 if problems else 0

    try:
        target = argparse_parse_project_target(args=args)
    except RecCmpProjectException as e:
        logger.error(e.args[0])
        return 1

    print(f"Checking that every global has an address: {target.target_id}")
    found = find_globals(Compare.from_target(target))
    names = [key for key, _, _, _ in found]
    if args.write:
        text = rewrite(text, target.target_id, names)
        args.expected.write_text(text, encoding="utf-8", newline="\n")

    expected = load_expected(text).get(target.target_id, {})
    unexpected, stale = compare_lists(expected, names)
    for key, addr, size, value in found:
        if key not in expected:
            kind = "with a value" if value else "zero or uninitialized"
            print(f"error: {key} (build 0x{addr:08x}, {size:#x} bytes, {kind}) has no address in the original")
        elif args.verbose:
            print(f"known: {key}: {expected[key]}")
    for key in stale:
        print(f"error: {key} is listed in {args.expected.name} but has an address now or is gone; remove it")

    unchecked = sum(expected.get(key) == UNCHECKED for key in names)
    print(
        f"{len(found)} globals without an address ({sum(value for *_, value in found)} with a value), "
        f"{unchecked} {UNCHECKED}; {len(unexpected)} not listed, {len(stale)} stale entries"
    )
    return 1 if unexpected or stale else 0


if __name__ == "__main__":
    sys.exit(main())
