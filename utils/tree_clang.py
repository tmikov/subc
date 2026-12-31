"""
tree_clang.py - Clang's side of utils/compare-trees.py: reads what `clang -ast-dump=json` writes, as
it comes and one declaration of the file scope at a time, and brings each to the nodes that subc's
dump of the trees has (src/TreeDump.h), so that the two can be compared key by key.

DeclarationReader finds the declarations by the indentation of the lines, and drops the places and
what is under an OpaqueValueExpr (the operand of `a ?: b` once more) before anything is parsed.
Converter makes the nodes. Whatever it changes or leaves out is in one of the tables here; a field
or a kind of node that is in none makes the node `unknown`, which is a difference.

Not a program. It needs Python 3.8 or later.
"""

import json
import re
import sys
from collections import namedtuple
from fractions import Fraction

from reference_compilers import StreamError, StreamLimits


class TreeError(Exception):
    """Why an output cannot be read: it is malformed, it ends too early or a limit is reached."""


# The versions of Clang whose differences from subc are measured: the major ones of LLVM's, and
# Apple's, which counts its own. Apple's 21 is not LLVM's 21.
APPLE_21 = "apple-21"
KNOWN_CLANGS = (18, 23, APPLE_21)
# Those that have what LLVM's got after 18.
NEW = (23, APPLE_21)

# A type as it is written, without its outermost sugar, and, of Clang's, the id of the typedef name
# it is, or None.
Type = namedtuple("Type", "text desugared alias")


class Node:
    """A node of either tree."""

    __slots__ = ("kind", "keys", "kids", "attrs", "previous", "unknown", "repeats")

    def __init__(self, kind):
        self.kind = kind  # Clang's name of it, `null` for a child that is not there
        self.keys = {}  # {key of src/TreeDump.h: its value}: a str, an int or a Type
        self.kids = []
        self.attrs = []  # those of a declaration or an AttributedStmt, in no order
        self.previous = None  # of a declaration of Clang's: the id of the one before it
        self.unknown = []  # what is in it that no table has
        # Of a list of Clang's: whether it has the same items as the one before it, as that of each
        # element of a GNU range has.
        self.repeats = False


# ---------------------------------------------------------------------------------------------
# Reading


class TreeLimits(StreamLimits):
    """The limits of the reader: those of the output, and for each declaration."""

    def __init__(self, output=2 * 1000 ** 3, raw=1000 ** 3, kept=64 * 1000 ** 2, levels=4900):
        super().__init__(output=output, line=kept)
        self.raw = raw  # bytes of its text
        self.kept = kept  # bytes of what is parsed of it
        self.levels = levels  # nodes in each other


# The nesting of json.loads() is limited by this in some versions of Python; the walks over the
# result do not recurse.
RECURSION = 20000


class DeclarationReader:
    """Reads the output of Clang. A declaration of the file scope starts at a line `    {` and ends
    at `    }`; each level of nodes is four spaces deeper."""

    def __init__(self, path, limits):
        """path is the name of the file Clang was given, which no line marker in it has."""
        self.path = path
        self.limits = limits
        # The presumed file of the last place written: Clang writes it only when it changes.
        self.file = path
        self.kept = []  # the lines kept of the declaration being read

    def name(self):
        """What to call the declaration being read."""
        kind, name = None, None
        for line in self.kept:
            key, _, value = line.rstrip(b",").partition(b": ")
            if key == b'"kind"' and kind is None:
                kind = value.strip(b'"').decode(errors="replace")
            elif key == b'"name"':
                name = value.strip(b'"').decode(errors="replace")
            if name or key == b'"inner"':
                break
        return " ".join(x for x in (kind, name) if x) or "without a kind"

    def declarations(self, lines):
        """Yield (the presumed file, None if it has no place, the parsed JSON) of each declaration
        of the file scope; at the end the output is known to be complete. Raises TreeError."""
        sys.setrecursionlimit(max(sys.getrecursionlimit(), RECURSION))
        lines = iter(lines)
        first = next(lines, None)
        if first is None:
            raise TreeError("no output")
        header = []
        if first == b"{":
            for line in lines:
                if line == b'  "inner": [':
                    break
                header.append(line)
        if b'  "kind": "TranslationUnitDecl",' not in header:
            raise TreeError("the output does not begin with a translation unit")
        more = True
        while more:
            if next(lines, None) != b"    {":
                raise TreeError("the output is cut off or malformed: no declaration where one is "
                                "expected")
            try:
                file, more = self.read(lines)
                yield file, self.parse()
            except StreamError as e:
                raise StreamError(f"{e}, in the declaration {self.name()}") from None
        if next(lines, None) != b"  ]" or next(lines, None) != b"}":
            raise TreeError("the output is cut off or malformed: the translation unit is not "
                            "closed")
        if next(lines, None) is not None:
            raise TreeError("there is text after the translation unit")

    def read(self, lines):
        """Read the lines of a declaration after its first one into self.kept. Return (its presumed
        file, whether another one follows)."""
        limits, kept = self.limits, [b"{"]
        self.kept = kept
        raw = size = 0
        deepest = 4 * limits.levels
        file, located = None, False
        closing = None  # how the line starts that ends what is being dropped
        opaque = None  # the indentation of an OpaqueValueExpr that is not closed
        before = b""
        for line in lines:
            raw += len(line) + 1
            if raw > limits.raw:
                raise TreeError(f"over the limit of the text of a declaration ({limits.raw} "
                                f"bytes): {self.name()}")
            if closing is not None:
                if line.startswith(closing):
                    if closing == b"      }" and not located:
                        file, located = self.file, True
                    if closing[-1:] == b"}":
                        kept.append(b'"at":0,' if line[-1:] == b"," else b'"at":0')
                    else:
                        kept.append(b'"inner":[]' + line[len(closing):])
                    closing = None
                elif b'ile": "' in line:
                    self.place(line, before)
                before = line
                continue
            text = line.lstrip()
            if line[:6] != b"      ":
                if text not in (b"}", b"},") or len(line) - len(text) != 4:
                    raise TreeError("the output is malformed: a line that is not in the "
                                    f"declaration {self.name()}")
                kept.append(b"}")
                return file, text == b"},"
            if text[:9] == b'"range": ' or text[:7] == b'"loc": ':
                if text[-1:] == b"{":
                    closing = line[:len(line) - len(text)] + b"}"
                else:  # it has none
                    located = located or line[:12] == b'      "loc":'
                    kept.append(b'"at":0,' if text[-1:] == b"," else b'"at":0')
                continue
            if opaque is not None and len(line) - len(text) <= len(opaque):
                if text == b'"inner": [' and line.startswith(opaque):
                    closing, opaque = opaque + b"]", None
                    continue
                if len(line) - len(text) < len(opaque):
                    opaque = None
            if text == b"{" and len(line) - len(text) > deepest:
                raise TreeError(f"over the limit of the nesting ({limits.levels} levels): "
                                f"{self.name()}")
            if text == b'"kind": "OpaqueValueExpr",':
                opaque = line[:len(line) - len(text)]
            kept.append(text)
            size += len(text)
            if size > limits.kept:
                raise TreeError(f"over the limit of what is kept of a declaration ({limits.kept} "
                                f"bytes): {self.name()}")
        raise TreeError(f"the output is cut off in the declaration {self.name()}")

    def place(self, line, before):
        """Follow a line with the presumed or the real name of a file. The line after `offset` has
        the real one, which is always that of the input; that of an includer is not one of the
        place."""
        key, _, value = line.strip().rstrip(b",").partition(b": ")
        if key == b'"presumedFile"':
            self.file = json.loads(value)
        elif key == b'"file"' and b'"offset": ' in before:
            if json.loads(value) != self.path:
                raise TreeError(f"a place in another file, {value.decode(errors='replace')}")

    def parse(self):
        """The JSON of the lines kept."""
        try:
            return json.loads(b"".join(self.kept))
        except RecursionError:
            raise TreeError("over the nesting that this Python parses, below the limit of "
                            f"{self.limits.levels} levels: {self.name()}") from None
        except ValueError as e:
            raise TreeError(f"malformed JSON in the declaration {self.name()}: {e}") from None


