/// \file test_pp_expr.c
/// Tests for the evaluator of #if expressions, PP_evalCondition(): operators, arithmetic,
/// constants, identifiers, `defined`, macro expansion in the expression, and the diagnostics.

#include "PPFixture.h"
#include "PPInternal.h"
#include "Target.h"
#include "test_common.h"

#include <string.h>

/// The branch an expression selects.
typedef enum ExprBranch {
  /// The expression is valid and its value is not zero.
  T,
  /// The value is zero, or the expression is invalid.
  F,
} ExprBranch;

/// A case of the evaluator.
typedef struct ExprRow {
  /// The name of the case, for the messages.
  const char *name;
  /// The lines before the expression line, each ending with a new-line; NULL for none.
  const char *before;
  /// The expression.
  const char *expr;
  /// The expected branch.
  ExprBranch branch;
  /// The expected diagnostics, described as PPFixture_describeDiags() does without ranges.
  const char *diags;
} ExprRow;

/// Check that the next token of \p f has the kind \p kind and, unless \p text is NULL, the
/// spelling \p text.
///
/// \param f The fixture.
/// \param kind The expected kind.
/// \param text The expected spelling, or NULL.
/// \return true if it does.
static bool nextIs(PPFixture *f, TokenKind kind, const char *text) {
  const Token *tok = PP_next(&f->pp);
  if (tok->kind != kind)
    return false;
  return !text ||
      (SMRange_size(tok->range) == strlen(text) &&
       memcmp(tok->range.start, text, strlen(text)) == 0);
}

/// Build a source from \p before and the expression line, run PP_evalCondition() on the
/// expression, and describe the result.
///
/// The source is \p before, the line "XXX " + \p expr (the three letters and the space take the
/// columns of "#if "), and the lines "#define ZZZ 1" and "  ZZZ after". The fixture reads up to
/// XXX, then evaluates the rest of the line as the dispatcher of a directive would.
///
/// \param f Receives the fixture (initialized here; the caller releases it).
/// \param src Receives the source (initialized).
/// \param target The target given to PP_setTarget() before the buffer is started, or NULL for no
///   call.
/// \param before The lines before, or NULL.
/// \param expr The expression.
/// \param limit The expansion line limit (see PP_setExpansionLineLimit()), or 0 for the default.
/// \param value Receives the value.
/// \return the result of PP_evalCondition().
static bool runExprOn(
    PPFixture *f,
    StringBuffer *src,
    const Target *target,
    const char *before,
    const char *expr,
    size_t limit,
    bool *value) {
  StringBuffer_appendSprintf(
      src, "%sXXX %s\n#define ZZZ 1\n  ZZZ after\n", before ? before : "", expr);
  PPFixture_initUnstarted(f);
  if (target)
    PP_setTarget(&f->pp, target);
  PPFixture_startBuffer(f, src->data, src->length, "test.c");
  if (limit)
    PP_setExpansionLineLimit(&f->pp, limit);
  const Token *tok;
  do
    tok = PP_next(&f->pp);
  while (tok->kind != TOK_EOF &&
         !(tok->kind == TOK_IDENT && strcmp(tok->u.ident->data, "XXX") == 0));
  TEST_ASSERT(tok->kind == TOK_IDENT, "XXX is read");
  f->pp.atLineStart_ = true;
  *value = true;
  return PP_evalCondition(&f->pp, value);
}

/// runExprOn() without a target; the other parameters are those of runExprOn().
static bool runExpr(
    PPFixture *f,
    StringBuffer *src,
    const char *before,
    const char *expr,
    size_t limit,
    bool *value) {
  return runExprOn(f, src, NULL, before, expr, limit, value);
}

/// Check that, after PP_evalCondition(), the state of \p f is that of the end of a directive and
/// the rest of the output is that of the lines after the expression.
///
/// \param f The fixture.
/// \return true if it is.
static bool checkAfter(PPFixture *f) {
  const Token *cur = &f->pp.lex_.tok;
  if ((cur->kind != TOK_EOL && cur->kind != TOK_EOF) || f->pp.lexPending_ || f->pp.ctx_ ||
      !f->pp.atLineStart_)
    return false;
  return nextIs(f, TOK_WHITESPACE, NULL) && nextIs(f, TOK_NUMBER, "1") &&
      nextIs(f, TOK_WHITESPACE, NULL) && nextIs(f, TOK_IDENT, "after") &&
      nextIs(f, TOK_EOL, NULL) && nextIs(f, TOK_EOF, NULL);
}

/// Check a case of the evaluator: the branch, the result (false exactly when an error is
/// expected), the diagnostics without ranges, and the state afterwards (see checkAfter()). On
/// failure, print the case and the expected and actual results, and return false.
///
/// \param row The case.
/// \param limit The expansion line limit (see PP_setExpansionLineLimit()), or 0 for the default.
/// \param target The target (see runExprOn()), or NULL.
/// \param config The name of the target or of its absence, for the messages.
/// \return true if it passes.
static bool
checkExprOn(const ExprRow *row, size_t limit, const Target *target, const char *config) {
  PPFixture f;
  StringBuffer src;
  StringBuffer_init(&src);
  bool value;
  bool valid = runExprOn(&f, &src, target, row->before, row->expr, limit, &value);
  StringBuffer diags;
  StringBuffer_init(&diags);
  PPFixture_describeDiags(&f, false, &diags);
  bool after = checkAfter(&f);

  // An error reported for the lines before the expression does not make a true expression
  // invalid.
  bool expectValid = row->branch == T ||
      (row->diags && strstr(row->diags, "error ") != row->diags && !strstr(row->diags, "/ error "));
  ExprBranch branch = valid && value ? T : F;
  bool ok = row->diags && branch == row->branch && valid == expectValid && (valid || !value) &&
      strcmp(diags.data, row->diags) == 0 && after;
  if (!ok) {
    printf(
        "  %s (%s): before '%s' expr '%s'\n    expected: %c valid=%d '%s'\n    actual:   %c "
        "valid=%d '%s'%s\n",
        row->name,
        config,
        row->before ? row->before : "",
        row->expr,
        row->branch == T ? 'T' : 'F',
        expectValid,
        row->diags ? row->diags : "(unknown)",
        branch == T ? 'T' : 'F',
        valid,
        diags.data,
        after ? "" : " (wrong state or output after the expression)");
  }
  StringBuffer_done(&diags);
  StringBuffer_done(&src);
  PPFixture_done(&f);
  return ok;
}

/// checkExprOn() without a target.
///
/// \param row The case.
/// \param limit The expansion line limit (see PP_setExpansionLineLimit()), or 0 for the default.
/// \return true if it passes.
static bool checkExprLimit(const ExprRow *row, size_t limit) {
  return checkExprOn(row, limit, NULL, "no target");
}

/// checkExprLimit() with the default expansion line limit.
///
/// \param row The case.
/// \return true if it passes.
static bool checkExpr(const ExprRow *row) {
  return checkExprLimit(row, 0);
}

/// Check every case of \p rows; fail the test after printing all the failures.
///
/// \param rows The cases.
/// \param count Their number.
static void checkRows(const ExprRow *rows, size_t count) {
  size_t failures = 0;
  for (size_t i = 0; i != count; ++i)
    if (!checkExpr(&rows[i]))
      ++failures;
  if (failures) {
    printf("  %zu of %zu cases failed\n", failures, count);
    TEST_FAIL("unexpected results");
  }
}

