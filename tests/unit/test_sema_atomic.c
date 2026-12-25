/// \file test_sema_atomic.c
/// The typed trees of expressions on atomic objects: the kind and the type of every node, for an
/// operand of each category of types, as Clang 18's AST has them, but for the values of atomic
/// type that Clang keeps (the result of a call, of a cast), which have the unqualified type here.

#include "../../src/SemaConstInternal.h"
#include "ParserFixture.h"
#include "test_common.h"

#include <string.h>

/// The number of elements of an array.
#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

// ---------------------------------------------------------------------------------------------
// The description of a tree

/// Append ` 'T'`, the type of \p e, and ` lvalue` for an lvalue, to \p out.
///
/// \param e An expression.
/// \param out Receives the text.
static void describeType(const Expr *e, StringBuffer *out) {
  StringBuffer_append(out, " ");
  QualType_printQuoted(e->type, out);
  if (e->category == VALUE_LVALUE)
    StringBuffer_append(out, " lvalue");
}

/// Append the tree of \p e to \p out, with the kind and the type of every node: `x:'T'` for a
/// name or a literal, `<Kind 'T' X>` for an implicit conversion, `(cast Kind 'T' X)` for a cast,
/// `(op 'T' X Y)` for an operator (`(op= 'T' in 'C' X Y)` for a compound assignment computed in
/// the type C, `(post++ 'T' X)` for a postfix operator), `(.m 'T' X)` and `(->m 'T' X)`,
/// `(call 'T' F X Y)`, `(paren 'T' X)`. ` lvalue` follows the type of an operator that is one.
/// Recursive: for small trees.
///
/// \param e An expression, or NULL (`<null>`).
/// \param out Receives the text.
static void describe(const Expr *e, StringBuffer *out) {
  if (!e) {
    StringBuffer_append(out, "<null>");
    return;
  }
  const Expr *children[3] = {NULL, NULL, NULL};
  char open = '(';
  switch (e->kind) {
  case EXPR_INT_LITERAL:
  case EXPR_FLOAT_LITERAL:
  case EXPR_DECL_REF:
    StringBuffer_appendSprintf(out, "%.*s:", (int)(e->range.end - e->range.start), e->range.start);
    QualType_printQuoted(e->type, out);
    return;
  case EXPR_PAREN:
    StringBuffer_append(out, "(paren");
    children[0] = e->u.paren.sub;
    break;
  case EXPR_UNARY: {
    ExprOp op = e->u.unary.op;
    bool postfix = op == EXPR_OP_POST_INC || op == EXPR_OP_POST_DEC;
    StringBuffer_appendSprintf(out, "(%s%s", postfix ? "post" : "", ExprOp_spelling(op));
    children[0] = e->u.unary.operand;
    break;
  }
  case EXPR_BINARY:
    StringBuffer_appendSprintf(out, "(%s", ExprOp_spelling(e->u.binary.op));
    children[0] = e->u.binary.lhs;
    children[1] = e->u.binary.rhs;
    break;
  case EXPR_ASSIGN:
    StringBuffer_appendSprintf(out, "(%s", ExprOp_spelling(e->u.assign.op));
    children[0] = e->u.assign.lhs;
    children[1] = e->u.assign.rhs;
    break;
  case EXPR_CONDITIONAL:
    StringBuffer_append(out, "(?:");
    children[0] = e->u.conditional.cond;
    children[1] = e->u.conditional.lhs;
    children[2] = e->u.conditional.rhs;
    break;
  case EXPR_CAST:
    StringBuffer_appendSprintf(out, "(cast %s", CastKind_name(e->u.cast.castKind));
    children[0] = e->u.cast.operand;
    break;
  case EXPR_IMPLICIT_CAST:
    open = '<';
    StringBuffer_appendSprintf(out, "<%s", CastKind_name(e->u.cast.castKind));
    children[0] = e->u.cast.operand;
    break;
  case EXPR_SUBSCRIPT:
    StringBuffer_append(out, "([]");
    children[0] = e->u.subscript.lhs;
    children[1] = e->u.subscript.rhs;
    break;
  case EXPR_MEMBER:
    StringBuffer_appendSprintf(
        out,
        "(%s%s",
        e->u.member.arrow ? "->" : ".",
        RecordType_member(e->u.member.record, e->u.member.memberIndex)->name->str.data);
    children[0] = e->u.member.base;
    break;
  case EXPR_SIZEOF:
    StringBuffer_append(out, "(sizeof");
    children[0] = e->u.trait.argExpr;
    break;
  case EXPR_VA_ARG:
    StringBuffer_append(out, "(va_arg");
    children[0] = e->u.vaArg.list;
    break;
  case EXPR_CALL:
    StringBuffer_append(out, "(call");
    children[0] = e->u.call.callee;
    break;
  default:
    TEST_FAIL("a kind of node the rows do not have");
  }
  describeType(e, out);
  if (e->kind == EXPR_ASSIGN && e->u.assign.computeType.type) {
    StringBuffer_append(out, " in ");
    QualType_printQuoted(e->u.assign.computeType, out);
  }
  for (size_t i = 0; i < COUNT(children) && children[i]; ++i) {
    StringBuffer_append(out, " ");
    describe(children[i], out);
  }
  for (unsigned i = 0; e->kind == EXPR_CALL && i < e->u.call.argCount; ++i) {
    StringBuffer_append(out, " ");
    describe(e->u.call.args[i], out);
  }
  StringBuffer_append(out, open == '<' ? ">" : ")");
}

// ---------------------------------------------------------------------------------------------
// The categories of operands

/// The categories, as bits.
enum {
  CAT_INT = 1 << 0,
  CAT_CHAR = 1 << 1,
  CAT_BOOL = 1 << 2,
  CAT_ENUM = 1 << 3,
  CAT_FLOAT = 1 << 4,
  CAT_COMPLEX = 1 << 5,
  CAT_POINTER = 1 << 6,
  CAT_VOID_POINTER = 1 << 7,
  CAT_FUNCTION_POINTER = 1 << 8,
  CAT_INCOMPLETE_POINTER = 1 << 9,
  CAT_STRUCT = 1 << 10,
  CAT_UNION = 1 << 11,

