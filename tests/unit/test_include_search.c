/// \file test_include_search.c
/// Tests for IncludeSearch, over the in-memory file system MemFileAccess, which is tested here
/// too.

#include "test_common.h"

#include "IncludeSearch.h"
#include "MemFileAccess.h"
#include "PP.h"
#include "StringBuffer.h"
#include "xmalloc.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/// An IncludeSearch over a MemFileAccess, with its handler.
typedef struct SearchFixture {
  /// The file system; the test fills it in before SearchFixture_start().
  MemFileAccess mfa;
  /// The search, after SearchFixture_start().
  IncludeSearch is;
  /// The handler of \c is.
  PPIncludeHandler handler;
  /// The handle of the main file, or 0 if there is none.
  uintptr_t main;
} SearchFixture;

/// Initialize the file system of \p f; the search is not initialized yet.
///
/// \param f The fixture.
static void SearchFixture_init(SearchFixture *f) {
  MemFileAccess_init(&f->mfa);
  f->main = 0;
}

/// Initialize the search of \p f over its file system, and make \p mainPath its main file.
///
/// \param f The fixture.
/// \param mainPath The path of the main file, or NULL for none.
static void SearchFixture_start(SearchFixture *f, const char *mainPath) {
  FileAccess fa;
  MemFileAccess_getFileAccess(&f->mfa, &fa);
  IncludeSearch_init(&f->is, &fa);
  IncludeSearch_getHandler(&f->is, &f->handler);
  if (mainPath)
    f->main = IncludeSearch_addMainFile(&f->is, StringRef_fromCString(mainPath));
}

/// Add a directory to the search of \p f.
///
/// \param f The fixture.
/// \param group The group.
/// \param path The path.
static void SearchFixture_addDir(SearchFixture *f, IncludeDirGroup group, const char *path) {
  IncludeSearch_addDir(&f->is, group, StringRef_fromCString(path));
}

/// Release \p f.
///
/// \param f The fixture.
static void SearchFixture_done(SearchFixture *f) {
  IncludeSearch_done(&f->is);
  MemFileAccess_done(&f->mfa);
}

/// Call the handler's find().
///
/// \param f The fixture.
/// \param name The name between the delimiters.
/// \param form The form.
/// \param includer The handle of the including file, or 0.
/// \param file Receives the result.
/// \return what find() returns.
static bool SearchFixture_find(
    SearchFixture *f,
    const char *name,
    PPIncludeForm form,
    uintptr_t includer,
    PPIncludeFile *file) {
  return f->handler.find(f->handler.context, StringRef_fromCString(name), form, includer, 0, file);
}

/// Check that find() of \p name finds \p expected, with the system mark \p isSystem, or that it
/// finds nothing if \p expected is NULL; print the details on a mismatch.
///
/// \param row The name of the case.
/// \param f The fixture.
/// \param name The name between the delimiters.
/// \param form The form.
/// \param includer The handle of the including file, or 0.
/// \param expected The expected name of the result, or NULL.
/// \param isSystem The expected system mark.
/// \param file Receives the result, unless it is NULL.
/// \return true if the result is as expected.
static bool checkFind(
    const char *row,
    SearchFixture *f,
    const char *name,
    PPIncludeForm form,
    uintptr_t includer,
    const char *expected,
    bool isSystem,
    PPIncludeFile *file) {
  PPIncludeFile tmp;
  if (!file)
    file = &tmp;
  bool found = SearchFixture_find(f, name, form, includer, file);
  if (!expected) {
    if (!found)
      return true;
    printf(
        "  %s: %s: expected not found, found '%.*s'\n",
        row,
        name,
        (int)file->name.length,
        file->name.data);
    return false;
  }
  if (!found) {
    printf("  %s: %s: expected '%s', not found\n", row, name, expected);
    return false;
  }
  if (!StringRef_equals(file->name, StringRef_fromCString(expected)) ||
      file->isSystem != isSystem || file->handle == 0 || file->identity == 0 ||
      file->identity == UINTPTR_MAX) {
    printf(
        "  %s: %s: expected '%s' system %d, found '%.*s' system %d handle %ju identity %ju\n",
        row,
        name,
        expected,
        isSystem,
        (int)file->name.length,
        file->name.data,
        file->isSystem,
        (uintmax_t)file->handle,
        (uintmax_t)file->identity);
    return false;
  }
  return true;
}

// MemFileAccess

