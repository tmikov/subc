/// \file test_pp_dump.c
/// Tests for the PP module: the list of the defined macros (PP_getMacroNames()) and the
/// formatting of a definition the way `clang -dM` prints it (PP_formatMacroDefinition()).
///
/// Every test function runs in a forked child (see PPFixture_runIsolated()).

#include "PPFixture.h"
#include "test_common.h"

#include <string.h>

/// A definition and how it is formatted.
typedef struct DumpRow {
  /// The NUL-terminated source that defines the macro.
  const char *src;
  /// The diagnostics it gives, described as PPFixture_describeDiags() does without ranges.
  const char *diags;
  /// The macro name.
  const char *name;
  /// The expected formatted definition.
  const char *formatted;
} DumpRow;

// clang-format off
/// The definitions, with what `clang -dM -E -undef` prints for them, without "#define ".
static const DumpRow s_rows[] = {
    {"#define A 1\n", "", "A", "A 1"},
    {"#define E\n", "", "E", "E "},
    {"#define F() x\n", "", "F", "F() x"},
    {"#define F(a,b) a+b\n", "", "F", "F(a,b) a+b"},
    {"#define F( a , b )   a   +  /* c */ b\n", "", "F", "F(a,b) a + b"},
    {"#define V(a, ...) a __VA_ARGS__\n", "", "V", "V(a,...) a __VA_ARGS__"},
    {"#define V(...) __VA_ARGS__\n", "", "V", "V(...) __VA_ARGS__"},
    {"#define G(x...) x\n", "", "G", "G(x...) x"},
    {"#define G(a, x...) a, ## x\n", "", "G", "G(a,x...) a, ## x"},
    {"#define S(x) #x\n", "", "S", "S(x) #x"},
    {"#define S(x) # x\n", "", "S", "S(x) # x"},
    {"#define C(a,b) a##b\n", "", "C", "C(a,b) a##b"},
    {"#define C(a,b) a ## b\n", "", "C", "C(a,b) a ## b"},
    {"#define STR \"a  b\" 'c'\n", "", "STR", "STR \"a  b\" 'c'"},
    {"#define X a\\\nb c\\\n d\n", "", "X", "X ab c d"},
    {"#define Y a /* m\n l */ b\n", "", "Y", "Y a b"},
    {"#define Z(x) %:x x%:%:x\n", "", "Z", "Z(x) %:x x%:%:x"},
    {"#define R1 2\n#undef R1\n#define R1 3\n", "", "R1", "R1 3"},
    {"#define H1 # x\n", "", "H1", "H1 # x"},
    {"#define H2 #x\n", "", "H2", "H2 #x"},
    {"#define HH # ## #\n", "", "HH", "HH # ## #"},
    {"#undef __FILE__\n#define __FILE__ myfile\n",
     "warning 1:8 undefining builtin macro / warning 2:9 redefining builtin macro",
     "__FILE__", "__FILE__ myfile"},
};
// clang-format on

/// Intern \p name as an identifier of the preprocessor of \p f.
///
/// \param f The fixture.
/// \param name The NUL-terminated identifier.
/// \return the identifier.
static UniqString *ident(PPFixture *f, const char *name) {
  return StringTable_getString(&f->idents, StringRef_fromCString(name));
}

/// Preprocess the rest of the buffer of \p f, which must produce no output, and check its
/// diagnostics; print the details on a mismatch.
///
/// \param f The fixture.
/// \param diags The expected diagnostics.
/// \return true if they match and there is no output.
static bool runDefinitions(PPFixture *f, const char *diags) {
  StringBuffer out, actual;
  StringBuffer_init(&out);
  StringBuffer_init(&actual);
  PPFixture_run(f, &out);
  PPFixture_describeDiags(f, false, &actual);
  bool ok = out.length == 0 && strcmp(actual.data, diags) == 0;
  if (!ok)
    printf("  output: '%s'\n  diags: '%s'\n  expected diags: '%s'\n", out.data, actual.data, diags);
  StringBuffer_done(&actual);
  StringBuffer_done(&out);
  return ok;
}

