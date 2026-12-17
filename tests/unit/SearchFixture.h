#ifndef SEARCH_FIXTURE_H
#define SEARCH_FIXTURE_H

/// \file SearchFixture.h
/// Helpers for the unit tests of IncludeSearch: a search over a MemFileAccess, with its handler,
/// a check of the result of a lookup and a description of the lists.

#include "IncludeSearch.h"
#include "MemFileAccess.h"
#include "PPInclude.h"
#include "StringBuffer.h"

#include <stdbool.h>
#include <stdint.h>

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
void SearchFixture_init(SearchFixture *f);

/// Initialize the search of \p f over its file system, and make \p mainPath its main file.
///
/// \param f The fixture.
/// \param mainPath The path of the main file, or NULL for none.
void SearchFixture_start(SearchFixture *f, const char *mainPath);

/// Add a directory to the search of \p f.
///
/// \param f The fixture.
/// \param group The group.
/// \param path The path.
void SearchFixture_addDir(SearchFixture *f, IncludeDirGroup group, const char *path);

/// Release \p f.
///
/// \param f The fixture.
void SearchFixture_done(SearchFixture *f);

/// Call the handler's find() with \p flags.
///
/// \param f The fixture.
/// \param name The name between the delimiters.
/// \param form The form.
/// \param includer The handle of the including file, or 0.
/// \param flags The flags (PP_INCLUDE_FLAG_*).
/// \param file Receives the result.
/// \return what find() returns.
bool SearchFixture_findWithFlags(
    SearchFixture *f,
    const char *name,
    PPIncludeForm form,
    uintptr_t includer,
    unsigned flags,
    PPIncludeFile *file);

/// SearchFixture_findWithFlags() with no flags.
///
/// \param f The fixture.
/// \param name The name between the delimiters.
/// \param form The form.
/// \param includer The handle of the including file, or 0.
/// \param file Receives the result.
/// \return what find() returns.
bool SearchFixture_find(
    SearchFixture *f,
    const char *name,
    PPIncludeForm form,
    uintptr_t includer,
    PPIncludeFile *file);

/// Check that find() of \p name with \p flags finds \p expected, with the system mark
/// \p isSystem, or that it finds nothing if \p expected is NULL; print the details on a mismatch.
///
/// \param row The name of the case.
/// \param f The fixture.
/// \param name The name between the delimiters.
/// \param form The form.
/// \param includer The handle of the including file, or 0.
/// \param flags The flags (PP_INCLUDE_FLAG_*).
/// \param expected The expected name of the result, or NULL.
/// \param isSystem The expected system mark.
/// \param file Receives the result, unless it is NULL.
/// \return true if the result is as expected.
bool checkFindWithFlags(
    const char *row,
    SearchFixture *f,
    const char *name,
    PPIncludeForm form,
    uintptr_t includer,
    unsigned flags,
    const char *expected,
    bool isSystem,
    PPIncludeFile *file);

/// checkFindWithFlags() with no flags.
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
bool checkFind(
    const char *row,
    SearchFixture *f,
    const char *name,
    PPIncludeForm form,
    uintptr_t includer,
    const char *expected,
    bool isSystem,
    PPIncludeFile *file);

/// Describe the lists of \p is: "PATH:GROUP" for each directory, separated by single spaces,
/// where GROUP is "quote", "angled", "system" or "after".
///
/// \param is The search.
/// \param out Receives the description (initialized and empty).
void describeLists(IncludeSearch *is, StringBuffer *out);

#endif // SEARCH_FIXTURE_H
