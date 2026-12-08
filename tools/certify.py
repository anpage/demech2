#!/usr/bin/env python3
"""Certify every annotated function of a target: byte-identical, proven by a witness, or unproven.

A witness record (`tools/witnesses/<TARGET>.txt`, found by `tools/witness.py`) says that a
function compiles to the original's bytes once its locals are renamed (a name several scopes
declare, inside one brace block: `id@12`) and/or N typedefs are
declared ahead of its unit, one of its globals redeclared among them (`early`), and/or M typedefs
declared after one of the unit's own includes (`mid shots.h 12`: padding moves every symbol of the
unit alike, this only the ones after that header): all change only what
the original can't tell us (the locals' names are lost; its headers declared another number of
things, in another order). This script trusts none of that: it
applies each record to a scratch copy of the unit, compiles it with the build's own command
(tools/unitbuild.py), and compares the function with the original (tools/funccmp.py). It knows
nothing about the compilers and searches for nothing.

  exact     the function as the source has it compiles to the original's bytes
  witness   it does once its record is applied
  unproven  neither (the record, if any, is a failure)

A record that no longer gives the original's bytes fails, and so does one whose function is
exact without it. Every function has a cost, summed per target: 0 exact, 1 a witness by padding
alone, 2 one that renames locals, 3 one that redeclares a global early, 4 one that declares symbols
after an include, 1000 unproven.

usage (from the repository root):
  python tools/certify.py --target MW2 [--build build-wine] [--wine PATH] [--json STATES.json]

In two halves, for CI, where the compilers and the originals live in different jobs:
  python tools/certify.py --target MW2 --compile-only --objects DIR    (needs the compilers)
  python tools/certify.py --target MW2 --objects DIR --json STATES.json (needs the original)

The gate (per function): fails when a function exact or witnessed in BASE is neither in CURRENT,
unless the exceptions file has a line `<TARGET> <function> <reason>`:
  python tools/certify.py --gate BASE.json CURRENT.json [--exceptions FILE]
"""

import argparse
import json
import os
import re
import shutil
import sys
from collections import Counter, defaultdict
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from funccmp import Annotations, Comparison, active_lines, read_yaml_paths, source_roots, symbol_name, tree_defines  # noqa: E402
from unitbuild import ROOT, TARGETS, Compiler, Image, Object, Request, Target  # noqa: E402

PAD = "typedef int ZqWitnessPad%d;\n"
MID_PAD = "typedef int ZqWitnessMid%d;\n"
COST = {"exact": 0, "pad": 1, "rename": 2, "early": 3, "mid": 4, "unproven": 1000}
# One global redeclared among the paddings: `extern` and a single declarator of base types, struct
# tags and array bounds, its spaces written `~` in the record. Nothing else gets into the scratch copy.
EARLY = re.compile(r"^(?:(?:unsigned|signed|char|short|int|long|float|double|struct~\w+)~?)+\**~?\w+(?:\[\d*\])*$")


# Symbols declared after one of the unit's own includes: the header's name as the unit's `#include "..."`
# line spells it.
MID = re.compile(r"^[\w./-]+\.h$")


def mid_text(text, header, count):
    """The unit's text with `count` typedefs declared after its first `#include "header"` line."""
    lines = text.split("\n")
    for i, line in enumerate(lines):
        if re.match(r'\s*#\s*include\s+"%s"\s*$' % re.escape(header), line):
            return "\n".join(lines[: i + 1] + [(MID_PAD % k).rstrip("\n") for k in range(count)] + lines[i + 1 :])
    raise SystemExit('no #include "%s" line in the unit' % header)


def pads_text(count, early=()):
    """The text declared ahead of a unit: `count` typedefs, then (a record's `early` elements) each
    global's redeclaration and the typedefs after it."""
    text = "".join(PAD % i for i in range(count))
    for declaration, after in early:
        if not EARLY.match(declaration):
            raise SystemExit("not a redeclaration of one global: %s" % declaration)
        text += "extern %s;\n" % declaration.replace("~", " ") + "".join(PAD % i for i in range(count, count + after))
        count += after
    return text


