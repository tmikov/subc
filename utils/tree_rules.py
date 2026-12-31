"""
tree_rules.py - the rules of utils/compare-trees.py: how the trees of Clang and of subc are meant to
differ. RULES has them all; those about the text of a type are here too, and NodeRules, the part of
the comparison that takes off the nodes only one of the two has. The rules about the type or the
category of a node are applied in tree_compare.py, those about what never becomes a node in
tree_clang.py.

Not a program. It needs Python 3.8 or later.
"""

import ast
import os
import re
from collections import namedtuple
from functools import lru_cache

from tree_clang import APPLE_21, NEW, Node, TreeError, Type
from tree_subc import PLACE_KEYS


# ---------------------------------------------------------------------------------------------
# The texts of types

QUALIFIER = r"(?:const|volatile|restrict)"
BRACKET_RE = re.compile(rf"\*({QUALIFIER}(?: {QUALIFIER})*)\[")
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
# Where the name would be in the type of an array, with the outermost bound, or of a function.
DECLARATOR_END_RE = re.compile(r"\[[^\[\]]*\]|(?<!_Atomic)(?=\((?!\*|unnamed|anonymous))")
PARAMETER_QUALIFIER_RE = re.compile(rf"\*(?:{QUALIFIER}| )+(?=,|\)(?![(\[]))")


def plain_unnamed(text):
    """An unnamed tag as `struct (unnamed at FILE:LINE:COLUMN)`."""
    return UNNAMED_RE.sub(lambda m: f"{m.group(1)} (unnamed at "
                          if m.group(2) in (None, m.group(1)) else m.group(0), text)


# The rules about the text of a type: they change what Clang writes; `unnamed-tag` also what subc
# does, as both have two forms.
TEXT_CHANGES = {
    "unnamed-tag": plain_unnamed,
    "pointer-bracket": lambda t: BRACKET_RE.sub(r"*\1 [", t),
    "size-names": lambda t: re.sub(r"\b__(size|ptrdiff)_t\b", lambda m: "unsigned long"
                                   if m.group(1) == "size" else "long", t),
}


# ---------------------------------------------------------------------------------------------
# The rules

# A rule: its name in the report; why the two differ and what decides it; the versions of Clang it
# is for, some of tree_clang.KNOWN_CLANGS, None for all; the kinds of Clang's node it applies to and
# of the node that one is in, None for any; the key it is about, `node` for a node that only one
# side has.
Rule = namedtuple("Rule", "name reason versions kinds parents key")

ALL = None
OLD = (18,)
LLVM_23 = (23,)  # Apple's 21 has nothing of these
APPLE = (APPLE_21,)