  CATS_INTEGER = CAT_INT | CAT_CHAR | CAT_BOOL | CAT_ENUM,
  CATS_ARITHMETIC = CATS_INTEGER | CAT_FLOAT | CAT_COMPLEX,
  CATS_ELEMENT_POINTER = CAT_POINTER | CAT_VOID_POINTER | CAT_FUNCTION_POINTER,
  CATS_POINTER = CATS_ELEMENT_POINTER | CAT_INCOMPLETE_POINTER,
  CATS_SCALAR = CATS_ARITHMETIC | CATS_POINTER,
  CATS_RECORD = CAT_STRUCT | CAT_UNION,
  CATS_ALL = CATS_SCALAR | CATS_RECORD,
};

/// A category of operands: what the names of the rows stand for (see expand()).
typedef struct Category {
  /// Its bit.
  unsigned bit;
  /// `$x`: the atomic object; `n$x` is an object of the type that is not atomic.
  const char *name;
  /// `$t`: the type the object holds.
  const char *type;
  /// `$p`: the type of its value after the integer promotions.
  const char *promoted;
  /// `$1`: the tree of the constant 1 converted to that type, `$0` of the constant 0 (of a null
  /// pointer constant).
  const char *one, *zero;
} Category;

#define INT_TO_UINT(n) "<IntegralCast 'unsigned int' " n ":'int'>"
#define INT_TO_FLOAT(n) "<IntegralToFloating 'float' " n ":'int'>"
#define INT_TO_COMPLEX(n) \
  "<FloatingRealToComplex '_Complex double' <IntegralToFloating 'double' " n ":'int'>>"
#define NULL_POINTER "<NullToPointer $T 0:'int'>"

/// The categories.
static const Category kCategories[] = {
    {CAT_INT, "i", "int", "int", "1:'int'", "0:'int'"},
    {CAT_CHAR, "c", "char", "int", "1:'int'", "0:'int'"},
    {CAT_BOOL, "b", "_Bool", "int", "1:'int'", "0:'int'"},
    {CAT_ENUM, "e", "enum E", "unsigned int", INT_TO_UINT("1"), INT_TO_UINT("0")},
    {CAT_FLOAT, "f", "float", "float", INT_TO_FLOAT("1"), INT_TO_FLOAT("0")},
    {CAT_COMPLEX,
     "z",
     "_Complex double",
     "_Complex double",
     INT_TO_COMPLEX("1"),
     INT_TO_COMPLEX("0")},
    {CAT_POINTER, "p", "int *", "int *", "1:'int'", NULL_POINTER},
    {CAT_VOID_POINTER, "vp", "void *", "void *", "1:'int'", NULL_POINTER},
    {CAT_FUNCTION_POINTER, "fp", "int (*)(void)", "int (*)(void)", "1:'int'", NULL_POINTER},
    {CAT_INCOMPLETE_POINTER, "ip", "struct Inc *", "struct Inc *", "1:'int'", NULL_POINTER},
    {CAT_STRUCT, "s", "struct S", "struct S", "", ""},
    {CAT_UNION, "u", "union U", "union U", "", ""},
};

/// The declarations of the rows. `to_x` takes a value of the type of `x`, `at_x` one of the atomic
/// type, `ret_x` returns one of the atomic type.
static const char kPrelude[] =
    "struct S { int a; }; union U { int a; float b; }; enum E { A }; struct Inc;\n"
#define DECLARE(x, t, plain)                                                        \
  "_Atomic(" t ") " x "; " plain "; void to_" x "(" t "); void at_" x "(_Atomic(" t \
  ")); _Atomic(" t ") ret_" x "(void);\n"
    DECLARE("i", "int", "int ni") DECLARE("c", "char", "char nc") DECLARE("b", "_Bool", "_Bool nb")
        DECLARE("e", "enum E", "enum E ne") DECLARE("f", "float", "float nf") DECLARE(
            "z",
            "_Complex double",
            "_Complex double nz") DECLARE("p", "int *", "int *np")
            DECLARE("vp", "void *", "void *nvp") DECLARE("fp", "int (*)(void)", "int (*nfp)(void)")
                DECLARE("ip", "struct Inc *", "struct Inc *nip")
                    DECLARE("s", "struct S", "struct S ns") DECLARE("u", "union U", "union U nu")
#undef DECLARE
                        "int unproto(); int varargs(int, ...); void *ov; double nd;\n"
                        "__builtin_va_list list;\n"
                        "const int *_Atomic cp; void at_cp(const int *_Atomic);\n"
                        "_Atomic(int) arr[3], *pi; _Atomic(struct S) *ps; _Atomic(void) *av;\n"
                        "struct M { _Atomic(int) m; _Atomic(struct S) ms; int *_Atomic mp; };\n"
                        "struct M mm, *mmp;\n"
                        "struct M ret_m(void);\n";

/// An expression and its tree, both with the names of expand().
typedef struct TreeRow {
  /// The categories the row is for.
  unsigned categories;
  /// The expression.
  const char *expr;
  /// Its tree (see describe()).
  const char *tree;
} TreeRow;

