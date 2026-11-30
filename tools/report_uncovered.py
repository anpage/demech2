#!/usr/bin/env python3
"""Report the original's nonzero data that follows a known global and that nothing covers.

datacmp compares a global only as far as it is declared, so nothing reads the data between its end and
the next known address. This tool takes each `g_...` global with an address, and the original's bytes
from its end to the next known address (annotated or matched), and reports those that aren't all zero,
in two parts split at the first address a relocated field in the original holds:

- tail: from the global's end up to that address. Nothing points to it, so it may be the end of a
  table that is declared too short. It may as well be data nothing uses (the same 0xd0 bytes follow
  g_effectInfo in 1.1, GBL and the early Mercenaries build).
- object: from that address on. Something points to it, so it is most likely data of its own, which nobody has
  annotated. After a target's last global it can be the C runtime's.

It is a report: each entry needs a look, and it never fails. It can't see a missing part that is all
zeros (a table's empty last row) or uninitialized, data before the first known global of a
run, or runs longer than --limit. Alignment padding is zero, so it isn't reported.

    python ../tools/report_uncovered.py --target MW2PREMERCS [--tails]    (from build/)
"""

import argparse
import bisect
import logging
import struct
import sys
from typing import NamedTuple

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


class Gap(NamedTuple):
    kind: str  # tail or object
    start: int
    end: int
    nonzero: int


def split_gap(start: int, data: bytes, pointed_to: list[int]) -> list[Gap]:
    """The nonzero parts of the data between a global's end (start) and the next known address;
    pointed_to: every address a relocated field holds, sorted."""
    end = start + len(data)
    index = bisect.bisect_left(pointed_to, start)
    first = pointed_to[index] if index < len(pointed_to) and pointed_to[index] < end else end
    gaps = []
    for kind, low, high in (("tail", start, first), ("object", first, end)):
        nonzero = sum(byte != 0 for byte in data[low - start : high - start])
        if nonzero:
            gaps.append(Gap(kind, low, high, nonzero))
    return gaps


def relocated_values(image) -> list[int]:
    """Every address a relocated field holds."""
    values = set()
    for addr in image.relocations:
        try:
            data = image.read(addr, 4)
        except Exception:  # pylint: disable=broad-except
            continue
        if data and len(data) == 4:
            values.add(struct.unpack("<I", data)[0])
    return sorted(values)


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--tails", action="store_true", help="Only the data nothing points to")
    parser.add_argument("--limit", type=lambda text: int(text, 0), default=0x4000, help="The longest run (0x4000)")
    argparse_add_project_target_args(parser)
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    try:
        target = argparse_parse_project_target(args=args)
    except RecCmpProjectException as e:
        logger.error(e.args[0])
        return 1

    print(f"Data nothing covers after a known global: {target.target_id}")
    compare = Compare.from_target(target)
    image = compare.orig_bin
    entities = [entity for entity in compare.get_all() if entity.orig_addr is not None]
    known = sorted({entity.orig_addr for entity in entities})
    pointed_to = relocated_values(image)

    counts = {"tail": 0, "object": 0}
    skipped = 0
    for entity in sorted(entities, key=lambda entity: entity.orig_addr):
        name = global_name(entity.get("name"))
        size = entity.size(ImageId.RECOMP) or 0
        if name is None or entity.recomp_addr is None or entity.entity_type == EntityType.FUNCTION or not size:
            continue
        start = entity.orig_addr + size
        index = bisect.bisect_right(known, entity.orig_addr)
        if index == len(known) or known[index] <= start:
            continue
        if known[index] - start > args.limit:
            skipped += 1
            continue
        try:
            data = image.read(start, known[index] - start) or b""
        except Exception:  # pylint: disable=broad-except
            continue  # uninitialized, or the section's end
        for gap in split_gap(start, data, pointed_to):
            if args.tails and gap.kind != "tail":
                continue
            counts[gap.kind] += 1
            print(
                f"{gap.kind}: 0x{gap.start:08x}, {gap.end - gap.start:#x} bytes ({gap.nonzero} nonzero) "
                f"after {name} ({size:#x} bytes)"
            )
    print(f"{counts['tail']} tails, {counts['object']} objects; {skipped} runs longer than {args.limit:#x} left out")
    return 0


if __name__ == "__main__":
    sys.exit(main())
