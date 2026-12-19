/// \file test_pp_predefined.c
/// Tests for the PP module: the predefined macros (C11 6.10.8.1 and 6.10.8.2, and
/// __STDC_NO_ATOMICS__ of 6.10.8.3), their expansion, #define and #undef of them, the spelling
/// of __FILE__, __DATE__ and __TIME__, the reuse of their texts and the diagnostics at their
/// tokens; also the check of PP_setTarget().
///
/// Every test function runs in a forked child (see PPFixture_runIsolated()).

#include "PPFixture.h"
#include "PPInternal.h"
#include "ParseString.h"
#include "Target.h"
#include "test_common.h"

#include <string.h>

// clang-format off
/// The predefined macros in the source, with the output and the diagnostics.
static const PPRow s_rows[] = {
    {"P1", "__LINE__\n", "", "1 $"},
    {"P2", "a\n__LINE__ __LINE__\n", "", "a $ 2 2 $"},
    {"P3", "#line 10\n__LINE__\n__LINE__\n", "", "10 $ 11 $"},
    {"P4", "#define L __LINE__\nL\nL L\n", "", "2 $ 3 3 $"},
    {"P5", "#define F(x) x __LINE__\nF(a)\nF(\nb\n)\n", "", "a 2 $ b 5 $"},
    {"P6", "#define F(x) x __LINE__\n#define G(y) F y\na G((\n1\n)\n)\n", "", "a 1 6 $"},
    {"P7", "#define F(x) x __LINE__\n#define CHECK(x) F(x)\nc CHECK(\n4\n)\n", "", "c 4 5 $"},
    {"P8",
     "#define S(x) #x\n#define XS(x) S(x)\n#define CAT(a,b) a##b\n"
     "S(__LINE__) XS(__LINE__) CAT(__LI,NE__) __LINE__(1)\n",
     "", "\"__LINE__\" \"4\" 4 4 ( 1 ) $"},
    {"P9", "#define F(x) x __LINE__\n#define ID(x) x\ne ID(\nID(\n__LINE__ F(5)\n)\n)\n", "",
     "e 5 5 5 $"},
    {"P10", "f __LI\\\nNE__ __LINE__\n", "", "f 1 2 $"},
    {"P11", "#if __LINE__ == 1\nT\n#else\nF\n#endif\n", "", "T $"},
    {"P12", "#if \\\n__LINE__ == 2\nT\n#else\nF\n#endif\n", "", "T $"},
    {"P13", "#line 2147483647\n__LINE__\n__LINE__\n#if __LINE__ == 2147483649\nT\n#endif\n", "",
     "2147483647 $ 2147483648 $ T $"},
    {"P14", "#line 5 \"x.c\"\n__FILE__ __LINE__\n", "", "\"x.c\" 5 $"},
    {"P15", "#line 5 \"a\\\"b\\\\c\"\n__FILE__\n", "", "\"a\\\"b\\\\c\" $"},
    {"P16", "#define M __FILE__\n#line 7 \"m.c\"\nM\n", "", "\"m.c\" $"},
    {"P17", "#define S(x) #x\n#define XS(x) S(x)\n#line 3 \"q.c\"\nS(__FILE__) XS(__FILE__)\n", "",
     "\"__FILE__\" \"\\\"q.c\\\"\" $"},
    {"P18",
     "__STDC__ __STDC_VERSION__ __STDC_HOSTED__ __STDC_UTF_16__ __STDC_UTF_32__ "
     "__STDC_NO_ATOMICS__\n",
     "", "1 201112L 1 1 1 1 $"},
    {"P19",
     "#ifdef __LINE__\na\n#endif\n"
     "#if defined __FILE__ && defined(__DATE__) && defined __TIME__ && defined __STDC__ && "
     "defined __STDC_VERSION__ && defined __STDC_HOSTED__ && defined __STDC_UTF_16__ && "
     "defined __STDC_UTF_32__ && defined __STDC_NO_ATOMICS__\nb\n#endif\n"
     "#ifdef __STDC_NO_VLA__\nc\n#endif\n",
     "", "a $ b $"},
    {"P20", "#undef __LINE__\n__LINE__\n#ifdef __LINE__\nd\n#endif\n",
     "warning 1:8 undefining builtin macro", "__LINE__ $"},
    {"P21", "#define __LINE__ 5\n__LINE__\n", "warning 1:9 redefining builtin macro", "5 $"},
    {"P22", "#define __FILE__ \"x\"\n#define __FILE__ \"y\"\n__FILE__\n",
     "warning 1:9 redefining builtin macro / warning 2:9 redefining builtin macro / "
     "warning 2:9 '__FILE__' macro redefined / note 1:9 previous definition is here",
     "\"y\" $"},
    {"P23", "#define __LINE__ __LINE__ + 1\n__LINE__\n", "warning 1:9 redefining builtin macro",
     "__LINE__ + 1 $"},
    {"P24", "#define __DATE__(x) x\n__DATE__(3) __DATE__\n",
     "warning 1:9 redefining builtin macro", "3 __DATE__ $"},
    {"P25", "#define ID(x) x\nID(__LINE__\n)\nID(\n__LINE__\n)\n", "", "2 $ 5 $"},
    {"P26", "#define F(x) x __LINE__\n#define G F(\nG 1\n)\n", "", "1 4 $"},
    {"P27", "#if 0\n__LINE__ __FILE__ __DATE__\n#endif\nx\n", "", "x $"},
    {"P28", "#define F(x) x __LINE__ __FILE__\n#line 10 \"a.c\"\nF(\n#line 20 \"b.c\"\n1\n)\n", "",
     "1 21 \"a.c\" $"},
    {"P29", "#define E(x)\n#define F(x) x __LINE__\nF(E(\n1\n) 2\n)\n", "", "2 6 $"},
    {"P30", "#undef __STDC__\n__STDC__\n#undef __STDC__\n#define __STDC__ 7\n__STDC__\n",
     "warning 1:8 undefining builtin macro / warning 3:8 undefining builtin macro / "
     "warning 4:9 redefining builtin macro",
     "__STDC__ $ 7 $"},
    {"P31", "#define __STDC_VERSION__ 1\n#define __STDC_VERSION__ 1\n__STDC_VERSION__\n",
     "warning 1:9 redefining builtin macro / warning 2:9 redefining builtin macro", "1 $"},
    {"P32", "#define A __LINE__\n#define B A\n#define C(x) B x\nC(\ny\n)\n", "", "6 y $"},
    {"P33", "#define CAT(a,b) a##b\nCAT(__LINE__,\n)\nCAT(,\n__LINE__\n)\n", "", "3 $ 6 $"},
    {"P34",
     "#define F(x) __LINE__\n#define OPEN F(\n#define CALL(x,y) x##y 1)\nCALL(OPEN,\n)\n",
     "", "5 $"},
    {"P35", "#if \\\n\\\n__LINE__ == 3\nT\n#else\nF\n#endif\n", "", "T $"},
};
// clang-format on

