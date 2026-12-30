#!/usr/bin/env python3
"""
test_tree_kinds.py - whether the inputs of tests/trees/inputs.txt have every kind of node that subc
makes: a row of ROWS for each enumerator of the enumerations in ENUMERATIONS, as the headers have
them, says how it shows in the trees of subc (src/TreeDump.h), or why it cannot. An enumerator
without a row fails, and so do a row without an enumerator and one that no input shows.

Each file of the directory of the inputs must be in the list too, or be named in a comment there as
one that subc refuses (`# inputs/FILE.c: WHY`), and must then be refused.

Usage: test_tree_kinds.py --subc SUBC [--list FILE]
"""

import argparse
import glob
import os
import re
import sys
import tempfile
from collections import namedtuple

sys.dont_write_bytecode = True

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "..", "..", "src")
sys.path.insert(0, HERE)

# pylint: disable=wrong-import-position
from tree_mutations import compare_trees
from reference_compilers import Runner, sanitized
from subc_status import set_sanitizer_status
from tree_subc import SubcDump

# {the enumeration: the header it is in}.
ENUMERATIONS = {"ExprKind": "Expr.h", "ExprOp": "Expr.h", "CastKind": "Expr.h",
                "StmtKind": "Stmt.h", "InitKind": "Init.h"}
TARGET = "x86_64-linux-gnu"
TIMEOUT = 60  # seconds, for one file
NOT_LISTED_RE = re.compile(r"#\s*(\S+\.c): ")

# A node by which an enumerator shows: its KIND, or None for any; its keys, with a value, ANY for
# whatever they have, None for one that is not there; the KIND of its parent, or None for any.
Shown = namedtuple("Shown", "kind keys parent")
ANY = object()


def shown(kind, parent=None, **keys):
    """A row of one Shown."""
    return (Shown(kind, keys, parent),)


def cast(name):
    """The row of a conversion that is written as a cast, and made without one."""
    return implicit(name) + explicit(name)


def implicit(name):
    """The row of a conversion that is never one of a cast alone."""
    return shown("ImplicitCastExpr", cast=name)


def explicit(name):
    """The row of a conversion that only a cast makes."""
    return shown("CStyleCastExpr", cast=name)


def unary(op, postfix=None):
    """The row of a unary operator."""
    return shown("UnaryOperator", op=op, postfix=postfix)


def binary(op):
    """The row of a binary operator."""
    return shown("BinaryOperator", op=op)


def compound(op):
    """The row of a compound assignment."""
    return shown("CompoundAssignOperator", op=op)


