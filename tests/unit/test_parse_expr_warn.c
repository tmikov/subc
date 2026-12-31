/// \file test_parse_expr_warn.c
/// Unit tests for Clang's warnings about operators, measured with Clang 18 in an array bound:
/// precedence, `!` on the left of a comparison, constant operands of `&&` and `||`, `2 ^ N`, the
/// condition of `?:`, unused left operands of commas, their silence in macros and in the operand
/// of `sizeof`; and GNU `?:`, `__extension__` in an expression, a type name after `sizeof`
/// without parentheses and a postfix operator after `sizeof` of a type name.

#include "ParserFixture.h"
#include "test_common.h"

#include <string.h>

/// An expression, the flags of its fixture and its diagnostics.
typedef struct DiagRow {
  /// The expression.
  const char *src;
  /// PARSER_FIXTURE_* bits.
  unsigned flags;
  /// Its diagnostics.
  const char *diags;
} DiagRow;

/// An expression, its tree and its type.
typedef struct TypedRow {
  /// The target.
  const char *target;
  /// The expression.
  const char *src;
  /// Its tree (see ParserFixture_describeExpr()).
  const char *tree;
  /// Whether \c tree shows the implicit conversions.
  bool implicit;
  /// Its type, as QualType_print() spells it.
  const char *type;
} TypedRow;

