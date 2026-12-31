/// \file test_parse_expr.c
/// Unit tests for the parser of expressions and the typed trees sema builds: the precedence and
/// associativity of every binary operator, the nesting of the conditional operator, casts
/// against parenthesized expressions, `sizeof` and `_Alignof`, the types of literals and of
/// results on the four targets, the implicit conversions, Clang's diagnostics, and the limits:
/// the bracket depth per kind, unbracketed chains parsed without recursion, and the stack each
/// level of recursion costs.
///
/// The expected trees, types and diagnostics are Clang 18's (`-Xclang -ast-dump`,
/// `_Generic`).

#include "ParserFixture.h"
#include "test_common.h"

#include <stdint.h>
#include <string.h>

/// An expression, its tree and its diagnostics.
typedef struct ExprRow {
  /// The expression.
  const char *src;
  /// Its tree, as ParserFixture_describeExpr() describes it without the implicit conversions.
  const char *tree;
  /// Its diagnostics (Clang's warnings about operators).
  const char *diags;
} ExprRow;

/// Parse each row and check its tree and its diagnostics.
///
/// \param rows The rows.
/// \param count Their number.
static void checkTrees(const ExprRow *rows, size_t count) {
  for (size_t i = 0; i < count; ++i) {
    ParserFixture f;
    Expr *e = ParserFixture_parseExprIn(&f, "x86_64-linux-gnu", rows[i].src, 0, rows[i].diags);
    ParserFixture_expectTree(e, false, rows[i].tree);
    ParserFixture_done(&f);
  }
}

// ---------------------------------------------------------------------------------------------
// The shape of the trees

/// Every binary operator against the next level of precedence on both sides, and the
/// associativity of each level.
static void testPrecedence(void) {
  static const ExprRow rows[] = {
      {"1 + 2 * 3", "(+ 1 (* 2 3))", ""},
      {"1 * 2 + 3", "(+ (* 1 2) 3)", ""},
      {"1 * 2 / 3 % 4", "(% (/ (* 1 2) 3) 4)", ""},
      {"1 - 2 + 3", "(+ (- 1 2) 3)", ""},
      {"1 << 2 + 3",
       "(<< 1 (+ 2 3))",
       "warning 1:8 operator '<<' has lower precedence than '+'; '+' will be evaluated "
       "first / note 1:8 place parentheses around the '+' expression to silence this "
       "warning"},
      {"1 + 2 >> 3",
       "(>> (+ 1 2) 3)",
       "warning 1:3 operator '>>' has lower precedence than '+'; '+' will be evaluated "
       "first / note 1:3 place parentheses around the '+' expression to silence this "
       "warning"},
      {"1 << 2 >> 3", "(>> (<< 1 2) 3)", ""},
      {"1 < 2 << 3", "(< 1 (<< 2 3))", ""},
      {"1 << 2 >= 3", "(>= (<< 1 2) 3)", ""},
      {"1 < 2 > 3 <= 4 >= 5", "(>= (<= (> (< 1 2) 3) 4) 5)", ""},
      {"1 == 2 < 3", "(== 1 (< 2 3))", ""},
      {"1 > 2 != 3", "(!= (> 1 2) 3)", ""},
      {"1 == 2 != 3", "(!= (== 1 2) 3)", ""},
      {"1 & 2 == 3",
       "(& 1 (== 2 3))",
       "warning 1:3 & has lower precedence than ==; == will be evaluated first / note "
       "1:3 place parentheses around the '==' expression to silence this warning / "
       "note 1:3 place parentheses around the & expression to evaluate it first"},
      {"1 != 2 & 3",
       "(& (!= 1 2) 3)",
       "warning 1:8 & has lower precedence than !=; != will be evaluated first / note "
       "1:8 place parentheses around the '!=' expression to silence this warning / "
       "note 1:8 place parentheses around the & expression to evaluate it first"},
      {"1 & 2 & 3", "(& (& 1 2) 3)", ""},
      {"1 ^ 2 & 3", "(^ 1 (& 2 3))", ""},
      {"1 & 2 ^ 3", "(^ (& 1 2) 3)", ""},
      {"1 ^ 2 ^ 3", "(^ (^ 1 2) 3)", ""},
      {"1 | 2 ^ 3",
       "(| 1 (^ 2 3))",
       "warning 1:7 result of '2 ^ 3' is 1; did you mean '1 << 3' (8)? / note 1:7 "
       "replace expression with '0x2 ^ 3' to silence this warning"},
      {"1 ^ 2 | 3", "(| (^ 1 2) 3)", ""},
      {"1 | 2 | 3", "(| (| 1 2) 3)", ""},
      {"1 && 2 | 3",
       "(&& 1 (| 2 3))",
       "warning 1:3 use of logical '&&' with constant operand / note 1:3 use '&' for a "
       "bitwise operation / note 1:3 remove constant to silence this warning"},
      {"1 | 2 && 3",
       "(&& (| 1 2) 3)",
       "warning 1:7 use of logical '&&' with constant operand / note 1:7 use '&' for a "
       "bitwise operation / note 1:7 remove constant to silence this warning"},
      {"1 && 2 && 3",
       "(&& (&& 1 2) 3)",
       "warning 1:3 use of logical '&&' with constant operand / note 1:3 use '&' for a "
       "bitwise operation / note 1:3 remove constant to silence this warning / warning "
       "1:8 use of logical '&&' with constant operand / note 1:8 use '&' for a bitwise "
       "operation / note 1:8 remove constant to silence this warning"},
      {"1 || 2 && 3",
       "(|| 1 (&& 2 3))",
       "warning 1:8 use of logical '&&' with constant operand / note 1:8 use '&' for a "
       "bitwise operation / note 1:8 remove constant to silence this warning"},
      {"1 && 2 || 3",
       "(|| (&& 1 2) 3)",
       "warning 1:3 use of logical '&&' with constant operand / note 1:3 use '&' for a "
       "bitwise operation / note 1:3 remove constant to silence this warning / warning "
       "1:8 use of logical '||' with constant operand / note 1:8 use '|' for a bitwise "
       "operation"},
      {"1 || 2 || 3",
       "(|| (|| 1 2) 3)",
       "warning 1:3 use of logical '||' with constant operand / note 1:3 use '|' for a "
       "bitwise operation / warning 1:8 use of logical '||' with constant operand / "
       "note 1:8 use '|' for a bitwise operation"},
      {"1 || 2 ? 3 : 4",
       "(?: (|| 1 2) 3 4)",
       "warning 1:3 use of logical '||' with constant operand / note 1:3 use '|' for a "
       "bitwise operation"},
      {"1 ? 2 : 3 || 4",
       "(?: 1 2 (|| 3 4))",
       "warning 1:11 use of logical '||' with constant operand / note 1:11 use '|' for "
       "a bitwise operation"},
      {"1, 2 ? 3 : 4",
       "(, 1 (?: 2 3 4))",
       "warning 1:1 left operand of comma operator has no effect"},
      {"1 ? 2 : 3, 4",
       "(, (?: 1 2 3) 4)",
       "warning 1:9 left operand of comma operator has no effect"},
      {"1, 2, 3",
       "(, (, 1 2) 3)",
       "warning 1:1 left operand of comma operator has no effect / warning 1:4 left "
       "operand of comma operator has no effect"},
      {"1 + 2 * 3 - 4 / 5 << 6 < 7 == 8 & 9 ^ 10 | 11 && 12 || 13",
       "(|| (&& (| (^ (& (== (< (<< (- (+ 1 (* 2 3)) (/ 4 5)) 6) 7) 8) 9) 10) 11) 12) 13)",
       "warning 1:11 operator '<<' has lower precedence than '-'; '-' will be evaluated first / "
       "note 1:11 place parentheses around the '-' expression to silence this warning / warning "
       "1:33 & has lower precedence than ==; == will be evaluated first / note 1:33 place "
       "parentheses around the '==' expression to silence this warning / note 1:33 place "
       "parentheses around the & expression to evaluate it first / warning 1:47 use of logical "
       "'&&' with constant operand / note 1:47 use '&' for a bitwise operation / note 1:47 "
       "remove constant to silence this warning / warning 1:53 use of logical '||' with "
       "constant operand / note 1:53 use '|' for a bitwise operation"},
  };
  checkTrees(rows, sizeof(rows) / sizeof(rows[0]));
}

