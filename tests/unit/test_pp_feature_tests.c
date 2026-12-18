/// \file test_pp_feature_tests.c
/// Tests for the PP module: the built-in function-like macros __has_feature, __has_extension and
/// __has_include, the names the first two answer 1 for (PP_setFeatures()), the files the third
/// asks the include handler for, their operands, their errors, and #define and #undef of them.
///
/// Every test function runs in a forked child (see PPFixture_runIsolated()), except the death
/// test, which forks one of its own.

#include "PPFixture.h"
#include "test_common.h"

#include <string.h>

/// The features of a case that has the lists.
static const StringRef s_features[] = {{"alpha", 5}, {"c_alignas", 9}};
/// The extensions of a case that has the lists.
static const StringRef s_extensions[] = {{"beta", 4}};

/// A case of the feature tests: the lists, the definitions, the source and what it gives.
typedef struct FeatureRow {
  /// The name of the case, for the messages.
  const char *name;
  /// Whether the preprocessor is given the features `alpha` and `c_alignas` and the extension
  /// `beta`; without them both lists are empty.
  bool lists;
  /// The NUL-terminated definitions, run as a buffer of their own before \c src, or NULL.
  const char *defs;
  /// The NUL-terminated source of "test.c".
  const char *src;
  /// The expected diagnostics, described as PPFixture_describeDiags() does without ranges.
  const char *diags;
  /// The expected output (see PPFixture_run()).
  const char *output;
} FeatureRow;

