/// \file test_resource_dir.c
/// Unit tests for ResourceDir: the resource directory of an executable path, and, on files in a
/// temporary directory, the resolution of argv[0], the reading of symbolic links, the text of
/// /proc/self/exe and the choice between two candidates.

#include "ResourceDir.h"
#include "test_common.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/// The first check that failed, or NULL. Checks do not stop the test, so that the temporary
/// files are always removed; the test asserts on this once at the end.
static const char *s_failure;

/// The line of the first check that failed.
static int s_failureLine;

/// Record \p message as the failure unless \p cond holds or a failure was already recorded.
#define CHECK(cond, message)     \
  do {                           \
    if (!(cond) && !s_failure) { \
      s_failure = (message);     \
      s_failureLine = __LINE__;  \
    }                            \
  } while (0)

/// Size of the path buffers.
#define PATH_SIZE 512

/// \param sb A string buffer.
/// \param expected The expected contents.
/// \return true if \p sb holds exactly \p expected.
static bool bufferIs(const StringBuffer *sb, const char *expected) {
  return sb->length == strlen(expected) && memcmp(sb->data, expected, sb->length) == 0;
}

/// \param exePath The path of an executable.
/// \param expected The expected resource directory, empty for none.
/// \return true if ResourceDir_fromExecutable() gives \p expected for \p exePath.
static bool fromExecutableIs(const char *exePath, const char *expected) {
  StringBuffer out;
  StringBuffer_init(&out);
  ResourceDir_fromExecutable(StringRef_fromCString(exePath), &out);
  bool ok = bufferIs(&out, expected);
  StringBuffer_done(&out);
  return ok;
}

/// \param argv0 The argument.
/// \param expected The expected resolved path, empty for none.
/// \return true if ResourceDir_resolveArgv0() gives \p expected for \p argv0.
static bool resolveArgv0Is(const char *argv0, const char *expected) {
  StringBuffer out;
  StringBuffer_init(&out);
  ResourceDir_resolveArgv0(argv0, &out);
  bool ok = bufferIs(&out, expected);
  StringBuffer_done(&out);
  return ok;
}

/// The resource directory is the path without its last two components, followed by
/// "/lib/subc".
static void testFromExecutable(void) {
  TEST_ASSERT(
      fromExecutableIs("/prefix/bin/subc", "/prefix/lib/subc"),
      "/prefix/bin/subc gives /prefix/lib/subc");
  TEST_ASSERT(fromExecutableIs("/a/b/c/subc", "/a/b/lib/subc"), "/a/b/c/subc gives /a/b/lib/subc");
  TEST_ASSERT(fromExecutableIs("/bin/subc", "/lib/subc"), "/bin/subc gives /lib/subc");
  TEST_ASSERT(fromExecutableIs("/subc", ""), "an executable in the root directory gives nothing");
  TEST_ASSERT(fromExecutableIs("/", ""), "the root directory gives nothing");
}

#ifndef NDEBUG
/// Call ResourceDir_fromExecutable() with \p exePath.
static void fromExecutable(const char *exePath) {
  StringBuffer out;
  StringBuffer_init(&out);
  ResourceDir_fromExecutable(StringRef_fromCString(exePath), &out);
  StringBuffer_done(&out);
}
#endif

/// A path that is not resolved breaks the precondition of ResourceDir_fromExecutable().
static void testFromExecutableChecks(void) {
#ifndef NDEBUG
  // Not absolute, an empty component, a "." component and a ".." component.
  static const char *const paths[] = {
      "bin/subc", "/a//bin/subc", "/a/./bin/subc", "/a/../bin/subc"};
  for (size_t i = 0; i < sizeof(paths) / sizeof(paths[0]); ++i) {
    TEST_ASSERT_ABORTS_WITH(
        fromExecutable(paths[i]),
        "the path of the executable must be resolved",
        "a path that is not resolved is rejected");
  }
#endif
}