# {enumerator: the nodes by which it shows, all of them, or a text: why no input can show it}.
ROWS = {
    # ExprKind
    "EXPR_INT_LITERAL": shown("IntegerLiteral"),
    "EXPR_FLOAT_LITERAL": shown("FloatingLiteral"),
    "EXPR_CHAR_LITERAL": shown("CharacterLiteral"),
    "EXPR_ENUM_CONST": shown("DeclRefExpr", declkind="EnumConstantDecl"),
    "EXPR_PAREN": shown("ParenExpr"),
    "EXPR_UNARY": shown("UnaryOperator"),
    "EXPR_BINARY": shown("BinaryOperator"),
    "EXPR_CONDITIONAL": shown("ConditionalOperator") + shown("BinaryConditionalOperator"),
    "EXPR_OPAQUE_VALUE": shown("OpaqueValueExpr"),
    "EXPR_CAST": shown("CStyleCastExpr"),
    "EXPR_IMPLICIT_CAST": shown("ImplicitCastExpr"),
    "EXPR_SIZEOF": shown("UnaryExprOrTypeTraitExpr", name="sizeof", argtype=None) +
                   shown("UnaryExprOrTypeTraitExpr", name="sizeof", argtype=ANY),
    "EXPR_ALIGNOF": shown("UnaryExprOrTypeTraitExpr", name="alignof") +
                    shown("UnaryExprOrTypeTraitExpr", name="__alignof"),
    "EXPR_DECL_REF": shown("DeclRefExpr", declkind="VarDecl") +
                     shown("DeclRefExpr", declkind="ParmVarDecl") +
                     shown("DeclRefExpr", declkind="FunctionDecl"),
    "EXPR_OVERLOAD_REF": shown("UnresolvedLookupExpr"),
    "EXPR_STRING_LITERAL": shown("StringLiteral"),
    "EXPR_SUBSCRIPT": shown("ArraySubscriptExpr"),
    "EXPR_CALL": shown("CallExpr"),
    "EXPR_MEMBER": shown("MemberExpr", arrow=None) + shown("MemberExpr", arrow="1"),
    "EXPR_ASSIGN": shown("BinaryOperator", op="=") + shown("CompoundAssignOperator"),
    "EXPR_GENERIC": shown("GenericSelectionExpr"),
    "EXPR_CHOOSE": shown("ChooseExpr", chosen="1") + shown("ChooseExpr", chosen="2"),
    "EXPR_OFFSETOF": shown("OffsetOfExpr"),
    "EXPR_TYPES_COMPATIBLE": shown("TypeTraitExpr"),
    "EXPR_VA_ARG": shown("VAArgExpr"),
    "EXPR_PREDEFINED": shown("PredefinedExpr", name="__func__") +
                       shown("PredefinedExpr", name="__FUNCTION__") +
                       shown("PredefinedExpr", name="__PRETTY_FUNCTION__"),
    "EXPR_TRANSPARENT_UNION": shown("CompoundLiteralExpr", category="prvalue"),
    "EXPR_COMPOUND_LITERAL": shown("CompoundLiteralExpr", category="lvalue"),
    "EXPR_RECOVERY": "it stands for an expression with an error, after which there are no trees",
    # ExprOp
    "EXPR_OP_PLUS": unary("+"),
    "EXPR_OP_MINUS": unary("-"),
    "EXPR_OP_NOT": unary("~"),
    "EXPR_OP_LNOT": unary("!"),
    "EXPR_OP_EXTENSION": unary("__extension__"),
    "EXPR_OP_ADDR": unary("&"),
    "EXPR_OP_DEREF": unary("*"),
    "EXPR_OP_PRE_INC": unary("++"),
    "EXPR_OP_PRE_DEC": unary("--"),
    "EXPR_OP_POST_INC": unary("++", "1"),
    "EXPR_OP_POST_DEC": unary("--", "1"),
    "EXPR_OP_MUL": binary("*"),
    "EXPR_OP_DIV": binary("/"),
    "EXPR_OP_REM": binary("%"),
    "EXPR_OP_ADD": binary("+"),
    "EXPR_OP_SUB": binary("-"),
    "EXPR_OP_SHL": binary("<<"),
    "EXPR_OP_SHR": binary(">>"),
    "EXPR_OP_LT": binary("<"),
    "EXPR_OP_GT": binary(">"),
    "EXPR_OP_LE": binary("<="),
    "EXPR_OP_GE": binary(">="),
    "EXPR_OP_EQ": binary("=="),
    "EXPR_OP_NE": binary("!="),
    "EXPR_OP_AND": binary("&"),
    "EXPR_OP_XOR": binary("^"),
    "EXPR_OP_OR": binary("|"),
    "EXPR_OP_LAND": binary("&&"),
    "EXPR_OP_LOR": binary("||"),
    "EXPR_OP_COMMA": binary(","),
    "EXPR_OP_ASSIGN": binary("="),
    "EXPR_OP_MUL_ASSIGN": compound("*="),
    "EXPR_OP_DIV_ASSIGN": compound("/="),
    "EXPR_OP_REM_ASSIGN": compound("%="),
    "EXPR_OP_ADD_ASSIGN": compound("+="),
    "EXPR_OP_SUB_ASSIGN": compound("-="),
    "EXPR_OP_SHL_ASSIGN": compound("<<="),
    "EXPR_OP_SHR_ASSIGN": compound(">>="),
    "EXPR_OP_AND_ASSIGN": compound("&="),
    "EXPR_OP_XOR_ASSIGN": compound("^="),
    "EXPR_OP_OR_ASSIGN": compound("|="),
    # CastKind
    "CAST_NOOP": cast("NoOp"),
    "CAST_INTEGRAL": cast("IntegralCast"),
    "CAST_INTEGRAL_TO_BOOLEAN": cast("IntegralToBoolean"),
    "CAST_INTEGRAL_TO_FLOATING": cast("IntegralToFloating"),
    "CAST_FLOATING_TO_INTEGRAL": cast("FloatingToIntegral"),
    "CAST_FLOATING_TO_BOOLEAN": cast("FloatingToBoolean"),
    "CAST_FLOATING": cast("FloatingCast"),
    "CAST_LVALUE_TO_RVALUE": implicit("LValueToRValue"),
    "CAST_ATOMIC_TO_NON_ATOMIC": implicit("AtomicToNonAtomic"),
    "CAST_NON_ATOMIC_TO_ATOMIC": implicit("NonAtomicToAtomic"),
    "CAST_ARRAY_TO_POINTER_DECAY": implicit("ArrayToPointerDecay"),
    "CAST_FUNCTION_TO_POINTER_DECAY": implicit("FunctionToPointerDecay"),
    "CAST_BUILTIN_FN_TO_FN_PTR": implicit("BuiltinFnToFnPtr"),
    "CAST_NULL_TO_POINTER": cast("NullToPointer"),
    "CAST_BITCAST": cast("BitCast"),
    "CAST_POINTER_TO_BOOLEAN": cast("PointerToBoolean"),
    "CAST_POINTER_TO_INTEGRAL": explicit("PointerToIntegral"),
    "CAST_INTEGRAL_TO_POINTER": explicit("IntegralToPointer"),
    "CAST_TO_VOID": explicit("ToVoid"),
    "CAST_TO_UNION": explicit("ToUnion"),
    "CAST_FLOATING_REAL_TO_COMPLEX": cast("FloatingRealToComplex"),
    "CAST_FLOATING_COMPLEX_TO_REAL": cast("FloatingComplexToReal"),
    "CAST_FLOATING_COMPLEX_TO_BOOLEAN": cast("FloatingComplexToBoolean"),
    "CAST_FLOATING_COMPLEX": cast("FloatingComplexCast"),
    "CAST_FLOATING_COMPLEX_TO_INTEGRAL_COMPLEX": cast("FloatingComplexToIntegralComplex"),
    "CAST_INTEGRAL_REAL_TO_COMPLEX": cast("IntegralRealToComplex"),
    "CAST_INTEGRAL_COMPLEX_TO_REAL": cast("IntegralComplexToReal"),
    "CAST_INTEGRAL_COMPLEX_TO_BOOLEAN": cast("IntegralComplexToBoolean"),
    "CAST_INTEGRAL_COMPLEX": cast("IntegralComplexCast"),
    "CAST_INTEGRAL_COMPLEX_TO_FLOATING_COMPLEX": cast("IntegralComplexToFloatingComplex"),
    # StmtKind
    "STMT_NULL": shown("NullStmt"),
    "STMT_COMPOUND": shown("CompoundStmt"),
    "STMT_DECL": shown("DeclStmt"),
    "STMT_EXPR": shown(None, "CompoundStmt", category=ANY),
    "STMT_IF": shown("IfStmt"),
    "STMT_SWITCH": shown("SwitchStmt"),
    "STMT_CASE": shown("CaseStmt"),
    "STMT_DEFAULT": shown("DefaultStmt"),
    "STMT_WHILE": shown("WhileStmt"),
    "STMT_DO": shown("DoStmt"),
    "STMT_FOR": shown("ForStmt"),
    "STMT_LABEL": shown("LabelStmt"),
    "STMT_GOTO": shown("GotoStmt"),
    "STMT_BREAK": shown("BreakStmt"),
    "STMT_CONTINUE": shown("ContinueStmt"),
    "STMT_RETURN": shown("ReturnStmt"),
    "STMT_ATTRIBUTED": shown("AttributedStmt"),
    # InitKind
    "INIT_EXPR": shown("ImplicitCastExpr", "VarDecl") + shown("ImplicitCastExpr", "InitListExpr"),
    "INIT_STRING": shown("StringLiteral", init=ANY),
    "INIT_LIST": shown("InitListExpr") + shown("ImplicitValueInitExpr", "InitListExpr"),
    "INIT_UPDATE": shown("DesignatedInitUpdateExpr") + shown("NoInitExpr", "InitListExpr"),
    "INIT_ATOMIC": "Clang refuses such an initializer, or has the list alone",
}


