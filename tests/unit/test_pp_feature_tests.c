/// \file test_pp_feature_tests.c
/// Tests for the PP module: the built-in function-like macros __has_feature, __has_extension,
/// __has_builtin, __has_attribute and __has_include, the names the first four answer 1 for
/// (PP_setFeatures()), the files the last one asks the include handler for, their operands, their
/// errors, and #define and #undef of them.
///
/// Every test function runs in a forked child (see PPFixture_runIsolated()), except the death
/// test, which forks one of its own.

#include "PPFixture.h"
#include "PPInternal.h"
#include "test_common.h"

#include <string.h>

/// The features of a case that has the lists.
static const StringRef s_features[] = {{"alpha", 5}, {"c_alignas", 9}};
/// The extensions of a case that has the lists.
static const StringRef s_extensions[] = {{"beta", 4}};
/// The built-in functions of a case that has the lists.
static const StringRef s_builtins[] = {
    {"__builtin_expect", 16},
    {"__is_target_os", 14},
    {"__odd__", 7}};
/// The attributes of a case that has the lists.
static const StringRef s_attributes[] = {{"noreturn", 8}, {"swift_name", 10}};
/// The four lists of a case that has them.
static const PPFeatureLists s_lists = {
    .features = s_features,
    .featureCount = COUNT_OF(s_features),
    .extensions = s_extensions,
    .extensionCount = COUNT_OF(s_extensions),
    .builtins = s_builtins,
    .builtinCount = COUNT_OF(s_builtins),
    .attributes = s_attributes,
    .attributeCount = COUNT_OF(s_attributes),
};

