/// \file test_sema_const.c
/// Unit tests for the constant expressions declarations need (Sema_checkConstant()): the
/// integer-constant-expression status of each operator, the values, the overflow warnings of an
/// integer constant expression, GNU folding and its notes, the errors of each context, the
/// folding of the variably modified types of declarations at file scope, the alignment of
/// `_Alignas`, and the values this host cannot compute.
///
/// The expected values, statuses and diagnostics are Clang 18's (`clang -std=c11 -fsyntax-only
/// [-pedantic] --target=x86_64-linux-gnu`): the expression in an enumerator, a bit-field width,
/// `_Static_assert` or `_Alignas`, its columns counted from its start; the types from
/// `-Xclang -ast-dump`.

#include "ParserFixture.h"
#include "SemaExpr.h"
#include "test_common.h"

#include <string.h>

/// An expression checked in a context, and what each mode gives.
typedef struct ConstRow {
  /// The context.
  ConstContext ctx;
  /// The expression.
  const char *src;
  /// What Sema_checkConstant() returns.
  ConstStatus status;
  /// The value in decimal, for CONST_STATUS_ICE and CONST_STATUS_FOLDED.
  const char *value;
  /// The diagnostics of the expression as it is built (in every mode).
  const char *built;
  /// The diagnostics of the check by default.
  const char *diags;
  /// The diagnostics of the check under -pedantic.
  const char *pedantic;
} ConstRow;

/// Check \p v against \p expected.
///
/// \param f The fixture that made \p v.
/// \param v An integer value.
/// \param expected Its expected value in decimal.
static void expectValue(ParserFixture *f, const ConstValue *v, const char *expected) {
  TEST_ASSERT(ConstValue_isKnown(v) && v->kind == CONST_VALUE_INT, "an integer value");
  char got[INT128_DECIMAL_SIZE];
  Int128_toDecimal(ConstValue_int(v), TypeTable_isSignedInteger(&f->types, v->type), got);
  bool same = strcmp(got, expected) == 0;
  if (!same)
    printf("  value %s, expected %s\n", got, expected);
  TEST_ASSERT(same, "the value is Clang's");
}

/// Parse each row as an expression on \p target, check it in its context by default and under
/// -pedantic, and compare the status, the value and the diagnostics.
///
/// \param target The name of the target.
/// \param rows The rows.
/// \param count Their number.
static void checkConstRows(const char *target, const ConstRow *rows, size_t count) {
  for (size_t i = 0; i < count; ++i) {
    const ConstRow *row = &rows[i];
    for (unsigned pedantic = 0; pedantic < 2; ++pedantic) {
      ParserFixture f;
      Expr *e = ParserFixture_parseExprIn(
          &f, target, row->src, pedantic ? PARSER_FIXTURE_PEDANTIC : 0, row->built);
      TEST_ASSERT(e, "the expression is built");
      ConstValue v;
      memset(&v, 0, sizeof(v));
      ConstStatus status = Sema_checkConstant(&f.sema, e, row->ctx, &v);
      if (status != row->status)
        printf("  status %d, expected %d\n", (int)status, (int)row->status);
      TEST_ASSERT(status == row->status, "the status is Clang's");
      if (status == CONST_STATUS_ICE || status == CONST_STATUS_FOLDED)
        expectValue(&f, &v, row->value);
      ParserFixture_expectDiags(&f, pedantic ? row->pedantic : row->diags);
      ParserFixture_done(&f);
    }
  }
}

// ---------------------------------------------------------------------------------------------
// Each context

