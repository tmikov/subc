/// \file test_pp_cond.c
/// Tests for the conditional directives (C11 6.10.1): #if, #ifdef, #ifndef, #elif, #else and
/// #endif, their structure errors, skipped groups, conditionals at the end of a buffer, and
/// character constants in #if with the target's signedness of char.

#include "PPFixture.h"
#include "PPInternal.h"
#include "Target.h"
#include "test_common.h"
#include "xmalloc.h"

#include <string.h>

// clang-format off
/// Whole sources: the six directives, nesting, structure errors, skipped groups.
static const PPRow s_condRows[] = {
    {"S1", "#ifdef A\na\n#endif\nb\n", "", "b $"},
    {"S2", "#define A\n#ifdef A\na\n#else\nx\n#endif\n", "", "a $"},
    {"S3", "#ifndef A\na\n#else\nx\n#endif\n", "", "a $"},
    {"S4", "#define A\n#ifndef A\na\n#else\nx\n#endif\n", "", "x $"},
    {"S5", "#if 1\na\n#if 0\nb\n#else\nc\n#if 1\nd\n#endif\n#endif\ne\n#endif\nf\n", "",
     "a $ c $ d $ e $ f $"},
    {"S6", "#if 0\na\n#elif 1\nb\n#elif 1\nc\n#else\nd\n#endif\n", "", "b $"},
    {"S7", "#if 1\na\n#elif 1/0\nb\n#else\nc\n#endif\n", "", "a $"},
    {"S8", "#if 0\na\n#elif 0\nb\n#else\nd\n#endif\n", "", "d $"},
    {"S9", "#if 0\na\n#elif 0\nb\n#endif\nz\n", "", "z $"},
    {"S10", "#else\nx\n", "error 1:2 #else without #if", "x $"},
    {"S11", "#endif\nx\n", "error 1:2 #endif without #if", "x $"},
    {"S12", "#elif 1\nx\n", "error 1:2 #elif without #if", "x $"},
    {"S13", "#if 1\na\n#else\nb\n#else\nc\n#endif\nd\n", "error 5:2 #else after #else", "a $ d $"},
    {"S14", "#if 0\na\n#else\nb\n#else\nc\n#endif\nd\n", "error 5:2 #else after #else", "b $ d $"},
    {"S15", "#if 0\na\n#else\nb\n#elif 1\nc\n#endif\nd\n",
     "error 5:2 #elif after #else", "b $ d $"},
    {"S16", "#if 1\na\n#else\nb\n#elif 1\nc\n#endif\nd\n",
     "error 5:2 #elif after #else", "a $ d $"},
    {"S17", "#if 1\na\n", "error 1:2 unterminated conditional directive", "a $"},
    {"S18", "#if 1\n#ifdef X\n#else\na\n",
     "error 2:2 unterminated conditional directive / error 1:2 unterminated conditional directive",
     "a $"},
    {"S19", "#if 0\na\n", "error 1:2 unterminated conditional directive", ""},
    {"S20", "#ifdef\na\n#else\nb\n#endif\n", "error 1:7 macro name missing", "b $"},
    {"S21", "#ifdef 3\na\n#else\nb\n#endif\n", "error 1:8 macro name must be an identifier", "b $"},
    {"S22", "#ifndef\na\n#else\nb\n#endif\n", "error 1:8 macro name missing", "b $"},
    {"S23", "#define A\n#ifdef A B\na\n#endif\n",
     "warning 2:10 extra tokens at end of #ifdef directive", "a $"},
    {"S24", "#ifndef A B C\na\n#endif\n", "warning 1:11 extra tokens at end of #ifndef directive",
     "a $"},
    {"S25", "#if 0\na\n#else junk\nb\n#endif junk\nc\n",
     "warning 3:7 extra tokens at end of #else directive / "
     "warning 5:8 extra tokens at end of #endif directive",
     "b $ c $"},
    {"S26", "#if 1 +\na\n#elif 1\nb\n#else\nc\n#endif\n", "error 1:8 expected value in expression",
     "b $"},
    {"S27", "#if 1 +\na\n#else\nc\n#endif\n", "error 1:8 expected value in expression", "c $"},
    {"S28",
     "#if 0\n'unterminated\n\"also\n#bogus\n#define X 1\n#undef Y\n#error no\n#if garbage ( (\n"
     "#elif\n#else\n#endif\n#else\nb\n#endif\nX\n",
     "", "b $ X $"},
    {"S29", "#if 0\n/* #endif\n*/ a\n#endif\nb\n", "", "b $"},
    {"S30", "#if 0\n/* never\n",
     "error 2:9 unterminated comment / note 2:1 start of comment / "
     "error 1:2 unterminated conditional directive",
     ""},
    {"S31", "#define F(x) [x]\nF(1\n#if 0\n2\n#else\n3\n#endif\n)\n", "", "[ 1 3 ] $"},
    {"S32", "#if 1 && \\\n 1\na\n#endif\n", "", "a $"},
    {"S33", "#if 1\n#else\n#if garbage ( (\n#endif\n#endif\nx\n", "", "x $"},
    {"S34", "#if 1\na\n#elif garbage ( (\nb\n#endif\n", "", "a $"},
    {"S35", "#if 0\n#if 1\na\n#else\nb\n#endif\n#else\nc\n#endif\n", "", "c $"},
    {"S36", "#if 0\n#if 1\n#else junk\n#endif junk\n#endif\nx\n", "", "x $"},
    {"S37", "#if 0\n#if 0\n#else\n#else\n#endif\n#elif 1\nb\n#endif\n",
     "error 4:2 #else after #else", "b $"},
    {"S38", "#if 0\n#if 0\n#else\n#elif 1\n#endif\n#endif\nx\n", "error 4:2 #elif after #else",
     "x $"},
    {"S39", "#ifdef defined\na\n#endif\nb\n", "", "b $"},
    {"S40", "#if 1", "error 1:2 unterminated conditional directive", ""},
    {"S41", "#if 1 // comment\na\n#endif /* c */\n", "", "a $"},
    {"S42", "#endif extra\nx\n", "error 1:2 #endif without #if", "x $"},
    {"S43", "#if 1\n#endif\n#endif\nx\n", "error 3:2 #endif without #if", "x $"},
    {"S44", "  #  if 1\n a\n # endif\n", "", "a $"},
    {"S45", "#if 0\n#include <x>\n#pragma foo\n#endif\na\n", "", "a $"},
    {"S46", "#if 1\n#bogus\n#endif\na\n", "error 2:2 invalid preprocessing directive", "a $"},
    {"S47", "#if 0\n#else\na\n#endif\n", "", "a $"},
    {"S48", "#if 0\n#elif\n#endif\nx\n", "error 2:6 expected value in expression", "x $"},
    {"S49", "#if 1\n#elif\n#endif\nx\n", "", "x $"},
    {"S50", "#if 0\n#elif 1 +\na\n#else\nb\n#endif\n", "error 2:10 expected value in expression",
     "b $"},
    {"S51", "#ifdef A\n#elif 1\nb\n#endif\n", "", "b $"},
    {"S52", "#if 0\n#ifdef\n#endif\n#endif\nx\n", "", "x $"},
    {"S53", "#if 1\n#if 1\n#if 1\na\n#endif\n#endif\n#endif\n#endif\nb\n",
     "error 8:2 #endif without #if", "a $ b $"},
    {"S54", "#if 0\n#\n# 33\n#line 5\n#endif\n__X__\n", "", "__X__ $"},
};

