#!/usr/bin/env python3
"""Check the value of every annotated global, without its type.

datacmp compares a global member by member, with its type from the PDB. Where reccmp has no type or
can't resolve it, datacmp compares the raw bytes, and then a difference is only a warning (WARN),
never an issue: a pointer's bytes always differ between two builds. Most of the Matrox edition's 64
warnings were pointers, and five were real: its map layouts held indices where the original has
functions, which the code calls.

This tool needs no types. A field is a pointer where the image has a relocation, in either build, and
everything else must be the same byte for byte. A pointer must be one in both builds, and point to
the same thing:

- what it points to in the build (or into) has an address in the original: the original's pointer
  must be that address, at the same offset;
- a string literal, or a global without an address that holds text: the text must be the same.
  Empty text counts for a literal only, as any zeros would do otherwise;
- anything else can't be checked. Those pointers are counted in the summary (and listed with -v), and
  don't fail. tools/check_addresses.py lists the globals without an address.

Only `g_...` globals with an address are checked, as far as the build declares them: see
tools/check_counts.py for tables declared too short. Uninitialized data reads as zeros, so a
global that is initialized in one build alone is the same when it holds zeros (datacmp reports that).

Functions are matched by their line numbers, so the build must be of the sources as they are:
otherwise pointers to functions differ or can't be checked.

    python ../tools/check_data.py --target MW2MATROX [-v]    (from build/)
"""

import argparse
import bisect
import logging
import sys
from typing import Callable, NamedTuple

from reccmp.compare import Compare
from reccmp.project.detect import (
    RecCmpProjectException,
    argparse_add_project_target_args,
    argparse_parse_project_target,
)
from reccmp.types import EntityType, ImageId

from check_addresses import global_name

# Ignore all compare-db messages.
logging.getLogger("reccmp.compare").addHandler(logging.NullHandler())

logger = logging.getLogger()

SAME, DIFFERENT, UNKNOWN = "same", "different", "unknown"
MAX_TEXT = 0x400


class Symbol(NamedTuple):
    """Something of the build's, and its address in the original, if it has one."""

    name: str
    recomp: int
    orig: int | None
    size: int
    is_string: bool


class Result(NamedTuple):
    differences: list[str]
    unknown: list[str]
    pointers: int


def text_at(read: Callable[[int, int], bytes | None], addr: int) -> bytes | None:
    """The NUL-terminated printable text at addr (it may be empty), or None."""
    text = bytearray()
    while len(text) < MAX_TEXT:
        char = read(addr + len(text), 1)
        if not char:
            return None
        if char == b"\0":
            return bytes(text)
        if not (0x20 <= char[0] < 0x7F or char in b"\t\n\r"):
            return None
        text += char
    return None


class Targets:
    """What the build's pointers point to."""

    def __init__(self, symbols: list[Symbol], read_recomp, read_orig):
        # At one address, the symbol with an address in the original comes last, and is found first.
        self.symbols = sorted(symbols, key=lambda symbol: (symbol.recomp, symbol.orig is not None))
        self.starts = [symbol.recomp for symbol in self.symbols]
        self.read_recomp = read_recomp
        self.read_orig = read_orig

    def find(self, addr: int) -> Symbol | None:
        """The symbol that addr is the start of, or points into."""
        index = bisect.bisect_right(self.starts, addr) - 1
        if index < 0:
            return None
        symbol = self.symbols[index]
        return symbol if addr == symbol.recomp or addr < symbol.recomp + symbol.size else None

    def compare(self, recomp: int, orig: int) -> str:
        symbol = self.find(recomp)
        if symbol is not None and symbol.orig is not None:
            if symbol.orig + recomp - symbol.recomp == orig:
                return SAME
            if not symbol.is_string:
                return DIFFERENT
            # Identical literals are paired in address order, so another copy of the text is as good.
        text = text_at(self.read_recomp, recomp)
        if text is None or (not text and not (symbol is not None and symbol.is_string)):
            return UNKNOWN
        return SAME if text_at(self.read_orig, orig) == text else DIFFERENT