/// The contexts that report: an enumerator, a bit-field width and `_Static_assert` fold what
/// is not an integer constant expression (Clang's GNU extension, off by default, with the
/// evaluator's note), `_Alignas` does not; the overflow warnings of an integer constant
/// expression, at each evaluated operation, in order; operands not evaluated; the culprit of a
/// fold that fails on an operand that is not a constant.
static void testReportingContexts(void) {
  static const ConstRow rows[] = {
      {CONST_ENUMERATOR,
       "2147483647 + 1",
       CONST_STATUS_ICE,
       "-2147483648",
       "",
       "warning 1:12 overflow in expression; result is -2147483648 with type 'int'",
       "warning 1:12 overflow in expression; result is -2147483648 with type 'int'"},
      {CONST_ENUMERATOR,
       "(2147483647 + 1) + (2147483647 + 1)",
       CONST_STATUS_ICE,
       "0",
       "",
       "warning 1:13 overflow in expression; result is -2147483648 with type 'int' / warning 1:32 "
       "overflow in expression; result is -2147483648 with type 'int' / warning 1:18 overflow in "
       "expression; result is 0 with type 'int'",
       "warning 1:13 overflow in expression; result is -2147483648 with type 'int' / warning "
       "1:32 overflow in expression; result is -2147483648 with type 'int' / warning 1:18 "
       "overflow in expression; result is 0 with type 'int'"},
      {CONST_ENUMERATOR,
       "-(-2147483647 - 1)",
       CONST_STATUS_ICE,
       "-2147483648",
       "",
       "warning 1:1 overflow in expression; result is -2147483648 with type 'int'",
       "warning 1:1 overflow in expression; result is -2147483648 with type 'int'"},
      {CONST_ENUMERATOR,
       "(2147483647 + 1) * 0",
       CONST_STATUS_ICE,
       "0",
       "",
       "warning 1:13 overflow in expression; result is -2147483648 with type 'int'",
       "warning 1:13 overflow in expression; result is -2147483648 with type 'int'"},
      {CONST_ENUMERATOR, "1 ? 0 : 2147483647 + 1", CONST_STATUS_ICE, "0", "", "", ""},
      {CONST_ENUMERATOR,
       "(2147483647 + 1) ? 1 : 0",
       CONST_STATUS_ICE,
       "1",
       "",
       "warning 1:13 overflow in expression; result is -2147483648 with type 'int'",
       "warning 1:13 overflow in expression; result is -2147483648 with type 'int'"},
      {CONST_ENUMERATOR, "0 && (2147483647 + 1)", CONST_STATUS_ICE, "0", "", "", ""},
      {CONST_ENUMERATOR, "1 << 32", CONST_STATUS_ICE, "-2147483648", "", "", ""},
      {CONST_ENUMERATOR,
       "2 << 31",
       CONST_STATUS_ICE,
       "0",
       "warning 1:3 signed shift result (0x100000000) requires 34 bits to represent, but 'int' "
       "only has 32 bits",
       "",
       ""},
      {CONST_ENUMERATOR, "(char)300", CONST_STATUS_ICE, "44", "", "", ""},
      {CONST_ENUMERATOR, "(int)1.5", CONST_STATUS_ICE, "1", "", "", ""},
      {CONST_ENUMERATOR, "(int)2147483647.5", CONST_STATUS_ICE, "2147483647", "", "", ""},
      {CONST_ENUMERATOR, "sizeof(int) * 2u", CONST_STATUS_ICE, "8", "", "", ""},
      {CONST_ENUMERATOR, "0 && 1 / 0", CONST_STATUS_ICE, "0", "", "", ""},
      {CONST_ENUMERATOR, "1 || 1 / 0", CONST_STATUS_ICE, "1", "", "", ""},
      {CONST_ENUMERATOR, "1 ? 2 : 1 / 0", CONST_STATUS_ICE, "2", "", "", ""},
      {CONST_ENUMERATOR, "0 ? 1 / 0 : 2", CONST_STATUS_ICE, "2", "", "", ""},
      {CONST_ENUMERATOR,
       "0 ? (1, 2) : 3",
       CONST_STATUS_ICE,
       "3",
       "warning 1:6 left operand of comma operator has no effect",
       "",
       ""},
      {CONST_ENUMERATOR,
       "(int)(1.0 + 1.0)",
       CONST_STATUS_FOLDED,
       "2",
       "",
       "",
       "warning 1:1 expression is not an integer constant expression; folding it to a constant "
       "is a GNU extension"},
      {CONST_ENUMERATOR,
       "(int)1e10",
       CONST_STATUS_FOLDED,
       "2147483647",
       "",
       "",
       "warning 1:1 expression is not an integer constant expression; folding it to a constant "
       "is a GNU extension / note 1:1 value 1.0E+10 is outside the range of representable values "
       "of type 'int'"},
      {CONST_ENUMERATOR,
       "(unsigned)-0.5",
       CONST_STATUS_FOLDED,
       "0",
       "",
       "",
       "warning 1:1 expression is not an integer constant expression; folding it to a constant "
       "is a GNU extension"},
      {CONST_ENUMERATOR,
       "(_Bool)2.0",
       CONST_STATUS_FOLDED,
       "1",
       "",
       "",
       "warning 1:1 expression is not an integer constant expression; folding it to a constant "
       "is a GNU extension"},
      {CONST_ENUMERATOR,
       "(int)(1 ? 1.5 : 2)",
       CONST_STATUS_FOLDED,
       "1",
       "",
       "",
       "warning 1:1 expression is not an integer constant expression; folding it to a constant "
       "is a GNU extension"},
      {CONST_ENUMERATOR,
       "1 ? 2 : (int)1e10",
       CONST_STATUS_FOLDED,
       "2",
       "",
       "",
       "warning 1:1 expression is not an integer constant expression; folding it to a constant "
       "is a GNU extension"},
      {CONST_ENUMERATOR,
       "(int)(0.0 / 0.0)",
       CONST_STATUS_FOLDED,
       "0",
       "",
       "",
       "warning 1:1 expression is not an integer constant expression; folding it to a constant "
       "is a GNU extension / note 1:11 division by zero"},
      {CONST_ENUMERATOR,
       "(int)(1.0 + 1.0) + (4 << 31)",
       CONST_STATUS_FOLDED,
       "2",
       "warning 1:23 signed shift result (0x200000000) requires 35 bits to represent, but 'int' "
       "only has 32 bits",
       "",
       "warning 1:1 expression is not an integer constant expression; folding it to a constant "
       "is a GNU extension / note 1:23 signed left shift discards bits"},
      {CONST_ENUMERATOR,
       "(int)(1.0 + 1.0) + 2147483647 + 2147483647",
       CONST_STATUS_FOLDED,
       "0",
       "",
       "",
       "warning 1:1 expression is not an integer constant expression; folding it to a constant "
       "is a GNU extension / note 1:18 value 2147483649 is outside the range of representable "
       "values of type 'int'"},
      {CONST_ENUMERATOR,
       "(-2147483647 - 1) / -1",
       CONST_STATUS_FOLDED,
       "-2147483648",
       "",
       "",
       "warning 1:1 expression is not an integer constant expression; folding it to a constant "
       "is a GNU extension / note 1:19 value 2147483648 is outside the range of representable "
       "values of type 'int'"},
      {CONST_ENUMERATOR,
       "(int)1e10 + (2147483647 + 1)",
       CONST_STATUS_FOLDED,
       "-1",
       "",
       "",
       "warning 1:1 expression is not an integer constant expression; folding it to a constant "
       "is a GNU extension / note 1:1 value 1.0E+10 is outside the range of representable values "
       "of type 'int'"},
      {CONST_ENUMERATOR,
       "(1, 2)",
       CONST_STATUS_FOLDED,
       "2",
       "warning 1:2 left operand of comma operator has no effect",
       "",
       "warning 1:1 expression is not an integer constant expression; folding it to a constant "
       "is a GNU extension"},
      {CONST_ENUMERATOR,
       "0 && 1.0 == 1.0",
       CONST_STATUS_FOLDED,
       "0",
       "",
       "",
       "warning 1:1 expression is not an integer constant expression; folding it to a constant "
       "is a GNU extension"},
      {CONST_ENUMERATOR,
       "1 / 0",
       CONST_STATUS_NOT_CONSTANT,
       "",
       "",
       "error 1:1 expression is not an integer constant expression / note 1:3 division by zero",
       "error 1:1 expression is not an integer constant expression / note 1:3 division by zero"},
      {CONST_ENUMERATOR,
       "(1 << 32) + 1 / 0",
       CONST_STATUS_NOT_CONSTANT,
       "",
       "",
       "error 1:1 expression is not an integer constant expression / note 1:15 division by zero",
       "error 1:1 expression is not an integer constant expression / note 1:15 division by zero"},
      {CONST_ENUMERATOR,
       "1 && 1 / 0",
       CONST_STATUS_NOT_CONSTANT,
       "",
       "",
       "error 1:1 expression is not an integer constant expression / note 1:8 division by zero",
       "error 1:1 expression is not an integer constant expression / note 1:8 division by zero"},
      {CONST_ENUMERATOR,
       "(1 / 0, 2)",
       CONST_STATUS_NOT_CONSTANT,
       "",
       "warning 1:4 left operand of comma operator has no effect",
       "error 1:1 expression is not an integer constant expression / note 1:4 division by zero",
       "error 1:1 expression is not an integer constant expression / note 1:4 division by zero"},
      {CONST_ENUMERATOR,
       "1 + sizeof(int[(int)(1.0 + 1.0)])",
       CONST_STATUS_NOT_CONSTANT,
       "",
       "",
       "error 1:5 expression is not an integer constant expression",
       "error 1:5 expression is not an integer constant expression"},
      {CONST_ENUMERATOR,
       "1.5",
       CONST_STATUS_INVALID,
       "",
       "",
       "error 1:1 integer constant expression must have integer type, not 'double'",
       "error 1:1 integer constant expression must have integer type, not 'double'"},
      {CONST_BIT_WIDTH, "3", CONST_STATUS_ICE, "3", "", "", ""},
      {CONST_BIT_WIDTH,
       "(int)(1.0 + 1.0)",
       CONST_STATUS_FOLDED,
       "2",
       "",
       "",
       "warning 1:1 expression is not an integer constant expression; folding it to a constant "
       "is a GNU extension"},
      {CONST_BIT_WIDTH,
       "1 / 0",
       CONST_STATUS_NOT_CONSTANT,
       "",
       "",
       "error 1:1 expression is not an integer constant expression / note 1:3 division by zero",
       "error 1:1 expression is not an integer constant expression / note 1:3 division by zero"},
      {CONST_BIT_WIDTH,
       "1.5",
       CONST_STATUS_INVALID,
       "",
       "",
       "error 1:1 integer constant expression must have integer type, not 'double'",
       "error 1:1 integer constant expression must have integer type, not 'double'"},
      {CONST_STATIC_ASSERT,
       "2147483647 + 1",
       CONST_STATUS_ICE,
       "-2147483648",
       "",
       "warning 1:12 overflow in expression; result is -2147483648 with type 'int'",
       "warning 1:12 overflow in expression; result is -2147483648 with type 'int'"},
      {CONST_STATIC_ASSERT,
       "(int)(1.0 + 1.0)",
       CONST_STATUS_FOLDED,
       "2",
       "",
       "",
       "warning 1:1 expression is not an integer constant expression; folding it to a constant "
       "is a GNU extension"},
      {CONST_STATIC_ASSERT,
       "(1, 2)",
       CONST_STATUS_FOLDED,
       "2",
       "warning 1:2 left operand of comma operator has no effect",
       "",
       "warning 1:1 expression is not an integer constant expression; folding it to a constant "
       "is a GNU extension"},
      {CONST_STATIC_ASSERT,
       "1 / 0",
       CONST_STATUS_NOT_CONSTANT,
       "",
       "",
       "error 1:1 static assertion expression is not an integral constant expression / note 1:3 "
       "division by zero",
       "error 1:1 static assertion expression is not an integral constant expression / note 1:3 "
       "division by zero"},
      {CONST_STATIC_ASSERT,
       "1 + sizeof(int[(int)(1.0 + 1.0)])",
       CONST_STATUS_NOT_CONSTANT,
       "",
       "",
       "error 1:5 static assertion expression is not an integral constant expression",
       "error 1:5 static assertion expression is not an integral constant expression"},
      {CONST_ALIGNMENT,
       "2147483647 + 1",
       CONST_STATUS_ICE,
       "-2147483648",
       "",
       "warning 1:12 overflow in expression; result is -2147483648 with type 'int'",
       "warning 1:12 overflow in expression; result is -2147483648 with type 'int'"},
      {CONST_ALIGNMENT,
       "(int)(1.0 + 1.0)",
       CONST_STATUS_NOT_CONSTANT,
       "",
       "",
       "error 1:1 'aligned' attribute requires integer constant",
       "error 1:1 'aligned' attribute requires integer constant"},
      {CONST_ALIGNMENT,
       "1 / 0",
       CONST_STATUS_NOT_CONSTANT,
       "",
       "",
       "error 1:1 'aligned' attribute requires integer constant / note 1:3 division by zero",
       "error 1:1 'aligned' attribute requires integer constant / note 1:3 division by zero"},
      {CONST_ALIGNMENT,
       "(-2147483647 - 1) / -1",
       CONST_STATUS_NOT_CONSTANT,
       "",
       "",
       "error 1:1 'aligned' attribute requires integer constant / note 1:19 value 2147483648 is "
       "outside the range of representable values of type 'int'",
       "error 1:1 'aligned' attribute requires integer constant / note 1:19 value 2147483648 is "
       "outside the range of representable values of type 'int'"},
      {CONST_ALIGNMENT,
       "1.5",
       CONST_STATUS_INVALID,
       "",
       "",
       "error 1:1 'aligned' attribute requires integer constant",
       "error 1:1 'aligned' attribute requires integer constant"},
  };
  checkConstRows("x86_64-linux-gnu", rows, sizeof(rows) / sizeof(rows[0]));
}