/// Conditionals among the arguments of a function-like macro invocation, with an expression
/// that is evaluated there.
static const PPRow s_argRows[] = {
    {"if 1", "#define F(x) [x]\nF(1\n#if 1\n2\n#endif\n)\n", "", "[ 1 2 ] $"},
    {"if defined", "#define F(x) [x]\nF(1\n#if defined F\n2\n#else\n3\n#endif\n)\n", "",
     "[ 1 2 ] $"},
    {"if macro", "#define F(x) [x]\n#define ONE 1\nF(1\n#if ONE\n2\n#endif\n)\n", "",
     "[ 1 2 ] $"},
    {"if function-like macro",
     "#define F(x) [x]\n#define G(x) x\nF(1\n#if G(0)\n2\n#else\n3\n#endif\n)\n", "",
     "[ 1 3 ] $"},
    // The macro whose arguments are being collected is not disabled yet.
    {"if the same macro", "#define F(x) x\nF(1\n#if F(0)\n2\n#else\n3\n#endif\n)\n", "", "1 3 $"},
    // The invocation starts in the expansion of another macro, which has ended by then.
    {"invocation from an expansion", "#define F(x) [x]\n#define H F(1\nH\n#if 1\n2\n#endif\n)\n",
     "", "[ 1 2 ] $"},
    {"elif evaluated", "#define F(x) [x]\nF(1\n#if 0\n2\n#elif 1 + 1\n3\n#endif\n)\n", "",
     "[ 1 3 ] $"},
    // An error in the expression does not disturb the invocation.
    {"error in the expression", "#define F(x) [x]\nF(1\n#if 1 +\n2\n#else\n3\n#endif\n)\n",
     "error 3:8 expected value in expression", "[ 1 3 ] $"},
    // A conditional left open there is reported at the end of the buffer, before the
    // unterminated invocation.
    {"unterminated", "#define F(x) [x]\nF(1\n#if 1\n",
     "error 3:2 unterminated conditional directive / "
     "error 2:1 unterminated function-like macro invocation / note 1:9 macro 'F' defined here",
     ""},
};

