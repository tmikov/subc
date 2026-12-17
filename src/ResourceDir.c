/// \file ResourceDir.c
/// Implementation of ResourceDir.

#include "ResourceDir.h"

#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#ifdef __APPLE__
#include <mach-o/dyld.h>
#include <stdint.h>
#endif

/// The size of the first buffer into which ResourceDir_readLink() reads; it doubles until the
/// text fits.
#define READ_LINK_FIRST_SIZE 256

/// The text the kernel appends to the target of /proc/self/exe when the executable was
/// unlinked or replaced after it started.
static const char kDeletedSuffix[] = " (deleted)";

/// Replace the contents of \p out with the absolute path \p path resolves to, or leave it
/// empty if \p path cannot be resolved.
///
/// \param path The path to resolve.
/// \param out Receives the resolved path (initialized and empty).
static void resolvePath(const char *path, StringBuffer *out);

static void resolvePath(const char *path, StringBuffer *out) {
  // realpath() allocates the result with malloc().
  char *resolved = realpath(path, NULL);
  if (!resolved)
    return;
  StringBuffer_append(out, resolved);
  free(resolved);
}

void ResourceDir_find(const char *argv0, StringBuffer *out) {
  StringBuffer exePath;
  StringBuffer_init(&exePath);
  StringBuffer first;
  StringBuffer_init(&first);
#ifdef __linux__
  // The kernel gives the resolved absolute path of the executable as the text of this link.
  // realpath() is not used: it fails when the executable was unlinked. A text that is not
  // absolute names no file of a file system.
  StringBuffer linkText;
  StringBuffer_init(&linkText);
  if (ResourceDir_readLink("/proc/self/exe", &linkText) && linkText.data[0] == '/') {
    ResourceDir_exeFromProcLink(StringRef_fromData(linkText.data, linkText.length), &exePath);
    ResourceDir_fromExecutable(StringRef_fromData(exePath.data, exePath.length), &first);
  }
  StringBuffer_done(&linkText);
#elif defined(__APPLE__)
  // The dynamic loader gives the path the executable was started with, which may be relative
  // or name a symbolic link: realpath() resolves it. When the buffer is too small, the call
  // fails and stores the size it needs.
  char fixed[1024];
  uint32_t size = sizeof(fixed);
  char *path = fixed;
  if (_NSGetExecutablePath(path, &size) != 0) {
    path = xmalloc(size);
    if (_NSGetExecutablePath(path, &size) != 0)
      path[0] = '\0';
  }
  if (path[0])
    resolvePath(path, &exePath);
  if (path != fixed)
    free(path);
  if (exePath.length)
    ResourceDir_fromExecutable(StringRef_fromData(exePath.data, exePath.length), &first);
#endif
  StringRef firstRef = StringRef_fromData(first.data, first.length);
  if (first.length && ResourceDir_hasInclude(firstRef)) {
    StringBuffer_clear(out);
    StringBuffer_appendStringBuffer(out, &first);
  } else {
    // argv[0] is resolved only when the first candidate is not good enough.
    StringBuffer second;
    StringBuffer_init(&second);
    ResourceDir_resolveArgv0(argv0, &exePath);
    if (exePath.length)
      ResourceDir_fromExecutable(StringRef_fromData(exePath.data, exePath.length), &second);
    ResourceDir_choose(firstRef, StringRef_fromData(second.data, second.length), out);
    StringBuffer_done(&second);
  }
  StringBuffer_done(&first);
  StringBuffer_done(&exePath);
}

void ResourceDir_choose(StringRef first, StringRef second, StringBuffer *out) {
  StringBuffer_clear(out);
  StringRef chosen;
  if (first.length && ResourceDir_hasInclude(first))
    chosen = first;
  else if (second.length && ResourceDir_hasInclude(second))
    chosen = second;
  else if (first.length)
    chosen = first;
  else
    chosen = second;
  if (chosen.length)
    StringBuffer_appendSequence(out, chosen.data, chosen.data + chosen.length);
}

bool ResourceDir_hasInclude(StringRef dir) {
  if (!dir.length)
    return false;
  StringBuffer path;
  StringBuffer_init(&path);
  StringBuffer_appendSequence(&path, dir.data, dir.data + dir.length);
  StringBuffer_append(&path, "/include");
  struct stat st;
  bool found = stat(path.data, &st) == 0 && S_ISDIR(st.st_mode);
  StringBuffer_done(&path);
  return found;
}

bool ResourceDir_readLink(const char *path, StringBuffer *out) {
  StringBuffer_clear(out);
  size_t size = READ_LINK_FIRST_SIZE;
  for (;;) {
    char *buf = xmalloc(size);
    ssize_t n = readlink(path, buf, size);
    // A text of exactly the size of the buffer may have been cut short.
    if (n >= 0 && (size_t)n < size)
      StringBuffer_appendSequence(out, buf, buf + n);
    free(buf);
    if (n < 0)
      return false;
    if ((size_t)n < size)
      return true;
    size *= 2;
  }
}

void ResourceDir_exeFromProcLink(StringRef linkText, StringBuffer *out) {
  StringBuffer_clear(out);
  StringBuffer_appendSequence(out, linkText.data, linkText.data + linkText.length);
  size_t suffixLen = sizeof(kDeletedSuffix) - 1;
  if (out->length < suffixLen ||
      memcmp(out->data + out->length - suffixLen, kDeletedSuffix, suffixLen) != 0)
    return;
  // A file whose name really ends in the suffix is the executable itself.
  struct stat st;
  if (stat(out->data, &st) == 0)
    return;
  StringBuffer_remove(out, out->length - suffixLen, suffixLen);
}

void ResourceDir_resolveArgv0(const char *argv0, StringBuffer *out) {
  StringBuffer_clear(out);
  // A name without '/' was found in PATH, which is not searched again here.
  if (!argv0 || !strchr(argv0, '/'))
    return;
  resolvePath(argv0, out);
}

#ifndef NDEBUG
/// \param path A path.
/// \return true if \p path is absolute and has no empty, "." or ".." component.
static bool isResolved(StringRef path) {
  if (!path.length || path.data[0] != '/')
    return false;
  // Each component starts after a '/'.
  size_t start = 1;
  for (size_t i = 1; i <= path.length; ++i) {
    if (i < path.length && path.data[i] != '/')
      continue;
    size_t len = i - start;
    // The root directory alone is the one path whose single component is empty.
    if (len == 0 && path.length != 1)
      return false;
    if (len == 1 && path.data[start] == '.')
      return false;
    if (len == 2 && path.data[start] == '.' && path.data[start + 1] == '.')
      return false;
    start = i + 1;
  }
  return true;
}
#endif

void ResourceDir_fromExecutable(StringRef exePath, StringBuffer *out) {
  assert(isResolved(exePath) && "the path of the executable must be resolved");
  StringBuffer_clear(out);
  // The '/' in front of the last component, and the one in front of the component before it.
  size_t last = exePath.length - 1;
  while (exePath.data[last] != '/')
    --last;
  if (last == 0)
    return;
  size_t prev = last - 1;
  while (exePath.data[prev] != '/')
    --prev;
  StringBuffer_appendSequence(out, exePath.data, exePath.data + prev);
  StringBuffer_append(out, "/lib/subc");
}