/// The contexts that report nothing about a size or an argument that is not an integer
/// constant expression: an array bound (a variable length array, which a declaration folds
/// without undefined behaviour; the sign is the declaration's to check) and the argument of an
/// attribute other than `aligned` (the attribute reports it, with its name). An array bound has
/// its overflow warnings and Clang's error for a type that is not an integer type.
static void testQuietContexts(void) {
  static const ConstRow rows[] = {
      {CONST_ARRAY_SIZE_FIELD, "(int)(1.0 + 1.0)", CONST_STATUS_FOLDED, "2", "", "", ""},
      {CONST_ARRAY_SIZE_FIELD, "(int)(1.0 + 1.0) - 5", CONST_STATUS_FOLDED, "-3", "", "", ""},
      {CONST_ARRAY_SIZE_FIELD,
       "(int)(1.0 + 1.0) + (1 << -1)",
       CONST_STATUS_FOLDED,
       "2",
       "",
       "",
       ""},
      {CONST_ARRAY_SIZE_FIELD,
       "(1, 2)",
       CONST_STATUS_FOLDED,
       "2",
       "warning 1:2 left operand of comma operator has no effect",
       "",
       ""},
      {CONST_ARRAY_SIZE_FIELD, "1 / 0", CONST_STATUS_NOT_CONSTANT, "", "", "", ""},
      {CONST_ARRAY_SIZE_FIELD, "(int)1e10", CONST_STATUS_NOT_CONSTANT, "", "", "", ""},
      {CONST_ARRAY_SIZE_FIELD, "(-2147483647 - 1) / -1", CONST_STATUS_NOT_CONSTANT, "", "", "", ""},
      {CONST_ARRAY_SIZE_FIELD,
       "(int)(1.0 + 1.0) + 2147483647",
       CONST_STATUS_NOT_CONSTANT,
       "",
       "",
       "",
       ""},
      {CONST_ARRAY_SIZE_FIELD,
       "2147483647 + 1",
       CONST_STATUS_ICE,
       "-2147483648",
       "",
       "warning 1:12 overflow in expression; result is -2147483648 with type 'int'",
       "warning 1:12 overflow in expression; result is -2147483648 with type 'int'"},
      {CONST_ARRAY_SIZE_FIELD,
       "1.5",
       CONST_STATUS_INVALID,
       "",
       "",
       "error 1:1 size of array has non-integer type 'double'",
       "error 1:1 size of array has non-integer type 'double'"},
      {CONST_ARRAY_SIZE_FILE, "(int)(1.0 + 1.0)", CONST_STATUS_FOLDED, "2", "", "", ""},
      {CONST_ARRAY_SIZE_FILE,
       "1 + sizeof(int[(int)(1.0 + 1.0)])",
       CONST_STATUS_NOT_CONSTANT,
       "",
       "",
       "",
       ""},
      {CONST_ARRAY_SIZE_FILE, "0 ? 1 : 2", CONST_STATUS_ICE, "2", "", "", ""},
      {CONST_ATTRIBUTE_ARG, "2147483647 + 1", CONST_STATUS_ICE, "-2147483648", "", "", ""},
      {CONST_ATTRIBUTE_ARG, "(int)(1.0 + 1.0)", CONST_STATUS_NOT_CONSTANT, "", "", "", ""},
      {CONST_ATTRIBUTE_ARG, "1 / 0", CONST_STATUS_NOT_CONSTANT, "", "", "", ""},
      {CONST_ATTRIBUTE_ARG, "1.5", CONST_STATUS_INVALID, "", "", "", ""},
  };
  checkConstRows("x86_64-linux-gnu", rows, sizeof(rows) / sizeof(rows[0]));
}