/// Make the directory bin, the file bin/subc and the symbolic link link -> bin/subc in \p dir.
///
/// \return true on success.
static bool makeFiles(const char *dir) {
  char path[PATH_SIZE];
  snprintf(path, sizeof(path), "%s/bin", dir);
  if (mkdir(path, 0700) != 0)
    return false;
  snprintf(path, sizeof(path), "%s/bin/subc", dir);
  FILE *f = fopen(path, "wb");
  if (!f)
    return false;
  if (fclose(f) != 0)
    return false;
  snprintf(path, sizeof(path), "%s/link", dir);
  return symlink("bin/subc", path) == 0;
}

/// Remove everything makeFiles(), checkReadLink() and checkExeFromProcLink() may have made in
/// \p dir, and \p dir itself.
static void removeFiles(const char *dir) {
  char path[PATH_SIZE];
  snprintf(path, sizeof(path), "%s/link", dir);
  unlink(path);
  snprintf(path, sizeof(path), "%s/longlink", dir);
  unlink(path);
  snprintf(path, sizeof(path), "%s/bin/subc (deleted)", dir);
  unlink(path);
  snprintf(path, sizeof(path), "%s/bin/subc", dir);
  unlink(path);
  snprintf(path, sizeof(path), "%s/bin", dir);
  rmdir(path);
  rmdir(dir);
}

/// Every spelling of bin/subc in \p dir resolves to the same absolute path; a name without '/'
/// and a path that does not exist give nothing.
static void checkResolveArgv0(const char *dir) {
  // The temporary directory may itself be reached through a symbolic link (/tmp on macOS).
  char *realDir = realpath(dir, NULL);
  CHECK(realDir != NULL, "the temporary directory should resolve");
  if (!realDir)
    return;
  char expected[PATH_SIZE];
  snprintf(expected, sizeof(expected), "%s/bin/subc", realDir);
  free(realDir);

  char path[PATH_SIZE];
  snprintf(path, sizeof(path), "%s/bin/subc", dir);
  CHECK(resolveArgv0Is(path, expected), "the plain path resolves");
  snprintf(path, sizeof(path), "%s/./bin/./subc", dir);
  CHECK(resolveArgv0Is(path, expected), "a path with /./ resolves to the same path");
  snprintf(path, sizeof(path), "%s/bin/../bin/subc", dir);
  CHECK(resolveArgv0Is(path, expected), "a path with /../ resolves to the same path");
  snprintf(path, sizeof(path), "%s/link", dir);
  CHECK(resolveArgv0Is(path, expected), "a symbolic link resolves to its target");

  CHECK(resolveArgv0Is("subc", ""), "a name without '/' gives nothing");
  snprintf(path, sizeof(path), "%s/bin/missing", dir);
  CHECK(resolveArgv0Is(path, ""), "a path that does not exist gives nothing");
}

/// \param path The path of a symbolic link.
/// \param expected The expected text of the link.
/// \return true if ResourceDir_readLink() reads \p expected from \p path.
static bool readLinkIs(const char *path, const char *expected) {
  StringBuffer out;
  StringBuffer_init(&out);
  bool ok = ResourceDir_readLink(path, &out) && bufferIs(&out, expected);
  StringBuffer_done(&out);
  return ok;
}