RULES = [
    # The text of a type
    Rule("unnamed-tag", "Clang writes what is around an unnamed tag, its keyword twice, and "
         "`anonymous`; the keyword and the place are compared", ALL, ALL, ALL, "type"),
    Rule("pointer-bracket", "`*const[2]` of Clang is `*const [2]` in subc (src/TypePrint.c)", ALL,
         ALL, ALL, "type"),
    Rule("size-names", "Clang 23 names the types of `sizeof` and of the difference of pointers",
         LLVM_23, ALL, ALL, "type"),
    Rule("folded-bound", "with `-std=gnu11` Apple's Clang takes a bound that has a constant value "
         "and is no constant expression for that number: `int[3]` for the `int[k]` of a "
         "`const int k = 3`; LLVM's and subc have an array of variable length. The number is "
         "compared where subc's dump tells the value: the types of what is declared so and of what "
         "is computed with it, the bounds that are nodes for an array of variable length, and the "
         "conversion between two pointers to such arrays, which have one type in Clang", APPLE,
         ("VarDecl", "ParmVarDecl", "FunctionDecl", "TypedefDecl", "DeclRefExpr",
          "ImplicitCastExpr", "CStyleCastExpr", "ParenExpr", "UnaryOperator", "BinaryOperator",
          "CompoundAssignOperator", "ConditionalOperator", "BinaryConditionalOperator",
          "OpaqueValueExpr", "ArraySubscriptExpr", "UnaryExprOrTypeTraitExpr", "VAArgExpr",
          "GenericSelectionExpr", "ChooseExpr", "CompoundLiteralExpr", "InitListExpr"), ALL,
         "type, decltype, argtype, compute, cast, node"),
    # The type of some nodes
    Rule("string-initializer", "a string that initializes an array has the type of the array in "
         "Clang and is no lvalue; in subc those are the initializer's (key `init`)", ALL,
         ("StringLiteral", "ParenExpr", "UnaryOperator", "GenericSelectionExpr", "ChooseExpr"), ALL,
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
    Rule("knr-prototype", "Clang refers to a K&R definition after a prototype as to a function "
         "without one; in subc it has the composite type (C11 6.2.7p4), and so has the "
         "declaration in both, which is compared", ALL,
         ("DeclRefExpr", "ImplicitCastExpr", "ParenExpr"), ALL, "type"),
    Rule("typedef-tag", "`typedef struct {} R`: the type `R` without its sugar is `struct R` in "
         "Clang 23, `R` in 18, in Apple's and in subc", LLVM_23, ALL, ALL, "type"),
    Rule("compute-qualifiers", "Clang does the `+=` and `-=` of a qualified pointer in the type of "
         "that object, qualifiers too; in subc in the type of its value", ALL,
         ("CompoundAssignOperator",), ALL, "compute"),
    Rule("builtin-fn-type", "a reference to a builtin that is only there to be called, or in an "
         "arm that is not chosen, has no type of a function in Clang; `decltype` has it, and is "
         "compared", ALL,
         ("DeclRefExpr", "ParenExpr", "UnaryOperator", "GenericSelectionExpr", "ChooseExpr"), ALL,
         "type"),
    Rule("builtin-nonnull", "Clang 23 writes twice `_Nonnull` at a parameter of a library function "
         "that its builtin says is never null", LLVM_23, ("ParmVarDecl",), ("FunctionDecl",),
         "type"),
    Rule("va-list-reference", "where `va_list` is no array, `__builtin_va_start`, `_copy` and "
         "`_end` take it by reference in Clang; in subc by value (issue 01a29be4-96e8): the types "
         "of the function, and the conversion that reads the argument", ALL,
         ("ImplicitCastExpr", "DeclRefExpr"), ALL, "type, decltype, node"),
    Rule("array-literal", "a compound literal that initializes an array is no lvalue in Clang, as "
         "a string there", ALL, ("CompoundLiteralExpr", "ParenExpr", "UnaryOperator",
                                 "GenericSelectionExpr", "ChooseExpr"),
         ("VarDecl", "CompoundLiteralExpr", "ParenExpr", "UnaryOperator", "Association",
          "ChooseExpr"), "category"),
    # Attributes
    Rule("dropped-attribute", "subc drops the attribute, as src/attrs.def says: DROP or IGNORE, "
         "without the flag that it is kept on a function or an object if it is on one; never one "
         "on a statement, which subc keeps", ALL, ALL, ALL, "attribute"),
    Rule("label-attribute", "Clang 18's output does not have the attributes of a label", OLD,
         ("LabelStmt",), ALL, "attribute"),
    # A node of one side
    Rule("string-braces", "the braces around a string that initializes a whole array are a list in "
         "Clang", ALL, ("InitListExpr",), ("VarDecl", "CompoundLiteralExpr"), "node"),
    Rule("loop-hint", "a `#pragma clang loop` makes an AttributedStmt of the loop after it in "
         "Clang", ALL, ("AttributedStmt",), ALL, "node"),
    Rule("empty-declaration", "a `;` at file scope is an EmptyDecl in Clang", ALL, ("EmptyDecl",),
         ALL, "node"),
    Rule("constant-expr", "Clang marks the place of a constant expression; its value is compared "
         "where subc has it", ALL, ("ConstantExpr",), ALL, "node"),
    Rule("opaque-value", "of `a ?: b` Clang has the value of `a` twice, as the condition too", ALL,
         ("BinaryConditionalOperator",), ALL, "node"),
    Rule("atomic-call", "an atomic builtin is an AtomicExpr in Clang, with its operands in an "
         "order of their own; in subc it is a call", ALL, ("AtomicExpr",), ALL, "node"),
    Rule("atomic-flag", "`__atomic_test_and_set` and `__atomic_clear` too are an AtomicExpr in "
         "Clang 23 and Apple's, which convert their pointer to `char *`, not to `volatile void *`",
         NEW, ("AtomicExpr",), ALL, "node"),
    Rule("atomic-float-argument", "an `_Atomic float` passed to `...` is promoted to `double` in "
         "subc (C11 6.5.2.2p6), not in Clang", ALL, ("ImplicitCastExpr",), ("CallExpr",), "node"),
    Rule("elided-update", "a list without braces that starts over an initialized whole: Clang "
         "forgets the whole (C11 6.7.9p19 does not say that it may)", ALL,
         ("InitListExpr", "ImplicitValueInitExpr"), ALL, "node"),
    Rule("union-update", "a designator of another member of a union that was initialized whole: "
         "Clang keeps the whole, as if the designator changed a part of it, though nothing of it "
         "is left (C11 6.7.9p19)", ALL, ("DesignatedInitUpdateExpr",), ALL, "node"),
    Rule("implicit-parameter", "Clang makes parameters without names for a function that is "
         "declared with a typedef or a `typeof`, or with `()` after a prototype; their types are "
         "those in the type of the function, which is compared", ALL, ("FunctionDecl",), ALL,
         "node"),
    Rule("enumerator-tag", "a tag declared in the value of an enumerator is in the enumeration in "
         "Clang; in subc it is a declaration after it, or in a body nowhere", ALL, ("EnumDecl",),
         ALL, "node"),
    Rule("struct-value-member", "of the member of a structure that is a value, Clang 23 and "
         "Apple's make an object with a lifetime, read the member from it, or, for an array that "
         "nothing uses, convert it to a pointer, and call it an xvalue", NEW,
         ("ExprWithCleanups", "MaterializeTemporaryExpr", "ImplicitCastExpr", "MemberExpr",
          "ParenExpr", "UnaryOperator", "GenericSelectionExpr", "ChooseExpr"), ALL,
         "node, category"),
    Rule("complex-operand", "Clang 23 and Apple's leave the real operand beside a complex one real",
         NEW, ALL, ("BinaryOperator", "CompoundAssignOperator"), "node"),
    Rule("type-trait-types", "Clang 23 and Apple's have the types of a TypeTraitExpr as children",
         NEW, ("TypeTraitExpr",), ALL, "node"),
    Rule("classify-type", "Clang 23 converts the argument of `__builtin_classify_type`", LLVM_23,
         ("ImplicitCastExpr",), ("CallExpr",), "node"),
]
RULE_NAMED = {rule.name: rule for rule in RULES}

# The operators whose real operand the versions of NEW leave as it is beside a complex one.
COMPLEX_OPERATORS = ("+", "-", "*", "/", "==", "!=")
COMPLEX_ASSIGNMENTS = ("+=", "-=", "*=", "/=")
FLAG_BUILTINS = ("__atomic_test_and_set", "__atomic_clear")
# The builtins that take a `va_list` by reference where it is no array, and how Clang writes that.
VA_BUILTINS = ("__builtin_va_start", "__builtin_va_copy", "__builtin_va_end")
VA_REFERENCE = "__builtin_va_list &"
# The type of a builtin function in Clang where it is named, and what it adds to one of a parameter.
BUILTIN_TYPE = "<builtin fn type>"
NONNULL = " _Nonnull _Nonnull"
LOOPS = ("WhileStmt", "DoStmt", "ForStmt")
# {kind of a statement: the children whose value, if they are expressions, nothing uses}.
UNUSED_CHILDREN = {"CompoundStmt": range(1 << 31), "LabelStmt": (0,), "CaseStmt": (2,),
                   "DefaultStmt": (0,), "AttributedStmt": (0,), "IfStmt": (1, 2),
                   "SwitchStmt": (1,), "WhileStmt": (1,), "DoStmt": (0,), "ForStmt": (0, 2, 3)}
# {kind: the children whose type the node's own comes from}.
TYPE_SOURCES = {"ParenExpr": (0,), "ImplicitCastExpr": (0,), "UnaryOperator": (0,),
                "CallExpr": (0,), "ConditionalOperator": (1, 2),
                "BinaryConditionalOperator": (0, 1, 2), "BinaryOperator": (0, 1),
                "CompoundAssignOperator": (1,)}


# ---------------------------------------------------------------------------------------------
# The bounds that Apple's Clang folds

# The nodes that have the bounds of an array of variable length as children, and the key that has
# the type.
BOUND_HOLDERS = {"TypedefDecl": "type", "UnaryExprOrTypeTraitExpr": "argtype"}
# The value of an object that is not constant: no number is it, nor what is computed with it.
NOT_CONSTANT = float("nan")
INT_MAX = (1 << 31) - 1


def folded_bounds(x, y):
    """[(a bound as subc has it, the number that Clang has there, whether it is not in the list of
    parameters of a function)] for the bounds in which the text x of a type of Clang's differs from
    subc's, y, none if the two are the same; None if they differ in anything else."""
    pattern, bounds, end = "", [], 0
    for m in BOUND_RE.finditer(y):
        bounds.append((m.group(0)[1:-1], not in_parameters(y[:m.start()])))
        pattern += rf"{re.escape(y[end:m.start()])}\[(?:(\d+)|{re.escape(bounds[-1][0])})\]"
        end = m.end()
    m = re.fullmatch(pattern + re.escape(y[end:]), x)
    return m and [(bound, int(n), is_outside) for (bound, is_outside), n in zip(bounds, m.groups())
                  if n is not None]


def in_parameters(before):
    """Whether what follows the start of the text of a type is in a list of parameters, by the
    parentheses that are open: only that of a declarator is before a `*`."""
    before, count = BOUND_RE.sub("", before), 1
    while count:
        before, count = re.subn(r"\([^()]*\)", "", before)
    return re.search(r"\((?![*^])", before) is not None


def value_of_bound(text, value_of_name):
    """The value of a bound, by its text in a type and what value_of_name(name) says of the objects
    and enumerators in it, maybe NOT_CONSTANT, or None if these do not tell it.

    It is computed by Python, so only what is the same in C is read: integers without a suffix,
    names, `+`, `-`, `*` and `,`, which Python writes as C does, with each operand and each result
    from 0 to INT_MAX, the values that every type of C from `int` on has, so that no promotion or
    conversion changes one and nothing wraps around. A cast is not read, though `(T)-1` is one that
    Python takes for a subtraction: value_of_name() knows no value of a type `T`."""
    def value(node):
        res = None
        if isinstance(node, ast.Constant) and type(node.value) is int:  # pylint: disable=C0123
            res = node.value
        elif isinstance(node, ast.Name):
            res = value_of_name(node.id)
        elif isinstance(node, ast.Tuple) and node.elts:
            res = value(node.elts[-1])
        elif isinstance(node, ast.BinOp) and isinstance(node.op, (ast.Add, ast.Sub, ast.Mult)):
            x, y = value(node.left), value(node.right)
            if x is not None and y is not None:
                res = x + y if isinstance(node.op, ast.Add) else \
                    x - y if isinstance(node.op, ast.Sub) else x * y
        return None if res is not None and (res < 0 or res > INT_MAX) else res

    if not text.isascii():
        return None  # Python takes some letters for others in a name
    try:
        return value(ast.parse(text, mode="eval").body)
    except (SyntaxError, ValueError, RecursionError, MemoryError):
        return None


# ---------------------------------------------------------------------------------------------
# The attributes subc drops

ATTRIBUTE_TABLE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "src",
                               "attrs.def")
