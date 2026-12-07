"""Compare a function of a compiled object with the original's bytes at its annotated address.

Shared by `certify.py` (which checks the witness records) and `witness.py` (which searches for
them). The comparison is of the whole original function: reccmp reads only as many bytes as the
rebuilt function has, so a function shorter than the original's can score 100% there.

A function compares equal when every instruction is the original's, a relocated field holds the
address of the entity the field names (by its annotation, or for a string or constant of the
unit, the same bytes at the original's address), and the original's function ends where the
rebuilt one does. The differences that a witness may remove are reported apart: `[ebp-N]`
operands (stack slots) whose bytes differ only in the displacement.
"""

import re
import struct
from collections import defaultdict
from pathlib import Path

from capstone import CS_ARCH_X86, CS_GRP_CALL, CS_GRP_JUMP, CS_MODE_32, Cs
from capstone.x86 import X86_OP_IMM, X86_OP_MEM, X86_OP_REG, X86_REG_EBP
from reccmp.dir import walk_source_dir
from reccmp.formats import TextFile
from reccmp.parser import DecompCodebase
from reccmp.parser.marker import MarkerType

from unitbuild import (
    EDITION_MACROS,
    IMAGE_REL_I386_DIR32,
    IMAGE_REL_I386_REL32,
    IMAGE_SYM_CLASS_EXTERNAL,
    MANIFEST,
    ROOT,
    edition_features,
)


def read_yaml_paths(root=ROOT):
    """The originals' paths from reccmp-user.yml (a flat file: no YAML library needed)."""
    paths, target = {}, None
    user = Path(root) / "reccmp-user.yml"
    if not user.exists():
        return paths
    for line in user.read_text().split("\n"):
        m = re.match(r"^  (\w+):\s*$", line)
        if m:
            target = m.group(1)
        m = re.match(r"^\s+path:\s*(\S.*)$", line)
        if m and target:
            paths[target] = m.group(1).strip().strip("'\"")
    return paths


def source_roots(target, root=ROOT):
    """The target's source roots, from reccmp-project.yml."""
    roots, inside, in_roots = [], False, False
    for line in (Path(root) / "reccmp-project.yml").read_text().split("\n"):
        if re.match(r"^  \w+:\s*$", line):
            inside = line.strip() == target + ":"
            in_roots = False
        elif inside and line.strip() == "source-root:":
            in_roots = True
        elif inside and in_roots:
            m = re.match(r"^\s+- (\S+)", line)
            if m:
                roots.append(m.group(1))
            else:
                in_roots = False
    return roots


QUALIFIED = re.compile(r"((?:[A-Za-z_]\w*::)*(?:~?[A-Za-z_]\w*|operator\s*[^\s(]+))\s*\(")


def function_name(text):
    """The (qualified, for C++) name of the function a definition's text declares."""
    for m in QUALIFIED.finditer(text):
        if m.group(1) not in ("__declspec", "__attribute__", "naked"):
            return re.sub(r"operator\s+", "operator", m.group(1))
    return None


OPERATORS = {"0": None, "1": None, "2": "operator new", "3": "operator delete", "4": "operator=", "8": "operator==",
             "9": "operator!=", "A": "operator[]", "_G": "`scalar deleting destructor'", "_E": "`vector deleting destructor'"}


def undecorate(symbol):
    """The qualified name of a Visual C++ decorated symbol (`?Run@ArchiveReader@@QAEHXZ` is
    `ArchiveReader::Run`), or None. Names only: no types, no back-references."""
    if not symbol.startswith("?"):
        return None
    text, special = symbol[1:], None
    if text.startswith("?"):
        special = text[1:3] if text[1] == "_" else text[1]
        text = text[1 + len(special) :]
        if special not in OPERATORS:
            return None
    end = text.find("@@")
    if end < 0:
        return None
    parts = text[:end].split("@")
    if any(not re.match(r"^[A-Za-z_]\w*$", p) for p in parts):
        return None
    if special is None:
        name, scopes = parts[0], parts[1:]
    elif special == "0":
        name, scopes = parts[0], parts
    elif special == "1":
        name, scopes = "~" + parts[0], parts
    else:
        name, scopes = OPERATORS[special], parts
    return "::".join(list(reversed(scopes)) + [name])