/// The conditional operator nests to the right in its third operand, and takes an expression,
/// commas included, as its second.
static void testConditional(void) {
  static const ExprRow rows[] = {
      {"1 ? 2 : 3 ? 4 : 5", "(?: 1 2 (?: 3 4 5))", ""},
      {"1 ? 2 ? 3 : 4 : 5", "(?: 1 (?: 2 3 4) 5)", ""},
      {"1 ? 2 ? 3 ? 4 : 5 : 6 : 7", "(?: 1 (?: 2 (?: 3 4 5) 6) 7)", ""},
      {"1 ? 2, 3 : 4",
       "(?: 1 (, 2 3) 4)",
       "warning 1:5 left operand of comma operator has no effect"},
      {"1 ? 2 : 3 ? 4 ? 5 : 6 : 7 ? 8 : 9", "(?: 1 2 (?: 3 (?: 4 5 6) (?: 7 8 9)))", ""},
      {"(1 ? 2 : 3) ? 4 : 5",
       "(?: paren((?: 1 2 3)) 4 5)",
       "warning 1:2 converting the result of '?:' with integer constants to a boolean "
       "always evaluates to 'true'"},
      {"1 ? 2 + 3 : 4 + 5", "(?: 1 (+ 2 3) (+ 4 5))", ""},
  };
  checkTrees(rows, sizeof(rows) / sizeof(rows[0]));
}

/// The unary operators, casts and parenthesized expressions, kept apart: `(T)` is a cast only
/// when T names a type.
static void testUnaryAndCasts(void) {
  static const ExprRow rows[] = {
      {"-1", "(- 1)", ""},
      {"- -1", "(- (- 1))", ""},
      {"!!1", "(! (! 1))", ""},
      {"~-+1", "(~ (- (+ 1)))", ""},
      {"-1 * 2", "(* (- 1) 2)", ""},
      {"(1)", "paren(1)", ""},
      {"((1))", "paren(paren(1))", ""},
      {"(int)1", "(cast int 1)", ""},
      {"(int)(1)", "(cast int paren(1))", ""},
      {"(int)-1", "(cast int (- 1))", ""},
      {"-(int)1", "(- (cast int 1))", ""},
      {"(char)(short)1", "(cast char (cast short 1))", ""},
      {"(int)1 + 2", "(+ (cast int 1) 2)", ""},
      {"(1) + 2", "(+ paren(1) 2)", ""},
      {"(int)1.5", "(cast int 1.5)", ""},
      {"(unsigned long)(1 + 2)", "(cast unsigned long paren((+ 1 2)))", ""},
      {"(const int)1", "(cast int 1)", ""},
      {"(_Bool)2", "(cast _Bool 2)", ""},
  };
  checkTrees(rows, sizeof(rows) / sizeof(rows[0]));
}

/// An expression, its tree and its type.
typedef struct TypedRow {
  /// The target.
  const char *target;
  /// The expression.
  const char *src;
  /// Its tree, as ParserFixture_describeExpr() describes it; with the implicit conversions
  /// when \c implicit.
  const char *tree;
  /// Whether \c tree shows the implicit conversions.
  bool implicit;
  /// Its type, as QualType_print() spells it.
  const char *type;
} TypedRow;

/// Parse each row and check its tree and its type; none has a diagnostic.
///
/// \param rows The rows.
/// \param count Their number.
static void checkTypedRows(const TypedRow *rows, size_t count) {
  for (size_t i = 0; i < count; ++i) {
    ParserFixture f;
    Expr *e = ParserFixture_parseExprIn(&f, rows[i].target, rows[i].src, 0, "");
    ParserFixture_expectTree(e, rows[i].implicit, rows[i].tree);
    ParserFixture_expectTypeSpelled(e->type, rows[i].type);
    ParserFixture_done(&f);
  }
}