// ---------------------------------------------------------------------------------------------
// Declarations

/// A declaration and what it gives.
typedef struct DeclRow {
  /// The source.
  const char *src;
  /// PARSER_FIXTURE_* bits.
  unsigned flags;
  /// The type of `a`, as QualType_print() spells it (Clang's AST: a variable bound spelled as its
  /// expression).
  const char *type;
  /// Whether the declaration of `a` is invalid.
  bool invalid;
  /// The diagnostics.
  const char *diags;
} DeclRow;

/// Array bounds of declarations at file scope: a constant array of an integer constant
/// expression, Clang's errors for a negative size and the zero-size extension; a variable
/// length array folded once per declaration, at its name, for an object, a typedef name or a
/// pointer to one; Clang's errors when it cannot be folded, by kind of declaration; a function
/// whose type is variably modified; a parameter's bound left variable.
static void testArrayDeclarations(void) {
  static const DeclRow rows[] = {
      {"int a[(int)(1.0 + 1.0)];",
       0,
       "int[2]",
       false,
       "warning 1:5 variable length array folded to constant array as an extension"},
      {"int a[1 / 0];",
       0,
       "int[1 / 0]",
       true,
       "error 1:5 variable length array declaration not allowed at file scope"},
      {"int a[-1];", 0, "int", true, "error 1:7 'a' declared as an array with a negative size"},
      {"int a[2147483647 + 1];",
       0,
       "int",
       true,
       "warning 1:18 overflow in expression; result is -2147483648 with type 'int' / error 1:7 'a' "
       "declared as an array with a negative size"},
      {"int a[0];", 0, "int[0]", false, ""},
      {"int a[0];",
       PARSER_FIXTURE_PEDANTIC,
       "int[0]",
       false,
       "warning 1:7 zero size arrays are an extension"},
      {"int a[0 ? 1 : 2];", 0, "int[2]", false, ""},
      {"int a[sizeof(1 / 0)];", 0, "int[4]", false, ""},
      {"int a[1.5];", 0, "int", true, "error 1:7 size of array has non-integer type 'double'"},
      {"typedef int a[(int)(1.0 + 1.0)];",
       0,
       "int[2]",
       false,
       "warning 1:13 variable length array folded to constant array as an extension"},
      {"typedef int a[(int)(1.0 + 1.0) - 5];",
       0,
       "int[(int)(1. + 1.) - 5]",
       true,
       "error 1:13 array size is negative"},
      {"typedef int a[1 / 0];",
       0,
       "int[1 / 0]",
       true,
       "error 1:13 variable length array declaration not allowed at file scope"},
      {"int (*a)[(int)(1.0 + 1.0)];",
       0,
       "int (*)[2]",
       false,
       "warning 1:7 variable length array folded to constant array as an extension"},
      {"int (*a)[1 / 0];",
       0,
       "int (*)[1 / 0]",
       true,
       "error 1:7 variably modified type declaration not allowed at file scope"},
      {"int a[2][(int)(1.0 + 1.0)];",
       0,
       "int[2][2]",
       false,
       "warning 1:5 variable length array folded to constant array as an extension"},
      {"int a[(int)(1.0 + 1.0)][(int)(1.0 + 1.0)];",
       PARSER_FIXTURE_PEDANTIC,
       "int[2][2]",
       false,
       "warning 1:5 variable length array folded to constant array as an extension"},
      {"int a[(int)(0.5 + 0.5) - 1];",
       PARSER_FIXTURE_PEDANTIC,
       "int[0]",
       false,
       "warning 1:5 variable length array folded to constant array as an extension"},
      {"int a[(1, 2)];",
       0,
       "int[2]",
       false,
       "warning 1:8 left operand of comma operator has no effect / warning 1:5 variable length "
       "array folded to constant array as an extension"},
      {"int a[2][1 / 0];",
       0,
       "int[2][1 / 0]",
       true,
       "error 1:5 variable length array declaration not allowed at file scope"},
      {"int (*a[2])[1 / 0];",
       0,
       "int (*[2])[1 / 0]",
       true,
       "error 1:7 variably modified type declaration not allowed at file scope"},
      {"extern int a[2]; int a[(int)(1.0 + 1.0)];",
       0,
       "int[2]",
       false,
       "warning 1:22 variable length array folded to constant array as an extension"},
      {"int (*a(void))[(int)(1.0 + 1.0)];",
       0,
       "int (*(void))[(int)(1. + 1.)]",
       true,
       "error 1:7 function declaration cannot have variably modified type"},
      {"void a(int p[(int)(1.0 + 1.0)][1 / 0]);", 0, "void (int (*)[1 / 0])", false, ""},
      {"int a[sizeof(int[(int)(1.0 + 1.0)])];",
       0,
       "int[sizeof(int[(int)(1. + 1.)])]",
       true,
       "error 1:5 variable length array declaration not allowed at file scope"},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    ParserFixture f;
    ParserFixture_initWith(&f, "x86_64-linux-gnu", rows[i].src, rows[i].flags);
    ParserFixture_parse(&f);
    printf("  row: %s\n", rows[i].src);
    ParserFixture_expectDiags(&f, rows[i].diags);
    ParserFixture_expectType(&f, "a", rows[i].type);
    TEST_ASSERT(
        ParserFixture_lookup(&f, "a")->invalid == rows[i].invalid,
        "the declaration is invalid as in Clang");
    ParserFixture_done(&f);
  }
}

