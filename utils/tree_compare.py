"""
tree_compare.py - the comparison of utils/compare-trees.py: Comparison walks over the nodes that
tree_subc.py reads from subc's dump and over those that tree_clang.py makes of Clang's, both at
once, and compares each key of each node.

A difference is one unless a rule of RULES explains it: each rule is about one kind of node in one
kind of place and about one key of it, or one node that only one side has there; the rest of the
two nodes and all that is in them are compared as always, and each use is counted. What one of the
two outputs does not have is counted too, by what it is.

Not a program. It needs Python 3.8 or later.
"""

import re
from collections import Counter, namedtuple

from tree_clang import TAG_PLACE_RE, Node, Type
from tree_subc import PLACE_KEYS

INT_MIN, INT_MAX = -(1 << 31), (1 << 31) - 1


# ---------------------------------------------------------------------------------------------
# The texts of types

QUALIFIER = r"(?:const|volatile|restrict)"
BRACKET_RE = re.compile(rf"\*({QUALIFIER}(?: {QUALIFIER})*)\[")
NORETURN = " __attribute__((noreturn))"
# The tags and the functions around an unnamed tag, which Clang writes before it.
SCOPE = r"(?:[\w$]+(?:\(\))?|\((?:unnamed|anonymous)(?: \w+)?(?: at .*?:\d+:\d+)?\))::"
UNNAMED_RE = re.compile(rf"\b(struct|union|enum) (?:{SCOPE})*"
                        r"\((?:unnamed|anonymous)(?: (\w+))? at ")
TAG_RE = re.compile(r"\b(?:struct|union|enum) ([A-Za-z_$][\w$]*)")
NAME_RE = re.compile(r"\b(struct |union |enum |)([A-Za-z_$][\w$]*)")
WORD_RE = re.compile(r"[A-Za-z_$][\w$]*")
# A bound that is no number, with what is in brackets in it, and a `typeof`.
BOUND_RE = re.compile(r"\[(?!\d*\]|\*\])(?:[^\[\]]|\[[^\[\]]*\])*\]")
TYPEOF_RE = re.compile(r"\b(?:__)?typeof(?:__)? ?\(")
PARAMETER_QUALIFIER_RE = re.compile(rf"\*(?:{QUALIFIER}| )+(?=,|\)(?![(\[]))")


def plain_unnamed(text):
    """An unnamed tag as `struct (unnamed at FILE:LINE:COLUMN)`."""
    return UNNAMED_RE.sub(lambda m: f"{m.group(1)} (unnamed at "
                          if m.group(2) in (None, m.group(1)) else m.group(0), text)


# The rules about the text of a type: they change what Clang writes; `unnamed-tag` also what subc
# does, as both have two forms.
TEXT_CHANGES = {
    "noreturn-type": lambda t: t.replace(NORETURN, ""),
    "unnamed-tag": plain_unnamed,
    "pointer-bracket": lambda t: BRACKET_RE.sub(r"*\1 [", t),
    "size-names": lambda t: re.sub(r"\b__(size|ptrdiff)_t\b", lambda m: "unsigned long"
                                   if m.group(1) == "size" else "long", t),
}


# ---------------------------------------------------------------------------------------------
# The rules

# A rule: its name in the report; why the two differ and what decides it; the versions of Clang it
# is for, None for all; the kinds of Clang's node it applies to and of the node that one is in,
# None for any; the key it is about, `node` for a node that only one side has.
Rule = namedtuple("Rule", "name reason versions kinds parents key")

ALL = None
NEW = (23,)
OLD = (18,)