/// `sizeof` and `_Alignof` of a type name and of an expression, the keyword as written: `sizeof
/// (T)` takes a type, `sizeof (e)` and `sizeof e` an expression, and binds tighter than the
/// binary operators. The type is size_t, `unsigned long` on the four targets.
static void testSizeof(void) {
  static const char *const x = "x86_64-linux-gnu";
  static const TypedRow rows[] = {
      {x, "sizeof(int)", "(sizeof int)", false, "unsigned long"},
      {x, "sizeof (int *)", "(sizeof int *)", false, "unsigned long"},
      {x, "sizeof(int[3])", "(sizeof int[3])", false, "unsigned long"},
      {x, "sizeof (1)", "(sizeof paren(1))", false, "unsigned long"},
      {x, "sizeof 1", "(sizeof 1)", false, "unsigned long"},
      {x, "sizeof -1", "(sizeof (- 1))", false, "unsigned long"},
      {x, "sizeof sizeof 1", "(sizeof (sizeof 1))", false, "unsigned long"},
      {x, "sizeof((char)1 + 1.0)", "(sizeof paren((+ (cast char 1) 1.0)))", false, "unsigned long"},
      {x,
       "sizeof(int) + 1",
       "(+ (sizeof int) (implicit unsigned long IntegralCast 1))",
       true,
       "unsigned long"},
      {x, "sizeof 1 + 2", "(+ (sizeof 1) 2)", false, "unsigned long"},
      {x, "-sizeof(char)", "(- (sizeof char))", false, "unsigned long"},
      {x, "(int)sizeof(char)", "(cast int (sizeof char))", false, "int"},
      {x, "_Alignof(int)", "(_Alignof int)", false, "unsigned long"},
      {x, "__alignof__(long)", "(__alignof__ long)", false, "unsigned long"},
      {x, "__alignof 1", "(__alignof 1)", false, "unsigned long"},
      {x, "__alignof__(1) + 1", "(+ (__alignof__ paren(1)) 1)", false, "unsigned long"},
      {"aarch64-linux-gnu", "sizeof(int)", "(sizeof int)", false, "unsigned long"},
      {"arm64-apple-macos", "sizeof(int)", "(sizeof int)", false, "unsigned long"},
      {"x86_64-apple-macos", "_Alignof(int)", "(_Alignof int)", false, "unsigned long"},
  };
  checkTypedRows(rows, sizeof(rows) / sizeof(rows[0]));
  // `sizeof (int)1.5` is `sizeof (int)` followed by `1.5`, which is not an operator.
  ParserFixture f;
  ParserFixture_init(&f, x, "sizeof (int)1.5");
  Expr *e = Parser_parseExpression(&f.parser);
  ParserFixture_expectTree(e, false, "(sizeof int)");
  TEST_ASSERT(!Parser_atEnd(&f.parser), "1.5 is left");
  ParserFixture_done(&f);
}

// ---------------------------------------------------------------------------------------------
// Types

/// The types of literals and of results on the four targets, and the implicit conversions as
/// nodes of their own: the integer promotions, the usual arithmetic conversions, and none
/// where only typedefs differ.
static void testTypes(void) {
  static const char *const x = "x86_64-linux-gnu";
  static const char *const a = "aarch64-linux-gnu";
  static const char *const m = "arm64-apple-macos";
  static const char *const mx = "x86_64-apple-macos";
  static const TypedRow rows[] = {
      {x, "1", "1", false, "int"},
      {x, "2147483647", "2147483647", false, "int"},
      {x, "2147483648", "2147483648", false, "long"},
      {m, "2147483648", "2147483648", false, "long"},
      {x, "0x7FFFFFFF", "0x7FFFFFFF", false, "int"},
      {x, "0xFFFFFFFF", "0xFFFFFFFF", false, "unsigned int"},
      {a, "0xFFFFFFFF", "0xFFFFFFFF", false, "unsigned int"},
      {x, "4294967296", "4294967296", false, "long"},
      {x, "0x8000000000000000", "0x8000000000000000", false, "unsigned long"},
      {x, "1u", "1u", false, "unsigned int"},
      {x, "1l", "1l", false, "long"},
      {x, "1ul", "1ul", false, "unsigned long"},
      {x, "1ll", "1ll", false, "long long"},
      {x, "1ull", "1ull", false, "unsigned long long"},
      {x, "0x1LL", "0x1LL", false, "long long"},
      {x, "1.0", "1.0", false, "double"},
      {x, "1.0f", "1.0f", false, "float"},
      {x, "1.0L", "1.0L", false, "long double"},
      {x, "'a'", "'a'", false, "int"},
      {x, "L'a'", "L'a'", false, "int"},
      {a, "L'a'", "L'a'", false, "unsigned int"},
      {m, "L'a'", "L'a'", false, "int"},
      {mx, "L'a'", "L'a'", false, "int"},
      {x, "u'a'", "u'a'", false, "unsigned short"},
      {x, "U'a'", "U'a'", false, "unsigned int"},
      {x, "1u + 1L", "(+ (implicit long IntegralCast 1u) 1L)", true, "long"},
      {mx, "1u + 1L", "(+ (implicit long IntegralCast 1u) 1L)", true, "long"},
      {x, "1u + 1", "(+ 1u (implicit unsigned int IntegralCast 1))", true, "unsigned int"},
      {x,
       "(char)1 + (short)2",
       "(+ (implicit int IntegralCast (cast char 1)) (implicit int IntegralCast (cast short 2)))",
       true,
       "int"},
      {x,
       "(char)1 + 1.0",
       "(+ (implicit double IntegralToFloating (implicit int IntegralCast (cast char 1))) 1.0)",
       true,
       "double"},
      {x, "1.0f + 1.0", "(+ (implicit double FloatingCast 1.0f) 1.0)", true, "double"},
      {x, "1.0f * 2", "(* 1.0f (implicit float IntegralToFloating 2))", true, "float"},
      {x,
       "(char)1 << (char)2",
       "(<< (implicit int IntegralCast (cast char 1)) (implicit int IntegralCast (cast char 2)))",
       true,
       "int"},
      {x, "1 << 2L", "(<< 1 2L)", true, "int"},
      {x, "1L < 2", "(< 1L (implicit long IntegralCast 2))", true, "int"},
      {x, "!(char)1", "(! (cast char 1))", true, "int"},
      {x, "!1.0", "(! 1.0)", true, "int"},
      {x, "-(char)3", "(- (implicit int IntegralCast (cast char 3)))", true, "int"},
      {x,
       "~(unsigned char)1",
       "(~ (implicit int IntegralCast (cast unsigned char 1)))",
       true,
       "int"},
      {x, "(char)1 && 2.0", "(&& (implicit int IntegralCast (cast char 1)) 2.0)", true, "int"},
      {x,
       "1 ? (char)1 : 1.0",
       "(?: 1 (implicit double IntegralToFloating (implicit int IntegralCast (cast char 1))) "
       "1.0)",
       true,
       "double"},
      {x,
       "(char)1 ? (char)2 : (char)3",
       "(?: (implicit int IntegralCast (cast char 1)) (implicit int IntegralCast (cast char 2)) "
       "(implicit int IntegralCast (cast char 3)))",
       true,
       "int"},
      {x, "(int)1", "(cast int 1)", true, "int"},
      {x, "(long)1", "(cast long 1)", true, "long"},
      {x, "(int)1.5", "(cast int 1.5)", true, "int"},
      {x, "(_Bool)1.5", "(cast _Bool 1.5)", true, "_Bool"},
      {x,
       "(__int128)1 + 1ull",
       "(+ (cast __int128 1) (implicit __int128 IntegralCast 1ull))",
       true,
       "__int128"},
      {x, "1 + 1.0L", "(+ (implicit long double IntegralToFloating 1) 1.0L)", true, "long double"},
  };
  checkTypedRows(rows, sizeof(rows) / sizeof(rows[0]));
  // The comma's type is its right operand's, not converted.
  ParserFixture f;
  Expr *e = ParserFixture_parseExprIn(
      &f, x, "((char)1, (char)2)", 0, "warning 1:2 left operand of comma operator has no effect");
  ParserFixture_expectTree(e, true, "paren((, (cast char 1) (cast char 2)))");
  ParserFixture_expectTypeSpelled(e->type, "char");
  ParserFixture_done(&f);
}