/// The table of sources.
static void test_table(void) {
  checkPPRows(s_rows, COUNT_OF(s_rows));
}

/// \param f The fixture.
/// \return the next token that is not white space or a new-line.
static Token nextToken(PPFixture *f) {
  const Token *tok;
  while ((tok = PP_next(&f->pp))->kind == TOK_WHITESPACE || tok->kind == TOK_EOL) {
  }
  return *tok;
}

/// \param tok A token.
/// \param text A text.
/// \param len Its length.
/// \return whether the text of \p tok is the \p len bytes at \p text.
static bool hasText(const Token *tok, const char *text, size_t len) {
  return SMRange_size(tok->range) == len && memcmp(tok->range.start, text, len) == 0;
}

/// Check that __FILE__ after `#line 1 LIT` is the string literal whose text is the \p textLen
/// bytes at \p text, and that decoding it gives back the \p nameLen bytes at \p name.
///
/// \param lit The string literal of the #line directive.
/// \param text The expected text of the token.
/// \param textLen Its length.
/// \param name The bytes of the name.
/// \param nameLen Their number.
static void
checkFileName(const char *lit, const char *text, size_t textLen, const char *name, size_t nameLen) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_appendSprintf(&src, "#line 1 %s\n__FILE__\n", lit);
  PPFixture f;
  PPFixture_init(&f, src.data);
  Token tok = nextToken(&f);
  if (tok.kind != TOK_STRING || !hasText(&tok, text, textLen)) {
    printf(
        "  #line 1 %s: '%.*s'\n", lit, (int)SMRange_size(tok.range), (const char *)tok.range.start);
    TEST_FAIL("unexpected spelling of __FILE__");
  }
  bool escape = memchr(text, '\\', textLen) != NULL;
  TEST_ASSERT(
      ((tok.flags & TOKEN_FLAG_HAS_ESCAPE) != 0) == escape, "the escape flag of a string literal");
  StringBuffer decoded;
  StringBuffer_init(&decoded);
  TEST_ASSERT(
      ParseString_parseLiteral(&f.tsm.sm, tok.range, false, LITERAL_ENCODING_ORDINARY, &decoded),
      "it decodes");
  TEST_ASSERT(
      decoded.length == nameLen && memcmp(decoded.data, name, nameLen) == 0,
      "it decodes to the name");
  TEST_ASSERT(PP_next(&f.pp)->kind == TOK_EOL, "one token");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 0, "no diagnostics");
  StringBuffer_done(&decoded);
  PPFixture_done(&f);
  StringBuffer_done(&src);
}