# ---------------------------------------------------------------------------------------------
# Values

# Each format of floating values: the bits of its precision and of its exponent, the bytes of its
# encoding, and whether the leading bit is in that.
HALF = (11, 5, 2, False)
SINGLE = (24, 8, 4, False)
DOUBLE = (53, 11, 8, False)
X87 = (64, 15, 10, True)
QUAD = (113, 15, 16, False)

FORMATS = {"_Float16": HALF, "__fp16": HALF, "float": SINGLE, "double": DOUBLE,
           "__float128": QUAD, "_Float128": QUAD}
LONG_DOUBLES = {"x86_64-linux-gnu": X87, "x86_64-apple-macos": X87, "aarch64-linux-gnu": QUAD,
                "arm64-apple-macos": DOUBLE}


def format_of(type_text, target):
    """The format of the floating type, or None."""
    return LONG_DOUBLES[target] if type_text == "long double" else FORMATS.get(type_text)


def encode_float(text, form):
    """The encoding, in hexadecimal, of a literal as Clang writes it: a decimal number that tells
    the value from its neighbours, or `+Inf`. It is rounded to the nearest, ties to even."""
    precision, exponent_bits, size, explicit = form
    bias = (1 << (exponent_bits - 1)) - 1
    infinite = (1 << exponent_bits) - 1
    if text == "+Inf":
        exponent, digits = infinite, 1 << (precision - 1)
    else:
        value = Fraction(text)
        if value < 0:
            raise ValueError(text)
        if value == 0:
            return "0" * (2 * size)
        # The unit in the last place is 2 ** unit; first guess it, then correct the guess.
        unit = value.numerator.bit_length() - value.denominator.bit_length() - precision
        while value >= Fraction(2) ** (unit + precision):
            unit += 1
        unit = max(unit, 2 - bias - precision)
        digits = round(value / Fraction(2) ** unit)
        if digits == 1 << precision:
            digits, unit = digits >> 1, unit + 1
        exponent = unit + bias + precision - 1 if digits >> (precision - 1) else 0
        if exponent >= infinite:
            exponent, digits = infinite, 1 << (precision - 1)
    if not explicit:
        digits &= (1 << (precision - 1)) - 1
        precision -= 1
    return f"{exponent << precision | digits:0{2 * size}x}"


# What a string literal is made of, after its prefix and between its quotes. Clang closes and opens
# it again where a hexadecimal escape would go on.
STRING_RE = re.compile(r'\\(?P<octal>[0-7]{3})|\\x(?P<hex>[0-9A-F]+)|\\u(?P<u>[0-9A-F]{4})'
                       r'|\\U(?P<U>[0-9A-F]{8})|\\(?P<c>[abfnrtv\\"\'?])|(?P<cut>"")'
                       r'|(?P<plain>[^\\"])')
ESCAPES = {"a": 7, "b": 8, "f": 12, "n": 10, "r": 13, "t": 9, "v": 11}


def decode_string(text):
    """(the prefix, the list of the code units) of a string literal as Clang writes it."""
    m = re.fullmatch(r'(u8|[LuU]?)"(.*)"', text, re.DOTALL)
    if not m:
        raise ValueError(text)
    prefix, body = m.groups()
    units, end = [], 0
    while end < len(body):
        m = STRING_RE.match(body, end)
        if not m:
            raise ValueError(text)
        end = m.end()
        what, part = m.lastgroup, m.group(m.lastgroup)
        if what == "cut":
            continue
        if what == "octal":
            unit = int(part, 8)
        elif what in ("hex", "u", "U"):
            unit = int(part, 16)
        elif what == "c":
            unit = ESCAPES.get(part) or ord(part)
        else:
            unit = ord(part)
        if unit > 0xffff and prefix == "u":
            unit -= 0x10000
            units.append(0xd800 | unit >> 10)
            unit = 0xdc00 | unit & 0x3ff
        units.append(unit)
    return prefix, units