/// Details of the directives that the whole sources above do not show.
static const PPRow s_detailRows[] = {
    // The tokens of an #elif that is not evaluated are not checked, also by the lexer.
    {"elif not checked", "#if 1\na\n#elif 'x\n#endif\n", "", "a $"},
    // The expression of an #elif reached at the end of a skipped group is read with the
    // lexer's diagnostics.
    {"elif lexed", "#if 0\n#elif 'a\nx\n#else\ny\n#endif\n",
     "error 2:9 unterminated character constant", "y $"},
    // #else and #endif of a conditional that is not nested in a skipped group warn about extra
    // tokens also when the group that follows is skipped.
    {"else extra after a taken group", "#if 1\na\n#else junk\nb\n#endif\n",
     "warning 3:7 extra tokens at end of #else directive", "a $"},
    {"else extra after elif", "#if 1\na\n#elif 1\n#else junk\nb\n#endif\n",
     "warning 4:7 extra tokens at end of #else directive", "a $"},
    {"else after else extra", "#if 0\n#else\na\n#else junk\nb\n#endif\n",
     "error 4:2 #else after #else / warning 4:7 extra tokens at end of #else directive", "a $"},
    {"elif after else in a skipped group", "#if 1\n#else\n#elif 'x\n#endif\nz\n",
     "error 3:2 #elif after #else", "z $"},
    {"ifdef defined macro", "#define F(x) x\n#ifdef F\na\n#endif\n", "", "a $"},
    {"ifdef extra in a skipped group", "#if 0\n#ifdef A B\n#endif\n#endif\nx\n", "", "x $"},
    {"ifdef bad token", "#ifdef 'x\na\n#endif\nb\n",
     "error 1:10 unterminated character constant / error 1:8 macro name must be an identifier",
     "b $"},
    {"ifndef undefined later", "#ifndef A\n#define A\na\n#endif\n#ifndef A\nb\n#endif\n", "",
     "a $"},
    {"directive in a comment", "#if 0\n\"#endif\"\n/*\n#endif\n*/\n#endif\nx\n", "", "x $"},
    {"spliced directive name", "#if 0\n#en\\\ndif\nx\n", "", "x $"},
    // The rest of the line of an #else or #endif reports the same whether the directive is met
    // while skipping or in a processed group, unless its conditional is nested in a skipped
    // group.
    {"endif loud after skipping", "#if 0\n#endif 'x\na\n",
     "error 2:10 unterminated character constant / "
     "warning 2:8 extra tokens at end of #endif directive",
     "a $"},
    {"endif loud when processed", "#if 1\n#endif 'x\na\n",
     "error 2:10 unterminated character constant / "
     "warning 2:8 extra tokens at end of #endif directive",
     "a $"},
    {"else loud after skipping", "#if 0\n#else 'x\na\n#endif\n",
     "error 2:9 unterminated character constant / "
     "warning 2:7 extra tokens at end of #else directive",
     "a $"},
    {"else loud when processed", "#if 1\n#else 'x\na\n#endif\n",
     "error 2:9 unterminated character constant / "
     "warning 2:7 extra tokens at end of #else directive",
     ""},
    {"else loud, skipping continues", "#if 1\n#elif 1\n#else 'x\n'y\n#endif\na\n",
     "error 3:9 unterminated character constant / "
     "warning 3:7 extra tokens at end of #else directive",
     "a $"},
    {"nested endif silent", "#if 0\n#if 0\n#endif 'x\n#endif\na\n", "", "a $"},
    // CR LF line ends.
    {"CR LF", "#if 0\r\n'a\r\n#else\r\nb\r\n#endif\r\nc\r\n", "", "b $ c $"},
    // No new-line at the end of the buffer.
    {"skipped, endif last", "#if 0\na\n#endif", "", ""},
    {"else group last", "#if 0\na\n#else\nb", "error 1:2 unterminated conditional directive", "b"},
    // An #endif at the start of a physical line inside a spliced string literal.
    {"directive in a spliced string", "#if 0\n\"a\\\n#endif\"\n#endif\nb\n", "", "b $"},
    {"three deep, skipped", "#if 0\n#if 1\n#if 1\na\n#endif\n#endif\n#else\nb\n#endif\n", "",
     "b $"},
    // __VA_ARGS__ outside the replacement list of a variadic macro.
    {"ifdef __VA_ARGS__", "#ifdef __VA_ARGS__\na\n#else\nb\n#endif\n",
     "warning 1:8 __VA_ARGS__ can only appear in the expansion of a variadic macro", "b $"},
    {"ifdef __VA_ARGS__ defined",
     "#define __VA_ARGS__ 1\n#ifdef __VA_ARGS__\na\n#else\nb\n#endif\n",
     "warning 1:9 __VA_ARGS__ can only appear in the expansion of a variadic macro / "
     "warning 2:8 __VA_ARGS__ can only appear in the expansion of a variadic macro",
     "a $"},
    {"ifndef __VA_ARGS__", "#ifndef __VA_ARGS__\na\n#else\nb\n#endif\n",
     "warning 1:9 __VA_ARGS__ can only appear in the expansion of a variadic macro", "a $"},
    {"defined __VA_ARGS__", "#if defined __VA_ARGS__\na\n#else\nb\n#endif\n",
     "warning 1:13 __VA_ARGS__ can only appear in the expansion of a variadic macro", "b $"},
    {"defined(__VA_ARGS__)", "#if defined(__VA_ARGS__)\na\n#else\nb\n#endif\n",
     "warning 1:13 __VA_ARGS__ can only appear in the expansion of a variadic macro", "b $"},
    {"if __VA_ARGS__", "#if __VA_ARGS__\na\n#else\nb\n#endif\n",
     "warning 1:5 __VA_ARGS__ can only appear in the expansion of a variadic macro", "b $"},
    {"__VA_ARGS__ skipped",
     "#if 0\n#ifdef __VA_ARGS__\n#endif\n#ifndef __VA_ARGS__\n#endif\n"
     "#if defined(__VA_ARGS__) || __VA_ARGS__\n#endif\n__VA_ARGS__\n#endif\n"
     "#if 1\n#elif __VA_ARGS__\n#endif\nx\n",
     "", "x $"},
};