// clang-format off
/// Expressions on their own: operators, arithmetic, constants, identifiers and syntax errors.
static const ExprRow s_exprRows[] = {
    {"E1", NULL, "2 + 3 * 4 == 14", T, ""},
    {"E2", NULL, "10 - 4 - 3 == 3", T, ""},
    {"E3", NULL, "1 ? 2 : 0 ? 3 : 4", T, ""},
    {"E4", NULL, "(1 ? 0 : 1) ? 3 : 0", F, ""},
    {"E5", NULL, "-2 * -3 == 6", T, ""},
    {"E6", NULL, "!0 == 1", T, ""},
    {"E7", NULL, "~0 == -1", T, ""},
    {"E8", NULL, "1 << 2 + 1 == 8", T, ""},
    {"E9", NULL, "(7 & 3) == 3", T, ""},
    {"E10", NULL, "7 & 3 == 3", T, ""},
    {"E11", NULL, "(6 ^ 3) == 5", T, ""},
    {"E12", NULL, "(6 | 3) == 7", T, ""},
    {"E13", NULL, "1 < 2 && 2 > 1 && 1 <= 1 && 2 >= 2 && 1 != 2", T, ""},
    {"E14", NULL, "0 || 0", F, ""},
    {"E15", NULL, "1 && 0", F, ""},
    {"E16", NULL, "0 || 2", T, ""},
    {"E17", NULL, "+5 == 5", T, ""},
    {"E18", NULL, "- -5 == 5", T, ""},
    {"E19", NULL, "!!7 == 1", T, ""},
    {"E20", NULL, "17 % 5 == 2", T, ""},
    {"E21", NULL, "17 / 5 == 3", T, ""},
    {"E22", NULL, "-17 / 5 == -3", T, ""},
    {"E23", NULL, "-17 % 5 == -2", T, ""},
    {"E24", NULL, "17 % -5 == 2", T, ""},
    {"E25", NULL, "1 ? 2 : 3 ? 4 : 5", T, ""},
    {"E26", NULL, "0 ? 1 : 0 ? 2 : 3", T, ""},
    {"E27", NULL, "(1, 2)", T, ""},
    {"E28", NULL, "1, 2", F, "error 1:6 expected end of line in preprocessor expression"},
    {"E29", NULL, "1 ? 2, 3 : 4", T, ""},
    {"E30", NULL, "9223372036854775807 + 1", T,
     "warning 1:25 integer overflow in preprocessor expression"},
    {"E31", NULL, "-9223372036854775807 - 1", T, ""},
    {"E32", NULL, "-9223372036854775807 - 2", T,
     "warning 1:26 integer overflow in preprocessor expression"},
    {"E33", NULL, "9223372036854775807 * 2", T,
     "warning 1:25 integer overflow in preprocessor expression"},
    {"E34", NULL, "4611686018427387904 * 2", T,
     "warning 1:25 integer overflow in preprocessor expression"},
    {"E35", NULL, "- (-9223372036854775807 - 1)", T,
     "warning 1:5 integer overflow in preprocessor expression"},
    {"E36", NULL, "(-9223372036854775807 - 1) / -1", T,
     "warning 1:32 integer overflow in preprocessor expression"},
    {"E37", NULL, "(-9223372036854775807 - 1) % -1", F, ""},
    {"E38", NULL, "(-9223372036854775807 - 1) % -1 == 0", T, ""},
    {"E39", NULL, "18446744073709551615u + 1 == 0", T, ""},
    {"E40", NULL, "0u - 1 == 18446744073709551615u", T, ""},
    {"E41", NULL, "1 << 63", T, "warning 1:7 integer overflow in preprocessor expression"},
    {"E42", NULL, "1 << 62", T, ""},
    {"E43", NULL, "3 << 62", T, "warning 1:7 integer overflow in preprocessor expression"},
    {"E44", NULL, "1u << 63", T, ""},
    {"E45", NULL, "1 << 64", F, "warning 1:7 integer overflow in preprocessor expression"},
    {"E46", NULL, "1u << 64", F, "warning 1:8 integer overflow in preprocessor expression"},
    {"E47", NULL, "1 << -1", F, "warning 1:7 integer overflow in preprocessor expression"},
    {"E48", NULL, "-1 << 1", T, ""},
    {"E49", NULL, "-1 >> 1 == -1", T, ""},
    {"E50", NULL, "-8 >> 1 == -4", T, ""},
    {"E51", NULL, "1 >> 64", F, "warning 1:7 integer overflow in preprocessor expression"},
    {"E52", NULL, "0x8000000000000000 >> 63 == 1", T, ""},
    {"E53", NULL, "1 >> -1", F, "warning 1:7 integer overflow in preprocessor expression"},
    {"E54", NULL, "8u >> 65", F, "warning 1:8 integer overflow in preprocessor expression"},
    {"E55", NULL, "-1 < 0u", F,
     "warning 1:8 left side of operator converted from negative value to unsigned: -1 to "
     "18446744073709551615"},
    {"E56", NULL, "0u > -1", F,
     "warning 1:8 right side of operator converted from negative value to unsigned: -1 to "
     "18446744073709551615"},
    {"E57", NULL, "-1 == 18446744073709551615u", T,
     "warning 1:8 left side of operator converted from negative value to unsigned: -1 to "
     "18446744073709551615"},
    {"E58", NULL, "2 - 3u > 0", T, ""},
    {"E59", NULL, "-1 + 0u", T,
     "warning 1:8 left side of operator converted from negative value to unsigned: -1 to "
     "18446744073709551615"},
    {"E60", NULL, "1 ? -1 : 0u", T, ""},
    {"E61", NULL, "(1 ? -1 : 0u) > 0", T, ""},
    {"E62", NULL, "-1 > 0", F, ""},
    {"E63", NULL, "-1 * 1u", T,
     "warning 1:8 left side of operator converted from negative value to unsigned: -1 to "
     "18446744073709551615"},
    {"E64", NULL, "-6 / 2u", T,
     "warning 1:8 left side of operator converted from negative value to unsigned: -6 to "
     "18446744073709551610"},
    {"E65", NULL, "0u - 1 > 0", T, ""},
    {"E66", NULL, "-1 & 0u", F,
     "warning 1:8 left side of operator converted from negative value to unsigned: -1 to "
     "18446744073709551615"},
    {"E67", NULL, "-1 << 0u", T, ""},
    {"E68", NULL, "1 << 1u == 2", T, ""},
    {"E69", NULL, "-1 < 0 && 0u < 1", T, ""},
    {"E70", NULL, "1 / 0", F, "error 1:7 division by zero in preprocessor expression"},
    {"E71", NULL, "1 % 0", F, "error 1:7 remainder by zero in preprocessor expression"},
    {"E72", NULL, "0 && 1 / 0", F, ""},
    {"E73", NULL, "1 || 1 / 0", T, ""},
    {"E74", NULL, "0 ? 1 / 0 : 2", T, ""},
    {"E75", NULL, "1 ? 2 : 1 / 0", T, ""},
    {"E76", NULL, "0 || 1 / 0", F, "error 1:12 division by zero in preprocessor expression"},
    {"E77", NULL, "1 && 1 % 0", F, "error 1:12 remainder by zero in preprocessor expression"},
    {"E78", NULL, "0 && (9223372036854775807 + 1)", F, ""},
    {"E79", NULL, "1 || -1 < 0u", T, ""},
    {"E80", NULL, "0 && 1 << 64", F, ""},
    {"E81", NULL, "0 && (1 / 0 || 1)", F, ""},
    {"E82", NULL, "1 ? 1 : (0 ? 1/0 : 1/0)", T, ""},
    {"E83", NULL, "0 ? 1 : 1 / 0", F, "error 1:15 division by zero in preprocessor expression"},
    {"E84", NULL, "0 && 1 +", F, "error 1:13 expected value in expression"},
    {"E85", NULL, "0 && (", F, "error 1:11 expected value in expression"},
    {"E86", NULL, "0 && 1.5", F, "error 1:10 floating point literal in preprocessor expression"},
    {"E87", NULL, "1 || undefined_fn(1)", F,
     "error 1:10 function-like macro 'undefined_fn' is not defined"},
    {"E88", NULL, "0x10 == 16", T, ""},
    {"E89", NULL, "010 == 8", T, ""},
    {"E90", NULL, "0 == 0", T, ""},
    {"E91", NULL, "10u == 10", T, ""},
    {"E92", NULL, "10U == 10", T, ""},
    {"E93", NULL, "10l == 10", T, ""},
    {"E94", NULL, "10LL == 10", T, ""},
    {"E95", NULL, "10ull == 10", T, ""},
    {"E96", NULL, "10lu == 10", T, ""},
    {"E97", NULL, "0x7fffffffffffffff > 0", T, ""},
    {"E98", NULL, "9223372036854775807 > 0", T, ""},
    {"E99", NULL, "9223372036854775808 > 0", T,
     "warning 1:5 integer literal is too large to be represented in a signed integer type, "
     "interpreting as unsigned"},
    {"E100", NULL, "0x8000000000000000 > 0", T, ""},
    {"E101", NULL, "01000000000000000000000 > 0", T, ""},
    {"E102", NULL, "18446744073709551615 > 0", T,
     "warning 1:5 integer literal is too large to be represented in a signed integer type, "
     "interpreting as unsigned"},
    // As in Clang, the error does not make the expression invalid: the constant is its low 64
    // bits, unsigned.
    {"E103", NULL, "18446744073709551616 == 0", T,
     "error 1:5 integer literal is too large to be represented in any integer type"},
    {"E103b", NULL, "0x10000000000000001 == 1", T,
     "error 1:5 integer literal is too large to be represented in any integer type"},
    {"E104", NULL, "0xFFFFFFFFFFFFFFFF == -1", T,
     "warning 1:24 right side of operator converted from negative value to unsigned: -1 to "
     "18446744073709551615"},
    {"E105", NULL, "1.5", F, "error 1:5 floating point literal in preprocessor expression"},
    {"E106", NULL, "1e5", F, "error 1:5 floating point literal in preprocessor expression"},
    {"E107", NULL, "0x1p3", F, "error 1:5 floating point literal in preprocessor expression"},
    {"E108", NULL, "1.", F, "error 1:5 floating point literal in preprocessor expression"},
    {"E109", NULL, ".5", F, "error 1:5 floating point literal in preprocessor expression"},
    {"E110", NULL, "08", F, "error 1:5 invalid octal constant"},
    {"E111", NULL, "0x", F, "error 1:5 invalid hex constant"},
    {"E112", NULL, "1i", F, "error 1:5 invalid integer constant"},
    {"E113", NULL, "12abc", F, "error 1:5 invalid integer constant"},
    {"E114", NULL, "10lul", F, "error 1:5 invalid integer constant"},
    {"E115", NULL, "'a' == 97", T, ""},
    {"E116", NULL, "'\\0' == 0", T, ""},
    {"E117", NULL, "'\\n' == 10", T, ""},
    {"E118", NULL, "'\\377' < 0", T, ""},
    {"E119", NULL, "'\\377' == -1", T, ""},
    {"E120", NULL, "'\\x41' == 65", T, ""},
    {"E121", NULL, "'ab' == 24930", T, "warning 1:5 multi-character character constant"},
    {"E122", NULL, "'abcd' == 1633837924", T, ""},
    {"E123", NULL, "'abcde' == 1650680933", T,
     "warning 1:5 multi-character character constant / "
     "warning 1:5 character constant too long for its type"},
    {"E124", NULL, "'\\q'", F, "error 1:6 unknown escape sequence '\\q' in character constant"},
    {"E125", NULL, "''", F, "error 1:5 empty character constant"},
    {"E126", NULL, "L'a' == 97", T, ""},
    {"E127", NULL, "'a' + 1 == 'b'", T, ""},
    {"E128", NULL, "undefined", F, ""},
    {"E129", NULL, "undefined == 0", T, ""},
    {"E130", NULL, "true", F, ""},
    {"E131", NULL, "false", F, ""},
    {"E132", NULL, "int", F, ""},
    {"E133", NULL, "undefined(1)", F, "error 1:5 function-like macro 'undefined' is not defined"},
    {"E134", NULL, "undefined (1)", F, "error 1:5 function-like macro 'undefined' is not defined"},
    {"E135", NULL, "undefined + (1)", T, ""},
    {"E136", NULL, "if", F, ""},
    {"E137", NULL, "", F, "error 1:5 expected value in expression"},
    {"E138", NULL, "1 +", F, "error 1:8 expected value in expression"},
    {"E139", NULL, "1 2", F,
     "error 1:7 token is not a valid binary operator in a preprocessor subexpression"},
    {"E140", NULL, "\"str\"", F, "error 1:5 invalid token at start of a preprocessor expression"},
    {"E141", NULL, "(1", F,
     "error 1:7 expected ')' in preprocessor expression / note 1:5 to match this '('"},
    {"E142", NULL, "1)", F, "error 1:6 expected end of line in preprocessor expression"},
    {"E143", NULL, "()", F, "error 1:6 expected value in expression"},
    {"E144", NULL, "1 ? 2", F, "error 1:10 expected ':' / note 1:7 to match this '?'"},
    {"E145", NULL, "1 ? 2 :", F, "error 1:12 expected value in expression"},
    {"E146", NULL, "1 = 1", F,
     "error 1:7 token is not a valid binary operator in a preprocessor subexpression"},
    {"E147", NULL, "* 2", F, "error 1:5 invalid token at start of a preprocessor expression"},
    {"E148", NULL, "1 + * 2", F, "error 1:9 invalid token at start of a preprocessor expression"},
    {"E149", NULL, "1 +)", F, "error 1:8 expected value in expression"},
    {"E150", NULL, "(1 + 2", F,
     "error 1:11 expected ')' in preprocessor expression / note 1:5 to match this '('"},
    {"E151", NULL, "((1)", F,
     "error 1:9 expected ')' in preprocessor expression / note 1:5 to match this '('"},
    {"E152", NULL, "1 ? : 2", F, "error 1:9 invalid token at start of a preprocessor expression"},
    {"E153", NULL, "? 1 : 2", F, "error 1:5 invalid token at start of a preprocessor expression"},
    {"E154", NULL, "1 :", F, "error 1:7 expected end of line in preprocessor expression"},
    {"E155", NULL, "1 2 3", F,
     "error 1:7 token is not a valid binary operator in a preprocessor subexpression"},
    {"E156", NULL, "1 @", F,
     "error 1:7 token is not a valid binary operator in a preprocessor subexpression"},
    {"E157", NULL, "@", F, "error 1:5 invalid token at start of a preprocessor expression"},
    {"E158", NULL, "1 ++ 2", F,
     "error 1:7 token is not a valid binary operator in a preprocessor subexpression"},
    {"E159", NULL, "1 -- 2", F,
     "error 1:7 token is not a valid binary operator in a preprocessor subexpression"},
    {"E160", NULL, "!", F, "error 1:6 expected value in expression"},
    {"E161", NULL, "~", F, "error 1:6 expected value in expression"},
    {"E162", NULL, "1 &&", F, "error 1:9 expected value in expression"},
    {"E163", NULL, "&& 1", F, "error 1:5 invalid token at start of a preprocessor expression"},
    {"E164", NULL, "1 ? 2 : 3 : 4", F,
     "error 1:15 expected end of line in preprocessor expression"},
    {"E165", NULL, "1 ; 2", F,
     "error 1:7 token is not a valid binary operator in a preprocessor subexpression"},
    {"E166", NULL, "{", F, "error 1:5 invalid token at start of a preprocessor expression"},
    {"E167", NULL, "1 == == 2", F,
     "error 1:10 invalid token at start of a preprocessor expression"},
    {"E168", NULL, "1 < < 2", F, "error 1:9 invalid token at start of a preprocessor expression"},
    {"E169", NULL, "1 <<", F, "error 1:9 expected value in expression"},
    {"E170", NULL, "(1))", F, "error 1:8 expected end of line in preprocessor expression"},
    {"E171", NULL, "(9223372036854775807 + 1) == (-9223372036854775807 - 1)", T,
     "warning 1:26 integer overflow in preprocessor expression"},
    {"E172", NULL, "(-9223372036854775807 - 2) == 9223372036854775807", T,
     "warning 1:27 integer overflow in preprocessor expression"},
    {"E173", NULL, "(9223372036854775807 * 2) == -2", T,
     "warning 1:26 integer overflow in preprocessor expression"},
    {"E174", NULL, "(4611686018427387904 * 2) == (-9223372036854775807 - 1)", T,
     "warning 1:26 integer overflow in preprocessor expression"},
    {"E175", NULL, "(- (-9223372036854775807 - 1)) == (-9223372036854775807 - 1)", T,
     "warning 1:6 integer overflow in preprocessor expression"},
    {"E176", NULL, "((-9223372036854775807 - 1) / -1) == (-9223372036854775807 - 1)", T,
     "warning 1:33 integer overflow in preprocessor expression"},
    {"E177", NULL, "(1 << 63) == (-9223372036854775807 - 1)", T,
     "warning 1:8 integer overflow in preprocessor expression"},
    {"E178", NULL, "(3 << 62) == -4611686018427387904", T,
     "warning 1:8 integer overflow in preprocessor expression"},
    {"E179", NULL, "(1 << 64) == 0", T, "warning 1:8 integer overflow in preprocessor expression"},
    {"E180", NULL, "(1u << 64) == 0", T, "warning 1:9 integer overflow in preprocessor expression"},
    {"E181", NULL, "(1 << -1) == 0", T, "warning 1:8 integer overflow in preprocessor expression"},
    {"E182", NULL, "(1 >> 64) == 0", T, "warning 1:8 integer overflow in preprocessor expression"},
    {"E183", NULL, "(-1 >> 64) == -1", T,
     "warning 1:9 integer overflow in preprocessor expression"},
    {"E184", NULL, "(8u >> 65) == 0", T, "warning 1:9 integer overflow in preprocessor expression"},
    {"E185", NULL, "(-8 >> 1) == -4", T, ""},
    {"E186", NULL, "(1 >> -1) == 0", T, "warning 1:8 integer overflow in preprocessor expression"},
    {"E187", NULL, "(0xffffffffffffffffu << 1) == 0xfffffffffffffffeu", T,
     "warning 1:26 integer overflow in preprocessor expression"},
    {"E188", NULL, "(1u << 63 << 1) == 0", T,
     "warning 1:15 integer overflow in preprocessor expression"},
    {"E189", NULL, "(1u << 63) == 0x8000000000000000", T, ""},
    {"E190", NULL, "(-1 << 63) == (-9223372036854775807 - 1)", T, ""},
    {"E191", NULL, "(-2 << 63) == 0", T, "warning 1:9 integer overflow in preprocessor expression"},
    {"E192", NULL, "(-1 << 1) == -2", T, ""},
    {"E193", NULL, "(2 << 62) == (-9223372036854775807 - 1)", T,
     "warning 1:8 integer overflow in preprocessor expression"},
    {"E194", NULL, "(0x4000000000000000u << 1) == 0x8000000000000000u", T, ""},
    {"E195", NULL, "(0x8000000000000000u << 1) == 0", T,
     "warning 1:26 integer overflow in preprocessor expression"},
    {"E196", NULL, "(18446744073709551615u + 1) == 0", T, ""},
    {"E197", NULL, "(0u - 1) == 18446744073709551615u", T, ""},
    {"E198", NULL, "(18446744073709551615u * 2) == 18446744073709551614u", T, ""},
    {"E199", NULL, "(-1 + 0u) == 18446744073709551615u", T,
     "warning 1:9 left side of operator converted from negative value to unsigned: -1 to "
     "18446744073709551615"},
    {"E200", NULL, "(-6 / 2u) == 9223372036854775805", T,
     "warning 1:9 left side of operator converted from negative value to unsigned: -6 to "
     "18446744073709551610"},
    {"E201", NULL, "(-1 & 0u) == 0", T,
     "warning 1:9 left side of operator converted from negative value to unsigned: -1 to "
     "18446744073709551615"},
    {"E202", NULL, "(1 ? -1 : 0u) == 18446744073709551615u", T, ""},
    {"E203", NULL, "1 ? 0 : 1 ? 1 : 1", F, ""},
    {"E204", NULL, "0 ? 1 : 0 ? 2 : 0", F, ""},
    {"E205", NULL, "2 - 1 - 1 == 0", T, ""},
    {"E206", NULL, "8 / 2 / 2 == 2", T, ""},
    {"E207", NULL, "1 << 1 << 1 == 4", T, ""},
    {"E208", NULL, "2 * 3 % 4 == 2", T, ""},
    {"E209", NULL, "1 - 2 + 3 == 2", T, ""},
    {"E210", NULL, "-1 - -1 == 0", T, ""},
    {"E211", NULL, "!1 + 1 == 1", T, ""},
    {"E212", NULL, "~1 + 2 == 0", T, ""},
    {"E213", NULL, "1 + 2 << 3 == 24", T, ""},
    {"E214", NULL, "(1 << 2 < 5) == 1", T, ""},
    {"E215", NULL, "(1 < 2 == 1) == 1", T, ""},
    {"E216", NULL, "1 == 1 & 2", F, ""},
    {"E217", NULL, "(1 & 3 ^ 2) == 3", T, ""},
    {"E218", NULL, "(2 ^ 3 | 4) == 5", T, ""},
    {"E219", NULL, "1 | 0 && 0", F, ""},
    {"E220", NULL, "1 && 0 || 1", T, ""},
    {"E221", NULL, "0 || 1 ? 2 : 0", T, ""},
    {"E222", NULL, "1 ? 0 : 1 || 1", F, ""},
    {"E223", NULL, "2 + 3 * 4 - 5 == 9", T, ""},
    {"E224", NULL, "(2 + 3) * (4 - 5) == -5", T, ""},
    {"E225", NULL, "- 2 * 3 == -6", T, ""},
    {"E226", NULL, "!0 * 2 == 2", T, ""},
    {"E227", NULL, "~0 * 2 == -2", T, ""},
    {"E228", NULL, "1 ? 2 ? 0 : 1 : 1", F, ""},
    {"E229", NULL, "0 && 9223372036854775808", F, ""},
    {"E230", NULL, "0 ? 18446744073709551616 : 1", T, ""},
    {"E231", NULL, "1 || 18446744073709551616", T, ""},
    {"E232", NULL, "0 && 08", F, "error 1:10 invalid octal constant"},
    {"E233", NULL, "0 && 12abc", F, "error 1:10 invalid integer constant"},
    {"E234", NULL, "1 ? 1 : 9223372036854775808", T, ""},
    {"E235", NULL, "0 && 'ab'", F, "warning 1:10 multi-character character constant"},
    {"E236", NULL, "0 && '\\q'", F,
     "error 1:11 unknown escape sequence '\\q' in character constant"},
    {"E237", NULL, "'\\u00e9'", F,
     "error 1:5 character too large for enclosing character literal type"},
    {"E238", NULL, "'\\303\\251' == 50089", T, "warning 1:5 multi-character character constant"},
    {"E239", NULL, "'\\u00e9' == 233", F,
     "error 1:5 character too large for enclosing character literal type"},
    {"E240", NULL, "0b10 == 2", T, "warning 1:5 binary integer literals are a GNU extension"},
    {"E241", NULL, "'\\101' == 65", T, ""},
    {"E242", NULL, "'\\x' == 0", F,
     "error 1:6 \\x used with no following hex digits in character constant"},
    {"E243", NULL, "'\\400'", F,
     "error 1:6 octal escape sequence out of range in character constant"},
    {"E244", NULL, "'\\xfff'", F,
     "error 1:6 hex escape sequence out of range in character constant"},
    {"E245", NULL, "'a' == 'a'", T, ""},
    {"E246", NULL, "'\\'' == 39", T, ""},
    {"E247", NULL, "'\"' == 34", T, ""},
    {"E248", NULL, "'\\\\' == 92", T, ""},
    {"E249", NULL, "'ab' == 'a' * 256 + 'b'", T, "warning 1:5 multi-character character constant"},
    {"E250", NULL, "1 << 2 << 1 == 8", T, ""},
    {"E251", NULL, "0 && 0 || 1", T, ""},
    {"E252", NULL, "(1 ^ 1 | 1) == 1", T, ""},
    {"E253", NULL, "1 || 1 ? 0 : 1", F, ""},
    {"E254", NULL, "-2 + 3 == 1", T, ""},
    {"E255", NULL, "(1 ? -1 : 18446744073709551616) < 0", F, ""},
    {"E256", NULL, "0 && 18446744073709551616abc", F, "error 1:10 invalid integer constant"},
    {"E257", NULL, "__VA_ARGS__", F,
     "warning 1:5 __VA_ARGS__ can only appear in the expansion of a variadic macro"},
    {"E258", NULL, "defined __VA_ARGS__", F,
     "warning 1:13 __VA_ARGS__ can only appear in the expansion of a variadic macro"},
    {"E259", NULL, "defined(__VA_ARGS__) == 0", T,
     "warning 1:13 __VA_ARGS__ can only appear in the expansion of a variadic macro"},
    {"E260", NULL, "1 || (1 && 1 / 0)", T, ""},
    {"E261", NULL, "0 && (0 || 1 / 0)", F, ""},
    {"E262", NULL, "0 && (1 ? 1 / 0 : 2)", F, ""},
    {"E263", NULL, "0 && (1 / 0, 1)", F, ""},
    {"E264", NULL, "0 && -(-9223372036854775807 - 1)", F, ""},
    {"E265", NULL, "1 || (-1 < 0u, 1)", T, ""},
    {"E266", NULL, "'\\377\\377\\377\\377' == -1", T, ""},
    {"E267", NULL, "'\\1234' == 21300", T, "warning 1:5 multi-character character constant"},
    {"E268", NULL, "7 >> 4294967296", F, "warning 1:7 integer overflow in preprocessor expression"},
    {"E269", NULL, "1 >> 0x8000000000000000", F,
     "warning 1:7 integer overflow in preprocessor expression"},
    {"E270", NULL, "0 && (1, 1 / 0)", F, ""},
    // An unevaluated operand ends where its operator is reduced: what follows is evaluated.
    {"E271", NULL, "0 && 1 / 0 || 1 / 0", F,
     "error 1:21 division by zero in preprocessor expression"},
    {"E272", NULL, "0 && 1 || 1 / 0", F, "error 1:17 division by zero in preprocessor expression"},
    {"E273", NULL, "0 && 9223372036854775807 + 1 || 9223372036854775807 * 2", T,
     "warning 1:57 integer overflow in preprocessor expression"},
    // Binary constants, a GNU extension that Clang reports under -pedantic.
    {"E274", NULL, "0b11 == 3 && 0B101u == 5", T,
     "warning 1:5 binary integer literals are a GNU extension"
     " / warning 1:18 binary integer literals are a GNU extension"},
    {"E275", NULL, "0b1000000000000000000000000000000000000000000000000000000000000000 > 0", T,
     "warning 1:5 binary integer literals are a GNU extension"},
    {"E276", NULL, "-1 < 0b0", T, "warning 1:10 binary integer literals are a GNU extension"},
    {"E277", NULL, "0b", F, "error 1:5 invalid binary constant"},
    {"E278", NULL, "0b12", F,
     "warning 1:5 binary integer literals are a GNU extension"
     " / error 1:5 invalid binary constant"},
    {"E279", NULL, "0b1e1", F,
     "warning 1:5 binary integer literals are a GNU extension"
     " / error 1:5 invalid binary constant"},
};