RULES = [
    # The text of a type
    Rule("noreturn-type", "Clang has `noreturn` in the type of a function; in subc it belongs to "
         "the declaration (key `noreturn`, compared there)", ALL, ALL, ALL, "type"),
    Rule("unnamed-tag", "Clang writes what is around an unnamed tag, its keyword twice, and "
         "`anonymous`; the keyword and the place are compared", ALL, ALL, ALL, "type"),
    Rule("pointer-bracket", "`*const[2]` of Clang is `*const [2]` in subc (src/TypePrint.c)", ALL,
         ALL, ALL, "type"),
    Rule("size-names", "Clang 23 names the types of `sizeof` and of the difference of pointers",
         NEW, ALL, ALL, "type"),
    # The type of some nodes
    Rule("string-initializer", "a string that initializes an array has the type of the array in "
         "Clang and is no lvalue; in subc those are the initializer's (key `init`)", ALL,
         ("StringLiteral", "ParenExpr", "GenericSelectionExpr", "ChooseExpr"), ALL,
         "type, category"),
    Rule("builtin-declaration", "Clang merges the declaration of a library function with that of "
         "its builtin, which has no typedef names and no `restrict`: the types of the function, of "
         "a reference to it, of its result and of what is computed with that, and of the "
         "conversions of its arguments", ALL,
         ("FunctionDecl", "DeclRefExpr", "ImplicitCastExpr", "ParenExpr", "UnaryOperator",
          "CallExpr", "ConditionalOperator", "BinaryConditionalOperator", "BinaryOperator",
          "CompoundAssignOperator"), ALL, "type, compute"),
    Rule("wide-enumeration", "in an enumeration with a constant outside of `int`, Clang 18 gives "
         "those that fit into it the type `int`, subc the type of the enumeration (C23, "
         "src/SemaEnum.c): the type of the constant, of a reference to it, and the conversion over "
         "that", OLD, ("EnumConstantDecl", "DeclRefExpr", "ImplicitCastExpr"), ALL, "type, node"),
    Rule("atomic-cast", "the type of `(_Atomic(T))x` is `T` in subc: a value is not atomic", ALL,
         ("CStyleCastExpr",), ALL, "type"),
    Rule("knr-typedef", "Clang gives a K&R function whose result is a typedef of a function type "
         "a prototype (issue 01a2ba72-584a)", ALL, ("DeclRefExpr", "ImplicitCastExpr"), ALL,
         "type"),
    Rule("typedef-tag", "`typedef struct {} R`: the type `R` without its sugar is `struct R` in "
         "Clang 23, `R` in 18 and in subc", NEW, ALL, ALL, "type"),
    # A node of one side
    Rule("constant-expr", "Clang marks the place of a constant expression; its value is compared "
         "where subc has it", ALL, ("ConstantExpr",), ALL, "node"),
    Rule("opaque-value", "of `a ?: b` Clang has the value of `a` twice, as the condition too", ALL,
         ("BinaryConditionalOperator",), ALL, "node"),
    Rule("atomic-call", "an atomic builtin is an AtomicExpr in Clang, with its operands in an "
         "order of their own; in subc it is a call", ALL, ("AtomicExpr",), ALL, "node"),
    Rule("atomic-flag", "`__atomic_test_and_set` and `__atomic_clear` too are an AtomicExpr in "
         "Clang 23, which converts their pointer to `char *`, not to `volatile void *`", NEW,
         ("AtomicExpr",), ALL, "node"),
    Rule("atomic-float-argument", "an `_Atomic float` passed to `...` is promoted to `double` in "
         "subc (C11 6.5.2.2p6), not in Clang", ALL, ("ImplicitCastExpr",), ("CallExpr",), "node"),
    Rule("elided-update", "a list without braces that starts over an initialized whole: Clang "
         "forgets the whole (C11 6.7.9p19 does not say that it may)", ALL,
         ("InitListExpr", "ImplicitValueInitExpr"), ALL, "node"),
    Rule("enumerator-tag", "a tag declared in the value of an enumerator is in the enumeration in "
         "Clang; in subc it is a declaration after it, or in a body nowhere", ALL, ("EnumDecl",),
         ALL, "node"),
    Rule("struct-value-member", "of the member of a structure that is a value, Clang 23 makes an "
         "object with a lifetime, reads the member from it, and calls it an xvalue", NEW,
         ("ExprWithCleanups", "MaterializeTemporaryExpr", "ImplicitCastExpr", "MemberExpr"), ALL,
         "node, category"),
    Rule("complex-operand", "Clang 23 leaves the real operand beside a complex one real", NEW,
         ("ImplicitCastExpr",), ("BinaryOperator",), "node"),
    Rule("type-trait-types", "Clang 23 has the types of a TypeTraitExpr as children", NEW,
         ("TypeTraitExpr",), ALL, "node"),
    Rule("label-attribute", "Clang 23 has the attributes of a label", NEW, ("LabelStmt",), ALL,
         "node"),
    Rule("classify-type", "Clang 23 converts the argument of `__builtin_classify_type`", NEW,
         ("ImplicitCastExpr",), ("CallExpr",), "node"),
]
RULE_NAMED = {rule.name: rule for rule in RULES}

# The operators whose real operand Clang 23 leaves as it is beside a complex one.
COMPLEX_OPERATORS = ("+", "-", "*", "/", "==", "!=")
FLAG_BUILTINS = ("__atomic_test_and_set", "__atomic_clear")
# {kind: the children whose type the node's own comes from}.
TYPE_SOURCES = {"ParenExpr": (0,), "ImplicitCastExpr": (0,), "UnaryOperator": (0,),
                "CallExpr": (0,), "ConditionalOperator": (1, 2),
                "BinaryConditionalOperator": (0, 1, 2), "BinaryOperator": (0, 1),
                "CompoundAssignOperator": (1,)}

# {(kind, key): what Clang's dump does not show}: keys that only subc's has.
NOT_IN_CLANG = {
    ("CaseStmt", "constant"): "the value of a `case`",
    ("CharacterLiteral", "prefix"): "the prefix of a character constant",
    ("OffsetOfExpr", "of"): "the type and the members of `offsetof`",
    ("TypeTraitExpr", "types"): "the types of `__builtin_types_compatible_p`",
}
# The declarations whose attributes subc may drop.
LOSE_ATTRIBUTES = ("ParmVarDecl", "FieldDecl", "TypedefDecl")
# The nodes with a type that is written in the source, and the key of it: neither output has the
# expressions in it but as text.
WRITTEN_TYPES = {"VarDecl": "type", "ParmVarDecl": "type", "FunctionDecl": "type",
                 "CStyleCastExpr": "type", "CompoundLiteralExpr": "type", "VAArgExpr": "type",
                 "UnaryExprOrTypeTraitExpr": "argtype", "GenericSelectionExpr": "controltype",
                 "Association": "type"}
DECLARATIONS = ("VarDecl", "FunctionDecl", "ParmVarDecl", "TypedefDecl", "RecordDecl", "EnumDecl",
                "EnumConstantDecl")


# The differences of a file that are reported; all are counted.
DIFFERENCES_KEPT = 10000
Difference = namedtuple("Difference", "declaration path what clang subc")


class Frame:
    """A pair of nodes in the walk."""

    __slots__ = ("a", "b", "parent", "index", "init", "elided", "suspects", "sources", "left")

    def __init__(self, a, b, parent, index):
        self.a = a  # Clang's
        self.b = b  # subc's
        self.parent = parent
        self.index = index  # which child of the parent
        self.init = None  # the Type of the array that the string literal in it initializes
        self.elided = False  # whether it is in the changes of an `elided` update
        # Types that differ as `builtin-declaration` allows, if a child, or a sibling, does too:
        # [(key, Clang's, subc's, the Frame)].
        self.suspects = []
        self.sources = set()  # the children whose type differs by that rule
        self.left = False  # whether its children are done


class Result:
    """What a comparison found."""

    def __init__(self):
        self.functions = 0  # with a body
        self.declarations = 0  # of the file scope
        self.nodes = 0
        self.own = Counter()  # `files`, `functions` and `nodes` of those in the directory asked for
        self.rules = Counter()  # {name: uses}
        self.not_in_clang = Counter()  # {what: how many}
        self.not_in_subc = Counter()
        self.differences = []  # the first Difference of each declaration, or all
        self.kinds = Counter()  # {what kind of difference: how many}