// clang-format off
/// The feature tests in the source, with the output and the diagnostics.
static const FeatureRow s_rows[] = {
    {"lookup in the features", true, NULL,
     "__has_feature(alpha) __has_feature(beta) __has_feature(gamma)\n", "", "1 0 0 $"},
    {"lookup in both lists", true, NULL,
     "__has_extension(alpha) __has_extension(beta) __has_extension(gamma)\n", "", "1 1 0 $"},
    {"double underscores", true, NULL,
     "__has_feature(__alpha__) __has_extension(__beta__) __has_feature(__alpha) "
     "__has_feature(alpha__) __has_feature(____)\n",
     "", "1 1 0 0 0 $"},
    {"the operand is not expanded", true, "#define alpha nope\n",
     "__has_feature(alpha) __has_extension(alpha)\n", "", "1 1 $"},
    {"no lists", false, NULL, "__has_feature(alpha) __has_extension(beta)\n", "", "0 0 $"},
    {"keywords", true, NULL, "__has_feature(if) __has_feature(defined)\n", "", "0 0 $"},
    {"#if", true, NULL, "#if __has_feature(alpha)\nyes\n#else\nno\n#endif\n", "", "yes $"},
    {"#if, false", true, NULL,
     "#if __has_feature(beta) || __has_extension(gamma)\nyes\n#else\nno\n#endif\n", "", "no $"},
    {"defined", true, NULL,
     "#if defined(__has_feature) && __has_feature(modules)\nyes\n#else\nno\n#endif\n", "",
     "no $"},
    {"#ifdef and defined", true, NULL,
     "#ifdef __has_feature\na\n#endif\n"
     "#if defined __has_extension && defined(__has_extension)\nb\n#endif\n",
     "", "a $ b $"},
    {"the fallback of the headers", true, NULL,
     "#ifndef __has_feature\n#define __has_feature(x) 0\n#endif\n__has_feature(alpha)\n", "",
     "1 $"},
    {"named by a macro", true, "#define F(x) __has_feature(x)\n", "F(alpha) F(zz)\n", "",
     "1 0 $"},
    {"in an argument", true, "#define ID(x) x\n", "ID(__has_feature(alpha))\n", "", "1 $"},
    {"stringized", true, "#define S(x) #x\n#define T(x) S(x)\n",
     "S(__has_feature(alpha)) T(__has_feature(alpha))\n", "",
     "\"__has_feature(alpha)\" \"1\" $"},
    {"pasted", true, "#define CAT0(a,b) a##b\n#define CAT(a,b) CAT0(a,b)\n",
     "CAT(__has_feature(alpha),0)\n", "", "10 $"},
    {"not read in a skipped group or a later #elif", true, NULL,
     "#if 0\n#if __has_feature(\n#endif\n#elif 1\na\n#elif __has_feature(\n#endif\n", "",
     "a $"},

    // Errors: each gives 0.
    {"no '('", true, NULL, "int b = __has_feature;\n",
     "error 1:22 missing '(' after '__has_feature'", "int b = 0 ; $"},
    {"no operand", true, NULL, "__has_extension() + 1\n",
     "error 1:17 too few arguments provided to function-like macro invocation", "0 + 1 $"},
    {"a number", true, NULL, "__has_feature(1) + 1\n",
     "error 1:15 builtin feature check macro requires a parenthesized identifier", "0 + 1 $"},
    {"a string literal", true, NULL, "__has_feature(\"s\") + 1\n",
     "error 1:15 builtin feature check macro requires a parenthesized identifier", "0 + 1 $"},
    {"nested parentheses", true, NULL, "__has_feature((alpha)) + 1\n",
     "error 1:15 nested parentheses not permitted in '__has_feature'", "0 + 1 $"},
    {"a token after the identifier", true, NULL, "__has_feature(alpha b) + 1\n",
     "error 1:21 missing ')' after 'alpha' / note 1:14 to match this '('", "0 + 1 $"},
    {"a comma after the identifier", true, NULL, "__has_feature(alpha, b) + 1\n",
     "error 1:20 too many arguments provided to function-like macro invocation", "0 + 1 $"},
    {"a comma first", true, NULL, "__has_feature(,) + 1\n",
     "error 1:15 too many arguments provided to function-like macro invocation", "0 + 1 $"},
    {"unterminated", true, NULL, "x __has_feature(alpha",
     "error 1:3 unterminated function-like macro invocation", "x 0"},
    {"#if, no '('", true, NULL, "#if __has_feature\nyes\n#else\nno\n#endif\n",
     "error 1:18 missing '(' after '__has_feature'", "no $"},
    // !0 is true, but the expression is invalid.
    {"#if, not an identifier", true, NULL, "#if !__has_feature(1)\nyes\n#else\nno\n#endif\n",
     "error 1:20 builtin feature check macro requires a parenthesized identifier", "no $"},
    {"#if, no operand", true, NULL, "#if 1 || __has_extension()\nyes\n#else\nno\n#endif\n",
     "error 1:26 too few arguments provided to function-like macro invocation", "no $"},
    // The operand is not expanded: __has_include is the identifier, and '(' follows it.
    {"#if, __has_include in the operand", true, NULL,
     "#if __has_feature(__has_include(<a.h>))\nyes\n#else\nno\n#endif\n",
     "error 1:32 missing ')' after '__has_include' / note 1:18 to match this '('", "no $"},
    {"#if, unterminated", true, NULL, "#if __has_feature(alpha\nyes\n#endif\nafter\n",
     "error 1:5 unterminated function-like macro invocation", "after $"},

    // #define and #undef.
    {"#define", true, NULL, "#define __has_feature(x) 7\n__has_feature(alpha)\n",
     "warning 1:9 redefining builtin macro", "7 $"},
    {"#undef, then #if", true, NULL,
     "#undef __has_extension\n#ifdef __has_extension\na\n#endif\n"
     "#if __has_extension(alpha)\n#endif\n",
     "warning 1:8 undefining builtin macro / "
     "error 5:5 function-like macro '__has_extension' is not defined",
     ""},
    {"#undef, then text", true, NULL,
     "#undef __has_feature\n#ifndef __has_feature\na\n#endif\n__has_feature(alpha)\n",
     "warning 1:8 undefining builtin macro", "a $ __has_feature ( alpha ) $"},
    {"#define, object-like", true, NULL, "#define __has_extension\n[__has_extension]\n",
     "warning 1:9 redefining builtin macro", "[ ] $"},
};
// clang-format on

/// Initialize \p f with a preprocessor given the lists of a case (unless \p lists is false) and
/// \p files (unless it is NULL), that has run \p defs (unless it is NULL) as "defs.c" and is
/// started on \p src as "test.c".
///
/// \param f The fixture.
/// \param lists Whether to give the features and the extensions.
/// \param files The files, ending with an entry whose name is NULL, or NULL.
/// \param defs The NUL-terminated definitions, or NULL.
/// \param src The NUL-terminated source.
static void
initFixture(PPFixture *f, bool lists, const PPTestFile *files, const char *defs, const char *src) {
  PPFixture_initUnstarted(f);
  if (lists)
    PP_setFeatures(&f->pp, s_features, COUNT_OF(s_features), s_extensions, COUNT_OF(s_extensions));
  if (files)
    PPFixture_setFiles(f, files, countTestFiles(files));
  if (defs) {
    PPFixture_startBuffer(f, defs, strlen(defs), "defs.c");
    StringBuffer out;
    StringBuffer_init(&out);
    PPFixture_run(f, &out);
    TEST_ASSERT(out.length == 0, "the definitions produce no output");
    TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f->tsm) == 0, "the definitions are valid");
    StringBuffer_done(&out);
  }
  PPFixture_startBuffer(f, src, strlen(src), "test.c");
}