/// The alignment `_Alignas` of an expression records: that of an integer constant expression
/// whose value is a power of two (as Clang reads it: `2147483647 + 1` is 2^31), capped at
/// TYPE_MAX_ALIGN; nothing for a value that is not one, for 0, or for an operand that is not
/// an integer constant expression (Clang's error).
static void testAlignAs(void) {
  static const struct {
    /// The declaration of `a`.
    const char *src;
    /// The alignment recorded.
    unsigned align;
    /// The diagnostics.
    const char *diags;
  } rows[] = {
      {"_Alignas(1 ? 8 : 1 / 0) int a;", 8, ""},
      {"_Alignas(2147483647 + 1) int a;",
       TYPE_MAX_ALIGN,
       "warning 1:21 overflow in expression; result is -2147483648 with type 'int'"},
      {"_Alignas(4294967296) int a;", TYPE_MAX_ALIGN, ""},
      {"_Alignas(0) int a;", 0, ""},
      {"_Alignas((int)(1.0 + 1.0)) int a;",
       0,
       "error 1:10 'aligned' attribute requires integer constant"},
      {"_Alignas(16) _Alignas(sizeof(int) * 8) int a;", 32, ""},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    ParserFixture f;
    ParserFixture_init(&f, "x86_64-linux-gnu", rows[i].src);
    ParserFixture_parse(&f);
    printf("  row: %s\n", rows[i].src);
    ParserFixture_expectDiags(&f, rows[i].diags);
    Decl *d = ParserFixture_lookup(&f, "a");
    TEST_ASSERT(d && !d->invalid, "a is declared");
    if (d->alignAs != rows[i].align)
      printf("  alignment %u, expected %u\n", d->alignAs, rows[i].align);
    TEST_ASSERT(d->alignAs == rows[i].align, "the alignment is Clang's");
    ParserFixture_done(&f);
  }
}

// ---------------------------------------------------------------------------------------------
// Values this host cannot compute

/// \return the name of a target whose `long double` this host cannot fold, or NULL.
static const char *unfoldableTarget(void) {
  static const char *const targets[] = {
      "x86_64-linux-gnu", "aarch64-linux-gnu", "arm64-apple-macos", "x86_64-apple-macos"};
  for (size_t i = 0; i < sizeof(targets) / sizeof(targets[0]); ++i) {
    const Target *target = Target_find(StringRef_fromCString(targets[i]));
    if (!ConstFloat_canFold(target->longDoubleFormat))
      return targets[i];
  }
  return NULL;
}