/// Format the macro \p name of the preprocessor of \p f.
///
/// \param f The fixture.
/// \param name The NUL-terminated macro name.
/// \param out Receives the formatted definition, appended (initialized, must not be NULL).
/// \return what PP_formatMacroDefinition() returns.
static bool format(PPFixture *f, const char *name, StringBuffer *out) {
  return PP_formatMacroDefinition(&f->pp, ident(f, name), out);
}

/// Each definition of the table is formatted as Clang prints it, and preprocessing `#define `
/// followed by the formatted text gives the same text again.
static void test_table(void) {
  unsigned failures = 0;
  for (size_t i = 0; i != COUNT_OF(s_rows); ++i) {
    const DumpRow *row = &s_rows[i];
    PPFixture f;
    PPFixture_init(&f, row->src);
    StringBuffer out;
    StringBuffer_init(&out);
    bool defined = runDefinitions(&f, row->diags);
    bool found = format(&f, row->name, &out);
    if (!defined || !found || strcmp(out.data, row->formatted) != 0) {
      printf(
          "FAIL: %s: got %s '%s', expected '%s'\n",
          row->name,
          found ? "true" : "false",
          out.data,
          row->formatted);
      ++failures;
    }
    PPFixture_done(&f);

    // The round trip: a second fresh preprocessor gets the formatted text as a definition.
    StringBuffer src;
    StringBuffer_init(&src);
    StringBuffer_appendSprintf(&src, "#define %s\n", row->formatted);
    PPFixture_init(&f, src.data);
    StringBuffer again;
    StringBuffer_init(&again);
    // Only a predefined name warns, once, at the name of the #define.
    const char *diags =
        strncmp(row->name, "__", 2) == 0 ? "warning 1:9 redefining builtin macro" : "";
    defined = runDefinitions(&f, diags);
    found = format(&f, row->name, &again);
    if (!defined || !found || strcmp(again.data, row->formatted) != 0) {
      printf("FAIL: round trip of '%s': got '%s'\n", row->formatted, again.data);
      ++failures;
    }
    PPFixture_done(&f);
    StringBuffer_done(&again);
    StringBuffer_done(&src);
    StringBuffer_done(&out);
  }
  TEST_ASSERT(failures == 0, "every definition is formatted as Clang prints it");
}

/// The predefined constants are formatted with their values; __FILE__, __LINE__, __DATE__ and
/// __TIME__ in their predefined meaning, a name that is not a macro and one that was undefined
/// are not formatted and append nothing.
static void test_predefined_and_undefined(void) {
  PPFixture f;
  PPFixture_init(&f, "#define U 1\n#undef U\n");
  TEST_ASSERT(runDefinitions(&f, ""), "the definitions produce nothing");

  static const char *const constants[][2] = {
      {"__STDC__", "__STDC__ 1"},
      {"__STDC_VERSION__", "__STDC_VERSION__ 201112L"},
      {"__STDC_HOSTED__", "__STDC_HOSTED__ 1"},
      {"__STDC_UTF_16__", "__STDC_UTF_16__ 1"},
      {"__STDC_UTF_32__", "__STDC_UTF_32__ 1"},
      {"__STDC_NO_ATOMICS__", "__STDC_NO_ATOMICS__ 1"},
  };
  StringBuffer out;
  StringBuffer_init(&out);
  for (size_t i = 0; i != COUNT_OF(constants); ++i) {
    StringBuffer_clear(&out);
    bool found = format(&f, constants[i][0], &out);
    if (!found || strcmp(out.data, constants[i][1]) != 0)
      printf("  %s: got '%s'\n", constants[i][0], out.data);
    TEST_ASSERT(found, "a predefined constant is formatted");
    TEST_ASSERT(strcmp(out.data, constants[i][1]) == 0, "a predefined constant is its value");
  }

  static const char *const absent[] = {
      "__FILE__", "__LINE__", "__DATE__", "__TIME__", "__STDC_NO_VLA__", "nothing", "U"};
  for (size_t i = 0; i != COUNT_OF(absent); ++i) {
    StringBuffer_clear(&out);
    StringBuffer_append(&out, "x");
    if (format(&f, absent[i], &out) || strcmp(out.data, "x") != 0)
      printf("  %s: got '%s'\n", absent[i], out.data);
    TEST_ASSERT(!format(&f, absent[i], &out), "the name is not formatted");
    TEST_ASSERT(strcmp(out.data, "x") == 0, "nothing is appended");
  }
  StringBuffer_done(&out);
  PPFixture_done(&f);
}