/// Check a case in a fixture of its own.
///
/// \param name The name of the case, for the messages.
/// \param lists Whether to give the features and the extensions.
/// \param files The files, ending with an entry whose name is NULL, or NULL.
/// \param defs The NUL-terminated definitions, or NULL.
/// \param src The NUL-terminated source.
/// \param diags The expected diagnostics.
/// \param output The expected output.
/// \param log The expected log of the include handler (see PPFixture::includeLog), or NULL if it
///   is not checked.
/// \return true if the output, the diagnostics and the log are the expected ones; otherwise the
///   details have been printed.
static bool checkCase(
    const char *name,
    bool lists,
    const PPTestFile *files,
    const char *defs,
    const char *src,
    const char *diags,
    const char *output,
    const char *log) {
  PPFixture f;
  initFixture(&f, lists, files, defs, src);
  StringBuffer out, actual;
  StringBuffer_init(&out);
  StringBuffer_init(&actual);
  PPFixture_run(&f, &out);
  PPFixture_describeDiags(&f, false, &actual);
  bool ok = strcmp(out.data, output) == 0 && strcmp(actual.data, diags) == 0 &&
      (!log || strcmp(f.includeLog.data, log) == 0);
  if (!ok) {
    printf(
        "  %s: source:\n%s\n  expected output: '%s'\n  actual:          '%s'\n"
        "  expected diagnostics: '%s'\n  actual:               '%s'\n"
        "  expected log: '%s'\n  actual:       '%s'\n",
        name,
        src,
        output,
        out.data,
        diags,
        actual.data,
        log ? log : "(not checked)",
        f.includeLog.data);
  }
  StringBuffer_done(&actual);
  StringBuffer_done(&out);
  PPFixture_done(&f);
  return ok;
}

/// The table of sources.
static void test_table(void) {
  size_t failures = 0;
  for (size_t i = 0; i != COUNT_OF(s_rows); ++i) {
    const FeatureRow *row = &s_rows[i];
    if (!checkCase(row->name, row->lists, NULL, row->defs, row->src, row->diags, row->output, NULL))
      ++failures;
  }
  if (failures) {
    printf("  %zu of %zu cases failed\n", failures, COUNT_OF(s_rows));
    TEST_FAIL("unexpected results");
  }
}

/// An invocation that spans lines, with comments, gives the new-lines that an ordinary
/// function-like macro with the same result gives for the same text.
static void test_spanning_lines(void) {
  static const char src[] = "__has_feature /* c */ (\n alpha /* d */\n) x\n";
  static const char ordinary[] = "ORD /* c */ (\n alpha /* d */\n) x\n";
  TEST_ASSERT(
      checkCase("an ordinary macro", true, NULL, "#define ORD(x) 1\n", ordinary, "", "1 x $", NULL),
      "an ordinary macro");
  TEST_ASSERT(
      checkCase("spanning lines", true, NULL, NULL, src, "", "1 x $", NULL), "spanning lines");
}

/// In an included file, the lookup and the unterminated invocation at the end of a file without
/// a final new-line, in text and in #if.
static void test_included(void) {
  TEST_ASSERT(
      checkCase(
          "included",
          true,
          FILES(FILE_("b.h", "__has_feature(alpha) __has_feature(beta) __has_feature(gamma)\n")),
          NULL,
          "#include \"b.h\"\n",
          "",
          "1 0 0 $",
          NULL),
      "the lookup in an included file");
  TEST_ASSERT(
      checkCase(
          "included, unterminated",
          true,
          FILES(FILE_("b.h", "x __has_feature(alpha")),
          NULL,
          "#include \"b.h\"\n",
          "error b.h:1:3 unterminated function-like macro invocation",
          "x 0 $",
          NULL),
      "an unterminated invocation at the end of an included file");
  TEST_ASSERT(
      checkCase(
          "included, unterminated in #if",
          true,
          FILES(FILE_("b.h", "#if __has_feature(alpha")),
          NULL,
          "#include \"b.h\"\nafter\n",
          "error b.h:1:5 unterminated function-like macro invocation / "
          "error b.h:1:2 unterminated conditional directive",
          "after $",
          NULL),
      "an unterminated invocation in #if at the end of an included file");
}