def symbol_name(symbol):
    """The source name of a COFF symbol: undecorated C++, or C without its `_`, `@` and `@N`."""
    return undecorate(symbol) or re.sub(r"^[_@]|@\d+$", "", symbol)


class LineFunction:
    """A by-name FUNCTION marker placed at its function's definition (see Annotations)."""

    def __init__(self, marker, filename, line_number, end_line):
        self.marker, self.filename, self.line_number, self.end_line = marker, filename, line_number, end_line
        self.by_name = True

    def __getattr__(self, attribute):
        return getattr(self.marker, attribute)


# The edition macros each target defines (vc40/targets.cmake, vc22/targets.cmake), and the
# features util/types.h defines for them: they decide which of a function's #ifdef'd definitions
# a by-name marker names. They come from the tree the annotations are read from, which needn't
# be the tools' own (the retail verify runs the base branch's tools on a PR's tree, whose
# util/types.h can have features the base branch's lacks).
_TREE_DEFINES = {}


def tree_defines(root=ROOT):
    """({target: the macros and features it defines}, the macros and features that decide an
    #ifdef) of the source tree at `root`, from its util/types.h."""
    key = Path(root).resolve()
    if key not in _TREE_DEFINES:
        features = edition_features(key)
        names = tuple(dict.fromkeys(f for m in EDITION_MACROS for f in features[m]))
        defines = {
            target: set(macros) | {f for m in macros for f in features[m]}
            for target, macros in ((name, t["macros"]) for name, t in MANIFEST.items() if t["macros"])
        }
        # The portable C's selectors are off in every target's build (VC++ 4.1, 4.0 and 2.2, without
        # /DPORTABLE_C): decided, never defined, so that a function with both bodies counts the
        # assembly's braces, as the target compiles them.
        _TREE_DEFINES[key] = (defines, set(EDITION_MACROS) | set(names) | {"PORTABLE_C", "PORTABLE_C_LABELS"})
    return _TREE_DEFINES[key]


EDITION_FEATURES = edition_features()
FEATURES = tuple(dict.fromkeys(f for m in EDITION_MACROS for f in EDITION_FEATURES[m]))
EDITION_DEFINES, DECIDED = tree_defines()
BLANKED = re.compile(r"//[^\n]*|/\*.*?\*/|\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])*'", re.S)
CONDITIONAL = re.compile(r"\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)")


def code_only(text):
    """The text with comments, strings and character literals blanked (newlines kept)."""
    return BLANKED.sub(lambda m: re.sub(r"[^\n]", " ", m.group()), text)


def active_lines(text, defines, decided=None):
    """Per line (0-based), whether the line is compiled: an #ifdef, #ifndef or #if [!]defined() of
    an edition macro or a feature (`decided`: the tools' own tree's by default), or #if 0 or 1, decides by
    `defines`; any other condition takes its first branch (so that each function's braces are counted once,
    as a consistent build sees them)."""
    if decided is None:
        decided = DECIDED
    out, stack = [], []  # per open #if: (this branch is active, a branch was taken)
    for line in text.split("\n"):
        m = CONDITIONAL.match(line)
        if m:
            kind, rest = m.group(1), m.group(2).strip()
            if kind in ("ifdef", "ifndef", "if"):
                c = re.fullmatch(r"(!?)\s*(?:defined\s*\(\s*(\w+)\s*\)|defined\s+(\w+))", rest) if kind == "if" else None
                macro = rest.split()[0] if kind != "if" and rest else c and (c.group(2) or c.group(3))
                if kind == "if" and rest in ("0", "1"):
                    value = rest == "1"
                elif macro in decided:
                    value = (macro in defines) != (kind == "ifndef" or bool(c and c.group(1)))
                else:
                    value = True
                stack.append((value, value))
            elif kind in ("else", "elif") and stack:
                taken = stack[-1][1]
                stack[-1] = (not taken and kind == "else", True)
            elif kind == "endif" and stack:
                stack.pop()
            out.append(False)  # a directive is no code
            continue
        out.append(all(v for v, _ in stack))
    return out