/// Kinds, the identity of an alias, the unreadable reason, the counters, a copy per read.
static void test_mem_file_access(void) {
  printf("Testing MemFileAccess...\n");
  MemFileAccess mfa;
  MemFileAccess_init(&mfa);
  MemFileAccess_addFile(&mfa, "d/e/f.h", "text");
  MemFileAccess_addDir(&mfa, "g");
  MemFileAccess_addDir(&mfa, "d");
  MemFileAccess_addAlias(&mfa, "x/alias.h", "d/e/f.h");
  MemFileAccess_addFile(&mfa, "locked.h", "secret");
  MemFileAccess_setUnreadable(&mfa, "locked.h", "Permission denied");
  FileAccess fa;
  MemFileAccess_getFileAccess(&mfa, &fa);

  FileStatus st, st2;
  TEST_ASSERT(fa.status(fa.context, "d/e/f.h", &st), "a file exists");
  TEST_ASSERT(st.kind == FILE_KIND_REGULAR, "a file is regular");
  TEST_ASSERT(fa.status(fa.context, "d/e", &st), "a parent exists");
  TEST_ASSERT(st.kind == FILE_KIND_DIRECTORY, "a parent is a directory");
  TEST_ASSERT(fa.status(fa.context, "d/e/", &st), "a directory is found with a '/'");
  TEST_ASSERT(st.kind == FILE_KIND_DIRECTORY, "d/e/ is a directory");
  TEST_ASSERT(!fa.status(fa.context, "d/e//", &st), "only one '/' may follow");
  TEST_ASSERT(!fa.status(fa.context, "d/e/f.h/", &st), "a file is not found with a '/'");
  TEST_ASSERT(fa.status(fa.context, "g", &st), "an added directory exists");
  TEST_ASSERT(st.kind == FILE_KIND_DIRECTORY, "g is a directory");
  TEST_ASSERT(fa.status(fa.context, "x", &st), "the parent of an alias exists");
  TEST_ASSERT(!fa.status(fa.context, "d/e/../e/f.h", &st), "paths are not normalized");
  TEST_ASSERT(!fa.status(fa.context, "", &st), "the empty path does not exist");
  TEST_ASSERT(!fa.status(fa.context, "nothing", &st), "an unknown path does not exist");

  TEST_ASSERT(fa.status(fa.context, "d/e/f.h", &st), "the target exists");
  TEST_ASSERT(fa.status(fa.context, "x/alias.h", &st2), "the alias exists");
  TEST_ASSERT(st2.kind == FILE_KIND_REGULAR, "the alias is regular");
  TEST_ASSERT(st.device == st2.device && st.inode == st2.inode, "an alias names the same object");
  TEST_ASSERT(fa.status(fa.context, "g", &st2), "g exists");
  TEST_ASSERT(st.device != st2.device || st.inode != st2.inode, "other objects differ");

  BufferZ a, b;
  const char *error = NULL;
  TEST_ASSERT(fa.read(fa.context, "d/e/f.h", &a, &error), "a file is read");
  TEST_ASSERT(fa.read(fa.context, "x/alias.h", &b, &error), "an alias is read");
  TEST_ASSERT(strcmp(a.start, "text") == 0 && a.end == a.start + 4, "the text of the file");
  TEST_ASSERT(strcmp(b.start, "text") == 0, "the text of the alias");
  TEST_ASSERT(a.start != b.start, "every read returns a copy of its own");
  BufferZ_done(&b);
  TEST_ASSERT(!fa.read(fa.context, "locked.h", &b, &error), "an unreadable file is not read");
  TEST_ASSERT(strcmp(error, "Permission denied") == 0, "the reason of an unreadable file");
  error = NULL;
  TEST_ASSERT(!fa.read(fa.context, "nothing", &b, &error), "an unknown path is not read");
  TEST_ASSERT(error != NULL, "a reason is given");
  error = NULL;
  TEST_ASSERT(!fa.read(fa.context, "g", &b, &error), "a directory is not read");
  TEST_ASSERT(error != NULL, "a reason is given");

  TEST_ASSERT_INT_EQ(13, mfa.statusCalls, "every status() is counted");
  TEST_ASSERT_INT_EQ(5, mfa.readCalls, "every read() is counted");
  MemFileAccess_done(&mfa);
  // The text does not refer to the MemFileAccess.
  TEST_ASSERT(strcmp(a.start, "text") == 0, "the text outlives the MemFileAccess");
  BufferZ_done(&a);
}

#ifndef NDEBUG
/// Add a file with an empty path that is not a string literal, so that nothing follows its
/// terminator.
static void addEmptyFile(void) {
  char empty[1] = {0};
  MemFileAccess mfa;
  MemFileAccess_init(&mfa);
  MemFileAccess_addFile(&mfa, empty, "");
}

/// Add a directory with an empty path that is not a string literal.
static void addEmptyDir(void) {
  char empty[1] = {0};
  MemFileAccess mfa;
  MemFileAccess_init(&mfa);
  MemFileAccess_addDir(&mfa, empty);
}

/// Add an alias with an empty path that is not a string literal.
static void addEmptyAlias(void) {
  char empty[1] = {0};
  MemFileAccess mfa;
  MemFileAccess_init(&mfa);
  MemFileAccess_addFile(&mfa, "a.h", "");
  MemFileAccess_addAlias(&mfa, empty, "a.h");
}
#endif

/// An empty path is an assertion in the functions that add a path.
static void test_mem_file_access_empty_path(void) {
#ifndef NDEBUG
  printf("Testing MemFileAccess with an empty path...\n");
  TEST_ASSERT_ABORTS_WITH(addEmptyFile(), "the path must not be empty", "addFile() of \"\"");
  TEST_ASSERT_ABORTS_WITH(addEmptyDir(), "the path must not be empty", "addDir() of \"\"");
  TEST_ASSERT_ABORTS_WITH(addEmptyAlias(), "the path must not be empty", "addAlias() of \"\"");
#endif
}

/// MemFileAccess_setUnreadable() with the reason an earlier read returned.
static void test_mem_file_access_reused_reason(void) {
  printf("Testing MemFileAccess with a reused reason...\n");
  MemFileAccess mfa;
  MemFileAccess_init(&mfa);
  MemFileAccess_addFile(&mfa, "locked.h", "secret");
  MemFileAccess_addAlias(&mfa, "alias.h", "locked.h");
  MemFileAccess_setUnreadable(&mfa, "locked.h", "Permission denied");
  FileAccess fa;
  MemFileAccess_getFileAccess(&mfa, &fa);
  BufferZ content;
  const char *error = NULL;
  TEST_ASSERT(!fa.read(fa.context, "alias.h", &content, &error), "the alias is not read");
  // Through another path of the object, and through the same one.
  MemFileAccess_setUnreadable(&mfa, "locked.h", error);
  error = NULL;
  TEST_ASSERT(!fa.read(fa.context, "locked.h", &content, &error), "the file is not read");
  MemFileAccess_setUnreadable(&mfa, "locked.h", error);
  error = NULL;
  TEST_ASSERT(!fa.read(fa.context, "locked.h", &content, &error), "the file is still not read");
  TEST_ASSERT(error && strcmp(error, "Permission denied") == 0, "the reason is kept");
  MemFileAccess_done(&mfa);
}

/// \return whether \p a and \p b exist and name the same object, according to \p fa.
static bool sameStatus(const FileAccess *fa, const char *a, const char *b) {
  FileStatus sa, sb;
  return fa->status(fa->context, a, &sa) && fa->status(fa->context, b, &sb) && sa.kind == sb.kind &&
      sa.device == sb.device && sa.inode == sb.inode;
}