ATTRIBUTE_RE = re.compile(r"(?m)^ATTR\(\s*\w+,\s*\w+,\s*(\w+),\s*([\w\s|]+),")
ATTRIBUTE_NAME_RE = re.compile(r"(?m)^ATTR\(\s*(\w+)")
# The flags of an attribute with the action DROP that sema keeps on a declaration of a kind.
KEPT_FLAGS = {"F_KEPT_FUNCTION": "FunctionDecl", "F_KEPT_OBJECT": "VarDecl"}


@lru_cache(maxsize=None)
def attribute_table():
    """What read_attributes() makes of src/attrs.def. Raises TreeError if it cannot be read."""
    try:
        with open(ATTRIBUTE_TABLE, encoding="utf-8") as f:
            return read_attributes(f.read())
    except OSError as e:
        raise TreeError(f"cannot read subc's table of the attributes: {e}") from None


def read_attributes(text):
    """For each attribute that subc drops by the text of its table, named as tree_clang.py names
    those of Clang (in lower case, without `_`), the kinds of the nodes on which it keeps it all the
    same. Raises TreeError if the text has another form."""
    names, entries = ATTRIBUTE_NAME_RE.findall(text), ATTRIBUTE_RE.findall(text)
    flags = {w for _, said in entries for w in re.findall(r"\w+", said)}
    if len(names) != len(entries) or not KEPT_FLAGS.keys() <= flags or \
            not {action for action, _ in entries} <= {"ACT", "REJECT", "DROP", "IGNORE"}:
        raise TreeError(f"{ATTRIBUTE_TABLE} has another form than this script knows")
    kept, others = {}, set()
    for name, (action, said) in zip(names, entries):
        name = name.lower().replace("_", "")
        if action not in ("DROP", "IGNORE"):
            others.add(name)
        kept.setdefault(name, set()).update(
            kind for flag, kind in KEPT_FLAGS.items() if flag in re.findall(r"\w+", said))
    return {name: kinds for name, kinds in kept.items() if name not in others}