/// Check the output of \p src in a buffer named \p name (NULL for none).
///
/// \param src The source.
/// \param name The buffer name, or NULL.
/// \param expected The expected output (see PPFixture_run()).
static void checkInBuffer(const char *src, const char *name, const char *expected) {
  PPFixture f;
  PPFixture_initUnstarted(&f);
  PPFixture_startBuffer(&f, src, strlen(src), name);
  StringBuffer out;
  StringBuffer_init(&out);
  PPFixture_run(&f, &out);
  if (strcmp(out.data, expected) != 0 || TestSourceMgr_getDiagnosticCount(&f.tsm) != 0) {
    printf("  source:\n%s\n  expected: '%s'\n  actual:   '%s'\n", src, expected, out.data);
    TestSourceMgr_dumpDiagnostics(&f.tsm);
    TEST_FAIL("unexpected output");
  }
  StringBuffer_done(&out);
  PPFixture_done(&f);
}

/// The spelling of __FILE__: a string literal that decodes to exactly the bytes of the name.
static void test_file_name(void) {
  checkFileName("\"x.c\"", "\"x.c\"", 5, "x.c", 3);
  checkFileName("\"a\\\"b\"", "\"a\\\"b\"", 6, "a\"b", 3);
  checkFileName("\"a\\\\b\"", "\"a\\\\b\"", 6, "a\\b", 3);
  checkFileName("\"a\\nb\"", "\"a\\nb\"", 6, "a\nb", 3);
  checkFileName("\"a\\rb\"", "\"a\\015b\"", 8, "a\rb", 3);
  checkFileName("\"a\\000b\"", "\"a\\000b\"", 8, "a\0b", 3);
  checkFileName("\"a\\177b\"", "\"a\\177b\"", 8, "a\177b", 3);
  checkFileName("\"\\303\\251\"", "\"\303\251\"", 4, "\303\251", 2);
  checkFileName("\"\\0011\"", "\"\\0011\"", 7, "\0011", 2);
  // A buffer without a name, also after a #line with only a number.
  checkInBuffer("__FILE__\n#line 5\n__FILE__ __LINE__\n", NULL, "\"\" $ \"\" 5 $");
  checkInBuffer("__FILE__\n", "dir/f.c", "\"dir/f.c\" $");
}