/// Symbolic links whose texts are shorter than, as long as and longer than the first buffer, and
/// several times longer, are read whole; a file that is not a link and a missing path give
/// nothing.
static void checkReadLink(const char *dir) {
  static const size_t lengths[] = {1, 255, 256, 257, 1000};
  char text[1001];
  char path[PATH_SIZE];
  snprintf(path, sizeof(path), "%s/longlink", dir);
  for (size_t i = 0; i < sizeof(lengths) / sizeof(lengths[0]); ++i) {
    // The text names nothing; only its length matters.
    memset(text, 'x', lengths[i]);
    text[lengths[i]] = '\0';
    unlink(path);
    if (symlink(text, path) != 0) {
      CHECK(false, "the long link should be created");
      return;
    }
    CHECK(readLinkIs(path, text), "the whole text of a link is read");
  }

  StringBuffer out;
  StringBuffer_init(&out);
  StringBuffer_append(&out, "old");
  snprintf(path, sizeof(path), "%s/bin/subc", dir);
  CHECK(!ResourceDir_readLink(path, &out) && out.length == 0, "a file is not a link");
  StringBuffer_append(&out, "old");
  snprintf(path, sizeof(path), "%s/missing", dir);
  CHECK(!ResourceDir_readLink(path, &out) && out.length == 0, "a missing path is not a link");
  StringBuffer_done(&out);
}

/// \param linkText The text of /proc/self/exe.
/// \param expected The expected path of the executable.
/// \return true if ResourceDir_exeFromProcLink() gives \p expected for \p linkText.
static bool exeFromProcLinkIs(const char *linkText, const char *expected) {
  StringBuffer out;
  StringBuffer_init(&out);
  ResourceDir_exeFromProcLink(StringRef_fromCString(linkText), &out);
  bool ok = bufferIs(&out, expected);
  StringBuffer_done(&out);
  return ok;
}

/// The suffix " (deleted)" is dropped from the text of /proc/self/exe only when no file has the
/// whole text as its path.
static void checkExeFromProcLink(const char *dir) {
  char path[PATH_SIZE];
  snprintf(path, sizeof(path), "%s/bin/subc (deleted)", dir);
  FILE *f = fopen(path, "wb");
  CHECK(f && fclose(f) == 0, "the file with the suffix should be created");

  char text[PATH_SIZE], expected[PATH_SIZE];
  snprintf(text, sizeof(text), "%s/bin/gone (deleted)", dir);
  snprintf(expected, sizeof(expected), "%s/bin/gone", dir);
  CHECK(exeFromProcLinkIs(text, expected), "the suffix of a missing path is dropped");
  CHECK(exeFromProcLinkIs(path, path), "the suffix of an existing file is kept");
  snprintf(text, sizeof(text), "%s/bin/subc", dir);
  CHECK(exeFromProcLinkIs(text, text), "a path without the suffix is kept");
  snprintf(text, sizeof(text), "%s/bin/gone", dir);
  CHECK(exeFromProcLinkIs(text, text), "a missing path without the suffix is kept");
  snprintf(text, sizeof(text), "%s/bin/gone(deleted)", dir);
  CHECK(exeFromProcLinkIs(text, text), "a suffix without its space is kept");
  CHECK(exeFromProcLinkIs("deleted)", "deleted)"), "a text shorter than the suffix is kept");
}

/// \param first The first candidate.
/// \param second The second candidate.
/// \param expected The expected choice, empty for none.
/// \return true if ResourceDir_choose() gives \p expected for \p first and \p second.
static bool chooseIs(const char *first, const char *second, const char *expected) {
  StringBuffer out;
  StringBuffer_init(&out);
  ResourceDir_choose(StringRef_fromCString(first), StringRef_fromCString(second), &out);
  bool ok = bufferIs(&out, expected);
  StringBuffer_done(&out);
  return ok;
}

/// The names of the candidates that makeCandidates() makes in a directory: two with an
/// "include" subdirectory, one without, one whose "include" is a file, and one that does not
/// exist.
static const char *const s_candidates[] = {"good1", "good2", "empty", "file", "missing"};

/// Make in \p dir: good1/include/, good2/include/, empty/, and file/include as a file.
///
/// \return true on success.
static bool makeCandidates(const char *dir) {
  char path[PATH_SIZE];
  static const char *const dirs[] = {
      "good1", "good1/include", "good2", "good2/include", "empty", "file"};
  for (size_t i = 0; i < sizeof(dirs) / sizeof(dirs[0]); ++i) {
    snprintf(path, sizeof(path), "%s/%s", dir, dirs[i]);
    if (mkdir(path, 0700) != 0)
      return false;
  }
  snprintf(path, sizeof(path), "%s/file/include", dir);
  FILE *f = fopen(path, "wb");
  return f && fclose(f) == 0;
}