def drops_attribute(name, kind):
    """Whether subc drops the attribute with that name (as in attribute_table()) on a node of the
    kind: Sema_actOnAttr() decides for a declaration. A statement keeps each that can be on it."""
    kept = attribute_table().get(name)
    return kept is not None and kind != "AttributedStmt" and kind not in kept


# ---------------------------------------------------------------------------------------------
# The nodes that one side alone has


def is_cast(node, cast):
    """Whether a node is an implicit conversion of the kind cast, a value."""
    return node.kind == "ImplicitCastExpr" and node.keys.get("cast") == cast and \
        node.keys.get("category") == "prvalue" and len(node.kids) == 1


def is_read(node):
    """Whether a node is the conversion that reads an object, with the type of that."""
    if not is_cast(node, "LValueToRValue") or "type" not in node.kids[0].keys:
        return False
    to, of = node.keys["type"], node.kids[0].keys["type"]
    return to.desugared == unqualified(of.desugared) and \
        to.text in (unqualified(of.text), to.desugared)


def is_decay(node):
    """Whether a node is the conversion of an array or a function to a pointer, with its type."""
    return (is_cast(node, "ArrayToPointerDecay") or is_cast(node, "FunctionToPointerDecay")) and \
        "type" in node.kids[0].keys and \
        node.keys["type"].desugared == decayed(node.kids[0].keys["type"].desugared)