/// On a target whose `long double` this host cannot fold, a value that depends on one is an
/// error where it is required, with the reason; not where it is not evaluated, nor in `sizeof`.
static void testNotEvaluable(void) {
  const char *target = unfoldableTarget();
  TEST_ASSERT(target, "every host lacks some target's long double");
  printf("  long double not foldable on %s\n", target);
  const char *note =
      "note 1:1 cannot compute a value of type 'long double' on this host, whose "
      "format for it differs from the target's";
  StringBuffer sb;
  StringBuffer_init(&sb);
  StringBuffer_appendSprintf(
      &sb, "error 1:1 constant expression cannot be evaluated on this host / %s", note);
  StringBuffer chosen;
  StringBuffer_init(&chosen);
  StringBuffer_appendSprintf(
      &chosen,
      "error 1:1 constant expression cannot be evaluated on this host / note 1:27%s",
      note + strlen("note 1:1"));
  ConstRow rows[] = {
      {CONST_ENUMERATOR, "(int)1.0L", CONST_STATUS_INVALID, "", "", sb.data, sb.data},
      {CONST_ENUMERATOR,
       "__builtin_constant_p(1) ? (int)1.0L : 2",
       CONST_STATUS_INVALID,
       "",
       "",
       chosen.data,
       chosen.data},
      {CONST_ALIGNMENT, "(int)1.0L", CONST_STATUS_INVALID, "", "", sb.data, sb.data},
      {CONST_ARRAY_SIZE_FILE, "(int)1.0L", CONST_STATUS_INVALID, "", "", sb.data, sb.data},
      {CONST_ENUMERATOR, "sizeof(1.0L) == sizeof(long double)", CONST_STATUS_ICE, "1", "", "", ""},
      {CONST_ENUMERATOR,
       "1 || 1.0L == 2.0L",
       CONST_STATUS_FOLDED,
       "1",
       "",
       "",
       "warning 1:1 expression is not an integer constant expression; folding it to a constant "
       "is a GNU extension"},
      // Clang has the warning here too: the literal is out of the range of `int`, which this host
      // cannot tell.
      {CONST_ENUMERATOR, "0 && (int)1e300L", CONST_STATUS_ICE, "0", "", "", ""},
  };
  checkConstRows(target, rows, sizeof(rows) / sizeof(rows[0]));
  StringBuffer_done(&chosen);

  // The declaration is kept, invalid.
  ParserFixture f;
  ParserFixture_init(&f, target, "int a[(int)1.0L];");
  ParserFixture_parse(&f);
  StringBuffer_clear(&sb);
  StringBuffer_appendSprintf(
      &sb,
      "error 1:7 constant expression cannot be evaluated on this host / note 1:7 cannot compute a "
      "value of type 'long double' on this host, whose format for it differs from the target's");
  ParserFixture_expectDiags(&f, sb.data);
  ParserFixture_expectType(&f, "a", "int");
  TEST_ASSERT(ParserFixture_lookup(&f, "a")->invalid, "a is invalid");
  ParserFixture_done(&f);
  StringBuffer_done(&sb);

  // A number that depends on one is not known, and a valid initializer; an address is an error.
  ParserFixture_init(
      &f,
      target,
      "struct S { int a, b[9]; }; int *p;\n"
      "int isAligned = __builtin_is_aligned(16, (int)16.0L);\n"
      "int ofUnknown = __builtin_is_aligned((int)16.0L, 16);\n"
      "int ofPointer = __builtin_is_aligned(&p, (int)16.0L);\n"
      "unsigned long offset = __builtin_offsetof(struct S, b[(int)1.0L]);\n"
      "_Static_assert(((1.0L ? (void)0 : (void)1), 2) == 2, \"void\");\n"
      "int **aligned = __builtin_align_up(&p, (int)16.0L);\n"
      "int *chosen = 1.0L ? (int *)0 : (int *)4;\n"
      "int *condition = (int)1.0L ?: (int *)4;\n"
      "enum { K = __builtin_offsetof(struct S, b[(int)1.0L]) };\n");
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(
      &f,
      "error 7:17 initializer element is not a compile-time constant / "
      "error 8:15 initializer element is not a compile-time constant / "
      "warning 9:28 pointer/integer type mismatch in conditional expression ('int' and 'int *') / "
      "error 9:18 initializer element is not a compile-time constant / "
      "error 10:12 constant expression cannot be evaluated on this host / "
      "note 10:43 cannot compute a value of type 'long double' on this host, whose format for it "
      "differs from the target's");
  ParserFixture_done(&f);
}

