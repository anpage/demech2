"""The rules of tools/check_counts.py and tools/report_uncovered.py.

    python -m unittest discover tools/tests

Needs the tools' requirements (reccmp); no build and no originals, but for the last case, which reads the
committed pairs and the sources.
"""

import re
import struct
import sys
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(TOOLS))
import targets  # noqa: E402
from check_counts import (  # noqa: E402
    DEFAULT_PAIRS,
    Member,
    Record,
    Table,
    Tables,
    check_record,
    is_count,
    load_pairs,
)
from report_uncovered import Gap, split_gap  # noqa: E402

BASE = 0x1000
TABLE = Table("g_entries", 0x2000, 13 * 0x12, 13, 0x12)
RECORD = Record(
    "Owner", "[2]", 0x10, [Member("m_count", 0, 2, False), Member("m_first", 4, 4, False), Member("m_table", 8, 4, True)]
)
PAIR = ("Owner", "m_count", "m_table")


def check(count, pointer, kind, first=0):
    memory = struct.pack("<hxxiI", count, first, pointer)

    def read(addr, size):
        offset = addr - (BASE + RECORD.offset)
        return memory[offset : offset + size]

    pairs = {} if kind is None else {PAIR: kind}
    return check_record("g_owners", BASE, RECORD, read, Tables([TABLE]), pairs)


class Counts(unittest.TestCase):
    def test_count_names(self):
        for name in ("m_count", "m_num", "m_itemCount", "m_numEntries", "m_ackCount", "m_countMax"):
            self.assertTrue(is_count(name), name)
        for name in ("m_country", "m_renormalizeCountdown", "m_number", "m_entries", "m_first"):
            self.assertFalse(is_count(name), name)

    def test_table_long_enough(self):
        self.assertEqual(check(13, TABLE.addr, "counts"), ([], [], 1))

    def test_table_too_short(self):
        # The early Mercenaries build's maneuver tables, as they were declared.
        findings, unknown, measured = check(14, TABLE.addr, "counts")
        self.assertEqual((len(findings), unknown, measured), (1, [], 1))
        self.assertIn("g_owners[2]: m_count is 14, but m_table points to 13 elements of g_entries", findings[0])

    def test_pointer_into_the_table(self):
        self.assertEqual(check(11, TABLE.addr + 2 * 0x12, "counts")[0], [])
        self.assertEqual(len(check(12, TABLE.addr + 2 * 0x12, "counts")[0]), 1)
        # Inside an element: only the whole ones after it.
        self.assertEqual(len(check(13, TABLE.addr + 1, "counts")[0]), 1)

    def test_first_element(self):
        self.assertEqual(check(1, TABLE.addr, "counts:m_first", first=12)[0], [])
        self.assertEqual(len(check(2, TABLE.addr, "counts:m_first", first=12)[0]), 1)
        self.assertEqual(len(check(1, TABLE.addr, "counts:m_first", first=-1)[0]), 1)

    def test_first_element_needs_its_member(self):
        self.assertEqual(len(check(1, TABLE.addr, "counts:m_gone")[0]), 1)

    def test_unrelated_pair(self):
        self.assertEqual(check(14, TABLE.addr, "unrelated"), ([], [], 0))

    def test_undecided_pair(self):
        self.assertEqual(check(1, TABLE.addr, None), ([], [PAIR], 0))

    def test_nothing_to_check(self):
        for count, pointer in ((0, TABLE.addr), (-1, TABLE.addr), (14, 0), (14, TABLE.addr + TABLE.size)):
            self.assertEqual(check(count, pointer, None), ([], [], 0))


class Pairs(unittest.TestCase):
    def test_load(self):
        text = "# why\n\nA m_count m_a counts  # x\nA m_count m_b unrelated\nB m_num m_c counts:m_first\n"
        self.assertEqual(
            load_pairs(text),
            {
                ("A", "m_count", "m_a"): "counts",
                ("A", "m_count", "m_b"): "unrelated",
                ("B", "m_num", "m_c"): "counts:m_first",
            },
        )

    def test_bad_lines(self):
        for text in ("A m_count m_a\n", "A m_count m_a maybe\n", "A m_c m_a counts:\n", "A m_c m_a counts\n" * 2):
            with self.assertRaises(ValueError):
                load_pairs(text)

    def test_committed_pairs_name_members_of_the_sources(self):
        # A renamed structure or member would leave its line behind.
        root = TOOLS.parent
        structures: dict[str, list[str]] = {}
        for directory in targets.source_dirs():
            for path in (root / directory).rglob("*.[ch]*"):
                text = path.read_text(encoding="utf-8", errors="replace")
                for match in re.finditer(r"\b(?:struct|class)\s+(\w+)[^{};()]*\{(.*?)\n\}", text, re.S):
                    structures.setdefault(match.group(1), []).append(match.group(2))
        for (structure, *members), kind in load_pairs(DEFAULT_PAIRS.read_text(encoding="utf-8")).items():
            members += kind.split(":")[1:]
            self.assertTrue(
                any(all(re.search(rf"\b{name}\b", body) for name in members) for body in structures.get(structure, [])),
                f"{structure}: {members}",
            )


class Uncovered(unittest.TestCase):
    def test_nothing_points_to_it(self):
        self.assertEqual(split_gap(0x100, b"\1\0\0\0" * 2, [0xFF, 0x108]), [Gap("tail", 0x100, 0x108, 2)])

    def test_split_at_the_first_address_pointed_to(self):
        self.assertEqual(
            split_gap(0x100, b"\1\0\0\0" * 3, [0x104, 0x108]),
            [Gap("tail", 0x100, 0x104, 1), Gap("object", 0x104, 0x10C, 2)],
        )

    def test_zeros_are_left_out(self):
        self.assertEqual(split_gap(0x100, bytes(8), []), [])
        self.assertEqual(split_gap(0x100, bytes(4) + b"\1\0\0\0", [0x104]), [Gap("object", 0x104, 0x108, 1)])

    def test_pointed_to_from_the_start(self):
        self.assertEqual(split_gap(0x100, b"\1\0\0\0", [0x100]), [Gap("object", 0x100, 0x104, 1)])


if __name__ == "__main__":
    unittest.main()