/// Check that __DATE__ and __TIME__ are \p date and \p time after PP_setDateTime() with the
/// given values.
///
/// \param year The year.
/// \param month The month.
/// \param day The day.
/// \param hour The hour.
/// \param minute The minute.
/// \param second The second.
/// \param date The expected text of __DATE__.
/// \param time The expected text of __TIME__.
static void checkDateTime(
    int year,
    int month,
    int day,
    int hour,
    int minute,
    int second,
    const char *date,
    const char *time) {
  PPFixture f;
  PPFixture_initUnstarted(&f);
  PP_setDateTime(&f.pp, year, month, day, hour, minute, second);
  const char *src = "__DATE__ __TIME__\n";
  PPFixture_startBuffer(&f, src, strlen(src), "test.c");
  StringBuffer out, expected;
  StringBuffer_init(&out);
  StringBuffer_init(&expected);
  PPFixture_run(&f, &out);
  StringBuffer_appendSprintf(&expected, "%s %s $", date, time);
  if (strcmp(out.data, expected.data) != 0) {
    printf("  expected: '%s'\n  actual:   '%s'\n", expected.data, out.data);
    TEST_FAIL("unexpected date or time");
  }
  StringBuffer_done(&expected);
  StringBuffer_done(&out);
  PPFixture_done(&f);
}

#ifndef NDEBUG
/// Call PP_setDateTime() with the given values on a new preprocessor that has not been started.
///
/// \param year The year.
/// \param month The month.
/// \param day The day.
/// \param hour The hour.
/// \param minute The minute.
/// \param second The second.
static void setDateTimeUnstarted(int year, int month, int day, int hour, int minute, int second) {
  PPFixture f;
  PPFixture_initUnstarted(&f);
  PP_setDateTime(&f.pp, year, month, day, hour, minute, second);
  PPFixture_done(&f);
}

/// Call PP_setDateTime() after PP_start().
static void setDateTimeStarted(void) {
  PPFixture f;
  PPFixture_init(&f, "");
  PP_setDateTime(&f.pp, 2026, 1, 1, 0, 0, 0);
  PPFixture_done(&f);
}

/// Call PP_setTarget() after PP_start().
static void setTargetStarted(void) {
  PPFixture f;
  PPFixture_init(&f, "");
  PP_setTarget(&f.pp, Target_find(StringRef_fromCString("aarch64-linux-gnu")));
  PPFixture_done(&f);
}
#endif