def compare_data(
    recomp: bytes, orig: bytes, recomp_pointers: set[int], orig_pointers: set[int], same: Callable[[int, int], str]
) -> Result:
    """Two builds' bytes of a global; *_pointers: the offsets of the relocated fields in each."""
    differences: list[str] = []
    unknown: list[str] = []
    pointers = 0
    offset = 0
    while offset < len(recomp):
        ours, theirs = offset in recomp_pointers, offset in orig_pointers
        if not ours and not theirs:
            if recomp[offset] != orig[offset]:
                differences.append(f"+{offset:#x}: {recomp[offset]:#04x}, the original's {orig[offset]:#04x}")
            offset += 1
            continue
        pointers += 1
        if offset + 4 > len(recomp):
            differences.append(f"+{offset:#x}: a pointer goes past the end")
            break
        a = int.from_bytes(recomp[offset : offset + 4], "little")
        b = int.from_bytes(orig[offset : offset + 4], "little")
        if not ours:
            differences.append(f"+{offset:#x}: {a:#x}, the original's is a pointer to 0x{b:08x}")
        elif not theirs:
            differences.append(f"+{offset:#x}: a pointer to 0x{a:08x}, the original's is {b:#x}")
        else:
            state = same(a, b)
            message = f"+{offset:#x}: a pointer to 0x{a:08x}, the original's to 0x{b:08x}"
            if state == DIFFERENT:
                differences.append(message)
            elif state == UNKNOWN:
                unknown.append(message)
        offset += 4
    return Result(differences, unknown, pointers)


def offsets_in(relocations: list[int], start: int, size: int) -> set[int]:
    first = bisect.bisect_left(relocations, start)
    last = bisect.bisect_left(relocations, start + size)
    return {addr - start for addr in relocations[first:last]}


def reader(image) -> Callable[[int, int], bytes | None]:
    def read(addr: int, size: int) -> bytes | None:
        try:
            data = image.read(addr, size)
        except Exception:  # pylint: disable=broad-except
            return None  # not an address of the image
        return data if data is not None and len(data) == size else None

    return read


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("-v", "--verbose", action="store_true", help="List the pointers that can't be checked")
    argparse_add_project_target_args(parser)
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    try:
        target = argparse_parse_project_target(args=args)
    except RecCmpProjectException as e:
        logger.error(e.args[0])
        return 1

    print(f"Checking the globals' values without their types: {target.target_id}")
    compare = Compare.from_target(target)
    read_recomp, read_orig = reader(compare.recomp_bin), reader(compare.orig_bin)
    recomp_relocations = sorted(compare.recomp_bin.relocations)
    orig_relocations = sorted(compare.orig_bin.relocations)

    entities = [entity for entity in compare.get_all() if entity.recomp_addr is not None]
    targets = Targets(
        [
            Symbol(
                entity.best_name() or "?",
                entity.recomp_addr,
                entity.orig_addr,
                entity.size(ImageId.RECOMP) or 0,
                entity.entity_type == EntityType.STRING,
            )
            for entity in entities
        ],
        read_recomp,
        read_orig,
    )

    checked = pointers = different = unknown = 0
    for entity in sorted(entities, key=lambda entity: entity.orig_addr or 0):
        name = global_name(entity.get("name"))
        size = entity.size(ImageId.RECOMP) or 0
        if name is None or entity.orig_addr is None or entity.entity_type == EntityType.FUNCTION or not size:
            continue
        checked += 1
        ours, theirs = read_recomp(entity.recomp_addr, size), read_orig(entity.orig_addr, size)
        if ours is None or theirs is None:
            different += 1
            print(f"error: 0x{entity.orig_addr:08x} {name}: its {size:#x} bytes can't be read in both images")
            continue
        result = compare_data(
            ours,
            theirs,
            offsets_in(recomp_relocations, entity.recomp_addr, size),
            offsets_in(orig_relocations, entity.orig_addr, size),
            targets.compare,
        )
        pointers += result.pointers
        unknown += len(result.unknown)
        if result.differences:
            different += 1
            more = f" (and {len(result.differences) - 4} more)" if len(result.differences) > 4 else ""
            print(f"error: 0x{entity.orig_addr:08x} {name}: {'; '.join(result.differences[:4])}{more}")
        if args.verbose:
            for message in result.unknown:
                print(f"unchecked: 0x{entity.orig_addr:08x} {name}: {message}")

    print(
        f"{checked} globals and {pointers} pointers checked; {different} globals differ, "
        f"{unknown} pointers can't be checked"
    )
    return 1 if different else 0


if __name__ == "__main__":
    sys.exit(main())
