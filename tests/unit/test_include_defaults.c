/// \file test_include_defaults.c
/// Tests for IncludeDefaults, over the in-memory file system MemFileAccess, for every target.

#include "test_common.h"

#include "CompilerSupport.h"
#include "IncludeDefaults.h"
#include "SearchFixture.h"
#include "StringBuffer.h"
#include "Target.h"

#include <stdio.h>
#include <string.h>

/// The names of the targets every case runs for.
static const char *const s_targetNames[] = {"x86_64-linux-gnu", "aarch64-linux-gnu"};

/// \return the target named \p name, which must be known.
static const Target *findTarget(const char *name);

/// Replace every '@' of \p pattern with \p name.
///
/// \param pattern The pattern.
/// \param name The replacement.
/// \param out Receives the result (initialized and empty).
static void expand(const char *pattern, const char *name, StringBuffer *out);

/// Add the C library's default directories of the target \p name under \p sysroot (which does
/// not end with '/') to the file system of \p f.
///
/// \param f The fixture.
/// \param sysroot The sysroot.
/// \param name The name of the target.
static void addLibcDirs(SearchFixture *f, const char *sysroot, const char *name);

/// Compare the lists of \p f with \p expected, where '@' stands for \p name; print the details
/// on a mismatch.
///
/// \param row The name of the case.
/// \param name The name of the target.
/// \param f The fixture.
/// \param expected The expected description (see describeLists()).
/// \return true if they are equal.
static bool checkLists(const char *row, const char *name, SearchFixture *f, const char *expected);

static const Target *findTarget(const char *name) {
  const Target *target = Target_find(StringRef_fromCString(name));
  TEST_ASSERT(target != NULL, "the target is known");
  return target;
}

static void expand(const char *pattern, const char *name, StringBuffer *out) {
  for (const char *p = pattern; *p; ++p) {
    if (*p == '@')
      StringBuffer_append(out, name);
    else
      StringBuffer_pushBack(out, *p);
  }
}

static void addLibcDirs(SearchFixture *f, const char *sysroot, const char *name) {
  static const char *const patterns[] = {
      "/usr/local/include", "/usr/@/include", "/usr/include/@", "/usr/include"};
  for (size_t i = 0; i != COUNT_OF(patterns); ++i) {
    StringBuffer path;
    StringBuffer_initFromCString(&path, sysroot);
    expand(patterns[i], name, &path);
    MemFileAccess_addDir(&f->mfa, path.data);
    StringBuffer_done(&path);
  }
}

static bool checkLists(const char *row, const char *name, SearchFixture *f, const char *expected) {
  StringBuffer want, actual;
  StringBuffer_init(&want);
  StringBuffer_init(&actual);
  expand(expected, name, &want);
  describeLists(&f->is, &actual);
  bool ok = strcmp(want.data, actual.data) == 0;
  if (!ok)
    printf("  %s, %s:\n    expected '%s'\n    actual   '%s'\n", row, name, want.data, actual.data);
  StringBuffer_done(&actual);
  StringBuffer_done(&want);
  return ok;
}

/// A call of IncludeDefaults_add() with every directory present, and the lists that result.
typedef struct DefaultsRow {
  /// The name of the case.
  const char *name;
  /// Whether the call has the target, rather than NULL.
  bool hasTarget;
  /// The resource directory.
  const char *resourceDir;
  /// The sysroot.
  const char *sysroot;
  /// Which directories to add.
  IncludeDefaultsKind kind;
  /// The expected lists (see describeLists()); '@' stands for the name of the target.
  const char *lists;
} DefaultsRow;

/// The prefix of the lists: the system directory added before the defaults.
#define PRE "/pre:system "
/// The suffix of the lists: the after directory.
#define POST " /post:after"
/// The defaults under the sysroot /sr.
#define SR_LIBC " " SR_LIBC_ALONE
/// The defaults under the sysroot /sr, without the space in front.
#define SR_LIBC_ALONE                                                               \
  "/sr/usr/local/include:system /sr/usr/@/include:system /sr/usr/include/@:system " \
  "/sr/usr/include:system"
/// The defaults with no sysroot.
#define LIBC \
  " /usr/local/include:system /usr/@/include:system /usr/include/@:system /usr/include:system"