/// A case of __has_include: the files, the definitions, the source and what it gives.
typedef struct HasIncludeRow {
  /// The name of the case, for the messages.
  const char *name;
  /// The files of the include handler, ending with an entry whose name is NULL; NULL for no
  /// handler at all.
  const PPTestFile *files;
  /// The NUL-terminated definitions, run as a buffer of their own before \c src, or NULL.
  const char *defs;
  /// The NUL-terminated source of "test.c".
  const char *src;
  /// The expected diagnostics, described as PPFixture_describeDiags() does without ranges.
  const char *diags;
  /// The expected output (see PPFixture_run()).
  const char *output;
  /// The expected log of the include handler (see PPFixture::includeLog), or NULL if it is not
  /// checked.
  const char *log;
} HasIncludeRow;

/// The files of most cases of __has_include: "a.h" (handle 1) and "inc.h" (handle 2), which
/// asks for "a.h" in its #if.
static const PPTestFile s_files[] = {
    FILE_("a.h", "int a;\n"),
    FILE_("inc.h", "#if __has_include(\"a.h\")\nin_inc\n#endif\n"),
    {NULL, NULL, 0, false, false, NULL},
};

/// The five lines of a conditional that gives `yes` if \p expr is true and `no` otherwise.
#define YES_NO(expr) "#if " expr "\nyes\n#else\nno\n#endif\n"

/// The message of __has_include outside the expression of #if and #elif.
#define NOT_IN_DIRECTIVE "'__has_include' must be used within a preprocessing directive"

/// The definitions of the cases where an invocation of __has_include is cut by the end of an
/// argument: `HP` is the name and the '('.
#define ARG_HP "#define ID(x) x\n#define HP __has_include(\n"

