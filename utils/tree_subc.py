"""
tree_subc.py - subc's side of utils/compare-trees.py: SubcDump reads the text of src/TreeDump.h, a
declaration of the file scope at a time, into the nodes that tree_compare.py compares.

Not a program. It needs Python 3.8 or later.
"""

import re

from tree_clang import Node, TreeError, Type

EXPRESSION = "type desugared category"
DECLARATION = "name file storage tls inline noreturn decl previous"
# {kind: its keys}, but for `first`, `last` and `init`, which any node of an initializer may have.
SUBC_KEYS = {kind: frozenset(keys.split()) for kind, keys in {
    "null": "",
    "CompoundStmt": "", "DeclStmt": "", "NullStmt": "", "BreakStmt": "", "ContinueStmt": "",
    "IfStmt": "", "WhileStmt": "", "DoStmt": "", "ForStmt": "", "SwitchStmt": "",
    "CaseStmt": "constant", "DefaultStmt": "", "LabelStmt": "label name",
    "GotoStmt": "label name", "ReturnStmt": "", "AttributedStmt": "",
    "IntegerLiteral": f"{EXPRESSION} value",
    "CharacterLiteral": f"{EXPRESSION} value prefix",
    "FloatingLiteral": f"{EXPRESSION} bits",
    "StringLiteral": f"{EXPRESSION} units prefix",
    "PredefinedExpr": f"{EXPRESSION} name",
    "DeclRefExpr": f"{EXPRESSION} decl declkind name decltype",
    "ParenExpr": EXPRESSION,
    "UnaryOperator": f"{EXPRESSION} op postfix",
    "BinaryOperator": f"{EXPRESSION} op",
    "CompoundAssignOperator": f"{EXPRESSION} op compute",
    "ConditionalOperator": EXPRESSION,
    "BinaryConditionalOperator": EXPRESSION,
    "OpaqueValueExpr": EXPRESSION,
    "ImplicitCastExpr": f"{EXPRESSION} cast",
    "CStyleCastExpr": f"{EXPRESSION} cast",
    "UnaryExprOrTypeTraitExpr": f"{EXPRESSION} name argtype",
    "ArraySubscriptExpr": EXPRESSION,
    "MemberExpr": f"{EXPRESSION} name arrow index decl",
    "CallExpr": EXPRESSION,
    "GenericSelectionExpr": f"{EXPRESSION} controltype",
    "Association": "type desugared selected",
    "ChooseExpr": f"{EXPRESSION} chosen",
    "OffsetOfExpr": f"{EXPRESSION} of",
    "TypeTraitExpr": f"{EXPRESSION} types",
    "VAArgExpr": EXPRESSION,
    "CompoundLiteralExpr": EXPRESSION,
    "UnresolvedLookupExpr": f"{EXPRESSION} name",
    "InitListExpr": f"{EXPRESSION} field decl overridden",
    "ImplicitValueInitExpr": EXPRESSION,
    "NoInitExpr": EXPRESSION,
    "DesignatedInitUpdateExpr": f"{EXPRESSION} elided",
    "AtomicInitExpr": EXPRESSION,
    "VarDecl": f"{DECLARATION} type desugared",
    "FunctionDecl": f"{DECLARATION} type desugared",
    "ParmVarDecl": f"{DECLARATION} type desugared",
    "TypedefDecl": f"{DECLARATION} type desugared",
    "RecordDecl": f"{DECLARATION} type tag complete",
    "EnumDecl": f"{DECLARATION} type complete",
    "FieldDecl": f"{DECLARATION} type desugared width",
    "EnumConstantDecl": f"{DECLARATION} type desugared value",
    "StaticAssertDecl": DECLARATION,
    "Attr": "name value argument function decl",
}.items()}
PLACE_KEYS = frozenset(("first", "last", "init"))
NUMBERS = frozenset(("value", "width", "constant", "index", "first", "last", "decl", "label"))
ESCAPE_RE = re.compile(rb"\\(\\|x[0-9a-f]{2})")