/// Append \p text to \p out with the names of \p cat in it replaced: `$x`, `$t`, `$p`, `$1` and
/// `$0` (see Category), `$a` the atomic type, `$T`, `$P` and `$A` the types in quotes, `$*` the
/// type of a pointer to `$t`, which is not one to a function; and the trees: `$R` the value read
/// from the atomic object, `$W` that value promoted, `$V` and `$U` the same of the plain object
/// `n$x`, `$C` the call of `ret_$x`, `$I` the value read from `i`.
///
/// \param out Receives the text.
/// \param text The text.
/// \param cat The category.
static void expand(StringBuffer *out, const char *text, const Category *cat) {
  bool promotes = strcmp(cat->type, cat->promoted) != 0;
  for (const char *p = text; *p; ++p) {
    if (*p != '$') {
      StringBuffer_pushBack(out, *p);
      continue;
    }
    switch (*++p) {
    case 'x':
      StringBuffer_append(out, cat->name);
      break;
    case 't':
      StringBuffer_append(out, cat->type);
      break;
    case 'p':
      StringBuffer_append(out, cat->promoted);
      break;
    case '1':
      expand(out, cat->one, cat);
      break;
    case '0':
      expand(out, cat->zero, cat);
      break;
    case 'a':
      expand(out, "_Atomic($t)", cat);
      break;
    case 'T':
      expand(out, "'$t'", cat);
      break;
    case 'P':
      expand(out, "'$p'", cat);
      break;
    case 'A':
      expand(out, "'$a'", cat);
      break;
    case 'R':
      expand(out, "<AtomicToNonAtomic $T <LValueToRValue $A $x:$A>>", cat);
      break;
    case 'W':
      expand(out, promotes ? "<IntegralCast $P $R>" : "$R", cat);
      break;
    case '*':
      StringBuffer_appendSprintf(
          out, "'%s%s'", cat->type, cat->type[strlen(cat->type) - 1] == '*' ? "*" : " *");
      break;
    case 'V':
      expand(out, "<LValueToRValue $T n$x:$T>", cat);
      break;
    case 'U':
      expand(out, promotes ? "<IntegralCast $P $V>" : "$V", cat);
      break;
    case 'C':
      expand(out, "(call $T <FunctionToPointerDecay '$a (*)(void)' ret_$x:'$a (void)'>)", cat);
      break;
    case 'I':
      expand(out, "$R", &kCategories[0]);
      break;
    default:
      TEST_FAIL("a name of a row");
    }
  }
}

/// Check the tree of the expression of \p row for \p cat, as the operand of `sizeof`.
///
/// \param row The row.
/// \param cat The category.
/// \param update Whether the expression updates the atomic object `$x`: the object is then in the
///   tree once, as the operand of the update itself, and not read.
/// \return whether the tree is the expected one.
static bool checkTree(const TreeRow *row, const Category *cat, bool update) {
  StringBuffer src, expected, tree, read, operand;
  StringBuffer_init(&src);
  StringBuffer_init(&expected);
  StringBuffer_init(&tree);
  StringBuffer_init(&read);
  StringBuffer_init(&operand);
  StringBuffer_append(&src, kPrelude);
  StringBuffer_append(&src, "unsigned long probe = sizeof(");
  expand(&src, row->expr, cat);
  StringBuffer_append(&src, ");\n");
  expand(&expected, row->tree, cat);
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
  ParserFixture_parse(&f);
  const Decl *probe = ParserFixture_lookup(&f, "probe");
  TEST_ASSERT(probe, "the object is declared");
  const Expr *size = probe->u.var.init && probe->u.var.init->kind == INIT_EXPR
      ? Expr_ignoreParenImpCasts(probe->u.var.init->u.expr)
      : NULL;
  describe(size ? size->u.trait.argExpr->u.paren.sub : NULL, &tree);
  bool same = strcmp(tree.data, expected.data) == 0;
  if (!same) {
    printf(
        "  %s    got:      %s\n    expected: %s\n",
        strstr(src.data, "probe = ") + 8,
        tree.data,
        expected.data);
  }
  if (same && update) {
    expand(&operand, " $x:$A", cat);
    expand(&read, "<LValueToRValue $A $x:$A>", cat);
    const char *first = strstr(tree.data, operand.data);
    TEST_ASSERT(first && !strstr(first + 1, operand.data), "one node has the atomic operand");
    TEST_ASSERT(!strstr(tree.data, read.data), "which it does not read by a conversion");
  }
  ParserFixture_done(&f);
  StringBuffer_done(&operand);
  StringBuffer_done(&read);
  StringBuffer_done(&tree);
  StringBuffer_done(&expected);
  StringBuffer_done(&src);
  return same;
}

/// Check each row of a table for each of its categories.
///
/// \param rows The rows.
/// \param count Their number.
/// \param update Whether the expressions are updates (see checkTree()).
static void checkRows(const TreeRow *rows, size_t count, bool update) {
  unsigned wrong = 0;
  for (size_t i = 0; i < count; ++i) {
    for (size_t c = 0; c < COUNT(kCategories); ++c) {
      if ((rows[i].categories & kCategories[c].bit) &&
          !checkTree(&rows[i], &kCategories[c], update))
        ++wrong;
    }
  }
  TEST_ASSERT(wrong == 0, "the trees are the expected ones");
}

// ---------------------------------------------------------------------------------------------
// The rows