/// A sample of the evaluator's cases through #if: the expression, the lines before it, the
/// branch ("T $" or "F $") and the diagnostics.
static const PPRow s_exprRows[] = {
    {"E1", "#if 2 + 3 * 4 == 14\nT\n#else\nF\n#endif\n", "", "T $"},
    {"E27", "#if (1, 2)\nT\n#else\nF\n#endif\n", "", "T $"},
    {"E30", "#if 9223372036854775807 + 1\nT\n#else\nF\n#endif\n",
     "warning 1:25 integer overflow in preprocessor expression", "T $"},
    {"E70", "#if 1 / 0\nT\n#else\nF\n#endif\n",
     "error 1:7 division by zero in preprocessor expression", "F $"},
    {"E72", "#if 0 && 1 / 0\nT\n#else\nF\n#endif\n", "", "F $"},
    {"E73", "#if 1 || 1 / 0\nT\n#else\nF\n#endif\n", "", "T $"},
    {"M1", "#define A 1\n#if A\nT\n#else\nF\n#endif\n", "", "T $"},
    {"M6", "#define F(x) x\n#if F(1\nT\n#else\nF\n#endif\n",
     "error 2:5 unterminated function-like macro invocation / note 1:9 macro 'F' defined here / "
     "error 2:8 expected value in expression",
     "F $"},
    {"M17", "#if defined\nT\n#else\nF\n#endif\n", "error 1:12 macro name missing", "F $"},
    {"M25", "#define D defined(A)\n#define A 1\n#if D\nT\n#else\nF\n#endif\n",
     "warning 3:5 macro expansion producing 'defined' has undefined behavior / "
     "note 1:11 expanded from macro 'D'",
     "T $"},
    {"M33", "#define A (1\n#if A\nT\n#else\nF\n#endif\n",
     "error 2:6 expected ')' in preprocessor expression / note 2:5 to match this '(' / "
     "note 1:11 expanded from macro 'A'",
     "F $"},
    {"M34", "#define A 1/0\n#if A\nT\n#else\nF\n#endif\n",
     "error 2:5 division by zero in preprocessor expression / note 1:12 expanded from macro 'A'",
     "F $"},
};
// clang-format on