/// The lists for each call, with every directory present.
static void test_lists(void) {
  printf("Testing the lists of default directories...\n");
  // clang-format off
  static const DefaultsRow rows[] = {
      {"all", true, "/r", "/sr", INCLUDE_DEFAULTS_ALL, PRE "/r/include:system" SR_LIBC POST},
      {"sysroot with '/'", true, "/r", "/sr/", INCLUDE_DEFAULTS_ALL,
       PRE "/r/include:system" SR_LIBC POST},
      {"resource directory with '/'", true, "/r/", "/sr", INCLUDE_DEFAULTS_ALL,
       PRE "/r/include:system" SR_LIBC POST},
      {"no resource directory", true, "", "/sr", INCLUDE_DEFAULTS_ALL, "/pre:system" SR_LIBC POST},
      {"no sysroot", true, "/r", "", INCLUDE_DEFAULTS_ALL, PRE "/r/include:system" LIBC POST},
      {"sysroot '/'", true, "/r", "/", INCLUDE_DEFAULTS_ALL, PRE "/r/include:system" LIBC POST},
      {"own", true, "/r", "/sr", INCLUDE_DEFAULTS_OWN, PRE "/r/include:system" POST},
      {"own, no resource directory", true, "", "/sr", INCLUDE_DEFAULTS_OWN, "/pre:system" POST},
      {"no target", false, "/r", "/sr", INCLUDE_DEFAULTS_ALL, PRE "/r/include:system" POST},
      {"no target, own", false, "/r", "/sr", INCLUDE_DEFAULTS_OWN, PRE "/r/include:system" POST},
  };
  // clang-format on
  unsigned failures = 0;
  for (size_t t = 0; t != COUNT_OF(s_targetNames); ++t) {
    const char *name = s_targetNames[t];
    for (size_t r = 0; r != COUNT_OF(rows); ++r) {
      const DefaultsRow *row = &rows[r];
      SearchFixture f;
      SearchFixture_init(&f);
      MemFileAccess_addDir(&f.mfa, "/pre");
      MemFileAccess_addDir(&f.mfa, "/post");
      MemFileAccess_addDir(&f.mfa, "/r/include");
      // What an empty resource directory would give if it were not left out.
      MemFileAccess_addDir(&f.mfa, "/include");
      addLibcDirs(&f, "", name);
      addLibcDirs(&f, "/sr", name);
      SearchFixture_start(&f, NULL);
      SearchFixture_addDir(&f, INCLUDE_DIR_SYSTEM, "/pre");
      SearchFixture_addDir(&f, INCLUDE_DIR_AFTER, "/post");
      IncludeDefaults_add(
          &f.is,
          row->hasTarget ? findTarget(name) : NULL,
          StringRef_fromCString(row->resourceDir),
          StringRef_fromCString(row->sysroot),
          row->kind);
      if (!checkLists(row->name, name, &f, row->lists))
        ++failures;
      SearchFixture_done(&f);
    }
  }
  if (failures) {
    printf("  %u cases failed\n", failures);
    TEST_FAIL("unexpected lists");
  }
}

/// The directories that do not exist are dropped; the rest keep their order.
static void test_missing(void) {
  printf("Testing missing default directories...\n");
  for (size_t t = 0; t != COUNT_OF(s_targetNames); ++t) {
    const char *name = s_targetNames[t];
    SearchFixture f;
    SearchFixture_init(&f);
    StringBuffer path;
    StringBuffer_init(&path);
    expand("/usr/include/@", name, &path);
    MemFileAccess_addDir(&f.mfa, path.data);
    StringBuffer_done(&path);
    MemFileAccess_addDir(&f.mfa, "/usr/local/include");
    SearchFixture_start(&f, NULL);
    IncludeDefaults_add(
        &f.is,
        findTarget(name),
        StringRef_fromCString("/r"),
        StringRef_empty(),
        INCLUDE_DEFAULTS_ALL);
    TEST_ASSERT(
        checkLists(
            "missing",
            name,
            &f,
            "/usr/local/include:system /usr/include/@:system /usr/include:system"),
        "only the existing directories remain, in order");
    SearchFixture_done(&f);
  }
}

