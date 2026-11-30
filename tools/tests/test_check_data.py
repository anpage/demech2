"""The rules of tools/check_data.py: which bytes are pointers, and what a pointer must point to.

    python -m unittest discover tools/tests

Needs the tools' requirements (reccmp); no build and no originals.
"""

import struct
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from check_data import (  # noqa: E402
    DIFFERENT,
    SAME,
    UNKNOWN,
    Symbol,
    Targets,
    compare_data,
    offsets_in,
    text_at,
)


def memory(*blocks):
    """A reader of the given (address, bytes) blocks."""

    def read(addr, size):
        for start, data in blocks:
            if start <= addr and addr + size <= start + len(data):
                return data[addr - start : addr - start + size]
        return None

    return read


RECOMP = memory((0x3000, b"text\0"), (0x3010, b"\0\0\0\0"), (0x3020, b"label\0"), (0x3030, b"\0\0\0\0"), (0x3040, b"\1\2\0"))
ORIG = memory((0x7000, b"text\0"), (0x7010, b"\0\0\0\0"), (0x7020, b"label\0"), (0x7030, b"other\0"), (0x7040, b"\1\2\0"))
TARGETS = Targets(
    [
        Symbol("Function", 0x1000, 0x5000, 0x40, False),
        Symbol("g_table", 0x2000, 0x6000, 0x20, False),
        Symbol('"text"', 0x3000, 0x7100, 5, True),
        Symbol('""', 0x3010, None, 1, True),
        Symbol("g_label", 0x3020, None, 6, False),
        Symbol("g_zeros", 0x3030, None, 4, False),
        Symbol("g_bytes", 0x3040, None, 3, False),
    ],
    RECOMP,
    ORIG,
)


class PointerTargets(unittest.TestCase):
    def test_what_has_an_address(self):
        self.assertEqual(TARGETS.compare(0x1000, 0x5000), SAME)
        self.assertEqual(TARGETS.compare(0x1000, 0x5040), DIFFERENT)

    def test_into_a_global(self):
        self.assertEqual(TARGETS.compare(0x2008, 0x6008), SAME)
        self.assertEqual(TARGETS.compare(0x2008, 0x6000), DIFFERENT)

    def test_another_copy_of_a_literal(self):
        self.assertEqual(TARGETS.compare(0x3000, 0x7100), SAME)
        self.assertEqual(TARGETS.compare(0x3000, 0x7000), SAME)
        self.assertEqual(TARGETS.compare(0x3000, 0x7020), DIFFERENT)

    def test_empty_text_counts_for_a_literal_only(self):
        self.assertEqual(TARGETS.compare(0x3010, 0x7010), SAME)
        self.assertEqual(TARGETS.compare(0x3010, 0x7000), DIFFERENT)
        self.assertEqual(TARGETS.compare(0x3030, 0x7010), UNKNOWN)

    def test_text_in_a_global_without_an_address(self):
        self.assertEqual(TARGETS.compare(0x3020, 0x7020), SAME)
        self.assertEqual(TARGETS.compare(0x3020, 0x7030), DIFFERENT)

    def test_data_without_an_address(self):
        self.assertEqual(TARGETS.compare(0x3040, 0x7040), UNKNOWN)
        self.assertEqual(TARGETS.compare(0x9000, 0x9000), UNKNOWN)
        self.assertEqual(TARGETS.compare(0x10, 0x10), UNKNOWN)

    def test_the_symbol_with_an_address_is_found_first(self):
        symbols = [Symbol("g_a", 0x1000, 0x5000, 4, False), Symbol("_g_a", 0x1000, None, 0, False)]
        for order in (symbols, symbols[::-1]):
            self.assertEqual(Targets(order, RECOMP, ORIG).compare(0x1000, 0x5000), SAME)

    def test_text(self):
        self.assertEqual(text_at(RECOMP, 0x3000), b"text")
        self.assertEqual(text_at(RECOMP, 0x3010), b"")
        self.assertIsNone(text_at(RECOMP, 0x3040))
        self.assertIsNone(text_at(memory((0, b"unterminated")), 0))


class Data(unittest.TestCase):
    def check(self, recomp, orig, recomp_pointers=(), orig_pointers=()):
        return compare_data(recomp, orig, set(recomp_pointers), set(orig_pointers), TARGETS.compare)

    def test_bytes(self):
        self.assertEqual(self.check(b"\1\2", b"\1\2"), ([], [], 0))
        self.assertEqual(self.check(b"\x4c", b"\x4f").differences, ["+0x0: 0x4c, the original's 0x4f"])

    def test_pointers_are_compared_by_what_they_point_to(self):
        recomp, orig = struct.pack("<II", 7, 0x1000), struct.pack("<II", 7, 0x5000)
        self.assertEqual(self.check(recomp, orig, {4}, {4}), ([], [], 1))
        self.assertEqual(len(self.check(recomp, struct.pack("<II", 7, 0x5004), {4}, {4}).differences), 1)

    def test_an_index_where_the_original_has_a_function(self):
        # The Matrox edition's map layouts.
        result = self.check(struct.pack("<I", 2), struct.pack("<I", 0x5000), (), {0})
        self.assertEqual(result.differences, ["+0x0: 0x2, the original's is a pointer to 0x00005000"])

    def test_a_pointer_where_the_original_has_none(self):
        self.assertEqual(len(self.check(struct.pack("<I", 0x1000), bytes(4), {0}, ()).differences), 1)

    def test_equal_bytes_of_a_pointer_in_one_build_alone_differ(self):
        data = struct.pack("<I", 0x1000)
        self.assertEqual(len(self.check(data, data, {0}, ()).differences), 1)

    def test_an_unaligned_pointer(self):
        recomp, orig = b"\1" + struct.pack("<I", 0x1000) + b"\2", b"\1" + struct.pack("<I", 0x5000) + b"\2"
        self.assertEqual(self.check(recomp, orig, {1}, {1}), ([], [], 1))

    def test_a_pointer_past_the_end(self):
        self.assertEqual(len(self.check(b"\0\0", b"\0\0", {0}, {0}).differences), 1)

    def test_what_cannot_be_checked_is_no_difference(self):
        result = self.check(struct.pack("<I", 0x3030), struct.pack("<I", 0x7010), {0}, {0})
        self.assertEqual((result.differences, len(result.unknown), result.pointers), ([], 1, 1))

    def test_relocations_in_a_global(self):
        self.assertEqual(offsets_in([0xFC, 0x100, 0x108, 0x110], 0x100, 0x10), {0, 8})


if __name__ == "__main__":
    unittest.main()
