/// \file SearchFixture.c
/// Helpers for the unit tests of IncludeSearch.

#include "SearchFixture.h"

#include <inttypes.h>
#include <stdio.h>

void SearchFixture_init(SearchFixture *f) {
  MemFileAccess_init(&f->mfa);
  f->main = 0;
}

void SearchFixture_start(SearchFixture *f, const char *mainPath) {
  FileAccess fa;
  MemFileAccess_getFileAccess(&f->mfa, &fa);
  IncludeSearch_init(&f->is, &fa);
  IncludeSearch_getHandler(&f->is, &f->handler);
  if (mainPath)
    f->main = IncludeSearch_addMainFile(&f->is, StringRef_fromCString(mainPath));
}

void SearchFixture_addDir(SearchFixture *f, IncludeDirGroup group, const char *path) {
  IncludeSearch_addDir(&f->is, group, StringRef_fromCString(path));
}

void SearchFixture_done(SearchFixture *f) {
  IncludeSearch_done(&f->is);
  MemFileAccess_done(&f->mfa);
}

bool SearchFixture_findWithFlags(
    SearchFixture *f,
    const char *name,
    PPIncludeForm form,
    uintptr_t includer,
    unsigned flags,
    PPIncludeFile *file) {
  return f->handler.find(
      f->handler.context, StringRef_fromCString(name), form, includer, flags, file);
}

bool SearchFixture_find(
    SearchFixture *f,
    const char *name,
    PPIncludeForm form,
    uintptr_t includer,
    PPIncludeFile *file) {
  return SearchFixture_findWithFlags(f, name, form, includer, 0, file);
}

bool checkFindWithFlags(
    const char *row,
    SearchFixture *f,
    const char *name,
    PPIncludeForm form,
    uintptr_t includer,
    unsigned flags,
    const char *expected,
    bool isSystem,
    PPIncludeFile *file) {
  PPIncludeFile tmp;
  if (!file)
    file = &tmp;
  bool found = SearchFixture_findWithFlags(f, name, form, includer, flags, file);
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

bool checkFind(
    const char *row,
    SearchFixture *f,
    const char *name,
    PPIncludeForm form,
    uintptr_t includer,
    const char *expected,
    bool isSystem,
    PPIncludeFile *file) {
  return checkFindWithFlags(row, f, name, form, includer, 0, expected, isSystem, file);
}

void describeLists(IncludeSearch *is, StringBuffer *out) {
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