/// Expressions after other lines: macro expansion in the expression and `defined`.
static const ExprRow s_macroRows[] = {
    {"M1", "#define A 1\n", "A", T, ""},
    {"M2", "#define F(x) x\n", "F(3) == 3", T, ""},
    {"M3", "#define E\n", "E", F, "error 2:6 expected value in expression"},
    {"M4", "#define E\n", "E 1", T, ""},
    {"M5", "#define F(x) x\n", "F", F, ""},
    {"M6", "#define F(x) x\n", "F(1", F,
     "error 2:5 unterminated function-like macro invocation / note 1:9 macro 'F' defined here / "
     "error 2:8 expected value in expression"},
    {"M7", "#define F(x) x\n", "F + 1", T, ""},
    {"M8", "#define A 1\n", "defined A", T, ""},
    {"M9", "#define A 1\n", "defined(A)", T, ""},
    {"M10", "#define A 1\n", "defined ( A )", T, ""},
    {"M11", "#define A 1\n", "!defined A", F, ""},
    {"M12", "", "defined A", F, ""},
    {"M13", "", "defined(A) || defined B", F, ""},
    {"M14", "#define F(x) x\n", "defined F", T, ""},
    {"M15", "#define A 1\n", "defined(A) && A == 1", T, ""},
    {"M16", "#define A 0\n", "defined A && A", F, ""},
    {"M17", "", "defined", F, "error 1:12 macro name missing"},
    {"M18", "", "defined(", F, "error 1:13 macro name missing"},
    {"M19", "", "defined(A", F,
     "error 1:14 missing ')' after 'defined' / note 1:12 to match this '('"},
    {"M20", "", "defined 3", F, "error 1:13 macro name must be an identifier"},
    {"M21", "", "defined()", F, "error 1:13 macro name must be an identifier"},
    {"M22", "", "defined(A B)", F,
     "error 1:15 missing ')' after 'defined' / note 1:12 to match this '('"},
    {"M23", "", "defined A B", F,
     "error 1:15 token is not a valid binary operator in a preprocessor subexpression"},
    {"M24", "", "defined defined", F, ""},
    {"M25", "#define D defined(A)\n#define A 1\n", "D", T,
     "warning 3:5 macro expansion producing 'defined' has undefined behavior / "
     "note 1:11 expanded from macro 'D'"},
    {"M26", "#define D defined A\n", "D", F,
     "warning 2:5 macro expansion producing 'defined' has undefined behavior / "
     "note 1:11 expanded from macro 'D'"},
    {"M27", "#define DF(x) defined(x)\n#define A 1\n", "DF(A)", F,
     "error 3:8 macro name must be an identifier / note 2:11 expanded from macro 'A'"},
    {"M28", "#define A B\n#define B 2\n", "A == 2", T, ""},
    {"M29", "#define OP +\n", "1 OP 2 == 3", T, ""},
    {"M30", "#define LP (\n", "LP 1 )", T, ""},
    {"M31", "#define A 1 +\n", "A", F, "error 2:6 expected value in expression"},
    {"M32", "#define A 1 +\n", "A 2", T, ""},
    {"M33", "#define A (1\n", "A", F,
     "error 2:6 expected ')' in preprocessor expression / note 2:5 to match this '(' / "
     "note 1:11 expanded from macro 'A'"},
    {"M34", "#define A 1/0\n", "A", F,
     "error 2:5 division by zero in preprocessor expression / note 1:12 expanded from macro 'A'"},
    {"M35", "#define A 1/0\n", "0 && A", F, ""},
    {"M36", "#define BIG 9223372036854775807\n", "BIG + 1", T,
     "warning 2:9 integer overflow in preprocessor expression"},
    {"M37", "#define F(x) (x)\n", "F(1) + F(2) == 3", T, ""},
    {"M38", "#define F(x, y) x y\n", "F(1, + 2) == 3", T, ""},
    {"M39", "#define F(x) x\n", "F(defined) A", F,
     "warning 2:7 macro expansion producing 'defined' has undefined behavior"},
    {"M40", "#define A 1\n#define ID(x) x\n", "ID(defined A)", F,
     "error 3:16 macro name must be an identifier / note 1:11 expanded from macro 'A'"},
    {"M41", "#define EMPTY\n", "EMPTY 1 EMPTY", T, ""},
    {"M42", "#define X(a) a\n", "X", F, ""},
    {"M44", "#define F(x) x\n", "F(1 /*\n*/ )", T, ""},
    {"M45", "#define D defined\n#define A 1\n", "D A", T,
     "warning 3:5 macro expansion producing 'defined' has undefined behavior / "
     "note 1:11 expanded from macro 'D'"},
    {"M46", "#define D defined\n", "D (A)", F,
     "warning 2:5 macro expansion producing 'defined' has undefined behavior / "
     "note 1:11 expanded from macro 'D'"},
    {"M47", "#define F(a, b) 1\n", "F(1) + 1", F,
     "error 2:8 too few arguments provided to function-like macro invocation / "
     "note 1:9 macro 'F' defined here"},
    {"M48", "#define F(a) 1\n", "F(1, 2) + 1", F,
     "error 2:10 too many arguments provided to function-like macro invocation / "
     "note 1:9 macro 'F' defined here"},
    {"M49", "#define F(a) a\n", "F(1) F(2)", F,
     "error 2:12 token is not a valid binary operator in a preprocessor subexpression"},
    {"M50", "#define ONE 1\n#define F(x) (x + ONE)\n", "F(F(1)) == 3", T, ""},
    {"M51", "#define A defined(B)\n#define B\n", "A && 1", T,
     "warning 3:5 macro expansion producing 'defined' has undefined behavior / "
     "note 1:11 expanded from macro 'A'"},
    {"M52", "#define NOT !\n", "NOT 0", T, ""},
    {"M53", "#define Q ?\n#define C :\n", "1 Q 2 C 0", T, ""},
    {"M54", "#define CAT(a, b) a ## b\n", "CAT(1, 0) == 10", T, ""},
    {"M55", "#define STR(x) #x\n", "STR(a)", F,
     "error 2:5 invalid token at start of a preprocessor expression / "
     "note 1:16 expanded from macro 'STR' / note <scratch space>\"a\" expanded from here"},
    {"M56", "#define X 'ab'\n", "X == 24930", T,
     "warning 2:5 multi-character character constant / note 1:11 expanded from macro 'X'"},
    {"M57", "#define X 08\n", "0 && X", F,
     "error 2:10 invalid octal constant / note 1:11 expanded from macro 'X'"},
    {"M58", "#define Z 0\n", "1 / Z", F, "error 2:7 division by zero in preprocessor expression"},
    {"M59", "#define Z 0\n", "0 && 1 / Z", F, ""},
    {"M60", "#define F(a) 1\n", "F('')", F, "error 2:7 empty character constant"},
    {"M61", "#define F(a) 1\n", "F(\"abc)", F,
     "error 2:12 unterminated string literal / error 2:5 unterminated function-like macro "
     "invocation / note 1:9 macro 'F' defined here / error 2:12 expected value in expression"},
    {"M62", "#define G(a, b) a\n", "G(1, '')", F, "error 2:10 empty character constant"},
    {"M63", "#define D(x) 1\n#define Q(a) D(#a)\n", "Q('')", F,
     "error 3:7 empty character constant"},
    {"M64", "#define F(x) 1\n#define X F('')\n", "X", F, "error 2:13 empty character constant"},
    {"M65", "#define G(a, b) a\n#define Y G(1, '')\n", "Y", F,
     "error 2:16 empty character constant"},
    {"M66", "#define F(x) 1\n#define Y ''\n#define Q(a) F(#a)\n", "Q(Y)", T,
     "error 2:11 empty character constant"},
    {"M67", "#define CAT(a,b) a##b\n", "CAT(1,+) 2", F,
     "error 2:5 pasting formed '1+', an invalid preprocessing token / "
     "note 1:19 expanded from macro 'CAT'"},
    {"M68", "#define A 1\n", "__LINE__ == 2", T, ""},
    {"M69", "#define A 1\n", "defined __LINE__", T, ""},
    {"M70", "#define A 1\n", "__FILE__", F,
     "error 2:5 invalid token at start of a preprocessor expression / "
     "note <scratch space>\"test.c\" expanded from here"},
};
// clang-format on