/// subc's own include directory does not exist and the other four do: it is dropped, and the
/// rest keep their order.
static void test_missing_own(void) {
  printf("Testing a missing own directory...\n");
  for (size_t t = 0; t != COUNT_OF(s_targetNames); ++t) {
    const char *name = s_targetNames[t];
    SearchFixture f;
    SearchFixture_init(&f);
    MemFileAccess_addDir(&f.mfa, "/r");
    addLibcDirs(&f, "/sr", name);
    SearchFixture_start(&f, NULL);
    IncludeDefaults_add(
        &f.is,
        findTarget(name),
        StringRef_fromCString("/r"),
        StringRef_fromCString("/sr"),
        INCLUDE_DEFAULTS_ALL);
    TEST_ASSERT(
        checkLists("missing own", name, &f, SR_LIBC_ALONE), "only the C library's directories");
    SearchFixture_done(&f);
  }
}

/// The resource directory and the sysroot are used up to their length, whatever follows them
/// in memory; a resource directory of NULL data and zero length is none.
static void test_string_refs(void) {
  printf("Testing the extent of the resource directory and the sysroot...\n");
  // "/r" and "/sr" followed by more text.
  static const char resourceText[] = "/rest";
  static const char sysrootText[] = "/srx/y";
  for (size_t t = 0; t != COUNT_OF(s_targetNames); ++t) {
    const char *name = s_targetNames[t];
    for (int nullResource = 0; nullResource != 2; ++nullResource) {
      SearchFixture f;
      SearchFixture_init(&f);
      MemFileAccess_addDir(&f.mfa, "/r/include");
      MemFileAccess_addDir(&f.mfa, "/rest/include");
      // What a resource directory of NULL data would give if it were not left out.
      MemFileAccess_addDir(&f.mfa, "/include");
      addLibcDirs(&f, "/sr", name);
      addLibcDirs(&f, "/srx/y", name);
      SearchFixture_start(&f, NULL);
      IncludeDefaults_add(
          &f.is,
          findTarget(name),
          nullResource ? StringRef_fromData(NULL, 0) : StringRef_fromData(resourceText, 2),
          StringRef_fromData(sysrootText, 3),
          INCLUDE_DEFAULTS_ALL);
      TEST_ASSERT(
          checkLists(
              nullResource ? "NULL resource directory" : "longer buffers",
              name,
              &f,
              nullResource ? SR_LIBC_ALONE : "/r/include:system" SR_LIBC),
          "the directories are formed from the given lengths");
      SearchFixture_done(&f);
    }
  }
}

/// A default directory that the command line also gives: an angled duplicate of a system
/// directory is dropped, and a later duplicate within the system group is dropped.
static void test_duplicates(void) {
  printf("Testing default directories given by the command line...\n");
  for (size_t t = 0; t != COUNT_OF(s_targetNames); ++t) {
    const char *name = s_targetNames[t];
    SearchFixture f;
    SearchFixture_init(&f);
    MemFileAccess_addDir(&f.mfa, "/a");
    MemFileAccess_addDir(&f.mfa, "/r/include");
    MemFileAccess_addFile(&f.mfa, "/usr/include/only.h", "");
    addLibcDirs(&f, "", name);
    SearchFixture_start(&f, NULL);
    SearchFixture_addDir(&f, INCLUDE_DIR_ANGLED, "/usr/include");
    SearchFixture_addDir(&f, INCLUDE_DIR_ANGLED, "/a");
    SearchFixture_addDir(&f, INCLUDE_DIR_SYSTEM, "/usr/local/include");
    IncludeDefaults_add(
        &f.is,
        findTarget(name),
        StringRef_fromCString("/r"),
        StringRef_empty(),
        INCLUDE_DEFAULTS_ALL);
    TEST_ASSERT(
        checkLists(
            "duplicates",
            name,
            &f,
            "/a:angled /usr/local/include:system /r/include:system /usr/@/include:system "
            "/usr/include/@:system /usr/include:system"),
        "the duplicate rules of IncludeSearch apply");
    TEST_ASSERT(
        checkFind(
            "-I /usr/include",
            &f,
            "only.h",
            PP_INCLUDE_ANGLED,
            0,
            "/usr/include/only.h",
            true,
            NULL),
        "a header of /usr/include is a system header");
    SearchFixture_done(&f);
  }
}