/// `__builtin_constant_p` over values this host cannot compute: whether the operand is a constant
/// is known without its value, but where that value selects what is evaluated, or a zero has no
/// result, and there the answer is an error where it is required, not a guess.
static void testUnknownConstantP(void) {
  static const struct {
    /// The operand.
    const char *operand;
    /// Clang's answer.
    int value;
  } rows[] = {
      {"1.0L", 1},
      {"(int)1.0L", 1},
      {"(_Bool)1.0L", 1},
      {"(float)1.0L", 1},
      {"1.0L + 1", 1},
      {"-1.0L", 1},
      {"1.0L / 0", 1},
      {"(int)1.0L / 1", 1},
      {"(int)1.0L / 0", 0},
      {"(_Complex int)1.0L / 0", 0},
      {"1 << (int)99.0L", 1},
      {"1.0L == 2.0L", 1},
      {"(1.0L, 2)", 1},
      {"(_Complex long double)1.0L", 1},
      {"kl", 1},
      {"1.0L ? 1 : 2.0", 1},
      {"1.0L && 2.0L", 1},
      {"0 && (1.0L ? 1 : i)", 1},
      {"1 ? 2.0L : (1.0L ? 1 : i)", 1},
      {"1.0L ? i : j", 0},
      {"1.0L * i", 0},
      {"(int)1.0L + i", 0},
      {"(1.0L, i)", 0},
      {"(void)1.0L", 0},
      {"(void)(1.0L || i)", 0},
      {"__builtin_fabsl(-1.0L)", 1},
      {"__builtin_isnan(1.0L)", 1},
      {"__builtin_popcount((int)3.0L)", 1},
      {"__builtin_fpclassify(0, 1, 2, 3, 4, 1.0L)", 1},
      {"__builtin_constant_p(1.0L)", 1},
      {"i", 0},
      {"&i", 0},
      {"\"abc\"", 1},
  };
  StringBuffer src;
  ParserFixture f;
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    const char *e = rows[i].operand;
    int value = rows[i].value;
    printf("  row: %s\n", e);
    StringBuffer_init(&src);
    StringBuffer_append(&src, "int i, j; const long double kl = 1.0L;\n");
    StringBuffer_appendSprintf(&src, "enum { E = __builtin_constant_p(%s) };\n", e);
    StringBuffer_appendSprintf(&src, "_Static_assert(E == %d, \"\");\n", value);
    StringBuffer_appendSprintf(&src, "int a[1 + __builtin_constant_p(%s)];\n", e);
    StringBuffer_appendSprintf(&src, "int s = __builtin_constant_p(%s) ? 3 : 4;\n", e);
    ParserFixture_init(&f, "aarch64-linux-gnu", src.data);
    ParserFixture_parse(&f);
    // Clang's warnings about some of the operands need the value.
    TEST_ASSERT(SourceMgr_getErrorCount(&f.pp.tsm.sm) == 0, "no error");
    TestSourceMgr_clearDiagnostics(&f.pp.tsm);
    ParserFixture_expectType(&f, "a", value ? "int[2]" : "int[1]");
    ParserFixture_done(&f);
    StringBuffer_done(&src);
  }

  static const char *const depending[] = {
      "1.0L ? 1 : i",
      "1.0L ?: i",
      "1.0L && i",
      "1.0L || i",
      "1 / (int)1.0L",
      "1 % (int)1.0L",
      "(_Complex int)1 / (int)1.0L",
      "((void)(1.0L || i), 2)",
      "((void)(1.0L || i), 1) ? 2 : 3",
      "1 && (1.0L || i)",
      "1.0L ? (1.0L || i) : 2",
      "1 + (int)(1.0L ? 1 : i)",
      "__builtin_clz((int)1.0L)",
      "__builtin_ctz((int)1.0L)",
      "__builtin_memcmp(\"a\", \"b\", (int)1.0L)",
      "__builtin_strncmp(\"a\", \"b\", (int)1.0L)",
      "__builtin_is_aligned(16, (int)16.0L)",
      "__builtin_fpclassify(0, 1, i, 3, 4, 1.0L)",
  };
  for (size_t i = 0; i < sizeof(depending) / sizeof(depending[0]); ++i) {
    printf("  row: %s\n", depending[i]);
    StringBuffer_init(&src);
    StringBuffer_appendSprintf(&src, "int i; enum { E = __builtin_constant_p(%s) };", depending[i]);
    ParserFixture_init(&f, unfoldableTarget(), src.data);
    ParserFixture_parse(&f);
    ParserFixture_expectDiags(
        &f,
        "error 1:19 constant expression cannot be evaluated on this host / note 1:19 cannot "
        "compute a value of type 'long double' on this host, whose format for it differs from the "
        "target's");
    ParserFixture_done(&f);
    StringBuffer_done(&src);
  }
}

/// The memory order of an atomic operation that this host cannot compute is not checked.
static void testUnknownMemoryOrder(void) {
  ParserFixture f;
  ParserFixture_init(
      &f,
      "aarch64-linux-gnu",
      "int x;\n"
      "int f(void) { return __atomic_load_n(&x, __builtin_isnan(1.0L)); }\n"
      "int g(void) { return __atomic_load_n(&x, (int)5.0L); }\n");
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(&f, "");
  ParserFixture_done(&f);
}

/// Where Clang takes only an integer constant expression without a word, an operand that is not
/// evaluated and is one only there, as it depends on a `long double` that hosts other than AArch64
/// Linux cannot compute: an enumerator, the width of a bit-field, a `case` and `_Static_assert`
/// without the folding warning of -pedantic, a null pointer constant, the bound of an array that is
/// not variable, and the operand of a conditional beside a pointer. The diagnostics are those of
/// a host that computes the value too.
static void testUnknownNotEvaluated(void) {
  // `__extension__`: without the warning on the operator itself.
  static const char *const rows[] = {
      "0 && __extension__(__builtin_isnan(1.0L) ?: 1 / 0)",
      "0 && (__builtin_isnan(1.0L) ? 1 : 1 / 0)",
      "0 && (__builtin_isfinite(1.0L) ? 1 / 0 : 1)",
      "0 && (__builtin_isnan(1.0L) && 1 / 0)",
      "0 && (__builtin_isnan(1.0L) || 1 / 0)",
      "0 && (int)1.5L",
      "0 && (_Bool)__extension__(1.5L)",
      "0 && ((int)1.5L ? 1 / 0 : 1)",
  };
  StringBuffer src, diags;
  StringBuffer_init(&src);
  StringBuffer_init(&diags);
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    const char *e = rows[i];
    printf("  row: %s\n", e);
    StringBuffer_clear(&src);
    StringBuffer_appendSprintf(&src, "enum { E = %s };\n", e);
    StringBuffer_appendSprintf(&src, "struct { int b : 1 + (%s); } s;\n", e);
    StringBuffer_appendSprintf(
        &src, "int f(int i) { switch (i) { case %s: return 1; } return 0; }\n", e);
    StringBuffer_appendSprintf(&src, "_Static_assert(!(%s), \"m\");\n", e);
    StringBuffer_appendSprintf(&src, "int *p = (%s);\n", e);
    StringBuffer_appendSprintf(&src, "int a[1 + (%s)];\n", e);
    StringBuffer_appendSprintf(&src, "int x; __typeof__(x ? &x : (%s)) q;\n", e);
    StringBuffer_clear(&diags);
    const char *division = strchr(e, '/');
    if (division)
      StringBuffer_appendSprintf(
          &diags, "warning 5:%d division by zero is undefined / ", (int)(division - e) + 11);
    StringBuffer_append(
        &diags,
        "warning 5:10 expression which evaluates to zero treated as a null pointer constant of "
        "type 'int *'");
    ParserFixture f;
    ParserFixture_initWith(&f, "aarch64-linux-gnu", src.data, PARSER_FIXTURE_PEDANTIC);
    ParserFixture_parse(&f);
    ParserFixture_expectDiags(&f, diags.data);
    ParserFixture_expectType(&f, "a", "int[1]");
    ParserFixture_done(&f);
  }
  StringBuffer_done(&diags);
  StringBuffer_done(&src);
}

// ---------------------------------------------------------------------------------------------
// A choice by __builtin_constant_p