def read_recipe(words):
    """{pads, early: ((declaration, typedefs after), ...), mid: (header, typedefs) or (), renames} from
    a record's recipe (its words, or the text)."""
    record = {"pads": 0, "early": (), "mid": (), "renames": {}}
    mode = None
    for word in words.split() if isinstance(words, str) else words:
        if word in ("pad", "early", "mid", "rename"):
            mode, declaration = word, None
        elif mode == "pad":
            record["pads"] = int(word)
        elif mode == "early" and declaration is None:
            declaration = word
        elif mode == "early":
            if record["early"]:
                raise SystemExit("a record redeclares one global, not two: %s and %s" % (record["early"][0][0], declaration))
            record["early"] = ((declaration, int(word)),)
        elif mode == "mid" and declaration is None:
            declaration = word
        elif mode == "mid":
            if record["mid"]:
                raise SystemExit("a record declares symbols after one include, not two: %s and %s" % (record["mid"][0], declaration))
            if not MID.match(declaration) or int(word) < 1:
                raise SystemExit("not symbols after an include: mid %s %s" % (declaration, word))
            record["mid"] = (declaration, int(word))
        else:
            old, new = word.split("=")
            record["renames"][old] = new
    return record


def read_records(path):
    """[{address, name, unit, pads, early: ((declaration, typedefs after), ...), mid, renames}] from a witness file."""
    records = []
    if not path.exists():
        return records
    for line in path.read_text().split("\n"):
        if not line.strip() or line.startswith("#"):
            continue
        address, name, unit, *words = line.split()
        records.append(dict(read_recipe(words), address=int(address, 16), name=name, unit=unit))
    return records


TOKEN = re.compile(r"""//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*'|[A-Za-z_$][\w$]*|\d[\w.]*|->|::|\S""", re.S)


def compiled_lines(text, first, last, target, tree=ROOT):
    """Per line of `text` from `first` to `last` (1-based, inclusive), whether `target` compiles it
    (funccmp's active_lines, by the target's edition macros and features), for block_tokens."""
    defines, decided = tree_defines(tree)
    return active_lines(text, defines.get(target, set()), decided)[first - 1 : last]


def block_tokens(body, active=None):
    """The tokens of `body`, each with the stack of the brace blocks it is in: [(match, (K, ...))],
    blocks numbered from 1 in the order they open. A `{` belongs to the block it opens, a `}` to
    the one it closes. With `active` (per line of the body, whether the target compiles it:
    compiled_lines), only the braces of the compiled lines count, so that a block numbers the same
    whatever the branches another edition compiles hold (`MW2_NETWORK_PLANET_RULES`' two `if`s in
    `BwdExecuteStream` moved every 1.1 block after them); a token on another line is in the blocks
    around it."""
    out, stack, count, line, at = [], [], 0, 0, 0
    for m in TOKEN.finditer(body):
        token = m.group(0)
        line += body.count("\n", at, m.start())
        at = m.start()
        counted = active is None or active[line]
        if token == "{" and counted:
            count += 1
            stack.append(count)
        out.append((m, tuple(stack)))
        if token == "}" and counted and stack:
            stack.pop()
    return out


def rename_tokens(body, names, directives=False, active=None):
    """`body` with the identifiers in `names` renamed, members (after `.`, `->` or `::`) left alone,
    and preprocessor lines too unless `directives`. A key `name@K` renames the identifier inside
    the K-th brace block of the body only (block_tokens' numbering, with `active`; the innermost
    such block of a token decides), for a name that several scopes declare."""
    scoped = defaultdict(dict)
    for key, new in names.items():
        if "@" in key:
            old, block = key.split("@")
            scoped[old][int(block)] = new
    out, at, previous = [], 0, ""
    for m, stack in block_tokens(body, active):
        token = m.group(0)
        line_start = body.rfind("\n", 0, m.start()) + 1
        directive = body[line_start : m.start()].lstrip().startswith("#")
        new = next((scoped[token][k] for k in reversed(stack) if k in scoped[token]), names.get(token)) if token in scoped else names.get(token)
        if new is not None and previous not in (".", "->", "::") and (directives or not directive):
            out.append(body[at : m.start()] + new)
            at = m.end()
        if not token.startswith(("//", "/*")):
            previous = token
    out.append(body[at:])
    return "".join(out)


DEFINE = re.compile(r"^[ \t]*#[ \t]*define[ \t]+(\w+)")