/// Lookups through the default directories.
static void test_lookup(void) {
  printf("Testing lookups in the default directories...\n");
  for (size_t t = 0; t != COUNT_OF(s_targetNames); ++t) {
    const char *name = s_targetNames[t];
    SearchFixture f;
    SearchFixture_init(&f);
    StringBuffer path;
    StringBuffer_init(&path);
    expand("/sr/usr/include/@/x.h", name, &path);
    MemFileAccess_addFile(&f.mfa, path.data, "");
    MemFileAccess_addFile(&f.mfa, "/sr/usr/include/x.h", "");
    MemFileAccess_addFile(&f.mfa, "/r/include/y.h", "");
    MemFileAccess_addFile(&f.mfa, "/sr/usr/include/y.h", "");
    SearchFixture_start(&f, NULL);
    IncludeDefaults_add(
        &f.is,
        findTarget(name),
        StringRef_fromCString("/r"),
        StringRef_fromCString("/sr"),
        INCLUDE_DEFAULTS_ALL);
    TEST_ASSERT(
        checkFind("<x.h>", &f, "x.h", PP_INCLUDE_ANGLED, 0, path.data, true, NULL),
        "the directory of the target comes first");
    TEST_ASSERT(
        checkFind("<y.h>", &f, "y.h", PP_INCLUDE_ANGLED, 0, "/r/include/y.h", true, NULL),
        "subc's own headers come first");
    StringBuffer_done(&path);
    SearchFixture_done(&f);
  }
}

/// The names of the macOS targets; their lists are the same.
static const char *const s_macNames[] = {"arm64-apple-macos", "x86_64-apple-macos"};

/// One call of IncludeDefaults_add() for a macOS target, over a file system where the
/// directories of the sysroot /sr, of the machine root and of Linux's layout all exist.
typedef struct MacRow {
  /// The name of the case.
  const char *name;
  /// The resource directory.
  const char *resourceDir;
  /// The sysroot.
  const char *sysroot;
  /// Which directories to add.
  IncludeDefaultsKind kind;
  /// Whether the call is preceded by an -isystem directory, and followed by an -idirafter one.
  bool withCommandLine;
  /// The expected lists.
  const char *lists;
} MacRow;

/// The directories of a macOS target, with every directory present.
static void test_macos(void) {
  printf("Testing the default directories of a macOS target...\n");
  // clang-format off
  static const MacRow rows[] = {
      {"all", "/r", "/sr", INCLUDE_DEFAULTS_ALL, false,
       "/sr/usr/local/include:system /r/include:system /sr/usr/include:system"},
      {"sysroot with '/'", "/r", "/sr/", INCLUDE_DEFAULTS_ALL, false,
       "/sr/usr/local/include:system /r/include:system /sr/usr/include:system"},
      {"no resource directory", "", "/sr", INCLUDE_DEFAULTS_ALL, false,
       "/sr/usr/local/include:system /sr/usr/include:system"},
      {"no sysroot", "/r", "", INCLUDE_DEFAULTS_ALL, false,
       "/usr/local/include:system /r/include:system /usr/include:system"},
      {"own", "/r", "/sr", INCLUDE_DEFAULTS_OWN, false, "/r/include:system"},
      {"own, no resource directory", "", "/sr", INCLUDE_DEFAULTS_OWN, false, ""},
      {"command line", "/r", "/sr", INCLUDE_DEFAULTS_ALL, true,
       "/pre:system /sr/usr/local/include:system /r/include:system /sr/usr/include:system "
       "/post:after"},
  };
  // clang-format on
  unsigned failures = 0;
  for (size_t t = 0; t != COUNT_OF(s_macNames); ++t) {
    const char *name = s_macNames[t];
    for (size_t r = 0; r != COUNT_OF(rows); ++r) {
      const MacRow *row = &rows[r];
      SearchFixture f;
      SearchFixture_init(&f);
      MemFileAccess_addDir(&f.mfa, "/pre");
      MemFileAccess_addDir(&f.mfa, "/post");
      MemFileAccess_addDir(&f.mfa, "/r/include");
      MemFileAccess_addDir(&f.mfa, "/include");
      // Linux's directories exist too, and must not be used.
      addLibcDirs(&f, "", name);
      addLibcDirs(&f, "/sr", name);
      SearchFixture_start(&f, NULL);
      if (row->withCommandLine) {
        SearchFixture_addDir(&f, INCLUDE_DIR_SYSTEM, "/pre");
        SearchFixture_addDir(&f, INCLUDE_DIR_AFTER, "/post");
      }
      IncludeDefaults_add(
          &f.is,
          findTarget(name),
          StringRef_fromCString(row->resourceDir),
          StringRef_fromCString(row->sysroot),
          row->kind);
      if (!checkLists(row->name, name, &f, row->lists))
        ++failures;
      SearchFixture_done(&f);
    }
  }
  if (failures) {
    printf("  %u cases failed\n", failures);
    TEST_FAIL("unexpected lists");
  }
}