/// Adding a directory with one '/' at the end adds the directory without it.
static void test_mem_file_access_trailing_slash(void) {
  printf("Testing MemFileAccess with a trailing '/'...\n");
  MemFileAccess mfa;
  MemFileAccess_init(&mfa);
  MemFileAccess_addDir(&mfa, "i/");
  MemFileAccess_addFile(&mfa, "i/x.h", "");
  MemFileAccess_addDir(&mfa, "j");
  MemFileAccess_addDir(&mfa, "j/");
  MemFileAccess_addDir(&mfa, "k/");
  MemFileAccess_addDir(&mfa, "k");
  MemFileAccess_addFile(&mfa, "l//x.h", "");
  FileAccess fa;
  MemFileAccess_getFileAccess(&mfa, &fa);
  FileStatus st;
  TEST_ASSERT(fa.status(fa.context, "i", &st) && st.kind == FILE_KIND_DIRECTORY, "i exists");
  TEST_ASSERT(sameStatus(&fa, "i", "i/"), "i/ is i");
  TEST_ASSERT(sameStatus(&fa, "j", "j/"), "j/ added after j is j");
  TEST_ASSERT(sameStatus(&fa, "k", "k/"), "k added after k/ is k/");
  TEST_ASSERT(sameStatus(&fa, "l", "l/"), "the parent l/ of l//x.h is l");
  MemFileAccess_done(&mfa);
}

// The search order

/// cur/x.h is present.
#define S_CUR 1u
/// q/x.h is present.
#define S_Q 2u
/// i/x.h is present.
#define S_I 4u
/// s/x.h is present.
#define S_S 8u
/// after/x.h is present.
#define S_AFTER 16u
/// All five are present.
#define S_ALL (S_CUR | S_Q | S_I | S_S | S_AFTER)

/// Initialize \p f with the directories cur, q, i, s and after, the main file cur/o.c, and
/// x.h in the directories given by \p present; then start the search and add the directories
/// in a scrambled order: after (after), s (system), i (angled, written \p iPath), q (quote).
///
/// \param f The fixture.
/// \param present Where x.h is (S_*).
/// \param iPath How the angled directory is written.
/// \param extra Called after the files are added and before the search starts, or NULL.
static void startSearchTest(
    SearchFixture *f,
    unsigned present,
    const char *iPath,
    void (*extra)(MemFileAccess *mfa)) {
  SearchFixture_init(f);
  static const char *const dirs[] = {"cur", "q", "i", "s", "after"};
  static const char *const files[] = {"cur/x.h", "q/x.h", "i/x.h", "s/x.h", "after/x.h"};
  for (unsigned i = 0; i != 5; ++i) {
    MemFileAccess_addDir(&f->mfa, dirs[i]);
    if (present & (1u << i))
      MemFileAccess_addFile(&f->mfa, files[i], "");
  }
  MemFileAccess_addFile(&f->mfa, "cur/o.c", "");
  if (extra)
    extra(&f->mfa);
  SearchFixture_start(f, "cur/o.c");
  SearchFixture_addDir(f, INCLUDE_DIR_AFTER, "after");
  SearchFixture_addDir(f, INCLUDE_DIR_SYSTEM, "s");
  SearchFixture_addDir(f, INCLUDE_DIR_ANGLED, iPath);
  SearchFixture_addDir(f, INCLUDE_DIR_QUOTE, "q");
}

/// A row of the search order tests: looks up x.h in the standard tree.
typedef struct SearchRow {
  const char *name; ///< The name of the row.
  unsigned present; ///< Where x.h is (S_*).
  PPIncludeForm form; ///< The form of the lookup.
  bool fromMain; ///< Whether the includer is the main file cur/o.c (else 0).
  const char *found; ///< The expected path, or NULL.
  bool isSystem; ///< The expected system mark.
} SearchRow;

/// Add the directory i/x.h and the file s/x.h.
static void addDirXh(MemFileAccess *mfa) {
  MemFileAccess_addDir(mfa, "i/x.h");
  MemFileAccess_addFile(mfa, "s/x.h", "");
}

/// Add s/sub/a.h and s/sub/b.h.
static void addSub(MemFileAccess *mfa) {
  MemFileAccess_addFile(mfa, "s/sub/a.h", "");
  MemFileAccess_addFile(mfa, "s/sub/b.h", "");
}

/// Add the file cur/../i/x.h, registered with this path.
static void addDotDot(MemFileAccess *mfa) {
  MemFileAccess_addFile(mfa, "cur/../i/x.h", "");
}

