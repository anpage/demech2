#!/usr/bin/env python3
"""Whether one symbol count per unit satisfies every function's witness.

A witness record is found and checked on its own: `pad 4` for one function and `pad 11` for the
next say that each compiles to the original's bytes with that many symbols declared ahead of the
unit, not that the unit ever had one count that gives both. The original was compiled once, with
one set of declarations, so its functions' paddings must agree, up to the declarations that sat
between two functions. Where they don't, a witness hides a real difference (a struct member taken
for a scalar, a type, a declaration the source lacks or has too many of).

For every unit of the target, this compiles the unit at each padding 0..16 (operand order has
period 17) and takes each annotated function's state there: byte-identical (`=`), identical once
its locals are renamed (`s`: only slots differ, and they give an allocation order), or neither
(`.`). Then, per unit:

  consistent   one padding suits every function that any padding suits
  runs N       no padding suits all of them: their fewest runs, in address order, that each have
               a padding of their own (N - 1 places where a declaration is missing or extra, at
               least)
  never        the functions no padding alone suits (unproven ones, and those whose record
               redeclares a global early or reorders nothing a padding reaches)

Optimized units are compared by padding alone (no renaming), as tools/witness.py searches them.
A measurement, not a check: nothing here fails a build.

usage (from the repository root):
  python tools/consistency.py --target MW2 [--unit ai.c ...] [--json FILE] [--wine <wine>] [-v]
"""

import argparse
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from certify import pads_text, read_records  # noqa: E402
from funccmp import symbol_name  # noqa: E402
from unitbuild import ROOT, Request  # noqa: E402
from witness import Search, optimized, slot_plan  # noqa: E402

PADS = 17


def states(search, unit):
    """{function: (address, [its state at each padding])} of one unit."""
    requests = [Request(unit, ROOT, "c%d" % q, prefix=pads_text(q, ()), listing=True) for q in range(PADS)]
    search.compiler.run(search.target, requests)
    out = {}
    for q, request in enumerate(requests):
        compared = search.compare(request)
        if isinstance(compared, str):
            continue
        for symbol, (comparison, local_list, annotation) in compared.items():
            name = symbol_name(symbol)
            if comparison.exact:
                state = "="
            elif comparison.slots_only and not optimized(unit) and slot_plan(local_list, comparison.slots)[0]:
                state = "s"
            else:
                state = "."
            out.setdefault(name, (annotation.offset, ["."] * PADS))[1][q] = state
    search.compiler.discard(requests)
    return out


def runs(functions):
    """The fewest runs of the functions, in address order, that each share a padding: [(first
    function, last function, the paddings they share)]."""
    out, shared, first, last = [], None, None, None
    for name, (_, row) in sorted(functions.items(), key=lambda item: item[1][0]):
        fits = {q for q, state in enumerate(row) if state != "."}
        if shared is None or not shared & fits:
            if shared is not None:
                out.append((first, last, sorted(shared)))
            shared, first = fits, name
        else:
            shared &= fits
        last = name
    if shared is not None:
        out.append((first, last, sorted(shared)))
    return out


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--target", required=True)
    parser.add_argument("--build", default="build-wine")
    parser.add_argument("--unit", nargs="*", default=[])
    parser.add_argument("--wine", default="wine")
    parser.add_argument("--jobs", type=int, default=8)
    parser.add_argument("--json")
    parser.add_argument("-v", "--verbose", action="store_true", help="Each function's states, for the units that aren't consistent")
    args = parser.parse_args()
    ns = argparse.Namespace(target=args.target, build=args.build, original=None, wine=args.wine, unit=args.unit or None,
                            function=None, pads=0, jobs=args.jobs, write=False, json=None, verbose=False)
    search = Search(ns, args.target)
    records = {(r["unit"], r["name"]): r for r in read_records(ROOT / "tools" / "witnesses" / (args.target + ".txt"))}
    report, totals = [], {"units": 0, "consistent": 0, "inconsistent": 0, "never": 0, "functions": 0}
    for unit in search.units:
        if args.unit and unit.name not in args.unit:
            continue
        if unit.language == "ASM_MASM" or not unit.path(ROOT).exists():
            continue
        functions = states(search, unit)
        if not functions:
            continue
        never = sorted(name for name, (_, row) in functions.items() if set(row) == {"."})
        fitting = {name: value for name, value in functions.items() if name not in never}
        found = runs(fitting)
        totals["units"] += 1
        totals["functions"] += len(functions)
        totals["never"] += len(never)
        totals["consistent" if len(found) <= 1 else "inconsistent"] += 1
        entry = {"unit": unit.name, "functions": len(functions), "runs": [{"first": a, "last": b, "pads": pads} for a, b, pads in found],
                 "never": [{"name": name, "early": bool(records.get((unit.name, name), {}).get("early"))} for name in never],
                 "states": {name: "".join(row) for name, (_, row) in functions.items()}}
        report.append(entry)
        if len(found) > 1 or never:
            line = "%-22s %3d functions" % (unit.name, len(functions))
            if len(found) > 1:
                line += "  runs %d: %s" % (len(found), "; ".join("%s..%s at %s" % (a, b, ",".join(map(str, pads))) if a != b else "%s at %s" % (a, ",".join(map(str, pads))) for a, b, pads in found))
            if never:
                line += "  never: " + ", ".join(e["name"] + (" (early)" if e["early"] else "") for e in entry["never"])
            print(line, flush=True)
            if args.verbose and len(found) > 1:
                for name, (address, row) in sorted(fitting.items(), key=lambda item: item[1][0]):
                    print("    %#x %-36s %s" % (address, name, "".join(row)))
    print("%s: %d units: %d consistent, %d not; %d functions, %d that no padding alone suits" % (
        args.target, totals["units"], totals["consistent"], totals["inconsistent"], totals["functions"], totals["never"]))
    if args.json:
        Path(args.json).write_text(json.dumps({"target": args.target, "summary": totals, "units": report}, indent=1) + "\n")


if __name__ == "__main__":
    main()