// clang-format off
/// The cases of __has_include.
static const HasIncludeRow s_hasIncludeRows[] = {
    {"angled", s_files, NULL, YES_NO("__has_include(<a.h>)"), "", "yes $", "F<a.h>@0"},
    {"quoted", s_files, NULL, YES_NO("__has_include(\"a.h\")"), "", "yes $", "F\"a.h\"@0"},
    {"not found", s_files, NULL, YES_NO("__has_include(<no.h>)"), "", "no $", "F<no.h>@0"},
    {"white space and a comment", s_files, NULL, YES_NO("__has_include ( /* c */ <a.h> )"), "",
     "yes $", "F<a.h>@0"},
    {"two invocations", s_files, NULL,
     YES_NO("__has_include(<a.h>) && __has_include(\"no.h\")"), "", "no $",
     "F<a.h>@0 F\"no.h\"@0"},
    {"a macro, angled", s_files, "#define H <a.h>\n", YES_NO("__has_include(H)"), "", "yes $",
     "F<a.h>@0"},
    {"a macro, quoted", s_files, "#define Q \"a.h\"\n", YES_NO("__has_include(Q)"), "", "yes $",
     "F\"a.h\"@0"},
    {"named by a macro", s_files, "#define HAS(h) __has_include(h)\n", YES_NO("HAS(<a.h>)"), "",
     "yes $", "F<a.h>@0"},
    {"in an argument", s_files, "#define ID(x) x\n", YES_NO("ID(__has_include(<a.h>))"), "",
     "yes $", "F<a.h>@0"},
    {"written: not expanded", s_files, "#define a nope\n", YES_NO("__has_include(<a.h>)"), "",
     "yes $", "F<a.h>@0"},
    {"in an argument: expanded", s_files, "#define a nope\n#define ID(x) x\n",
     YES_NO("ID(__has_include(<a.h>))"), "", "no $", "F<nope.h>@0"},
    {"the '(' from a macro: expanded", s_files, "#define a nope\n#define HP __has_include(\n",
     YES_NO("HP<a.h>)"), "", "no $", "F<nope.h>@0"},
    // Each invocation has its own name: the inner one asks first, then the outer one.
    {"an invocation in the header name", s_files,
     "#define H \"a.h\"\n#define OUT <d/__has_include(H).h>\n", YES_NO("__has_include(OUT)"), "",
     "no $", "F\"a.h\"@0 F<d/1.h>@0"},
    {"the ')' from a macro", s_files, "#define RP )\n", YES_NO("__has_include(<a.h> RP"), "",
     "yes $", "F<a.h>@0"},
    {"pasted", s_files, "#define CAT0(a,b) a##b\n#define CAT(a,b) CAT0(a,b)\n",
     YES_NO("CAT(__has_include(<a.h>),0) == 10"), "", "yes $", "F<a.h>@0"},
    {"not evaluated", s_files, NULL, YES_NO("0 && __has_include(<a.h>)"), "", "no $",
     "F<a.h>@0"},
    {"not read in a skipped group or a later #elif", s_files, NULL,
     "#if 0\n#if __has_include(<a.h>)\n#endif\n#elif 1\nx\n#elif __has_include(\n#endif\n", "",
     "x $", ""},
    {"#elif", s_files, NULL, "#if 0\n#elif __has_include(<a.h>)\nyes\n#endif\n", "", "yes $",
     "F<a.h>@0"},
    {"in an included file", s_files, NULL, "#include \"inc.h\"\n", "", "in_inc $",
     "F\"inc.h\"@0 L2 F\"a.h\"@2"},
    {"the includer is the file of the directive",
     FILES(FILE_("a.h", "int a;\n"), FILE_("defs.h", "#define PROBE __has_include(\"a.h\")\n"),
           FILE_("user.h", "#if PROBE\nin_user\n#endif\n")),
     NULL, "#include \"defs.h\"\n#include \"user.h\"\n", "", "in_user $",
     "F\"defs.h\"@0 L2 F\"user.h\"@0 L3 F\"a.h\"@3"},
    {"defined", s_files, NULL, "#if defined(__has_include) && defined __has_include\na\n#endif\n",
     "", "a $", ""},
    {"no handler", NULL, NULL, YES_NO("__has_include(<a.h>)"), "", "no $", NULL},
    {"the fallback of the headers", s_files, NULL,
     "#ifdef __has_include\na\n#endif\n"
     "#ifndef __has_include\n#define __has_include(x) 0\n#endif\n"
     YES_NO("__has_include(<a.h>)"),
     "", "a $ yes $", "F<a.h>@0"},
    {"#define", s_files, NULL, "#define __has_include(x) 0\n" YES_NO("__has_include(<a.h>)"),
     "warning 1:9 redefining builtin macro", "no $", ""},

    // Outside the expression of #if and #elif.
    {"in text", s_files, NULL, "int x = __has_include(<a.h>);\n", "error 1:9 " NOT_IN_DIRECTIVE,
     "int x = __has_include ( < a . h > ) ; $", ""},
    {"#include", s_files, NULL, "#include __has_include(<a.h>)\n", "error 1:10 " NOT_IN_DIRECTIVE,
     "", ""},
    {"after #if", s_files, NULL, "#if 1\n#endif\n__has_include(\"a.h\")\n",
     "error 3:1 " NOT_IN_DIRECTIVE, "__has_include ( \"a.h\" ) $", ""},
    {"after an invalid #if", s_files, NULL, "#if 1 +\n#endif\n__has_include(\"a.h\")\n",
     "error 1:8 expected value in expression / error 3:1 " NOT_IN_DIRECTIVE,
     "__has_include ( \"a.h\" ) $", ""},
    {"#line", s_files, NULL, "#line __has_include(<a.h>)\n", "error 1:7 " NOT_IN_DIRECTIVE, "",
     ""},
    {"stringized or not used", s_files, "#define S(x) #x\n#define DROP(x) 1\n",
     "S(__has_include(<a.h>)) DROP(__has_include(<a.h>))\n", "",
     "\"__has_include(<a.h>)\" 1 $", ""},

    // Errors: each gives 0 and makes the expression invalid.
    {"no '('", s_files, NULL, YES_NO("__has_include"),
     "error 1:18 missing '(' after '__has_include'", "no $", ""},
    // The '(' is looked for without macro expansion, unlike Clang, which finds it here.
    {"no '(' before an empty macro", s_files, "#define EMPTY\n",
     YES_NO("__has_include EMPTY (<a.h>)"),
     "error 1:18 missing '(' after '__has_include' / "
     "error 1:25 token is not a valid binary operator in a preprocessor subexpression",
     "no $", ""},
    {"no '(', then an invocation", s_files, NULL,
     YES_NO("__has_include || __has_include(\"a.h\")"),
     "error 1:18 missing '(' after '__has_include'", "no $", "F\"a.h\"@0"},
    {"not a header name, then an invocation", s_files, NULL,
     YES_NO("__has_include(1) || __has_include(\"a.h\")"),
     "error 1:19 expected \"FILENAME\" or <FILENAME>", "no $", "F\"a.h\"@0"},
    {"not a header name in a true expression", s_files, NULL, YES_NO("1 || __has_include(1)"),
     "error 1:24 expected \"FILENAME\" or <FILENAME>", "no $", ""},
    {"the end of the line after '('", s_files, NULL, YES_NO("__has_include("),
     "error 1:19 expected \"FILENAME\" or <FILENAME>", "no $", ""},
    {"no operand", s_files, NULL, YES_NO("__has_include()"),
     "error 1:19 expected \"FILENAME\" or <FILENAME>", "no $", ""},
    {"a number", s_files, NULL, YES_NO("__has_include(1)"),
     "error 1:19 expected \"FILENAME\" or <FILENAME>", "no $", ""},
    {"a macro that gives a number", s_files, "#define H 1\n", YES_NO("__has_include(H)"),
     "error 1:19 expected \"FILENAME\" or <FILENAME> / note defs.c1 expanded from macro 'H'",
     "no $", ""},
    {"a feature test in the operand", s_files, NULL, YES_NO("__has_include(__has_feature(alpha))"),
     "error 1:19 expected \"FILENAME\" or <FILENAME> / note <scratch space>0 expanded from here",
     "no $", ""},
    {"empty, angled", s_files, NULL, YES_NO("__has_include(<>)"), "error 1:19 empty filename",
     "no $", ""},
    {"empty, quoted", s_files, NULL, YES_NO("__has_include(\"\")"), "error 1:19 empty filename",
     "no $", ""},
    {"written: no '>'", s_files, NULL, YES_NO("__has_include(<a.h)"),
     "error 1:24 expected '>' / note 1:19 to match this '<'", "no $", ""},
    {"expanded: no '>'", s_files, "#define LT <\n", YES_NO("__has_include(LT a.h)"),
     "error 1:26 expected '>' / note 1:19 to match this '<' / "
     "note defs.c< expanded from macro 'LT'",
     "no $", ""},
    {"no ')'", s_files, NULL, YES_NO("__has_include(<a.h>"),
     "error 1:24 missing ')' after '__has_include' / note 1:18 to match this '('", "no $", ""},
    {"a token after the header name", s_files, NULL, YES_NO("__has_include(\"a.h\" x)"),
     "error 1:25 missing ')' after '__has_include' / note 1:18 to match this '('", "no $", ""},
    {"cut by the end of an included file",
     FILES(FILE_("a.h", "int a;\n"), FILE_("cut.h", "#if __has_include(<a.h>")), NULL,
     "#include \"cut.h\"\nafter\n",
     "error cut.h:1:24 missing ')' after '__has_include' / note cut.h:1:18 to match this '(' / "
     "error cut.h:1:2 unterminated conditional directive",
     "after $", NULL},
    // The end of the argument that holds the invocation has no location: the '(' has.
    {"the end of an argument after the header name", s_files, ARG_HP, YES_NO("ID(HP <a.h>)"),
     "error 1:8 missing ')' after '__has_include' / note defs.c( expanded from macro 'HP' / "
     "note 1:8 to match this '(' / note defs.c( expanded from macro 'HP'",
     "no $", ""},
    {"the end of an argument after the '('", s_files, ARG_HP, YES_NO("ID(HP)"),
     "error 1:8 expected \"FILENAME\" or <FILENAME> / note defs.c( expanded from macro 'HP'",
     "no $", ""},
    {"the end of an argument in the header name", s_files, ARG_HP, YES_NO("ID(HP <a.h)"),
     "error 1:8 expected '>' / note defs.c( expanded from macro 'HP' / "
     "note 1:11 to match this '<'",
     "no $", ""},
    {"an unterminated comment", s_files, NULL, "#if __has_include( /*",
     "error 1:22 unterminated comment / note 1:20 start of comment / "
     "error 1:2 unterminated conditional directive",
     "", ""},
    {"#undef", s_files, NULL,
     "#undef __has_include\n#ifdef __has_include\na\n#endif\n" YES_NO("__has_include(<a.h>)"),
     "warning 1:8 undefining builtin macro / "
     "error 5:5 function-like macro '__has_include' is not defined",
     "no $", ""},
};
// clang-format on

