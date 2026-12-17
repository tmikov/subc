/// \file test_include_next.c
/// Tests for #include_next: the directive in the preprocessor, through the test handler of
/// PPFixture, and the search after the place of the including file in IncludeSearch, over the
/// in-memory file system MemFileAccess.
///
/// The preprocessor tests run in a forked child (see PPFixture_runIsolated()).

#include "test_common.h"

#include "PPFixture.h"
#include "SearchFixture.h"

#include <stdio.h>
#include <string.h>

// The directive

/// The text of a file guarded by G whose only directive inside the guard is #include_next.
#define G_TEXT "#ifndef G\n#define G\n#include_next <b.h>\n#endif\n"

// clang-format off
/// #include_next in the top-level buffer and in an included file.
static const IncludeRow s_rows[] = {
    {"top level", FILES(FILE_("a.h", "a\n")), "#include_next \"a.h\"\nm\n",
     "warning 1:2 #include_next in primary source file; will search from start of include path",
     "a $ m $", "F\"a.h\"@0 L1"},
    {"included", FILES(FILE_("a.h", "#include_next <b.h>\na\n"), FILE_("b.h", "b\n")),
     "#include \"a.h\"\n", "", "b $ a $", "F\"a.h\"@0 L1 N<b.h>@1 L2"},
    {"expanded operand", FILES(FILE_("a.h", "#define H \"b.h\"\n#include_next H\n"),
                               FILE_("b.h", "b\n")),
     "#include \"a.h\"\n", "", "b $", "F\"a.h\"@0 L1 N\"b.h\"@1 L2"},
    {"not found", FILES(FILE_("a.h", "#include_next <nope.h>\n")), "#include \"a.h\"\n",
     "fatal a.h:1:15 'nope.h' file not found", "", "F\"a.h\"@0 L1 N<nope.h>@1"},
    {"skipped group", FILES(FILE_("a.h", "#if 0\n#include_next <b.h>\n#endif\na\n"),
                            FILE_("b.h", "b\n")),
     "#include \"a.h\"\n", "", "a $", "F\"a.h\"@0 L1"},
    {"in macro arguments", FILES(FILE_("a.h", "#define ID(x) x\nID(1\n#include_next <b.h>\n2)\n"),
                                 FILE_("b.h", "b\n")),
     "#include \"a.h\"\n",
     "error a.h:3:2 embedding a #include_next directive within macro arguments is not supported / "
     "note a.h:2:1 expansion of macro 'ID' requested here",
     "1 2 $", "F\"a.h\"@0 L1"},
    {"inside a guard", FILES(FILE_("g.h", G_TEXT), FILE_("b.h", "b\n")),
     "#include \"g.h\"\n#include \"g.h\"\n", "", "b $", "F\"g.h\"@0 L1 N<b.h>@1 L2 F\"g.h\"@0"},
    {"extra tokens", FILES(FILE_("a.h", "#include_next <b.h> x\n"), FILE_("b.h", "b\n")),
     "#include \"a.h\"\n", "warning a.h:1:21 extra tokens at end of #include_next directive",
     "b $", "F\"a.h\"@0 L1 N<b.h>@1 L2"},
    {"extra expanded tokens", FILES(FILE_("a.h", "#define H \"b.h\" y\n#include_next H\n"),
                                    FILE_("b.h", "b\n")),
     "#include \"a.h\"\n",
     "warning a.h:2:15 extra tokens at end of #include_next directive / "
     "note a.h:1:17 expanded from macro 'H'",
     "b $", "F\"a.h\"@0 L1 N\"b.h\"@1 L2"},
};
// clang-format on

/// The cases of s_rows.
static void test_directive(void) {
  size_t failures = 0;
  for (size_t i = 0; i != COUNT_OF(s_rows); ++i)
    if (!checkIncludeRow(&s_rows[i], 0))
      ++failures;
  if (failures) {
    printf("  %zu of %zu cases failed\n", failures, COUNT_OF(s_rows));
    TEST_FAIL("unexpected results");
  }

  // The warning in the top-level buffer has a location and no range.
  PPFixture f;
  PPFixture_initWithFiles(&f, FILES(FILE_("a.h", "a\n")), "#include_next \"a.h\"\n");
  StringBuffer out, diags;
  StringBuffer_init(&out);
  StringBuffer_init(&diags);
  PPFixture_run(&f, &out);
  PPFixture_describeDiags(&f, true, &diags);
  if (strcmp(
          diags.data,
          "warning 1:2 #include_next in primary source file; will search from start of "
          "include path") != 0) {
    printf("  actual: '%s'\n", diags.data);
    TEST_FAIL("the warning has no range");
  }
  StringBuffer_done(&diags);
  StringBuffer_done(&out);
  PPFixture_done(&f);
}

// The search