ARRAY_RE = re.compile(r"\[(\d*)\]")
# An unnamed tag in the text of a type; a name of a file may have brackets and parentheses.
TAG_PLACE_RE = re.compile(r"\((?:unnamed|anonymous)(?: \w+)? at .*?:\d+:\d+\)")


# The start of a type in parentheses that is no declarator.
NESTED_RE = re.compile(r"(?:\b_Atomic|\btypeof ?)\(")


def without_nested(text):
    """The text of a type without what is in `_Atomic(...)` and `typeof (...)`."""
    m = NESTED_RE.search(text)
    while m:
        end, depth = m.end(), 1
        while end < len(text) and depth:
            depth += {"(": 1, ")": -1}.get(text[end], 0)
            end += 1
        text = text[:m.start()] + "T" + text[end:]
        m = NESTED_RE.search(text)
    return text


def array_length(text):
    """The number of elements of an array type, 0 if it is not known, None if it is no array."""
    text = without_nested(TAG_PLACE_RE.sub("", text))
    # Of `int (*[3])(void)` the declarator starts after the pointers in the parentheses.
    start = 0
    for m in re.finditer(r"\((?:\*(?:const|volatile|restrict| )*)+", text):
        if start and m.start() != start:
            break
        start = m.end()
    if not start:
        start = text.find("[")
        if start < 0 or "(" in text[:start]:
            return None
    m = ARRAY_RE.match(text, start)
    return int(m.group(1) or 0) if m else None


# ---------------------------------------------------------------------------------------------
# The kinds of nodes

# What is done with a field: it is the value of a key (as text, a number, a flag that is only there
# if it is true, a type, the text of a type); it is a mark of Clang's own, or says what the rest of
# the node says too (MARK); or the method for the kind reads it (OWN).
TEXT, NUMBER, FLAG, TYPE, SPELLING, MARK, OWN = range(7)

EXPRESSION = {"type": (TYPE, "type"), "valueCategory": (TEXT, "category")}
DECLARATION = {"isUsed": (MARK, None), "isReferenced": (MARK, None), "mangledName": (MARK, None),
               "parentDeclContextId": (MARK, None), "previousDecl": (OWN, None),
               "isImplicit": (OWN, None)}
NAMED = {**DECLARATION, "name": (TEXT, "name")}
VALUE = {**NAMED, "type": (TYPE, "type")}
STORED = {**VALUE, "storageClass": (TEXT, "storage"), "inline": (FLAG, "inline")}

# {kind: {field: (what is done with it, the key)}}, besides `id`, `kind` and `inner`.
FIELDS = {
    # Statements
    "CompoundStmt": {"fpoptions": (OWN, None)},
    "DeclStmt": {},
    "NullStmt": {},
    "BreakStmt": {},
    "ContinueStmt": {},
    "IfStmt": {"hasElse": (OWN, None)},
    "WhileStmt": {},
    "DoStmt": {},
    "ForStmt": {},
    "SwitchStmt": {},
    "CaseStmt": {"isGNURange": (OWN, None)},
    "DefaultStmt": {},
    "LabelStmt": {"name": (TEXT, "name"), "declId": (NUMBER, "label")},
    "GotoStmt": {"targetLabelDeclId": (NUMBER, "label")},
    "ReturnStmt": {},
    "AttributedStmt": {},
    # Expressions
    "IntegerLiteral": {**EXPRESSION, "value": (NUMBER, "value")},
    "CharacterLiteral": {**EXPRESSION, "value": (OWN, None)},
    "FloatingLiteral": {**EXPRESSION, "value": (OWN, None)},
    "StringLiteral": {**EXPRESSION, "value": (OWN, None)},
    "PredefinedExpr": {**EXPRESSION, "name": (TEXT, "name")},
    "DeclRefExpr": {**EXPRESSION, "referencedDecl": (OWN, None),
                    "nonOdrUseReason": (MARK, None)},
    "ParenExpr": EXPRESSION,
    "UnaryOperator": {**EXPRESSION, "opcode": (TEXT, "op"), "isPostfix": (FLAG, "postfix"),
                      "canOverflow": (MARK, None)},
    "BinaryOperator": {**EXPRESSION, "opcode": (TEXT, "op")},
    "CompoundAssignOperator": {**EXPRESSION, "opcode": (TEXT, "op"),
                               "computeLHSType": (SPELLING, "compute"),
                               "computeResultType": (OWN, None)},
    "ConditionalOperator": EXPRESSION,
    "BinaryConditionalOperator": EXPRESSION,
    "OpaqueValueExpr": EXPRESSION,
    "ImplicitCastExpr": {**EXPRESSION, "castKind": (TEXT, "cast"),
                         "isPartOfExplicitCast": (MARK, None)},
    "CStyleCastExpr": {**EXPRESSION, "castKind": (TEXT, "cast")},
    "UnaryExprOrTypeTraitExpr": {**EXPRESSION, "name": (TEXT, "name"),
                                 "argType": (SPELLING, "argtype")},
    "ArraySubscriptExpr": EXPRESSION,
    "MemberExpr": {**EXPRESSION, "name": (TEXT, "name"), "isArrow": (FLAG, "arrow"),
                   "referencedMemberDecl": (NUMBER, "decl"), "nonOdrUseReason": (MARK, None)},
    "CallExpr": EXPRESSION,
    "AtomicExpr": {**EXPRESSION, "name": (TEXT, "name")},
    "GenericSelectionExpr": EXPRESSION,
    # Clang's has no kind.
    "Association": {"associationKind": (OWN, None), "selected": (FLAG, "selected")},
    "ChooseExpr": EXPRESSION,
    "OffsetOfExpr": EXPRESSION,
    "TypeTraitExpr": EXPRESSION,
    "VAArgExpr": EXPRESSION,
    "CompoundLiteralExpr": EXPRESSION,
    "UnresolvedLookupExpr": {**EXPRESSION, "name": (TEXT, "name"), "usesADL": (MARK, None),
                             "lookups": (OWN, None)},
    "ConstantExpr": {**EXPRESSION, "value": (OWN, None)},
    "ExprWithCleanups": EXPRESSION,
    "MaterializeTemporaryExpr": {**EXPRESSION, "storageDuration": (MARK, None)},
    # Initializers
    "InitListExpr": {**EXPRESSION, "field": (OWN, None), "array_filler": (OWN, None)},
    "ImplicitValueInitExpr": EXPRESSION,
    "NoInitExpr": EXPRESSION,
    "DesignatedInitUpdateExpr": EXPRESSION,
    # Declarations
    # `nrvo` is a mark for the code that is generated: the object is that of the caller.
    "VarDecl": {**STORED, "tls": (OWN, None), "init": (OWN, None), "nrvo": (MARK, None)},
    "FunctionDecl": {**STORED, "variadic": (MARK, None)},
    "ParmVarDecl": STORED,
    "TypedefDecl": VALUE,
    "RecordDecl": {**NAMED, "tagUsed": (TEXT, "tag"), "completeDefinition": (FLAG, "complete")},
    "EnumDecl": {**NAMED, "fixedUnderlyingType": (SPELLING, "underlying")},
    "FieldDecl": {**VALUE, "isBitfield": (OWN, None)},
    "EnumConstantDecl": VALUE,
    "StaticAssertDecl": DECLARATION,
    # The name that Clang gives to a member of an anonymous one; none is compared.
    "IndirectFieldDecl": {**DECLARATION, "name": (MARK, None)},
}