/// Whole sources.
static void test_cond_table(void) {
  checkPPRows(s_condRows, COUNT_OF(s_condRows));
}

/// Conditionals among the arguments of an invocation.
static void test_cond_in_args(void) {
  checkPPRows(s_argRows, COUNT_OF(s_argRows));
}

/// Details of the directives.
static void test_cond_details(void) {
  checkPPRows(s_detailRows, COUNT_OF(s_detailRows));
}

/// The evaluator through #if.
static void test_cond_expr(void) {
  checkPPRows(s_exprRows, COUNT_OF(s_exprRows));
}

/// The location of a few diagnostics, with their ranges: each is at the offending token.
static void test_cond_ranges(void) {
  checkDiags("#else\n", "error 1:2 #else without #if");
  checkDiags("#if 1\n", "error 1:2 unterminated conditional directive");
  checkDiags("#ifdef 3\n#endif\n", "error 1:8 macro name must be an identifier");
  checkDiags("#ifdef A B\n#endif\n", "warning 1:10 extra tokens at end of #ifdef directive");
  checkDiags(
      "#if 0\n#elif 1 / 0\n#endif\n", "error 2:9+1 division by zero in preprocessor expression");
}

/// The warnings about extra tokens have the ID WARN_EXTRA_TOKENS.
static void test_cond_warning_id(void) {
  PPFixture f;
  PPFixture_init(&f, "#ifdef A B\n#else x\na\n#endif y\n");
  SourceMgr_setWarningState(&f.tsm.sm, WARN_EXTRA_TOKENS, WARN_STATE_DISABLED);
  StringBuffer out;
  StringBuffer_init(&out);
  PPFixture_run(&f, &out);
  TEST_ASSERT(strcmp(out.data, "a $") == 0, "the #else group");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 0, "no diagnostic");
  StringBuffer_done(&out);
  PPFixture_done(&f);
}

