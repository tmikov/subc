/// \file test_pp_line.c
/// Tests for the PP module: macro expansion in the operands of #line and of GNU line markers
/// (C11 6.10.4p5), with the diagnostics, their notes and ranges, and the state of the lexer
/// after an error.
///
/// Every test function runs in a forked child (see PPFixture_runIsolated()).

#include "PPFixture.h"
#include "PPInternal.h"
#include "test_common.h"

#include <string.h>

// clang-format off
/// #line and line markers whose operands come from macros, with the output and the diagnostics.
static const PPRow s_rows[] = {
    {"L1", "#define N 100\n#line N\n__LINE__\n", "", "100 $"},
    {"L2", "#define NAME \"foo.c\"\n#line 200 NAME\n__LINE__ __FILE__\n", "",
     "200 \"foo.c\" $"},
    {"L3", "#define BOTH 300 \"bar.c\"\n#line BOTH\n__LINE__ __FILE__\n", "", "300 \"bar.c\" $"},
    {"L4", "#define F(x) x\n#line F(9) F(\"r.c\")\n__LINE__ __FILE__\n", "", "9 \"r.c\" $"},
    {"L5", "#define STR(x) #x\n#line 8 STR(q.c)\n__LINE__ __FILE__\n", "", "8 \"q.c\" $"},
    {"L6", "a\n#line __LINE__\n__LINE__\n", "", "a $ 2 $"},
    {"L7", "#line 1 \"z\\\\y.c\"\n#line 10 __FILE__\n__LINE__ __FILE__\n", "",
     "10 \"z\\\\y.c\" $"},
    {"L8", "#define BAD x\n#line BAD\n__LINE__\n",
     "error 2:7 invalid line directive: expected integer / "
     "note 1:13 expanded from macro 'BAD'",
     "3 $"},
    {"L9", "#define BAD x\n#line 5 BAD\n__LINE__\n",
     "error 2:9 invalid filename in line directive / note 1:13 expanded from macro 'BAD'",
     "3 $"},
    {"L10", "#define TWO 5 \"a\" junk\n#line TWO\n__LINE__ __FILE__\n",
     "warning 2:7 extra tokens at end of #line directive / "
     "note 1:19 expanded from macro 'TWO'",
     "5 \"a\" $"},
    {"L11", "#define NEG -1\n#line NEG\n__LINE__\n",
     "error 2:7 invalid line directive: expected integer / "
     "note 1:13 expanded from macro 'NEG'",
     "3 $"},
    {"L12", "#define E\n#line E\n__LINE__\n", "error 2:8 invalid line directive: expected integer",
     "3 $"},
    {"L13", "#define F(x) x\n#line F(\n__LINE__\n",
     "error 2:7 unterminated function-like macro invocation / note 1:9 macro 'F' defined here",
     "3 $"},
    {"L14", "#define HEX 0x10\n#line HEX\n__LINE__\n",
     "error 2:7 invalid line directive: the line number must be a simple digit sequence / "
     "note 1:13 expanded from macro 'HEX'",
     "3 $"},
    {"L15", "#define BIG 2147483648\n#line BIG\n__LINE__\n",
     "error 2:7 invalid line directive: the line number must be between 1 and 2147483647 / "
     "note 1:13 expanded from macro 'BIG'",
     "3 $"},
    {"L16", "#define WIDE L\"w.c\"\n#line 7 WIDE\n__LINE__\n",
     "error 2:9 invalid filename in line directive / note 1:14 expanded from macro 'WIDE'",
     "3 $"},
    {"L17", "#define F(x) x\n#line 10 \"f\" F(1,2)\n__LINE__\n",
     "error 2:18 too many arguments provided to function-like macro invocation / "
     "note 1:9 macro 'F' defined here",
     "3 $"},
    {"L18", "#line 5 \"a\" 'x\n__LINE__\n", "error 1:15 unterminated character constant", "2 $"},
    {"L19", "#define D(x) 5\n#line D('')\n__LINE__\n", "error 2:9 empty character constant",
     "3 $"},
    {"L20", "#line \\\n__LINE__\n__LINE__\n", "", "2 $"},
    {"L21", "#line \\\n7\n__LINE__\n", "", "7 $"},
    {"L22", "#define NAME \"f.c\"\n# 10 NAME\n__LINE__ __FILE__\n", "", "10 \"f.c\" $"},
    {"L23", "#define FLAG 1\n# 20 \"h.c\" FLAG\n__LINE__ __FILE__\n", "", "20 \"h.c\" $"},
    {"L24", "#define N 33\n# N \"g.c\"\n__LINE__\n", "error 2:3 invalid preprocessing directive",
     "3 $"},
    {"L25", "#define X x\n# 5 \"a\" X\n__LINE__\n",
     "error 2:9 invalid flag in line marker directive / note 1:11 expanded from macro 'X'",
     "3 $"},
    {"L26", "#line 5 extra\n__LINE__\n", "error 1:9 invalid filename in line directive", "2 $"},
    {"L27", "#line 6 \"a\" extra\n__LINE__ __FILE__\n",
     "warning 1:13 extra tokens at end of #line directive", "6 \"a\" $"},
    {"L28", "#line defined\n__LINE__\n", "error 1:7 invalid line directive: expected integer",
     "2 $"},
    {"L29", "#define CAT(a,b) a##b\n#line CAT(1,2) CAT(L,\"x\")\n__LINE__\n",
     "error 2:16 invalid filename in line directive / note 1:19 expanded from macro 'CAT' / "
     "note <scratch space>L\"x\" expanded from here",
     "3 $"},
    {"L30", "#define CAT(a,b) a##b\n#line CAT(4,5)\n__LINE__\n", "", "45 $"},
    {"L31", "#define EMPTY\n#line EMPTY 12 EMPTY \"e.c\" EMPTY\n__LINE__ __FILE__\n", "",
     "12 \"e.c\" $"},
    {"L32", "#define N 7\n#line N \\\n\"s.c\"\n__LINE__ __FILE__\n", "", "7 \"s.c\" $"},
    {"L33", "#line \\\n\\\n7\n__LINE__\n", "", "7 $"},
    {"L34", "#line \\\n\\\n__LINE__\na __LINE__\n", "", "a 3 $"},
    {"L35", "#line 5 u\"x.c\"\n__LINE__\n", "error 1:9 invalid filename in line directive", "2 $"},
    {"L36", "#line 5 U\"x.c\"\n__LINE__\n", "error 1:9 invalid filename in line directive", "2 $"},
    {"L37", "#line 5 u8\"x.c\"\n__LINE__\n", "error 1:9 invalid filename in line directive",
     "2 $"},
    {"L38", "#line 5 L\"x.c\"\n__LINE__\n", "error 1:9 invalid filename in line directive", "2 $"},
    {"L39", "#define CAT(a,b) a##b\n#line 7 CAT(u8,\"x\")\n__LINE__\n",
     "error 2:9 invalid filename in line directive / note 1:19 expanded from macro 'CAT' / "
     "note <scratch space>u8\"x\" expanded from here",
     "3 $"},
};
// clang-format on