/// Clang's warnings on by default for the operators, measured in an array bound (where Clang
/// gives fewer than in a function body: no warnings that need reachability or the analysis of
/// the full expression's implicit conversions): precedence (a comparison in `&`, `^`, `|`; `+`
/// or `-` in a shift), `!` on the left of a comparison or `&`, a constant operand of `&&` and
/// `||` (folded), `2 ^ N`, the condition of `?:` whose truth is known, unused left operands of
/// commas (not in the operand of `sizeof`), and GNU `?:` and `__extension__` under -pedantic.
static void testOperatorWarnings(void) {
  static const DiagRow rows[] = {
      // A bitwise operand exempts the other from the precedence warning; `||` folds without its
      // right operand when its left one is true.
      {"1 & 2 | 3 == 4", 0, ""},
      {"3 == 4 | 1 & 2", 0, ""},
      {"1 && ((1 || 1 / 0) + 1)",
       0,
       "warning 1:3 use of logical '&&' with constant operand / note 1:3 use '&' for a bitwise "
       "operation / note 1:3 remove constant to silence this warning"},
      {"1 << 1 + 1",
       0,
       "warning 1:8 operator '<<' has lower precedence than '+'; '+' will be evaluated "
       "first / note 1:8 place parentheses around the '+' expression to silence this "
       "warning"},
      {"1 >> 2 - 1",
       0,
       "warning 1:8 operator '>>' has lower precedence than '-'; '-' will be evaluated "
       "first / note 1:8 place parentheses around the '-' expression to silence this "
       "warning"},
      {"1 + 1 << 1",
       0,
       "warning 1:3 operator '<<' has lower precedence than '+'; '+' will be evaluated "
       "first / note 1:3 place parentheses around the '+' expression to silence this "
       "warning"},
      {"1 << (1 + 1)", 0, ""},
      {"1 << 1 * 2", 0, ""},
      {"1 & 1 == 1",
       0,
       "warning 1:3 & has lower precedence than ==; == will be evaluated first / note "
       "1:3 place parentheses around the '==' expression to silence this warning / "
       "note 1:3 place parentheses around the & expression to evaluate it first"},
      {"1 == 1 & 1",
       0,
       "warning 1:8 & has lower precedence than ==; == will be evaluated first / note "
       "1:8 place parentheses around the '==' expression to silence this warning / "
       "note 1:8 place parentheses around the & expression to evaluate it first"},
      {"1 | 1 != 1",
       0,
       "warning 1:3 | has lower precedence than !=; != will be evaluated first / note "
       "1:3 place parentheses around the '!=' expression to silence this warning / "
       "note 1:3 place parentheses around the | expression to evaluate it first"},
      {"1 ^ 1 < 1",
       0,
       "warning 1:3 ^ has lower precedence than <; < will be evaluated first / note "
       "1:3 place parentheses around the '<' expression to silence this warning / note "
       "1:3 place parentheses around the ^ expression to evaluate it first"},
      {"1 & (1 == 1)", 0, ""},
      {"(1 & 1) == 1", 0, ""},
      {"1 & 1 == 1 & 1",
       0,
       "warning 1:3 & has lower precedence than ==; == will be evaluated first / note "
       "1:3 place parentheses around the '==' expression to silence this warning / "
       "note 1:3 place parentheses around the & expression to evaluate it first"},
      {"1 & 2 < 3 | 4",
       0,
       "warning 1:3 & has lower precedence than <; < will be evaluated first / note "
       "1:3 place parentheses around the '<' expression to silence this warning / note "
       "1:3 place parentheses around the & expression to evaluate it first"},
      {"1 | 1 & 1", 0, ""},
      {"1 || 1 && 0", 0, ""},
      {"1.0 & 1 == 1",
       0,
       "warning 1:5 & has lower precedence than ==; == will be evaluated first / note "
       "1:5 place parentheses around the '==' expression to silence this warning / "
       "note 1:5 place parentheses around the & expression to evaluate it first / "
       "error 1:5 invalid operands to binary expression ('double' and 'int')"},
      {"!1 == 2",
       0,
       "warning 1:1 logical not is only applied to the left hand side of this "
       "comparison / note 1:1 add parentheses after the '!' to evaluate the comparison "
       "first / note 1:1 add parentheses around left hand side expression to silence "
       "this warning"},
      {"!2 == 1",
       0,
       "warning 1:1 logical not is only applied to the left hand side of this comparison / note "
       "1:1 add parentheses after the '!' to evaluate the comparison first / note 1:1 add "
       "parentheses around left hand side expression to silence this warning"},
      {"!1 & 2",
       0,
       "warning 1:1 logical not is only applied to the left hand side of this bitwise "
       "operator / note 1:1 add parentheses after the '!' to evaluate the bitwise "
       "operator first / note 1:1 add parentheses around left hand side expression to "
       "silence this warning"},
      {"!1 | 2", 0, ""},
      {"!1 < 2",
       0,
       "warning 1:1 logical not is only applied to the left hand side of this "
       "comparison / note 1:1 add parentheses after the '!' to evaluate the comparison "
       "first / note 1:1 add parentheses around left hand side expression to silence "
       "this warning"},
      {"!(1) == 2",
       0,
       "warning 1:1 logical not is only applied to the left hand side of this "
       "comparison / note 1:1 add parentheses after the '!' to evaluate the comparison "
       "first / note 1:1 add parentheses around left hand side expression to silence "
       "this warning"},
      {"!1 == (2 == 3)", 0, ""},
      {"!(1 == 2) == 3", 0, ""},
      {"!!1 == 2", 0, ""},
      {"!1.0 == 2",
       0,
       "warning 1:1 logical not is only applied to the left hand side of this "
       "comparison / note 1:1 add parentheses after the '!' to evaluate the comparison "
       "first / note 1:1 add parentheses around left hand side expression to silence "
       "this warning"},
      {"1 && 2",
       0,
       "warning 1:3 use of logical '&&' with constant operand / note 1:3 use '&' for a "
       "bitwise operation / note 1:3 remove constant to silence this warning"},
      {"1 || 5",
       0,
       "warning 1:3 use of logical '||' with constant operand / note 1:3 use '|' for a "
       "bitwise operation"},
      {"1 && (1 + 1)",
       0,
       "warning 1:3 use of logical '&&' with constant operand / note 1:3 use '&' for a "
       "bitwise operation / note 1:3 remove constant to silence this warning"},
      {"1 && -1",
       0,
       "warning 1:3 use of logical '&&' with constant operand / note 1:3 use '&' for a "
       "bitwise operation / note 1:3 remove constant to silence this warning"},
      {"1.0 && 2", 0, ""},
      {"(_Bool)1 && 2", 0, ""},
      {"1 && 1", 0, ""},
      {"1 && 2.0", 0, ""},
      {"1 && (0 && 1 / 0)", 0, ""},
      {"1 && 3 / 0", 0, ""},
      {"1 && sizeof(int)",
       0,
       "warning 1:3 use of logical '&&' with constant operand / note 1:3 use '&' for a "
       "bitwise operation / note 1:3 remove constant to silence this warning"},
      {"1 && (1 ?: 2)", 0, ""},
      {"1 && __extension__ 2",
       0,
       "warning 1:3 use of logical '&&' with constant operand / note 1:3 use '&' for a "
       "bitwise operation / note 1:3 remove constant to silence this warning"},
      {"(1, 2)", 0, "warning 1:2 left operand of comma operator has no effect"},
      {"(-1, 2)", 0, "warning 1:2 left operand of comma operator has no effect"},
      {"(1 && 2, 2)",
       0,
       "warning 1:4 use of logical '&&' with constant operand / note 1:4 use '&' for a "
       "bitwise operation / note 1:4 remove constant to silence this warning / warning "
       "1:4 left operand of comma operator has no effect"},
      {"(1 ? 2 : 3, 2)", 0, "warning 1:10 left operand of comma operator has no effect"},
      {"((1, 2), 3)",
       0,
       "warning 1:3 left operand of comma operator has no effect / warning 1:6 left "
       "operand of comma operator has no effect"},
      {"(1, 2, 3)",
       0,
       "warning 1:2 left operand of comma operator has no effect / warning 1:5 left "
       "operand of comma operator has no effect"},
      {"(1 < 2, 2)", 0, "warning 1:4 relational comparison result unused"},
      {"(1 == 2, 3)", 0, "warning 1:4 equality comparison result unused"},
      {"(1 != 2, 3)", 0, "warning 1:4 inequality comparison result unused"},
      {"((1 < 2), 3)", 0, "warning 1:5 left operand of comma operator has no effect"},
      {"((1, 0), 3)", 0, "warning 1:3 left operand of comma operator has no effect"},
      {"(1 ? 2 : (3, 0), 4)", 0, "warning 1:11 left operand of comma operator has no effect"},
      {"(1 && (2, 0), 4)", 0, "warning 1:8 left operand of comma operator has no effect"},
      {"((char)1, 2)", 0, "warning 1:2 left operand of comma operator has no effect"},
      {"(sizeof 1, 2)", 0, "warning 1:2 left operand of comma operator has no effect"},
      {"(__extension__ 1, 2)", 0, "warning 1:16 left operand of comma operator has no effect"},
      {"(1 ?: 2, 3)", 0, "warning 1:7 left operand of comma operator has no effect"},
      {"sizeof((1, 2))", 0, ""},
      {"sizeof(char[sizeof((1, 2))])", 0, ""},
      // An array bound in the type name of `sizeof` is evaluated. The bound is not a constant, and
      // Clang analyzes the variable length array again.
      {"sizeof(int[(1, 2)])",
       0,
       "warning 1:13 left operand of comma operator has no effect / warning 1:13 left operand of "
       "comma operator has no effect"},
      {"sizeof sizeof(int[(1, 2)])",
       0,
       "warning 1:20 left operand of comma operator has no effect"},
      {"sizeof (_Alignof(int[(1, 2)]))",
       0,
       "warning 1:23 left operand of comma operator has no effect"},
      // A left operand 0 makes the shift false without folding it (which fails here).
      {"0 << 40 ? 1 : 2",
       0,
       "warning 1:3 converting the result of '<<' to a boolean always evaluates to false"},
      {"2 ^ 3",
       0,
       "warning 1:3 result of '2 ^ 3' is 1; did you mean '1 << 3' (8)? / note 1:3 "
       "replace expression with '0x2 ^ 3' to silence this warning"},
      {"10 ^ 3",
       0,
       "warning 1:4 result of '10 ^ 3' is 9; did you mean '1e3'? / note 1:4 replace "
       "expression with '0xA ^ 3' to silence this warning"},
      {"2 ^ 32",
       0,
       "warning 1:3 result of '2 ^ 32' is 34; did you mean '1LL << 32'? / note 1:3 "
       "replace expression with '0x2 ^ 32' to silence this warning"},
      {"2 ^ 31",
       0,
       "warning 1:3 result of '2 ^ 31' is 29; did you mean '1LL << 31'? / note 1:3 replace "
       "expression with '0x2 ^ 31' to silence this warning"},
      {"2 ^ 30",
       0,
       "warning 1:3 result of '2 ^ 30' is 28; did you mean '1 << 30' (1073741824)? / "
       "note 1:3 replace expression with '0x2 ^ 30' to silence this warning"},
      {"2 ^ 64",
       0,
       "warning 1:3 result of '2 ^ 64' is 66; did you mean exponentiation? / note 1:3 "
       "replace expression with '0x2 ^ 64' to silence this warning"},
      {"2 ^ 65", 0, ""},
      {"2 ^ 0",
       0,
       "warning 1:3 result of '2 ^ 0' is 2; did you mean '1 << 0' (1)? / note 1:3 "
       "replace expression with '0x2 ^ 0' to silence this warning"},
      {"10 ^ -1",
       0,
       "warning 1:4 result of '10 ^ -1' is -11; did you mean '1e-1'? / note 1:4 "
       "replace expression with '0xA ^ -1' to silence this warning"},
      {"10 ^ +2",
       0,
       "warning 1:4 result of '10 ^ +2' is 8; did you mean '1e2'? / note 1:4 replace "
       "expression with '0xA ^ +2' to silence this warning"},
      {"2 ^ +3",
       0,
       "warning 1:3 result of '2 ^ +3' is 1; did you mean '1 << +3' (8)? / note 1:3 "
       "replace expression with '0x2 ^ +3' to silence this warning"},
      {"2^3",
       0,
       "warning 1:2 result of '2^3' is 1; did you mean '1 << 3' (8)? / note 1:2 "
       "replace expression with '0x2 ^ 3' to silence this warning"},
      {"2L ^ 3L",
       0,
       "warning 1:4 result of '2L ^ 3L' is 1; did you mean '1 << 3L' (8)? / note 1:4 "
       "replace expression with '0x2 ^ 3L' to silence this warning"},
      {"2 ^ 3L", 0, ""},
      {"02 ^ 3", 0, ""},
      {"2 ^ 03", 0, ""},
      {"0x2 ^ 3", 0, ""},
      {"2u ^ 3u",
       0,
       "warning 1:4 result of '2u ^ 3u' is 1; did you mean '1 << 3u' (8)? / note 1:4 "
       "replace expression with '0x2 ^ 3u' to silence this warning"},
      {"(2) ^ 3", 0, ""},
      {"2 ^ (3)", 0, ""},
      {"1 ^ 3", 0, ""},
      {"2 ^ -1", 0, ""},
      {"(1 ? 2 : 3) ? 4 : 5",
       0,
       "warning 1:2 converting the result of '?:' with integer constants to a boolean "
       "always evaluates to 'true'"},
      {"1 << 2 ? 3 : 4",
       0,
       "warning 1:3 converting the result of '<<' to a boolean always evaluates to true"},
      {"0 << 1 ? 1 : 2",
       0,
       "warning 1:3 converting the result of '<<' to a boolean always evaluates to false"},
      {"1 << 0 ? 1 : 2",
       0,
       "warning 1:3 converting the result of '<<' to a boolean always evaluates to true"},
      {"(char)(1 << 2) ? 3 : 4", 0, ""},
      {"((1 << 2)) ? 3 : 4",
       0,
       "warning 1:5 converting the result of '<<' to a boolean always evaluates to true"},
      {"(1 ? 0 : 1) ? 2 : 3", 0, ""},
      {"(1 ? 2 : 0) ? 2 : 3", 0, ""},
      {"2.0 ? 1 : 2",
       0,
       "warning 1:1 implicit conversion from 'double' to '_Bool' changes value from 2 to true"},
      {"1.0 ? 1 : 2", 0, ""},
      {"0.0 ? 1 : 2", 0, ""},
      {"0.5 ? 1 : 2",
       0,
       "warning 1:1 implicit conversion from 'double' to '_Bool' changes value from "
       "0.5 to true"},
      {"-1.0 ? 1 : 2",
       0,
       "warning 1:1 implicit conversion from 'double' to '_Bool' changes value from -1 "
       "to true"},
      {"2.0f ? 1 : 2",
       0,
       "warning 1:1 implicit conversion from 'float' to '_Bool' changes value from 2 to true"},
      {"(2.0) ? 1 : 2",
       0,
       "warning 1:2 implicit conversion from 'double' to '_Bool' changes value from 2 to true"},
      {"2.5e10 ? 1 : 2",
       0,
       "warning 1:1 implicit conversion from 'double' to '_Bool' changes value from "
       "2.5E+10 to true"},
      {"1e-300 ? 1 : 2",
       0,
       "warning 1:1 implicit conversion from 'double' to '_Bool' changes value from "
       "1.0E-300 to true"},
      {"(1 << 2) ?: 3", 0, ""},
      {"2.0 ?: 3", 0, ""},
      {"1 ?: 2",
       PARSER_FIXTURE_PEDANTIC,
       "warning 1:4 use of GNU ?: conditional expression extension, omitting middle operand"},
      {"__extension__ (1 ?: 2)", PARSER_FIXTURE_PEDANTIC, ""},
      {"(__extension__ 1) ?: 2",
       PARSER_FIXTURE_PEDANTIC,
       "warning 1:20 use of GNU ?: conditional expression extension, omitting middle operand"},
      {"__extension__ sizeof(void)", PARSER_FIXTURE_PEDANTIC, ""},
      {"__extension__ __extension__ (1 ?: 2)", PARSER_FIXTURE_PEDANTIC, ""},
      {"-__extension__ (1 ?: 2)", PARSER_FIXTURE_PEDANTIC, ""},
      {"1 && 'a'",
       0,
       "warning 1:3 use of logical '&&' with constant operand / note 1:3 use '&' for a "
       "bitwise operation / note 1:3 remove constant to silence this warning"},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    ParserFixture f;
    ParserFixture_parseExprIn(&f, "x86_64-linux-gnu", rows[i].src, rows[i].flags, rows[i].diags);
    ParserFixture_done(&f);
  }
}

