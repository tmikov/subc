/// \file test_pp_directives.c
/// Tests for the PP module: the #undef and #error directives, the reserved macro names, and the
/// diagnostics of the other directives.

#include "PPFixture.h"
#include "PPInternal.h"
#include "test_common.h"
#include "xmalloc.h"

#include <string.h>

/// #undef (C11 6.10.3.5).
static void test_undef(void) {
  checkDiagsOutput("#define A 1\n#undef A\nA\n", "", "A $");
  checkDiagsOutput("#define F(x) x\n#undef F\nF(1)\n", "", "F ( 1 ) $");
  checkDiagsOutput("#undef NOPE\nx\n", "", "x $");
  checkDiagsOutput("#undef\nx\n", "error 1:7 macro name missing", "x $");
  checkDiagsOutput("#undef 3\nx\n", "error 1:8 macro name must be an identifier", "x $");
  checkDiagsOutput(
      "#define FOO 1\n#undef FOO extra\nFOO\n",
      "warning 2:12 extra tokens at end of #undef directive",
      "FOO $");
  checkDiagsOutput(
      "#undef __VA_ARGS__\n",
      "warning 1:8 __VA_ARGS__ can only appear in the expansion of a variadic macro",
      "");
  // Defined again with a different body: not a redefinition.
  checkDiagsOutput("#define A 1\n#undef A\n#define A 2\nA\n", "", "2 $");

  // Among the arguments of an invocation of the macro, which finishes with its definition.
  checkDiagsOutput("#define F(x) [x]\nF(1\n#undef F\n) F(2)\n", "", "[ 1 ] F ( 2 ) $");
  checkDiagsOutput(
      "#define F(x) [x]\nF(1\n#undef F\n#define F(x) <x>\n) F(2)\n", "", "[ 1 ] < 2 > $");
  // The record of the old F is not reused: the expansion in progress does not disable the new
  // macro of the same name, or of another name.
  checkDiagsOutput(
      "#define F(x) F(x)\nF(1\n#undef F\n#define F(x) <x>\n) F(2)\n", "", "< 1 > < 2 > $");
  checkDiagsOutput(
      "#define F(x) G(x)\nF(1\n#undef F\n#define G(x) <x>\n) G(2)\n", "", "< 1 > < 2 > $");
}

/// PP_stop() while an expansion of a macro that has been undefined is in progress enables the
/// record of the macro again.
static void test_undef_stop(void) {
  PPFixture f;
  PPFixture_init(&f, "#define F(x) a b c\nmarker\nF(1\n#undef F\n)\n");
  UniqString *nameF = StringTable_getString(&f.idents, StringRef_fromCString("F"));

  const Token *tok;
  do
    tok = PP_next(&f.pp);
  while (tok->kind != TOK_EOF &&
         !(tok->kind == TOK_IDENT && strcmp(tok->u.ident->data, "marker") == 0));
  TEST_ASSERT(tok->kind == TOK_IDENT, "marker is read");
  PPMacro *old = PP_findMacro(&f.pp, nameF);
  TEST_ASSERT(old != NULL, "F is defined");

  do
    tok = PP_next(&f.pp);
  while (tok->kind != TOK_EOF && !(tok->kind == TOK_IDENT && strcmp(tok->u.ident->data, "a") == 0));
  TEST_ASSERT(tok->kind == TOK_IDENT, "the expansion of F is read");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 0, "no diagnostic");
  TEST_ASSERT(PP_findMacro(&f.pp, nameF) == NULL, "F is no longer defined");
  TEST_ASSERT(old->disabled, "the old record is disabled by its expansion");
  TEST_ASSERT(f.pp.ctx_ != NULL, "the expansion is in progress");

  PP_stop(&f.pp);
  TEST_ASSERT(f.pp.ctx_ == NULL, "the context stack is empty");
  TEST_ASSERT(!old->disabled, "the old record is enabled again");

  PP_done(&f.pp);
  StringTable_done(&f.strings);
  StringTable_done(&f.idents);
  BumpAlloc_done(&f.alloc);
  TestSourceMgr_done(&f.tsm);
}