/// A case of the evaluator on some targets.
typedef struct TargetExprRow {
  /// The names of the targets, separated by single spaces; "none" stands for no call of
  /// PP_setTarget().
  const char *targets;
  /// The case, the same on each of them.
  ExprRow row;
} TargetExprRow;

/// The four targets.
#define ALL_TARGETS "x86_64-linux-gnu aarch64-linux-gnu arm64-apple-macos x86_64-apple-macos"

// clang-format off
/// The prefixed character constants: the type of wchar_t is the target's (signed and 4 bytes
/// without a target; unsigned on Linux AArch64), char16_t and char32_t are unsigned.
static const TargetExprRow s_targetRows[] = {
    {"none " ALL_TARGETS, {"W1", NULL, "L'a' == 97 && u'b' == 98 && U'c' == 99", T, ""}},
    {"none x86_64-linux-gnu arm64-apple-macos x86_64-apple-macos",
     {"W2", NULL, "L'\\xffffffff' < 0", T, ""}},
    {"aarch64-linux-gnu", {"W3", NULL, "L'\\xffffffff' < 0", F, ""}},
    {"aarch64-linux-gnu", {"W4", NULL, "L'\\0' - 1 < 0", F, ""}},
    {"none x86_64-linux-gnu", {"W5", NULL, "L'\\0' - 1 < 0", T, ""}},
    {"none " ALL_TARGETS, {"W6", NULL, "u'\\0' - 1 < 0", F, ""}},
    {"none " ALL_TARGETS, {"W7", NULL, "U'\\0' - 1 < 0", F, ""}},
    {"none " ALL_TARGETS, {"W8", NULL, "U'\\xffffffff' == 0xffffffff", T, ""}},
    {"none " ALL_TARGETS, {"W9", NULL, "u'\\xffff' == 65535 && u'\\xffff' > 0", T, ""}},
    {"none " ALL_TARGETS, {"W10", NULL, "u'ab'", F,
     "error 1:5 Unicode character literals may not contain multiple characters"}},
    {"none " ALL_TARGETS, {"W11", NULL, "L'ab' == 0", F,
     "error 1:5 wide character literals may not contain multiple characters"}},
    {"none " ALL_TARGETS, {"W12", NULL, "u'\\x10000'", F,
     "error 1:7 hex escape sequence out of range in character constant"}},
    {"none " ALL_TARGETS, {"W13", NULL, "u8\"x\"", F,
     "error 1:5 invalid token at start of a preprocessor expression"}},
    {"none " ALL_TARGETS, {"W14", NULL, "0 && u'ab'", F,
     "error 1:10 Unicode character literals may not contain multiple characters"}},
};
// clang-format on