/// Remove everything makeCandidates() may have made in \p dir.
static void removeCandidates(const char *dir) {
  char path[PATH_SIZE];
  snprintf(path, sizeof(path), "%s/file/include", dir);
  unlink(path);
  static const char *const dirs[] = {
      "good1/include", "good1", "good2/include", "good2", "empty", "file"};
  for (size_t i = 0; i < sizeof(dirs) / sizeof(dirs[0]); ++i) {
    snprintf(path, sizeof(path), "%s/%s", dir, dirs[i]);
    rmdir(path);
  }
}

/// The first candidate with an "include" directory is chosen; without one, the first that is
/// not empty.
static void checkChoose(const char *dir) {
  char c[sizeof(s_candidates) / sizeof(s_candidates[0])][PATH_SIZE];
  for (size_t i = 0; i < sizeof(s_candidates) / sizeof(s_candidates[0]); ++i)
    snprintf(c[i], sizeof(c[i]), "%s/%s", dir, s_candidates[i]);
  const char *good1 = c[0], *good2 = c[1], *empty = c[2], *file = c[3], *missing = c[4];

  CHECK(ResourceDir_hasInclude(StringRef_fromCString(good1)), "good1 has include");
  CHECK(!ResourceDir_hasInclude(StringRef_fromCString(empty)), "empty has no include");
  CHECK(!ResourceDir_hasInclude(StringRef_fromCString(file)), "a file named include is not one");
  CHECK(!ResourceDir_hasInclude(StringRef_fromCString(missing)), "missing has no include");
  CHECK(!ResourceDir_hasInclude(StringRef_fromCString("")), "an empty path has no include");

  CHECK(chooseIs(good1, good2, good1), "the first wins when both have include");
  CHECK(chooseIs(good1, empty, good1), "the first wins when only it has include");
  CHECK(chooseIs(good1, "", good1), "the first wins without a second");
  CHECK(chooseIs(empty, good2, good2), "the second wins when only it has include");
  CHECK(chooseIs(missing, good2, good2), "the second wins when the first does not exist");
  CHECK(chooseIs(file, good2, good2), "the second wins when the first has a file include");
  CHECK(chooseIs("", good2, good2), "the second wins without a first");
  CHECK(chooseIs(empty, missing, empty), "without include anywhere the first is kept");
  CHECK(chooseIs(empty, "", empty), "without include and a second the first is kept");
  CHECK(chooseIs("", missing, missing), "without include and a first the second is kept");
  CHECK(chooseIs("", "", ""), "two empty candidates give nothing");
}

int test_resource_dir_main(void) {
  printf("Testing ResourceDir...\n");

  testFromExecutable();
  testFromExecutableChecks();

  char dir[] = "/tmp/test_resource_dir_XXXXXX";
  TEST_ASSERT(mkdtemp(dir) != NULL, "mkdtemp() should succeed");

  s_failure = NULL;
  if (makeFiles(dir)) {
    checkResolveArgv0(dir);
    checkReadLink(dir);
    checkExeFromProcLink(dir);
  } else {
    s_failure = "the test files should be created";
    s_failureLine = __LINE__;
  }
  if (!s_failure) {
    if (makeCandidates(dir)) {
      checkChoose(dir);
    } else {
      s_failure = "the candidate directories should be created";
      s_failureLine = __LINE__;
    }
  }
  removeCandidates(dir);
  removeFiles(dir);

  if (s_failure)
    printf("FAIL: %s:%d: %s\n", __FILE__, s_failureLine, s_failure);
  TEST_ASSERT(s_failure == NULL, "every check should pass");

  TEST_PASS();
  return 0;
}