/// #error (C11 6.10.5).
static void test_error(void) {
  // An unmatched quote is a token to the end of the line, without a diagnostic.
  checkDiagsOutput("#error this is \"an error 'x\ny\n", "error 1:2 this is \"an error 'x", "y $");
  checkDiagsOutput("  #  error   spaced   out   /* c */ text  \n", "error 1:6 spaced out text", "");
  checkDiagsOutput("#error a+b  -  c\n", "error 1:2 a+b - c", "");
  checkDiagsOutput("#error\n", "error 1:2 ", "");
  // Macros are not expanded.
  checkDiagsOutput("#define M 5\n#error M is M\n", "error 2:2 M is M", "");
  // A comment that continues on the next line is part of the directive.
  checkDiagsOutput(
      "#error before /* comment\n*/ after\nnext\n", "error 1:2 before after", "next $");
  // Spliced lines.
  checkDiagsOutput("#error a \\\nb\nz\n", "error 1:2 a b", "z $");
  checkDiagsOutput("#error a \\\nb", "error 1:2 a b", "");
  // The lexer reports again after the directive.
  checkDiagsOutput(
      "#error 'x\n'y\n", "error 1:2 'x / error 2:3 unterminated character constant", "'y $");
  checkDiagsOutput("#error abc\r\nx\r\n", "error 1:2 abc", "x $");
  // A NUL character between tokens is white space, with the lexer's warning; one inside a token
  // is written as a space.
  static const char nulBetween[] = "#error a\0b c\n";
  checkDiagsOutputLen(
      nulBetween,
      sizeof(nulBetween) - 1,
      "warning 1:9 null character ignored / error 1:2 a b c",
      "");
  static const char nulInside[] = "#error \"a\0b\" tail\n";
  checkDiagsOutputLen(nulInside, sizeof(nulInside) - 1, "error 1:2 \"a b\" tail", "");
  // An unterminated comment is reported by the lexer.
  checkDiagsOutput(
      "#error x /* never closed",
      "error 1:25 unterminated comment / note 1:10 start of comment / error 1:2 x",
      "");
  // Among the arguments of an invocation.
  checkDiagsOutput(
      "#define F(x) [x]\nF(1\n#error trouble\n) F(2)\n", "error 3:2 trouble", "[ 1 ] [ 2 ] $");
}

/// The lexer reports again after a #error that ends the buffer, and after one among the
/// arguments of an invocation.
static void test_error_quiet_ends(void) {
  PPFixture f;
  PPFixture_init(&f, "#error 'x");
  StringBuffer out;
  StringBuffer_init(&out);
  PPFixture_run(&f, &out);
  TEST_ASSERT(out.length == 0, "no output");
  PP_stop(&f.pp);

  static const char next[] = "'y\n";
  char *data = xmalloc(sizeof(next));
  memcpy(data, next, sizeof(next));
  BufferZ bufZ;
  BufferZ_init(&bufZ, data, data + sizeof(next) - 1, BufferZ_standardMallocDestructor, NULL);
  SourceBuffer *sb = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(
      sb, &bufZ, StringTable_getString(&f.tsm.st, StringRef_fromCString("next.c")), NULL);
  SourceMgr_addBuffer(&f.tsm.sm, sb);
  PP_start(&f.pp, sb);
  PPFixture_run(&f, &out);
  TEST_ASSERT(strcmp(out.data, "'y $") == 0, "the next buffer is preprocessed");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 2, "two diagnostics");
  TEST_ASSERT(TestSourceMgr_hasErrorAt(&f.tsm, 1, 2, "'x"), "the #error is reported");
  TEST_ASSERT(
      TestSourceMgr_hasErrorAt(&f.tsm, 1, 3, "unterminated character constant"),
      "the quote of the next buffer is reported");
  StringBuffer_done(&out);
  PPFixture_done(&f);

  checkDiagsOutput(
      "#define F(x) [x]\nF(1\n#error 'x\n) 'y\n",
      "error 3:2 'x / error 4:5 unterminated character constant",
      "[ 1 ] 'y $");
}

/// The names of the predefined macros (C11 6.10.8.1 to 6.10.8.3).
static const char *const s_predefinedNames[] = {
    "__DATE__",
    "__FILE__",
    "__LINE__",
    "__STDC__",
    "__STDC_HOSTED__",
    "__STDC_VERSION__",
    "__TIME__",
    "__STDC_ISO_10646__",
    "__STDC_MB_MIGHT_NEQ_WC__",
    "__STDC_UTF_16__",
    "__STDC_UTF_32__",
    "__STDC_ANALYZABLE__",
    "__STDC_IEC_559__",
    "__STDC_IEC_559_COMPLEX__",
    "__STDC_LIB_EXT1__",
    "__STDC_NO_ATOMICS__",
    "__STDC_NO_COMPLEX__",
    "__STDC_NO_THREADS__",
    "__STDC_NO_VLA__",
};