def compiled_code(text, defines=(), decided=None):
    """The text as definition_lines reads it: comments, strings and the lines the preprocessor
    skips blanked (see active_lines)."""
    active = active_lines(text, set(defines), decided)
    return "\n".join(line if on else " " * len(line) for line, on in zip(code_only(text).split("\n"), active))


def definition_lines(text, name, defines=(), code=None, marked=True):
    """The (first, last) line numbers (1-based) of each definition of a function in a C source that
    other targets annotate (FUNCTION or STUB markers right above it; any, without `marked`) and the
    edition macros leave in: a line outside any brace with the declarator `name(`, a body after its
    parameters. `code`: the text's compiled_code, if already computed."""
    out = []
    if code is None:
        code = compiled_code(text, defines)
    pattern = re.compile(r"^[A-Za-z_][^;{}()]*?\b%s\s*\(" % re.escape(name), re.M)
    for m in pattern.finditer(code):
        before = code[: m.start()]
        if before.count("{") != before.count("}"):
            continue  # inside a body
        first = code.count("\n", 0, m.start()) + 1
        depth, k = 0, m.end() - 1
        while k < len(code):
            depth += code[k] == "("
            depth -= code[k] == ")"
            if depth == 0:
                break
            k += 1
        rest = code[k + 1 :].lstrip()
        if not rest.startswith("{"):
            continue  # a prototype
        start = len(code) - len(rest)
        level, j = 0, start
        while j < len(code):
            level += code[j] == "{"
            level -= code[j] == "}"
            if level == 0:
                break
            j += 1
        above = text[: m.start()].rstrip("\n").split("\n")
        markers = []
        while above and above[-1].lstrip().startswith("//"):
            markers.append(above.pop())
        if not marked or any(re.match(r"\s*// (FUNCTION|STUB): ", line) for line in markers):
            out.append((first, code.count("\n", 0, j) + 1))
    return out


class Annotations:
    """The target's annotations, from the source tree (reccmp's parser)."""

    def __init__(self, target, roots, root=ROOT):
        files = [p for r in roots for p in walk_source_dir(Path(root) / r)]
        codebase = DecompCodebase(TextFile.from_files(files), target)
        self.functions = defaultdict(list)  # name -> [ParserFunction] (FUNCTION markers in sources)
        self.names = defaultdict(set)  # a symbol's or an entity's name -> addresses
        addresses = set()
        for function in codebase.iter_line_functions():
            name = self.name_of(function)
            if name:
                if function.type == MarkerType.FUNCTION:
                    self.functions[name].append(function)
                self.names[name].add(function.offset)
            addresses.add(function.offset)
        self.by_name = defaultdict(list)  # name -> [ParserFunction] (FUNCTION markers by name, in headers)
        for function in codebase.iter_name_functions():
            if function.type == MarkerType.FUNCTION:
                self.by_name[function.name].append(function)
            self.names[function.name].add(function.offset)
            addresses.add(function.offset)
        for variable in codebase.iter_variables():
            self.names[variable.name].add(variable.offset)
        self.addresses = sorted(addresses)
        # A C function annotated by name in a header (one an edition places out of its file's
        # order) is a line function at its definition: the tools find it in the unit that compiles
        # it like any other (its file's lines are what witness records rename).
        sources = [p for p in files if p.suffix.lower() in (".c", ".cpp")]
        texts, codes = {}, {}
        tree_target_defines, decided = tree_defines(root)
        defines = tree_target_defines.get(target, ())
        for name, markers in self.by_name.items():
            if name in self.functions or len(markers) != 1 or not re.match(r"[A-Za-z_]\w*$", name):
                continue
            definitions = []
            for path in sources:
                if path not in texts:
                    texts[path] = path.read_text(encoding="utf-8", errors="replace")
                if name not in texts[path]:
                    continue
                if path not in codes:
                    codes[path] = compiled_code(texts[path], defines, decided)
                definitions += [(path, lines) for lines in definition_lines(texts[path], name, defines, codes[path])]
            if not definitions:
                # An edition's own body that no other target annotates (the S3 edition's
                # DrawSkyAndGround, under #ifdef MW2_S3): the one definition the target compiles.
                definitions = [(path, lines) for path in sources if name in texts.get(path, "") for lines in definition_lines(texts[path], name, defines, codes[path], marked=False)]
            if len(definitions) == 1:
                path, (first, last) = definitions[0]
                self.functions[name].append(LineFunction(markers[0], str(path), first, last))

    @staticmethod
    def name_of(function):
        """A line function's name. reccmp's parser takes a preprocessor line for the name of a
        definition that starts with one: then the first name before a "(" in the lines that
        follow, directives and comment lines skipped."""
        name = function_name(function.name)
        if name:
            return name
        lines = Path(function.filename).read_text(encoding="utf-8").split("\n")[function.line_number - 1 : function.end_line]
        return function_name(" ".join(line for line in lines if not line.lstrip().startswith(("#", "//"))))

    # The CRT's aliases: two public names at one address, of which the annotations name the one
    # reccmp keeps (library_msvc.h).
    ALIASES = {"__stricmp": "__strcmpi", "__strcmpi": "__stricmp", "__alloca_probe": "__chkstk", "__chkstk": "__alloca_probe"}

    def address_of(self, symbol):
        """The annotated address of a COFF symbol's entity, or None."""
        plain = re.sub(r"\$S\d+$", "", symbol_name(symbol))  # a function's static: _x$S123
        for name in (symbol, plain, self.ALIASES.get(symbol)):
            found = self.names.get(name)
            if found and len(found) == 1:
                return next(iter(found))
        return None