/// Reads and stores: a read keeps the atomic type and then drops it, a store converts the value
/// to the type it holds and then to the atomic type, but for a null pointer constant.
static void testReadsAndStores(void) {
  static const TreeRow rows[] = {
      {CATS_ALL, "($x)", "(paren $A lvalue $x:$A)"},
      {CATS_ALL, "(0, $x)", "(paren $T (, $T 0:'int' $R))"},
      {CATS_ALL, "($x, 0)", "(paren 'int' (, 'int' $R 0:'int'))"},
      {CATS_ALL, "__extension__ $x", "(__extension__ $A lvalue $x:$A)"},
      {CATS_ALL, "n$x = $x", "(= $T n$x:$T $R)"},
      {CATS_ALL, "$x = n$x", "(= $T $x:$A <NonAtomicToAtomic $A $V>)"},
      {CATS_ALL, "$x = $x", "(= $T $x:$A <NonAtomicToAtomic $A $R>)"},
      {CATS_ALL, "$x = ret_$x()", "(= $T $x:$A <NonAtomicToAtomic $A $C>)"},
      {CAT_INT, "$x = 0", "(= $T $x:$A <NonAtomicToAtomic $A 0:'int'>)"},
      {CAT_CHAR | CAT_ENUM,
       "$x = 0",
       "(= $T $x:$A <NonAtomicToAtomic $A <IntegralCast $T 0:'int'>>)"},
      {CAT_BOOL, "$x = 0", "(= $T $x:$A <NonAtomicToAtomic $A <IntegralToBoolean $T 0:'int'>>)"},
      {CAT_FLOAT | CAT_COMPLEX, "$x = 0", "(= $T $x:$A <NonAtomicToAtomic $A $0>)"},
      {CATS_POINTER, "$x = 0", "(= $T $x:$A <NullToPointer $A 0:'int'>)"},
      {CATS_POINTER,
       "$x = (void *)0",
       "(= $T $x:$A <NullToPointer $A (cast NullToPointer 'void *' 0:'int')>)"},
      {CAT_INT | CAT_CHAR | CAT_ENUM,
       "$x = nd",
       "(= $T $x:$A <NonAtomicToAtomic $A <FloatingToIntegral $T <LValueToRValue 'double' "
       "nd:'double'>>>)"},
      {CAT_FLOAT,
       "$x = nd",
       "(= $T $x:$A <NonAtomicToAtomic $A <FloatingCast $T <LValueToRValue 'double' "
       "nd:'double'>>>)"},
      {CAT_CHAR | CAT_ENUM, "$x = i", "(= $T $x:$A <NonAtomicToAtomic $A <IntegralCast $T $I>>)"},
      {CAT_BOOL, "$x = i", "(= $T $x:$A <NonAtomicToAtomic $A <IntegralToBoolean $T $I>>)"},
      {CAT_FLOAT, "$x = i", "(= $T $x:$A <NonAtomicToAtomic $A <IntegralToFloating $T $I>>)"},
      {CAT_COMPLEX,
       "$x = i",
       "(= $T $x:$A <NonAtomicToAtomic $A <FloatingRealToComplex $T <IntegralToFloating "
       "'double' $I>>>)"},
      {CAT_POINTER | CAT_INCOMPLETE_POINTER,
       "$x = ov",
       "(= $T $x:$A <NonAtomicToAtomic $A <BitCast $T <LValueToRValue 'void *' ov:'void *'>>>)"},
      {CATS_POINTER,
       "b = $x",
       "(= '_Bool' b:'_Atomic(_Bool)' <NonAtomicToAtomic "
       "'_Atomic(_Bool)' <PointerToBoolean '_Bool' $R>>)"},
      {CATS_ALL, "(n$x = $x, 0)", "(paren 'int' (, 'int' (= $T n$x:$T $R) 0:'int'))"},
      {CAT_POINTER,
       "vp = $x",
       "(= 'void *' vp:'_Atomic(void *)' <NonAtomicToAtomic "
       "'_Atomic(void *)' <BitCast 'void *' $R>>)"},
      // Qualifiers added to what a pointer points to are added with the atomic type.
      {CAT_POINTER,
       "cp = n$x",
       "(= 'const int *' cp:'_Atomic(const int *)' <NonAtomicToAtomic '_Atomic(const int *)' "
       "$V>)"},
      {CAT_POINTER,
       "cp = $x",
       "(= 'const int *' cp:'_Atomic(const int *)' <NonAtomicToAtomic '_Atomic(const int *)' "
       "$R>)"},
      {CAT_VOID_POINTER,
       "cp = n$x",
       "(= 'const int *' cp:'_Atomic(const int *)' <NonAtomicToAtomic '_Atomic(const int *)' "
       "<BitCast 'const int *' $V>>)"},
      {CAT_POINTER,
       "at_cp(n$x)",
       "(call 'void' <FunctionToPointerDecay 'void (*)(_Atomic(const int *))' at_cp:'void "
       "(_Atomic(const int *))'> <NonAtomicToAtomic '_Atomic(const int *)' $V>)"},
      // The conversions Clang only accepts with a diagnostic are one node.
      {CATS_POINTER, "$x = 1", "(= $T $x:$A <IntegralToPointer $A 1:'int'>)"},
      {CAT_INT | CAT_CHAR | CAT_ENUM,
       "$x = ov",
       "(= $T $x:$A <PointerToIntegral $A <LValueToRValue 'void *' ov:'void *'>>)"},
      {CAT_POINTER,
       "$x = pi",
       "(= $T $x:$A <BitCast $A <LValueToRValue '_Atomic(int) *' pi:'_Atomic(int) *'>>)"},
      {CAT_POINTER,
       "$x = (const int *)ov",
       "(= $T $x:$A <NoOp $A (cast BitCast 'const int *' <LValueToRValue 'void *' "
       "ov:'void *'>)>)"},
  };
  checkRows(rows, COUNT(rows), false);
}

/// Compound assignments, `++` and `--`: one node over the atomic object itself.
static void testUpdates(void) {
#define UPDATE(cats, op, rhs, tree) \
  { cats, "$x " op " " rhs, "(" op " $T in $P $x:$A " tree ")" }
  static const TreeRow rows[] = {
      UPDATE(CATS_ARITHMETIC, "*=", "1", "$1"),
      UPDATE(CATS_ARITHMETIC, "/=", "1", "$1"),
      UPDATE(CATS_ARITHMETIC, "+=", "1", "$1"),
      UPDATE(CATS_ARITHMETIC, "-=", "1", "$1"),
      UPDATE(CATS_INTEGER, "%=", "1", "$1"),
      UPDATE(CATS_INTEGER, "&=", "1", "$1"),
      UPDATE(CATS_INTEGER, "|=", "1", "$1"),
      UPDATE(CATS_INTEGER, "^=", "1", "$1"),
      UPDATE(CATS_INTEGER, "<<=", "1", "1:'int'"),
      UPDATE(CATS_INTEGER, ">>=", "1", "1:'int'"),
      UPDATE(CATS_ELEMENT_POINTER, "+=", "1", "1:'int'"),
      UPDATE(CATS_ELEMENT_POINTER, "-=", "1", "1:'int'"),
      UPDATE(CATS_ELEMENT_POINTER, "+=", "i", "$I"),
      UPDATE(CATS_ELEMENT_POINTER, "-=", "i", "$I"),
      {CATS_ARITHMETIC & ~CAT_COMPLEX,
       "$x += nd",
       "(+= $T in 'double' $x:$A <LValueToRValue 'double' nd:'double'>)"},
      {CATS_ARITHMETIC | CATS_ELEMENT_POINTER, "$x++", "(post++ $T $x:$A)"},
      {CATS_ARITHMETIC | CATS_ELEMENT_POINTER, "$x--", "(post-- $T $x:$A)"},
      {CATS_ARITHMETIC | CATS_ELEMENT_POINTER, "++$x", "(++ $T $x:$A)"},
      {CATS_ARITHMETIC | CATS_ELEMENT_POINTER, "--$x", "(-- $T $x:$A)"},
  };
#undef UPDATE
  checkRows(rows, COUNT(rows), true);
}