# The fields of the nodes of types, whatever their kind: subc's dump has their texts alone.
TYPE_FIELDS = {"id", "kind", "at", "type", "inner", "decl", "cc", "size", "numElements",
               "qualifiers", "isTagOwned", "ownedTagDecl", "isVariablyModified", "variadic",
               "noreturn", "regParm", "sizeModifier", "indexTypeQualifiers"}

# What Clang has as the type of the name of overloaded functions.
OVERLOADED = "<overloaded function type>"
# The integer types of an enumerator whose value may not fit; their widths are the same on every
# target.
INTEGER_WIDTHS = {"int": 32, "long": 64, "long long": 64, "__int128": 128}

# The attributes whose class in Clang is not named as the attribute.
ATTRIBUTES = {"RestrictAttr": "malloc", "AsmLabelAttr": "asm",
              "AnyX86NoCallerSavedRegistersAttr": "nocallersavedregisters",
              "NoProfileFunctionAttr": "noprofileinstrumentfunction",
              "ObjCNSObjectAttr": "nsobject", "OptimizeNoneAttr": "optnone",
              "ReadOnlyPlacementAttr": "enforcereadonlyplacement",
              "X86ForceAlignArgPointerAttr": "forcealignargpointer",
              "XRayInstrumentAttr": "xrayalwaysinstrument"}
# {class: (field, key)}: the arguments Clang shows and subc's dump has, but for `cleanup`.
ATTRIBUTE_ARGUMENTS = {"AliasAttr": ("aliasee", "argument"),
                       "DeprecatedAttr": ("message", "argument"),
                       "UnavailableAttr": ("message", "argument"),
                       "SectionAttr": ("section_name", "argument"),
                       "TLSModelAttr": ("tls_model", "argument")}

# The operands of an AtomicExpr, by their number, in the order of the source.
ATOMIC_ORDERS = {1: (0,), 2: (0, 1), 3: (0, 2, 1), 4: (0, 2, 3, 1), 5: (0, 2, 4, 1, 3),
                 6: (0, 2, 4, 5, 1, 3)}

# The nodes that stand for their only child.
WRAPPERS = ("ConstantExpr", "ExprWithCleanups", "MaterializeTemporaryExpr")
HOLES = ("ImplicitValueInitExpr", "NoInitExpr")


def is_type(j):
    """Whether a node of Clang's is one of a type."""
    return j.get("kind", "").endswith("Type")


def is_attribute(j):
    """Whether a node of Clang's is an attribute."""
    return j.get("kind", "").endswith("Attr")


def address(text):
    """An id of Clang's as a number."""
    return int(text, 16)


def type_of(t):
    """The Type of an object of Clang's; a newline in its text, of a statement in a `typeof`, is a
    space."""
    if len(t) > 1 and not t.keys() <= {"qualType", "desugaredQualType", "typeAliasDeclId"}:
        raise ValueError("an unknown field in a type")
    text = t["qualType"].replace("\n", " ")
    alias = t.get("typeAliasDeclId")
    return Type(text, t.get("desugaredQualType", text).replace("\n", " "),
                address(alias) if alias else None)


def check_reference(j):
    """Fail unless what a node of Clang's has of a declaration that it is about, or of a type, has
    only what the script knows."""
    if j.keys() - {"id", "kind", "name", "type"}:
        raise ValueError("an unknown field in a reference")
    if "type" in j:
        type_of(j["type"])


def constant_in(j):
    """The value of the ConstantExpr that j is, maybe under conversions, or None if there is none.
    Raises ValueError if it is no integer."""
    while j.get("kind") == "ImplicitCastExpr" and len(j["inner"]) == 1:
        j = j["inner"][0]
    if j.get("kind") != "ConstantExpr" or "value" not in j:
        return None
    return int({"false": "0", "true": "1"}.get(j["value"], j["value"]))


def wrapped_in(j):
    """(j without the ConstantExprs around it, what these are but for their ids): outside of a
    function each element of the list of a compound literal has one."""
    around = []
    while j.get("kind") == "ConstantExpr" and len(j.get("inner", [])) == 1:
        around.append({k: v for k, v in j.items() if k not in ("id", "inner")})
        j = j["inner"][0]
    return j, around