/// The warnings that Clang does not give in macros: a constant operand of `&&` with its operator
/// from a macro, an unused value written in a macro's replacement list, `^` from a macro or with
/// both operands from macros. The text of `2 ^ N` is the text the user wrote, a macro invocation
/// whole.
static void testOperatorWarningsInMacros(void) {
  static const char *const defs =
      "#define AND(a, b) a && b\n#define ID(x) x\n"
      "#define COMMA(a, b) (a, b)\n#define LT(a, b) a < b\n"
      "#define TWO 2\n#define THREE 3\n#define X(a) a\n";
  static const DiagRow rows[] = {
      {"AND(1, 2)", 0, ""},
      {"ID(1 && 2)", 0, ""},
      // Clang adds `note: expanded from macro 'COMMA'` at an argument too; subc's SourceMgr
      // gives that note only for a location in a replacement list.
      {"COMMA(1, 2)", 0, "warning 1:7 left operand of comma operator has no effect"},
      {"(LT(1, 2), 3)", 0, ""},
      {"TWO ^ 3",
       0,
       "warning 1:5 result of 'TWO ^ 3' is 1; did you mean '1 << 3' (8)? / "
       "note 1:5 replace expression with '0x2 ^ 3' to silence this warning"},
      {"2 ^ THREE",
       0,
       "warning 1:3 result of '2 ^ THREE' is 1; did you mean '1 << THREE' (8)? / "
       "note 1:3 replace expression with '0x2 ^ THREE' to silence this warning"},
      {"X(2) ^ 3",
       0,
       "warning 1:6 result of 'X(2) ^ 3' is 1; did you mean '1 << 3' (8)? / "
       "note 1:6 replace expression with '0x2 ^ 3' to silence this warning"},
      {"X(2 ^ 3)", 0, ""},
      {"X(2) ^ X(3)", 0, ""},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    char src[512];
    snprintf(src, sizeof(src), "%s%s", defs, rows[i].src);
    ParserFixture f;
    ParserFixture_initWith(&f, "x86_64-linux-gnu", src, rows[i].flags);
    ParserFixture_parseExpr(&f);
    printf("  row: %s\n", rows[i].src);
    // The rows start on line 8.
    StringBuffer expected;
    StringBuffer_init(&expected);
    for (const char *d = rows[i].diags; *d; ++d) {
      if (d[0] == ' ' && d[1] == '1' && d[2] == ':') {
        StringBuffer_append(&expected, " 8:");
        d += 2;
        continue;
      }
      StringBuffer_pushBack(&expected, *d);
    }
    ParserFixture_expectDiags(&f, expected.data);
    StringBuffer_done(&expected);
    ParserFixture_done(&f);
  }
}

