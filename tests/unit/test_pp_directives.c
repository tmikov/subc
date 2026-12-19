/// \file test_pp_directives.c
/// Tests for the PP module: the #undef, #error and #warning directives, the reserved macro names,
/// the diagnostics of the other directives, and #line in a buffer without a name.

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

  // The rest of the line is skipped after an error or a warning.
  checkDiagsOutput("#undef defined x\n", "error 1:8 'defined' cannot be used as a macro name", "");
  checkDiagsOutput(
      "#define FOO 1\n#undef FOO a b\nFOO\n",
      "warning 2:12 extra tokens at end of #undef directive",
      "FOO $");
}

/// Read the tokens of \p f up to the identifier \p name, which must come.
///
/// \param f The fixture.
/// \param name The identifier.
static void readTo(PPFixture *f, const char *name) {
  const Token *tok;
  do
    tok = PP_next(&f->pp);
  while (tok->kind != TOK_EOF &&
         !(tok->kind == TOK_IDENT && strcmp(tok->u.ident->data, name) == 0));
  TEST_ASSERT(tok->kind == TOK_IDENT, "the identifier is read");
}

/// A redefinition gets a new record: an expansion of the old definition in progress does not
/// disable the new one. A definition that repeats the existing one keeps its record.
static void test_redefine(void) {
  checkDiagsOutput(
      "#define F(x) F(x)\nF(1\n#define F(x) <x>\n) F(2)\n",
      "warning 3:9 'F' macro redefined / note 1:9 previous definition is here",
      "< 1 > < 2 > $");
  checkDiagsOutput("#define F(x) F(x)\nF(1\n#define F(x) F(x)\n) F(2)\n", "", "F ( 1 ) F ( 2 ) $");
  checkDiagsOutput(
      "#define A 1\n#define A 2\nA\n",
      "warning 2:9 'A' macro redefined / note 1:9 previous definition is here",
      "2 $");

  // The records themselves.
  PPFixture f;
  PPFixture_init(&f, "#define A 1\nx\n#define A 1\ny\n#define A 2\nz\n");
  UniqString *nameA = StringTable_getString(&f.idents, StringRef_fromCString("A"));
  readTo(&f, "x");
  PPMacro *first = PP_findMacro(&f.pp, nameA);
  TEST_ASSERT(first != NULL, "A is defined");
  readTo(&f, "y");
  TEST_ASSERT(PP_findMacro(&f.pp, nameA) == first, "a repeated definition keeps the record");
  readTo(&f, "z");
  PPMacro *second = PP_findMacro(&f.pp, nameA);
  TEST_ASSERT(second != NULL && second != first, "a changing definition gets a new record");
  PPFixture_done(&f);
}