/// __DATE__ and __TIME__: the default, PP_setDateTime() and its checks.
static void test_date_time(void) {
  checkInBuffer("__DATE__ __TIME__\n", "test.c", "\"Jan  1 1970\" \"00:00:00\" $");
  checkDateTime(2026, 12, 13, 9, 5, 7, "\"Dec 13 2026\"", "\"09:05:07\"");
  checkDateTime(2024, 3, 3, 23, 59, 59, "\"Mar  3 2024\"", "\"23:59:59\"");
  static const char *const months[] = {
      "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
  for (int m = 1; m <= 12; ++m) {
    char date[16];
    snprintf(date, sizeof(date), "\"%s 10 2001\"", months[m - 1]);
    checkDateTime(2001, m, 10, 12, 0, 0, date, "\"12:00:00\"");
  }
  checkDateTime(2024, 2, 29, 0, 0, 0, "\"Feb 29 2024\"", "\"00:00:00\"");
  checkDateTime(2000, 2, 29, 0, 0, 0, "\"Feb 29 2000\"", "\"00:00:00\"");
  checkDateTime(0, 1, 1, 0, 0, 0, "\"Jan  1 0000\"", "\"00:00:00\"");
  checkDateTime(9999, 12, 31, 23, 59, 59, "\"Dec 31 9999\"", "\"23:59:59\"");
  checkDateTime(2016, 12, 31, 23, 59, 60, "\"Dec 31 2016\"", "\"23:59:60\"");

  // A second buffer of the same preprocessor: the same texts, spelled at the same places.
  PPFixture f;
  PPFixture_initUnstarted(&f);
  PP_setDateTime(&f.pp, 2026, 12, 13, 9, 5, 7);
  const char *src = "__DATE__ __TIME__\n";
  PPFixture_startBuffer(&f, src, strlen(src), "test.c");
  Token date1 = nextToken(&f), time1 = nextToken(&f);
  PPFixture_startBuffer(&f, src, strlen(src), "other.c");
  Token date2 = nextToken(&f), time2 = nextToken(&f);
  TEST_ASSERT(hasText(&date2, "\"Dec 13 2026\"", 13), "the same date");
  TEST_ASSERT(hasText(&time2, "\"09:05:07\"", 10), "the same time");
  SourceMgr *sm = &f.tsm.sm;
  TEST_ASSERT(
      SourceMgr_getSpellingLoc(sm, date1.range.start) ==
          SourceMgr_getSpellingLoc(sm, date2.range.start),
      "the date is spelled once");
  TEST_ASSERT(
      SourceMgr_getSpellingLoc(sm, time1.range.start) ==
          SourceMgr_getSpellingLoc(sm, time2.range.start),
      "the time is spelled once");
  PPFixture_done(&f);
}

/// The checks of PP_setDateTime(). Each death test forks a process of its own, so this function
/// is not run in a forked child with a time limit.
static void test_date_time_checks(void) {
#ifndef NDEBUG
  TEST_ASSERT_ABORTS_WITH(
      setDateTimeStarted(),
      "the date and time can be set only before the first buffer",
      "PP_setDateTime() after PP_start()");
  TEST_ASSERT_ABORTS_WITH(
      setDateTimeUnstarted(2024, 2, 30, 0, 0, 0), "invalid date", "February 30");
  TEST_ASSERT_ABORTS_WITH(
      setDateTimeUnstarted(2023, 2, 29, 0, 0, 0), "invalid date", "February 29, 2023");
  TEST_ASSERT_ABORTS_WITH(
      setDateTimeUnstarted(1900, 2, 29, 0, 0, 0), "invalid date", "February 29, 1900");
  TEST_ASSERT_ABORTS_WITH(setDateTimeUnstarted(2024, 13, 1, 0, 0, 0), "invalid date", "month 13");
  TEST_ASSERT_ABORTS_WITH(setDateTimeUnstarted(2024, 4, 31, 0, 0, 0), "invalid date", "April 31");
  TEST_ASSERT_ABORTS_WITH(setDateTimeUnstarted(10000, 1, 1, 0, 0, 0), "invalid date", "year 10000");
  TEST_ASSERT_ABORTS_WITH(setDateTimeUnstarted(2024, 1, 1, 24, 0, 0), "invalid time", "hour 24");
  TEST_ASSERT_ABORTS_WITH(setDateTimeUnstarted(2024, 1, 1, 0, 60, 0), "invalid time", "minute 60");
  TEST_ASSERT_ABORTS_WITH(setDateTimeUnstarted(2024, 1, 1, 0, 0, 61), "invalid time", "second 61");
#endif
}

/// The check of PP_setTarget(). The death test forks a process of its own, so this function is
/// not run in a forked child with a time limit.
static void test_target_checks(void) {
#ifndef NDEBUG
  TEST_ASSERT_ABORTS_WITH(
      setTargetStarted(),
      "the target can be set only before the first buffer",
      "PP_setTarget() after PP_start()");
#endif
}

/// The texts that do not change are spelled once; each use has an expansion line of its own.
static void test_reuse(void) {
  PPFixture f;
  PPFixture_init(
      &f,
      "__STDC__ __STDC__ __DATE__ __DATE__ __FILE__ __FILE__ __LINE__ __LINE__\n"
      "__LINE__\n"
      "#line 1 \"o.c\"\n"
      "__FILE__ __STDC__\n");
  SourceMgr *sm = &f.tsm.sm;
  Token toks[11];
  SMLoc sp[11];
  for (size_t i = 0; i != COUNT_OF(toks); ++i) {
    toks[i] = nextToken(&f);
    TEST_ASSERT(toks[i].kind == TOK_NUMBER || toks[i].kind == TOK_STRING, "expanded");
    sp[i] = SourceMgr_getSpellingLoc(sm, toks[i].range.start);
  }
  TEST_ASSERT(PP_next(&f.pp)->kind == TOK_EOL && PP_next(&f.pp)->kind == TOK_EOF, "the end");
  TEST_ASSERT(sp[0] == sp[1], "two uses of __STDC__");
  TEST_ASSERT(sp[2] == sp[3], "two uses of __DATE__");
  TEST_ASSERT(sp[4] == sp[5], "two uses of __FILE__ in one file");
  TEST_ASSERT(sp[6] == sp[7], "two uses of __LINE__ on one line");
  TEST_ASSERT(sp[8] != sp[6] && hasText(&toks[8], "2", 1), "__LINE__ on another line");
  TEST_ASSERT(sp[9] != sp[4] && hasText(&toks[9], "\"o.c\"", 5), "__FILE__ in another file");
  TEST_ASSERT(sp[10] == sp[0], "__STDC__ again");
  for (size_t i = 0; i != COUNT_OF(toks); ++i) {
    for (size_t j = 0; j != i; ++j)
      TEST_ASSERT(toks[i].range.start != toks[j].range.start, "each use has its own line");
    SourceExpansionInfo info;
    TEST_ASSERT(SourceMgr_getExpansionInfo(sm, toks[i].range.start, &info), "in an expansion");
  }
  PPFixture_done(&f);
}

/// Report an error at the first number or string literal of \p src, and compare the description of
/// the diagnostics, with ranges, with \p expected. The last note must be "expanded from here", with
/// the scratch text of the token as its range.
///
/// \param src The source.
/// \param expected The expected description (see PPFixture_describeDiags()).
static void checkTokenDiag(const char *src, const char *expected) {
  PPFixture f;
  PPFixture_init(&f, src);
  SourceMgr *sm = &f.tsm.sm;
  Token tok;
  do
    tok = nextToken(&f);
  while (tok.kind != TOK_NUMBER && tok.kind != TOK_STRING && tok.kind != TOK_EOF);
  SourceMgr_reportErrorWithRange(sm, tok.range, "at the token");
  StringBuffer out;
  StringBuffer_init(&out);
  PPFixture_describeDiags(&f, true, &out);
  if (strcmp(out.data, expected) != 0) {
    printf("  source:\n%s\n  expected: '%s'\n  actual:   '%s'\n", src, expected, out.data);
    TEST_FAIL("unexpected diagnostics");
  }
  unsigned n = TestSourceMgr_getDiagnosticCount(&f.tsm);
  CapturedDiagnostic *note = TestSourceMgr_getDiagnostic(&f.tsm, n - 1);
  SMLoc spelling = SourceMgr_getSpellingLoc(sm, tok.range.start);
  TEST_ASSERT(
      note->primaryLoc == spelling && note->primaryRange.start == spelling &&
          note->primaryRange.end == spelling + SMRange_size(tok.range),
      "the note highlights the scratch text");
  StringBuffer_done(&out);
  PPFixture_done(&f);
}

/// A diagnostic at the token of a predefined macro.
static void test_predefined_diags(void) {
  checkTokenDiag(
      "x __FILE__\n",
      "error 1:3+8 at the token / note <scratch space>\"test.c\" expanded from here");
  checkTokenDiag(
      "#define M __FILE__\nM\n",
      "error 2:1+1 at the token / note 1:11 expanded from macro 'M' / "
      "note <scratch space>\"test.c\" expanded from here");
  checkTokenDiag(
      "#define F(x) x\nF(__FILE__)\n",
      "error 2:3+8 at the token / note <scratch space>\"test.c\" expanded from here");
  checkTokenDiag(
      "#define F(x) x\n#define M F(__LINE__)\nM\n",
      "error 3:1+1 at the token / note 2:13 expanded from macro 'M' / "
      "note <scratch space>3 expanded from here");
}

/// Check that \p src preprocesses to \p expected with the expansion line limit \p limit, with
/// the one error "macro expansion is too large" at \p line:\p column, highlighting __FILE__.
///
/// \param src The source.
/// \param limit The expansion line limit.
/// \param expected The expected output (see PPFixture_run()).
/// \param line The line of the error.
/// \param column Its 1-based column.
static void
checkTooLong(const char *src, size_t limit, const char *expected, size_t line, size_t column) {
  PPFixture f;
  PPFixture_init(&f, src);
  PP_setExpansionLineLimit(&f.pp, limit);
  StringBuffer out;
  StringBuffer_init(&out);
  PPFixture_run(&f, &out);
  StringBuffer diags;
  StringBuffer_init(&diags);
  PPFixture_describeDiags(&f, true, &diags);
  StringBuffer expectedDiags;
  StringBuffer_init(&expectedDiags);
  StringBuffer_appendSprintf(
      &expectedDiags, "error %zu:%zu+8 macro expansion is too large", line, column);
  if (strcmp(out.data, expected) != 0 || strcmp(diags.data, expectedDiags.data) != 0) {
    printf(
        "  source:\n%s\n  expected: '%s' / '%s'\n  actual:   '%s' / '%s'\n",
        src,
        expected,
        expectedDiags.data,
        out.data,
        diags.data);
    TEST_FAIL("unexpected output or diagnostics");
  }
  StringBuffer_done(&expectedDiags);
  StringBuffer_done(&diags);
  StringBuffer_done(&out);
  PPFixture_done(&f);
}

/// A __FILE__ too long for an expansion line: the error, no token, and expansion goes on.
static void test_too_long(void) {
  // "test.c" is spelled in 8 bytes.
  checkTooLong("a __FILE__ b\n", 7, "a b $", 1, 3);
  checkTooLong("#define ID(x) x\nID(__FILE__) c\n", 7, "c $", 2, 4);
  checkTooLong("#define ID(x) x\nID(__FILE__ d) c\n", 7, "d c $", 2, 4);
  // Long enough.
  checkPP("a __FILE__ b\n", "a \"test.c\" b $");
}

/// #undef and #define of a predefined macro last into the next buffers.
static void test_two_buffers(void) {
  PPFixture f;
  PPFixture_init(&f, "#undef __LINE__\n#define __FILE__ \"z\"\n");
  StringBuffer out;
  StringBuffer_init(&out);
  PPFixture_run(&f, &out);
  TEST_ASSERT(out.length == 0, "no output");
  TEST_ASSERT(TestSourceMgr_hasExactlyNWarnings(&f.tsm, 2), "the two builtin warnings");
  const char *src = "__LINE__ __FILE__ __STDC__\n";
  PPFixture_startBuffer(&f, src, strlen(src), "second.c");
  PPFixture_run(&f, &out);
  TEST_ASSERT(strcmp(out.data, "__LINE__ \"z\" 1 $") == 0, "the second buffer");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 2, "no further diagnostics");
  StringBuffer_done(&out);
  PPFixture_done(&f);
}