/// The table of __has_include.
static void test_has_include(void) {
  size_t failures = 0;
  for (size_t i = 0; i != COUNT_OF(s_hasIncludeRows); ++i) {
    const HasIncludeRow *row = &s_hasIncludeRows[i];
    if (!checkCase(
            row->name, false, row->files, row->defs, row->src, row->diags, row->output, row->log))
      ++failures;
  }
  if (failures) {
    printf("  %zu of %zu cases failed\n", failures, COUNT_OF(s_hasIncludeRows));
    TEST_FAIL("unexpected results");
  }
}

/// The files of the nesting cases: "a.h", and "0" and "1", which the header names `<0>` and `<1>`
/// find, so that every level of a chain of header names that is not nested too deeply gives 1.
static const PPTestFile s_nestingFiles[] = {
    FILE_("a.h", "int a;\n"),
    FILE_("0", "\n"),
    FILE_("1", "\n"),
    {NULL, NULL, 0, false, false, NULL},
};

/// Write the definitions of a chain of \p depth invocations of __has_include, each in the header
/// name of the next: `N0` is `<a.h>` and `Nk` is `<__has_include(Nk-1)>`, or, if \p throughArg,
/// `<__has_include(ID(Nk-1))>`, where the operand is also the argument of `ID`.
///
/// \param depth The number of invocations.
/// \param throughArg Whether each operand is also a macro argument.
/// \param defs Receives the definitions (initialized).
static void appendHasIncludeChain(unsigned depth, bool throughArg, StringBuffer *defs) {
  StringBuffer_append(defs, "#define ID(x) x\n#define N0 <a.h>\n");
  for (unsigned k = 1; k <= depth; ++k) {
    StringBuffer_appendSprintf(
        defs,
        throughArg ? "#define N%u <__has_include(ID(N%u))>\n"
                   : "#define N%u <__has_include(N%u)>\n",
        k,
        k - 1);
  }
}