/// The names that PP_getMacroNames() gives, sorted and separated by single spaces.
///
/// \param f The fixture.
/// \param out Receives the names (initialized and empty, must not be NULL).
static void describeNames(PPFixture *f, StringBuffer *out) {
  SmallVoidVector names;
  SmallVoidVector_init(&names);
  PP_getMacroNames(&f->pp, &names);
  // A selection sort: the lists are short.
  for (size_t i = 0; i != names.size; ++i) {
    for (size_t j = i + 1; j != names.size; ++j) {
      UniqString *a = *SmallVoidVector_at(&names, i);
      UniqString *b = *SmallVoidVector_at(&names, j);
      if (strcmp(a->data, b->data) > 0) {
        *SmallVoidVector_at(&names, i) = (void *)b;
        *SmallVoidVector_at(&names, j) = (void *)a;
      }
    }
  }
  for (size_t i = 0; i != names.size; ++i) {
    if (i)
      StringBuffer_pushBack(out, ' ');
    StringBuffer_append(out, ((UniqString *)*SmallVoidVector_at(&names, i))->data);
  }
  SmallVoidVector_done(&names);
}

/// The predefined names, sorted.
#define PREDEFINED_NAMES                                                              \
  "__DATE__ __FILE__ __LINE__ __STDC_HOSTED__ __STDC_NO_ATOMICS__ __STDC_UTF_16__ "   \
  "__STDC_UTF_32__ __STDC_VERSION__ __STDC__ __TIME__ __has_attribute __has_builtin " \
  "__has_extension __has_feature __has_include"

/// A fresh preprocessor lists exactly the predefined macros; one that has run definitions lists
/// those that are still defined, each once.
static void test_names(void) {
  PPFixture f;
  PPFixture_init(&f, "");
  StringBuffer out;
  StringBuffer_init(&out);
  describeNames(&f, &out);
  if (strcmp(out.data, PREDEFINED_NAMES) != 0)
    printf("  got '%s'\n", out.data);
  TEST_ASSERT(strcmp(out.data, PREDEFINED_NAMES) == 0, "a fresh preprocessor: the predefined");
  PPFixture_done(&f);

  PPFixture_init(
      &f, "#define A 1\n#define B 2\n#undef A\n#define B 2\n#define __STDC__ 1\n#undef __TIME__\n");
  TEST_ASSERT(
      runDefinitions(
          &f, "warning 5:9 redefining builtin macro / warning 6:8 undefining builtin macro"),
      "the definitions produce nothing");
  StringBuffer_clear(&out);
  describeNames(&f, &out);
  static const char expected[] =
      "B __DATE__ __FILE__ __LINE__ __STDC_HOSTED__ __STDC_NO_ATOMICS__ __STDC_UTF_16__ "
      "__STDC_UTF_32__ __STDC_VERSION__ __STDC__ __has_attribute __has_builtin __has_extension "
      "__has_feature __has_include";
  if (strcmp(out.data, expected) != 0)
    printf("  got '%s'\n", out.data);
  TEST_ASSERT(strcmp(out.data, expected) == 0, "the defined names, each once");
  StringBuffer_done(&out);
  PPFixture_done(&f);
}

int test_pp_dump_main(void) {
  printf("Running PP macro listing tests...\n");
  PPFixture_runIsolated(test_table, "the formatted definitions");
  PPFixture_runIsolated(test_predefined_and_undefined, "predefined and undefined names");
  PPFixture_runIsolated(test_names, "the names of the defined macros");
  TEST_PASS();
  return 0;
}