/// The table of sources.
static void test_table(void) {
  checkPPRows(s_rows, COUNT_OF(s_rows));
}

/// After a #line with an error of macro expansion or a malformed token, the lexer is in its
/// normal state: the next line reports a malformed token, and a conditional works.
static void test_line_after_error(void) {
  // clang-format off
  static const PPRow rows[] = {
      {"L13", "#define F(x) x\n#line F(\n'y\n#if 1\nx\n#endif\n",
       "error 2:7 unterminated function-like macro invocation / "
       "note 1:9 macro 'F' defined here / error 3:3 unterminated character constant",
       "'y $ x $"},
      {"L17", "#define F(x) x\n#line 10 \"f\" F(1,2)\n'y\n#if 1\nx\n#endif\n",
       "error 2:18 too many arguments provided to function-like macro invocation / "
       "note 1:9 macro 'F' defined here / error 3:3 unterminated character constant",
       "'y $ x $"},
      {"L18", "#line 5 \"a\" 'x\n'y\n#if 1\nx\n#endif\n",
       "error 1:15 unterminated character constant / "
       "error 2:3 unterminated character constant",
       "'y $ x $"},
      {"L19", "#define D(x) 5\n#line D('')\n'y\n#if 1\nx\n#endif\n",
       "error 2:9 empty character constant / error 3:3 unterminated character constant",
       "'y $ x $"},
      {"spliced", "#define F(x) x\n#line \\\nF(\n'y\n#if 1\nx\n#endif\n",
       "error 3:1 unterminated function-like macro invocation / "
       "note 1:9 macro 'F' defined here / error 4:3 unterminated character constant",
       "'y $ x $"},
  };
  // clang-format on
  checkPPRows(rows, COUNT_OF(rows));
}