class Difference(Exception):
    pass


def ends(following):
    """Whether the bytes after a function's last instruction end it: padding (int3, nop, or zeros,
    which no code starts with), the next function's /Od frame, or an import thunk."""
    return following[:1] in (b"\xcc", b"\x90", b"") or following[:2] == b"\x00\x00" or following[:3] == b"\x55\x8b\xec" or following[:2] == b"\xff\x25"


class Comparison:
    """A rebuilt function against the original at an address.

    `exact`: the bytes are the original's. `slots_only`: they are but for `[ebp-N]` operands;
    `slots` lists them as (ours, the original's). `difference`: the first other difference.
    `unverified`: relocation targets no annotation names (and that hold no data to compare)."""

    disassembler = Cs(CS_ARCH_X86, CS_MODE_32)
    disassembler.detail = True

    def __init__(self, function, obj, image, address, annotations):
        self.function, self.obj, self.image, self.address, self.annotations = function, obj, image, address, annotations
        self.slots = []
        self.unverified = []
        self.difference = None
        try:
            self.walk()
        except Difference as e:
            self.difference = str(e)
        self.exact = self.difference is None and all(a == b for a, b in self.slots)
        self.slots_only = self.difference is None and not self.exact

    def decode(self, data, offset):
        return next(self.disassembler.disasm(data[offset : offset + 16], offset, 1), None)

    def walk(self):
        code, relocations = self.function.code, self.function.relocations
        original = self.image.at(self.address, len(code) * 2 + 64)
        starts, branches = {}, []
        i = j = 0
        while i < len(code):
            starts[i] = j
            if i in relocations:
                # A switch's jump table (relocated dwords), then possibly its index table (bytes),
                # inside the function: the code resumes at the first branch target past them.
                while i in relocations:
                    self.target(relocations[i], code[i : i + 4], original[j : j + 4], j + 4, branches, i, True)
                    i, j = i + 4, j + 4
                    starts[i] = j
                later = [ours for ours, _, _, code_target in branches if ours >= i and code_target]
                resume = min(later) if later else len(code)
                while i < resume and i not in relocations:
                    if code[i] != original[j]:
                        raise Difference("+%#x: table byte %#04x, the original's %#04x" % (i, code[i], original[j]))
                    i, j = i + 1, j + 1
                continue
            a, b = self.decode(code, i), self.decode(original, j)
            if a is None:
                # Data a routine keeps in its code (a MASM table): the rest compares as bytes, a
                # relocated field by its target.
                while i < len(code):
                    if i in relocations:
                        self.target(relocations[i], code[i : i + 4], original[j : j + 4], j + 4, branches, i, False)
                        i, j = i + 4, j + 4
                    elif code[i] != original[j]:
                        raise Difference("+%#x: data byte %#04x, the original's %#04x" % (i, code[i], original[j]))
                    else:
                        i, j = i + 1, j + 1
                break
            if b is None:
                raise Difference("+%#x: the original's code is undecodable here" % i)
            if not self.same(a, b, branches):
                raise Difference("+%#x: %s %s    the original's: %s %s" % (i, a.mnemonic, a.op_str, b.mnemonic, b.op_str))
            i, j = i + a.size, j + b.size
        starts[i] = j
        for ours, theirs, where, code_target in branches:
            mapped = starts.get(ours)
            if mapped is None and not code_target:
                # A reference into the middle of an instruction (a self-patching routine's operand,
                # `jmp_x+3`): the instruction's place plus the offset into it.
                at = max((s for s in starts if s <= ours), default=None)
                mapped = None if at is None else starts[at] + ours - at
            if mapped != theirs:
                raise Difference("+%#x: branches to +%#x, the original's elsewhere (+%#x)" % (where, ours, theirs))
        # The original's function must end here too: what follows is padding or the next function.
        end = self.address + j
        following = self.image.at(end, 16)
        later = [a for a in self.annotations.addresses if a > self.address]
        next_function = min(later) if later else None
        if end == next_function or ends(following):
            return
        raise Difference("+%#x: the original goes on (%s)" % (j, following[:4].hex()))

    def same(self, a, b, branches):
        if a.mnemonic != b.mnemonic or len(a.operands) != len(b.operands) or a.size != b.size and not self.slot_sized(a, b):
            return False
        relocated = {r - a.address: self.function.relocations[r] for r in range(a.address, a.address + a.size) if r in self.function.relocations}
        ea, eb = a.encoding, b.encoding
        fields_a = {"disp": (ea.disp_offset, ea.disp_size), "imm": (ea.imm_offset, ea.imm_size)}
        fields_b = {"disp": (eb.disp_offset, eb.disp_size), "imm": (eb.imm_offset, eb.imm_size)}
        kinds = {}
        for offset, relocation in relocated.items():
            kind = next((k for k, (o, size) in fields_a.items() if size == 4 and o == offset), None)
            if kind is None or fields_b[kind][1] != 4:
                return False
            kinds[kind] = relocation
        moved = False
        branch = a.group(CS_GRP_JUMP) or a.group(CS_GRP_CALL)
        masked_imm = False
        for x, y in zip(a.operands, b.operands):
            if x.type != y.type or x.size != y.size:
                return False
            if x.type == X86_OP_REG:
                if x.reg != y.reg:
                    return False
            elif x.type == X86_OP_IMM:
                if "imm" in kinds:
                    continue
                if branch and not 0 <= x.imm <= len(self.function.code):
                    # A direct branch out of the function without a relocation (ML resolves one to
                    # another routine of its object): the original must reach the same offset.
                    if x.imm != y.imm:
                        return False
                    masked_imm = True
                elif branch:
                    branches.append((x.imm, y.imm, a.address, True))
                    masked_imm = True
                elif x.imm != y.imm:
                    return False
            elif x.type == X86_OP_MEM:
                if (x.mem.segment, x.mem.base, x.mem.index, x.mem.scale) != (y.mem.segment, y.mem.base, y.mem.index, y.mem.scale):
                    return False
                if "disp" in kinds:
                    continue
                if x.mem.base == X86_REG_EBP and x.mem.disp < 0 and y.mem.disp < 0:
                    self.slots.append((x.mem.disp, y.mem.disp))
                    moved = moved or x.mem.disp != y.mem.disp
                elif x.mem.disp != y.mem.disp:
                    return False
        # The encodings: equal outside the relocated fields and a branch's displacement, or, where
        # a slot moved, outside the displacement and the ModRM byte's mod bits (disp8 or disp32).
        ba, bb = bytearray(a.bytes), bytearray(b.bytes)
        for kind in kinds:
            ba[fields_a[kind][0] : fields_a[kind][0] + 4] = bb[fields_b[kind][0] : fields_b[kind][0] + 4] = b"\0\0\0\0"
        if masked_imm:
            if ea.imm_size != eb.imm_size and not (ea.imm_size == 0 or eb.imm_size == 0):
                return False
            for buf, (o, size) in ((ba, fields_a["imm"]), (bb, fields_b["imm"])):
                if size:
                    buf[o : o + size] = b"\0" * size
        if moved:
            ma, mb = ea.modrm_offset, eb.modrm_offset
            if ma != mb or ba[:ma] != bb[:mb] or (ba[ma] ^ bb[mb]) & 0x3F:
                return False
            if bytes(ba[ea.disp_offset + ea.disp_size :]) != bytes(bb[eb.disp_offset + eb.disp_size :]):
                return False
        elif ba != bb:
            return False
        for kind, relocation in kinds.items():
            (oa, _), (ob, _) = fields_a[kind], fields_b[kind]
            self.target(relocation, a.bytes[oa : oa + 4], b.bytes[ob : ob + 4], b.address + b.size, branches, a.address, branch)
        return True

    @staticmethod
    def slot_sized(a, b):
        """Two instructions whose sizes may differ by a moved slot's displacement (disp8/disp32)."""
        return a.encoding.disp_size != b.encoding.disp_size and a.size - a.encoding.disp_size == b.size - b.encoding.disp_size

    def target(self, relocation, ours, theirs, end, branches, where=0, code_target=False):
        """Check a relocated field: the original's must hold the address of the symbol ours names."""
        symbol, kind = relocation
        addend = struct.unpack("<i", bytes(ours))[0]
        value = struct.unpack("<I", bytes(theirs))[0]
        if kind == IMAGE_REL_I386_REL32:
            value = (self.address + end + value) & 0xFFFFFFFF
        elif kind != IMAGE_REL_I386_DIR32:
            raise Difference("+%#x: relocation type %d" % (where, kind))
        function = self.function
        if symbol.section == function.symbol.section and symbol.section > 0:
            offset = symbol.value + addend - function.start
            other_function = symbol.kind == 0x20 and symbol is not function.symbol
            if 0 <= offset <= len(function.code) and (symbol.storage != IMAGE_SYM_CLASS_EXTERNAL or symbol is function.symbol) and not other_function:
                branches.append((offset, value - self.address, where, code_target))
                return
            if other_function and self.annotations.address_of(symbol.name) is None:
                # A static function of the unit no annotation names (a MASM object's helper): where
                # the object's layout puts it, if the original's agrees; otherwise unverified.
                if value != (self.address + offset) & 0xFFFFFFFF:
                    self.unverified.append(symbol.name)
                return
        expected = self.annotations.address_of(symbol.name)
        if expected is not None:
            expected = (expected + addend) & 0xFFFFFFFF
            if expected != value and self.thunk(value) != expected:
                raise Difference("+%#x: refers to %s+%d (%#x), the original's to %#x" % (where, symbol.name, addend, expected, value))
            return
        if symbol.section > 0:
            data = self.obj.data_at(symbol, addend)
            if data is not None and len(data):
                if self.image.at(value, len(data)) != data:
                    raise Difference("+%#x: %s holds other data than the original's %#x" % (where, symbol.name, value))
                return
        self.unverified.append(symbol.name)

    def thunk(self, address):
        """Where a `jmp rel32` at `address` goes (an incremental link's thunk), or None."""
        data = self.image.at(address, 5)
        if data[:1] != b"\xe9":
            return None
        return (address + 5 + struct.unpack("<i", data[1:5])[0]) & 0xFFFFFFFF