/// The operators on values: the operands are read, the results have no atomic type.
static void testOperators(void) {
  static const TreeRow rows[] = {
      {CATS_SCALAR, "!$x", "(! 'int' $R)"},
      {CATS_ARITHMETIC, "-$x", "(- $P $W)"},
      {CATS_INTEGER | CAT_COMPLEX, "~$x", "(~ $P $W)"},
      {CATS_ARITHMETIC, "$x + 1", "(+ $P $W $1)"},
      {CATS_ARITHMETIC, "$x * $x", "(* $P $W $W)"},
      {CATS_INTEGER, "1 << $x", "(<< 'int' 1:'int' $W)"},
      {CATS_ELEMENT_POINTER, "$x + 1", "(+ $T $R 1:'int')"},
      {CATS_ELEMENT_POINTER, "i + $x", "(+ $T $I $R)"},
      {CATS_ELEMENT_POINTER, "$x - i", "(- $T $R $I)"},
      {CATS_ELEMENT_POINTER, "$x - n$x", "(- 'long' $R $V)"},
      {CATS_SCALAR, "$x && n$x", "(&& 'int' $W $U)"},
      {CATS_SCALAR, "$x == n$x", "(== 'int' $W $U)"},
      {CATS_SCALAR, "$x == 0", "(== 'int' $W $0)"},
      {CATS_SCALAR, "$x ? 1 : 2", "(?: 'int' $W 1:'int' 2:'int')"},
      {CATS_ALL, "1 ? $x : n$x", "(?: $P 1:'int' $W $U)"},
      {CATS_SCALAR, "1 ? $x : 0", "(?: $P 1:'int' $W $0)"},
      {CAT_POINTER, "*$x", "(* 'int' lvalue $R)"},
      {CAT_POINTER, "$x[1]", "([] 'int' lvalue $R 1:'int')"},
      {CAT_POINTER, "n$x[i]", "([] 'int' lvalue $V $I)"},
      {CAT_FUNCTION_POINTER, "$x()", "(call 'int' $R)"},
      {CAT_FUNCTION_POINTER,
       "(*$x)()",
       "(call 'int' <FunctionToPointerDecay 'int (*)(void)' (paren 'int (void)' (* 'int (void)' "
       "$R))>)"},
      // The value of an assignment or an update.
      {CAT_INT,
       "($x = 1) + 1",
       "(+ 'int' (paren $T (= $T $x:$A <NonAtomicToAtomic $A 1:'int'>)) 1:'int')"},
      {CAT_CHAR, "$x++ * 2", "(* 'int' <IntegralCast 'int' (post++ $T $x:$A)> 2:'int')"},
      {CAT_CHAR,
       "i = $x = 1",
       "(= 'int' i:'_Atomic(int)' <NonAtomicToAtomic '_Atomic(int)' <IntegralCast 'int' "
       "(= $T $x:$A <NonAtomicToAtomic $A <IntegralCast $T 1:'int'>>)>>)"},
  };
  checkRows(rows, COUNT(rows), false);
}

/// Casts: from an atomic object they read it, to an atomic type they have the type it holds.
static void testCasts(void) {
  static const TreeRow rows[] = {
      {CATS_ALL, "(void)$x", "(cast ToVoid 'void' $R)"},
      {CATS_ALL, "($t)$x", "(cast NoOp $T $R)"},
      {CATS_ALL, "($a)n$x", "(cast NoOp $T $V)"},
      {CATS_ALL, "($a)$x", "(cast NoOp $T $R)"},
      {CATS_ALL, "(const volatile $a)n$x", "(cast NoOp $T $V)"},
      {CAT_CHAR | CAT_BOOL | CAT_ENUM, "(long)$x", "(cast IntegralCast 'long' $R)"},
      {CAT_FLOAT, "(int)$x", "(cast FloatingToIntegral 'int' $R)"},
      {CAT_COMPLEX,
       "(int)$x",
       "(cast FloatingToIntegral 'int' <FloatingComplexToReal 'double' $R>)"},
      {CATS_POINTER, "(long)$x", "(cast PointerToIntegral 'long' $R)"},
      {CAT_INT, "($a)0", "(cast NoOp $T 0:'int')"},
      {CAT_CHAR | CAT_ENUM, "($a)0", "(cast IntegralCast $T 0:'int')"},
      {CAT_BOOL, "($a)0", "(cast IntegralToBoolean $T 0:'int')"},
      {CAT_FLOAT, "($a)0", "(cast IntegralToFloating $T 0:'int')"},
      {CAT_COMPLEX,
       "($a)0",
       "(cast FloatingRealToComplex $T <IntegralToFloating 'double' 0:'int'>)"},
      {CATS_POINTER, "($a)0", "(cast NullToPointer $T 0:'int')"},
      {CATS_ARITHMETIC & ~CAT_ENUM & ~CAT_CHAR & ~CAT_BOOL,
       "($a)n$x + 1",
       "(+ $T (cast NoOp $T $V) $1)"},
      {CAT_CHAR | CAT_BOOL, "-($a)n$x", "(- 'int' <IntegralCast 'int' (cast NoOp $T $V)>)"},
      {CATS_ALL, "$x = ($a)n$x", "(= $T $x:$A <NonAtomicToAtomic $A (cast NoOp $T $V)>)"},
      {CATS_ALL, "n$x = ($a)n$x", "(= $T n$x:$T (cast NoOp $T $V))"},
      {CAT_POINTER, "(_Atomic(int) *)$x", "(cast BitCast '_Atomic(int) *' $R)"},
      {CAT_INT, "(int *)&$x", "(cast BitCast 'int *' (& '_Atomic(int) *' $x:$A))"},
  };
  checkRows(rows, COUNT(rows), false);
}

