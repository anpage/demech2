#!/usr/bin/env python3
"""Check that no table is shorter than the count stored with its address.

datacmp compares a global only as far as it is declared, so a table declared too short passes
although code that takes its length from elsewhere reads past its end: the early Mercenaries build's
maneuver tables have 14 entries, as g_maneuverTables says of those in use, and were declared with 13.

The tool walks the build's initialized `g_...` globals with their types from the PDB, and takes every
structure in them that has a count (a member named m_count, m_num, or m_...Count..., m_...Num...) above zero and
a pointer into another such global. tools/check_counts_pairs.txt says for each such pair of members, by
structure, whether the count is that table's length:

    <structure> <count> <pointer> counts[:<first>]|unrelated  # why

For a `counts` pair, the table must have at least that many elements from where the pointer points;
with `:<first>`, from the element that the structure's member <first> gives (LancemateVoice's kills). A
pair that isn't in the file fails the check too, so that a new structure is decided rather than skipped.

It can't see counts named otherwise or kept apart from the pointer, tables filled in at run time,
or a pointer to anything but a `g_...` global (a string, a static under another name). Nor what has no type:
reccmp can't resolve some of the types in the Matrox edition's LINK 3.00 PDB. Those globals and members are
counted in the summary, not failed.

    python ../tools/check_counts.py --target MW2PREMERCS [-v]    (from build/)
"""

import argparse
import bisect
import logging
import re
import sys
from pathlib import Path
from typing import NamedTuple

from reccmp.compare import Compare
from reccmp.cvdump.types import CvdumpIntegrityError, CvdumpKeyError
from reccmp.project.detect import (
    RecCmpProjectException,
    argparse_add_project_target_args,
    argparse_parse_project_target,
)

from check_addresses import global_name

# Ignore all compare-db messages.
logging.getLogger("reccmp.compare").addHandler(logging.NullHandler())

logger = logging.getLogger()

DEFAULT_PAIRS = Path(__file__).with_name("check_counts_pairs.txt")
UNRESOLVED = (CvdumpIntegrityError, CvdumpKeyError)

_kind_regex = re.compile(r"^(?:unrelated|counts(?::(m_\w+))?)$")
_count_regex = re.compile(r"^m_(?:count|num|\w*(?:Count|Num))(?![a-z])")

Pair = tuple[str, str, str]


class Member(NamedTuple):
    name: str
    offset: int
    size: int
    is_pointer: bool


class Record(NamedTuple):
    """A structure inside a global: its type's name, where it is, and its scalar members."""

    type_name: str
    path: str
    offset: int
    members: list[Member]


class Table(NamedTuple):
    """A global a pointer can point into."""

    name: str
    addr: int
    size: int
    length: int
    element: int


def is_count(name: str) -> bool:
    return _count_regex.match(name) is not None


def load_pairs(text: str) -> dict[Pair, str]:
    """Each pair of members (structure, count, pointer) and its kind."""
    pairs: dict[Pair, str] = {}
    for line in text.splitlines():
        entry = line.partition("#")[0].split()
        if not entry:
            continue
        if len(entry) != 4 or _kind_regex.match(entry[3]) is None:
            raise ValueError(f"not `<structure> <count> <pointer> counts[:<first>]|unrelated`: {line}")
        pair = (entry[0], entry[1], entry[2])
        if pair in pairs:
            raise ValueError(f"listed twice: {' '.join(pair)}")
        pairs[pair] = entry[3]
    return pairs