/// A name of a predefined macro that a user's macro of that name painted is not expanded. (A
/// predefined macro itself never paints: it is not disabled while its token is made.)
static void test_painted(void) {
  checkPPDiags(
      "#define __LINE__ __LINE__ + 1\n__LINE__\n__LINE__\n", "__LINE__ + 1 $ __LINE__ + 1 $", 0, 1);
  checkPPDiags(
      "#define ID(x) x\n#define __LINE__ ID(__LINE__) + 1\n__LINE__ ID(__LINE__)\n",
      "__LINE__ + 1 __LINE__ + 1 $",
      0,
      1);
  checkPPDiags(
      "#define ID(x) x\n#define __FILE__ ID(ID(__FILE__))\n__FILE__\n", "__FILE__ $", 0, 1);
  // The ')' comes after the end of the expansion of __LINE__, which enables the macro again before
  // the argument is expanded: the name stays painted all the same.
  checkPPDiags("#define ID(x) x\n#define __LINE__ ID(__LINE__\n__LINE__)\n", "__LINE__ $", 0, 1);
}

/// The names of the predefined macros that are defined.
static const char *const s_names[] = {
    "__LINE__",
    "__FILE__",
    "__DATE__",
    "__TIME__",
    "__STDC__",
    "__STDC_HOSTED__",
    "__STDC_VERSION__",
    "__STDC_UTF_16__",
    "__STDC_UTF_32__",
    "__STDC_NO_ATOMICS__",
};