/// \param f The fixture.
/// \param name An identifier of the output.
/// \param info Receives the line information of the next output token \p name.
static void findIdent(PPFixture *f, const char *name, SourceBufferLineInfo *info) {
  const Token *tok;
  while ((tok = PP_next(&f->pp))->kind != TOK_EOF) {
    if (tok->kind == TOK_IDENT && strcmp(tok->u.ident->data, name) == 0) {
      TEST_ASSERT(SourceMgr_getLineInfo(&f->tsm.sm, tok->range.start, info), "located");
      return;
    }
  }
  TEST_FAIL("identifier not found");
}

/// `#line 10 __FILE__` sets the presumed file name again to the same name, for the names whose
/// spelling needs escapes (the same names as the spelling test of __FILE__).
static void test_file_round_trip(void) {
  static const char *const lits[] = {
      "\"x.c\"",
      "\"a\\\"b\"",
      "\"a\\\\b\"",
      "\"a\\nb\"",
      "\"a\\rb\"",
      "\"a\\000b\"",
      "\"a\\177b\"",
      "\"\\303\\251\"",
      "\"\\0011\"",
  };
  for (size_t i = 0; i != COUNT_OF(lits); ++i) {
    StringBuffer src;
    StringBuffer_init(&src);
    StringBuffer_appendSprintf(&src, "#line 1 %s\na\n#line 10 __FILE__\nb\n", lits[i]);
    PPFixture f;
    PPFixture_init(&f, src.data);
    SourceBufferLineInfo before, after;
    findIdent(&f, "a", &before);
    findIdent(&f, "b", &after);
    if (before.logicalFileName == NULL || before.logicalFileName != after.logicalFileName ||
        before.logicalLineNo != 1 || after.logicalLineNo != 10) {
      printf("  #line 1 %s\n", lits[i]);
      TEST_FAIL("the name does not survive #line 10 __FILE__");
    }
    TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 0, "no diagnostics");
    PPFixture_done(&f);
    StringBuffer_done(&src);
  }
}

/// A __FILE__ in #line too long for an expansion line: the error, and no effect.
static void test_line_too_long(void) {
  PPFixture f;
  PPFixture_init(&f, "#line 5 __FILE__\nx\n");
  // "test.c" is spelled in 8 bytes.
  PP_setExpansionLineLimit(&f.pp, 7);
  SourceBufferLineInfo info;
  findIdent(&f, "x", &info);
  TEST_ASSERT(info.logicalLineNo == 2, "the directive has no effect");
  StringBuffer diags;
  StringBuffer_init(&diags);
  PPFixture_describeDiags(&f, true, &diags);
  if (strcmp(diags.data, "error 1:9+8 macro expansion is too large") != 0) {
    printf("  actual: '%s'\n", diags.data);
    TEST_FAIL("unexpected diagnostics");
  }
  StringBuffer_done(&diags);
  PPFixture_done(&f);
}

/// The ranges of the errors at a token that came out of a macro. The error is located at the
/// name of the macro and highlights it; an error at a number token, which has the token as its
/// range, gives the note in the definition that range. An error at a token that is not a number
/// has no range of its own.
static void test_line_ranges(void) {
  checkDiagsOutput(
      "#line x\n__LINE__\n", "error 1:7 invalid line directive: expected integer", "2 $");
  checkDiagsOutput(
      "#define BAD x\n#line BAD\n__LINE__\n",
      "error 2:7+3 invalid line directive: expected integer / "
      "note 1:13 expanded from macro 'BAD'",
      "3 $");
  checkDiagsOutput(
      "#define HEX 0x10\n#line HEX\n__LINE__\n",
      "error 2:7+3 invalid line directive: the line number must be a simple digit sequence / "
      "note 1:13+4 expanded from macro 'HEX'",
      "3 $");
  checkDiagsOutput(
      "#define BIG 2147483648\n#line BIG\n__LINE__\n",
      "error 2:7+3 invalid line directive: the line number must be between 1 and 2147483647 / "
      "note 1:13+10 expanded from macro 'BIG'",
      "3 $");
}

int test_pp_line_main(void) {
  printf("Running PP #line tests...\n");
  PPFixture_runIsolated(test_table, "the table");
  PPFixture_runIsolated(test_line_after_error, "the line after an error");
  PPFixture_runIsolated(test_file_round_trip, "#line 10 __FILE__");
  PPFixture_runIsolated(test_line_too_long, "__FILE__ too long in #line");
  PPFixture_runIsolated(test_line_ranges, "the ranges of the errors");
  TEST_PASS();
  return 0;
}
