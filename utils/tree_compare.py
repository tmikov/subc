"""
tree_compare.py - the comparison of utils/compare-trees.py: Comparison walks over the nodes that
tree_subc.py reads from subc's dump and over those that tree_clang.py makes of Clang's, both at
once, and compares each key of each node.

A difference is one unless a rule of tree_rules.py explains it: each rule is about one kind of node
in one kind of place and about one key of it, or one node that only one side has there; the rest of
the two nodes and all that is in them are compared as always, and each use is counted. What one of
the two outputs does not have is counted too, by what it is.

Not a program. It needs Python 3.8 or later.
"""

import re
from collections import Counter, namedtuple

from tree_clang import (ATTRIBUTE_ARGUMENTS, HOLES, TAG_PLACE_RE, TreeError, Type,
                        array_length)
from tree_rules import (BOUND_RE, BUILTIN_TYPE, INT_MAX, NAME_RE, NONNULL, NOT_CONSTANT,
                        PARAMETER_QUALIFIER_RE, QUALIFIER, RULE_NAMED, RULES, TAG_RE, TEXT_CHANGES,
                        TYPE_SOURCES, TYPEOF_RE, VA_BUILTINS, WORD_RE, NodeRules, by_value,
                        count_nodes, drops_attribute, folded_bounds, function_named, is_cast,
                        is_decay, is_other_arm, is_selection, own_parameters, plain_unnamed,
                        selected, unqualified_pointer, value_of_bound, without_parens)

VA_LIST = "__builtin_va_list"
# An array that a string can initialize.
STRING_TYPE_RE = re.compile(r"[\w ]+\[\d+\]")
INT_MIN = -INT_MAX - 1
# The attributes whose argument Clang's output has, unless it is empty.
SHOWN_ARGUMENTS = {kind[:-len("Attr")].lower() for kind in ATTRIBUTE_ARGUMENTS}
# The hexadecimal digits of the encodings of `_Float16`, `float` and `double`, which every host
# computes.
HOST_FORMATS = (4, 8, 16)

# {(kind, key): what Clang's dump does not show}: keys that only subc's has.
NOT_IN_CLANG = {
    ("CaseStmt", "constant"): "the value of a `case`",
    ("CharacterLiteral", "prefix"): "the prefix of a character constant",
    ("OffsetOfExpr", "of"): "the type and the members of `offsetof`",
    ("TypeTraitExpr", "types"): "the types of `__builtin_types_compatible_p`",
}
# The nodes with a type that is written in the source, and the key of it: neither output has the
# expressions in it but as text.
WRITTEN_TYPES = {"VarDecl": "type", "ParmVarDecl": "type", "FunctionDecl": "type",
                 "CStyleCastExpr": "type", "CompoundLiteralExpr": "type", "VAArgExpr": "type",
                 "UnaryExprOrTypeTraitExpr": "argtype", "GenericSelectionExpr": "controltype",
                 "Association": "type"}
DECLARATIONS = ("VarDecl", "FunctionDecl", "ParmVarDecl", "TypedefDecl", "RecordDecl", "EnumDecl",
                "EnumConstantDecl", "FieldDecl")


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
        self.files = 0  # the inputs that are among them
        self.rules = Counter()  # {name: uses}
        self.not_in_clang = Counter()  # {what: how many}
        self.not_in_subc = Counter()
        self.differences = []  # the first Difference of each declaration, or all
        self.kinds = Counter()  # {what kind of difference: how many}