/// A case of the feature tests: the lists, the definitions, the source and what it gives.
typedef struct FeatureRow {
  /// The name of the case, for the messages.
  const char *name;
  /// Whether the preprocessor is given the lists: the features `alpha` and `c_alignas`, the
  /// extension `beta`, the built-in functions `__builtin_expect`, `__is_target_os` and `__odd__`
  /// and the attributes `noreturn` and `swift_name`; without them every list is empty.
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

/// The five lines of a conditional that gives `yes` if \p expr is true and `no` otherwise.
#define YES_NO(expr) "#if " expr "\nyes\n#else\nno\n#endif\n"

/// A function-like macro of two parameters, for the errors of its invocations.
#define DEF_F "#define F(a,b) a\n"
/// The diagnostics of an invocation of the `F` of DEF_F with too few arguments, after the location.
#define F_FEW                                                       \
  "too few arguments provided to function-like macro invocation / " \
  "note defs.cF(a,b) a macro 'F' defined here"
/// The diagnostics of an invocation of the `F` of DEF_F with too many arguments, after the
/// location.
#define F_MANY                                                       \
  "too many arguments provided to function-like macro invocation / " \
  "note defs.cF(a,b) a macro 'F' defined here"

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
    // __has_builtin and __has_attribute.
    {"lookup in the built-in functions", true, NULL,
     "__has_builtin(__builtin_expect) __has_builtin(__builtin_trap) __has_builtin(alpha) "
     "__has_builtin(noreturn)\n",
     "", "1 0 0 0 $"},
    {"a built-in function as written", true, NULL,
     "__has_builtin(__odd__) __has_builtin(odd) __has_builtin(____builtin_expect__)\n", "",
     "1 0 0 $"},
    {"lookup in the attributes", true, NULL,
     "__has_attribute(noreturn) __has_attribute(__noreturn__) __has_attribute(__noreturn) "
     "__has_attribute(packed) __has_attribute(alpha) __has_attribute(__builtin_expect)\n",
     "", "1 1 0 0 0 0 $"},
    {"the features do not have the others", true, NULL,
     "__has_feature(noreturn) __has_feature(__builtin_expect) __has_extension(swift_name)\n", "",
     "0 0 0 $"},
    {"no lists, built-in functions and attributes", false, NULL,
     "__has_builtin(__builtin_expect) __has_attribute(noreturn)\n", "", "0 0 $"},
    {"the operand of __has_attribute is expanded", true,
     "#define noreturn nope\n#define __builtin_expect nope\n",
     "__has_attribute(noreturn) __has_attribute(__noreturn__) __has_builtin(__builtin_expect)\n",
     "", "0 1 1 $"},
    {"what the operand of __has_attribute expands to", true,
     "#define A noreturn\n#define F(x) x\n#define E\n",
     "__has_attribute(A) __has_attribute(F(noreturn)) __has_attribute(E noreturn E) "
     "__has_builtin(A)\n",
     "", "1 1 1 0 $"},
    {"the others do not have the extensions", true, NULL,
     "__has_builtin(beta) __has_attribute(beta) __has_extension(__builtin_expect) "
     "__has_extension(noreturn)\n",
     "", "0 0 0 0 $"},
    {"__has_attribute: an operand that expands to nothing", true, NULL,
     "#define E\n__has_attribute(E) + 1\n",
     "error 2:18 too few arguments provided to function-like macro invocation", "0 + 1 $"},
    {"__has_attribute: an operand that expands to two tokens", true, NULL,
     "#define TWO noreturn x\n__has_attribute(TWO) + 1\n",
     "error 2:17 missing ')' after 'noreturn' / note 1:22 expanded from macro 'TWO' / "
     "note 2:16 to match this '('",
     "0 + 1 $"},
    // The inner invocation gives 1, which is no identifier.
    {"__has_attribute: a feature test in the operand", true, NULL,
     "__has_attribute(__has_attribute(noreturn)) + 1\n",
     "error 1:17 builtin feature check macro requires a parenthesized identifier / "
     "note <scratch space>1 expanded from here",
     "0 + 1 $"},
    {"__has_attribute in #if without lists", false, NULL,
     "#if __has_attribute(swift_name)\nyes\n#else\nno\n#endif\n", "", "no $"},
    {"__has_builtin under defined", true, NULL,
     "#define ENV 270200\n#ifndef M\n#if defined(__has_builtin)\n#if __has_builtin(nosuch)\n"
     "#define M 1\n#elif ENV\n#define M ENV\n#endif\n#endif\n#endif\nM\n",
     "", "270200 $"},
    {"the fallback of the headers, __has_builtin and __has_attribute", true, NULL,
     "#ifndef __has_builtin\n#define __has_builtin(x) 0\n#endif\n"
     "#ifndef __has_attribute\n#define __has_attribute(x) 0\n#endif\n"
     "__has_builtin(__builtin_expect) __has_attribute(noreturn)\n",
     "", "1 1 $"},
    {"__has_builtin named by a macro", true, NULL,
     "#ifdef __has_builtin\n#define G(n) __has_builtin(n)\n#else\n#define G(n) 0\n#endif\n"
     "G(__builtin_expect) G(zz)\n",
     "", "1 0 $"},
    {"defined, __has_builtin and __has_attribute", true, NULL,
     "#if defined(__has_builtin) && defined __has_attribute\na\n#endif\n", "", "a $"},
    {"__has_attribute stringized", true, "#define S(x) #x\n#define T(x) S(x)\n",
     "S(__has_attribute(noreturn)) T(__has_attribute(noreturn))\n", "",
     "\"__has_attribute(noreturn)\" \"1\" $"},
    // An error of macro expansion in the operand gives 0, even if what is left is an attribute.
    {"__has_attribute: too few arguments in the operand", true, DEF_F,
     "__has_attribute(F() noreturn) tail\n", "error 1:19 " F_FEW, "0 tail $"},
    {"__has_attribute: too many arguments in the operand", true, DEF_F,
     "__has_attribute(F(1,2,3) noreturn) tail\n", "error 1:23 " F_MANY, "0 tail $"},
    {"__has_attribute: an error of expansion after the identifier", true, DEF_F,
     "__has_attribute(noreturn F()) tail\n", "error 1:28 " F_FEW, "0 tail $"},
    {"#if, __has_attribute: too few arguments in the operand", true, DEF_F,
     YES_NO("__has_attribute(F() noreturn)"), "error 1:23 " F_FEW, "no $"},
    // So does one in a directive among the lines of the invocation, for every feature test.
    {"__has_attribute: an error of expansion in a directive among the lines", true, DEF_F,
     "__has_attribute(\n#if F()\n#endif\nnoreturn) tail\n", "error 2:7 " F_FEW " / error 2:8 expected value in expression", "0 tail $"},
    {"__has_feature: an error of expansion in a directive among the lines", true, DEF_F,
     "__has_feature(\n#if F()\n#endif\nalpha) tail\n", "error 2:7 " F_FEW " / error 2:8 expected value in expression", "0 tail $"},
    // An error before the invocation does not count.
    {"__has_attribute: an error of expansion before the invocation", true, DEF_F,
     "F() __has_attribute(noreturn) __has_attribute(F() noreturn) __has_attribute(noreturn)\n",
     "error 1:3 " F_FEW " / error 1:49 " F_FEW, "1 0 1 $"},
    // F takes the ')' of the invocation.
    {"__has_attribute: the ')' taken by an invocation in the operand", true, DEF_F,
     "__has_attribute(F(noreturn)",
     "error 1:27 " F_FEW " / error 1:1 unterminated function-like macro invocation", "0"},
    // The end of the input in an operand that is macro-expanded.
    {"#if, __has_attribute: the end of the line after '('", true, NULL,
     YES_NO("__has_attribute("), "error 1:5 unterminated function-like macro invocation",
     "no $"},
    {"__has_attribute: the end of the file after '('", true, NULL, "x __has_attribute(",
     "error 1:3 unterminated function-like macro invocation", "x 0"},
    {"__has_attribute: the end of the file after the identifier", true, NULL,
     "x __has_attribute(noreturn", "error 1:3 unterminated function-like macro invocation",
     "x 0"},
    // The end of the argument that holds the invocation has no location.
    {"__has_attribute: the end of an argument after the identifier", true,
     "#define HA __has_attribute(\n#define ID(x) x\n", "ID(HA noreturn) + 1\n",
     "error 1:4 unterminated function-like macro invocation / "
     "note defs.c__has_attribute expanded from macro 'HA'",
     "0 + 1 $"},
    // The test of the headers of the macOS SDK.
    {"defined and __has_builtin(__is_target_os)", true, NULL,
     YES_NO("defined(__has_builtin) && __has_builtin(__is_target_os)")
     YES_NO("defined(__has_builtin) && __has_builtin(__is_target_environment)"),
     "", "yes $ no $"},
    {"__has_builtin: no '('", true, NULL, "int b = __has_builtin;\n",
     "error 1:22 missing '(' after '__has_builtin'", "int b = 0 ; $"},
    {"__has_attribute: a number", true, NULL, "__has_attribute(1) + 1\n",
     "error 1:17 builtin feature check macro requires a parenthesized identifier", "0 + 1 $"},
    {"__has_builtin: nested parentheses", true, NULL, "__has_builtin((x)) + 1\n",
     "error 1:15 nested parentheses not permitted in '__has_builtin'", "0 + 1 $"},
    {"__has_attribute: a token after the identifier", true, NULL,
     "__has_attribute(noreturn x) + 1\n",
     "error 1:26 missing ')' after 'noreturn' / note 1:16 to match this '('", "0 + 1 $"},
    {"#if, __has_builtin without an operand", true, NULL,
     "#if !__has_builtin()\nyes\n#else\nno\n#endif\n",
     "error 1:20 too few arguments provided to function-like macro invocation", "no $"},
    {"#define __has_attribute", true, NULL,
     "#define __has_attribute(x) 7\n__has_attribute(noreturn)\n",
     "warning 1:9 redefining builtin macro", "7 $"},
    {"#undef __has_builtin, then #if", true, NULL,
     "#undef __has_builtin\n#ifdef __has_builtin\na\n#endif\n#if __has_builtin(x)\n#endif\n",
     "warning 1:8 undefining builtin macro / "
     "error 5:5 function-like macro '__has_builtin' is not defined",
     ""},
};
// clang-format on