def same_tree(x, y, copied=()):
    """Whether two nodes with all that is in them, known or not, are the same nodes, written twice;
    those of the kinds in copied may be copies, with an id of their own."""
    todo = [(x, y)]
    while todo:
        x, y = todo.pop()
        if x == y:
            continue
        free = {"at", "inner", "array_filler"} | ({"id"} if x.get("kind") in copied else set())
        if x.keys() != y.keys() or any(x[f] != y[f] for f in x.keys() - free):
            return False
        for field in ("inner", "array_filler"):
            left, right = x.get(field, []), y.get(field, [])
            if len(left) != len(right):
                return False
            todo += zip(left, right)
    return True


def same_element(x, y):
    """Whether two elements of a list after each other are one entry: they have one node, maybe
    each under a conversion of its own, or both are not written. Only the first one is made a node,
    so nothing in the other one may differ but its id and its place."""
    (x, around_x), (y, around_y) = wrapped_in(x), wrapped_in(y)
    return around_x == around_y and \
        same_tree(x, y, ("ImplicitCastExpr",) + (HOLES if x["kind"] in HOLES else ()))


def wrapped(value, name):
    """A value as one of the integer type with that name, or as it is for another type."""
    width = INTEGER_WIDTHS.get(name.replace("unsigned ", ""))
    if width is None:
        return value
    value &= (1 << width) - 1
    return value - (1 << width) if value >> width - 1 and not name.startswith("unsigned ") \
        else value


def has_bound(j):
    """Whether there is an array of variable length in a node of a type of Clang's."""
    todo = [j]
    while todo:
        j = todo.pop()
        if j and j.get("kind") == "VariableArrayType":
            return True
        todo += j.get("inner", []) if j else []
    return False


def same_items(x, y):
    """Whether two nodes of Clang's are lists of the same nodes, or updates with such lists: Clang
    copies the list that a GNU range gives to each element, with the lists in it and the conversions
    of whole structures, but nothing else, and fills each copy with holes."""
    (x, around_x), (y, around_y) = wrapped_in(x), wrapped_in(y)
    lists = ("InitListExpr", "DesignatedInitUpdateExpr")
    return around_x == around_y and x["kind"] in lists and \
        same_tree(x, y, lists + HOLES + ("ImplicitCastExpr",))