/// Check the predefined macro \p name in the ways every macro can be used.
///
/// \param name The name.
static void checkOneName(const char *name) {
  StringBuffer src;
  StringBuffer_init(&src);

  // As an argument, and on its own.
  StringBuffer_appendSprintf(&src, "#define ID(x) x\nID(%s) %s\n", name, name);
  PPFixture f;
  PPFixture_init(&f, src.data);
  Token a = nextToken(&f), b = nextToken(&f);
  TEST_ASSERT(a.kind == TOK_NUMBER || a.kind == TOK_STRING, "expanded");
  TEST_ASSERT(a.kind == b.kind && a.flags == b.flags, "the same kind and flags");
  TEST_ASSERT(hasText(&a, b.range.start, SMRange_size(b.range)), "the same text");
  TEST_ASSERT(PP_next(&f.pp)->kind == TOK_EOL, "two tokens");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 0, "no diagnostics");
  PPFixture_done(&f);

  StringBuffer_clear(&src);
  StringBuffer_appendSprintf(&src, "#if 0\n%s\n#endif\n", name);
  checkDiagsOutput(src.data, "", "");

  StringBuffer_clear(&src);
  StringBuffer_appendSprintf(&src, "#ifdef %s\ny\n#endif\n", name);
  checkDiagsOutput(src.data, "", "y $");

  StringBuffer_clear(&src);
  StringBuffer_appendSprintf(&src, "#undef %s\n%s\n#ifdef %s\ny\n#endif\n", name, name, name);
  StringBuffer expected;
  StringBuffer_init(&expected);
  StringBuffer_appendSprintf(&expected, "%s $", name);
  checkDiagsOutput(src.data, "warning 1:8 undefining builtin macro", expected.data);
  StringBuffer_done(&expected);

  StringBuffer_clear(&src);
  StringBuffer_appendSprintf(&src, "#define %s 42\n%s\n", name, name);
  checkDiagsOutput(src.data, "warning 1:9 redefining builtin macro", "42 $");
  StringBuffer_done(&src);
}

/// Each of the predefined macros that are defined.
static void test_all_defined(void) {
  for (size_t i = 0; i != COUNT_OF(s_names); ++i)
    checkOneName(s_names[i]);
}

int test_pp_predefined_main(void) {
  printf("Running PP predefined macro tests...\n");
  PPFixture_runIsolated(test_table, "the table");
  PPFixture_runIsolated(test_file_name, "the spelling of __FILE__");
  PPFixture_runIsolated(test_date_time, "__DATE__ and __TIME__");
  printf("Testing the checks of PP_setDateTime()...\n");
  test_date_time_checks();
  printf("Testing the check of PP_setTarget()...\n");
  test_target_checks();
  PPFixture_runIsolated(test_reuse, "the reuse of the texts");
  PPFixture_runIsolated(test_predefined_diags, "diagnostics at a predefined token");
  PPFixture_runIsolated(test_too_long, "__FILE__ too long for an expansion line");
  PPFixture_runIsolated(test_two_buffers, "two buffers");
  PPFixture_runIsolated(test_painted, "painted predefined names");
  PPFixture_runIsolated(test_all_defined, "each defined predefined macro");
  TEST_PASS();
  return 0;
}