/// Calls: an argument converts to an atomic parameter as in an assignment, the value of a call
/// that returns an atomic type has the type it holds.
static void testCalls(void) {
#define CALLEE(type, name) \
  "<FunctionToPointerDecay 'void (*)(" type ")' " name ":'void (" type ")'>"
#define UNPROTOTYPED "<FunctionToPointerDecay 'int (*)()' unproto:'int ()'>"
#define VARIADIC "<FunctionToPointerDecay 'int (*)(int, ...)' varargs:'int (int, ...)'>"
  static const TreeRow rows[] = {
      {CATS_ALL, "to_$x($x)", "(call 'void' " CALLEE("$t", "to_$x") " $R)"},
      {CATS_ALL, "at_$x(n$x)", "(call 'void' " CALLEE("$a", "at_$x") " <NonAtomicToAtomic $A $V>)"},
      {CATS_ALL, "at_$x($x)", "(call 'void' " CALLEE("$a", "at_$x") " <NonAtomicToAtomic $A $R>)"},
      {CATS_POINTER,
       "at_$x(0)",
       "(call 'void' " CALLEE("$a", "at_$x") " <NullToPointer $A 0:'int'>)"},
      {CATS_ALL & ~CAT_FLOAT, "unproto($x)", "(call 'int' " UNPROTOTYPED " $W)"},
      {CATS_ALL & ~CAT_FLOAT, "varargs(1, $x)", "(call 'int' " VARIADIC " 1:'int' $W)"},
      // C11 6.5.2.2p6 and p7: `double`. (Clang passes a `float`, which `va_arg` cannot read.)
      {CAT_FLOAT, "unproto($x)", "(call 'int' " UNPROTOTYPED " <FloatingCast 'double' $R>)"},
      {CAT_FLOAT, "varargs(1, $x)", "(call 'int' " VARIADIC " 1:'int' <FloatingCast 'double' $R>)"},
      {CATS_ALL, "ret_$x()", "$C"},
      {CATS_ALL, "to_$x(ret_$x())", "(call 'void' " CALLEE("$t", "to_$x") " $C)"},
      {CATS_ALL, "($t)ret_$x()", "(cast NoOp $T $C)"},
      {CATS_ALL, "n$x = ret_$x()", "(= $T n$x:$T $C)"},
      {CATS_SCALAR, "!ret_$x()", "(! 'int' $C)"},
      {CAT_INT | CAT_FLOAT | CAT_COMPLEX | CATS_POINTER,
       "ret_$x() ? 1 : 2",
       "(?: 'int' $C 1:'int' 2:'int')"},
      {CAT_CHAR | CAT_BOOL, "1 + ret_$x()", "(+ 'int' 1:'int' <IntegralCast 'int' $C>)"},
      {CATS_RECORD | CATS_POINTER, "1 ? ret_$x() : n$x", "(?: $T 1:'int' $C $V)"},
      {CATS_ALL,
       "__builtin_va_arg(list, $a)",
       "(va_arg $T <ArrayToPointerDecay "
       "'struct __va_list_tag *' list:'__builtin_va_list'>)"},
  };
#undef VARIADIC
#undef UNPROTOTYPED
#undef CALLEE
  checkRows(rows, COUNT(rows), false);
}