def enumerators(text, name):
    """The enumerators of an enumeration in the text of a header."""
    m = re.search(rf"\btypedef enum {name} \{{(.*?)\n\}} {name};", text, re.DOTALL)
    if m is None:
        return []
    return re.findall(r"(?m)^\s*([A-Z]\w*)\b", re.sub(r"//.*|/\*.*?\*/", "", m.group(1)))


def tell(row):
    """The text of a Shown."""
    keys = ["no " + k if v is None else k if v is ANY else f"{k}={v}" for k, v in row.keys.items()]
    return " ".join([row.kind or "node"] + keys) + (f" in a {row.parent}" if row.parent else "")


def nodes_of(root):
    """Each node of a declaration with its parent, None for its own."""
    todo = [(root, None)]
    while todo:
        node, parent = todo.pop()
        yield node, parent
        todo += [(kid, node) for kid in node.kids]


def is_shown(row, node, parent):
    """Whether a node, in its parent, is what a Shown says."""
    return row.kind in (None, node.kind) and \
        (row.parent is None or parent is not None and parent.kind == row.parent) and \
        all(key in node.keys if value is ANY else node.keys.get(key) == value
            for key, value in row.keys.items())


class Subc:
    """Runs subc for the trees of a file."""

    def __init__(self, path):
        env = dict(os.environ)
        set_sanitizer_status(env)
        self.path = path
        self.runner = Runner(TIMEOUT, env)
        with tempfile.NamedTemporaryFile(suffix=".c") as empty:
            self.limited = not sanitized(self.runner, path, empty.name)

    def trees(self, path, target):
        """(status, stdout, stderr) for a file."""
        return self.runner.run([self.path, f"--target={target}", "-w", "-fsyntax-only",
                                "-Xsubc-dump-trees", path], self.limited, subc=True)


