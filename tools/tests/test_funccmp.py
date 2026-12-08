"""Where the proof tools find an annotated function's definition (tools/funccmp.py, tools/certify.py).

    python -m unittest discover tools/tests

The first cases are synthetic sources. The last ones read this repository's own annotations, since
the rules exist for functions it has: they fail when a rule stops resolving the function it was
written for. Needs the tools' requirements (reccmp, capstone); no compiler and no originals.
"""

import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from certify import unit_annotations  # noqa: E402
from funccmp import Annotations, compiled_code, definition_lines, source_roots  # noqa: E402

DECIDED = {"MW2_ALPHA", "MW2_BETA"}


def lines(text, name, defines=(), marked=True):
    return definition_lines(text, name, defines, compiled_code(text, set(defines), DECIDED), marked)


class DefinitionLines(unittest.TestCase):
    def test_marked_definition(self):
        text = "// FUNCTION: A 0x10001000\nvoid F(void)\n{\n\tG();\n}\n"
        self.assertEqual(lines(text, "F"), [(2, 5)])

    def test_prototype_and_call_are_not_definitions(self):
        text = "void F(void);\n// FUNCTION: A 0x10001000\nvoid H(void)\n{\n\tF();\n}\n"
        self.assertEqual(lines(text, "F"), [])

    def test_unmarked_definition_needs_marked_off(self):
        text = "// What F does.\nvoid F(void)\n{\n}\n"
        self.assertEqual(lines(text, "F"), [])
        self.assertEqual(lines(text, "F", marked=False), [(2, 4)])

    def test_edition_branch_decides_the_body(self):
        # An edition's own body under no marker, the others' under theirs (the S3 edition's
        # DrawSkyAndGround).
        text = (
            "#ifdef MW2_ALPHA\n"
            "// Alpha's own.\n"
            "void F(void)\n{\n\tA();\n}\n"
            "#else\n"
            "// FUNCTION: B 0x10001000\n"
            "void F(void)\n{\n\tB();\n\tB();\n}\n"
            "#endif\n"
        )
        self.assertEqual(lines(text, "F"), [(9, 13)])
        self.assertEqual(lines(text, "F", ["MW2_ALPHA"]), [])
        self.assertEqual(lines(text, "F", ["MW2_ALPHA"], marked=False), [(3, 6)])

    def test_one_body_under_two_names(self):
        # The return type above the #ifdef, a name and parameters in each branch, one brace
        # (ClipPolygonToScreen and the early Mercenaries build's ClipPolygonToScreenEdges).
        text = (
            "// FUNCTION: B 0x10001000\n"
            "int\n"
            "#ifndef MW2_ALPHA\n"
            "F(int p_a)\n"
            "#else\n"
            "FEdges(int p_a, int p_b)\n"
            "#endif\n"
            "{\n\treturn p_a;\n}\n"
        )
        self.assertEqual(lines(text, "F"), [(2, 10)])
        self.assertEqual(lines(text, "FEdges"), [])
        self.assertEqual(lines(text, "FEdges", ["MW2_ALPHA"]), [(2, 10)])
        self.assertEqual(lines(text, "F", ["MW2_ALPHA"]), [])


class FakeUnit:
    language = "C"

    def __init__(self, path):
        self.path = path

    def files(self, tree):
        return {self.path.name: self.path}


class FakeObject:
    def __init__(self, *functions):
        self.functions = list(functions)


class ThisRepository(unittest.TestCase):
    ROOT = Path(__file__).resolve().parent.parent.parent

    @classmethod
    def annotations(cls, target, cache={}):
        if target not in cache:
            cache[target] = Annotations(target, source_roots(target, cls.ROOT), cls.ROOT)
        return cache[target]

    def definition(self, target, name):
        found = self.annotations(target).functions.get(name, [])
        self.assertEqual(len(found), 1, "%s: %s" % (target, name))
        return Path(found[0].filename).name

    def test_by_name_function_under_other_targets_markers(self):
        self.assertEqual(self.definition("MW2PREMERCS", "ClipPolygonToScreenEdges"), "depthsort.c")

    def test_by_name_function_with_its_own_unmarked_body(self):
        self.assertEqual(self.definition("MW2S3", "DrawSkyAndGround"), "polydraw.c")

    def test_marker_above_a_preprocessor_line(self):
        for target in ("MW2", "MW2PREMERCS"):
            self.assertEqual(self.definition(target, "DrawHeatRatePanel"), "statuspanels.c")
            self.assertEqual(self.definition(target, "DrawDamageOutline"), "damagepanel.c")

    def test_sdk_inline_helper_belongs_to_the_unit_that_includes_its_marker(self):
        annotations = self.annotations("MW2")
        helpers = FakeObject("_DisplayDibWindowMessage", "_DisplayDibWindowCreateEx")
        found = unit_annotations(annotations, FakeUnit(self.ROOT / "MW2/src/dispdib.c"), helpers, self.ROOT)
        self.assertEqual(sorted(found), sorted(helpers.functions))
        # Another unit that happens to emit the same helper doesn't take the annotation.
        self.assertEqual(unit_annotations(annotations, FakeUnit(self.ROOT / "MW2/src/ai.c"), helpers, self.ROOT), {})

    def test_overloads_pair_with_their_annotations_in_source_order(self):
        # The GBL shell's Page has two constructors; the object has them in the order of their definitions.
        page = FakeObject("??0Page@@QAE@PAVFont@@PAVVideoDriver@@PAEHHHH@Z", "??0Page@@QAE@PAUCollection@@H@Z")
        found = unit_annotations(self.annotations("MW2SHELLGBL"), FakeUnit(self.ROOT / "MW2SHELL/src/page.cpp"), page, self.ROOT)
        self.assertEqual({symbol: a.offset for symbol, a in found.items()}, dict(zip(page.functions, (0x1002AE10, 0x1002AF38))))

if __name__ == "__main__":
    unittest.main()