/// Declare at file scope an implicit typedef, as the built-in typedefs are, so that an
/// expression parsed alone can use it.
///
/// \param f The fixture, nothing parsed yet.
/// \param name The name.
/// \param underlying The type it stands for.
static void declareTypedef(ParserFixture *f, const char *name, QualType underlying) {
  const UniqString *s = StringTable_getString(&f->pp.idents, StringRef_fromCString(name));
  SMRange none = {NULL, NULL};
  Decl *d = Decl_create(
      &f->pp.alloc,
      DECL_TYPEDEF,
      IdentTable_get(&f->idents, s),
      none,
      none,
      TypeTable_typedef(&f->types, s, underlying, 0));
  d->implicit = true;
  TEST_ASSERT(Sema_declare(&f->sema, d), "the typedef is declared");
}

/// Typedef sugar: a cast keeps it, without the qualifiers; operands whose types differ only by
/// typedefs are not converted; the usual arithmetic conversions keep the sugar of the operand
/// whose type they give.
static void testTypedefSugar(void) {
  static const char *const x = "x86_64-linux-gnu";
  static const TypedRow rows[] = {
      {x, "(I)1", "(cast I 1)", true, "I"},
      {x, "(CI)1", "(cast int 1)", true, "int"},
      {x, "(CI)1 + (I)2", "(+ (cast int 1) (cast I 2))", true, "int"},
      {x, "(I)1 + (I)2", "(+ (cast I 1) (cast I 2))", true, "I"},
      {x, "1 + (L)1", "(+ (implicit L IntegralCast 1) (cast L 1))", true, "L"},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    ParserFixture f;
    ParserFixture_init(&f, rows[i].target, rows[i].src);
    QualType intType = TypeTable_builtin(&f.types, TY_INT);
    declareTypedef(&f, "I", intType);
    declareTypedef(&f, "CI", QualType_withQuals(intType, QUAL_CONST));
    declareTypedef(&f, "L", TypeTable_builtin(&f.types, TY_LONG));
    Expr *e = ParserFixture_parseExpr(&f);
    printf("  row: %s\n", rows[i].src);
    ParserFixture_expectDiags(&f, "");
    ParserFixture_expectTree(e, rows[i].implicit, rows[i].tree);
    ParserFixture_expectTypeSpelled(e->type, rows[i].type);
    ParserFixture_done(&f);
  }
}

/// A reference to an enumeration constant has the constant's type and keeps its value; the
/// constant is declared through sema, as enumerations will declare them.
static void testEnumConstant(void) {
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", "E + 1");
  const UniqString *s = StringTable_getString(&f.pp.idents, StringRef_fromCString("E"));
  SMRange none = {NULL, NULL};
  QualType longType = TypeTable_builtin(&f.types, TY_LONG);
  Decl *d =
      Decl_create(&f.pp.alloc, DECL_ENUM_CONST, IdentTable_get(&f.idents, s), none, none, longType);
  d->implicit = true;
  d->u.enumConst.enumType = longType;
  Decl_setEnumValue(d, &f.types, longType, Int128_fromS64(42));
  TEST_ASSERT(Sema_declare(&f.sema, d), "the constant is declared");
  Expr *e = ParserFixture_parseExpr(&f);
  ParserFixture_expectDiags(&f, "");
  ParserFixture_expectTree(e, true, "(+ E (implicit long IntegralCast 1))");
  ParserFixture_expectTypeSpelled(e->type, "long");
  const Expr *ref = e->u.binary.lhs;
  TEST_ASSERT(ref->kind == EXPR_ENUM_CONST && ref->u.enumConst.decl == d, "a reference to E");
  TEST_ASSERT(Int128_scmp(ref->u.enumConst.value, Int128_fromS64(42)) == 0, "42");
  ParserFixture_done(&f);
}

// ---------------------------------------------------------------------------------------------
// Diagnostics

/// An expression and its diagnostics.
typedef struct DiagRow {
  /// The expression.
  const char *src;
  /// PARSER_FIXTURE_* bits.
  unsigned flags;
  /// Its diagnostics.
  const char *diags;
} DiagRow;