def decayed(text):
    """The text of the pointer that a value of an array or a function type, with that text, becomes,
    or None if it is that of another type."""
    m = DECLARATOR_END_RE.search(text)
    if m is None:
        return None
    before, after = text[:m.start()], text[m.end():]
    space = "" if before.endswith(("*", "(", " ")) else " "
    if after.startswith(("[", "(")):
        return f"{before}{space}(*){after}"
    return f"{before}{space}*{after}"


def own_parameters(text):
    """The parameters in the text of a function type, with their parentheses, or None if it is that
    of another type: `(int)` of `void (*(int))(long)`."""
    m = DECLARATOR_END_RE.search(text)
    if m is None or not text.startswith("(", m.start()):
        return None
    depth = 0
    for i in range(m.start(), len(text)):
        depth += {"(": 1, ")": -1}.get(text[i], 0)
        if depth == 0:
            return text[m.start():i + 1]
    return None


def unqualified(text):
    """The text of a type without its own qualifiers."""
    if text.endswith(("*", ")", "]")):
        return text
    return re.sub(rf"(?<=\*){QUALIFIER}(?: {QUALIFIER})*$", "", text) if "*" in text \
        else re.sub(rf"^(?:{QUALIFIER} )+", "", text)


def unqualified_pointer(text):
    """The text of the type of a pointer without its own qualifiers, which are in the innermost
    parentheses of one to an array or to a function: `int (*)[3]` of `int (*volatile)[3]`."""
    own = re.search(r"\(\*[^()]*(?=\))", text)
    if own is None:
        return unqualified(text)
    return text[:own.start()] + unqualified(own.group(0)) + text[own.end():]