/// PP_stop() while an expansion of a macro that has been undefined is in progress enables the
/// record of the macro again.
static void test_undef_stop(void) {
  PPFixture f;
  PPFixture_init(&f, "#define F(x) a b c\nmarker\nF(1\n#undef F\n)\n");
  UniqString *nameF = StringTable_getString(&f.idents, StringRef_fromCString("F"));

  readTo(&f, "marker");
  PPMacro *old = PP_findMacro(&f.pp, nameF);
  TEST_ASSERT(old != NULL, "F is defined");

  readTo(&f, "a");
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

/// \param f A fixture.
/// \param name A NUL-terminated identifier.
/// \return the definition that the identifier \p name holds.
static const void *heldDefinition(PPFixture *f, const char *name) {
  return StringTable_getString(&f->idents, StringRef_fromCString(name))->userData[PP_IDENT_SLOT];
}

/// An identifier holds its definition while it names a macro, a predefined one included, and no
/// definition otherwise. PP_done() takes the definitions out of the identifiers, so that a later
/// preprocessor that uses the same identifier table finds none of the macros of the first.
static void test_definition_in_identifier(void) {
  PPFixture f;
  PPFixture_init(&f, "#define A 1\nx\n#undef A\ny\n#define A 2\nz\n");
  UniqString *nameA = StringTable_getString(&f.idents, StringRef_fromCString("A"));
  UniqString *nameLine = StringTable_getString(&f.idents, StringRef_fromCString("__LINE__"));
  TEST_ASSERT(nameLine->userData[PP_IDENT_SLOT] != NULL, "a predefined macro is held");
  TEST_ASSERT(nameLine->userData[PP_IDENT_SLOT] == PP_findMacro(&f.pp, nameLine), "its definition");
  TEST_ASSERT(nameA->userData[PP_IDENT_SLOT] == NULL, "A holds nothing before its #define");
  readTo(&f, "x");
  PPMacro *first = PP_findMacro(&f.pp, nameA);
  TEST_ASSERT(first != NULL && nameA->userData[PP_IDENT_SLOT] == first, "A holds its definition");
  TEST_ASSERT(heldDefinition(&f, "x") == NULL, "x holds nothing");
  readTo(&f, "y");
  TEST_ASSERT(nameA->userData[PP_IDENT_SLOT] == NULL, "#undef takes the definition out");
  readTo(&f, "z");
  PPMacro *second = PP_findMacro(&f.pp, nameA);
  TEST_ASSERT(second != NULL && second != first, "a new definition");
  TEST_ASSERT(nameA->userData[PP_IDENT_SLOT] == second, "A holds the new definition");

  // A second preprocessor on the same identifier table.
  PP_done(&f.pp);
  TEST_ASSERT(
      nameA->userData[PP_IDENT_SLOT] == NULL, "PP_done() takes the definition of a macro out");
  TEST_ASSERT(
      nameLine->userData[PP_IDENT_SLOT] == NULL, "PP_done() takes that of a predefined one out");
  PP_init(&f.pp, &f.alloc, &f.tsm.sm, &f.idents, &f.strings);
  TEST_ASSERT(PP_findMacro(&f.pp, nameA) == NULL, "A is not defined in the second one");
  TEST_ASSERT(PP_findMacro(&f.pp, nameLine) != NULL, "the second one has the predefined macros");
  // The second preprocessor was never started.
  f.sb = NULL;
  PPFixture_done(&f);
}

/// A second preprocessor on the identifier table of a live one is a mistake that an assertion
/// catches, also when the first one has undefined every predefined macro, so that the identifiers
/// of the predefined macros hold nothing.
static void test_second_live_preprocessor(void) {
#ifndef NDEBUG
  PPFixture f;
  PPFixture_init(&f, "x\n");
  PP second;
  TEST_ASSERT_ABORTS_WITH(
      PP_init(&second, &f.alloc, &f.tsm.sm, &f.idents, &f.strings),
      "the user data of the table is claimed already",
      "PP_init() rejects the identifier table of a live preprocessor");
  PPFixture_done(&f);

  PPFixture_init(
      &f,
      "#undef __DATE__\n#undef __FILE__\n#undef __LINE__\n#undef __STDC__\n"
      "#undef __STDC_HOSTED__\n#undef __STDC_VERSION__\n#undef __TIME__\n"
      "#undef __STDC_UTF_16__\n#undef __STDC_UTF_32__\n#undef __STDC_NO_ATOMICS__\n"
      "#undef __has_feature\n#undef __has_extension\n#undef __has_include\n"
      "#undef __has_builtin\n#undef __has_attribute\n#define A 1\nx\n");
  readTo(&f, "x");
  for (size_t i = 0; i != PP_BUILTIN_COUNT; ++i)
    TEST_ASSERT(
        f.pp.builtinNames_[i]->userData[PP_IDENT_SLOT] == NULL, "no predefined macro is held");
  UniqString *nameA = StringTable_getString(&f.idents, StringRef_fromCString("A"));
  TEST_ASSERT(nameA->userData[PP_IDENT_SLOT] != NULL, "A is held");
  TEST_ASSERT_ABORTS_WITH(
      PP_init(&second, &f.alloc, &f.tsm.sm, &f.idents, &f.strings),
      "the user data of the table is claimed already",
      "PP_init() rejects the identifier table of a live preprocessor without predefined macros");
  PPFixture_done(&f);
#endif
}

/// Calling PP_done() twice is harmless, and the identifier table then serves a new preprocessor.
static void test_done_twice(void) {
  PPFixture f;
  PPFixture_init(&f, "#define A 1\nx\n");
  readTo(&f, "x");
  UniqString *nameA = StringTable_getString(&f.idents, StringRef_fromCString("A"));
  PP_done(&f.pp);
  PP_done(&f.pp);
  TEST_ASSERT(nameA->userData[PP_IDENT_SLOT] == NULL, "A holds nothing");
  PP_init(&f.pp, &f.alloc, &f.tsm.sm, &f.idents, &f.strings);
  TEST_ASSERT(PP_findMacro(&f.pp, nameA) == NULL, "A is not defined in the new preprocessor");
  // The new preprocessor was never started.
  f.sb = NULL;
  PPFixture_done(&f);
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
  // The CR of a CR LF is not part of an unterminated literal.
  checkDiagsOutput("#error it's\r\nx\r\n", "error 1:2 it's", "x $");
  // In a spliced line group, a lone CR at the end of the last line's contents is part of the
  // token.
  checkDiagsOutput("#error don't\\\n\r", "error 1:2 don't\r", "");
  checkDiagsOutput("#error don't\\\r\n\r\r\n", "error 1:2 don't\r", "");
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

/// #warning: the text is built as for #error; the warning is located at the directive name.
static void test_warning(void) {
  checkDiagsOutput(
      "#warning this is   a \"warning\" text\nx\n",
      "warning 1:2 this is a \"warning\" text",
      "x $");
  checkDiagsOutput("#warning\nx\n", "warning 1:2 ", "x $");
  checkDiagsOutput("#if 0\n#warning no\n#endif\nx\n", "", "x $");
  checkDiagsOutput("#warning 'unterminated", "warning 1:2 'unterminated", "");
  // Directive names are not macro-expanded.
  checkDiagsOutput("#define warning error\n#warning w\n", "warning 2:2 w", "");
  checkDiagsOutput("#define M 5\n#warning M is M\n", "warning 2:2 M is M", "");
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

/// Preprocess \p src with the state of the warning \p id set to \p state, and check the output
/// and the diagnostics.
///
/// \param src The source.
/// \param id The warning ID.
/// \param state The warning state.
/// \param output The expected output (see PPFixture_run()).
/// \param line The line of the one expected error, if \p message is not NULL.
/// \param column Its 1-based column.
/// \param message Its message, or NULL if no diagnostic is expected.
static void checkWithWarningState(
    const char *src,
    WarningID id,
    WarningState state,
    const char *output,
    size_t line,
    size_t column,
    const char *message) {
  PPFixture f;
  PPFixture_init(&f, src);
  SourceMgr_setWarningState(&f.tsm.sm, id, state);
  StringBuffer out;
  StringBuffer_init(&out);
  PPFixture_run(&f, &out);
  unsigned errors = message ? 1 : 0;
  if (strcmp(out.data, output) != 0 || TestSourceMgr_getDiagnosticCount(&f.tsm) != errors ||
      !TestSourceMgr_hasExactlyNErrors(&f.tsm, errors) ||
      (message && !TestSourceMgr_hasErrorAt(&f.tsm, line, column, message))) {
    printf("  source:\n%s\n  output: '%s'\n", src, out.data);
    TestSourceMgr_dumpDiagnostics(&f.tsm);
    TEST_FAIL("unexpected output or diagnostics");
  }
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

  checkWithWarningState(
      "#define __LINE__ 3\n__LINE__\n",
      WARN_BUILTIN_MACRO_REDEFINED,
      WARN_STATE_DISABLED,
      "3 $",
      0,
      0,
      NULL);
  checkWithWarningState(
      "#define __LINE__ 3\n__LINE__\n",
      WARN_BUILTIN_MACRO_REDEFINED,
      WARN_STATE_ERROR,
      "3 $",
      1,
      9,
      "redefining builtin macro");
}

/// Check #define and #undef of reserved names in an included file \c r.h, marked as a system
/// header if \p isSystem, with the warnings in system headers reported.
///
/// \param isSystem Whether r.h is a system header.
/// \param expectedDiags The expected diagnostics (see PPFixture_describeDiags()).
static void checkReservedNamesInHeader(bool isSystem, const char *expectedDiags) {
  const PPTestFile files[] = {
      {"r.h",
       "#define __STDC_IEC_559__ 1\n#define __STDC_IEC_559_COMPLEX__ 1\n"
       "#undef __STDC_ISO_10646__\n#define __STDC_ISO_10646__ 201706L\n"
       "#undef __STDC_VERSION__\n#define __FILE__ \"f\"\n",
       0,
       isSystem,
       false,
       NULL},
      {NULL, NULL, 0, false, false, NULL},
  };
  PPFixture f;
  PPFixture_initWithFiles(&f, files, "#include \"r.h\"\n__STDC_IEC_559__ __STDC_ISO_10646__\n");
  SourceMgr_setSystemHeaderWarnings(&f.tsm.sm, true);
  StringBuffer out, diags;
  StringBuffer_init(&out);
  StringBuffer_init(&diags);
  PPFixture_run(&f, &out);
  PPFixture_describeDiags(&f, false, &diags);
  if (strcmp(out.data, "1 201706L $") != 0 || strcmp(diags.data, expectedDiags) != 0) {
    printf("  output: '%s'\n  diagnostics: '%s'\n", out.data, diags.data);
    TEST_FAIL("unexpected output or diagnostics");
  }
  StringBuffer_done(&diags);
  StringBuffer_done(&out);
  PPFixture_done(&f);
}

/// In a system header, #define and #undef of a reserved name that the preprocessor does not
/// define itself give no warning, even with the warnings in system headers reported (the C
/// library defines some of them); the names it defines still give one.
static void test_reserved_names_in_system_header(void) {
  checkReservedNamesInHeader(
      true, "warning r.h:5:8 undefining builtin macro / warning r.h:6:9 redefining builtin macro");
  checkReservedNamesInHeader(
      false,
      "warning r.h:1:9 redefining builtin macro / warning r.h:2:9 redefining builtin macro / "
      "warning r.h:3:8 undefining builtin macro / warning r.h:4:9 redefining builtin macro / "
      "warning r.h:5:8 undefining builtin macro / warning r.h:6:9 redefining builtin macro");
}

/// The warning about extra tokens after #undef has the ID WARN_EXTRA_TOKENS.
static void test_undef_warning_state(void) {
  checkWithWarningState(
      "#define A 1\n#undef A x\nA\n", WARN_EXTRA_TOKENS, WARN_STATE_DISABLED, "A $", 0, 0, NULL);
  checkWithWarningState(
      "#define A 1\n#undef A x\nA\n",
      WARN_EXTRA_TOKENS,
      WARN_STATE_ERROR,
      "A $",
      2,
      10,
      "extra tokens at end of #undef directive");
}

/// Initialize \p f like PPFixture_init(), but with a test buffer without a name.
///
/// \param f The fixture.
/// \param src The NUL-terminated source.
static void initUnnamed(PPFixture *f, const char *src) {
  PPFixture_initUnstarted(f);
  PPFixture_startBuffer(f, src, strlen(src), NULL);
}

/// Read the tokens of \p f up to the identifier \p name and check its presumed position.
///
/// \param f The fixture.
/// \param name The identifier, which must come.
/// \param line The expected presumed line of the identifier.
/// \param file The expected presumed file name, or NULL for none.
static void checkPresumed(PPFixture *f, const char *name, size_t line, const char *file) {
  const Token *tok;
  do
    tok = PP_next(&f->pp);
  while (tok->kind != TOK_EOF &&
         !(tok->kind == TOK_IDENT && strcmp(tok->u.ident->data, name) == 0));
  TEST_ASSERT(tok->kind == TOK_IDENT, "the identifier is read");
  SourceBufferLineInfo info;
  TEST_ASSERT(SourceMgr_getLineInfo(&f->tsm.sm, tok->range.start, &info), "located");
  TEST_ASSERT_INT_EQ(line, info.logicalLineNo, "the presumed line");
  if (file) {
    TEST_ASSERT(
        info.logicalFileName && strcmp(info.logicalFileName->data, file) == 0,
        "the presumed file name");
  } else {
    TEST_ASSERT(info.logicalFileName == NULL, "no presumed file name");
  }
}

/// #line with only a number in a buffer without a name: the presumed file name stays absent, or
/// stays the name of an earlier #line.
static void test_line_unnamed_buffer(void) {
  PPFixture f;
  initUnnamed(&f, "#line 5\na b\n");
  checkPresumed(&f, "a", 5, NULL);
  checkPresumed(&f, "b", 5, NULL);
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 0, "no diagnostic");
  PPFixture_done(&f);

  initUnnamed(&f, "a\n#line 5 \"n.c\"\nb\n#line 9\nc\n");
  checkPresumed(&f, "a", 1, NULL);
  checkPresumed(&f, "b", 5, "n.c");
  checkPresumed(&f, "c", 9, "n.c");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 0, "no diagnostic");
  PPFixture_done(&f);
}

/// The diagnostics of #define and of the directives that are not implemented.
static void test_other_directives(void) {
  checkDiagsOutput(
      "#define A+1\nA\n", "warning 1:10 ISO C requires whitespace after the macro name", "+ 1 $");
  checkDiags("#if 1\n", "error 1:2 unterminated conditional directive");
  checkDiags("#frobnicate x\n", "error 1:2 invalid preprocessing directive");
}

int test_pp_directives_main(void) {
  printf("Running PP directive tests...\n");
  PPFixture_runIsolated(test_undef, "#undef");
  PPFixture_runIsolated(test_undef_stop, "#undef: PP_stop() during an expansion");
  PPFixture_runIsolated(test_error, "#error");
  PPFixture_runIsolated(test_warning, "#warning");
  PPFixture_runIsolated(test_error_quiet_ends, "#error: the lexer reports again");
  PPFixture_runIsolated(test_undef_warning_state, "#undef: the warning ID of extra tokens");
  PPFixture_runIsolated(test_redefine, "redefinition: a new record");
  PPFixture_runIsolated(test_definition_in_identifier, "the definition in the identifier");
  PPFixture_runIsolated(test_second_live_preprocessor, "a second live preprocessor");
  PPFixture_runIsolated(test_done_twice, "PP_done() twice");
  PPFixture_runIsolated(test_reserved_names, "reserved names");
  PPFixture_runIsolated(test_reserved_names_in_system_header, "reserved names in a system header");
  PPFixture_runIsolated(test_other_directives, "other directives");
  PPFixture_runIsolated(test_line_unnamed_buffer, "#line in a buffer without a name");
  TEST_PASS();
  return 0;
}