/// Only the directories that exist remain, in order, for a macOS target.
static void test_macos_missing(void) {
  printf("Testing missing default directories of a macOS target...\n");
  for (size_t t = 0; t != COUNT_OF(s_macNames); ++t) {
    const char *name = s_macNames[t];
    SearchFixture f;
    SearchFixture_init(&f);
    MemFileAccess_addDir(&f.mfa, "/sr/usr/include");
    MemFileAccess_addDir(&f.mfa, "/r/include");
    SearchFixture_start(&f, NULL);
    IncludeDefaults_add(
        &f.is,
        findTarget(name),
        StringRef_fromCString("/r"),
        StringRef_fromCString("/sr"),
        INCLUDE_DEFAULTS_ALL);
    TEST_ASSERT(
        checkLists("missing", name, &f, "/r/include:system /sr/usr/include:system"),
        "only the existing directories remain, in order");
    SearchFixture_done(&f);
    SearchFixture_init(&f);
    MemFileAccess_addDir(&f.mfa, "/sr/usr/local/include");
    SearchFixture_start(&f, NULL);
    IncludeDefaults_add(
        &f.is,
        findTarget(name),
        StringRef_fromCString("/r"),
        StringRef_fromCString("/sr"),
        INCLUDE_DEFAULTS_ALL);
    TEST_ASSERT(
        checkLists("only local", name, &f, "/sr/usr/local/include:system"),
        "a lone existing directory remains");
    SearchFixture_done(&f);
  }
}

/// For a macOS target, /usr/local/include comes before subc's own headers.
static void test_macos_lookup(void) {
  printf("Testing lookups in the default directories of a macOS target...\n");
  for (size_t t = 0; t != COUNT_OF(s_macNames); ++t) {
    SearchFixture f;
    SearchFixture_init(&f);
    MemFileAccess_addFile(&f.mfa, "/sr/usr/local/include/x.h", "");
    MemFileAccess_addFile(&f.mfa, "/r/include/x.h", "");
    MemFileAccess_addFile(&f.mfa, "/r/include/y.h", "");
    MemFileAccess_addFile(&f.mfa, "/sr/usr/include/y.h", "");
    SearchFixture_start(&f, NULL);
    IncludeDefaults_add(
        &f.is,
        findTarget(s_macNames[t]),
        StringRef_fromCString("/r"),
        StringRef_fromCString("/sr"),
        INCLUDE_DEFAULTS_ALL);
    TEST_ASSERT(
        checkFind(
            "<x.h>", &f, "x.h", PP_INCLUDE_ANGLED, 0, "/sr/usr/local/include/x.h", true, NULL),
        "/usr/local/include comes first");
    TEST_ASSERT(
        checkFind("<y.h>", &f, "y.h", PP_INCLUDE_ANGLED, 0, "/r/include/y.h", true, NULL),
        "subc's own headers come before /usr/include");
    SearchFixture_done(&f);
  }
}

int test_include_defaults_main(void) {
  printf("Running IncludeDefaults tests...\n");
  test_lists();
  test_missing();
  test_missing_own();
  test_string_refs();
  test_duplicates();
  test_lookup();
  test_macos();
  test_macos_missing();
  test_macos_lookup();
  TEST_PASS();
  return 0;
}