/// Check \p row on a copy of the x86-64 Linux target whose wchar_t is \p wcharType.
///
/// \param row The case.
/// \param wcharType The type of wchar_t.
/// \param config The name of the configuration, for the messages.
/// \return true if it passes.
static bool checkExprWchar(const ExprRow *row, TargetIntType wcharType, const char *config) {
  Target target = *Target_find(StringRef_fromCString("x86_64-linux-gnu"));
  target.wcharType = wcharType;
  return checkExprOn(row, 0, &target, config);
}

/// The prefixed character constants in #if on the targets, and with a 2-byte wchar_t.
static void test_expr_targets(void) {
  size_t failures = 0;
  for (size_t i = 0; i != COUNT_OF(s_targetRows); ++i) {
    const TargetExprRow *t = &s_targetRows[i];
    const char *p = t->targets;
    while (*p) {
      const char *end = strchr(p, ' ');
      if (!end)
        end = p + strlen(p);
      char name[64];
      size_t len = (size_t)(end - p);
      TEST_ASSERT(len < sizeof name, "target name too long");
      memcpy(name, p, len);
      name[len] = '\0';
      const Target *target = NULL;
      if (strcmp(name, "none") != 0) {
        target = Target_find(StringRef_fromCString(name));
        TEST_ASSERT(target != NULL, "the target exists");
      }
      failures += !checkExprOn(&t->row, 0, target, name);
      p = *end ? end + 1 : end;
    }
  }

  // A 2-byte wchar_t, signed and unsigned: the value is sign- or zero-extended from 16 bits.
  static const ExprRow shortRows[] = {
      {"S1", NULL, "L'\\xffff' == -1 && L'\\x7fff' == 32767", T, ""},
      {"S2",
       NULL,
       "L'\\x10000'",
       F,
       "error 1:7 hex escape sequence out of range in character constant"},
      {"S3", NULL, "L'\\0' - 1 < 0", T, ""},
  };
  static const ExprRow ushortRows[] = {
      {"U1", NULL, "L'\\xffff' == 65535 && L'\\0' - 1 > 0", T, ""},
      {"U2",
       NULL,
       "L'\\x10000'",
       F,
       "error 1:7 hex escape sequence out of range in character constant"},
  };
  for (size_t i = 0; i != COUNT_OF(shortRows); ++i)
    failures += !checkExprWchar(&shortRows[i], TARGET_INT_SHORT, "2-byte signed wchar_t");
  for (size_t i = 0; i != COUNT_OF(ushortRows); ++i)
    failures += !checkExprWchar(&ushortRows[i], TARGET_INT_USHORT, "2-byte unsigned wchar_t");
  if (failures) {
    printf("  %zu cases failed\n", failures);
    TEST_FAIL("unexpected results");
  }
}