/// Initialize \p f with a preprocessor given the lists of a case (unless \p lists is false) and
/// \p files (unless it is NULL), that has run \p defs (unless it is NULL) as "defs.c" and is
/// started on \p src as "test.c".
///
/// \param f The fixture.
/// \param lists Whether to give the lists.
/// \param files The files, ending with an entry whose name is NULL, or NULL.
/// \param defs The NUL-terminated definitions, or NULL.
/// \param src The NUL-terminated source.
static void
initFixture(PPFixture *f, bool lists, const PPTestFile *files, const char *defs, const char *src) {
  PPFixture_initUnstarted(f);
  if (lists)
    PP_setFeatures(&f->pp, &s_lists);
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
/// \param lists Whether to give the lists.
/// \param files The files, ending with an entry whose name is NULL, or NULL.
/// \param defs The NUL-terminated definitions, or NULL.
/// \param src The NUL-terminated source.
/// \param diags The expected diagnostics.
/// \param output The expected output.
/// \param log The expected log of the include handler (see PPFixture::includeLog), or NULL if it
///   is not checked.
/// \return true if the output, the diagnostics and the log are the expected ones and the depth of
///   the operands and arguments (PP::argDepth_) is back to 0; otherwise the details have been
///   printed.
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
  // Every level of operands and arguments entered has been left.
  bool ok = strcmp(out.data, output) == 0 && strcmp(actual.data, diags) == 0 &&
      (!log || strcmp(f.includeLog.data, log) == 0) && f.pp.argDepth_ == 0;
  if (!ok) {
    printf(
        "  %s: source:\n%s\n  expected output: '%s'\n  actual:          '%s'\n"
        "  expected diagnostics: '%s'\n  actual:               '%s'\n"
        "  expected log: '%s'\n  actual:       '%s'\n  depth at the end: %u\n",
        name,
        src,
        output,
        out.data,
        diags,
        actual.data,
        log ? log : "(not checked)",
        f.includeLog.data,
        f.pp.argDepth_);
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
    {"a macro that gives a prefixed string", s_files, "#define H u\"a.h\"\n",
     YES_NO("__has_include(H)"),
     "error 1:19 expected \"FILENAME\" or <FILENAME> / note defs.cu\"a.h\" expanded from macro 'H'",
     "no $", ""},
    {"prefixed strings", s_files, NULL,
     YES_NO("__has_include(L\"a.h\") || __has_include(u8\"a.h\") || __has_include(U\"a.h\")"),
     "error 1:19 expected \"FILENAME\" or <FILENAME> / "
     "error 1:44 expected \"FILENAME\" or <FILENAME> / "
     "error 1:70 expected \"FILENAME\" or <FILENAME>", "no $", ""},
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
    // An error of macro expansion in the operand gives 0 before the handler is asked.
    {"too few arguments in the operand", s_files, DEF_F, YES_NO("__has_include(F() \"a.h\")"),
     "error 1:21 " F_FEW, "no $", ""},
    {"too many arguments in the operand", s_files, DEF_F, YES_NO("__has_include(F(1,2,3) <a.h>)"),
     "error 1:25 " F_MANY, "no $", ""},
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
/// through macro arguments, which count together: up to the limit exactly they give their values,
/// and past it they are reported instead of overflowing the stack.
static void test_nesting_limit(void) {
  checkHasIncludeChain(PP_MAX_ARG_DEPTH - 1, false, false);
  checkHasIncludeChain(PP_MAX_ARG_DEPTH, false, true);
  checkHasIncludeChain(3000, false, true);
  // Each level is an operand and an argument: two levels of the same limit.
  checkHasIncludeChain(PP_MAX_ARG_DEPTH / 2 - 1, true, false);
  checkHasIncludeChain(PP_MAX_ARG_DEPTH / 2, true, true);
  checkHasIncludeChain(600, false, false);
}

/// Run a chain of \p depth invocations of __has_attribute, each in the operand of the next: `N0`
/// is `noreturn`, an attribute, and `Nk` is `__has_attribute(Nk-1)`, or, if \p throughArg,
/// `__has_attribute(ID(Nk-1))`, where the operand is also the argument of `ID`. The text is
/// `N<depth>`: with `ID`, every operand of __has_attribute is read at an even depth and every
/// argument is expanded at an odd one, so that the limit is reached by an operand.
///
/// \param f The fixture, initialized by this function.
/// \param depth The number of invocations.
/// \param throughArg Whether each operand is also a macro argument.
/// \param out Receives the output (initialized).
static void runHasAttributeChain(PPFixture *f, unsigned depth, bool throughArg, StringBuffer *out) {
  StringBuffer defs, src;
  StringBuffer_init(&defs);
  StringBuffer_init(&src);
  StringBuffer_append(&defs, "#define ID(x) x\n#define N0 noreturn\n");
  for (unsigned k = 1; k <= depth; ++k) {
    StringBuffer_appendSprintf(
        &defs,
        throughArg ? "#define N%u __has_attribute(ID(N%u))\n"
                   : "#define N%u __has_attribute(N%u)\n",
        k,
        k - 1);
  }
  StringBuffer_appendSprintf(&src, "N%u\n", depth);
  initFixture(f, true, NULL, defs.data, src.data);
  PPFixture_run(f, out);
  StringBuffer_done(&src);
  StringBuffer_done(&defs);
}

/// Invocations of __has_attribute nested in the operands of each other: each one whose operand
/// has become a number reports it, up to the limit exactly, and past the limit, which nested
/// macro arguments share, the nesting is reported instead of overflowing the stack.
static void test_has_attribute_nesting(void) {
  PPFixture f;
  StringBuffer out, diags;
  StringBuffer_init(&out);
  StringBuffer_init(&diags);

  runHasAttributeChain(&f, 1, false, &out);
  TEST_ASSERT(strcmp(out.data, "1 $") == 0, "one level gives 1");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 0, "one level: no diagnostic");
  PPFixture_done(&f);

  // N2 rejects the 1 of N1, N3 the 0 of N2.
  StringBuffer_clear(&out);
  runHasAttributeChain(&f, 3, false, &out);
  bool twoErrors = TestSourceMgr_hasExactlyNErrors(&f.tsm, 2);
  if (strcmp(out.data, "0 $") != 0 || !twoErrors) {
    PPFixture_describeDiags(&f, false, &diags);
    printf("  depth 3: '%s': %s\n", out.data, diags.data);
  }
  TEST_ASSERT(strcmp(out.data, "0 $") == 0, "three levels give 0");
  TEST_ASSERT(twoErrors, "three levels: two errors");
  TEST_ASSERT(
      TestSourceMgr_hasErrorContaining(
          &f.tsm, "builtin feature check macro requires a parenthesized identifier"),
      "three levels: the error");
  PPFixture_done(&f);

  // The deepest nesting allowed: the innermost invocation, the last of PP_MAX_ARG_DEPTH, reads its
  // operand at the limit; each of the others rejects the number of the one inside it.
  StringBuffer_clear(&out);
  runHasAttributeChain(&f, PP_MAX_ARG_DEPTH, false, &out);
  bool allRejected = TestSourceMgr_hasExactlyNErrors(&f.tsm, PP_MAX_ARG_DEPTH - 1);
  bool tooDeepReported = TestSourceMgr_hasErrorContaining(&f.tsm, "nested too deeply");
  printf("  depth %u: '%s'\n", PP_MAX_ARG_DEPTH, out.data);
  TEST_ASSERT(strcmp(out.data, "0 $") == 0, "at the limit: 0");
  TEST_ASSERT(allRejected, "at the limit: each operand but the innermost is rejected");
  TEST_ASSERT(!tooDeepReported, "at the limit: not nested too deeply");
  PPFixture_done(&f);

  static const struct {
    unsigned depth;
    bool throughArg;
  } tooDeep[] = {{PP_MAX_ARG_DEPTH + 1, false}, {3000, false}, {600, true}};
  for (size_t i = 0; i != COUNT_OF(tooDeep); ++i) {
    StringBuffer_clear(&out);
    runHasAttributeChain(&f, tooDeep[i].depth, tooDeep[i].throughArg, &out);
    printf(
        "  depth %u%s: '%s'\n",
        tooDeep[i].depth,
        tooDeep[i].throughArg ? " through arguments" : "",
        out.data);
    TEST_ASSERT(strcmp(out.data, "0 $") == 0, "too deep: 0");
    TEST_ASSERT(
        TestSourceMgr_hasErrorContaining(
            &f.tsm, "operands of '__has_attribute' nested too deeply (the limit is 1024)"),
        "too deep: the error");
    PPFixture_done(&f);
  }
  StringBuffer_done(&diags);
  StringBuffer_done(&out);
}

/// PP_setFeatures() copies the structure: the lists answer after it has been overwritten.
static void test_set_features_copies(void) {
  PPFixture f;
  PPFixture_initUnstarted(&f);
  PPFeatureLists lists = s_lists;
  PP_setFeatures(&f.pp, &lists);
  memset(&lists, 0, sizeof(lists));
  const char *src =
      "__has_feature(alpha) __has_extension(beta) __has_builtin(__builtin_expect) "
      "__has_attribute(noreturn)\n";
  PPFixture_startBuffer(&f, src, strlen(src), "test.c");
  StringBuffer out;
  StringBuffer_init(&out);
  PPFixture_run(&f, &out);
  if (strcmp(out.data, "1 1 1 1 $") != 0)
    printf("  got '%s'\n", out.data);
  TEST_ASSERT(strcmp(out.data, "1 1 1 1 $") == 0, "every list answers");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 0, "no diagnostic");
  StringBuffer_done(&out);
  PPFixture_done(&f);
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
  TEST_ASSERT(!format(&f, "__has_builtin", &out), "__has_builtin is not formatted");
  TEST_ASSERT(!format(&f, "__has_attribute", &out), "__has_attribute is not formatted");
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
  PP_setFeatures(&f.pp, &s_lists);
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
  PPFixture_runIsolated(test_has_attribute_nesting, "the nesting of __has_attribute");
  PPFixture_runIsolated(test_set_features_copies, "PP_setFeatures() copies the lists");
  PPFixture_runIsolated(test_stop_in_expression, "PP_stop() in the expression of an #if");
  test_set_features_checks();
  TEST_PASS();
  return 0;
}