/// Clang's diagnostics for operands of the wrong types, for `sizeof` and `_Alignof`, for names
/// that are not expressions, and for a missing `:`.
static void testDiagnostics(void) {
  static const DiagRow rows[] = {
      {"~1.0", 0, "error 1:1 invalid argument type 'double' to unary expression"},
      {"1.0 % 2", 0, "error 1:5 invalid operands to binary expression ('double' and 'int')"},
      {"1.0 << 2", 0, "error 1:5 invalid operands to binary expression ('double' and 'int')"},
      {"2 >> 1.0f", 0, "error 1:3 invalid operands to binary expression ('int' and 'float')"},
      {"1.0 & 2", 0, "error 1:5 invalid operands to binary expression ('double' and 'int')"},
      {"1 ^ 1.0L", 0, "error 1:3 invalid operands to binary expression ('int' and 'long double')"},
      {"1 | 1.0", 0, "error 1:3 invalid operands to binary expression ('int' and 'double')"},
      {"_Alignof(1)", 0, "warning 1:1 '_Alignof' applied to an expression is a GNU extension"},
      {"_Alignof 1",
       PARSER_FIXTURE_PEDANTIC,
       "warning 1:1 '_Alignof' applied to an expression is a GNU extension"},
      {"__alignof__ 1", PARSER_FIXTURE_PEDANTIC, ""},
      {"__alignof(1)", PARSER_FIXTURE_PEDANTIC, ""},
      {"sizeof(void)", 0, ""},
      {"sizeof(void)",
       PARSER_FIXTURE_PEDANTIC,
       "warning 1:1 invalid application of 'sizeof' to a void type"},
      {"sizeof(int(void))",
       PARSER_FIXTURE_PEDANTIC,
       "warning 1:1 invalid application of 'sizeof' to a function type"},
      {"_Alignof(void)",
       PARSER_FIXTURE_PEDANTIC,
       "warning 1:1 invalid application of 'alignof' to a void type"},
      {"__alignof__(void)",
       PARSER_FIXTURE_PEDANTIC,
       "warning 1:1 invalid application of '__alignof' to a void type"},
      {"__alignof(int(void))",
       PARSER_FIXTURE_PEDANTIC,
       "warning 1:1 invalid application of '__alignof' to a function type"},
      {"sizeof(int[])",
       0,
       "error 1:1 invalid application of 'sizeof' to an incomplete type 'int[]'"},
      {"x + 1", 0, "error 1:1 use of undeclared identifier 'x'"},
      {"__int128_t + 1", 0, "error 1:1 unexpected type name '__int128_t': expected expression"},
      {"1 ? 2",
       0,
       "error 1:6 expected ':' / note 1:3 to match this '?' / error 1:6 expected expression"},
      {"1 ? 2 3", 0, "error 1:7 expected ':' / note 1:3 to match this '?'"},
      {"(float)1", 0, ""},
      {"\"s\"", 0, ""},
      {"(void)(1, 2)", 0, "warning 1:8 left operand of comma operator has no effect"},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    ParserFixture f;
    ParserFixture_parseExprIn(&f, "x86_64-linux-gnu", rows[i].src, rows[i].flags, rows[i].diags);
    ParserFixture_done(&f);
  }
}

/// An expression with an error in it, its diagnostics, and what is left of it.
typedef struct ErrorRow {
  /// The expression.
  const char *src;
  /// Its diagnostics.
  const char *diags;
  /// The text of the expression that is left (see Expr_print()), or NULL for nothing.
  const char *text;
} ErrorRow;

