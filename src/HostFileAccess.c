/// \file HostFileAccess.c
/// Implementation of HostFileAccess.

#include "HostFileAccess.h"

#include "FileReader.h"

#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

/// The status() function of the FileAccess: stat() of \p path.
static bool hostStatus(void *context, const char *path, FileStatus *status);

/// The read() function of the FileAccess: FileReader_readPath() of \p path, without mapping.
static bool hostRead(void *context, const char *path, BufferZ *content, const char **error);

void HostFileAccess_init(HostFileAccess *hfa) {
  assert(hfa && "the HostFileAccess must not be NULL");
  hfa->error_[0] = '\0';
}

void HostFileAccess_done(HostFileAccess *hfa) {
  assert(hfa && "the HostFileAccess must not be NULL");
  (void)hfa;
}

void HostFileAccess_getFileAccess(HostFileAccess *hfa, FileAccess *fa) {
  assert(hfa && fa && "the arguments must not be NULL");
  fa->context = hfa;
  fa->status = hostStatus;
  fa->read = hostRead;
}

static bool hostStatus(void *context, const char *path, FileStatus *status) {
  (void)context;
  struct stat st;
  if (stat(path, &st) != 0)
    return false;
  if (S_ISREG(st.st_mode))
    status->kind = FILE_KIND_REGULAR;
  else if (S_ISDIR(st.st_mode))
    status->kind = FILE_KIND_DIRECTORY;
  else
    status->kind = FILE_KIND_OTHER;
  status->device = (uint64_t)st.st_dev;
  status->inode = (uint64_t)st.st_ino;
  return true;
}

static bool hostRead(void *context, const char *path, BufferZ *content, const char **error) {
  HostFileAccess *hfa = context;
  if (FileReader_readPath(path, FILE_READER_DEFAULT, content))
    return true;
  // Copy the reason at once: anything called later may change errno or reuse strerror()'s
  // buffer.
  snprintf(hfa->error_, sizeof(hfa->error_), "%s", strerror(errno));
  *error = hfa->error_;
  return false;
}