/// The search order.
static void test_search_order(void) {
  printf("Testing the search order...\n");
  static const SearchRow rows[] = {
      {"S1", S_ALL, PP_INCLUDE_QUOTED, true, "cur/x.h", false},
      {"S2", S_ALL & ~S_CUR, PP_INCLUDE_QUOTED, true, "q/x.h", false},
      {"S3", S_I | S_S | S_AFTER, PP_INCLUDE_QUOTED, true, "i/x.h", false},
      {"S4", S_S | S_AFTER, PP_INCLUDE_QUOTED, true, "s/x.h", true},
      {"S5", S_AFTER, PP_INCLUDE_QUOTED, true, "after/x.h", true},
      {"S6", 0, PP_INCLUDE_QUOTED, true, NULL, false},
      {"S7", S_ALL, PP_INCLUDE_ANGLED, true, "i/x.h", false},
      {"S8", S_CUR | S_Q | S_S | S_AFTER, PP_INCLUDE_ANGLED, true, "s/x.h", true},
      {"S9", S_CUR | S_Q | S_AFTER, PP_INCLUDE_ANGLED, true, "after/x.h", true},
      {"S10", S_CUR | S_Q, PP_INCLUDE_ANGLED, true, NULL, false},
      {"S11", S_ALL, PP_INCLUDE_QUOTED, false, "q/x.h", false},
  };
  unsigned failures = 0;
  for (size_t r = 0; r != sizeof(rows) / sizeof(rows[0]); ++r) {
    const SearchRow *row = &rows[r];
    SearchFixture f;
    startSearchTest(&f, row->present, "i", NULL);
    if (!checkFind(
            row->name,
            &f,
            "x.h",
            row->form,
            row->fromMain ? f.main : 0,
            row->found,
            row->isSystem,
            NULL))
      ++failures;
    SearchFixture_done(&f);
  }

  SearchFixture f;
  PPIncludeFile file;

  // S12: the directory of a file found in a subdirectory of a search directory.
  SearchFixture_init(&f);
  MemFileAccess_addFile(&f.mfa, "i/d/y.h", "");
  MemFileAccess_addFile(&f.mfa, "i/d/z.h", "");
  MemFileAccess_addFile(&f.mfa, "i/z.h", "");
  SearchFixture_start(&f, "cur/o.c");
  SearchFixture_addDir(&f, INCLUDE_DIR_ANGLED, "i");
  if (!checkFind("S12", &f, "d/y.h", PP_INCLUDE_ANGLED, f.main, "i/d/y.h", false, &file))
    ++failures;
  if (!checkFind("S12", &f, "z.h", PP_INCLUDE_QUOTED, file.handle, "i/d/z.h", false, NULL))
    ++failures;
  SearchFixture_done(&f);

  // S13: a main file with no directory part.
  SearchFixture_init(&f);
  MemFileAccess_addFile(&f.mfa, "m.c", "");
  MemFileAccess_addFile(&f.mfa, "b.h", "");
  SearchFixture_start(&f, "m.c");
  if (!checkFind("S13", &f, "b.h", PP_INCLUDE_QUOTED, f.main, "b.h", false, NULL))
    ++failures;
  SearchFixture_done(&f);

  // S14: an absolute name, in both forms.
  startSearchTest(&f, 0, "i", NULL);
  MemFileAccess_addFile(&f.mfa, "/abs/x.h", "");
  if (!checkFind("S14", &f, "/abs/x.h", PP_INCLUDE_QUOTED, f.main, "/abs/x.h", false, NULL))
    ++failures;
  if (!checkFind("S14", &f, "/abs/x.h", PP_INCLUDE_ANGLED, f.main, "/abs/x.h", false, NULL))
    ++failures;
  SearchFixture_done(&f);

  // S15: a directory written with a '/' at the end gets no second one.
  startSearchTest(&f, S_ALL, "i/", NULL);
  if (!checkFind("S15", &f, "x.h", PP_INCLUDE_ANGLED, f.main, "i/x.h", false, NULL))
    ++failures;
  SearchFixture_done(&f);

  // S16: a directory with the name of the header is passed over.
  startSearchTest(&f, 0, "i", addDirXh);
  if (!checkFind("S16", &f, "x.h", PP_INCLUDE_ANGLED, f.main, "s/x.h", true, NULL))
    ++failures;
  SearchFixture_done(&f);

  // S17: two angled directories are searched in the order they were added.
  SearchFixture_init(&f);
  MemFileAccess_addFile(&f.mfa, "i/x.h", "");
  MemFileAccess_addFile(&f.mfa, "j/x.h", "");
  SearchFixture_start(&f, "cur/o.c");
  SearchFixture_addDir(&f, INCLUDE_DIR_ANGLED, "i");
  SearchFixture_addDir(&f, INCLUDE_DIR_ANGLED, "j");
  if (!checkFind("S17", &f, "x.h", PP_INCLUDE_ANGLED, f.main, "i/x.h", false, NULL))
    ++failures;
  SearchFixture_done(&f);

  // S18: a file next to a system header is not reported as a system header.
  startSearchTest(&f, 0, "i", addSub);
  if (!checkFind("S18", &f, "sub/a.h", PP_INCLUDE_ANGLED, f.main, "s/sub/a.h", true, &file))
    ++failures;
  if (!checkFind("S18", &f, "b.h", PP_INCLUDE_QUOTED, file.handle, "s/sub/b.h", false, NULL))
    ++failures;
  SearchFixture_done(&f);

  // S19: the candidate is not normalized.
  startSearchTest(&f, 0, "i", addDotDot);
  if (!checkFind("S19", &f, "../i/x.h", PP_INCLUDE_QUOTED, f.main, "cur/../i/x.h", false, NULL))
    ++failures;
  SearchFixture_done(&f);

  // S20: a name with a '/' at the end names no regular file.
  startSearchTest(&f, S_ALL, "i", NULL);
  if (!checkFind("S20", &f, "x.h/", PP_INCLUDE_ANGLED, f.main, NULL, false, NULL))
    ++failures;
  SearchFixture_done(&f);

  // S21: a name with a NUL byte names no file, although the part before the NUL does.
  startSearchTest(&f, S_ALL, "i", NULL);
  MemFileAccess_addFile(&f.mfa, "/abs/x.h", "");
  static const char *const nulNames[] = {"x.h\0zzz", "/abs/x.h\0zzz"};
  static const size_t nulLengths[] = {sizeof("x.h\0zzz") - 1, sizeof("/abs/x.h\0zzz") - 1};
  for (unsigned n = 0; n != 2; ++n) {
    StringRef name = StringRef_fromData(nulNames[n], nulLengths[n]);
    for (int form = PP_INCLUDE_QUOTED; form <= PP_INCLUDE_ANGLED; ++form) {
      if (f.handler.find(f.handler.context, name, (PPIncludeForm)form, f.main, 0, &file)) {
        printf("  S21: a name with a NUL: found '%.*s'\n", (int)file.name.length, file.name.data);
        ++failures;
      }
    }
  }
  SearchFixture_done(&f);

  if (failures) {
    printf("  %u lookups failed\n", failures);
    TEST_FAIL("unexpected search results");
  }
}

// Duplicate directories

/// A directory to add.
typedef struct AddedDir {
  IncludeDirGroup group; ///< Its group.
  const char *path; ///< Its path, or NULL after the last one.
} AddedDir;

/// A row of the duplicate directories tests.
typedef struct DupRow {
  const char *name; ///< The name of the row.
  AddedDir dirs[6]; ///< The directories, in the order they are added.
  const char *lists; ///< The expected lists, as describeLists() describes them.
} DupRow;

/// Describe the lists of \p is: "PATH:GROUP" for each directory, separated by single spaces,
/// where GROUP is "quote", "angled", "system" or "after".
///
/// \param is The search.
/// \param out Receives the description (initialized and empty).
static void describeLists(IncludeSearch *is, StringBuffer *out) {
  static const char *const groupNames[] = {"quote", "angled", "system", "after"};
  for (size_t i = 0, e = IncludeSearch_getDirCount(is); i != e; ++i) {
    IncludeDirGroup group;
    StringRef path = IncludeSearch_getDir(is, i, &group);
    if (out->length)
      StringBuffer_pushBack(out, ' ');
    StringBuffer_appendSprintf(
        out, "%.*s:%s", (int)path.length, path.data ? path.data : "", groupNames[group]);
  }
}