/// `__builtin_constant_p(x) ? a : b`, the condition in parentheses, casts or selections: an
/// integer constant expression if it folds, whatever its operands are, also one that is not
/// evaluated; what is undefined in it has no note. Not so with another operator over the call, nor
/// for GNU `a ?: b`. Under -pedantic.
static void testConstantPChoice(void) {
  static const struct {
    /// The source.
    const char *src;
    /// Clang's diagnostics.
    const char *diags;
  } rows[] = {
      {"enum { E = __builtin_constant_p(1.0) ? (int)(1.0 + 1.0) : i };", ""},
      {"enum { E = __builtin_constant_p(i) ? i : (0, 2) };",
       "warning 2:43 left operand of comma operator has no effect"},
      {"enum { E = (long)(__extension__ __builtin_constant_p(1)) ? 3 : i };", ""},
      {"enum { E = 1 + (__builtin_constant_p(1) ? __builtin_constant_p(i) ? i : 2 : i) };", ""},
      {"enum { E = 0 && (__builtin_constant_p(1) ? 3 : i) };",
       "warning 2:14 use of logical '&&' with constant operand / note 2:14 use '&' for a "
       "bitwise operation / note 2:14 remove constant to silence this warning"},
      {"enum { E = 0 && (__builtin_constant_p(1) ? 1 / 0 : 3) };",
       "warning 2:12 expression is not an integer constant expression; folding it to a "
       "constant is a GNU extension"},
      {"enum { E = __builtin_constant_p(1) ? 1 / 0 : 3 };",
       "error 2:12 expression is not an integer constant expression / note 2:40 division "
       "by zero"},
      {"enum { E = __builtin_constant_p(1) ? i : 3 };",
       "error 2:38 expression is not an integer constant expression"},
      {"enum { E = __builtin_constant_p(1) ? 1 << 40 : i };", ""},
      {"enum { E = __builtin_constant_p(1) ? 2147483647 + 1 : i };",
       "warning 2:49 overflow in expression; result is -2147483648 with type 'int'"},
      {"enum { E = __builtin_constant_p(1) ? (long)&i : 0 };",
       "error 2:12 expression is not an integer constant expression"},
      {"enum { E = (int)(__builtin_constant_p(1) ? 1.5 : 0) };",
       "warning 2:12 expression is not an integer constant expression; folding it to a "
       "constant is a GNU extension"},
      {"enum { E = (int)(1.0 + 1.0) + (__builtin_constant_p(1) ? 1 << 40 : i) };",
       "warning 2:12 expression is not an integer constant expression; folding it to a "
       "constant is a GNU extension"},
      {"enum { E = (int)(1.0 + 1.0) + (1 << 33) + (__builtin_constant_p(1) ? 1 << 40 : "
       "i) };",
       "warning 2:12 expression is not an integer constant expression; folding it to a "
       "constant is a GNU extension / note 2:34 shift count 33 >= width of type 'int' "
       "(32 bits)"},
      {"enum { E = (int)(1.0 + 1.0) + (__builtin_constant_p(1) ? 1 / 0 : i) };",
       "error 2:12 expression is not an integer constant expression / note 2:60 division "
       "by zero"},
      {"enum { E = !__builtin_constant_p(i) ? 3 : i };",
       "warning 2:12 expression is not an integer constant expression; folding it to a "
       "constant is a GNU extension"},
      {"enum { E = __builtin_constant_p(1) ?: i };",
       "warning 2:37 use of GNU ?: conditional expression extension, omitting middle "
       "operand / warning 2:12 expression is not an integer constant expression; folding "
       "it to a constant is a GNU extension"},
      {"enum { E = __builtin_choose_expr(__builtin_constant_p(1) ? 1 : i, 3, 4) };", ""},
      {"_Static_assert(__builtin_constant_p(1) ? 1 : i, \"\");", ""},
      {"struct { int b : __builtin_constant_p(1) ? 3 : i; } s;", ""},
      {"int f(int n) { switch (n) { case __builtin_constant_p(1) ? 3 : i: return 1; } "
       "return 0; }",
       ""},
      {"int a[__builtin_constant_p(1) ? 2 : i];", ""},
      {"_Alignas(__builtin_constant_p(1) ? 8 : i) int a;", ""},
      {"int *p = __builtin_constant_p(i) ? i : 0;",
       "warning 2:10 expression which evaluates to zero treated as a null pointer "
       "constant of type 'int *'"},
      {"enum { E = __builtin_popcount(1) ? 3 : i };",
       "warning 2:12 expression is not an integer constant expression; folding it to a constant "
       "is a GNU extension"},
      {"__typeof__(i ? &i : (__builtin_constant_p(1) ? (long)&i : 0)) p;",
       "warning 2:14 pointer/integer type mismatch in conditional expression ('int *' and 'long')"},
      {"int *p = __builtin_constant_p(i) ? 0 : i;",
       "error 2:6 incompatible integer to pointer conversion initializing 'int *' with "
       "an expression of type 'int' / error 2:10 initializer element is not a "
       "compile-time constant"},
      {"__typeof__(i ? &i : (__builtin_constant_p(1) ? 0 : i)) p;", ""},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    printf("  row: %s\n", rows[i].src);
    StringBuffer src;
    StringBuffer_init(&src);
    StringBuffer_appendSprintf(&src, "int i;\n%s", rows[i].src);
    ParserFixture f;
    ParserFixture_initWith(&f, "x86_64-linux-gnu", src.data, PARSER_FIXTURE_PEDANTIC);
    ParserFixture_parse(&f);
    ParserFixture_expectDiags(&f, rows[i].diags);
    ParserFixture_done(&f);
    StringBuffer_done(&src);
  }
  TEST_PASS();
}

int test_sema_const_main(void) {
  testReportingContexts();
  testQuietContexts();
  testArrayDeclarations();
  testAlignAs();
  testNotEvaluable();
  testUnknownConstantP();
  testUnknownMemoryOrder();
  testUnknownNotEvaluated();
  testConstantPChoice();
  return 0;
}