def unescaped(value):
    """The text of a value (bytes); a byte that is no UTF-8 becomes what Clang's JSON has."""
    if b"\\" in value:
        value = ESCAPE_RE.sub(lambda m: b"\\" if m.group(1) == b"\\"
                              else bytes([int(m.group(1)[1:], 16)]), value)
    return value.decode(errors="replace")


def parse_line(line):
    """(depth, Node, or a pair of numbers for the last line) of a line of the dump."""
    parts = line.split(b"\t")
    if len(parts) < 2 or not parts[0].isdigit():
        raise TreeError(f"subc's dump has a malformed line: {line[:200]!r}")
    kind = parts[1].decode(errors="replace")
    node = Node(kind)
    known = SUBC_KEYS.get(kind)
    if known is None:
        node.unknown.append(f"node {kind}")
        known = ()
    keys = node.keys
    for part in parts[2:]:
        key, equals, value = part.partition(b"=")
        key = key.decode(errors="replace")
        if not equals or key in keys:
            raise TreeError(f"subc's dump has a malformed line: {line[:200]!r}")
        if key not in known and key not in PLACE_KEYS:
            node.unknown.append(f"key {key}")
        text = unescaped(value)
        if key in NUMBERS:
            if not re.fullmatch(r"-?\d+", text):
                raise TreeError(f"subc's dump has a malformed line: {line[:200]!r}")
            keys[key] = int(text)
        else:
            keys[key] = text
    if "type" in keys:
        keys["type"] = Type(keys["type"], keys.pop("desugared", keys["type"]), None)
    return int(parts[0]), node


class SubcDump:
    """Reads the dump of subc, a declaration of depth 0 at a time."""

    def __init__(self, path):
        """Look at the whole file once: its first and its last line, and what the declarations
        are."""
        self.names = []  # of each declaration of depth 0: what match() compares
        self.position = 0
        last = b""
        count = 0
        with open(path, "rb") as f:
            if f.readline() != b"trees\n":
                raise TreeError("subc wrote no trees")
            for line in f:
                if line.startswith(b"0\t"):
                    self.names.append(identity(parse_line(line[:-1])[1]))
                last = line
                count += 1
        m = re.fullmatch(rb"end\tfunctions=(\d+)\tdeclarations=(\d+)\tnodes=(\d+)\n", last)
        if not m:
            raise TreeError("subc's dump is cut off: no line `end`")
        self.functions, declarations, nodes = map(int, m.groups())
        if declarations != len(self.names) or nodes != count - 1:
            raise TreeError(f"subc's dump has {len(self.names)} declarations and {count - 1} "
                            f"nodes, its last line says {declarations} and {nodes}")
        self.file = open(path, "rb")  # pylint: disable=consider-using-with
        self.file.readline()
        self.line = self.file.readline()[:-1]
        self.size = 0  # the lines of the declaration read last

    def __enter__(self):
        return self

    def __exit__(self, *_):
        self.file.close()

    def next(self):
        """The Node of the next declaration, or None after the last one."""
        if self.position == len(self.names):
            return None
        self.position += 1
        depth, root = parse_line(self.line)
        if depth:
            raise TreeError("subc's dump does not start with a declaration")
        stack, self.size = [root], 1
        while True:
            self.line = self.file.readline()[:-1]
            if self.line.startswith(b"0\t") or self.line.startswith(b"end\t"):
                return root
            depth, node = parse_line(self.line)
            if not 0 < depth <= len(stack):
                raise TreeError(f"subc's dump has a line without a parent: {self.line[:200]!r}")
            del stack[depth:]
            (stack[-1].attrs if node.kind == "Attr" else stack[-1].kids).append(node)
            stack.append(node)
            self.size += 1


def identity(node):
    """What tells the declarations of the file scope apart, to find one that the other side does
    not have."""
    return node.kind, node.keys.get("name")