def without_parens(node):
    """What is in the parentheses that a node is."""
    while node.kind == "ParenExpr" and node.kids:
        node = node.kids[0]
    return node


def is_selection(parent, child):
    """Whether a node with the type and the value of one in it is that of its child: parentheses,
    `__extension__`, and what `_Generic` and `__builtin_choose_expr` select."""
    kind = parent.kind
    return kind in ("ParenExpr", "Association") or \
        kind == "UnaryOperator" and parent.keys.get("op") == "__extension__" or \
        kind == "ChooseExpr" and any(
            kid is child and str(i) == parent.keys.get("chosen")
            for i, kid in enumerate(parent.kids)) or \
        kind == "GenericSelectionExpr" and "selected" in child.keys


def is_other_arm(parent, child):
    """Whether a node is the arm of a `_Generic` or a `__builtin_choose_expr` that is not chosen."""
    return parent.kind == "GenericSelectionExpr" and child.kind == "Association" and \
        "selected" not in child.keys or \
        parent.kind == "ChooseExpr" and any(
            kid is child and str(3 - i) == parent.keys.get("chosen")
            for i, kid in enumerate(parent.kids[1:], 1))


def selected(node):
    """What a node is under those of is_selection()."""
    while True:
        inside = next((kid for kid in node.kids if is_selection(node, kid)), None)
        if inside is None:
            return node
        node = inside


def is_unused(parent, index):
    """Whether nothing uses the value of a child of a node: it is a statement, a part of a `for`,
    converted to `void` or on the left side of a `,`."""
    if index in UNUSED_CHILDREN.get(parent.kind, ()):
        return True
    return parent.kind in ("CStyleCastExpr", "ImplicitCastExpr") and \
        parent.keys.get("cast") == "ToVoid" or \
        parent.kind == "BinaryOperator" and parent.keys.get("op") == "," and index == 0


def function_named(node):
    """The name of the function that a node refers to, under conversions and those of
    is_selection(), or None."""
    node = selected(node)
    while node.kind == "ImplicitCastExpr" and node.kids:
        node = selected(node.kids[0])
    return node.keys.get("name") if node.kind == "DeclRefExpr" else None


def callee_of(call):
    """The name of the function that a call names directly, maybe selected, or None."""
    return function_named(call.kids[0]) if call.kind == "CallExpr" and call.kids else None


def by_value(t):
    """A Type of Clang's with each `va_list` that is a reference as a value."""
    return tuple(text.replace(VA_REFERENCE, VA_REFERENCE[:-2]) for text in t[:2])


def count_nodes(root):
    """The number of nodes of a tree, with the attributes."""
    count, todo = 0, [root]
    while todo:
        node = todo.pop()
        count += 1 + len(node.attrs)
        todo += node.kids
    return count