class Comparison(NodeRules):
    """Compares the declarations of a file."""

    def __init__(self, version, judged, verbose=False, others=None):
        """version is the one of KNOWN_CLANGS whose rules are used; judged, a Result, gets what is
        found, but for that in declarations which are not judged, which others gets; with verbose
        every difference of a declaration."""
        self.judged = judged
        self.others = others
        self.result = judged  # that of the declaration being compared
        self.verbose = verbose
        self.active = {r.name for r in RULES if r.versions is None or version in r.versions}
        self.text_rules = [(n, c) for n, c in TEXT_CHANGES.items() if n in self.active]
        # Declarations: Clang's ids lead to the first one of the entity, and that to subc's number.
        self.roots = {}
        self.numbers = {}
        self.ids = {}  # the reverse
        self.implicit = set()  # the first declarations that Clang made itself
        self.explicit = set()  # those with one that is written
        self.unseen = {}  # {id referred to and not declared so far: (kind, name)}
        self.judged_uses = set()  # the first declarations that one that is judged refers to
        self.names = {}  # {subc's number: what to call it}
        # {id of a member: (its index in the record, its name)}, by its declaration or else by the
        # first node that names it.
        self.members = {}
        self.labels = {}  # {id: subc's number}, of the function being compared
        self.labels_declared = set()
        self.label_names = {}  # {subc's number: the name at the label}
        # (the frame, subc's number, the name) of each `goto`; Clang has no name there.
        self.gotos = []
        # {subc's number of a constant of an enumeration not of `int`: (its value, the type of those
        # outside of `int`)}.
        self.wide = {}
        # {name: the value of the object or the enumerator with it, NOT_CONSTANT, or None if it is
        # not known or there is another declaration with that name}: those of the file scope, and
        # those in the function being compared.
        self.file_values, self.values = {}, {}
        self.in_function = False
        self.typedefs = {}  # {name: the text of the type, without typedef names}
        self.meanings = {}  # {name: those of all its declarations}
        self.named_tags = set()  # the names of the typedefs that give an unnamed tag its name
        # {(name, whether it is a tag): {numbers of its declarations}}; a tag without a name has its
        # place for one.
        self.entities = {}
        self.shared = set()  # those with several
        self.declaration = ""
        self.reported = set()  # the Results with a difference in the declaration being compared
        self.walked = [0, 0]  # the nodes of Clang and of subc walked over or left out by a rule

    # Reporting

    def rule(self, name, frame=None, node=None):
        """Count a use of a rule, which must be one for the node (that of Clang's at the frame if
        it is None) and what that is in; without a frame the text of a type or tree_clang.py."""
        rule, place = RULE_NAMED[name], ""
        right = name in self.active
        if frame is not None:
            kind, parent = (node or frame.a).kind, frame.parent and frame.parent.a.kind
            right = right and (rule.kinds is None or kind in rule.kinds) and \
                (rule.parents is None or parent in rule.parents)
            place = f" for a {kind} in {parent or 'the file'}"
        if not right:
            raise TreeError(f"the rule {name} is not one{place}: a fault of the script, met in the "
                            f"declaration {self.declaration}")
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

    def unread(self, frame, side, what, where=""):
        """Report something at a node of a side (0 for Clang's) of a frame that no table has. It
        could not be compared: that is judged in any declaration, as no difference tells what is
        there."""
        result, self.result = self.result, self.judged
        self.report(frame, f"unknown {what}{where}", *((None, what) if side else (what, None)))
        self.result = result

    def kept(self):
        """Whether the next difference is reported and not only counted."""
        return (self.verbose or self.result not in self.reported) and \
            len(self.result.differences) < DIFFERENCES_KEPT

    def add(self, path, what, clang, subc, kind):
        """Add a difference; kind is what to count it as."""
        self.result.kinds[kind] += 1
        if self.kept():
            if len(path) > 600:
                path = f"{path[:300]}/.../{path[-300:]}"
            self.result.differences.append(
                Difference(self.declaration, path, what, shown(clang), shown(subc)))
        self.reported.add(self.result)

    # Declarations of the file scope

    def add_implicit(self, j_id, previous):
        """Remember a declaration that Clang made itself."""
        root = self.roots.get(previous, j_id)
        self.implicit.add(root)
        self.declare_id(j_id, root)

    def choose(self, judged):
        """Say whether what is found from now on is judged."""
        self.result = self.judged if judged else self.others

    def missing(self, node, side, judged):
        """Report a declaration of the file scope that the other side does not have; judged tells
        whether those of its file are, and one with a body is always, as that was not compared."""
        self.choose(judged or has_body(node))
        self.declaration = title(node)
        self.reported = set()
        sides = ("there", None) if side == "clang" else (None, "there")
        self.add(node.kind, "declaration", *sides, f"declaration of {node.kind}")
        self.pass_over(Frame(node, node, None, 0), 0 if side == "clang" else 1, [node])

    def compare(self, a, b, size, made, judged):
        """Compare two declarations of the file scope: Clang's, made of made nodes, and subc's, of
        size lines; judged tells whether those of their file are. That a body, or a node, was not
        compared always is."""
        self.choose(judged or has_body(a) != has_body(b))
        self.declaration = title(b)
        self.reported = set()
        self.walked = [0, 0]
        self.labels, self.labels_declared = {}, set()
        self.label_names, self.gotos = {}, []
        self.values, self.in_function = {}, a.kind == "FunctionDecl"
        self.walk(Frame(a, b, None, 0))
        for label in self.labels:
            if label not in self.labels_declared:
                self.add("GotoStmt", "label", "a label that is not there", self.labels[label],
                         "label of GotoStmt")
        for frame, number, name in self.gotos:
            if name != self.label_names.get(number, name):
                self.report(frame, "name", self.label_names[number], name)
        if self.walked != [made, size]:
            self.choose(True)
            self.add(b.kind, "nodes compared", f"{self.walked[0]} of {made}",
                     f"{self.walked[1]} of {size}", "nodes left out")
        self.result.declarations += 1
        self.result.functions += has_body(b)

    def finish(self):
        """After the last declaration: what was referred to and never declared."""
        self.declaration, self.reported = "the end of the file", set()
        for j_id, (kind, name) in self.unseen.items():
            self.choose(self.others is None or j_id in self.judged_uses)
            if kind == "EnumConstantDecl":
                self.result.not_in_clang["the declaration of an enumerator, compared by its name "
                                         "and type"] += 1
            elif kind == "FieldDecl":
                self.result.not_in_clang["the declaration of a member, compared by its name"] += 1
            else:
                self.add(kind, "decl", f"{name}, whose declaration is not in the dump", name,
                         f"decl of {kind}")
        for root in self.implicit - self.explicit:
            if root in self.numbers:
                self.choose(self.others is None or root in self.judged_uses)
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
                    self.unread(frame, side, what)
            if a.kind != b.kind:
                self.report(frame, "kind", a.kind, b.kind)
            if a.kind != b.kind or \
                    any(not what.startswith(("field ", "key ")) for what in a.unknown):
                self.pass_over(frame, 0, a.kids + a.attrs)
                self.pass_over(frame, 1, b.kids + b.attrs)
                continue
            self.compare_keys(frame)
            self.compare_attributes(frame)
            if a.kind == "InitListExpr":
                self.join_repeats(frame)
            frame.left = True
            stack.append(frame)
            if len(a.kids) != len(b.kids):
                self.report(frame, "children", " ".join(k.kind for k in a.kids[:20]) or "none",
                            " ".join(k.kind for k in b.kids[:20]) or "none")
                self.pass_over(frame, 0, a.kids[len(b.kids):])
                self.pass_over(frame, 1, b.kids[len(a.kids):])
            for i in range(min(len(a.kids), len(b.kids)) - 1, -1, -1):
                child = Frame(a.kids[i], b.kids[i], frame, i)
                self.inherit(frame, child)
                stack.append(child)

    @staticmethod
    def inherit(frame, child):
        """What a child has to know of the node it is in."""
        if frame.init is not None and is_selection(frame.b, child.b):
            child.init = frame.init
        if frame.elided and frame.a.kind == "InitListExpr":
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

    def join_repeats(self, frame):
        """Make the lists that Clang has for the elements of a GNU range, with the same items, the
        one entry that subc has for them (src/TreeDump.h). Where a designator, or another range, is
        in that of the range, subc makes the list of its first element and then one for the others:
        that these have the same items, and not equal ones, its dump does not tell. It also makes
        one apart for an element that had a list before the range, which is reported all the same:
        that is as when the items were there twice."""
        a = frame.a
        kids, wanted = [], iter(frame.b.kids)
        right = None
        start = 0  # the first element with the items of the one before the kid
        for kid in a.kids:
            if not kid.repeats:
                start = kid.keys.get("first", 0)
            if kid.repeats and right is not None and kids and "last" in right.keys and \
                    kids[-1].keys["last"] < right.keys["last"]:
                kids[-1].keys["last"] = kid.keys["last"]
                self.skip(0, count_nodes(kid))
                self.result.not_in_subc["the list of another element of a GNU range"] += 1
                continue
            right = next(wanted, None)
            # Lists of nothing but holes are the same without a range too.
            if kid.repeats and right is not None and has_items(kid):
                if kid.keys["first"] == start + 1:
                    self.result.not_in_subc["whether the first two lists of a GNU range have the "
                                            "same items"] += 1
                else:
                    self.report(frame, "range", f"the items of element {start} to "
                                f"{kid.keys['last']}", f"others from {right.keys.get('first')}")
            kids.append(kid)
        a.kids = kids

    # Keys

    def compare_keys(self, frame):
        """Compare the keys of two nodes of one kind."""
        a, b = frame.a, frame.b
        kind, left, right = a.kind, a.keys, b.keys
        if kind in DECLARATIONS:
            self.compare_declared(frame)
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
            elif key in ("decltype", "argtype", "compute", "controltype", "underlying"):
                self.compare_spellings(frame, key, x, y)
            elif key == "category":
                self.compare_categories(frame, x, y)
            elif key == "decl":
                if kind == "DeclRefExpr":
                    self.compare_reference(frame, x, y, a.keys["declkind"], a.keys["name"])
                elif kind not in DECLARATIONS:
                    self.compare_reference(frame, x, y, "FieldDecl",
                                           left.get("name", left.get("field", "")))
            elif key == "label":
                self.compare_labels(frame, x, y)
            elif key == "index":
                self.compare_index(frame, left.get("decl"), y)
            elif key == "init":
                if kind not in RULE_NAMED["string-initializer"].kinds:
                    self.report(frame, "init", x, y)
            elif key == "name" and kind == "GotoStmt":
                pass  # after the function, with that of the label
            elif x != y:
                self.compare_others(frame, key, x, y)
        if kind == "FloatingLiteral" and len(left.get("bits") or "") not in (0, *HOST_FORMATS):
            # Counted if it is compared too: the numbers of a run are those of every host.
            self.result.not_in_subc["the value of a floating literal in a format that not every "
                                    "host has, compared on one that has it"] += 1
        if kind == "MemberExpr" and "index" not in right:
            self.report(frame, "index", self.members.get(left["decl"], (None,))[0], None)

    def compare_others(self, frame, key, x, y):
        """Compare the values of a key of no form of its own, which differ."""
        kind = frame.a.kind
        if x is None and (kind, key) in NOT_IN_CLANG:
            self.result.not_in_clang[NOT_IN_CLANG[kind, key]] += 1
        elif key == "bits" and y == "unknown" and x is not None and len(x) not in HOST_FORMATS:
            pass  # counted by compare_keys(), as one that this host computes
        else:
            self.report(frame, key, x, y)

    def compare_categories(self, frame, x, y):
        """Compare the value categories of two expressions."""
        if frame.init is not None and (x, y) == ("prvalue", "lvalue"):
            self.rule("string-initializer", frame)
        elif (x, y) == ("xvalue", "prvalue") and selected(frame.a).kind == "MemberExpr" \
                and "struct-value-member" in self.active:
            self.rule("struct-value-member", frame)
        elif (x, y) == ("prvalue", "lvalue") and self.initializes_array(frame):
            self.rule("array-literal", frame)
        elif x != y or frame.init is not None and x != "prvalue":
            self.report(frame, "category", x, y)

    @staticmethod
    def initializes_array(frame):
        """Whether the nodes are a compound literal, maybe in parentheses or selected, that
        initializes an array: nothing converts it to a pointer."""
        a, b, parent = frame.a, frame.b, frame.parent
        if not selected(a).kind == selected(b).kind == "CompoundLiteralExpr" or \
                array_length(a.keys["type"].desugared) is None:
            return False
        while parent is not None and is_selection(parent.b, b):
            b, parent = parent.b, parent.parent
        return parent is not None and \
            parent.a.kind in ("VarDecl", "CompoundLiteralExpr")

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
            if not self.is_initialized(x, frame.init.text):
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
        for name, holds in (("builtin-fn-type", self.is_builtin_type(frame, x, y)),
                            ("va-list-reference", kind == "ImplicitCastExpr"
                             and a.keys.get("cast") == "BuiltinFnToFnPtr"
                             and self.is_va_builtin(a, x, y)),
                            ("builtin-nonnull", kind == "ParmVarDecl"
                             and frame.parent is not None
                             and self.roots.get(frame.parent.a.keys.get("decl")) in self.implicit
                             and (x.text, x.desugared) == (y.text + NONNULL, y.desugared)),
                            ("wide-enumeration", self.is_wide(a, b, x, y)),
                            ("atomic-cast", kind == "CStyleCastExpr"
                             and self.changed(x.text) == f"_Atomic({y.text})"
                             and self.changed(x.desugared) in (f"_Atomic({y.text})",
                                                               f"_Atomic({y.desugared})")),
                            ("knr-typedef", self.is_knr_typedef(frame, x, y)),
                            ("knr-prototype", self.is_knr_prototype(a, b)),
                            ("typedef-tag", self.changed(x.text) == y.text and
                             x.desugared != y.desugared and TAG_RE.sub(
                                 lambda m: m.group(1 if m.group(1) in self.named_tags else 0),
                                 self.changed(x.desugared)) == y.desugared)):
            if holds and name in self.active:
                self.rule(name, frame)
                return
        if self.is_folded(frame, x, y):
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
        if self.is_folded(frame, x, y):
            return
        if key == "decltype" and self.is_va_builtin(a, x, y):
            self.rule("va-list-reference", frame)
        elif key == "decltype" and self.is_wide(a, frame.b, x, y):
            self.rule("wide-enumeration", frame)
        elif key == "decltype" and self.roots.get(a.keys["decl"]) in self.implicit \
                and self.canonical(x.text) == self.canonical(y.text):
            self.rule("builtin-declaration", frame)
        elif key == "compute" and self.is_compute_of(a.kids[0].keys["type"], x, y):
            self.rule("compute-qualifiers", frame)
        elif key == "compute" and self.canonical(x.text) == self.canonical(y.text):
            frame.suspects.append((key, x.text, y.text, frame))
        else:
            self.report(frame, key, x.text, y.text)

    def folded(self, x, y):
        """Of Clang's Type x and subc's, y, that are the same but for bounds which x has as numbers:
        [whether subc's dump tells the value of each such bound]; it is empty if there is none. None
        if the two differ in anything else, or if a number is another one than the value. In a list
        of parameters a name may be that of one, which no text of a type has."""
        pairs = {}
        for left, right in zip(x[:2], y[:2]):
            bounds = folded_bounds(self.changed(left), plain_unnamed(right))
            if bounds is None:
                return None
            for bound, number, is_outside in bounds:
                if pairs.setdefault((bound, is_outside), number) != number and is_outside:
                    return None
        values = [(value_of_bound(b, self.known_value) if is_outside else None, n)
                  for (b, is_outside), n in pairs.items()]
        return None if any(v not in (None, n) for v, n in values) else \
            [v is not None for v, _ in values]

    def is_folded(self, frame, x, y):
        """Whether two Types at a frame differ as `folded-bound` allows, which is counted, and so is
        each number that nothing in subc's dump confirms."""
        known = self.folded(x, y) if "folded-bound" in self.active and \
            frame.a.kind in RULE_NAMED["folded-bound"].kinds else None
        if not known:
            return False
        self.rule("folded-bound", frame)
        self.count(self.result.not_in_subc, "the value of a bound that is a number in Clang's",
                   known.count(False))
        return True

    def known_value(self, name):
        """The value of the object or the enumerator with that name, maybe NOT_CONSTANT, or None if
        it is not known, or if it is not clear which declaration of the name it is."""
        values = [v[name] for v in (self.file_values, self.values) if name in v]
        return values[0] if len(values) == 1 else None

    def declare_value(self, frame):
        """Remember the value that subc's node of a declaration gives to its name: that of an
        enumerator, or of an object whose type is that of its initializer, an integer, but for the
        `const`, so that no conversion changes it; an object of an arithmetic type that is not
        `const` has none. A typedef name has no value, but may hide an object. An enumerator that is
        declared in an expression, which subc's dump does not have, is not seen."""
        b = frame.b
        name, value = b.keys.get("name"), None
        if b.kind == "EnumConstantDecl":
            value = b.keys.get("value")
        elif b.kind in ("VarDecl", "ParmVarDecl"):
            text = b.keys["type"].desugared
            if re.fullmatch(r"(?!const )[\w ]+", text):
                value = NOT_CONSTANT
            elif b.kids and b.kids[0].kind == "IntegerLiteral" and \
                    text == f"const {b.kids[0].keys['type'].desugared}":
                value = b.kids[0].keys.get("value")
        elif b.kind not in ("FunctionDecl", "TypedefDecl"):
            return
        values = self.values if self.in_function and frame.parent else self.file_values
        values[name] = None if name in values else value

    def canonical(self, text):
        """The text of a type without typedef names and without the qualifiers of parameters: that
        of the declaration of a builtin."""
        text = self.changed(text)

        def expand(m):
            before = text[:m.start()].rstrip()
            return m.group(0) if before.endswith(("struct", "union", "enum")) \
                else self.typedefs.get(m.group(0), m.group(0))
        return PARAMETER_QUALIFIER_RE.sub("*", WORD_RE.sub(expand, text))

    def is_compute_of(self, pointer, x, y):
        """Whether Clang's Type x of what a compound assignment computes is that of its left side, a
        pointer with qualifiers, and subc's, y, the same without them."""
        value = unqualified_pointer(pointer.desugared)
        return x.text == pointer.text and "*" in value and value != pointer.desugared and \
            self.canonical(value) == self.canonical(y.text)

    def is_initialized(self, x, init):
        """Whether Clang's Type x is that of the array whose initializer has the key init, a text
        alone."""
        if x.text != init:
            return self.same(x, Type(init, init, None))
        # Clang writes an array of a typedef name as that, and the same again without its sugar.
        if x.desugared.endswith("]") and \
                (x.desugared == x.text or self.canonical(x.desugared) == self.canonical(init)):
            return True
        if TYPEOF_RE.match(re.sub(rf"^(?:{QUALIFIER} )+", "", init)):
            self.hidden("the desugared type of an array that a string initializes")
            return STRING_TYPE_RE.fullmatch(x.desugared) is not None
        # A name in it may have another declaration, which of them only Clang's output tells.
        shadowed = any(self.changed(x.desugared) == init.replace(name, meaning)
                       for name in WORD_RE.findall(init) for meaning in self.meanings.get(name, ()))
        if shadowed:
            self.hidden("the desugared type of an array that a string initializes")
        return shadowed

    @staticmethod
    def is_builtin_type(frame, x, y):
        """Whether Clang's Type x is what it has for the name of a builtin function that is called,
        maybe in parentheses or selected, or that is in an arm that is not chosen, where nothing
        converts it, and subc's, y, the type of that function."""
        inside, cast, reference = frame, frame.parent, selected(frame.b)
        while cast is not None and cast.a.kind == cast.b.kind and \
                is_selection(cast.b, inside.b):
            inside, cast = cast, cast.parent
        return x.text == x.desugared == BUILTIN_TYPE and cast is not None and \
            (cast.a.keys.get("cast") == cast.b.keys.get("cast") == "BuiltinFnToFnPtr" or
             is_other_arm(cast.a, inside.a) and is_other_arm(cast.b, inside.b)) and \
            reference.kind == "DeclRefExpr" and \
            y.text == y.desugared == reference.keys.get("decltype")

    @staticmethod
    def is_va_builtin(a, x, y):
        """Whether the types are those of one of the builtins for a `va_list`, which is a reference
        in Clang's."""
        return function_named(a) in VA_BUILTINS and x[:2] != y[:2] and by_value(x) == y[:2]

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

    @staticmethod
    def is_knr_prototype(a, b):
        """Whether the nodes are references to a function, maybe in parentheses, or the pointer
        made of one, with the type of its declaration in subc's, and with that but for the
        parameters in Clang's."""
        if is_cast(a, "FunctionToPointerDecay") and is_decay(a) and is_decay(b):
            a, b = a.kids[0], b.kids[0]
        x, y = a.keys["type"], b.keys["type"]
        a, b = without_parens(a), without_parens(b)
        parameters = own_parameters(y.text), own_parameters(y.desugared)
        return a.kind == b.kind == "DeclRefExpr" and \
            a.keys["decltype"] == b.keys.get("decltype") == y.text and None not in parameters and \
            all(text == whole.replace(own, "()", 1)
                for text, whole, own in zip(x[:2], y[:2], parameters))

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
        text = plain_unnamed(x.text if x.alias is None else x.desugared)
        names = [(place, True) for place in TAG_PLACE_RE.findall(text)] + \
            [(word, bool(keyword)) for keyword, word in NAME_RE.findall(TAG_PLACE_RE.sub("", text))]
        self.count(self.result.not_in_clang, "which of several declarations with one name, or tags "
                   "without one at one place, a type is written with",
                   sum(name in self.shared for name in names))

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
        is_tag = a.kind in ("RecordDecl", "EnumDecl")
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
        implicit = a.keys.pop("implicit", None)
        if implicit is not None:
            text = self.canonical(implicit)
            if own_parameters(self.canonical(b.keys["type"].desugared)) in (f"{text})",
                                                                            f"{text}, ...)"):
                self.rule("implicit-parameter")
            else:
                self.report(frame, "the types of implicit parameters", implicit,
                            b.keys["type"].text)
        self.declare_value(frame)
        called = name
        if is_tag and not name:
            spelled = b.keys.pop("type", None)
            if spelled is None:
                self.report(frame, "type", None, None)
            else:
                self.result.not_in_clang["the type of a tag without a name"] += 1
                place = TAG_PLACE_RE.search(plain_unnamed(spelled.text))
                called = place.group(0) if place else ""
        if (is_tag or a.kind == "TypedefDecl") and called:
            key = called, is_tag
            self.entities.setdefault(key, set()).add(number)
            if len(self.entities[key]) > 1:
                self.shared.add(key)
        if a.kind == "TypedefDecl":
            desugared = b.keys["type"].desugared
            self.typedefs[name] = self.canonical(desugared)
            if b.keys["type"].text == VA_LIST:
                # The declaration of a builtin has it by this name where it is no array.
                self.typedefs[VA_LIST] = self.typedefs[name]
            self.meanings.setdefault(name, set()).add(self.typedefs[name])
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
        if self.result is self.judged:
            self.judged_uses.add(root)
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

    def compare_index(self, frame, j_id, index):
        """Compare the place of a member in its record with where its declaration is; which member
        it is its number tells."""
        here = index, frame.a.keys.get("name", "")
        if j_id not in self.members:
            # Later uses must agree.
            self.members[j_id] = here
            self.result.not_in_clang["the index of a member whose declaration is not there"] += 1
        elif self.members[j_id] != here:
            self.report(frame, "index", self.members[j_id][0], index)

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
            name = right.keys.get("name", "").replace("_", "").lower()
            name = "aligned" if name == "alignas" else name
            same = [x for x in rest if x.keys["name"] == name]
            if not same:
                for what in right.unknown:
                    self.unread(frame, 1, what, f" of `{name}`")
                if a.kind == "LabelStmt" and "label-attribute" in self.active:
                    self.rule("label-attribute", frame)
                else:
                    self.report(frame, "attribute", None, right.keys.get("name"))
                continue
            # Of several with one name, the first that is the same.
            left = next((x for x in same if all(x.keys.get(k) == right.keys.get(k)
                                                for k in ("value", "argument", "function"))),
                        same[0])
            rest.remove(left)
            self.compare_attribute(frame, left, right)
        for left in rest:
            for what in left.unknown:
                self.unread(frame, 0, what, f" of `{left.keys['name']}`")
            if drops_attribute(left.keys["name"], frame.a.kind):
                self.rule("dropped-attribute", frame)
            else:
                self.report(frame, "attribute", left.keys["name"], None)

    def compare_attribute(self, frame, left, right):
        """Compare two attributes with one name."""
        name = right.keys["name"]
        for side, node in ((0, left), (1, right)):
            for what in node.unknown:
                self.unread(frame, side, what, f" of `{name}`")
        if name in ("aligned", "_Alignas"):
            self.result.not_in_clang["whether an alignment is `aligned` or `_Alignas`"] += 1
        for key in ("value", "argument", "function"):
            x, y = left.keys.get(key), right.keys.get(key)
            if x is None and y is not None and key != "function" and \
                    not (y and name.replace("_", "") in SHOWN_ARGUMENTS):
                self.result.not_in_clang[f"the argument of `{name}`"] += 1
            elif y is None and x is not None and key == "argument" \
                    and frame.a.kind in ("RecordDecl", "EnumDecl"):
                self.result.not_in_subc[f"the argument of the `{name}` of a tag"] += 1
            elif x != y:
                self.report(frame, f"{key} of `{name}`", x, y)
        if "decl" in left.keys or "decl" in right.keys:
            self.compare_reference(frame, left.keys.get("decl"), right.keys.get("decl"),
                                   "FunctionDecl", left.keys.get("function", ""))


def has_body(node):
    """Whether a node is the definition of a function."""
    return node.kind == "FunctionDecl" and bool(node.kids) and node.kids[-1].kind != "null"


def has_items(node):
    """Whether there is anything in a list, or in those in it, but holes."""
    todo = [node]
    while todo:
        node = todo.pop()
        if node.kind not in HOLES + ("InitListExpr",):
            return True
        todo += node.kids
    return False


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