/// Shorter names for the forms.
#define Q PP_INCLUDE_QUOTED
/// See Q.
#define A PP_INCLUDE_ANGLED
/// Shorter name for the flag.
#define NEXT PP_INCLUDE_FLAG_NEXT

/// Add the files of the search tests to the file system of \p f and start the search with the
/// main file src/main.c, without directories: n.h in q1, q2, a1, a2, s1, d1 and /abs; only.h in
/// q2, a2 and s1; src/n.h if \p srcN is true.
///
/// \param f The fixture.
/// \param srcN Whether src/n.h exists.
static void startFiles(SearchFixture *f, bool srcN) {
  static const char *const files[] = {
      "q1/n.h",
      "q2/n.h",
      "a1/n.h",
      "a2/n.h",
      "s1/n.h",
      "d1/n.h",
      "/abs/n.h",
      "q2/only.h",
      "a2/only.h",
      "s1/only.h",
      "src/main.c"};
  SearchFixture_init(f);
  for (size_t i = 0; i != COUNT_OF(files); ++i)
    MemFileAccess_addFile(&f->mfa, files[i], "");
  if (srcN)
    MemFileAccess_addFile(&f->mfa, "src/n.h", "");
  SearchFixture_start(f, "src/main.c");
}

/// startFiles() followed by the directories: quote q1, q2; angled a1, a2; system s1; after d1.
///
/// \param f The fixture.
/// \param srcN Whether src/n.h exists.
static void startNextTest(SearchFixture *f, bool srcN) {
  startFiles(f, srcN);
  SearchFixture_addDir(f, INCLUDE_DIR_QUOTE, "q1");
  SearchFixture_addDir(f, INCLUDE_DIR_QUOTE, "q2");
  SearchFixture_addDir(f, INCLUDE_DIR_ANGLED, "a1");
  SearchFixture_addDir(f, INCLUDE_DIR_ANGLED, "a2");
  SearchFixture_addDir(f, INCLUDE_DIR_SYSTEM, "s1");
  SearchFixture_addDir(f, INCLUDE_DIR_AFTER, "d1");
}

/// Check that a lookup with the flag finds \p expected (see checkFindWithFlags()); fail the test
/// otherwise.
///
/// \param row The name of the case.
/// \param f The fixture.
/// \param name The name between the delimiters.
/// \param form The form.
/// \param includer The handle of the including file, or 0.
/// \param expected The expected name of the result, or NULL.
/// \param isSystem The expected system mark.
/// \param file Receives the result, unless it is NULL.
static void expectNext(
    const char *row,
    SearchFixture *f,
    const char *name,
    PPIncludeForm form,
    uintptr_t includer,
    const char *expected,
    bool isSystem,
    PPIncludeFile *file) {
  TEST_ASSERT(
      checkFindWithFlags(row, f, name, form, includer, NEXT, expected, isSystem, file), row);
}

/// Like expectNext(), without the flag.
///
/// \param row The name of the case.
/// \param f The fixture.
/// \param name The name between the delimiters.
/// \param form The form.
/// \param includer The handle of the including file, or 0.
/// \param expected The expected name of the result.
/// \param isSystem The expected system mark.
/// \param file Receives the result, unless it is NULL.
static void expectFind(
    const char *row,
    SearchFixture *f,
    const char *name,
    PPIncludeForm form,
    uintptr_t includer,
    const char *expected,
    bool isSystem,
    PPIncludeFile *file) {
  TEST_ASSERT(checkFind(row, f, name, form, includer, expected, isSystem, file), row);
}

/// The search after the place of the including file, in every group and position, with both
/// forms.
static void test_search_places(void) {
  printf("Testing the search after the place of the including file...\n");
  SearchFixture f;
  PPIncludeFile q1, q2, a1, a2, s1, d1, only, file, afterQ2;
  startNextTest(&f, false);

  expectFind("q1", &f, "n.h", Q, 0, "q1/n.h", false, &q1);
  expectNext("q1 quoted", &f, "n.h", Q, q1.handle, "q2/n.h", false, &q2);
  expectNext("q1 angled: the place counts", &f, "n.h", A, q1.handle, "q2/n.h", false, &file);
  TEST_ASSERT(file.handle == q2.handle, "one record for q2/n.h");
  expectNext("q2 quoted", &f, "n.h", Q, q2.handle, "a1/n.h", false, &afterQ2);

  expectFind("a1", &f, "n.h", A, 0, "a1/n.h", false, &a1);
  TEST_ASSERT(afterQ2.handle == a1.handle, "one record for a1/n.h");
  expectNext("a1 angled", &f, "n.h", A, a1.handle, "a2/n.h", false, &a2);
  expectNext("a2 quoted", &f, "n.h", Q, a2.handle, "s1/n.h", true, &s1);
  expectNext("s1 angled", &f, "n.h", A, s1.handle, "d1/n.h", true, &d1);
  expectNext("d1 angled", &f, "n.h", A, d1.handle, NULL, false, NULL);

  expectNext("a1 only.h", &f, "only.h", A, a1.handle, "a2/only.h", false, &only);
  expectNext("a2 only.h", &f, "only.h", A, only.handle, "s1/only.h", true, NULL);

  // The result is that of an ordinary find of the same path and place.
  expectFind("ordinary only.h", &f, "only.h", A, 0, "a2/only.h", false, &file);
  TEST_ASSERT(
      file.handle == only.handle && file.identity == only.identity &&
          StringRef_equals(file.name, only.name) && file.isSystem == only.isSystem,
      "the result of an ordinary find");

  expectNext("absolute name", &f, "/abs/n.h", Q, a1.handle, "/abs/n.h", false, NULL);
  expectNext("no includer", &f, "n.h", A, 0, "q1/n.h", false, &file);
  TEST_ASSERT(file.handle == q1.handle, "the record of q1/n.h");
  SearchFixture_done(&f);
}