/// Stop the buffer of \p f and start a new one, named "next.c", with the text \p text.
///
/// \param f The fixture.
/// \param text The NUL-terminated text of the new buffer.
static void startNext(PPFixture *f, const char *text) {
  PP_stop(&f->pp);
  size_t len = strlen(text);
  char *data = xmalloc(len + 1);
  memcpy(data, text, len + 1);
  BufferZ bufZ;
  BufferZ_init(&bufZ, data, data + len, BufferZ_standardMallocDestructor, NULL);
  SourceBuffer *sb = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(
      sb, &bufZ, StringTable_getString(&f->tsm.st, StringRef_fromCString("next.c")), NULL);
  SourceMgr_addBuffer(&f->tsm.sm, sb);
  PP_start(&f->pp, sb);
}

/// The lexer reports malformed literals again after a skipped group: one closed by #endif, and
/// one that runs to the end of the buffer.
static void test_skip_restores_lexer(void) {
  TEST_ASSERT(
      checkSource(
          "closed", "#if 0\n'a\n#endif\n'b\n", "error 4:3 unterminated character constant", "'b $"),
      "after #endif");
  TEST_ASSERT(
      checkSource(
          "elif false",
          "#if 0\n'a\n#elif 0\n'b\n#else\n'c\n#endif\n",
          "error 6:3 unterminated character constant",
          "'c $"),
      "after #else");

  PPFixture f;
  PPFixture_init(&f, "#if 0\n'a\n");
  StringBuffer out;
  StringBuffer_init(&out);
  PPFixture_run(&f, &out);
  TEST_ASSERT(out.length == 0, "no output");
  startNext(&f, "'y\n");
  PPFixture_run(&f, &out);
  TEST_ASSERT(strcmp(out.data, "'y $") == 0, "the next buffer is preprocessed");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 2, "two diagnostics");
  TEST_ASSERT(
      TestSourceMgr_hasErrorAt(&f.tsm, 1, 2, "unterminated conditional directive"),
      "the open conditional is reported");
  TEST_ASSERT(
      TestSourceMgr_hasErrorAt(&f.tsm, 1, 3, "unterminated character constant"),
      "the quote of the next buffer is reported");
  StringBuffer_done(&out);
  PPFixture_done(&f);
}

/// The open conditionals are reported once at the end of a buffer; PP_stop() discards them
/// without reporting, and the next buffer starts with none open.
static void test_unterminated_once(void) {
  PPFixture f;
  PPFixture_init(&f, "#if 1\n#if 0\n");
  StringBuffer out;
  StringBuffer_init(&out);
  PPFixture_run(&f, &out);
  for (int i = 0; i != 3; ++i)
    TEST_ASSERT(PP_next(&f.pp)->kind == TOK_EOF, "EOF again");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 2, "reported once");
  TEST_ASSERT(f.pp.conds_.size == 0, "nothing is left open");
  PPFixture_done(&f);

  PPFixture_init(&f, "#if 1\na\n#ifdef A\n#else\nb\n");
  const Token *tok;
  do
    tok = PP_next(&f.pp);
  while (!(tok->kind == TOK_IDENT && strcmp(tok->u.ident->data, "b") == 0));
  TEST_ASSERT(f.pp.conds_.size == 2, "two open conditionals");
  startNext(&f, "#endif\nc\n");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 0, "PP_stop() reports nothing");
  TEST_ASSERT(f.pp.conds_.size == 0, "PP_stop() discards them");
  StringBuffer_clear(&out);
  PPFixture_run(&f, &out);
  TEST_ASSERT(strcmp(out.data, "c $") == 0, "the next buffer is preprocessed");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 1, "one diagnostic");
  TEST_ASSERT(
      TestSourceMgr_hasErrorAt(&f.tsm, 1, 2, "#endif without #if"),
      "the next buffer starts with no open conditional");
  StringBuffer_done(&out);
  PPFixture_done(&f);
}