def local_macros(lines, first, last):
    """The macros the file defines whose every use lies between two lines (1-based, inclusive):
    [(first line, last line)] of each definition, continuation lines included. A macro written
    to expand a function's own locals (`page.cpp`'s `PAGE_ADD_LINK`) names them in its body, so a
    rename of those locals renames them there too."""
    spans = []
    for i, line in enumerate(lines):
        m = DEFINE.match(line)
        if not m:
            continue
        end = i
        while lines[end].endswith("\\") and end + 1 < len(lines):
            end += 1
        name = re.compile(r"\b%s\b" % re.escape(m.group(1)))
        uses = [j for j, other in enumerate(lines) if (j < i or j > end) and name.search(other)]
        if uses and all(first - 1 <= j < last for j in uses):
            spans.append((i, end))
    return spans


def rename(text, first, last, names, target, tree=ROOT):
    """The text with the identifiers in `names` renamed between two lines (1-based, inclusive),
    members (after `.`, `->` or `::`) and preprocessor lines left alone, and in the bodies of the
    macros only that range uses. A scoped name (`id@12`) counts the blocks `target` compiles
    (compiled_lines). Line count unchanged."""
    lines = text.split("\n")
    for start, end in local_macros(lines, first, last):
        # The macro's name and parameters stay, and so do the locals its parameters shadow.
        original = "\n".join(lines[start : end + 1])
        head = DEFINE.match(original).end()
        params = re.match(r"\(([^)]*)\)", original[head:])
        if params:
            head += params.end()
        shadowed = set(re.findall(r"\w+", params.group(1))) if params else set()
        macro_names = {k: v for k, v in names.items() if k not in shadowed and "@" not in k}
        lines[start : end + 1] = (original[:head] + rename_tokens(original[head:], macro_names, directives=True)).split("\n")
    body = "\n".join(lines[first - 1 : last])
    active = compiled_lines(text, first, last, target, tree) if any("@" in k for k in names) else None
    return "\n".join(lines[: first - 1] + rename_tokens(body, names, active=active).split("\n") + lines[last:])


def unit_annotations(annotations, unit, obj, tree=ROOT):
    """The unit's annotated functions: {COFF symbol: annotation}. A function annotated in one of
    the unit's own files (a C function annotated by name in a header counts as annotated at its
    definition: funccmp's Annotations), or for an assembled unit, by name in a header. So does a
    function defined in no source of the target (an SDK header's __inline helper, which the
    compiler emits out of line: the DisplayDib header's) that is annotated by name in a header the
    unit includes."""
    paths = unit.files(tree).values()
    files = {str(path.resolve()) for path in paths}
    included = None
    found = {}
    overloads = defaultdict(list)
    for symbol in obj.functions:
        overloads[symbol_name(symbol)].append(symbol)
    for symbol in obj.functions:
        name = symbol_name(symbol)
        own = [a for a in annotations.functions.get(name, []) if str(Path(a.filename).resolve()) in files]
        if not own and unit.language == "ASM_MASM":
            own = annotations.by_name.get(name, [])
        elif not own and name not in annotations.functions and name in annotations.by_name:
            if included is None:
                included = {n for path in paths for n in re.findall(r'^\s*#\s*include\s+"([^"]+)"', path.read_text(encoding="utf-8", errors="replace"), re.M)}
            own = [a for a in annotations.by_name[name] if Path(a.filename).name in {Path(n).name for n in included}]
        if len(own) == 1:
            found[symbol] = own[0]
        elif len(own) > 1 and len(own) == len(overloads[name]):
            # Overloads (a class's two constructors): the object has them in the order of their
            # definitions, so they pair with their annotations in source order.
            ordered = sorted(own, key=lambda a: a.line_number)
            found[symbol] = ordered[overloads[name].index(symbol)]
    return found