/// The expressions on their own.
static void test_expr_table(void) {
  checkRows(s_exprRows, COUNT_OF(s_exprRows));
}

/// The expressions with macros.
static void test_expr_macros(void) {
  checkRows(s_macroRows, COUNT_OF(s_macroRows));
}

/// Errors of macro expansion that make the expression invalid although the tokens that remain
/// form a true expression: arguments nested too deeply, whose innermost argument is used as it
/// is, and an expansion that is too large, whose tokens are dropped.
static void test_expr_expansion_errors(void) {
  StringBuffer expr;
  StringBuffer_init(&expr);
  // "XXX " takes columns 1 to 4, so the 1 is at column 4 + 2 * 1025 + 1.
  for (int i = 0; i != 1025; ++i)
    StringBuffer_append(&expr, "F(");
  StringBuffer_pushBack(&expr, '1');
  for (int i = 0; i != 1025; ++i)
    StringBuffer_pushBack(&expr, ')');
  ExprRow deep = {
      "arguments nested too deeply",
      "#define F(x) x\n",
      expr.data,
      F,
      "error 2:2055 macro arguments nested too deeply (the limit is 1024)"};
  TEST_ASSERT(checkExpr(&deep), "arguments nested too deeply");
  StringBuffer_done(&expr);

  // The expansion line "1 + 1" is five bytes.
  ExprRow large = {
      "expansion too large",
      "#define M 1 + 1\n",
      "M 1",
      F,
      "error 2:5 macro expansion is too large"};
  TEST_ASSERT(checkExprLimit(&large, 4), "expansion too large");
  ExprRow fits = {"expansion that fits", "#define M 1 + 1\n", "M", T, ""};
  TEST_ASSERT(checkExprLimit(&fits, 5), "expansion that fits");
}