/// Append \p count copies of \p line to \p src.
///
/// \param src The source being built.
/// \param line The NUL-terminated text to append.
/// \param count The number of copies.
static void repeat(StringBuffer *src, const char *line, size_t count) {
  for (size_t i = 0; i != count; ++i)
    StringBuffer_append(src, line);
}

/// 10,000 nested conditionals, processed and skipped.
static void test_cond_deep(void) {
  enum { DEPTH = 10000 };
  StringBuffer src;
  StringBuffer_init(&src);
  repeat(&src, "#if 1\n", DEPTH);
  StringBuffer_append(&src, "a\n");
  repeat(&src, "#endif\n", DEPTH);
  TEST_ASSERT(checkSource("deep", src.data, "", "a $"), "processed");

  StringBuffer_clear(&src);
  StringBuffer_append(&src, "#if 0\n");
  repeat(&src, "#if 1\n", DEPTH);
  StringBuffer_append(&src, "a\n");
  repeat(&src, "#endif\n", DEPTH);
  StringBuffer_append(&src, "#else\nb\n#endif\n");
  TEST_ASSERT(checkSource("deep skipped", src.data, "", "b $"), "skipped");
  StringBuffer_done(&src);
}

/// A character constant in #if, whose value depends on the signedness of plain char.
typedef struct CharRow {
  /// The name of the case, for the messages.
  const char *name;
  /// The NUL-terminated source.
  const char *src;
  /// The expected diagnostics, described as PPFixture_describeDiags() does without ranges; the
  /// same for both signednesses.
  const char *diags;
  /// The expected output (see PPFixture_run()) when char is signed.
  const char *signedOutput;
  /// The expected output when char is unsigned.
  const char *unsignedOutput;
} CharRow;

// clang-format off
/// Character constants in #if with a signed and an unsigned char. With an unsigned char, a
/// character constant is an unsigned operand, and a multi-character one keeps its 32-bit value
/// (of a constant too long, the last four characters), as in Clang.
static const CharRow s_charRows[] = {
    {"C1", "#if '\\xff' < 0\nneg\n#else\nnonneg\n#endif\n", "", "neg $", "nonneg $"},
    {"C2", "#if 'a' - 'b' < 0\nneg\n#else\nnonneg\n#endif\n", "", "neg $", "nonneg $"},
    {"C3", "#if '\\377' == 255\nT\n#else\nF\n#endif\n", "", "F $", "T $"},
    {"C4", "#if 'a' == 97\nT\n#else\nF\n#endif\n", "", "T $", "T $"},
    {"C5", "#if -'a' < 0\nneg\n#else\nnonneg\n#endif\n", "", "neg $", "nonneg $"},
    {"C6", "#if 'ab' > 0\nT\n#else\nF\n#endif\n", "warning 1:5 multi-character character constant",
     "T $", "T $"},
    {"C7", "#if -'ab' < 0\nneg\n#else\nnonneg\n#endif\n",
     "warning 1:6 multi-character character constant", "neg $", "nonneg $"},
    {"C8", "#if '\\xff\\xff\\xff\\xff' < 0\nneg\n#else\nnonneg\n#endif\n", "", "neg $",
     "nonneg $"},
    {"C9", "#if '\\xff\\xff\\xff\\xff' == 4294967295\nT\n#else\nF\n#endif\n", "", "F $", "T $"},
    {"C10", "#if 0\n#elif '\\xff' < 0\nneg\n#else\nnonneg\n#endif\n", "", "neg $", "nonneg $"},
    {"C11", "#if '\\0' - 1 > 0\nT\n#else\nF\n#endif\n", "", "F $", "T $"},
    {"C12", "#if '\\x80' == 128\nT\n#else\nF\n#endif\n", "", "F $", "T $"},
    {"C13", "#if 'abcde' == 0x62636465\nT\n#else\nF\n#endif\n",
     "warning 1:5 multi-character character constant / "
     "warning 1:5 character constant too long for its type", "T $", "T $"},
};
// clang-format on