/// The errors of the operands of `&`, `*`, `++`, `--`, the postfix operators, the assignments, the
/// builtins and the compound literals: each is reported once, the rest of the expression is parsed
/// without another diagnostic, and a recovery expression is left, or nothing.
static void testOperandErrors(void) {
  static const ErrorRow rows[] = {
      {"&1", "error 1:1 cannot take the address of an rvalue of type 'int'", "<recovery-expr>(1)"},
      {"*&1 + 2",
       "error 1:2 cannot take the address of an rvalue of type 'int'",
       "*<recovery-expr>(1) + 2"},
      {"++1", "error 1:1 expression is not assignable", "<recovery-expr>(1)"},
      {"--1 * 2", "error 1:1 expression is not assignable", "<recovery-expr>(1) * 2"},
      {"1++ + 2", "error 1:2 expression is not assignable", "<recovery-expr>(1) + 2"},
      {"1-- - 2", "error 1:2 expression is not assignable", "<recovery-expr>(1) - 2"},
      {"1[2]", "error 1:2 subscripted value is not an array, pointer, or vector", NULL},
      {"1(2, 3)[4].m->n++",
       "error 1:2 called object type 'int' is not a function or function pointer",
       "<recovery-expr>(1, 2, 3)[4].m->n++"},
      {"1 . m",
       "error 1:3 member reference base type 'int' is not a structure or union",
       "<recovery-expr>(1)"},
      {"2 + 1->m",
       "error 1:8 member reference type 'int' is not a pointer",
       "2 + <recovery-expr>(1)"},
      {"__builtin_offsetof(int, m)",
       "error 1:1 offsetof requires struct, union, or class type, 'int' invalid",
       NULL},
      {"__builtin_va_arg(1, int)",
       "error 1:18 first argument to 'va_arg' is of type 'int' and not 'va_list'",
       NULL},
      {"__builtin_foo",
       "error 1:1 use of undeclared identifier '__builtin_foo'",
       "<recovery-expr>()"},
      {"({ 1; 2; })", "error 1:1 statement expression not allowed at file scope", NULL},
      {"1 = 2", "error 1:3 expression is not assignable", "<recovery-expr>(1, 2)"},
      {"1 += 2 = 3, 4", "error 1:8 expression is not assignable", "1 += <recovery-expr>(2, 3) , 4"},
      {"(1 + 2) <<= 3", "error 1:9 expression is not assignable", "<recovery-expr>((1 + 2), 3)"},
      {"1 ? 2 : 3 = 4", "error 1:11 expression is not assignable", "<recovery-expr>(1 ? 2 : 3, 4)"},
      {"1 ? 2 = 3 : 4", "error 1:7 expression is not assignable", "1 ? <recovery-expr>(2, 3) : 4"},
      {"1 ? &1 : 2",
       "error 1:5 cannot take the address of an rvalue of type 'int'",
       "1 ? <recovery-expr>(1) : 2"},
      {"(1 ? 2 : &3) + 4",
       "error 1:10 cannot take the address of an rvalue of type 'int'",
       "(1 ? 2 : <recovery-expr>(3)) + 4"},
      {"&(1 + (2)) + 3",
       "error 1:1 cannot take the address of an rvalue of type 'int'",
       "<recovery-expr>((1 + (2))) + 3"},
      {"sizeof(1 ? &1 : 2)",
       "error 1:12 cannot take the address of an rvalue of type 'int'",
       "sizeof (1 ? <recovery-expr>(1) : 2)"},
      {"&((((1))))",
       "error 1:1 cannot take the address of an rvalue of type 'int'",
       "<recovery-expr>(((((1)))))"},
      {"y[1] + 2", "error 1:1 use of undeclared identifier 'y'", NULL},
      {"y++ ? 1 : 2", "error 1:1 use of undeclared identifier 'y'", "<recovery-expr>()++ ? 1 : 2"},
      {"y.m->n + z",
       "error 1:1 use of undeclared identifier 'y' / error 1:10 use of undeclared "
       "identifier 'z'",
       "<recovery-expr>().m->n + <recovery-expr>()"},
      {"y = 1", "error 1:1 use of undeclared identifier 'y'", "<recovery-expr>() = 1"},
      {"(1 = 2, y)",
       "error 1:4 expression is not assignable / error 1:9 use of undeclared identifier 'y'",
       NULL},
      {"(int){.m = 1}",
       "error 1:1 initialization of non-aggregate type 'int' with a designated initializer list",
       NULL},
      {"(int[2]){[2] = 1}[0] + 2",
       "error 1:11 array designator index (2) exceeds array bounds (2)",
       NULL},
      {"sizeof (void){0}", "error 1:8 variable has incomplete type 'void'", NULL},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    const ErrorRow *row = &rows[i];
    ParserFixture f;
    Expr *e = ParserFixture_parseExprIn(&f, "x86_64-linux-gnu", row->src, 0, row->diags);
    TEST_ASSERT((e != NULL) == (row->text != NULL), "an expression or nothing");
    if (e) {
      TEST_ASSERT(Expr_hasFlag(e, EXPR_FLAG_HAS_ERROR), "the error is in it");
      StringBuffer text;
      StringBuffer_init(&text);
      Expr_print(e, &f.types, false, &text);
      if (strcmp(text.data, row->text) != 0)
        printf("  text '%s', expected '%s'\n", text.data, row->text);
      TEST_ASSERT(strcmp(text.data, row->text) == 0, "the text");
      StringBuffer_done(&text);
    }
    ParserFixture_done(&f);
  }
  // A bracket is matched as the parser matches it. The declarations are kept, with a bound that is
  // not known, and invalid without a type.
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", "int a[&(1]; __typeof__(&1) t; int b;");
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(
      &f,
      "error 1:10 expected ')' / note 1:8 to match this '(' / error 1:7 cannot take the address "
      "of an rvalue of type 'int' / error 1:24 cannot take the address of an rvalue of type "
      "'int'");
  ParserFixture_expectType(&f, "a", "int[<recovery-expr>(1)]");
  TEST_ASSERT(!ParserFixture_lookup(&f, "a")->invalid, "a is valid");
  ParserFixture_expectType(&f, "t", "int");
  TEST_ASSERT(ParserFixture_lookup(&f, "t")->invalid, "t is invalid");
  TEST_ASSERT(!ParserFixture_lookup(&f, "b")->invalid, "b is declared");
  ParserFixture_done(&f);
}

/// The shift-overflow warning, on by default, is given where the `<<` is built, evaluated or
/// not, when both operands fold and the left one, signed and not negative, loses bits beyond
/// the sign bit; the warnings that fold an operand fold it as Clang's EvaluateAsInt() does (a
/// shift count out of range folds; undefined behaviour does not).
static void testShiftOverflowAndFolding(void) {
  static const DiagRow rows[] = {
      {"2 << 31",
       0,
       "warning 1:3 signed shift result (0x100000000) requires 34 bits to represent, but 'int' "
       "only has 32 bits"},
      {"sizeof(2 << 31)",
       0,
       "warning 1:10 signed shift result (0x100000000) requires 34 bits to represent, but 'int' "
       "only has 32 bits"},
      {"0 && (2 << 31)",
       0,
       "warning 1:9 signed shift result (0x100000000) requires 34 bits to represent, but 'int' "
       "only has 32 bits"},
      {"4 << 30",
       0,
       "warning 1:3 signed shift result (0x100000000) requires 34 bits to represent, but 'int' "
       "only has 32 bits"},
      {"(char)64 << 30",
       0,
       "warning 1:10 signed shift result (0x1000000000) requires 38 bits to represent, but 'int' "
       "only has 32 bits"},
      {"(unsigned)2 << 31", 0, ""},
      {"1 << 31", 0, ""},
      {"-1 << 1", 0, ""},
      {"2 << 32", 0, ""},
      {"(2147483647 + 1) << 1", 0, ""},
      {"1LL << 63 << 1", 0, ""},
      {"0 && (1 << 32)",
       0,
       "warning 1:3 use of logical '&&' with constant operand / note 1:3 use '&' for a bitwise "
       "operation / note 1:3 remove constant to silence this warning"},
      {"1 && (2147483647 + 1)", 0, ""},
      {"1 << 32 ? 1 : 2",
       0,
       "warning 1:3 converting the result of '<<' to a boolean always evaluates to true"},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    ParserFixture f;
    ParserFixture_parseExprIn(&f, "x86_64-linux-gnu", rows[i].src, rows[i].flags, rows[i].diags);
    ParserFixture_done(&f);
  }
}

// ---------------------------------------------------------------------------------------------
// Limits

/// Append \p count copies of \p text to \p out.
///
/// \param out The buffer.
/// \param text The text.
/// \param count The number of copies.
static void appendRepeated(StringBuffer *out, const char *text, unsigned count) {
  for (unsigned i = 0; i < count; ++i)
    StringBuffer_append(out, text);
}

/// \param open The number of `(` around `1`.
/// \param out Receives `((...(1)...))`.
static void appendParens(StringBuffer *out, unsigned open) {
  appendRepeated(out, "(", open);
  StringBuffer_append(out, "1");
  appendRepeated(out, ")", open);
}

/// \param levels The number of levels.
/// \param out Receives `int a[sizeof(char[sizeof(char[ ... 1 ... ])])];`: \p levels `(` and \p
///   levels + 1 `[` open at the deepest point.
static void appendSizeofArrays(StringBuffer *out, unsigned levels) {
  StringBuffer_append(out, "int a[");
  appendRepeated(out, "sizeof(char[", levels);
  StringBuffer_append(out, "1");
  appendRepeated(out, "])", levels);
  StringBuffer_append(out, "];\n");
}

/// \param lists The number of parameter lists of function declarators, one in the other.
/// \param out Receives `void f(int (*)(int (*)( ... (void) ... )));` with \p lists lists.
static void appendNestedParams(StringBuffer *out, unsigned lists) {
  StringBuffer_append(out, "void f");
  appendRepeated(out, "(int (*)", lists - 1);
  StringBuffer_append(out, "(void)");
  appendRepeated(out, ")", lists - 1);
  StringBuffer_append(out, ";\n");
}

/// The bracket limit is Clang's, per kind: 256 `(` are accepted and the 257th is fatal, with
/// its note, and nothing after it is reported or parsed; 150 `(` and 150 `[` open together are
/// accepted. Parameter lists have Clang's limit of their own.
static void testBracketLimit(void) {
  StringBuffer src;
  StringBuffer_init(&src);
  ParserFixture f;

  appendParens(&src, 256);
  ParserFixture_parseExprIn(&f, "x86_64-linux-gnu", src.data, 0, "");
  ParserFixture_done(&f);

  StringBuffer_clear(&src);
  appendParens(&src, 257);
  // An error after the cut-off is not reported.
  StringBuffer_append(&src, " + x");
  ParserFixture_initWith(&f, "x86_64-linux-gnu", src.data, 0);
  Expr *e = ParserFixture_parseExpr(&f);
  TEST_ASSERT(!e, "no expression");
  ParserFixture_expectDiags(
      &f,
      "fatal 1:257 bracket nesting level exceeded maximum of 256 / "
      "note 1:257 use -fbracket-depth=N to increase maximum nesting level");
  ParserFixture_done(&f);

  StringBuffer_clear(&src);
  appendSizeofArrays(&src, 150);
  ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(&f, "");
  TEST_ASSERT(ParserFixture_lookup(&f, "a"), "a is declared");
  ParserFixture_done(&f);

  // Declarators.
  StringBuffer_clear(&src);
  StringBuffer_append(&src, "int ");
  appendRepeated(&src, "(", 256);
  StringBuffer_append(&src, "x");
  appendRepeated(&src, ")", 256);
  StringBuffer_append(&src, ";\n");
  ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(&f, "");
  ParserFixture_expectType(&f, "x", "int");
  ParserFixture_done(&f);

  StringBuffer_clear(&src);
  StringBuffer_append(&src, "int ");
  appendRepeated(&src, "(", 257);
  StringBuffer_append(&src, "x");
  appendRepeated(&src, ")", 257);
  StringBuffer_append(&src, ";\nint int y;\n");
  ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(
      &f,
      "fatal 1:261 bracket nesting level exceeded maximum of 256 / "
      "note 1:261 use -fbracket-depth=N to increase maximum nesting level");
  TEST_ASSERT(!ParserFixture_lookup(&f, "y"), "nothing after the cut-off is parsed");
  ParserFixture_done(&f);

  // Parameter lists: 128 nested are accepted, the 129th is Clang's fatal error.
  StringBuffer_clear(&src);
  appendNestedParams(&src, 128);
  ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(&f, "");
  TEST_ASSERT(ParserFixture_lookup(&f, "f"), "f is declared");
  ParserFixture_done(&f);

  StringBuffer_clear(&src);
  appendNestedParams(&src, 129);
  StringBuffer_append(&src, "int int y;\n");
  ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(&f, "fatal 1:1032 function scope depth exceeded maximum of 127");
  TEST_ASSERT(!ParserFixture_lookup(&f, "y"), "nothing after the cut-off is parsed");
  ParserFixture_done(&f);

  StringBuffer_done(&src);
}

/// Chains without brackets are parsed without recursion: 300 `!` in a row as Clang accepts them
/// (and far more), long chains of conditionals in either operand, and long chains of binary
/// operators.
static void testUnbracketedChains(void) {
  StringBuffer src;
  StringBuffer_init(&src);
  ParserFixture f;

  appendRepeated(&src, "!", 300);
  StringBuffer_append(&src, "1");
  Expr *e = ParserFixture_parseExprIn(&f, "x86_64-linux-gnu", src.data, 0, "");
  unsigned depth = 0;
  for (const Expr *n = e; n->kind == EXPR_UNARY; n = n->u.unary.operand)
    ++depth;
  TEST_ASSERT(depth == 300, "300 nested operators");
  ParserFixture_done(&f);

  StringBuffer_clear(&src);
  appendRepeated(&src, "-~!(int)sizeof ", 20000);
  StringBuffer_append(&src, "1");
  ParserFixture_parseExprIn(&f, "x86_64-linux-gnu", src.data, 0, "");
  ParserFixture_done(&f);

  StringBuffer_clear(&src);
  appendRepeated(&src, "1 ? 2 : ", 50000);
  StringBuffer_append(&src, "3");
  e = ParserFixture_parseExprIn(&f, "x86_64-linux-gnu", src.data, 0, "");
  TEST_ASSERT(e && e->kind == EXPR_CONDITIONAL, "a conditional");
  ParserFixture_done(&f);

  StringBuffer_clear(&src);
  appendRepeated(&src, "1 ? ", 50000);
  StringBuffer_append(&src, "2");
  appendRepeated(&src, " : 3", 50000);
  e = ParserFixture_parseExprIn(&f, "x86_64-linux-gnu", src.data, 0, "");
  TEST_ASSERT(e && e->kind == EXPR_CONDITIONAL, "a conditional");
  ParserFixture_done(&f);

  StringBuffer_clear(&src);
  StringBuffer_append(&src, "1");
  appendRepeated(&src, " + 1 * 2", 50000);
  e = ParserFixture_parseExprIn(&f, "x86_64-linux-gnu", src.data, 0, "");
  TEST_ASSERT(e && e->kind == EXPR_BINARY && e->u.binary.op == EXPR_OP_ADD, "a sum");
  ParserFixture_done(&f);

  StringBuffer_clear(&src);
  StringBuffer_append(&src, "int ");
  appendRepeated(&src, "*", 100000);
  StringBuffer_append(&src, "p;\n");
  ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(&f, "");
  TEST_ASSERT(ParserFixture_lookup(&f, "p"), "p is declared");
  ParserFixture_done(&f);

  StringBuffer_done(&src);
}

/// The stack each recursion of the parser costs per level, measured at the bracket limit: the
/// parenthesized expression, the parenthesized declarator (also with GNU attributes after its
/// `(`), the type name of `sizeof` with an array bound, `__typeof__` of a type name, the
/// arguments of an attribute (through `sizeof` of a type name with attributes), records defined
/// in members (also through `sizeof` in a member's bound), the fixed underlying type of an
/// enumeration through `__typeof__`, and the parameters of a function declarator in a parameter.
static void testStackPerLevel(void) {
  StringBuffer src;
  StringBuffer_init(&src);

  appendParens(&src, 257);
  ParserFixture_checkStackPerLevel("parenthesized expression", src.data, false, 256);

  StringBuffer_clear(&src);
  StringBuffer_append(&src, "int ");
  appendRepeated(&src, "(", 257);
  StringBuffer_append(&src, "x");
  appendRepeated(&src, ")", 257);
  StringBuffer_append(&src, ";\n");
  ParserFixture_checkStackPerLevel("parenthesized declarator", src.data, true, 256);

  StringBuffer_clear(&src);
  StringBuffer_append(&src, "int ");
  appendRepeated(&src, "(__attribute__((unused)) ", 257);
  StringBuffer_append(&src, "x");
  appendRepeated(&src, ")", 257);
  StringBuffer_append(&src, ";\n");
  ParserFixture_checkStackPerLevel("parenthesized declarator with attributes", src.data, true, 256);

  // Each level of this recursion opens 4 of the 256 parentheses (the attribute's two, `aligned(`
  // and `sizeof(`): the budget, per parenthesis, is measured over the 256.
  StringBuffer_clear(&src);
  StringBuffer_append(&src, "int x");
  appendRepeated(&src, " __attribute__((aligned(sizeof(int", 70);
  StringBuffer_append(&src, ";\n");
  ParserFixture_checkStackPerLevel("attribute arguments, per parenthesis", src.data, true, 256);

  StringBuffer_clear(&src);
  appendSizeofArrays(&src, 257);
  ParserFixture_checkStackPerLevel("sizeof of an array type", src.data, true, 256);

  StringBuffer_clear(&src);
  appendRepeated(&src, "__typeof__(", 257);
  StringBuffer_append(&src, "int");
  appendRepeated(&src, ")", 257);
  StringBuffer_append(&src, " x;\n");
  ParserFixture_checkStackPerLevel("typeof of a type name", src.data, true, 256);

  // Records defined in the type of a member, one inside the other: each level opens a `{`.
  StringBuffer_clear(&src);
  StringBuffer_append(&src, "struct S ");
  appendRepeated(&src, "{ struct ", 257);
  StringBuffer_append(&src, "{ int x; }");
  appendRepeated(&src, " m; }", 257);
  StringBuffer_append(&src, ";\n");
  ParserFixture_checkStackPerLevel("records in members", src.data, true, 256);

  // A record in `sizeof` in the bound of a member array, each level opening a `[`, a `(` and a
  // `{`: the heaviest recursion through records.
  StringBuffer_clear(&src);
  appendRepeated(&src, "struct { int a[sizeof(", 257);
  StringBuffer_append(&src, "int");
  appendRepeated(&src, ")]; }", 257);
  StringBuffer_append(&src, " v;\n");
  ParserFixture_checkStackPerLevel("records in sizeof in member bounds", src.data, true, 256);

  // The fixed underlying type of an enumeration holding another through `__typeof__`, each level
  // opening a `(`.
  StringBuffer_clear(&src);
  appendRepeated(&src, "enum E0 : __typeof__(", 257);
  StringBuffer_append(&src, "int");
  appendRepeated(&src, ")", 257);
  StringBuffer_append(&src, " x;\n");
  ParserFixture_checkStackPerLevel("fixed underlying types through typeof", src.data, true, 256);

  // Parameter lists reach their own limit first, at the 129th.
  StringBuffer_clear(&src);
  appendNestedParams(&src, 129);
  ParserFixture_checkStackPerLevel("parameters of a function parameter", src.data, true, 128);

  StringBuffer_done(&src);
}

/// A `_Float16` literal has the type `_Float16` on the four targets, and the usual arithmetic
/// conversions rank `_Float16` below `float`: with an integer the result is `_Float16`.
static void testFloat16Literals(void) {
  const char *const targets[] = {
      "x86_64-linux-gnu", "aarch64-linux-gnu", "arm64-apple-macos", "x86_64-apple-macos"};
  for (size_t i = 0; i < 4; ++i) {
    const char *t = targets[i];
    const TypedRow rows[] = {
        {t, "1.0f16", "1.0f16", false, "_Float16"},
        {t, "0x1p-3F16", "0x1p-3F16", false, "_Float16"},
        {t, "-1.0f16", "(- 1.0f16)", true, "_Float16"},
        {t, "1.0f16 + 1.0f16", "(+ 1.0f16 1.0f16)", true, "_Float16"},
        {t, "1.0f16 * 2", "(* 1.0f16 (implicit _Float16 IntegralToFloating 2))", true, "_Float16"},
        {t, "1.0f16 + 1.0f", "(+ (implicit float FloatingCast 1.0f16) 1.0f)", true, "float"},
        {t, "1.0 - 1.0f16", "(- 1.0 (implicit double FloatingCast 1.0f16))", true, "double"},
        {t, "1.0f16 < 2", "(< 1.0f16 (implicit _Float16 IntegralToFloating 2))", true, "int"},
    };
    checkTypedRows(rows, sizeof(rows) / sizeof(rows[0]));
  }
}

int test_parse_expr_main(void) {
  testPrecedence();
  testConditional();
  testUnaryAndCasts();
  testSizeof();
  testTypes();
  testFloat16Literals();
  testTypedefSugar();
  testEnumConstant();
  testDiagnostics();
  testOperandErrors();
  testShiftOverflowAndFolding();
  testBracketLimit();
  testUnbracketedChains();
  testStackPerLevel();
  return 0;
}