/// Check a chain of \p depth invocations of __has_include (see appendHasIncludeChain()) in #if,
/// the last one written in the expression: `__has_include(Nk)`, or `__has_include(ID(Nk))` if
/// \p throughArg. With `ID` there too, every operand of __has_include is read at an even depth
/// and every argument is expanded at an odd one, so that the limit is reached by an operand: an
/// argument that reached it would be used unexpanded, and its invocation, rescanned, would reach
/// it once more.
///
/// \param depth The number of invocations.
/// \param throughArg Whether each operand is also a macro argument.
/// \param tooDeep Whether the chain is nested too deeply: then it must give exactly one error,
///   about the operands of __has_include, and an invalid expression; otherwise `yes` and no
///   diagnostic.
static void checkHasIncludeChain(unsigned depth, bool throughArg, bool tooDeep) {
  StringBuffer defs, src;
  StringBuffer_init(&defs);
  StringBuffer_init(&src);
  appendHasIncludeChain(depth, throughArg, &defs);
  StringBuffer_appendSprintf(
      &src, throughArg ? YES_NO("__has_include(ID(N%u))") : YES_NO("__has_include(N%u)"), depth);
  PPFixture f;
  initFixture(&f, false, s_nestingFiles, defs.data, src.data);
  StringBuffer out;
  StringBuffer_init(&out);
  PPFixture_run(&f, &out);
  printf("  depth %u%s: '%s'\n", depth, throughArg ? " through arguments" : "", out.data);
  if (tooDeep) {
    TEST_ASSERT(strcmp(out.data, "no $") == 0, "the expression is invalid");
    TEST_ASSERT(TestSourceMgr_hasExactlyNErrors(&f.tsm, 1), "one error");
    TEST_ASSERT(
        TestSourceMgr_hasErrorContaining(
            &f.tsm, "operands of '__has_include' nested too deeply (the limit is 1024)"),
        "the error");
  } else {
    TEST_ASSERT(strcmp(out.data, "yes $") == 0, "every level finds its file");
    TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 0, "no diagnostic");
  }
  StringBuffer_done(&out);
  PPFixture_done(&f);
  StringBuffer_done(&src);
  StringBuffer_done(&defs);
}

/// Invocations of __has_include nested in the operands of each other, through header names and
/// through macro arguments, which count together: past the limit they are reported instead of
/// overflowing the stack.
static void test_nesting_limit(void) {
  checkHasIncludeChain(1000, false, false);
  checkHasIncludeChain(3000, false, true);
  // Each level is an operand and an argument: two levels of the same limit.
  checkHasIncludeChain(500, true, false);
  checkHasIncludeChain(600, true, true);
  checkHasIncludeChain(600, false, false);
}