class Certify:
    def __init__(self, target, build, wine="wine", jobs=4, tree=ROOT):
        self.target_name = target
        self.tree = Path(tree)
        self.annotations = Annotations(target, source_roots(target, self.tree), self.tree)
        self.target = Target(target, build) if build else None
        self.compiler = Compiler(Path(build or ".") / "certify" / target, wine, jobs) if build else None
        self.records = read_records(self.tree / "tools" / "witnesses" / (target + ".txt"))
        self.failures = []

    def compile(self, out, listings=True):
        """Compile every unit (with its /Fa listing, which tools/audit.py reads), and each unit once
        per padding its records use with their renames applied; copy the objects to `out` with a
        manifest."""
        units = [u for u in self.target.units if u.path(self.tree).exists()]
        by_name = {u.name: u for u in units}
        requests = [Request(u, self.tree, "plain", listing=listings and u.language != "ASM_MASM") for u in units]
        groups = defaultdict(list)
        for record in self.records:
            groups[(record["unit"], record["pads"], record["early"], record["mid"])].append(record)
        variants = []
        for (unit_name, pads, early, mid), group in sorted(groups.items()):
            unit = by_name.get(unit_name)
            if unit is None:
                self.failures += ["%s: no such unit (%s)" % (r["name"], unit_name) for r in group]
                continue
            texts = {}
            for record in group:
                found = [a for a in self.annotations.functions.get(record["name"], []) if a.offset == record["address"]]
                if not found:
                    self.failures.append("%s: no annotation at %#x" % (record["name"], record["address"]))
                    continue
                if record["renames"]:
                    path = Path(found[0].filename)
                    text = texts.get(path.name) or path.read_text(encoding="utf-8")
                    texts[path.name] = rename(text, found[0].line_number, found[0].end_line, record["renames"], self.target_name, self.tree)
            if mid:
                # After the renames, which go by the annotations' line numbers.
                texts[unit.name] = mid_text(texts.get(unit.name) or unit.path(self.tree).read_text(encoding="utf-8"), *mid)
            request = Request(unit, self.tree, "pad%d" % pads, texts, prefix=pads_text(pads, early))
            requests.append(request)
            variants.append((unit_name, pads, early, mid, request))
        self.compiler.run(self.target, requests)
        out = Path(out)
        shutil.rmtree(out, ignore_errors=True)
        out.mkdir(parents=True)
        manifest = {"target": self.target_name, "units": {}, "variants": []}
        for k, request in enumerate(requests):
            if request.error:
                self.failures.append("%s: %s" % (request.unit.name, request.error))
                continue
            name = "%d.obj" % k
            shutil.copy(request.obj, out / name)
            if request.tag == "plain":
                entry = {"obj": name, "source": request.unit.source, "language": request.unit.language,
                         "optimized": bool(re.search(r"(?:^|\s)[/-]O[x12]", request.unit.arguments))}
                if request.asm and Path(request.asm).exists():
                    entry["asm"] = "%d.asm" % k
                    shutil.copy(request.asm, out / entry["asm"])
                manifest["units"][request.unit.name] = entry
        for unit_name, pads, early, mid, request in variants:
            if not request.error:
                variant = {"unit": unit_name, "pads": pads, "obj": "%d.obj" % requests.index(request)}
                if early:
                    variant.update(early=early[0][0], after=early[0][1])
                if mid:
                    variant.update(mid=list(mid))
                manifest["variants"].append(variant)
        (out / "manifest.json").write_text(json.dumps(manifest, indent=1) + "\n")
        self.compiler.discard(requests)

    def compare(self, objects, image):
        """Every annotated function's state, from the objects `compile` wrote."""
        objects = Path(objects)
        manifest = json.loads((objects / "manifest.json").read_text())
        units = {u.name: u for u in (self.target.units if self.target else [])}
        variants = {}
        for v in manifest["variants"]:
            early = ((v["early"], v.get("after", 0)),) if v.get("early") else ()
            variants[(v["unit"], v["pads"], early, tuple(v.get("mid", ())))] = Object(objects / v["obj"])
        records = {(r["unit"], r["address"]): r for r in self.records}
        used = set()
        states = []
        for unit_name, entry in sorted(manifest["units"].items()):
            unit = units.get(unit_name) or _Unit(entry)
            obj = Object(objects / entry["obj"])
            for symbol, annotation in unit_annotations(self.annotations, unit, obj, self.tree).items():
                comparison = Comparison(obj.functions[symbol], obj, image, annotation.offset, self.annotations)
                record = records.get((unit_name, annotation.offset))
                state = {"address": "%#010x" % annotation.offset, "name": symbol_name(symbol), "unit": unit_name}
                if comparison.exact:
                    state["state"], kind = "exact", "exact"
                    if record:
                        self.failures.append("%s (%s): exact without its witness: remove the record" % (record["name"], unit_name))
                elif record:
                    used.add((unit_name, annotation.offset))
                    variant = variants.get((unit_name, record["pads"], record["early"], record["mid"]))
                    witnessed = None
                    if variant is not None and symbol in variant.functions:
                        witnessed = Comparison(variant.functions[symbol], variant, image, annotation.offset, self.annotations)
                    if witnessed is not None and witnessed.exact:
                        state["state"], kind = "witness", "mid" if record["mid"] else "early" if record["early"] else "rename" if record["renames"] else "pad"
                        state["recipe"] = recipe(record)
                    else:
                        state["state"], kind = "unproven", "unproven"
                        state["detail"] = comparison.difference or "stack slots"
                        self.failures.append("%s (%s): the witness no longer gives the original's bytes" % (record["name"], unit_name))
                else:
                    state["state"], kind = "unproven", "unproven"
                    state["detail"] = comparison.difference or "stack slots"
                state["cost"] = COST[kind]
                states.append(state)
        for key, record in records.items():
            if key not in used and not any(s["unit"] == key[0] and int(s["address"], 16) == key[1] for s in states):
                self.failures.append("%s (%s): no annotated function at %#x" % (record["name"], key[0], key[1]))
        return sorted(states, key=lambda s: s["address"])


