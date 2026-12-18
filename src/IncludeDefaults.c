/// \file IncludeDefaults.c
/// Implementation of IncludeDefaults.

#include "IncludeDefaults.h"

#include "StringBuffer.h"

#include <assert.h>

/// Replace the contents of \p buf with \p prefix followed by \p path, with one '/' between
/// them unless \p prefix ends with one.
///
/// \param buf Receives the path (initialized).
/// \param prefix The directory in front, possibly empty.
/// \param path The path relative to \p prefix.
static void join(StringBuffer *buf, StringRef prefix, const char *path);

/// Add the path in \p buf to the system group of \p is.
///
/// \param is The search.
/// \param buf The path of the directory.
static void addSystemDir(IncludeSearch *is, const StringBuffer *buf);

static void join(StringBuffer *buf, StringRef prefix, const char *path) {
  StringBuffer_clear(buf);
  if (prefix.length)
    StringBuffer_appendSequence(buf, prefix.data, prefix.data + prefix.length);
  if (!prefix.length || prefix.data[prefix.length - 1] != '/')
    StringBuffer_pushBack(buf, '/');
  StringBuffer_append(buf, path);
}

static void addSystemDir(IncludeSearch *is, const StringBuffer *buf) {
  IncludeSearch_addDir(is, INCLUDE_DIR_SYSTEM, StringRef_fromData(buf->data, buf->length));
}

void IncludeDefaults_add(
    IncludeSearch *is,
    const Target *target,
    StringRef resourceDir,
    StringRef sysroot,
    IncludeDefaultsKind kind) {
  assert(is && "the search must not be NULL");
  StringBuffer buf;
  StringBuffer_init(&buf);
  bool all = kind == INCLUDE_DEFAULTS_ALL && target;
  if (all && target->os == TARGET_SYS_MACOS) {
    join(&buf, sysroot, "usr/local/include");
    addSystemDir(is, &buf);
  }
  if (resourceDir.length) {
    join(&buf, resourceDir, "include");
    addSystemDir(is, &buf);
  }
  if (all && target->os == TARGET_SYS_MACOS) {
    join(&buf, sysroot, "usr/include");
    addSystemDir(is, &buf);
  }
  if (all && target->os == TARGET_SYS_LINUX) {
    join(&buf, sysroot, "usr/local/include");
    addSystemDir(is, &buf);
    join(&buf, sysroot, "usr/");
    StringBuffer_append(&buf, target->name);
    StringBuffer_append(&buf, "/include");
    addSystemDir(is, &buf);
    join(&buf, sysroot, "usr/include/");
    StringBuffer_append(&buf, target->name);
    addSystemDir(is, &buf);
    join(&buf, sysroot, "usr/include");
    addSystemDir(is, &buf);
  }
  StringBuffer_done(&buf);
}
