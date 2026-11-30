"""The rules of tools/check_addresses.py: which symbols are the game's globals, the list of known
findings, and its ratchet.

    python -m unittest discover tools/tests

Needs the tools' requirements (reccmp); no build and no originals, but for the last cases, which read the
committed list.
"""

import sys
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(TOOLS))
import targets  # noqa: E402
from check_addresses import (  # noqa: E402
    DEFAULT_EXPECTED,
    compare_lists,
    global_name,
    load_expected,
    load_targets,
    number_names,
    ratchet,
    rewrite,
)

LIST = """\
# Known findings.
# targets: A B C

A g_one  # the original has no such global
A g_two  # not yet checked
B g_three  # not yet checked
"""


class Names(unittest.TestCase):
    def test_game_globals(self):
        for symbol, name in {
            "g_x": "g_x",
            "_g_x": "g_x",
            "?g_x@@3HA": "g_x",
            "Video::g_x": "Video::g_x",
            "g_unk0x100a9474": "g_unk0x100a9474",
        }.items():
            self.assertEqual(global_name(symbol), name)

    def test_others(self):
        for symbol in (None, "", "VFX_init_driver", "_crtheap", "__pioinfo", "gmt_cache", "__xg_x"):
            self.assertIsNone(global_name(symbol))

    def test_projects_own(self):
        self.assertIsNone(global_name("g_foldingDummyVariable"))

    def test_repeated_names_are_told_apart(self):
        self.assertEqual(number_names(["g_a", "g_b", "g_a", "g_a"]), ["g_a", "g_b", "g_a#2", "g_a#3"])


class Lists(unittest.TestCase):
    def test_load(self):
        self.assertEqual(
            load_expected(LIST),
            {
                "A": {"g_one": "the original has no such global", "g_two": "not yet checked"},
                "B": {"g_three": "not yet checked"},
            },
        )
        self.assertEqual(load_targets(LIST), {"A", "B", "C"})

    def test_a_second_static_is_an_entry(self):
        self.assertEqual(load_expected("A g_x#2  # not yet checked\n"), {"A": {"g_x#2": "not yet checked"}})

    def test_a_line_needs_a_reason(self):
        for line in ("A g_x\n", "A g_x  # \n", "A  # why\n"):
            with self.assertRaises(ValueError):
                load_expected(line)

    def test_a_global_is_listed_once(self):
        with self.assertRaises(ValueError):
            load_expected("A g_x  # one\nA g_x  # two\n")

    def test_new_and_stale(self):
        expected = load_expected(LIST)["A"]
        self.assertEqual(compare_lists(expected, ["g_one", "g_two"]), ([], []))
        self.assertEqual(compare_lists(expected, ["g_two", "g_new"]), (["g_new"], ["g_one"]))
        self.assertEqual(compare_lists({}, ["g_new"]), (["g_new"], []))

    def test_rewrite_keeps_reasons_and_other_targets(self):
        text = rewrite(LIST, "A", ["g_new", "g_one"])
        self.assertEqual(
            text,
            "# Known findings.\n# targets: A B C\n\nA g_new  # not yet checked\n"
            "A g_one  # the original has no such global\nB g_three  # not yet checked\n",
        )
        self.assertEqual(rewrite(text, "A", ["g_new", "g_one"]), text)

    def test_rewrite_covers_a_target_without_findings(self):
        self.assertIn("D", load_targets(rewrite(LIST, "D", [])))
        self.assertEqual(load_targets(rewrite("", "D", [])), {"D"})


class Ratchet(unittest.TestCase):
    def test_same_or_fewer(self):
        self.assertEqual(ratchet(LIST, LIST), [])
        self.assertEqual(ratchet(LIST, rewrite(LIST, "B", [])), [])

    def test_more(self):
        self.assertEqual(len(ratchet(LIST, rewrite(LIST, "B", ["g_three", "g_four"]))), 1)

    def test_a_rename_keeps_the_count(self):
        self.assertEqual(ratchet(LIST, LIST.replace("g_three", "g_renamed")), [])

    def test_a_reason_is_no_increase(self):
        self.assertEqual(ratchet(LIST, LIST + "B g_four  # the original has no such global\n"), [])

    def test_an_explained_global_cannot_become_unchecked(self):
        self.assertEqual(len(ratchet(LIST, LIST.replace("the original has no such global", "not yet checked"))), 1)

    def test_a_covered_target_without_findings_stays_so(self):
        self.assertEqual(len(ratchet(LIST, LIST + "C g_four  # not yet checked\n")), 1)

    def test_a_new_target_may_start_with_some(self):
        self.assertEqual(ratchet(LIST, LIST + "D g_four  # not yet checked\n"), [])


class CommittedList(unittest.TestCase):
    def test_it_covers_the_manifests_targets(self):
        text = DEFAULT_EXPECTED.read_text(encoding="utf-8")
        ids = set(targets.load())
        self.assertEqual(load_targets(text), ids)
        self.assertLessEqual(set(load_expected(text)), ids)


if __name__ == "__main__":
    unittest.main()