/// The search from a file without a place: found next to its includer or by an absolute name.
static void test_search_no_place(void) {
  printf("Testing the search from a file without a place...\n");
  SearchFixture f;
  PPIncludeFile src, abs, viaList;

  startNextTest(&f, true);
  expectFind("src/n.h", &f, "n.h", Q, f.main, "src/n.h", false, &src);
  expectNext("src/n.h quoted", &f, "n.h", Q, src.handle, "q1/n.h", false, NULL);
  expectNext("src/n.h angled", &f, "n.h", A, src.handle, "q1/n.h", false, NULL);
  SearchFixture_done(&f);

  startNextTest(&f, false);
  expectFind("/abs/n.h", &f, "/abs/n.h", Q, f.main, "/abs/n.h", false, &abs);
  expectNext("/abs/n.h quoted", &f, "n.h", Q, abs.handle, "q1/n.h", false, NULL);
  SearchFixture_done(&f);

  // The same file is reached again through a list that has its directory.
  startFiles(&f, false);
  SearchFixture_addDir(&f, INCLUDE_DIR_ANGLED, "/abs");
  SearchFixture_addDir(&f, INCLUDE_DIR_ANGLED, "a1");
  expectFind("/abs/n.h", &f, "/abs/n.h", Q, f.main, "/abs/n.h", false, &abs);
  expectNext("/abs listed", &f, "n.h", Q, abs.handle, "/abs/n.h", false, &viaList);
  TEST_ASSERT(viaList.handle != abs.handle, "another record: the place of the angled /abs");
  TEST_ASSERT(viaList.identity == abs.identity, "the same file");
  expectNext("after /abs", &f, "n.h", Q, viaList.handle, "a1/n.h", false, NULL);
  SearchFixture_done(&f);
}

/// The search after a place, with duplicate directories in the lists.
static void test_search_duplicates(void) {
  printf("Testing the search with duplicate directories...\n");
  SearchFixture f;
  PPIncludeFile first, file, again;

  // A duplicate in the quote group is removed.
  startFiles(&f, false);
  SearchFixture_addDir(&f, INCLUDE_DIR_QUOTE, "q1");
  SearchFixture_addDir(&f, INCLUDE_DIR_QUOTE, "q1");
  SearchFixture_addDir(&f, INCLUDE_DIR_QUOTE, "q2");
  expectFind("q1 dup", &f, "n.h", Q, 0, "q1/n.h", false, &first);
  expectNext("after q1 dup", &f, "n.h", Q, first.handle, "q2/n.h", false, NULL);
  SearchFixture_done(&f);

  // The same directory in the quote and the angled group: both are kept.
  startFiles(&f, false);
  MemFileAccess_addFile(&f.mfa, "x/n.h", "");
  SearchFixture_addDir(&f, INCLUDE_DIR_QUOTE, "x");
  SearchFixture_addDir(&f, INCLUDE_DIR_QUOTE, "q2");
  SearchFixture_addDir(&f, INCLUDE_DIR_ANGLED, "x");
  SearchFixture_addDir(&f, INCLUDE_DIR_ANGLED, "a2");
  expectFind("x quote", &f, "n.h", Q, 0, "x/n.h", false, &first);
  expectNext("after x quote", &f, "n.h", Q, first.handle, "q2/n.h", false, &file);
  expectNext("after q2", &f, "n.h", Q, file.handle, "x/n.h", false, &again);
  TEST_ASSERT(again.handle != first.handle, "x/n.h at the angled place has another handle");
  TEST_ASSERT(again.identity == first.identity, "x/n.h is the same file");
  expectNext("after x angled", &f, "n.h", Q, again.handle, "a2/n.h", false, NULL);
  SearchFixture_done(&f);
}

int test_include_next_main(void) {
  printf("Running #include_next tests...\n");
  PPFixture_runIsolated(test_directive, "the directive");
  test_search_places();
  test_search_no_place();
  test_search_duplicates();
  TEST_PASS();
  return 0;
}