/// Preprocess \p src with the state of WARN_BUILTIN_MACRO_REDEFINED set to \p state, and check
/// the output and the diagnostics.
///
/// \param src The source.
/// \param state The warning state.
/// \param output The expected output (see PPFixture_run()).
/// \param errors The expected number of errors.
/// \param warnings The expected number of warnings.
static void checkWithWarningState(
    const char *src,
    WarningState state,
    const char *output,
    unsigned errors,
    unsigned warnings) {
  PPFixture f;
  PPFixture_init(&f, src);
  SourceMgr_setWarningState(&f.tsm.sm, WARN_BUILTIN_MACRO_REDEFINED, state);
  StringBuffer out;
  StringBuffer_init(&out);
  PPFixture_run(&f, &out);
  if (strcmp(out.data, output) != 0 || !TestSourceMgr_hasExactlyNErrors(&f.tsm, errors) ||
      !TestSourceMgr_hasExactlyNWarnings(&f.tsm, warnings)) {
    printf("  source:\n%s\n  output: '%s'\n", src, out.data);
    TestSourceMgr_dumpDiagnostics(&f.tsm);
    TEST_FAIL("unexpected output or diagnostics");
  }
  if (errors)
    TEST_ASSERT(
        TestSourceMgr_hasErrorAt(&f.tsm, 1, 9, "redefining builtin macro"),
        "the warning is reported as an error");
  StringBuffer_done(&out);
  PPFixture_done(&f);
}

/// #define and #undef of the reserved names (C11 6.10.8p2).
static void test_reserved_names(void) {
  checkDiagsOutput(
      "#define defined 1\ndefined\n",
      "error 1:9 'defined' cannot be used as a macro name",
      "defined $");
  checkDiagsOutput("#undef defined\n", "error 1:8 'defined' cannot be used as a macro name", "");
  checkDiagsOutput("#define __LINE__ 3\n__LINE__\n", "warning 1:9 redefining builtin macro", "3 $");
  checkDiagsOutput(
      "#define __STDC__ 2\n#undef __STDC__\n__STDC__\n",
      "warning 1:9 redefining builtin macro / warning 2:8 undefining builtin macro",
      "__STDC__ $");
  checkDiagsOutput("#define __STDC_FOO__ 1\n#undef __LINE\n", "", "");

  StringBuffer src;
  StringBuffer_init(&src);
  for (size_t i = 0; i != sizeof(s_predefinedNames) / sizeof(s_predefinedNames[0]); ++i) {
    StringBuffer_clear(&src);
    StringBuffer_appendSprintf(&src, "#undef %s\n", s_predefinedNames[i]);
    checkDiagsOutput(src.data, "warning 1:8 undefining builtin macro", "");
  }
  StringBuffer_done(&src);

  checkWithWarningState("#define __LINE__ 3\n__LINE__\n", WARN_STATE_DISABLED, "3 $", 0, 0);
  checkWithWarningState("#define __LINE__ 3\n__LINE__\n", WARN_STATE_ERROR, "3 $", 1, 0);
}

/// The diagnostics of #define and of the directives that are not implemented.
static void test_other_directives(void) {
  checkDiagsOutput(
      "#define A+1\nA\n", "warning 1:10 ISO C requires whitespace after the macro name", "+ 1 $");
  checkDiags("#if 1\n", "error 1:2 invalid preprocessing directive");
}

int test_pp_directives_main(void) {
  printf("Running PP directive tests...\n");
  PPFixture_runIsolated(test_undef, "#undef");
  PPFixture_runIsolated(test_undef_stop, "#undef: PP_stop() during an expansion");
  PPFixture_runIsolated(test_error, "#error");
  PPFixture_runIsolated(test_error_quiet_ends, "#error: the lexer reports again");
  PPFixture_runIsolated(test_reserved_names, "reserved names");
  PPFixture_runIsolated(test_other_directives, "other directives");
  TEST_PASS();
  return 0;
}