class _Unit:
    """A unit known only from a manifest (comparing without a build tree)."""

    def __init__(self, entry):
        self.source, self.language = entry["source"], entry["language"]
        self.name = self.source.split("/")[-1]

    def files(self, tree):
        found, queue = {}, [Path(tree) / self.source]
        while queue:
            path = queue.pop()
            if path.name in found or not path.exists():
                continue
            found[path.name] = path
            for name in re.findall(r'^\s*#\s*include\s+"([^"]+\.c(?:pp)?)"', path.read_text(encoding="utf-8"), re.M):
                queue.append(path.parent / name)
        return found


def recipe(record):
    parts = []
    if record["pads"]:
        parts.append("pad %d" % record["pads"])
    for declaration, after in record.get("early", ()):
        parts.append("early %s %d" % (declaration, after))
    if record.get("mid"):
        parts.append("mid %s %d" % tuple(record["mid"]))
    if record["renames"]:
        parts.append("rename " + " ".join("%s=%s" % item for item in sorted(record["renames"].items())))
    return " ".join(parts)


def summary(target, states):
    counts = Counter(s["state"] for s in states)
    return {"target": target, "functions": len(states), "exact": counts["exact"], "witness": counts["witness"],
            "unproven": counts["unproven"], "cost": sum(s["cost"] for s in states)}