/// An enumeration constant whose value is not 0 or 1, on either side of `&&`, silences the
/// warning about a constant operand, as in Clang; one whose value is 1 is no constant to warn
/// about either.
static void testConstantLogicalWithEnum(void) {
  static const char *const rows[] = {"1 && E", "E && 1", "E && 2", "1 && F"};
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    ParserFixture f;
    ParserFixture_init(&f, "x86_64-linux-gnu", rows[i]);
    QualType intType = TypeTable_builtin(&f.types, TY_INT);
    static const char *const names[] = {"E", "F"};
    for (int k = 0; k < 2; ++k) {
      const UniqString *name = StringTable_getString(&f.pp.idents, StringRef_fromCString(names[k]));
      SMRange none = {NULL, NULL};
      Decl *d = Decl_create(
          &f.pp.alloc, DECL_ENUM_CONST, IdentTable_get(&f.idents, name), none, none, intType);
      d->implicit = true;
      d->u.enumConst.enumType = intType;
      Decl_setEnumValue(d, &f.types, intType, Int128_fromS64(2 - k));
      TEST_ASSERT(Sema_declare(&f.sema, d), "the constant is declared");
    }
    ParserFixture_parseExpr(&f);
    printf("  row: %s\n", rows[i]);
    ParserFixture_expectDiags(&f, "");
    ParserFixture_done(&f);
  }
}