/// Duplicate directories.
static void test_duplicates(void) {
  printf("Testing the removal of duplicates...\n");
  static const DupRow rows[] = {
      {"U1", {{INCLUDE_DIR_ANGLED, "i"}, {INCLUDE_DIR_ANGLED, "i"}}, "i:angled"},
      {"U2",
       {{INCLUDE_DIR_ANGLED, "s"},
        {INCLUDE_DIR_SYSTEM, "s"},
        {INCLUDE_DIR_ANGLED, "i"},
        {INCLUDE_DIR_ANGLED, "i"},
        {INCLUDE_DIR_ANGLED, "nonexist"}},
       "i:angled s:system"},
      {"U3", {{INCLUDE_DIR_ANGLED, "i"}, {INCLUDE_DIR_AFTER, "i"}}, "i:after"},
      {"U4",
       {{INCLUDE_DIR_QUOTE, "q"}, {INCLUDE_DIR_QUOTE, "q"}, {INCLUDE_DIR_ANGLED, "q"}},
       "q:quote q:angled"},
      {"U5", {{INCLUDE_DIR_ANGLED, "i"}, {INCLUDE_DIR_ANGLED, "./i"}}, "i:angled"},
      {"U6", {{INCLUDE_DIR_ANGLED, "f"}}, ""},
      {"U7", {{INCLUDE_DIR_SYSTEM, "s"}, {INCLUDE_DIR_AFTER, "s"}}, "s:system"},
      {"U8",
       {{INCLUDE_DIR_ANGLED, "a1"}, {INCLUDE_DIR_SYSTEM, "a2"}, {INCLUDE_DIR_AFTER, "a3"}},
       "a2:system"},
      {"U9", {{INCLUDE_DIR_ANGLED, ""}, {INCLUDE_DIR_ANGLED, "i"}}, "i:angled"},
      {"U10",
       {{INCLUDE_DIR_QUOTE, "i"}, {INCLUDE_DIR_ANGLED, "i/"}, {INCLUDE_DIR_ANGLED, "i"}},
       "i:quote i/:angled"},
  };
  unsigned failures = 0;
  for (size_t r = 0; r != sizeof(rows) / sizeof(rows[0]); ++r) {
    const DupRow *row = &rows[r];
    SearchFixture f;
    SearchFixture_init(&f);
    MemFileAccess_addDir(&f.mfa, "i");
    MemFileAccess_addDir(&f.mfa, "q");
    MemFileAccess_addFile(&f.mfa, "s/x.h", "");
    MemFileAccess_addAlias(&f.mfa, "./i", "i");
    MemFileAccess_addFile(&f.mfa, "f", "");
    MemFileAccess_addDir(&f.mfa, "a1");
    MemFileAccess_addAlias(&f.mfa, "a2", "a1");
    MemFileAccess_addAlias(&f.mfa, "a3", "a1");
    SearchFixture_start(&f, NULL);
    for (const AddedDir *d = row->dirs; d->path; ++d)
      SearchFixture_addDir(&f, d->group, d->path);
    StringBuffer out;
    StringBuffer_init(&out);
    describeLists(&f.is, &out);
    if (strcmp(out.data, row->lists) != 0) {
      printf("  %s: expected '%s', actual '%s'\n", row->name, row->lists, out.data);
      ++failures;
    }
    // In U2, s keeps its place among the system directories.
    if (strcmp(row->name, "U2") == 0 &&
        !checkFind("U2", &f, "x.h", PP_INCLUDE_ANGLED, 0, "s/x.h", true, NULL))
      ++failures;
    StringBuffer_done(&out);
    SearchFixture_done(&f);
  }
  if (failures) {
    printf("  %u rows failed\n", failures);
    TEST_FAIL("unexpected lists");
  }
}

/// The angled directory i and the system directory i/, where i/ was added to the file system.
static void test_trailing_slash_dirs(void) {
  printf("Testing directories added with a trailing '/'...\n");
  SearchFixture f;
  SearchFixture_init(&f);
  MemFileAccess_addDir(&f.mfa, "i/");
  MemFileAccess_addFile(&f.mfa, "i/x.h", "");
  SearchFixture_start(&f, NULL);
  SearchFixture_addDir(&f, INCLUDE_DIR_ANGLED, "i");
  SearchFixture_addDir(&f, INCLUDE_DIR_SYSTEM, "i/");
  StringBuffer out;
  StringBuffer_init(&out);
  describeLists(&f.is, &out);
  if (strcmp(out.data, "i/:system") != 0)
    printf("  expected 'i/:system', actual '%s'\n", out.data);
  TEST_ASSERT(strcmp(out.data, "i/:system") == 0, "one directory remains");
  StringBuffer_done(&out);
  TEST_ASSERT(
      checkFind("T1", &f, "x.h", PP_INCLUDE_ANGLED, 0, "i/x.h", true, NULL),
      "<x.h> is a system header");
  SearchFixture_done(&f);
}

/// Objects with equal inodes on different devices are different objects.
static void test_devices(void) {
  printf("Testing devices...\n");
  SearchFixture f;
  SearchFixture_init(&f);
  MemFileAccess_addFile(&f.mfa, "d1/x.h", "");
  MemFileAccess_addFile(&f.mfa, "d2/y.h", "");
  MemFileAccess_setDeviceInode(&f.mfa, "d1", 1, 100);
  MemFileAccess_setDeviceInode(&f.mfa, "d2", 2, 100);
  MemFileAccess_setDeviceInode(&f.mfa, "d1/x.h", 1, 200);
  MemFileAccess_setDeviceInode(&f.mfa, "d2/y.h", 2, 200);
  FileAccess fa;
  MemFileAccess_getFileAccess(&f.mfa, &fa);
  FileStatus st;
  TEST_ASSERT(fa.status(fa.context, "d2/", &st), "d2/ exists");
  TEST_ASSERT(st.kind == FILE_KIND_DIRECTORY, "d2 is a directory");
  TEST_ASSERT(st.device == 2 && st.inode == 100, "the device and inode of d2");

  SearchFixture_start(&f, NULL);
  SearchFixture_addDir(&f, INCLUDE_DIR_ANGLED, "d1");
  SearchFixture_addDir(&f, INCLUDE_DIR_ANGLED, "d2");
  StringBuffer out;
  StringBuffer_init(&out);
  describeLists(&f.is, &out);
  if (strcmp(out.data, "d1:angled d2:angled") != 0)
    printf("  expected 'd1:angled d2:angled', actual '%s'\n", out.data);
  TEST_ASSERT(strcmp(out.data, "d1:angled d2:angled") == 0, "both directories are kept");
  StringBuffer_done(&out);
  PPIncludeFile r1, r2;
  TEST_ASSERT(checkFind("D1", &f, "x.h", PP_INCLUDE_ANGLED, 0, "d1/x.h", false, &r1), "<x.h>");
  TEST_ASSERT(checkFind("D1", &f, "y.h", PP_INCLUDE_ANGLED, 0, "d2/y.h", false, &r2), "<y.h>");
  TEST_ASSERT(r1.identity != r2.identity, "the two files have different identities");
  SearchFixture_done(&f);
}