/// Check that \p expr evaluates as \p valid (and true when valid), with the error
/// "expression nested too deeply" when it is not.
///
/// \param expr The expression.
/// \param valid Whether it must be valid.
static void checkDepth(const char *expr, bool valid) {
  PPFixture f;
  StringBuffer src;
  StringBuffer_init(&src);
  bool value;
  bool result = runExpr(&f, &src, NULL, expr, 0, &value);
  if (result != valid || value != valid ||
      TestSourceMgr_getDiagnosticCount(&f.tsm) != (valid ? 0u : 1u) ||
      (!valid && !TestSourceMgr_hasErrorContaining(&f.tsm, "expression nested too deeply")) ||
      !checkAfter(&f)) {
    TestSourceMgr_dumpDiagnostics(&f.tsm);
    TEST_FAIL(valid ? "the expression should be valid" : "the expression should be too deep");
  }
  StringBuffer_done(&src);
  PPFixture_done(&f);
}

/// Build an expression of \p n repetitions of \p prefix, then \p middle, then \p n repetitions of
/// \p suffix.
///
/// \param out Receives it (initialized and empty).
static void
repeat(StringBuffer *out, size_t n, const char *prefix, const char *middle, const char *suffix) {
  for (size_t i = 0; i != n; ++i)
    StringBuffer_append(out, prefix);
  StringBuffer_append(out, middle);
  for (size_t i = 0; i != n; ++i)
    StringBuffer_append(out, suffix);
}

/// The nesting of an expression is limited; a chain of binary operators is not nesting.
static void test_expr_depth(void) {
  static const size_t depths[] = {300, 200};
  StringBuffer expr;
  StringBuffer_init(&expr);
  for (size_t i = 0; i != COUNT_OF(depths); ++i) {
    size_t n = depths[i];
    bool valid = n < 256;
    StringBuffer_clear(&expr);
    repeat(&expr, n, "(", "1", ")");
    checkDepth(expr.data, valid);
    StringBuffer_clear(&expr);
    repeat(&expr, n, "- ", "-1", "");
    checkDepth(expr.data, valid);
    StringBuffer_clear(&expr);
    repeat(&expr, n, "1 ? 1 : ", "1", "");
    checkDepth(expr.data, valid);
    StringBuffer_clear(&expr);
    repeat(&expr, n, "1 ? ", "1", " : 1");
    checkDepth(expr.data, valid);
  }
  StringBuffer_clear(&expr);
  StringBuffer_append(&expr, "1");
  for (size_t i = 1; i != 20000; ++i)
    StringBuffer_append(&expr, " + 1");
  checkDepth(expr.data, true);
  StringBuffer_done(&expr);
}