/// GNU `a ?: b`, GNU `__extension__` in an expression, a type name after `sizeof` or `_Alignof`
/// without its parentheses (Clang's error, recovered with them), and a postfix operator after
/// `sizeof` or `_Alignof` of a type name (Clang's error, then the operator's own).
static void testGnuFormsAndSizeofErrors(void) {
  static const TypedRow typed[] = {
      {"x86_64-linux-gnu", "1 ?: 2", "(?: 1 <omitted> 2)", true, "int"},
      {"x86_64-linux-gnu",
       "(char)1 ?: 2.0",
       "(?: (implicit int IntegralCast (cast char 1)) (implicit double IntegralToFloating "
       "<omitted>) 2.0)",
       true,
       "double"},
      {"x86_64-linux-gnu", "1 ?: 2 ?: 3", "(?: 1 <omitted> (?: 2 <omitted> 3))", false, "int"},
      {"x86_64-linux-gnu", "1 ? 2 : 3 ?: 4", "(?: 1 2 (?: 3 <omitted> 4))", false, "int"},
      {"x86_64-linux-gnu", "__extension__ 1", "(__extension__ 1)", false, "int"},
      {"x86_64-linux-gnu", "__extension__ 1 + 2", "(+ (__extension__ 1) 2)", false, "int"},
      {"x86_64-linux-gnu",
       "-__extension__ (char)1",
       "(- (implicit int IntegralCast (__extension__ (cast char 1))))",
       true,
       "int"},
  };
  for (size_t i = 0; i < sizeof(typed) / sizeof(typed[0]); ++i) {
    ParserFixture f;
    Expr *e = ParserFixture_parseExprIn(&f, typed[i].target, typed[i].src, 0, "");
    ParserFixture_expectTree(e, typed[i].implicit, typed[i].tree);
    ParserFixture_expectTypeSpelled(e->type, typed[i].type);
    ParserFixture_done(&f);
  }
  static const struct {
    /// The expression.
    const char *src;
    /// Its tree.
    const char *tree;
    /// Its diagnostics.
    const char *diags;
  } rows[] = {
      // A type name without its parentheses leaves no expression.
      {"sizeof int",
       "<null>",
       "error 1:7 expected parentheses around type name in sizeof expression"},
      {"sizeof int + 1",
       "<null>",
       "error 1:7 expected parentheses around type name in sizeof expression"},
      {"_Alignof int",
       "<null>",
       "error 1:9 expected parentheses around type name in _Alignof expression"},
      {"__alignof__ const int *",
       "<null>",
       "error 1:12 expected parentheses around type name in __alignof expression"},
      {"__alignof int",
       "<null>",
       "error 1:10 expected parentheses around type name in __alignof expression"},
      {"sizeof(int)(1)",
       "(recovery (sizeof int) 1)",
       "error 1:12 expression cannot be followed by a postfix '(' operator; add parentheses / "
       "error 1:12 called object type 'unsigned long' is not a function or function pointer"},
      {"sizeof(int)[1]",
       "<null>",
       "error 1:12 expression cannot be followed by a postfix '[' operator; add parentheses / "
       "error 1:12 subscripted value is not an array, pointer, or vector"},
      {"sizeof(int)++",
       "(recovery (sizeof int))",
       "error 1:12 expression cannot be followed by a postfix '++' operator; add parentheses / "
       "error 1:12 expression is not assignable"},
      {"sizeof(int).x",
       "(recovery (sizeof int))",
       "error 1:12 expression cannot be followed by a postfix '.' operator; add parentheses / "
       "error 1:12 member reference base type 'unsigned long' is not a structure or union"},
      {"_Alignof(int)(1)",
       "(recovery (_Alignof int) 1)",
       "error 1:14 expression cannot be followed by a postfix '(' operator; add parentheses / "
       "error 1:14 called object type 'unsigned long' is not a function or function pointer"},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    ParserFixture f;
    Expr *e = ParserFixture_parseExprIn(&f, "x86_64-linux-gnu", rows[i].src, 0, rows[i].diags);
    ParserFixture_expectTree(e, false, rows[i].tree);
    ParserFixture_done(&f);
  }
  // At the start of a line, the `(` after `sizeof(int)` is left to the caller.
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", "int a[sizeof(int)\n(1)];\n");
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(&f, "error 2:1 expected ']' / note 1:6 to match this '['");
  ParserFixture_done(&f);
}

int test_parse_expr_warn_main(void) {
  testOperatorWarnings();
  testOperatorWarningsInMacros();
  testConstantLogicalWithEnum();
  testGnuFormsAndSizeofErrors();
  return 0;
}