// Handles and identities

/// Initialize \p f for the handle tests: -isystem sys; the files m.c (the main file), sys/x.h,
/// a/x.h, and b/x.h, an alias of a/x.h.
///
/// \param f The fixture.
/// \param mainPath The path given to IncludeSearch_addMainFile().
static void startHandleTest(SearchFixture *f, const char *mainPath) {
  SearchFixture_init(f);
  MemFileAccess_addFile(&f->mfa, "m.c", "");
  MemFileAccess_addFile(&f->mfa, "sys/x.h", "");
  MemFileAccess_addFile(&f->mfa, "a/x.h", "");
  MemFileAccess_addAlias(&f->mfa, "b/x.h", "a/x.h");
  SearchFixture_start(f, mainPath);
  SearchFixture_addDir(f, INCLUDE_DIR_SYSTEM, "sys");
}

/// Handles and identities.
static void test_handles(void) {
  printf("Testing handles and identities...\n");
  SearchFixture f;
  PPIncludeFile r1, r2;

  // H1: one path found with no place and through a system directory.
  startHandleTest(&f, "m.c");
  TEST_ASSERT(
      checkFind("H1", &f, "sys/x.h", PP_INCLUDE_QUOTED, f.main, "sys/x.h", false, &r1),
      "H1: sys/x.h from the main file's directory");
  TEST_ASSERT(
      checkFind("H1", &f, "x.h", PP_INCLUDE_ANGLED, f.main, "sys/x.h", true, &r2),
      "H1: <x.h> in sys");
  TEST_ASSERT(r1.handle != r2.handle, "H1: different handles");
  TEST_ASSERT(r1.identity == r2.identity, "H1: equal identities");
  SearchFixture_done(&f);

  // H2: the same lookup twice.
  startHandleTest(&f, "m.c");
  TEST_ASSERT(
      checkFind("H2", &f, "x.h", PP_INCLUDE_ANGLED, f.main, "sys/x.h", true, &r1), "H2: first");
  TEST_ASSERT(
      checkFind("H2", &f, "x.h", PP_INCLUDE_ANGLED, f.main, "sys/x.h", true, &r2), "H2: second");
  TEST_ASSERT(r1.handle == r2.handle, "H2: equal handles");
  TEST_ASSERT(r1.identity == r2.identity, "H2: equal identities");
  SearchFixture_done(&f);

  // H3: two paths of one file.
  startHandleTest(&f, "m.c");
  TEST_ASSERT(
      checkFind("H3", &f, "a/x.h", PP_INCLUDE_QUOTED, f.main, "a/x.h", false, &r1), "H3: a/x.h");
  TEST_ASSERT(
      checkFind("H3", &f, "b/x.h", PP_INCLUDE_QUOTED, f.main, "b/x.h", false, &r2), "H3: b/x.h");
  TEST_ASSERT(r1.handle != r2.handle, "H3: different handles");
  TEST_ASSERT(r1.identity == r2.identity, "H3: equal identities");
  SearchFixture_done(&f);

  // H4: two files.
  startHandleTest(&f, "m.c");
  TEST_ASSERT(
      checkFind("H4", &f, "a/x.h", PP_INCLUDE_QUOTED, f.main, "a/x.h", false, &r1), "H4: a/x.h");
  TEST_ASSERT(
      checkFind("H4", &f, "x.h", PP_INCLUDE_ANGLED, f.main, "sys/x.h", true, &r2), "H4: <x.h>");
  TEST_ASSERT(r1.handle != r2.handle, "H4: different handles");
  TEST_ASSERT(r1.identity != r2.identity, "H4: different identities");
  SearchFixture_done(&f);

  // H5: the main file found from itself.
  startHandleTest(&f, "m.c");
  TEST_ASSERT(f.main != 0, "H5: the handle of the main file is not 0");
  TEST_ASSERT(checkFind("H5", &f, "m.c", PP_INCLUDE_QUOTED, f.main, "m.c", false, &r1), "H5: m.c");
  TEST_ASSERT(r1.handle == f.main, "H5: the handle of the main file");
  TEST_ASSERT(
      checkFind("H5", &f, "m.c", PP_INCLUDE_QUOTED, r1.handle, "m.c", false, &r2), "H5: again");
  TEST_ASSERT(r1.handle == r2.handle && r1.identity == r2.identity, "H5: the same record");
  SearchFixture_done(&f);

  // H6: a main file that does not exist.
  startHandleTest(&f, "gone.c");
  TEST_ASSERT(f.main != 0, "H6: the handle of a main file that does not exist is not 0");
  TEST_ASSERT(
      checkFind("H6", &f, "x.h", PP_INCLUDE_QUOTED, f.main, "sys/x.h", true, &r1),
      "H6: \"x.h\" searches the lists");
  TEST_ASSERT(r1.handle != f.main, "H6: another handle");
  SearchFixture_done(&f);
}

/// The identity of the main file is that of its (device, inode), or a new one if it does not
/// exist.
static void test_main_identity(void) {
  printf("Testing the identity of the main file...\n");
  SearchFixture f;
  PPIncludeFile r1, r2;
  SearchFixture_init(&f);
  MemFileAccess_addFile(&f.mfa, "m.c", "");
  MemFileAccess_addAlias(&f.mfa, "alias.c", "m.c");
  SearchFixture_start(&f, "m.c");
  uintptr_t gone = IncludeSearch_addMainFile(&f.is, StringRef_fromCString("gone.c"));
  uintptr_t gone2 = IncludeSearch_addMainFile(&f.is, StringRef_fromCString("gone2.c"));
  TEST_ASSERT(gone != 0 && gone != f.main && gone2 != gone, "every main file has a handle");
  TEST_ASSERT(
      checkFind("main", &f, "alias.c", PP_INCLUDE_QUOTED, f.main, "alias.c", false, &r1),
      "alias.c is found");
  TEST_ASSERT(
      checkFind("main", &f, "m.c", PP_INCLUDE_QUOTED, f.main, "m.c", false, &r2), "m.c is found");
  TEST_ASSERT(r1.identity == r2.identity, "the main file's identity is that of its inode");
  TEST_ASSERT(
      checkFind("main", &f, "m.c", PP_INCLUDE_QUOTED, gone, "m.c", false, &r1),
      "m.c is found from gone.c");
  TEST_ASSERT(r1.handle == f.main, "the main file's record is found again");
  SearchFixture_done(&f);
}