/// The atomic builtins: the first operand is the address of the atomic object, which nothing
/// reads, a value converts to the type the object holds, as an argument does, and the result has
/// that type. (Clang has a node of its own for such a call, with these operands.)
static void testBuiltins(void) {
#define CALL(type, name) "(call " type " <BuiltinFnToFnPtr 'void (*)()' " name ":'void ()'>"
#define ADDRESS " (& '$a *' $x:$A)"
#define SEQ_CST " 5:'int'"
  static const TreeRow rows[] = {
      {CATS_ALL, "__c11_atomic_load(&$x, 5)", CALL("$T", "__c11_atomic_load") ADDRESS SEQ_CST ")"},
      {CATS_ALL,
       "__c11_atomic_store(&$x, n$x, 5)",
       CALL("'void'", "__c11_atomic_store") ADDRESS " $V" SEQ_CST ")"},
      {CATS_ALL, "__c11_atomic_init(&$x, n$x)", CALL("'void'", "__c11_atomic_init") ADDRESS " $V)"},
      {CATS_ALL,
       "__c11_atomic_exchange(&$x, n$x, 5)",
       CALL("$T", "__c11_atomic_exchange") ADDRESS " $V" SEQ_CST ")"},
      {CATS_ALL & ~CAT_FUNCTION_POINTER,
       "__c11_atomic_compare_exchange_strong(&$x, &n$x, n$x, 5, 5)",
       CALL("'_Bool'", "__c11_atomic_compare_exchange_strong") ADDRESS
       " (& $* n$x:$T) $V" SEQ_CST SEQ_CST ")"},
      {CAT_FUNCTION_POINTER,
       "__c11_atomic_compare_exchange_weak(&fp, &nfp, 0, 5, 5)",
       CALL("'_Bool'", "__c11_atomic_compare_exchange_weak") ADDRESS
       " (& 'int (**)(void)' nfp:$T) $0" SEQ_CST SEQ_CST ")"},
      {CATS_POINTER,
       "__c11_atomic_store(&$x, 0, 5)",
       CALL("'void'", "__c11_atomic_store") ADDRESS " $0" SEQ_CST ")"},
      {CAT_FLOAT | CAT_COMPLEX,
       "__c11_atomic_store(&$x, 1, 5)",
       CALL("'void'", "__c11_atomic_store") ADDRESS " $1" SEQ_CST ")"},
      {CAT_INT | CAT_FLOAT,
       "__c11_atomic_fetch_add(&$x, 1, 5)",
       CALL("$T", "__c11_atomic_fetch_add") ADDRESS " $1" SEQ_CST ")"},
      // What is added to a pointer is a `ptrdiff_t`.
      {CAT_POINTER | CAT_FUNCTION_POINTER,
       "__c11_atomic_fetch_sub(&$x, 1, 5)",
       CALL("$T", "__c11_atomic_fetch_sub") ADDRESS " <IntegralCast 'long' 1:'int'>" SEQ_CST ")"},
      {CAT_CHAR | CAT_ENUM,
       "__c11_atomic_fetch_or(&$x, 1, 5)",
       CALL("$T", "__c11_atomic_fetch_or") ADDRESS " <IntegralCast $T 1:'int'>" SEQ_CST ")"},
      {CAT_BOOL,
       "__c11_atomic_exchange(&b, np, 5)",
       CALL("'_Bool'", "__c11_atomic_exchange") ADDRESS
       " <PointerToBoolean '_Bool' <LValueToRValue 'int *' np:'int *'>>" SEQ_CST ")"},
      {CATS_RECORD,
       "__c11_atomic_load(&$x, 5).a",
       "(.a 'int' " CALL("$T", "__c11_atomic_load") ADDRESS SEQ_CST "))"},
      {CATS_SCALAR & ~CAT_VOID_POINTER,
       "n$x = __c11_atomic_load(&$x, 5)",
       "(= $T n$x:$T " CALL("$T", "__c11_atomic_load") ADDRESS SEQ_CST "))"},
  };
#undef ADDRESS
  static const TreeRow others[] = {
      // Another atomic object is a value like any other: it is read.
      {CAT_CHAR,
       "__c11_atomic_store(&i, c, c)",
       CALL("'void'", "__c11_atomic_store") " (& '_Atomic(int) *' i:'_Atomic(int)') $W $W)"},
      {CATS_ALL,
       "__c11_atomic_store(&$x, $x, 5)",
       CALL("'void'", "__c11_atomic_store") " (& '$a *' $x:$A) $R" SEQ_CST ")"},
      {CAT_INT,
       "__c11_atomic_load(arr, 5)",
       CALL("'int'", "__c11_atomic_load") " <ArrayToPointerDecay '_Atomic(int) *' "
                                          "arr:'_Atomic(int)[3]'>" SEQ_CST ")"},
      {CAT_INT,
       "__c11_atomic_load(pi, 5)",
       CALL("'int'", "__c11_atomic_load") " <LValueToRValue '_Atomic(int) *' "
                                          "pi:'_Atomic(int) *'>" SEQ_CST ")"},
      {CAT_INT,
       "__c11_atomic_load((const volatile _Atomic int *)pi, 5)",
       CALL("'int'", "__c11_atomic_load") " (cast NoOp 'const volatile _Atomic(int) *' "
                                          "<LValueToRValue '_Atomic(int) *' "
                                          "pi:'_Atomic(int) *'>)" SEQ_CST ")"},
      // The builtins of ordinary objects.
      {CAT_INT,
       "__atomic_exchange_n(&ni, i, 5)",
       CALL("'int'", "__atomic_exchange_n") " (& 'int *' ni:'int') $R" SEQ_CST ")"},
      {CAT_INT,
       "__atomic_compare_exchange_n(&ni, &ni, i, i, i, 5)",
       CALL("'_Bool'", "__atomic_compare_exchange_n") " (& 'int *' ni:'int') (& 'int *' ni:'int') "
                                                      "$R <IntegralToBoolean '_Bool' $R> $R" SEQ_CST
                                                      ")"},
      {CAT_POINTER,
       "__atomic_fetch_add(&np, 1, 5)",
       CALL("$T", "__atomic_fetch_add") " (& 'int **' np:$T) <IntegralCast 'long' 1:'int'>" SEQ_CST
                                        ")"},
  };
#undef SEQ_CST
#undef CALL
  checkRows(rows, COUNT(rows), true);
  checkRows(others, COUNT(others), false);
}