class NodeRules:
    """The part of a Comparison (tree_compare.py) that is about nodes of one side:
    apply_node_rules() takes them off a Frame, so that what is in them is compared with the other
    side's node."""

    def skip(self, side, nodes=1):
        """Count nodes of a side (0 for Clang's) that a rule passes over."""
        self.walked[side] += nodes

    def pass_over(self, frame, side, nodes):
        """Pass over nodes of a side (0 for Clang's) with all that is in them; what no table has is
        reported at the frame."""
        todo = list(nodes)
        while todo:
            node = todo.pop()
            for what in node.unknown:
                self.unread(frame, side, what)
            todo += node.kids + node.attrs
            self.skip(side)

    def leave_out(self, frame, side, root, why):
        """Pass over a node of a side (0 for Clang's) with all that is in it, which is counted as
        why."""
        self.pass_over(frame, side, [root])
        (self.result.not_in_clang if side else self.result.not_in_subc)[why] += 1

    def strip(self, frame, side, name):
        """Take off the implicit conversion that a side (0 for Clang's) has at a frame, by the rule
        name."""
        node = frame.b if side else frame.a
        operand = node.kids[0]
        for key in PLACE_KEYS & node.keys.keys():
            operand.keys[key] = node.keys[key]
        for what in node.unknown:
            self.unread(frame, side, what)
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
                     self.elided_update, self.union_update, self.string_braces, self.loop_hint,
                     self.va_list_read, self.folded_conversion, self.folded_nodes):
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
        """struct-value-member: the read of a member of a value, or its conversion, for an array
        that nothing uses."""
        a, b, parent = frame.a, frame.b, frame.parent
        if "struct-value-member" in self.active and \
                (is_read(a) or is_decay(a) and parent is not None
                 and is_unused(parent.b, frame.index)) and \
                a.kids[0].kind == b.kind and \
                selected(a.kids[0]).kind == selected(b).kind == "MemberExpr" and \
                a.kids[0].keys["category"] == "xvalue" and b.keys["category"] == "prvalue":
            self.strip(frame, 0, "struct-value-member")

    def classified_argument(self, frame):
        """classify-type: the read or the conversion of the argument."""
        a, b, parent = frame.a, frame.b, frame.parent
        if "classify-type" in self.active and (is_read(a) or is_decay(a)) and \
                not is_cast(b, a.keys["cast"]) and parent is not None and \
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
        """complex-operand: the conversion of the real operand, of an assignment the right one."""
        a, b, parent = frame.a, frame.b, frame.parent
        if "complex-operand" in self.active and is_cast(b, "FloatingRealToComplex") and \
                not is_cast(a, "FloatingRealToComplex") and parent is not None and \
                (parent.a.kind == "BinaryOperator" and
                 parent.a.keys["op"] in COMPLEX_OPERATORS or
                 parent.a.kind == "CompoundAssignOperator" and frame.index == 1 and
                 parent.a.keys["op"] in COMPLEX_ASSIGNMENTS) and \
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
                selected(callee.kids[0]).keys.get("declkind") != "FunctionDecl":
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
        self.leave_out(frame, 1, callee, "the function of an atomic builtin but for its name")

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
            self.leave_out(frame, 1, base, "the whole that a list without braces changes")
            self.rule("elided-update", frame)
        elif frame.elided and parent is not None and \
                (a.kind, b.kind) == ("ImplicitValueInitExpr", "NoInitExpr"):
            hole = Node(a.kind)
            hole.keys, hole.kids, hole.unknown = b.keys, b.kids, b.unknown
            frame.b = hole
            self.rule("elided-update", frame)

    def union_update(self, frame):
        """union-update: the update, and what it changes. A list has the key `field`, the member
        that it initializes, if it is that of a union."""
        a, b = frame.a, frame.b
        if a.kind == "DesignatedInitUpdateExpr" and b.kind == "InitListExpr" and \
                b.keys.get("overridden") == "1" and "field" in b.keys and len(a.kids) == 2 and \
                "field" in a.kids[1].keys and \
                all(a.keys.get(k) == a.kids[1].keys.get(k) for k in ("type", "category")):
            base, changes = a.kids
            for key in PLACE_KEYS & a.keys.keys():
                changes.keys[key] = a.keys[key]
            changes.unknown += a.unknown
            frame.a = changes
            del b.keys["overridden"]
            self.skip(0)
            self.leave_out(frame, 0, base, "the union that another member of it replaces")
            self.rule("union-update", frame, a)

    def string_braces(self, frame):
        """string-braces: the list with the string."""
        a, b, parent = frame.a, frame.b, frame.parent
        if a.kind != "InitListExpr" or "init" not in b.keys or parent is None or \
                parent.a.kind not in RULE_NAMED["string-braces"].parents or len(a.kids) != 1:
            return
        string = a.kids[0]
        if string.kind == b.kind and a.keys["category"] == "prvalue" and \
                (string.keys.get("first"), string.keys.get("last")) == (0, 0) and \
                self.is_initialized(a.keys["type"], b.keys["init"]):
            del string.keys["first"], string.keys["last"]
            for what in a.unknown:
                self.unread(frame, 0, what)
            self.rule("string-braces", frame)
            frame.a = string
            self.skip(0)

    def loop_hint(self, frame):
        """loop-hint: the AttributedStmt."""
        a, b = frame.a, frame.b
        if a.kind == "AttributedStmt" and b.kind in LOOPS and len(a.kids) == 1 and \
                a.kids[0].kind == b.kind and a.attrs and not a.unknown and \
                all(x.keys["name"] == "loophint" and not x.unknown for x in a.attrs):
            self.rule("loop-hint", frame)
            self.skip(0, 1 + len(a.attrs))
            frame.a = a.kids[0]

    def va_list_read(self, frame):
        """va-list-reference: the conversion that reads the `va_list`."""
        a, b, parent = frame.a, frame.b, frame.parent
        if is_read(b) and not is_cast(a, "LValueToRValue") and parent is not None and \
                callee_of(parent.a) in VA_BUILTINS and 0 < frame.index <= \
                parent.a.kids[0].keys["type"].text.count(VA_REFERENCE):
            self.strip(frame, 1, "va-list-reference")

    def folded_conversion(self, frame):
        """folded-bound: the conversion between two pointers to arrays of variable length, whose
        types are one in Clang: an implicit one is not there, that of a cast is none."""
        a, b = frame.a, frame.b
        if "folded-bound" not in self.active or b.keys.get("cast") != "BitCast" or \
                len(b.kids) != 1 or "type" not in a.keys or "type" not in b.kids[0].keys:
            return
        ways = [self.folded(a.keys["type"], t) for t in (b.keys["type"], b.kids[0].keys["type"])]
        if None in ways or not any(ways):
            return
        if is_cast(b, "BitCast") and not is_cast(a, "BitCast"):
            self.strip(frame, 1, "folded-bound")
        elif a.kind == b.kind == "CStyleCastExpr" and a.keys["cast"] == "NoOp" and \
                a.kids[0].keys.get("type") == a.keys["type"]:
            b.keys["cast"] = "NoOp"
            self.rule("folded-bound", frame)

    def folded_nodes(self, frame):
        """folded-bound: the bounds that are nodes, of a type in which Clang has nothing but
        numbers."""
        a, b = frame.a, frame.b
        key = BOUND_HOLDERS.get(a.kind)
        if "folded-bound" not in self.active or a.kind != b.kind or a.kids or not b.kids or \
                key not in a.keys or key not in b.keys:
            return
        x, y = (Type(t, t, None) if isinstance(t, str) else t for t in (a.keys[key], b.keys[key]))
        if BOUND_RE.search(x.text) is None and len(b.kids) <= x.text.count("[") and \
                self.folded(x, y):
            for bound in b.kids:
                self.leave_out(frame, 1, bound, "the expression of a bound that is a "
                               "number in Clang's")
            b.kids = []
            self.rule("folded-bound", frame)