/// The identity of a found file is that of its current status: a file replaced at a path gets
/// the identity of the new object, also when the record of the path exists.
static void test_replaced_file(void) {
  printf("Testing the identity of a replaced file...\n");
  SearchFixture f;
  PPIncludeFile r1, r2, r3;

  // R1: /a.h found by an absolute name, replaced, found again and through an alias.
  SearchFixture_init(&f);
  MemFileAccess_addFile(&f.mfa, "/a.h", "old");
  MemFileAccess_addAlias(&f.mfa, "/old.h", "/a.h");
  SearchFixture_start(&f, NULL);
  TEST_ASSERT(checkFind("R1", &f, "/a.h", PP_INCLUDE_QUOTED, 0, "/a.h", false, &r1), "R1: first");
  MemFileAccess_replaceFile(&f.mfa, "/a.h", "new");
  MemFileAccess_addAlias(&f.mfa, "/alias.h", "/a.h");
  TEST_ASSERT(checkFind("R1", &f, "/a.h", PP_INCLUDE_QUOTED, 0, "/a.h", false, &r2), "R1: again");
  TEST_ASSERT(
      checkFind("R1", &f, "/alias.h", PP_INCLUDE_QUOTED, 0, "/alias.h", false, &r3),
      "R1: the alias");
  TEST_ASSERT(r1.handle == r2.handle, "R1: the handle of a path stays the same");
  TEST_ASSERT(r2.identity != r1.identity, "R1: the new file has a new identity");
  TEST_ASSERT(r2.identity == r3.identity, "R1: the new file has one identity");
  TEST_ASSERT(
      checkFind("R1", &f, "/old.h", PP_INCLUDE_QUOTED, 0, "/old.h", false, &r3),
      "R1: the old alias");
  TEST_ASSERT(r3.identity == r1.identity, "R1: the old alias names the old file");
  SearchFixture_done(&f);

  // R2: the main file replaced, found again from itself.
  SearchFixture_init(&f);
  MemFileAccess_addFile(&f.mfa, "m.c", "old");
  SearchFixture_start(&f, "m.c");
  MemFileAccess_replaceFile(&f.mfa, "m.c", "new");
  MemFileAccess_addAlias(&f.mfa, "alias.c", "m.c");
  TEST_ASSERT(checkFind("R2", &f, "m.c", PP_INCLUDE_QUOTED, f.main, "m.c", false, &r1), "R2: m.c");
  TEST_ASSERT(
      checkFind("R2", &f, "alias.c", PP_INCLUDE_QUOTED, f.main, "alias.c", false, &r2),
      "R2: the alias");
  TEST_ASSERT(r1.handle == f.main, "R2: the main file's record is found again");
  TEST_ASSERT(r1.identity == r2.identity, "R2: the main file's identity follows its status");
  SearchFixture_done(&f);
}

// Loading, the lifetime of a name, adding directories late

/// Loading.
static void test_load(void) {
  printf("Testing load()...\n");
  SearchFixture f;
  SearchFixture_init(&f);
  MemFileAccess_addFile(&f.mfa, "m.c", "");
  MemFileAccess_addFile(&f.mfa, "a.h", "int a;\n");
  MemFileAccess_addFile(&f.mfa, "locked.h", "int b;\n");
  MemFileAccess_setUnreadable(&f.mfa, "locked.h", "Permission denied");
  SearchFixture_start(&f, "m.c");
  PPIncludeFile file;
  TEST_ASSERT(checkFind("L1", &f, "a.h", PP_INCLUDE_QUOTED, f.main, "a.h", false, &file), "a.h");
  BufferZ a, b;
  const char *error = NULL;
  TEST_ASSERT(f.handler.load(f.handler.context, &file, &a, &error), "the first load");
  TEST_ASSERT(f.handler.load(f.handler.context, &file, &b, &error), "the second load");
  TEST_ASSERT(strcmp(a.start, "int a;\n") == 0, "the text of the first load");
  TEST_ASSERT(strcmp(b.start, "int a;\n") == 0, "the text of the second load");
  TEST_ASSERT(a.start != b.start, "every load returns memory of its own");
  BufferZ_done(&a);
  BufferZ_done(&b);
  TEST_ASSERT(
      checkFind("L1", &f, "locked.h", PP_INCLUDE_QUOTED, f.main, "locked.h", false, &file),
      "locked.h");
  TEST_ASSERT(!f.handler.load(f.handler.context, &file, &a, &error), "an unreadable file");
  TEST_ASSERT(error && strcmp(error, "Permission denied") == 0, "the reason is passed on");
  SearchFixture_done(&f);
}

/// The name of a result stays valid until the next call of the handler.
static void test_name_lifetime(void) {
  printf("Testing the lifetime of the name...\n");
  SearchFixture f;
  startSearchTest(&f, S_ALL, "i", NULL);
  // The name passed to find() is gone when find() returns.
  char *name = xstrdup("x.h");
  PPIncludeFile file;
  TEST_ASSERT(
      f.handler.find(
          f.handler.context, StringRef_fromCString(name), PP_INCLUDE_ANGLED, f.main, 0, &file),
      "x.h is found");
  memset(name, 'z', 3);
  free(name);
  TEST_ASSERT(StringRef_equals(file.name, StringRef_fromCString("i/x.h")), "the name i/x.h");
  PPIncludeFile next;
  TEST_ASSERT(
      checkFind("L2", &f, "x.h", PP_INCLUDE_QUOTED, f.main, "cur/x.h", false, &next),
      "the next call");
  SearchFixture_done(&f);
}

#ifndef NDEBUG
/// Add a directory after a lookup.
static void addDirAfterLookup(void) {
  SearchFixture f;
  startSearchTest(&f, S_ALL, "i", NULL);
  PPIncludeFile file;
  SearchFixture_find(&f, "x.h", PP_INCLUDE_ANGLED, f.main, &file);
  SearchFixture_addDir(&f, INCLUDE_DIR_ANGLED, "j");
  SearchFixture_done(&f);
}
#endif