/// Atomic objects that are elements, members and what pointers point to, and the members of
/// atomic structures and unions.
static void testPlaces(void) {
#define LOAD_PI "<LValueToRValue '_Atomic(int) *' pi:'_Atomic(int) *'>"
#define LOAD_MMP "<LValueToRValue 'struct M *' mmp:'struct M *'>"
#define DECAY_ARR "<ArrayToPointerDecay '_Atomic(int) *' arr:'_Atomic(int)[3]'>"
#define CALL_M \
  "(call 'struct M' <FunctionToPointerDecay 'struct M (*)(void)' ret_m:'struct M (void)'>)"
  static const TreeRow rows[] = {
      {CATS_ALL, "&$x", "(& '$a *' $x:$A)"},
      {CATS_ALL, "*&$x", "(* $A lvalue (& '$a *' $x:$A))"},
      {CAT_INT, "arr[1]", "([] $A lvalue " DECAY_ARR " 1:'int')"},
      {CAT_INT, "*arr = 1", "(= $T (* $A lvalue " DECAY_ARR ") <NonAtomicToAtomic $A 1:'int'>)"},
      {CAT_INT, "*pi += 1", "(+= $T in $T (* $A lvalue " LOAD_PI ") 1:'int')"},
      {CAT_INT, "pi[$x]++", "(post++ $T ([] $A lvalue " LOAD_PI " $R))"},
      {CAT_INT, "($x) = 1", "(= $T (paren $A lvalue $x:$A) <NonAtomicToAtomic $A 1:'int'>)"},
      {CAT_STRUCT,
       "ps[0] = n$x",
       "(= $T ([] $A lvalue <LValueToRValue '$a *' ps:'$a *'> 0:'int') <NonAtomicToAtomic $A $V>)"},
      {CAT_INT, "mm.m = 1", "(= $T (.m $A lvalue mm:'struct M') <NonAtomicToAtomic $A 1:'int'>)"},
      {CAT_INT, "mmp->m++", "(post++ $T (->m $A lvalue " LOAD_MMP "))"},
      {CAT_INT,
       "mmp->m += mm.m",
       "(+= $T in $T (->m $A lvalue " LOAD_MMP
       ") <AtomicToNonAtomic $T <LValueToRValue $A (.m $A lvalue mm:'struct M')>>)"},
      {CAT_POINTER,
       "*mm.mp",
       "(* 'int' lvalue <AtomicToNonAtomic $T <LValueToRValue $A (.mp $A lvalue mm:'struct M')>>)"},
      {CAT_POINTER, "mm.mp += 1", "(+= $T in $T (.mp $A lvalue mm:'struct M') 1:'int')"},
      // A member of a value is not an object: it is not read.
      {CAT_INT, "ret_m().m", "(.m $A " CALL_M ")"},
      {CAT_INT, "ret_m().m + 1", "(+ 'int' <AtomicToNonAtomic $T (.m $A " CALL_M ")> 1:'int')"},
      {CAT_STRUCT, "ret_m().ms.a", "(.a 'int' <AtomicToNonAtomic $T (.ms $A " CALL_M ")>)"},
      {CATS_RECORD, "$x.a", "(.a 'int' lvalue <AtomicToNonAtomic $T lvalue $x:$A>)"},
      {CATS_RECORD,
       "(&$x)->a",
       "(->a 'int' lvalue <AtomicToNonAtomic '$t *' (paren '$a *' (& '$a *' $x:$A))>)"},
      {CATS_RECORD, "(0, $x).a", "(.a 'int' (paren $T (, $T 0:'int' $R)))"},
      {CATS_RECORD, "($x = n$x).a", "(.a 'int' (paren $T (= $T $x:$A <NonAtomicToAtomic $A $V>)))"},
      {CATS_RECORD, "ret_$x().a", "(.a 'int' $C)"},
      // Nothing is read of an atomic `void`.
      {CAT_VOID_POINTER,
       "0, *av",
       "(, 'void' 0:'int' <ToVoid 'void' (* '_Atomic(void)' lvalue <LValueToRValue "
       "'_Atomic(void) *' av:'_Atomic(void) *'>)>)"},
      {CAT_INT, "sizeof($x)", "(sizeof 'unsigned long' (paren $A lvalue $x:$A))"},
      {CAT_INT,
       "sizeof($x = 1)",
       "(sizeof 'unsigned long' (paren $T (= $T $x:$A <NonAtomicToAtomic $A 1:'int'>)))"},
  };
#undef CALL_M
#undef DECAY_ARR
#undef LOAD_MMP
#undef LOAD_PI
  checkRows(rows, COUNT(rows), false);
}

/// The evaluation of a value stored in an atomic object has the value with the type the object
/// holds. A conversion made straight to the atomic type, without a node of its own for the value,
/// has none, as in Clang's evaluator, but for a null pointer and a pointer that loses qualifiers.
static void testEvaluatedStores(void) {
  static const struct {
    /// The assignment.
    const char *expr;
    /// Whether it has a value.
    bool hasValue;
    /// The kind of the value.
    ConstValueKind kind;
  } rows[] = {
      {"i = 1", true, CONST_VALUE_INT},
      {"f = 1.5", true, CONST_VALUE_FLOAT},
      {"p = 0", true, CONST_VALUE_ADDRESS},
      {"p = (void *)0", true, CONST_VALUE_ADDRESS},
      {"p = (int *)16", true, CONST_VALUE_ADDRESS},
      {"p = &nci", true, CONST_VALUE_ADDRESS},
      {"p = &ni", true, CONST_VALUE_ADDRESS},
      {"cp = &ni", true, CONST_VALUE_ADDRESS},
      {"l = (long)&ni", true, CONST_VALUE_ADDRESS},
      {"p = 16", false, CONST_VALUE_ADDRESS},
      {"p = &nc", false, CONST_VALUE_ADDRESS},
      {"p = (char *)16", false, CONST_VALUE_ADDRESS},
      {"l = &ni", false, CONST_VALUE_ADDRESS},
      {"l = (int *)16", false, CONST_VALUE_ADDRESS},
  };
  for (size_t i = 0; i < COUNT(rows); ++i) {
    StringBuffer src;
    StringBuffer_init(&src);
    StringBuffer_append(&src, kPrelude);
    StringBuffer_appendSprintf(
        &src,
        "_Atomic(long) l; extern const int nci; unsigned long probe = sizeof(%s);\n",
        rows[i].expr);
    ParserFixture f;
    ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
    ParserFixture_parse(&f);
    const Init *init = ParserFixture_lookup(&f, "probe")->u.var.init;
    const Expr *store = Expr_ignoreParenImpCasts(init->u.expr)->u.trait.argExpr->u.paren.sub;
    TEST_ASSERT(store->kind == EXPR_ASSIGN, "an assignment");
    const Expr *stored = store->u.assign.rhs;
    TEST_ASSERT(QualType_kind(stored->type) == TY_ATOMIC, "of a value of atomic type");
    Evaluation ev;
    NodeResult r;
    SemaConst_start(&ev, &f.sema);
    SemaConst_evaluate(&ev, stored, &r);
    f.sema.evalOverflows_.used = 0;
    printf("  %s\n", rows[i].expr);
    TEST_ASSERT(
        (r.hasValue && !ev.state.failed) == rows[i].hasValue,
        "whether it has a value is as Clang's");
    TEST_ASSERT(!r.hasValue || r.value.kind == rows[i].kind, "of the kind expected");
    TEST_ASSERT(
        !r.hasValue || QualType_isSame(r.value.type, QualType_valueType(stored->type)),
        "and of the type the object holds");
    ParserFixture_done(&f);
    StringBuffer_done(&src);
  }
}

int test_sema_atomic_main(void) {
  testReadsAndStores();
  testUpdates();
  testOperators();
  testCasts();
  testCalls();
  testBuiltins();
  testPlaces();
  testEvaluatedStores();
  TEST_PASS();
  return 0;
}
