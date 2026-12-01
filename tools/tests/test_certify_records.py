"""The witness records' grammar and how a record's declarations reach the scratch copy (tools/certify.py).

    python -m unittest discover tools/tests

No compiler and no originals.
"""

import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from certify import mid_text, pads_text, read_recipe, recipe  # noqa: E402


class Recipes(unittest.TestCase):
    def test_round_trip(self):
        for text in (
            "pad 4",
            "pad 4 early int~g_playerCount 8 rename i=zqad size=zqae",
            "early struct~NetLaunchInfo*~g_netLaunch 11",
            "pad 45 mid shots.h 12",
            "pad 13 mid shapelists.h 7 rename d=zqag x=zqak",
            "pad 2 early int~g_navCount 3 mid accel/a3d.h 1",
        ):
            self.assertEqual(recipe(read_recipe(text)), text)

    def test_mid_is_one_include_and_a_count(self):
        self.assertEqual(read_recipe("mid shots.h 12")["mid"], ("shots.h", 12))
        self.assertEqual(read_recipe("pad 3")["mid"], ())
        for text in ("mid shots.h 1 mid ai.h 2", "mid shots.h 0", "mid ../x.c 2", "mid int~g_x 2"):
            with self.assertRaises(SystemExit):
                read_recipe(text)

    def test_one_global(self):
        with self.assertRaises(SystemExit):
            read_recipe("early int~g_a 1 early int~g_b 2")


class Declarations(unittest.TestCase):
    UNIT = '#include "ai.h"\n\n#include "shots.h"\n#ifdef X\n#include "shots.h"\n#endif\nvoid F(void)\n{\n}\n'

    def test_mid_follows_the_first_include_of_the_header(self):
        lines = mid_text(self.UNIT, "shots.h", 2).split("\n")
        self.assertEqual(lines[2:5], ['#include "shots.h"', "typedef int ZqWitnessMid0;", "typedef int ZqWitnessMid1;"])
        self.assertEqual(len(lines), len(self.UNIT.split("\n")) + 2)
        self.assertEqual("\n".join(lines[:3] + lines[5:]), self.UNIT)

    def test_mid_needs_the_unit_to_include_the_header(self):
        with self.assertRaises(SystemExit):
            mid_text(self.UNIT, "hud.h", 1)

    def test_mid_and_pad_names_differ(self):
        ahead = pads_text(3, (("int~g_x", 2),))
        self.assertEqual(ahead.count("typedef"), 5)
        self.assertIn("extern int g_x;", ahead)
        self.assertNotIn("ZqWitnessMid", ahead)


if __name__ == "__main__":
    unittest.main()