class Comparison:
    """Compares the declarations of a file."""

    def __init__(self, major, result, verbose=False):
        """major is the version whose rules are used; result, a Result, gets what is found, with
        verbose every difference of a declaration."""
        self.result = result
        self.verbose = verbose
        self.active = {r.name for r in RULES if r.versions is None or major in r.versions}
        self.text_rules = [(n, c) for n, c in TEXT_CHANGES.items() if n in self.active]
        # Declarations: Clang's ids lead to the first one of the entity, and that to subc's number.
        self.roots = {}
        self.numbers = {}
        self.ids = {}  # the reverse
        self.implicit = set()  # the first declarations that Clang made itself
        self.explicit = set()  # those with one that is written
        self.unseen = {}  # {id referred to and not declared so far: (kind, name)}
        self.names = {}  # {subc's number: what to call it}
        self.members = {}  # {id of a member: (its index in the record, its name)}
        self.labels = {}  # {id: subc's number}, of the function being compared
        self.labels_declared = set()
        self.label_names = {}  # {subc's number: the name at the label}
        # (the frame, subc's number, the name) of each `goto`; Clang has no name there.
        self.gotos = []
        # {subc's number of a constant of an enumeration not of `int`: (its value, the type of those
        # outside of `int`)}.
        self.wide = {}
        self.typedefs = {}  # {name: the text of the type, without typedef names}
        self.named_tags = set()  # the names of the typedefs that give an unnamed tag its name
        self.entities = {}  # {(name, whether it is a tag): {numbers of its declarations}}
        self.shared = set()  # those with several
        self.declaration = ""
        self.differs = False  # the declaration being compared
        self.walked = [0, 0]  # the nodes of Clang and of subc walked over or left out by a rule

    # Reporting

    def rule(self, name, frame=None, node=None):
        """Count a use of a rule, which must be one for the node (that of Clang's at the frame if
        it is None) and what that is in; without a frame the text of a type or tree_clang.py."""
        rule = RULE_NAMED[name]
        assert name in self.active, name
        if frame is not None:
            kind, parent = (node or frame.a).kind, frame.parent and frame.parent.a.kind
            assert rule.kinds is ALL or kind in rule.kinds, (name, kind)
            assert rule.parents is ALL or parent in rule.parents, (name, kind, parent)
        self.result.rules[name] += 1

    def hidden(self, what):
        """Count something of Clang's output that subc's dump does not have."""
        self.result.not_in_subc[what] += 1

    def report(self, frame, what, clang, subc):
        """Report a difference at the nodes of a frame."""
        path = []
        kind = frame.b.kind if frame.b.kind != "null" else frame.a.kind
        while frame is not None and self.kept():
            path.append(frame.b.kind if frame.b.kind != "null" else frame.a.kind)
            frame = frame.parent
        self.add("/".join(reversed(path[:-1])) or kind, what, clang, subc, f"{what} of {kind}")

    def kept(self):
        """Whether the next difference is reported and not only counted."""
        return (self.verbose or not self.differs) and \
            len(self.result.differences) < DIFFERENCES_KEPT

    def add(self, path, what, clang, subc, kind):
        """Add a difference; kind is what to count it as."""
        self.result.kinds[kind] += 1
        if self.kept():
            if len(path) > 600:
                path = f"{path[:300]}/.../{path[-300:]}"
            self.result.differences.append(
                Difference(self.declaration, path, what, shown(clang), shown(subc)))
        self.differs = True

    # Declarations of the file scope

    def add_implicit(self, j_id, previous):
        """Remember a declaration that Clang made itself."""
        root = self.roots.get(previous, j_id)
        self.implicit.add(root)
        self.declare_id(j_id, root)

    def missing(self, node, side):
        """Report a declaration of the file scope that the other side does not have."""
        self.declaration = title(node)
        self.differs = False
        sides = ("there", None) if side == "clang" else (None, "there")
        self.add(node.kind, "declaration", *sides, f"declaration of {node.kind}")

    def compare(self, a, b, size, made, own):
        """Compare two declarations of the file scope: Clang's, made of made nodes, and subc's, of
        size lines. own tells whether a file is in the directory that is counted apart."""
        self.declaration = title(b)
        self.differs = False
        self.walked = [0, 0]
        self.labels, self.labels_declared = {}, set()
        self.label_names, self.gotos = {}, []
        before = self.result.nodes
        self.walk(Frame(a, b, None, 0))
        for label in self.labels:
            if label not in self.labels_declared:
                self.add("GotoStmt", "label", "a label that is not there", self.labels[label],
                         "label of GotoStmt")
        for frame, number, name in self.gotos:
            if name != self.label_names.get(number, name):
                self.report(frame, "name", self.label_names[number], name)
        if not self.differs and self.walked != [made, size]:
            self.add(b.kind, "nodes compared", f"{self.walked[0]} of {made}",
                     f"{self.walked[1]} of {size}", "nodes left out")
        self.result.declarations += 1
        is_function = b.kind == "FunctionDecl" and bool(b.kids) and b.kids[-1].kind != "null"
        self.result.functions += is_function
        if own:
            self.result.own["functions"] += is_function
            self.result.own["nodes"] += self.result.nodes - before

    def finish(self):
        """After the last declaration: what was referred to and never declared."""
        self.declaration, self.differs = "the end of the file", False
        for kind, name in self.unseen.values():
            if kind == "EnumConstantDecl":
                self.result.not_in_clang["the declaration of an enumerator, compared by its name "
                                         "and type"] += 1
            else:
                self.add(kind, "decl", f"{name}, whose declaration is not in the dump", name,
                         f"decl of {kind}")
        for root in self.implicit - self.explicit:
            if root in self.numbers:
                self.result.not_in_subc["the declaration of a builtin function, compared by its "
                                        "name and type"] += 1

    # The walk

    def walk(self, root):
        """Compare a pair of nodes and all that is in them; without recursion."""
        stack = [root]
        while stack:
            frame = stack.pop()
            if frame.left:
                self.leave(frame)
                continue
            self.apply_node_rules(frame)
            a, b = frame.a, frame.b
            self.result.nodes += 1
            self.walked[0] += 1
            self.walked[1] += 1
            for side, node in ((0, a), (1, b)):
                for what in node.unknown:
                    self.report(frame, f"unknown {what}", *((what, None) if side == 0
                                                            else (None, what)))
            if a.kind != b.kind:
                self.report(frame, "kind", a.kind, b.kind)
                continue
            if any(not what.startswith(("field ", "key ")) for what in a.unknown):
                continue
            self.compare_keys(frame)
            self.compare_attributes(frame)
            if a.kind == "InitListExpr":
                self.join_repeats(a, b)
            frame.left = True
            stack.append(frame)
            if len(a.kids) != len(b.kids):
                self.report(frame, "children", " ".join(k.kind for k in a.kids[:20]) or "none",
                            " ".join(k.kind for k in b.kids[:20]) or "none")
            for i in range(min(len(a.kids), len(b.kids)) - 1, -1, -1):
                child = Frame(a.kids[i], b.kids[i], frame, i)
                self.inherit(frame, child)
                stack.append(child)

    @staticmethod
    def inherit(frame, child):
        """What a child has to know of the node it is in."""
        kind = frame.a.kind
        if frame.init is not None and (
                kind == "ParenExpr"
                or kind == "ChooseExpr" and str(child.index) == frame.b.keys.get("chosen")
                or kind == "GenericSelectionExpr" and "selected" in child.b.keys
                or kind == "Association"):
            child.init = frame.init
        if frame.elided and kind == "InitListExpr":
            child.elided = True

    def leave(self, frame):
        """After the children of a frame: judge the types that `builtin-declaration` may explain,
        which it does if one comes from the other."""
        parent = frame.parent
        sources = frame.sources & set(TYPE_SOURCES.get(frame.a.kind, ()))
        for suspect in frame.suspects:
            key, x, y, owner = suspect
            if sources:
                self.rule("builtin-declaration", owner)
                if owner is frame and key == "type" and parent is not None:
                    parent.sources.add(frame.index)
            elif owner is frame and frame.a.kind == "ImplicitCastExpr" and parent is not None \
                    and parent.a.kind in ("CallExpr", "BinaryOperator", "ConditionalOperator"):
                # The conversion to the type of a parameter, or of the other operand.
                parent.suspects.append(suspect)
            else:
                self.report(owner, key, x, y)

    def join_repeats(self, a, b):
        """Make the lists that Clang has for the elements of a GNU range, with the same items, the
        one entry that subc has for them (src/TreeDump.h)."""
        kids, wanted = [], iter(b.kids)
        right = None
        for kid in a.kids:
            if kid.repeats and right is not None and kids and "last" in right.keys and \
                    kids[-1].keys["last"] < right.keys["last"]:
                kids[-1].keys["last"] = kid.keys["last"]
                self.skip(0, count_nodes(kid))
                self.result.not_in_subc["the list of another element of a GNU range"] += 1
            else:
                kids.append(kid)
                right = next(wanted, None)
        a.kids = kids

    # Keys

    def compare_keys(self, frame):
        """Compare the keys of two nodes of one kind."""
        a, b = frame.a, frame.b
        kind, left, right = a.kind, a.keys, b.keys
        if kind in DECLARATIONS:
            self.compare_declared(frame)
        elif kind == "FieldDecl":
            # Its number is only there for the references of MemberExpr.
            left = {k: v for k, v in left.items() if k != "decl"}
        if "init" in right and kind in RULE_NAMED["string-initializer"].kinds:
            frame.init = Type(right["init"], right["init"], None)
        if kind in WRITTEN_TYPES:
            self.count_written(kind, left.get(WRITTEN_TYPES[kind]))
        for key in left if left.keys() >= right.keys() else {**left, **right}:
            x, y = left.get(key), right.get(key)
            if x == y and not (key in ("decl", "label", "index") or self.shared or frame.init):
                continue
            if key == "type":
                self.compare_types(frame, x, y)
            elif key in ("decltype", "argtype", "compute", "controltype"):
                self.compare_spellings(frame, key, x, y)
            elif key == "category":
                self.compare_categories(frame, x, y)
            elif key == "decl":
                if kind == "DeclRefExpr":
                    self.compare_reference(frame, x, y, a.keys["declkind"], a.keys["name"])
            elif key == "label":
                self.compare_labels(frame, x, y)
            elif key == "index":
                self.compare_members(frame, x, y)
            elif key == "init":
                if kind not in RULE_NAMED["string-initializer"].kinds:
                    self.report(frame, "init", x, y)
            elif key == "name" and kind == "GotoStmt":
                pass  # after the function, with that of the label
            elif x != y:
                self.compare_others(frame, key, x, y)

    def compare_others(self, frame, key, x, y):
        """Compare the values of a key of no form of its own, which differ."""
        kind = frame.a.kind
        if x is None and (kind, key) in NOT_IN_CLANG:
            self.result.not_in_clang[NOT_IN_CLANG[kind, key]] += 1
        elif kind == "CharacterLiteral" and key == "value" and None not in (x, y) \
                and x == y % (1 << 32):
            pass  # Clang writes the 32 bits without a sign
        elif key == "bits" and y == "unknown" and x is not None:
            self.result.not_in_subc["the value of a floating literal, not computed on this "
                                    "host"] += 1
        else:
            self.report(frame, key, x, y)

    def compare_categories(self, frame, x, y):
        """Compare the value categories of two expressions."""
        if frame.init is not None and (x, y) == ("prvalue", "lvalue"):
            self.rule("string-initializer", frame)
        elif (x, y) == ("xvalue", "prvalue") and frame.a.kind == "MemberExpr" \
                and "struct-value-member" in self.active:
            self.rule("struct-value-member", frame)
        elif x != y or frame.init is not None and x != "prvalue":
            self.report(frame, "category", x, y)

    # Types

    def explain_text(self, x, y):
        """The names of the rules about texts by which Clang's Type x is subc's y, or None."""
        used = []
        text, desugared = x.text, x.desugared
        for name, change in self.text_rules:
            new = change(text), change(desugared)
            if name == "unnamed-tag":
                y = Type(change(y.text), change(y.desugared), None)
            if new != (text, desugared):
                used.append(name)
                text, desugared = new
            if (text, desugared) == (y.text, y.desugared):
                return used or ["unnamed-tag"]
        return None

    def changed(self, text):
        """A text of Clang's with all rules about texts applied."""
        for _, change in self.text_rules:
            text = change(text)
        return text

    def same(self, x, y):
        """Whether Clang's Type x is subc's y, maybe by the rules about texts, which are
        counted."""
        if x is None or y is None:
            return x is y
        if x[:2] == y[:2]:
            return True
        used = self.explain_text(x, y)
        for name in used or ():
            self.rule(name)
        return used is not None

    def compare_types(self, frame, x, y):
        """Compare the types of two nodes."""
        a, b, kind = frame.a, frame.b, frame.a.kind
        if self.shared and x is not None:
            self.count_shared(x)
        if frame.init is not None and kind != "Association":
            # What Clang has is the type of the array.
            if not self.same(x, frame.init):
                self.report(frame, "type", x, frame.init)
            elif x[:2] != y[:2]:
                self.rule("string-initializer", frame)
            self.compare_literal(frame, y)
            return
        if kind == "Association" and x is not None and y is not None:
            # Clang has the node of the type there, which is without the desugared one.
            if y.desugared != y.text:
                self.result.not_in_clang["the desugared type of an association"] += 1
            y = Type(y.text, x.desugared, None)
        if self.same(x, y):
            return
        if x is None or y is None:
            self.report(frame, "type", x, y)
            return
        for name, holds in (("wide-enumeration", self.is_wide(a, b, x, y)),
                            ("atomic-cast", kind == "CStyleCastExpr"
                             and self.changed(x.text) == f"_Atomic({y.text})"
                             and self.changed(x.desugared) in (f"_Atomic({y.text})",
                                                               f"_Atomic({y.desugared})")),
                            ("knr-typedef", self.is_knr_typedef(frame, x, y)),
                            ("typedef-tag", self.changed(x.text) == y.text and
                             x.desugared != y.desugared and TAG_RE.sub(
                                 lambda m: m.group(1 if m.group(1) in self.named_tags else 0),
                                 self.changed(x.desugared)) == y.desugared)):
            if holds and name in self.active:
                self.rule(name, frame)
                return
        if kind in RULE_NAMED["builtin-declaration"].kinds and \
                self.canonical(x.text) == self.canonical(y.text) and \
                self.canonical(x.desugared) == self.canonical(y.desugared) and \
                ("(" in y.desugared or self.changed(x.desugared) == y.desugared):
            if kind in ("FunctionDecl", "DeclRefExpr"):
                if self.roots.get(a.keys["decl"]) in self.implicit:
                    self.rule("builtin-declaration", frame)
                    if frame.parent is not None:
                        frame.parent.sources.add(frame.index)
                    return
            else:
                frame.suspects.append(("type", x, y, frame))
                return
        self.report(frame, "type", x, y)

    def compare_literal(self, frame, y):
        """Check the type subc has for a string literal that initializes an array, or for one of the
        expressions around it, with the literal: Clang's output does not have it."""
        literal = frame.b
        while literal.kind != "StringLiteral" and literal.kids:
            literal = next((k for k in literal.kids if "selected" in k.keys), literal.kids[
                int(literal.keys.get("chosen", 0)) if literal.kind == "ChooseExpr" else 0])
        length = len(literal.keys.get("units", "").split()) + 1
        if literal is not frame.b:
            if y != literal.keys.get("type"):
                self.report(frame, "type", None, y)
        elif y is None or not y.desugared.endswith(f"[{length}]"):
            self.report(frame, "type", f"of {length} elements", y)
        else:
            self.result.not_in_clang["the element type of a string that initializes an array"] += 1

    def compare_spellings(self, frame, key, x, y):
        """Compare two texts of types that have no desugared one."""
        if x is None or y is None:
            self.report(frame, key, x, y)
            return
        x, y = Type(x, x, None), Type(y, y, None)
        if self.shared:
            self.count_shared(x)
        if self.same(x, y):
            return
        a = frame.a
        if key == "decltype" and self.is_wide(a, frame.b, x, y):
            self.rule("wide-enumeration", frame)
        elif key == "decltype" and self.roots.get(a.keys["decl"]) in self.implicit \
                and self.canonical(x.text) == self.canonical(y.text):
            self.rule("builtin-declaration", frame)
        elif key == "compute" and self.canonical(x.text) == self.canonical(y.text):
            frame.suspects.append((key, x.text, y.text, frame))
        else:
            self.report(frame, key, x.text, y.text)

    def canonical(self, text):
        """The text of a type without typedef names and without the qualifiers of parameters: that
        of the declaration of a builtin."""
        text = self.changed(text)

        def expand(m):
            before = text[:m.start()].rstrip()
            return m.group(0) if before.endswith(("struct", "union", "enum")) \
                else self.typedefs.get(m.group(0), m.group(0))
        return PARAMETER_QUALIFIER_RE.sub("*", WORD_RE.sub(expand, text))

    def is_wide(self, a, b, x, y):
        """Whether the type x that Clang 18 has for a constant is `int`, and subc's, y, that of the
        constants of its enumeration outside of `int`."""
        value, wide = self.wide.get(b.keys.get("decl"), (INT_MIN - 1, None))
        return "wide-enumeration" in self.active and x.text == x.desugared == "int" and \
            a.kind in ("EnumConstantDecl", "DeclRefExpr") and \
            INT_MIN <= value <= INT_MAX and y is not None and wide == y.text == y.desugared

    def is_knr_typedef(self, frame, x, y):
        """Whether the types are those of a K&R function, or of the pointer to it, whose result is
        a typedef of a function type, with and without a prototype."""
        a, b = frame.a, frame.b
        if a.kind == "ImplicitCastExpr" and a.keys.get("cast") == "FunctionToPointerDecay":
            a, b = a.kids[0], b.kids[0]
        if a.kind != "DeclRefExpr" or b.kind != "DeclRefExpr" or not y.text.endswith("()") or \
                not a.keys["decltype"] == b.keys.get("decltype") == a.keys["type"].text:
            return False
        result = WORD_RE.search(re.sub(rf"\b{QUALIFIER}\b", "", y.text))
        return x.text.startswith(y.text[:-1]) and x.text.endswith(")") and \
            (x.desugared, y.desugared) == (x.text, y.text) and \
            result is not None and "(" in self.typedefs.get(result.group(0), "")

    def count_written(self, kind, x):
        """Count the expressions that are only in the text of the type x that a node has. The bounds
        of the operand of `sizeof` are nodes too."""
        text = x.text if isinstance(x, Type) else x or ""
        if "[" not in text and "typeof" not in text:
            return
        if kind != "UnaryExprOrTypeTraitExpr":
            self.count(self.result.not_in_clang, "a bound in the text of a type",
                       len(BOUND_RE.findall(TAG_PLACE_RE.sub("", text))))
        self.count(self.result.not_in_clang, "a `typeof` in the text of a type",
                   len(TYPEOF_RE.findall(text)))

    @staticmethod
    def count(counter, what, times):
        """Count something as often as it is there, if it is."""
        if times:
            counter[what] += times

    def count_shared(self, x):
        """Count a type written with a name that has several declarations: the texts do not tell
        which one it is. Of a type that is a typedef name the desugared one, compared too, tells
        it, unless that has such a name."""
        text = x.text if x.alias is None else x.desugared
        for keyword, word in NAME_RE.findall(text):
            if (word, bool(keyword)) in self.shared:
                text = f"which of the declarations of `{keyword}{word}` a type is written with"
                self.result.not_in_clang[text] += 1

    # Identities

    def declare_id(self, j_id, root):
        """Remember that the id is one of the entity root; return whether it is a new one."""
        if j_id in self.roots and j_id not in self.unseen:
            return False
        if j_id in self.unseen:
            # Referred to before: its number was taken from there.
            del self.unseen[j_id]
            number = self.numbers.get(j_id)
            if root != j_id and number is not None:
                del self.numbers[j_id]
                self.ids[number] = root
                self.numbers.setdefault(root, number)
        self.roots[j_id] = root
        return True

    def bind(self, root, number):
        """Whether Clang's entity and subc's are each other's, from now on if both are new."""
        if root not in self.numbers and number not in self.ids:
            self.numbers[root], self.ids[number] = number, root
        return self.numbers.get(root) == number and self.ids.get(number) == root

    def called(self, number, name):
        """What to call a declaration in a message: its name and subc's number of it."""
        return f"{self.names.get(number, name)} (decl={number})" if number is not None \
            else f"{name}, not declared before"

    def compare_declared(self, frame):
        """Pair the declarations of two nodes, which are at the same place of the trees."""
        a, b = frame.a, frame.b
        j_id, number, name = a.keys["decl"], b.keys.get("decl"), b.keys.get("name", "")
        root = j_id
        if a.previous is not None:
            root = self.roots.get(a.previous, a.previous)
        if not self.declare_id(j_id, root):
            self.report(frame, "decl", "an id that another declaration has", self.called(number,
                                                                                         name))
        if root in self.explicit:
            a.keys["previous"] = "1"
        self.explicit.add(root)
        if number is None or not self.bind(root, number):
            self.report(frame, "decl", self.called(self.numbers.get(root), a.keys.get("name", "")),
                        self.called(number, name))
        self.names.setdefault(number, name or f"unnamed {a.kind}")
        if a.kind in ("TypedefDecl", "RecordDecl", "EnumDecl") and name:
            key = name, a.kind != "TypedefDecl"
            self.entities.setdefault(key, set()).add(number)
            if len(self.entities[key]) > 1:
                self.shared.add(key)
        if a.kind == "TypedefDecl":
            desugared = b.keys["type"].desugared
            self.typedefs[name] = self.canonical(desugared)
            if re.sub(rf"\b{QUALIFIER} ", "", desugared) == name:
                self.named_tags.add(name)
        elif a.kind == "RecordDecl":
            members = [k for k in a.kids if k.kind == "FieldDecl"]
            for i, member in enumerate(members):
                if member.keys["decl"] in self.members:
                    self.report(frame, "members", "an id that another member has", None)
                self.members[member.keys["decl"]] = i, member.keys.get("name", "")
        elif a.kind == "EnumDecl":
            constants = [k.keys for k in b.kids if k.kind == "EnumConstantDecl"]
            wide = [k["type"].text for k in constants if not INT_MIN <= k["value"] <= INT_MAX]
            if wide:
                self.wide.update({k["decl"]: (k["value"], wide[0]) for k in constants})

    def compare_reference(self, frame, j_id, number, kind, name):
        """Compare the declarations that a DeclRefExpr, or a `cleanup`, of the two sides refers to;
        Clang has it as a kind with a name."""
        if j_id is None or number is None:
            self.report(frame, "decl", j_id, number)
            return
        root = self.roots.get(j_id)
        if root is None:
            self.roots[j_id] = root = j_id
            self.unseen[j_id] = kind, name
        if not self.bind(root, number):
            self.report(frame, "decl", self.called(self.numbers.get(root), name),
                        self.called(number, name))

    def compare_labels(self, frame, j_id, number):
        """Compare the labels of two nodes."""
        if frame.a.kind == "LabelStmt":
            self.labels_declared.add(j_id)
            self.label_names[number] = frame.b.keys.get("name")
        else:
            self.gotos.append((frame, number, frame.b.keys.get("name")))
        known = self.labels.setdefault(j_id, number)
        if known != number or sum(n == number for n in self.labels.values()) != 1:
            self.report(frame, "label", known, number)

    def compare_members(self, frame, j_id, index):
        """Compare the members two nodes are about."""
        known = self.members.get(j_id)
        if j_id is None or index is None:
            self.report(frame, "index", j_id, index)
        elif known is None:
            self.result.not_in_clang["the declaration of a member, compared by its name"] += 1
        elif known != (index, frame.a.keys.get("name", "")):
            self.report(frame, "index", known[0], index)

    # Attributes

    def compare_attributes(self, frame):
        """Compare the attributes of two nodes, whose order means nothing."""
        a, b = frame.a, frame.b
        if not a.attrs and not b.attrs:
            return
        self.walked[0] += len(a.attrs)
        self.walked[1] += len(b.attrs)
        self.result.nodes += max(len(a.attrs), len(b.attrs))
        rest = list(a.attrs)
        for right in b.attrs:
            name = right.keys.get("name", "").replace("_", "")
            name = "aligned" if name == "Alignas" else name
            same = [x for x in rest if x.keys["name"] == name]
            if not same:
                self.report(frame, "attribute", None, right.keys.get("name"))
                continue
            # Of several with one name, the first that is the same.
            left = next((x for x in same if all(x.keys.get(k) == right.keys.get(k)
                                                for k in ("value", "argument", "function"))),
                        same[0])
            rest.remove(left)
            self.compare_attribute(frame, left, right)
        for left in rest:
            if a.kind in LOSE_ATTRIBUTES:
                self.result.not_in_subc[f"the attribute `{left.keys['name']}` of a "
                                        f"{a.kind}"] += 1
            else:
                self.report(frame, "attribute", left.keys["name"], None)

    def compare_attribute(self, frame, left, right):
        """Compare two attributes with one name."""
        name = right.keys["name"]
        for what in left.unknown:
            self.report(frame, f"unknown {what} of `{name}`", what, None)
        for what in right.unknown:
            self.report(frame, f"unknown {what} of `{name}`", None, what)
        if name in ("aligned", "_Alignas"):
            self.result.not_in_clang["whether an alignment is `aligned` or `_Alignas`"] += 1
        for key in ("value", "argument", "function"):
            x, y = left.keys.get(key), right.keys.get(key)
            if x is None and y is not None and key != "function":
                self.result.not_in_clang[f"the argument of `{name}`"] += 1
            elif y is None and x is not None and key == "argument" \
                    and frame.a.kind in ("RecordDecl", "EnumDecl"):
                self.result.not_in_subc[f"the argument of the `{name}` of a tag"] += 1
            elif x != y:
                self.report(frame, f"{key} of `{name}`", x, y)
        if "decl" in left.keys or "decl" in right.keys:
            self.compare_reference(frame, left.keys.get("decl"), right.keys.get("decl"),
                                   "FunctionDecl", left.keys.get("function", ""))

    # The nodes that one side alone has

    def skip(self, side, nodes=1):
        """Count nodes of a side (0 for Clang's) that a rule passes over."""
        self.walked[side] += nodes

    def leave_out(self, frame, root, why=None):
        """Pass over a node of subc's with all that is in it, which is counted as why; what no table
        has is still a difference."""
        todo = [root]
        while todo:
            node = todo.pop()
            for what in node.unknown:
                self.report(frame, f"unknown {what}", None, what)
            todo += node.kids + node.attrs
        self.skip(1, count_nodes(root))
        if why:
            self.result.not_in_clang[why] += 1

    def strip(self, frame, side, name):
        """Take off the implicit conversion that a side (0 for Clang's) has at a frame, by the rule
        name."""
        node = frame.b if side else frame.a
        operand = node.kids[0]
        for key in PLACE_KEYS & node.keys.keys():
            operand.keys[key] = node.keys[key]
        for what in node.unknown:
            self.report(frame, f"unknown {what}", *((None, what) if side else (what, None)))
        if side:
            frame.b = operand
        else:
            frame.a = operand
        self.skip(side)
        self.rule(name, frame, node)

    def apply_node_rules(self, frame):
        """Take off the nodes at a frame that only one side has there by a rule."""
        for rule in (self.enumeration_cast, self.struct_member_read, self.classified_argument,
                     self.atomic_float, self.complex_operand, self.atomic_builtin,
                     self.elided_update):
            rule(frame)

    def enumeration_cast(self, frame):
        """wide-enumeration: the conversion of a constant to a type it has on the other side."""
        if "wide-enumeration" not in self.active:
            return
        a, b = frame.a, frame.b
        if is_cast(a, "IntegralCast") and a.kids[0].kind == b.kind == "DeclRefExpr" and \
                self.is_wide(a.kids[0], b, a.kids[0].keys["type"], b.keys["type"]) and \
                self.changed(a.keys["type"].desugared) == plain_unnamed(b.keys["type"].desugared):
            self.strip(frame, 0, "wide-enumeration")
        elif is_cast(b, "IntegralCast") and b.kids[0].kind == a.kind == "DeclRefExpr" and \
                self.is_wide(a, b.kids[0], a.keys["type"], b.kids[0].keys["type"]) and \
                b.keys["type"].desugared == "int":
            self.strip(frame, 1, "wide-enumeration")

    def struct_member_read(self, frame):
        """struct-value-member: the read of a member of a value."""
        a, b = frame.a, frame.b
        if "struct-value-member" in self.active and is_read(a) and \
                a.kids[0].kind == b.kind == "MemberExpr" and \
                a.kids[0].keys["category"] == "xvalue" and b.keys["category"] == "prvalue":
            self.strip(frame, 0, "struct-value-member")

    def classified_argument(self, frame):
        """classify-type: the read of the argument."""
        a, b, parent = frame.a, frame.b, frame.parent
        if "classify-type" in self.active and is_read(a) and \
                not is_cast(b, "LValueToRValue") and parent is not None and \
                frame.index == 1 and callee_of(parent.b) == "__builtin_classify_type":
            self.strip(frame, 0, "classify-type")

    def atomic_float(self, frame):
        """atomic-float-argument: the promotion."""
        a, b, parent = frame.a, frame.b, frame.parent
        if is_cast(a, "AtomicToNonAtomic") and is_cast(b, "FloatingCast") and \
                is_cast(b.kids[0], "AtomicToNonAtomic") and parent is not None and \
                parent.a.kind == "CallExpr" and frame.index > 0 and \
                a.keys["type"].desugared == "float" and b.keys["type"].desugared == "double":
            self.strip(frame, 1, "atomic-float-argument")

    def complex_operand(self, frame):
        """complex-operand: the conversion of the real operand."""
        a, b, parent = frame.a, frame.b, frame.parent
        if "complex-operand" in self.active and is_cast(b, "FloatingRealToComplex") and \
                not is_cast(a, "FloatingRealToComplex") and parent is not None and \
                parent.a.kind == "BinaryOperator" and \
                parent.a.keys["op"] in COMPLEX_OPERATORS and \
                b.keys["type"].desugared == "_Complex " + b.kids[0].keys["type"].desugared and \
                b.kids[0].keys["type"].desugared == a.keys.get("type", b.keys["type"]).desugared:
            self.strip(frame, 1, "complex-operand")

    def atomic_builtin(self, frame):
        """atomic-call, atomic-flag: the call, with its operands and the type of the builtin."""
        a, b = frame.a, frame.b
        if a.kind != "AtomicExpr" or b.kind != "CallExpr" or \
                callee_of(b) != a.keys.get("name"):
            return
        callee = b.kids[0]
        if not is_cast(callee, "BuiltinFnToFnPtr") or \
                callee.kids[0].keys.get("declkind") != "FunctionDecl":
            return
        flag = callee_of(b) in FLAG_BUILTINS
        name = "atomic-flag" if flag else "atomic-call"
        if name not in self.active:
            return
        left, right = Node("CallExpr"), Node("CallExpr")
        left.keys = {k: v for k, v in a.keys.items() if k != "name"}
        left.unknown, right.unknown = a.unknown, b.unknown
        left.kids, right.keys, right.kids = list(a.kids), b.keys, b.kids[1:]
        if flag:
            for side, call, types in ((0, left, ("char *", "volatile char *")),
                                      (1, right, ("volatile void *",))):
                pointer = call.kids[0] if call.kids else Node("null")
                if (is_cast(pointer, "BitCast") or is_cast(pointer, "NoOp")) and \
                        pointer.keys["type"].desugared in types:
                    call.kids[0] = pointer.kids[0]
                    call.unknown += pointer.unknown
                    self.skip(side)
        self.rule(name, frame)
        frame.a, frame.b = left, right
        self.leave_out(frame, callee, "the function of an atomic builtin but for its name")

    def elided_update(self, frame):
        """elided-update: the base of the update, and what is not in the list."""
        a, b, parent = frame.a, frame.b, frame.parent
        if a.kind == "InitListExpr" and b.kind == "DesignatedInitUpdateExpr" and \
                b.keys.get("elided") == "1" and len(b.kids) == 2 and \
                all(b.keys.get(k) == b.kids[1].keys.get(k) for k in ("type", "category")):
            base, changes = b.kids
            for key in PLACE_KEYS & b.keys.keys():
                changes.keys[key] = b.keys[key]
            changes.unknown += b.unknown
            frame.b, frame.elided = changes, True
            self.skip(1)
            self.leave_out(frame, base, "the whole that a list without braces changes")
            self.rule("elided-update", frame)
        elif frame.elided and parent is not None and \
                (a.kind, b.kind) == ("ImplicitValueInitExpr", "NoInitExpr"):
            hole = Node(a.kind)
            hole.keys, hole.kids, hole.unknown = b.keys, b.kids, b.unknown
            frame.b = hole
            self.rule("elided-update", frame)