def gate(base_path, current_path, exceptions_path):
    """The functions proven in BASE that aren't in CURRENT, less the listed exceptions."""
    base, current = json.loads(Path(base_path).read_text()), json.loads(Path(current_path).read_text())
    target = current["summary"]["target"]
    allowed = set()
    if exceptions_path and Path(exceptions_path).exists():
        for line in Path(exceptions_path).read_text().split("\n"):
            m = re.match(r"^\s*(?:[-*]\s*)?(?:Gate exception:\s*)?(\w+)\s+(\S+)\s+\S", line)
            if m and m.group(1) == target:
                allowed.add(m.group(2))
    now = {s["address"]: s for s in current["functions"]}
    lost, excused, gained = [], [], []
    for old in base["functions"]:
        new = now.get(old["address"])
        if old["state"] in ("exact", "witness") and (new is None or new["state"] == "unproven"):
            (excused if old["name"] in allowed else lost).append((old, new))
    was = {s["address"]: s for s in base["functions"]}
    for new in current["functions"]:
        old = was.get(new["address"])
        if new["state"] != "unproven" and (old is None or old["state"] == "unproven"):
            gained.append(new)
    b, c = base["summary"], current["summary"]
    print("%s: %d exact, %d witnessed, %d unproven, cost %d (main: %d exact, %d witnessed, %d unproven, cost %d)"
          % (target, c["exact"], c["witness"], c["unproven"], c["cost"], b["exact"], b["witness"], b["unproven"], b["cost"]))
    for new in gained:
        print("  proven now: %s %s (%s)" % (new["address"], new["name"], new["state"]))
    for old, new in excused:
        print("  no longer proven, listed as an exception: %s %s" % (old["address"], old["name"]))
    for old, new in lost:
        print("  NO LONGER PROVEN: %s %s (was %s)%s" % (old["address"], old["name"], old["state"], ": " + new["detail"] if new else ": gone"))
    return 1 if lost else 0


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--target", choices=sorted(TARGETS))
    parser.add_argument("--build", default="build-wine" if (ROOT / "build-wine").exists() else "build", help="The build tree")
    parser.add_argument("--original", help="The original binary (default: reccmp-user.yml's)")
    parser.add_argument("--wine", default=os.environ.get("WINE", "wine"), help="Wine, off Windows")
    parser.add_argument("--jobs", type=int, default=os.cpu_count() or 4)
    parser.add_argument("--objects", help="Where the compiled objects go (--compile-only) or come from")
    parser.add_argument("--compile-only", action="store_true")
    parser.add_argument("--tree", default=str(ROOT), help="The source tree the annotations and records come from (default: this one)")
    parser.add_argument("--json", help="Write every function's state to this file")
    parser.add_argument("--markdown", help="Write the summary and the unproven functions to this file")
    parser.add_argument("--gate", nargs=2, metavar=("BASE", "CURRENT"), help="Compare two --json files per function")
    parser.add_argument("--exceptions", help="For --gate: lines `<TARGET> <function> <reason>`")
    parser.add_argument("-v", "--verbose", action="store_true", help="List every unproven function")
    args = parser.parse_args()

    if args.gate:
        return gate(args.gate[0], args.gate[1], args.exceptions)
    if not args.target:
        parser.error("--target is required")

    compiling = args.compile_only or not args.objects
    certify = Certify(args.target, ROOT / args.build if compiling else None, args.wine, args.jobs, Path(args.tree).resolve())
    objects = args.objects or (ROOT / args.build / "certify" / (args.target + "-objects"))
    if compiling:
        certify.compile(objects)
        if args.compile_only:
            for failure in certify.failures:
                print(failure)
            print("%s: compiled %d objects into %s" % (args.target, certify.compiler.count, objects))
            return 1 if certify.failures else 0

    original = args.original or read_yaml_paths(args.tree).get(args.target)
    if not original or not Path(original).exists():
        raise SystemExit("no original for %s: pass --original" % args.target)
    states = certify.compare(objects, Image(original))
    total = summary(args.target, states)
    if args.verbose:
        for state in states:
            if state["state"] == "unproven":
                print("%s %-32s %-20s %s" % (state["address"], state["name"], state["unit"], state["detail"]))
    for failure in certify.failures:
        print(failure)
    print("%s: %d functions: %d exact, %d witnessed, %d unproven; cost %d; %d failures"
          % (args.target, total["functions"], total["exact"], total["witness"], total["unproven"], total["cost"], len(certify.failures)))
    if args.json:
        Path(args.json).write_text(json.dumps({"summary": total, "functions": states}, indent=1) + "\n")
    if args.markdown:
        Path(args.markdown).write_text(markdown(total, states, certify.failures))
    return 1 if certify.failures else 0


def markdown(total, states, failures):
    """The summary and every function that isn't exact, as a Markdown table."""
    lines = ["# %s: %d functions" % (total["target"], total["functions"]), "",
             "| State | Functions |", "|---|---|",
             "| byte-identical | %d |" % total["exact"],
             "| proven by a witness (`tools/witnesses/%s.txt`) | %d |" % (total["target"], total["witness"]),
             "| unproven | %d |" % total["unproven"], "",
             "Cost: %d (0 byte-identical, 1 a witness by padding, 2 one that renames locals, 3 one that redeclares a global early, 1000 unproven)." % total["cost"], ""]
    if failures:
        lines += ["## Record failures", ""] + ["- " + f for f in failures] + [""]
    lines += ["## Not byte-identical", "", "| Address | Function | Unit | State | Recipe or first difference |", "|---|---|---|---|---|"]
    for s in states:
        if s["state"] != "exact":
            what = s.get("recipe") or s.get("detail", "")
            lines.append("| %s | `%s` | %s | %s | %s |" % (s["address"], s["name"], s["unit"], s["state"], what.replace("|", "\\|")))
    return "\n".join(lines) + "\n"


if __name__ == "__main__":
    sys.exit(main())