/// Check \p row on a preprocessor given \p target with PP_setTarget() before its buffer, or not
/// given one at all.
///
/// \param row The case.
/// \param setTarget Whether PP_setTarget() is called.
/// \param target The target passed to it, or NULL.
/// \param config The name of the configuration, for the messages.
/// \return true if the output and the diagnostics are the expected ones.
static bool
checkCharRow(const CharRow *row, bool setTarget, const Target *target, const char *config) {
  PPFixture f;
  PPFixture_initUnstarted(&f);
  if (setTarget)
    PP_setTarget(&f.pp, target);
  PPFixture_startBuffer(&f, row->src, strlen(row->src), "test.c");
  StringBuffer out, diags;
  StringBuffer_init(&out);
  StringBuffer_init(&diags);
  PPFixture_run(&f, &out);
  PPFixture_describeDiags(&f, false, &diags);
  const char *output = target && !target->charSigned ? row->unsignedOutput : row->signedOutput;
  bool ok = strcmp(out.data, output) == 0 && strcmp(diags.data, row->diags) == 0;
  if (!ok) {
    printf(
        "  %s (%s): source:\n%s\n  expected output: '%s'\n  actual:          '%s'\n"
        "  expected diagnostics: '%s'\n  actual:               '%s'\n",
        row->name,
        config,
        row->src,
        output,
        out.data,
        row->diags,
        diags.data);
  }
  StringBuffer_done(&diags);
  StringBuffer_done(&out);
  PPFixture_done(&f);
  return ok;
}

/// Character constants in #if follow the signedness of plain char of the target: signed without
/// a target, with NULL and on x86-64, unsigned on AArch64.
static void test_cond_char_target(void) {
  const Target *x86 = Target_find(StringRef_fromCString("x86_64-linux-gnu"));
  const Target *arm = Target_find(StringRef_fromCString("aarch64-linux-gnu"));
  TEST_ASSERT(x86 && x86->charSigned, "x86-64 has a signed char");
  TEST_ASSERT(arm && !arm->charSigned, "AArch64 has an unsigned char");
  size_t failures = 0;
  for (size_t i = 0; i != COUNT_OF(s_charRows); ++i) {
    const CharRow *row = &s_charRows[i];
    failures += !checkCharRow(row, false, NULL, "no target");
    failures += !checkCharRow(row, true, NULL, "NULL target");
    failures += !checkCharRow(row, true, x86, "x86_64-linux-gnu");
    failures += !checkCharRow(row, true, arm, "aarch64-linux-gnu");
  }
  if (failures) {
    printf("  %zu cases failed\n", failures);
    TEST_FAIL("unexpected results");
  }
}

/// A NUL character in a skipped group is reported by the lexer, a malformed literal is not.
static void test_skip_nul(void) {
  static const char src[] = "#if 0\na\0b 'c\n#endif\nx\n";
  TEST_ASSERT(
      checkSourceLen("nul", src, sizeof(src) - 1, "warning 2:2 null character ignored", "x $"),
      "the NUL is reported");
}

int test_pp_cond_main(void) {
  printf("Running PP conditional directive tests...\n");
  PPFixture_runIsolated(test_cond_table, "conditionals: whole sources");
  PPFixture_runIsolated(test_cond_in_args, "conditionals among macro arguments");
  PPFixture_runIsolated(test_cond_details, "conditionals: details");
  PPFixture_runIsolated(test_cond_expr, "conditionals: expressions");
  PPFixture_runIsolated(test_cond_char_target, "conditionals: character constants and the target");
  PPFixture_runIsolated(test_cond_ranges, "conditionals: ranges");
  PPFixture_runIsolated(test_cond_warning_id, "conditionals: warning ID");
  PPFixture_runIsolated(test_skip_restores_lexer, "skipped groups restore the lexer");
  PPFixture_runIsolated(test_unterminated_once, "unterminated conditionals: reported once");
  PPFixture_runIsolated(test_cond_deep, "conditionals: deep nesting");
  PPFixture_runIsolated(test_skip_nul, "skipped groups: NUL character");
  TEST_PASS();
  return 0;
}