class Converter:
    """Makes the nodes of Clang's trees."""

    def __init__(self, target, version, count_rule, count_hidden):
        """target is one of reference_compilers.TARGETS, version one of KNOWN_CLANGS.
        count_rule(name) is told of each use of a rule of tree_compare.RULES that is about what is
        not made a node; count_hidden(text) of each thing left out that subc's dump does not
        have."""
        self.target = target
        self.version = version
        self.count_rule = count_rule
        self.count_hidden = count_hidden
        self.made = 0  # the nodes made, with the attributes, of the declaration being converted
        self.after = []  # the tags in what tree() makes that are to be moved after it
        self.in_function = False
        self.jobs = []

    def convert(self, j):
        """[(node, the nodes made for it)]: of a declaration of the file scope, then of the tags
        that are declared in the values of its enumerators; of a `;` alone nothing."""
        if j.get("kind") == "EmptyDecl" and j.keys() <= {"id", "kind", "at"}:
            self.count_rule("empty-declaration")
            return []
        self.in_function = j.get("kind") == "FunctionDecl"
        res, todo = [], [j]
        while todo:
            self.made, self.after = 0, []
            node = self.tree(todo.pop(0))
            res.append((node, self.made))
            todo = self.after + todo
        return res

    def tree(self, j):
        """The node of j with all that is in it; without recursion."""
        holder = Node("")
        holder.kids = [None]
        self.jobs = [(j, holder, 0, None)]
        while self.jobs:
            j, parent, index, keys = self.jobs.pop()
            node = parent.kids[index] = self.node(j)
            if keys:
                node.repeats = keys.pop("repeats", False)
                node.keys.update(keys)
        return holder.kids[0]

    def children(self, node, js, keys=None):
        """Have the nodes of js, None for one that is not there, made as the children of node; the
        first of them has the index len(node.kids). keys are more keys for each."""
        start = len(node.kids)
        node.kids += [None] * len(js)
        for i in reversed(range(len(js))):  # the first one is made first
            self.jobs.append((js[i], node, start + i, keys[i] if keys else None))

    def node(self, j):
        """The node of j alone, its children being jobs."""
        while j and j.get("kind") in WRAPPERS:
            j = self.unwrapped(j)
        self.made += 1
        if not j:
            return Node("null")
        kind = "Association" if "associationKind" in j else j.get("kind", "without a kind")
        node = Node(kind)
        fields = FIELDS.get(kind)
        if fields is None:
            node.unknown.append(f"node {kind}")
            return node
        try:
            for field, value in j.items():
                if field in ("id", "kind", "inner", "at"):
                    continue
                action, key = fields.get(field, (None, None))
                if action is None:
                    node.unknown.append(f"field {field}")
                elif action not in (MARK, OWN):
                    self.key(node, action, key, value)
            own = getattr(self, kind, None)
            inner = j.get("inner", [])
            if own:
                own(node, j, inner)
            else:
                self.children(node, inner)
        except (AttributeError, KeyError, IndexError, TypeError, ValueError) as e:
            node.unknown.append(f"form ({type(e).__name__}: {e})")
        return node

    def type_node(self, node, j):
        """Look at a node of a type alone, which is in node, as left_out() does."""
        node.unknown += [f"field {f}" for f in j if f not in TYPE_FIELDS]
        type_of(j["type"])
        for field in ("decl", "ownedTagDecl"):
            if field in j:
                check_reference(j[field])

    def left_out(self, node, js):
        """Look at the nodes js, which are in node and are not made as they are not compared: what
        nobody knows in them is unknown in node."""
        reader = Converter(self.target, self.version, lambda name: None, lambda text: None)
        todo = list(js)
        while todo:
            j = todo.pop()
            if not j:
                continue
            if is_type(j):
                self.type_node(node, j)
                todo += j.get("inner", [])
                continue
            if is_attribute(j):
                j = {f: v for f, v in j.items() if f not in ("implicit", "inherited")}
                trees = [reader.attribute(j)]
            else:
                trees = [reader.tree(j)]
            while trees:
                made = trees.pop()
                node.unknown += made.unknown
                trees += made.attrs + made.kids

    def spelling(self, value, what):
        """The text alone of a type, of what."""
        t = type_of(value)
        if t.desugared != t.text:
            self.count_hidden(f"the desugared type of {what}")
        return t.text

    def key(self, node, action, key, value):
        """Set a key of node from the value of a field."""
        if action == TEXT:
            node.keys[key] = value
        elif action == NUMBER:
            node.keys[key] = int(value, 0)
        elif action == TYPE:
            node.keys[key] = type_of(value)
        elif action == SPELLING:
            node.keys[key] = self.spelling(value, "an enumeration" if key == "underlying"
                                           else f"the operand of a {node.kind}")
        elif value is True:
            node.keys[key] = "1"
        elif value is not False:
            raise ValueError(f"{key} {value}")

    def unwrapped(self, j):
        """What a wrapper stands for."""
        kind = j["kind"]
        inner = j.get("inner", [])
        known = set(FIELDS[kind]) | {"id", "kind", "inner", "at"}
        if len(inner) != 1 or set(j) - known or not self.is_around(j, inner[0]) or \
                kind != "ConstantExpr" and self.version not in NEW:
            return {"kind": f"{kind} of an unknown form"}
        if kind == "ConstantExpr":
            self.count_rule("constant-expr")
            if "value" in j:
                self.count_hidden("the value of a ConstantExpr")
        else:
            self.count_rule("struct-value-member")
        return inner[0]

    @staticmethod
    def is_around(j, inner):
        """Whether the wrapper j has the type and the category of what is in it; a temporary object
        is one where that is a value."""
        category = inner.get("valueCategory")
        if j["kind"] == "MaterializeTemporaryExpr" and category == "prvalue":
            category = "xvalue"
        return j.get("type") == inner.get("type") and j.get("valueCategory") == category

    def attributes(self, node, inner):
        """Give node the attributes in inner, a list, but for those that are implicit or inherited;
        return the rest of it."""
        rest = []
        for j in inner:
            if j and is_attribute(j):
                # That of a pragma is implicit too.
                if j.get("implicit") and j["kind"] != "LoopHintAttr" or j.get("inherited"):
                    self.left_out(node, [j])
                else:
                    node.attrs.append(self.attribute(j))
            else:
                rest.append(j)
        return rest

    def attribute(self, j):
        """The node of an attribute."""
        kind = j["kind"]
        self.made += 1
        node = Node("Attr")
        node.keys["name"] = ATTRIBUTES.get(kind) or kind[:-len("Attr")].lower()
        try:
            self.arguments(node, j, kind)
        except (AttributeError, KeyError, IndexError, TypeError, ValueError) as e:
            node.unknown.append(f"form ({type(e).__name__}: {e})")
        return node

    def arguments(self, node, j, kind):
        """Give the node of the attribute j the keys for what its kind has besides the name."""
        known = {"id", "kind", "at", "inner"} | ({"implicit"} if kind == "LoopHintAttr" else set())
        expressions = [i for i in j.get("inner", []) if i]  # {} for `aligned` alone
        if kind in ATTRIBUTE_ARGUMENTS:
            field, key = ATTRIBUTE_ARGUMENTS[kind]
            known.add(field)
            if field in j:
                node.keys[key] = j[field]
        elif kind == "CleanupAttr":
            known.add("cleanup_function")
            function = j["cleanup_function"]
            if set(function) != {"id", "kind", "name", "type"} or \
                    function["kind"] != "FunctionDecl":
                node.unknown.append("cleanup_function")
            check_reference(function)
            node.keys["function"] = function["name"]
            node.keys["decl"] = address(function["id"])
        elif kind == "VisibilityAttr":
            known.add("visibility")
            self.count_hidden("the argument of a `visibility`")
        elif kind == "AlignedAttr":
            if expressions:
                node.keys["value"] = constant_in(expressions[0])
                if node.keys["value"] is None or len(expressions) > 1:
                    node.unknown.append("alignment")
        elif expressions:
            self.count_hidden(f"the expressions in a `{node.keys['name']}`")
        if expressions and (kind in ATTRIBUTE_ARGUMENTS or
                            kind in ("CleanupAttr", "VisibilityAttr")):
            node.unknown.append("expression")
        node.unknown += [f"field {f}" for f in j if f not in known]
        self.left_out(node, expressions)

    # The kinds that need more than FIELDS: each method is called with the node, its JSON and what
    # is in `inner`.

    # pylint: disable=invalid-name,missing-function-docstring,unused-argument

    def expect(self, inner, *counts):
        """Fail unless the number of children is one of counts."""
        if len(inner) not in counts:
            raise ValueError(f"{len(inner)} children")

    def CompoundStmt(self, node, j, inner):
        if "fpoptions" in j:
            self.count_hidden("the floating-point pragmas of a block")
        self.children(node, inner)

    def IfStmt(self, node, j, inner):
        self.expect(inner, 3 if j.get("hasElse") else 2)
        self.children(node, inner + [None] * (3 - len(inner)))

    def ForStmt(self, node, j, inner):
        self.expect(inner, 5)
        if inner[1]:
            raise ValueError("a declaration in the condition")
        self.children(node, inner[:1] + inner[2:])

    def CaseStmt(self, node, j, inner):
        self.expect(inner, 3 if j.get("isGNURange") else 2)
        value = constant_in(inner[0])
        if value is not None:
            node.keys["constant"] = value
        self.children(node, inner if len(inner) == 3 else [inner[0], None, inner[1]])

    def LabelStmt(self, node, j, inner):
        self.children(node, self.attributes(node, inner))

    def ReturnStmt(self, node, j, inner):
        self.expect(inner, 0, 1)
        self.children(node, inner or [None])

    def AttributedStmt(self, node, j, inner):
        self.children(node, self.attributes(node, inner))

    def CharacterLiteral(self, node, j, inner):
        self.expect(inner, 0)
        # The 32 bits of the value, without a sign.
        value = j["value"]
        if not 0 <= value < 1 << 32:
            raise ValueError(value)
        node.keys["value"] = wrapped(value, node.keys["type"].desugared)

    def FloatingLiteral(self, node, j, inner):
        self.expect(inner, 0)
        form = format_of(re.sub(r"\b(?:const|volatile) ", "", node.keys["type"].desugared),
                         self.target)
        if form is None:
            raise ValueError("a type without a format")
        node.keys["bits"] = encode_float(j["value"], form)

    def StringLiteral(self, node, j, inner):
        self.expect(inner, 0)
        prefix, units = decode_string(j["value"])
        node.keys["units"] = " ".join(f"{u:02x}" for u in units)
        if prefix:
            node.keys["prefix"] = prefix

    def DeclRefExpr(self, node, j, inner):
        self.expect(inner, 0)
        decl = j["referencedDecl"]
        check_reference(decl)
        node.keys["decl"] = address(decl["id"])
        node.keys["declkind"] = decl["kind"]
        node.keys["name"] = decl.get("name", "")
        node.keys["decltype"] = self.spelling(decl["type"], "the declaration of a DeclRefExpr")

    def CompoundAssignOperator(self, node, j, inner):
        result = self.spelling(j["computeResultType"], "the operation of a "
                               "CompoundAssignOperator")
        if result != node.keys["compute"]:
            node.keys["compute"] += f", result {result}"
        self.children(node, inner)

    def BinaryConditionalOperator(self, node, j, inner):
        # The first operand, the value of it as the condition, the same as the second operand, and
        # the last one: the value is the operand's own, in both places.
        self.expect(inner, 4)
        values = []
        for value in inner[1:3]:
            while value.get("kind") == "ImplicitCastExpr":
                if value is inner[1]:
                    self.count_hidden("the conversion of the condition of an `a ?: b`")
                value = value["inner"][0]
            if value.get("kind") != "OpaqueValueExpr":
                raise ValueError(f"{value.get('kind')} where the value of the first operand is")
            values.append(value)
        if values[0] != values[1]:
            raise ValueError("the value of another operand")
        self.left_out(node, inner[1:2])
        self.count_rule("opaque-value")
        self.children(node, [inner[0], inner[2], inner[3]])

    def OpaqueValueExpr(self, node, j, inner):
        # What is in it is the operand once more; the reader has dropped it.
        self.expect(inner, 0)

    def UnresolvedLookupExpr(self, node, j, inner):
        self.expect(inner, 0)
        if node.keys.pop("type")[:2] != (OVERLOADED,) * 2 or node.keys.pop("category") != "lvalue":
            raise ValueError("the type of an overloaded name")
        for function in j.get("lookups", []):
            check_reference(function)
        self.count_hidden("the functions of an overloaded name of which none was chosen")

    def AtomicExpr(self, node, j, inner):
        self.children(node, [inner[i] for i in ATOMIC_ORDERS[len(inner)]])

    def GenericSelectionExpr(self, node, j, inner):
        control = [i for i in inner if "associationKind" not in i]
        if inner[:len(control)] != control or not control:
            raise ValueError("the controlling expression")
        expressions = [i for i in control if not is_type(i)]
        # The expression, with the type it has as a value, or a type alone.
        if len(expressions) > 1 or expressions != control[:-1] and len(control) > 1:
            raise ValueError("the controlling expression")
        self.left_out(node, control[len(expressions):])
        if not expressions:
            node.keys["controltype"] = self.spelling(control[0]["type"],
                                                     "the type in the place of a control")
        self.children(node, (expressions or [None]) + inner[len(control):])

    def Association(self, node, j, inner):
        if j["associationKind"] not in ("case", "default"):
            raise ValueError(f"associationKind {j['associationKind']}")
        if j["associationKind"] == "case":
            if not is_type(inner[0]):
                raise ValueError("an association without a type")
            self.left_out(node, inner[:1])
            node.keys["type"] = type_of(inner[0]["type"])
            inner = inner[1:]
        self.children(node, inner)

    def ChooseExpr(self, node, j, inner):
        self.expect(inner, 3)
        value = constant_in(inner[0])
        if value is None:
            raise ValueError("a condition without a value")
        node.keys["chosen"] = "1" if value else "2"
        self.children(node, inner)

    def TypeTraitExpr(self, node, j, inner):
        if inner:
            if self.version not in NEW or not all(map(is_type, inner)):
                raise ValueError("children")
            self.count_rule("type-trait-types")
            self.left_out(node, inner)

    def InitListExpr(self, node, j, inner):
        if "field" in j:
            field = j["field"]
            if set(field) - {"name"} != {"id", "kind", "type"} or field["kind"] != "FieldDecl":
                raise ValueError("field")
            check_reference(field)
            node.keys["field"] = field["name"]
            node.keys["decl"] = address(field["id"])
        text = node.keys["type"].desugared
        length = 2 if re.match(r"(?:(?:const|volatile) )*_Complex ", text) and len(inner) > 1 \
            else array_length(text)
        if length is None:
            if "array_filler" in j:
                raise ValueError("array_filler of what is no array")
            self.children(node, inner)
            return
        elements = [(i, i, item) for i, item in enumerate(inner)]
        if "array_filler" in j:
            if inner:
                raise ValueError("array_filler beside inner")
            filler, *items = j["array_filler"]
            elements = [(i, i, item) for i, item in enumerate(items)]
            if len(items) < length:
                elements.append((len(items), length - 1, filler))
            elif not any(same_element(filler, wrapped_in(i)[0]) for i in items):
                raise ValueError("a filler that is not one of the elements")
        # Elements after each other are one entry if they have one node or are not written.
        kids, keys = [], []
        for first, last, item in elements:
            if kids and same_element(kids[-1], item):
                keys[-1]["last"] = last
            else:
                kids.append(item)
                keys.append({"first": first, "last": last})
        for i, keys_of_one in enumerate(keys[1:], 1):
            keys_of_one["repeats"] = same_items(kids[i - 1], kids[i])
        self.children(node, kids, keys)

    # Declarations

    def declared(self, node, j):
        """What all declarations have: their number, and the one before it."""
        node.keys["decl"] = address(j["id"])
        node.previous = address(j["previousDecl"]) if "previousDecl" in j else None
        if j.get("isImplicit"):
            raise ValueError("an implicit declaration")

    def VarDecl(self, node, j, inner):
        self.declared(node, j)
        if "tls" in j:
            if j["tls"] != "static":
                raise ValueError(f"tls {j['tls']}")
            node.keys["tls"] = "1"
        rest = self.attributes(node, inner)
        self.expect(rest, 1 if "init" in j else 0)
        if j.get("init", "c") != "c":
            raise ValueError(f"init {j['init']}")
        self.children(node, rest or [None])

    def FunctionDecl(self, node, j, inner):
        self.declared(node, j)
        # The attribute `noreturn` is a part of the type.
        noreturn = [i for i in inner if i.get("kind") == "C11NoReturnAttr"]
        if any(set(i) - {"id", "kind", "at", "inherited"} for i in noreturn):
            raise ValueError("C11NoReturnAttr")
        if noreturn:
            node.keys["noreturn"] = "1"
        rest = self.attributes(node, [i for i in inner if i.get("kind") != "C11NoReturnAttr"])
        body = [i for i in rest if i.get("kind") == "CompoundStmt"]
        if rest and not body and all(i.get("isImplicit") for i in rest):
            self.implicit_parameters(node, rest)
            rest = []
        if [i.get("kind") for i in rest] != \
                ["ParmVarDecl"] * (len(rest) - len(body)) + ["CompoundStmt"] * len(body):
            raise ValueError("children")
        self.children(node, rest if body else rest + [None])

    def implicit_parameters(self, node, parameters):
        """Those of a function declared with a typedef or a `typeof`, or with `()` after a
        prototype: the comparison looks for their types in that of the function."""
        types = []
        for j in parameters:
            if j["kind"] != "ParmVarDecl" or \
                    set(j) - {"id", "kind", "at", "isImplicit", "type"}:
                raise ValueError("an implicit parameter")
            types.append(type_of(j["type"]).text)
        node.keys["implicit"] = f"({', '.join(types)}"

    def ParmVarDecl(self, node, j, inner):
        self.declared(node, j)
        self.expect(self.attributes(node, inner), 0)

    def TypedefDecl(self, node, j, inner):
        self.declared(node, j)
        rest = self.attributes(node, inner)
        self.expect(rest, 1)
        # The bounds of the type as it is written, from the outermost one.
        t, bounds = rest[0], []
        while t is not None:
            kind, inner = t["kind"], t.get("inner", [])
            self.type_node(node, t)
            rest = inner
            if kind == "VariableArrayType":
                bounds += [i for i in inner if i and not is_type(i)]
                rest = [i for i in inner if i and is_type(i)]
            if kind in ("TypeOfExprType", "TypeOfType"):
                self.count_hidden("the operand of a `typeof` in a typedef")
            if kind in ("TypedefType", "TypeOfExprType", "TypeOfType", "RecordType", "EnumType"):
                self.left_out(node, rest)
                break
            if kind == "FunctionProtoType" and any(map(has_bound, inner[1:])):
                self.count_hidden("the bounds in the parameters of a function type in a typedef")
            t = next((i for i in inner if i and is_type(i)), None)
            self.left_out(node, [i for i in rest if i is not t])
        self.children(node, bounds)

    def tag(self, node, j, inner):
        """What a structure, a union and an enumeration have; return the declarations in it."""
        self.declared(node, j)
        return self.attributes(node, inner)

    def RecordDecl(self, node, j, inner):
        rest = self.tag(node, j, inner)
        # Clang's own names of the members of anonymous ones.
        self.left_out(node, [i for i in rest if i.get("kind") == "IndirectFieldDecl"])
        self.children(node, [i for i in rest if i.get("kind") != "IndirectFieldDecl"])

    def EnumDecl(self, node, j, inner):
        rest = self.tag(node, j, inner)
        constants = [i for i in rest if i.get("kind") == "EnumConstantDecl"]
        others = [i for i in rest if i.get("kind") != "EnumConstantDecl"]
        for other in others:
            if other.get("kind") not in ("RecordDecl", "EnumDecl"):
                raise ValueError(f"{other.get('kind')} in it")
            self.count_rule("enumerator-tag")
            if self.in_function:
                self.count_hidden("a tag declared in the value of an enumerator, in a body")
            else:
                self.after.append(other)
        if constants:
            node.keys["complete"] = "1"
        # The value of one that has no expression is that of the one before it and one.
        value, values = -1, []
        for constant in constants:
            expression = [i for i in constant.get("inner", []) if not is_attribute(i)]
            if expression:
                self.expect(expression, 1)
                self.left_out(node, expression)
                value = constant_in(expression[0])
                self.count_hidden("the expression of an enumerator")
                if value is None:
                    raise ValueError("an enumerator without a value")
            else:
                value += 1
            value = wrapped(value, constant["type"]["qualType"])
            values.append({"value": value})
        self.children(node, constants, values)

    def EnumConstantDecl(self, node, j, inner):
        self.declared(node, j)
        self.attributes(node, inner)

    def FieldDecl(self, node, j, inner):
        if j.get("isImplicit") and "name" in j:
            raise ValueError("an implicit member with a name")
        self.declared(node, {k: v for k, v in j.items() if k != "isImplicit"})
        rest = self.attributes(node, inner)
        self.expect(rest, 1 if j.get("isBitfield") else 0)
        if rest:
            self.left_out(node, rest)
            node.keys["width"] = constant_in(rest[0])
            self.count_hidden("the expression of the width of a bit-field")

    def StaticAssertDecl(self, node, j, inner):
        self.expect(inner, 1, 2)
        if len(inner) == 2 and inner[1]:
            if inner[1].get("kind") != "StringLiteral":
                raise ValueError("the message")
            self.left_out(node, inner[1:])
            self.count_hidden("the message of a _Static_assert")
        self.children(node, inner[:1])