/// PP_stop() in the middle of the expression of an #if leaves no trace of it: in the next buffer
/// __has_include in text is an error, not an invocation. The state is set by hand, as reading the
/// expression would leave it.
static void test_stop_in_expression(void) {
  PPFixture f;
  initFixture(&f, false, s_files, NULL, "x\n");
  f.pp.directiveTokens_ = true;
  f.pp.condExpr_ = true;
  // The fixture stops the first buffer with PP_stop() before it starts the next one.
  const char *src = "__has_include(<a.h>)\n";
  PPFixture_startBuffer(&f, src, strlen(src), "next.c");
  TEST_ASSERT(!f.pp.directiveTokens_, "the tokens of a directive are no longer read");
  TEST_ASSERT(!f.pp.condExpr_, "the expression of an #if is no longer read");
  StringBuffer out, diags;
  StringBuffer_init(&out);
  StringBuffer_init(&diags);
  PPFixture_run(&f, &out);
  PPFixture_describeDiags(&f, false, &diags);
  TEST_ASSERT(strcmp(out.data, "__has_include ( < a . h > ) $") == 0, "left as it is");
  TEST_ASSERT(strcmp(diags.data, "error 1:1 " NOT_IN_DIRECTIVE) == 0, "the error");
  TEST_ASSERT(strcmp(f.includeLog.data, "") == 0, "nothing is asked");
  StringBuffer_done(&diags);
  StringBuffer_done(&out);
  PPFixture_done(&f);
}

/// Format the definition of \p name with PP_formatMacroDefinition() into \p out.
///
/// \param f The fixture.
/// \param name The NUL-terminated macro name.
/// \param out Receives the definition (initialized, must not be NULL).
/// \return what PP_formatMacroDefinition() returns.
static bool format(PPFixture *f, const char *name, StringBuffer *out) {
  return PP_formatMacroDefinition(
      &f->pp, StringTable_getString(&f->idents, StringRef_fromCString(name)), out);
}

/// The built-in names are not formatted; a #define of one is.
static void test_format(void) {
  PPFixture f;
  initFixture(&f, true, NULL, NULL, "#define __has_feature(x) 7\n");
  StringBuffer out;
  StringBuffer_init(&out);
  TEST_ASSERT(!format(&f, "__has_feature", &out), "__has_feature is not formatted");
  TEST_ASSERT(!format(&f, "__has_extension", &out), "__has_extension is not formatted");
  TEST_ASSERT(!format(&f, "__has_include", &out), "__has_include is not formatted");
  TEST_ASSERT(out.length == 0, "nothing is appended");
  PPFixture_run(&f, &out);
  TEST_ASSERT(out.length == 0, "the definition produces no output");
  TEST_ASSERT(format(&f, "__has_feature", &out), "the definition is formatted");
  if (strcmp(out.data, "__has_feature(x) 7") != 0)
    printf("  got '%s'\n", out.data);
  TEST_ASSERT(strcmp(out.data, "__has_feature(x) 7") == 0, "the definition as written");
  StringBuffer_clear(&out);
  TEST_ASSERT(!format(&f, "__has_extension", &out), "__has_extension is still built in");
  StringBuffer_done(&out);
  PPFixture_done(&f);
}

#ifndef NDEBUG
/// Call PP_setFeatures() after the first buffer was started.
static void setFeaturesStarted(void) {
  PPFixture f;
  PPFixture_init(&f, "");
  PP_setFeatures(&f.pp, s_features, COUNT_OF(s_features), s_extensions, COUNT_OF(s_extensions));
  PPFixture_done(&f);
}
#endif

/// The lists can be set only before the first buffer. The death test forks a process of its
/// own, so this function is not run in a forked child with a time limit.
static void test_set_features_checks(void) {
#ifndef NDEBUG
  TEST_ASSERT_ABORTS_WITH(
      setFeaturesStarted(),
      "the features can be set only before the first buffer",
      "PP_setFeatures() after PP_start()");
#endif
}

int test_pp_feature_tests_main(void) {
  printf("Running PP feature test macro tests...\n");
  PPFixture_runIsolated(test_table, "the table");
  PPFixture_runIsolated(test_spanning_lines, "an invocation that spans lines");
  PPFixture_runIsolated(test_included, "in an included file");
  PPFixture_runIsolated(test_has_include, "__has_include");
  PPFixture_runIsolated(test_format, "the definitions");
  PPFixture_runIsolated(test_nesting_limit, "the nesting limit of __has_include");
  PPFixture_runIsolated(test_stop_in_expression, "PP_stop() in the expression of an #if");
  test_set_features_checks();
  TEST_PASS();
  return 0;
}