def find_shown(text, wanted):
    """Take the Shown of a list that are in subc's dump out of it."""
    with tempfile.NamedTemporaryFile("w", suffix=".trees", encoding="utf-8") as f:
        f.write(text)
        f.flush()
        with SubcDump(f.name) as dump:
            for root in iter(dump.next, None):
                for node, parent in nodes_of(root):
                    wanted[:] = [s for s in wanted if not is_shown(s, node, parent)]


def check_rows(failures):
    """Check that the enumerations of the headers and ROWS have the same enumerators."""
    known = set()
    for name, header in ENUMERATIONS.items():
        with open(os.path.join(SRC, header), encoding="utf-8") as f:
            found = enumerators(f.read(), name)
        if not found:
            failures.append(f"{header}: no enumeration {name} is found")
        failures += [f"{e} of {name} has no row" for e in found if e not in ROWS]
        known.update(found)
    failures += [f"the row {e} is for no enumerator" for e in ROWS if e not in known]


def check_not_listed(failures, subc, path, listed):
    """Check the files beside those of the list with a path: each is named in it as one that subc
    refuses, and is."""
    with open(path, encoding="utf-8") as f:
        named = {m.group(1) for m in map(NOT_LISTED_RE.match, f) if m}
    base = os.path.dirname(path)
    there = {os.path.relpath(f, base) for f in glob.glob(os.path.join(base, "inputs", "*.c"))}
    failures += [f"{f}: it is not in the list, nor named as one that subc refuses"
                 for f in sorted(there - named - listed)]
    failures += [f"{f}: named as one that subc refuses, and in the list or not there"
                 for f in sorted(named - (there - listed))]
    for name in sorted(named & there):
        status, _, err = subc.trees(os.path.join(base, name), TARGET)
        if status != 1 or ": error: " not in err:
            failures.append(f"{name}: subc does not refuse it (status {status}): add it to the "
                            f"list\n{err[:1000]}")


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--subc", required=True, metavar="SUBC")
    parser.add_argument("--list", default=os.path.join(HERE, "inputs.txt"), metavar="FILE")
    args = parser.parse_args()
    subc = Subc(args.subc)
    failures = []
    check_rows(failures)

    inputs = compare_trees.read_list(args.list)
    left = [s for row in ROWS.values() if not isinstance(row, str) for s in row]
    for item in inputs:
        status, out, err = subc.trees(item.path, (item.targets or [TARGET])[0])
        if status != 0:
            failures.append(f"{item.name}: subc ended with status {status}: {err[:1000]}")
        elif left:
            find_shown(out, left)
    for enumerator, row in ROWS.items():
        for s in row if not isinstance(row, str) else ():
            if any(s is other for other in left):
                failures.append(f"{enumerator}: no input of the list has a {tell(s)}")
    check_not_listed(failures, subc, args.list, {item.name for item in inputs})

    for failure in failures:
        print(f"FAIL: {failure}")
    print(f"{len(failures)} checks failed" if failures else "all checks passed")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