/// IncludeSearch_addDir() after a lookup is an assertion.
static void test_add_after_lookup(void) {
#ifndef NDEBUG
  printf("Testing IncludeSearch_addDir() after a lookup...\n");
  TEST_ASSERT_ABORTS_WITH(
      addDirAfterLookup(),
      "directories cannot be added after the first lookup",
      "IncludeSearch_addDir() after a lookup");
#endif
}

// The search library under a preprocessor

/// The files of the integration test.
static const struct {
  const char *path; ///< The path.
  const char *text; ///< The text.
} kPpFiles[] = {
    {"m.c",
     "#define V 0\n"
     "#include \"b.h\"\n"
     "#include <s.h>\n"
     "#include <g.h>\n"
     "#include <g.h>\n"
     "M __FILE__ V\n"},
    {"b.h", "#define V 1\nB __FILE__\n"},
    {"sys/s.h", "#define V 2\nS __FILE__\n#include \"t.h\"\n"},
    {"sys/t.h", "#define V 3\nT __FILE__\n"},
    {"inc/g.h", "#ifndef G_H\n#define G_H\nG __FILE__\n#endif\n"},
};

/// IncludeSearch as the include handler of a preprocessor.
static void test_with_pp(void) {
  printf("Testing with the preprocessor...\n");
  MemFileAccess mfa;
  MemFileAccess_init(&mfa);
  for (size_t i = 0; i != sizeof(kPpFiles) / sizeof(kPpFiles[0]); ++i)
    MemFileAccess_addFile(&mfa, kPpFiles[i].path, kPpFiles[i].text);
  FileAccess fa;
  MemFileAccess_getFileAccess(&mfa, &fa);
  IncludeSearch is;
  IncludeSearch_init(&is, &fa);
  IncludeSearch_addDir(&is, INCLUDE_DIR_ANGLED, StringRef_fromCString("inc"));
  IncludeSearch_addDir(&is, INCLUDE_DIR_SYSTEM, StringRef_fromCString("sys"));

  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 16384);
  StringTable idents, strings;
  StringTable_init(&idents, &alloc);
  StringTable_init(&strings, &alloc);
  SourceMgr sm;
  SourceMgr_init(&sm);
  char *output = NULL;
  size_t outputSize = 0;
  FILE *stream = open_memstream(&output, &outputSize);
  TEST_ASSERT(stream != NULL, "open_memstream failed");
  SourceMgr_setDiagnosticStream(&sm, stream);

  PP pp;
  PP_init(&pp, &alloc, &sm, &idents, &strings);
  PPIncludeHandler handler;
  IncludeSearch_getHandler(&is, &handler);
  PP_setIncludeHandler(&pp, &handler);

  // The main file, read as the driver reads it.
  BufferZ content;
  const char *error;
  TEST_ASSERT(fa.read(fa.context, "m.c", &content, &error), "m.c is read");
  size_t readsBefore = mfa.readCalls;
  SourceBuffer *sb = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(
      sb, &content, StringTable_getString(&strings, StringRef_fromCString("m.c")), NULL);
  SourceMgr_addBuffer(&sm, sb);
  PP_startFile(&pp, sb, IncludeSearch_addMainFile(&is, StringRef_fromCString("m.c")));

  StringBuffer out;
  StringBuffer_init(&out);
  SMLoc inB = NULL;
  for (;;) {
    const Token *tok = PP_next(&pp);
    if (tok->kind == TOK_EOF)
      break;
    if (tok->kind == TOK_WHITESPACE)
      continue;
    if (out.length)
      StringBuffer_pushBack(&out, ' ');
    if (tok->kind == TOK_EOL) {
      StringBuffer_pushBack(&out, '$');
      continue;
    }
    StringBuffer_appendSequence(&out, tok->range.start, tok->range.end);
    if (!inB && tok->range.end - tok->range.start == 1 && tok->range.start[0] == 'B')
      inB = tok->range.start;
  }
  const char *expected =
      "B \"b.h\" $ S \"sys/s.h\" $ T \"sys/t.h\" $ G \"inc/g.h\" $ M \"m.c\" 3 $";
  if (strcmp(out.data, expected) != 0) {
    printf("  expected: '%s'\n  actual:   '%s'\n", expected, out.data);
    TEST_FAIL("unexpected output");
  }
  StringBuffer_done(&out);
  TEST_ASSERT_INT_EQ(4, mfa.readCalls - readsBefore, "every header is read once");
  TEST_ASSERT(inB != NULL, "the token B");

  fflush(stream);
  if (SourceMgr_getWarningCount(&sm) != 1 || SourceMgr_getErrorCount(&sm) != 0 ||
      !strstr(output, "In file included from m.c:2:\nb.h:1:9: warning: 'V' macro redefined") ||
      strstr(output, "sys/")) {
    printf("  diagnostics:\n%s\n", output);
    TEST_FAIL("one warning, in b.h");
  }

  PP_stop(&pp);
  PP_done(&pp);
  IncludeSearch_done(&is);
  MemFileAccess_done(&mfa);

  // The name and the text of an included buffer outlive the search and the file system.
  size_t mark = outputSize;
  SourceMgr_reportNote(&sm, inB, "here");
  fflush(stream);
  if (!strstr(output + mark, "b.h:2:1: note: here") || !strstr(output + mark, "B __FILE__")) {
    printf("  diagnostics:\n%s\n", output + mark);
    TEST_FAIL("a note in b.h after the release of the search");
  }

  SourceMgr_done(&sm);
  StringTable_done(&strings);
  StringTable_done(&idents);
  BumpAlloc_done(&alloc);
  fclose(stream);
  free(output);
}

int test_include_search_main(void) {
  printf("Running IncludeSearch tests...\n");
  test_mem_file_access();
  test_mem_file_access_empty_path();
  test_mem_file_access_reused_reason();
  test_mem_file_access_trailing_slash();
  test_search_order();
  test_duplicates();
  test_trailing_slash_dirs();
  test_devices();
  test_handles();
  test_main_identity();
  test_replaced_file();
  test_load();
  test_name_lifetime();
  test_add_after_lookup();
  test_with_pp();
  TEST_PASS();
  return 0;
}