/// Check that \p expr reports exactly one diagnostic, the warning \p message, with its default
/// state, and none when \p id is disabled, but still one when any other warning ID is.
///
/// \param before The lines before the expression, or NULL.
/// \param expr The expression.
/// \param id The warning ID.
/// \param message The message.
static void
checkWarningId(const char *before, const char *expr, WarningID id, const char *message) {
  for (unsigned other = WARN_NONE; other != WARN_COUNT; ++other) {
    PPFixture f;
    StringBuffer src;
    StringBuffer_init(&src);
    StringBuffer_appendSprintf(
        &src, "%sXXX %s\n#define ZZZ 1\n  ZZZ after\n", before ? before : "", expr);
    PPFixture_init(&f, src.data);
    SourceMgr_setWarningState(&f.tsm.sm, (WarningID)other, WARN_STATE_DISABLED);
    const Token *tok;
    do
      tok = PP_next(&f.pp);
    while (!(tok->kind == TOK_IDENT && strcmp(tok->u.ident->data, "XXX") == 0));
    f.pp.atLineStart_ = true;
    bool value;
    PP_evalCondition(&f.pp, &value);
    bool silenced = other == id;
    bool reported = TestSourceMgr_hasWarningContaining(&f.tsm, message);
    if (reported == silenced || TestSourceMgr_hasErrors(&f.tsm)) {
      printf("  %s: warning ID %u disabled\n", expr, other);
      TestSourceMgr_dumpDiagnostics(&f.tsm);
      TEST_FAIL("the warning is not silenced by its own ID only");
    }
    StringBuffer_done(&src);
    PPFixture_done(&f);
  }
}

/// Each warning of the evaluator has its own warning ID.
static void test_expr_warning_ids(void) {
  checkWarningId(
      NULL, "9223372036854775807 + 1", WARN_PP_OVERFLOW, "integer overflow in preprocessor");
  checkWarningId(NULL, "-1 < 0u", WARN_PP_SIGN_CONVERSION, "converted from negative value");
  checkWarningId(
      NULL,
      "9223372036854775808 > 0",
      WARN_IMPLICITLY_UNSIGNED_LITERAL,
      "integer literal is too large to be represented in a signed integer type");
  checkWarningId(NULL, "'ab'", WARN_MULTICHAR, "multi-character character constant");
  checkWarningId(NULL, "'abcde'", WARN_MULTICHAR, "character constant too long for its type");
  checkWarningId("#define D defined(A)\n", "D", WARN_EXPANSION_TO_DEFINED, "producing 'defined'");
}

/// Check the diagnostics of \p expr with their ranges.
///
/// \param expr The expression.
/// \param expected The expected description (see PPFixture_describeDiags()).
static void checkRanges(const char *expr, const char *expected) {
  PPFixture f;
  StringBuffer src;
  StringBuffer_init(&src);
  bool value;
  runExpr(&f, &src, NULL, expr, 0, &value);
  StringBuffer diags;
  StringBuffer_init(&diags);
  PPFixture_describeDiags(&f, true, &diags);
  if (strcmp(diags.data, expected) != 0) {
    printf("  %s\n    expected: '%s'\n    actual:   '%s'\n", expr, expected, diags.data);
    TEST_FAIL("unexpected diagnostics");
  }
  StringBuffer_done(&diags);
  StringBuffer_done(&src);
  PPFixture_done(&f);
}

/// A diagnostic highlights the token it is located at; one at the end of the line has no range.
static void test_expr_ranges(void) {
  checkRanges("1 / 0", "error 1:7+1 division by zero in preprocessor expression");
  checkRanges(
      "(1", "error 1:7 expected ')' in preprocessor expression / note 1:5+1 to match this '('");
  checkRanges(
      "1 2", "error 1:7+1 token is not a valid binary operator in a preprocessor subexpression");
  checkRanges(
      "defined(A", "error 1:14 missing ')' after 'defined' / note 1:12+1 to match this '('");
  checkRanges(
      "9223372036854775807 + 1", "warning 1:25+1 integer overflow in preprocessor expression");
  checkRanges(
      "9223372036854775808 > 0",
      "warning 1:5+19 integer literal is too large to be represented in a signed integer type, "
      "interpreting as unsigned");
  checkRanges(
      "-1 << 0 >> 0 < 0u",
      "warning 1:18+1 left side of operator converted from negative value to unsigned: -1 to "
      "18446744073709551615");
  checkRanges("f(1)", "error 1:5+1 function-like macro 'f' is not defined");
  checkRanges("1 + @", "error 1:9+1 invalid token at start of a preprocessor expression");
  // A multi-byte UTF-8 character in the source is one character of more than one byte.
  checkRanges("'\xc3\xa9'", "error 1:5+4 character too large for enclosing character literal type");
  checkRanges(
      "'\xc3\xa9\xc3\xa9' == 0",
      "error 1:5+6 character too large for enclosing character literal type");
}

/// Check that \p expr is invalid with the single error "expression nested too deeply" at column
/// \p column of the expression line.
///
/// \param expr The expression.
/// \param column The column of the token that exceeds the limit.
static void checkTooDeepAt(const char *expr, size_t column) {
  checkDepth(expr, false);
  StringBuffer expected;
  StringBuffer_init(&expected);
  StringBuffer_sprintf(&expected, "error 1:%zu+1 expression nested too deeply", column);
  checkRanges(expr, expected.data);
  StringBuffer_done(&expected);
}

/// 256 levels of nesting are accepted and the 257th is the error, at its token. A level is a
/// parenthesis, a unary operator or an arm of `?:`; the operators of the binary chains between
/// the levels do not count.
static void test_expr_depth_boundary(void) {
  StringBuffer expr;
  StringBuffer_init(&expr);
  // "XXX " takes columns 1 to 4, so the 257th '(' or '!' is at column 4 + 257.
  repeat(&expr, 256, "(", "1", ")");
  checkDepth(expr.data, true);
  StringBuffer_clear(&expr);
  repeat(&expr, 257, "(", "1", ")");
  checkTooDeepAt(expr.data, 261);
  StringBuffer_clear(&expr);
  repeat(&expr, 256, "!", "1", "");
  checkDepth(expr.data, true);
  StringBuffer_clear(&expr);
  repeat(&expr, 257, "!", "1", "");
  checkTooDeepAt(expr.data, 261);

  // Ten binary operators of rising precedence around each of 100 levels of parentheses.
  StringBuffer_clear(&expr);
  repeat(&expr, 100, "1 || 1 && 1 | 1 ^ 1 & 1 == 1 < 1 << 1 + 1 * (", "1", ")");
  checkDepth(expr.data, true);
  StringBuffer_done(&expr);
}

int test_pp_expr_main(void) {
  printf("Running PP expression tests...\n");
  PPFixture_runIsolated(test_expr_table, "#if expressions");
  PPFixture_runIsolated(test_expr_macros, "#if expressions with macros");
  PPFixture_runIsolated(test_expr_targets, "#if expressions: prefixed character constants");
  PPFixture_runIsolated(test_expr_depth, "#if expressions: nesting");
  PPFixture_runIsolated(test_expr_warning_ids, "#if expressions: warning IDs");
  PPFixture_runIsolated(test_expr_ranges, "#if expressions: ranges");
  PPFixture_runIsolated(test_expr_depth_boundary, "#if expressions: the nesting limit");
  PPFixture_runIsolated(test_expr_expansion_errors, "#if expressions: expansion errors");
  TEST_PASS();
  return 0;
}
