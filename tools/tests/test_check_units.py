"""The rules of tools/check_units.py for a C target's uninitialized globals: which are static and which
communal in the original.

    python -m unittest discover tools/tests

Needs the tools' requirements (reccmp); no build and no originals.
"""

import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from check_units import Uninitialized, check_storage, unit_name  # noqa: E402

RANK = {"a.c": 1, "b.c": 2, "c.c": 3, "d.c": 4}


def check(*layout: str, rank=None):
    """The findings for globals at 0, 4, 8, ... (`unit`, or `unit*` for a communal one), by kind."""
    symbols = [
        Uninitialized(4 * i, f"g_{i}", entry.rstrip("*"), entry.endswith("*")) for i, entry in enumerate(layout)
    ]
    return [(kind, address) for kind, address, _ in check_storage(symbols, RANK if rank is None else rank)]


class Storage(unittest.TestCase):
    def test_statics_in_link_order_then_communal_in_reverse(self):
        self.assertEqual(check("a.c", "b.c", "c.c", "c.c*", "b.c*", "a.c*"), [])

    def test_a_communal_one_among_the_statics(self):
        self.assertEqual(check("a.c", "b.c*", "c.c", "d.c", "b.c*", "a.c*"), [("static", 4)])

    def test_a_static_among_the_communal_ones(self):
        self.assertEqual(check("a.c", "b.c", "c.c", "d.c*", "b.c", "a.c*"), [("external", 16)])

    def test_the_last_unit_in_order_may_be_communal(self):
        self.assertEqual(check("a.c", "b.c", "d.c*", "d.c*", "c.c*", "a.c*"), [])

    def test_the_last_unit_has_its_statics_first(self):
        self.assertEqual(check("a.c", "d.c", "d.c*", "b.c*"), [])

    def test_a_static_after_a_communal_one_in_the_last_unit(self):
        # The PowerVR renderer's, before it was split.
        self.assertEqual(check("a.c", "d.c", "d.c*", "d.c", "b.c*"), [("external", 12)])

    def test_both_at_once(self):
        self.assertEqual(check("a.c*", "b.c", "c.c*", "a.c", "b.c*"), [("static", 0), ("external", 12)])

    def test_a_unit_without_a_place_is_left_out(self):
        self.assertEqual(check("a.c", "data.c*", "b.c", "c.c", "data.c", "a.c*"), [])

    def test_nothing_to_check(self):
        self.assertEqual(check(), [])
        self.assertEqual(check("a.c"), [])
        self.assertEqual(check("a.c*"), [])
        self.assertEqual(check("a.c", "b.c*", rank={}), [])


class Units(unittest.TestCase):
    def test_paths(self):
        for path in ("a3d.c", "A3D.c", "MW2/src/powervr/a3d.c", "Z:\\demech2\\MW2\\src\\powervr\\a3d.c"):
            self.assertEqual(unit_name(path), "a3d.c")


if __name__ == "__main__":
    unittest.main()