class Tables:
    """The globals by address."""

    def __init__(self, tables: list[Table]):
        self.tables = sorted(tables, key=lambda table: table.addr)
        self.starts = [table.addr for table in self.tables]

    def at(self, addr: int) -> tuple[Table, int] | None:
        """The global addr points into, and its whole elements from there on."""
        index = bisect.bisect_right(self.starts, addr) - 1
        if index < 0:
            return None
        table = self.tables[index]
        offset = addr - table.addr
        if offset >= table.size:
            return None
        return table, table.length - -(-offset // table.element)


def walk(types, key, unresolved: list[str], path: str = "", offset: int = 0):
    """The structures in an object of the type key, those in arrays and other structures included.
    What has a type reccmp can't resolve is added to unresolved."""
    try:
        info = types.get(key)
    except UNRESOLVED:
        unresolved.append(path)
        return
    if info.is_array():
        element = info.array_element_size or 0
        for index in range(info.array_length or 0):
            yield from walk(types, info.array_type, unresolved, f"{path}[{index}]", offset + index * element)
    elif info.is_struct():
        members = []
        for item in info.members:
            try:
                member = types.get(item.type)
                pointer = member.is_scalar() and is_pointer(types, item.type)
            except UNRESOLVED:
                unresolved.append(f"{path}.{item.name}")
                continue
            if member.is_scalar():
                members.append(Member(item.name, item.offset, member.size or 0, pointer))
            else:
                yield from walk(types, item.type, unresolved, f"{path}.{item.name}", offset + item.offset)
        yield Record(info.name or "?", path, offset, members)


def is_pointer(types, key) -> bool:
    scalars = types.get_scalars(key)
    return len(scalars) == 1 and scalars[0].is_pointer


def check_record(
    name: str, addr: int, record: Record, read, tables: Tables, pairs: dict[Pair, str]
) -> tuple[list[str], list[Pair], int]:
    """A structure's findings, its pairs that aren't in the file, and how many tables were measured."""
    findings: list[str] = []
    unknown: list[Pair] = []
    measured = 0
    base = addr + record.offset
    by_name = {member.name: member for member in record.members}

    def value_of(member: Member) -> int:
        data = read(base + member.offset, member.size)
        return int.from_bytes(data, "little", signed=True) if data else 0

    for count in record.members:
        if not is_count(count.name) or count.is_pointer:
            continue
        value = value_of(count)
        if value <= 0:
            continue
        for pointer in record.members:
            if not pointer.is_pointer:
                continue
            data = read(base + pointer.offset, 4)
            found = tables.at(int.from_bytes(data, "little")) if data else None
            if found is None:
                continue
            pair = (record.type_name, count.name, pointer.name)
            kind = pairs.get(pair)
            if kind is None:
                unknown.append(pair)
            elif kind != "unrelated":
                table, room = found
                first_name = _kind_regex.match(kind).group(1)
                if first_name is not None and first_name not in by_name:
                    findings.append(f"{record.type_name} has no member {first_name} (counts:{first_name})")
                    continue
                first = value_of(by_name[first_name]) if first_name is not None else 0
                measured += 1
                if first < 0 or first + value > room:
                    start = f" from {first_name} {first}" if first_name is not None else ""
                    findings.append(
                        f"{name}{record.path}: {count.name} is {value}{start}, but {pointer.name} points to "
                        f"{room} elements of {table.name}"
                    )
    return findings, unknown, measured


def data_symbols(compare: Compare, untyped: list[str]):
    """The build's game globals that have a type: name, address, type key and type. The names of the
    others are added to untyped."""
    for node in compare.cvdump_analysis.nodes:
        name = global_name(node.friendly_name or node.decorated_name)
        if name is None:
            continue
        info = node.data_type
        if info is None:
            untyped.append(name)
            continue
        yield name, compare.recomp_bin.get_abs_addr(node.section, node.offset), info.key, info


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--pairs", type=Path, default=DEFAULT_PAIRS, help="What each pair of members is")
    parser.add_argument("-v", "--verbose", action="store_true", help="List the globals with a table measured")
    argparse_add_project_target_args(parser)
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    try:
        target = argparse_parse_project_target(args=args)
    except RecCmpProjectException as e:
        logger.error(e.args[0])
        return 1

    print(f"Checking the tables against their counts: {target.target_id}")
    compare = Compare.from_target(target)
    types = compare.cvdump_analysis.types
    pairs = load_pairs(args.pairs.read_text(encoding="utf-8"))

    def read(addr: int, size: int) -> bytes | None:
        try:
            data = compare.recomp_bin.read(addr, size)
        except Exception:  # pylint: disable=broad-except
            return None  # uninitialized: no bytes in the file
        return data if data and len(data) == size else None

    untyped: list[str] = []
    unresolved: list[str] = []
    symbols = list(data_symbols(compare, untyped))
    tables = Tables(
        [
            Table(
                name,
                addr,
                info.size or 0,
                info.array_length if info.is_array() else 1,
                max((info.array_element_size if info.is_array() else info.size) or 0, 1),
            )
            for name, addr, _, info in symbols
        ]
    )
    findings: list[str] = []
    unknown: dict[Pair, str] = {}
    measured = 0
    for name, addr, key, _ in symbols:
        for record in walk(types, key, unresolved):
            found, new, count = check_record(name, addr, record, read, tables, pairs)
            findings += found
            measured += count
            for pair in new:
                unknown.setdefault(pair, name + record.path)
            if args.verbose and count:
                print(f"  measured {name}{record.path}")

    for finding in findings:
        print(f"error: {finding}")
    for pair, where in sorted(unknown.items()):
        print(f"error: {' '.join(pair)} ({where}) isn't in {args.pairs.name}: say whether it counts the table")
    print(
        f"{len(symbols)} globals with a type, {len(untyped)} without, {len(unresolved)} members unresolved; {measured} tables measured, "
        f"{len(findings)} too short, {len(unknown)} pairs to decide"
    )
    return 1 if findings or unknown else 0


if __name__ == "__main__":
    sys.exit(main())