def is_cast(node, cast):
    """Whether a node is an implicit conversion of the kind cast, a value."""
    return node.kind == "ImplicitCastExpr" and node.keys.get("cast") == cast and \
        node.keys.get("category") == "prvalue" and len(node.kids) == 1


def is_read(node):
    """Whether a node is the conversion that reads an object, with the type of that."""
    return is_cast(node, "LValueToRValue") and "type" in node.kids[0].keys and \
        node.keys["type"].desugared == unqualified(node.kids[0].keys["type"].desugared)


def unqualified(text):
    """The text of a type without its own qualifiers."""
    if text.endswith(("*", ")", "]")):
        return text
    return re.sub(rf"(?<=\*){QUALIFIER}(?: {QUALIFIER})*$", "", text) if "*" in text \
        else re.sub(rf"^(?:{QUALIFIER} )+", "", text)


def callee_of(call):
    """The name of the function that a call names directly, or None."""
    if call.kind != "CallExpr" or not call.kids:
        return None
    callee = call.kids[0]
    while callee.kind in ("ImplicitCastExpr", "ParenExpr") and callee.kids:
        callee = callee.kids[0]
    return callee.keys.get("name") if callee.kind == "DeclRefExpr" else None


def count_nodes(root):
    """The number of nodes of a tree, with the attributes."""
    count, todo = 0, [root]
    while todo:
        node = todo.pop()
        count += 1 + len(node.attrs)
        todo += node.kids
    return count


def title(node):
    """What to call a declaration of the file scope."""
    return node.keys.get("name") or f"unnamed {node.keys.get('tag', node.kind)}"


def shown(value):
    """A value in a report, on one line and not too long."""
    if value is None:
        return "-"
    if isinstance(value, Type):
        value = value.text + (f" (aka {value.desugared})" if value.desugared != value.text else "")
    text = str(value)
    text = "".join(c if c.isprintable() else repr(c)[1:-1] for c in text)
    return text if len(text) <= 300 else text[:300] + "..."
