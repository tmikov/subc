/// \file MemFileAccess.c
/// Implementation of MemFileAccess.

#include "MemFileAccess.h"

#include "xmalloc.h"

#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/// An object of the file system.
typedef struct MemObject {
  /// FILE_KIND_REGULAR or FILE_KIND_DIRECTORY.
  FileKind kind;
  /// The device status() reports.
  uint64_t device;
  /// The inode status() reports.
  uint64_t inode;
  /// The NUL-terminated text of a regular file (owned), or NULL for a directory.
  char *text;
  /// The length of \c text.
  size_t length;
  /// The NUL-terminated reason why reads fail (owned), or NULL if they succeed.
  char *unreadable;
} MemObject;

/// \return the object with number \p number.
static MemObject *getObject(MemFileAccess *mfa, uintptr_t number);

/// \return the number of the object registered at exactly \p path, or 0 if there is none.
static uintptr_t findExact(MemFileAccess *mfa, StringRef path);

/// \return the number of the object \p path names, or 0 if it names none: the registered
///   path, or a registered directory followed by one '/'.
static uintptr_t lookup(MemFileAccess *mfa, StringRef path);

/// Register \p path as a name of the object with number \p number. \p path must not be
/// registered yet.
static void registerPath(MemFileAccess *mfa, StringRef path, uintptr_t number);

/// Add a new object of kind \p kind, on device 1 and with its number as its inode.
/// \return its number.
static uintptr_t addObject(MemFileAccess *mfa, FileKind kind);

/// Add a new regular file with the text \p text. \return its number.
static uintptr_t addRegular(MemFileAccess *mfa, const char *text);

/// Make every directory part of \p path (each prefix before a '/' that is not empty) a
/// directory, unless the prefix names an object already, which must be a directory.
static void addParents(MemFileAccess *mfa, const char *path);

/// The status() function of the FileAccess.
static bool memStatus(void *context, const char *path, FileStatus *status);

/// The read() function of the FileAccess.
static bool memRead(void *context, const char *path, BufferZ *content, const char **error);

void MemFileAccess_init(MemFileAccess *mfa) {
  assert(mfa && "the MemFileAccess must not be NULL");
  VarSizeVector_init(&mfa->objects_, sizeof(MemObject));
  StringRefVoidTable_initWithCapacity(&mfa->paths_, 16);
  mfa->statusCalls = 0;
  mfa->readCalls = 0;
}

void MemFileAccess_done(MemFileAccess *mfa) {
  assert(mfa && "the MemFileAccess must not be NULL");
  for (size_t i = 0; i != mfa->objects_.size; ++i) {
    MemObject *obj = VarSizeVector_at(&mfa->objects_, i);
    free(obj->text);
    free(obj->unreadable);
  }
  VarSizeVector_done(&mfa->objects_);
  // No lookup happens between freeing the keys and finalizing the table.
  StringRefVoidTableIterator it;
  StringRefVoidTable_createIterator(&mfa->paths_, &it);
  StringRefVoidTableEntry *entry;
  while ((entry = StringRefVoidTable_iteratorNext(&it)) != NULL)
    free((char *)entry->key.data);
  StringRefVoidTable_done(&mfa->paths_);
}

void MemFileAccess_addFile(MemFileAccess *mfa, const char *path, const char *text) {
  assert(mfa && path && text && "the arguments must not be NULL");
  assert(path[0] && "the path must not be empty");
  addParents(mfa, path);
  assert(!lookup(mfa, StringRef_fromCString(path)) && "the path is registered already");
  registerPath(mfa, StringRef_fromCString(path), addRegular(mfa, text));
}

void MemFileAccess_addDir(MemFileAccess *mfa, const char *path) {
  assert(mfa && path && "the arguments must not be NULL");
  assert(path[0] && "the path must not be empty");
  // With one '/' at the end, the directory without it is a parent: it is added here and found
  // below.
  addParents(mfa, path);
  uintptr_t number = lookup(mfa, StringRef_fromCString(path));
  if (number) {
    assert(getObject(mfa, number)->kind == FILE_KIND_DIRECTORY && "the path is not a directory");
    return;
  }
  registerPath(mfa, StringRef_fromCString(path), addObject(mfa, FILE_KIND_DIRECTORY));
}

void MemFileAccess_addAlias(MemFileAccess *mfa, const char *path, const char *target) {
  assert(mfa && path && target && "the arguments must not be NULL");
  assert(path[0] && "the path must not be empty");
  assert(path[strlen(path) - 1] != '/' && "the path must not end with '/'");
  uintptr_t number = lookup(mfa, StringRef_fromCString(target));
  assert(number && "the target is not registered");
  addParents(mfa, path);
  assert(!lookup(mfa, StringRef_fromCString(path)) && "the path is registered already");
  registerPath(mfa, StringRef_fromCString(path), number);
}

void MemFileAccess_replaceFile(MemFileAccess *mfa, const char *path, const char *text) {
  assert(mfa && path && text && "the arguments must not be NULL");
  StringRefVoidTableEntry *entry =
      StringRefVoidTable_find(&mfa->paths_, StringRef_fromCString(path));
  assert(entry && "the path is not registered");
  assert(
      getObject(mfa, (uintptr_t)entry->value)->kind == FILE_KIND_REGULAR &&
      "the path is not a regular file");
  entry->value = (void *)addRegular(mfa, text);
}

void MemFileAccess_setUnreadable(MemFileAccess *mfa, const char *path, const char *reason) {
  assert(mfa && path && reason && "the arguments must not be NULL");
  uintptr_t number = lookup(mfa, StringRef_fromCString(path));
  assert(number && "the path is not registered");
  MemObject *obj = getObject(mfa, number);
  // The copy comes first: \p reason may be the old reason.
  char *copy = xstrdup(reason);
  free(obj->unreadable);
  obj->unreadable = copy;
}

void MemFileAccess_setDeviceInode(
    MemFileAccess *mfa,
    const char *path,
    uint64_t device,
    uint64_t inode) {
  assert(mfa && path && "the arguments must not be NULL");
  uintptr_t number = lookup(mfa, StringRef_fromCString(path));
  assert(number && "the path is not registered");
  MemObject *obj = getObject(mfa, number);
  obj->device = device;
  obj->inode = inode;
}

void MemFileAccess_getFileAccess(MemFileAccess *mfa, FileAccess *fa) {
  assert(mfa && fa && "the arguments must not be NULL");
  fa->context = mfa;
  fa->status = memStatus;
  fa->read = memRead;
}

static MemObject *getObject(MemFileAccess *mfa, uintptr_t number) {
  assert(number >= 1 && number <= mfa->objects_.size && "unknown object");
  return VarSizeVector_at(&mfa->objects_, number - 1);
}

static uintptr_t findExact(MemFileAccess *mfa, StringRef path) {
  // A real key must have data that is not NULL.
  if (!path.data)
    path.data = "";
  StringRefVoidTableEntry *entry = StringRefVoidTable_find(&mfa->paths_, path);
  return entry ? (uintptr_t)entry->value : 0;
}

static uintptr_t lookup(MemFileAccess *mfa, StringRef path) {
  uintptr_t number = findExact(mfa, path);
  if (number || path.length < 2 || path.data[path.length - 1] != '/')
    return number;
  number = findExact(mfa, StringRef_dropBack(path, 1));
  return number && getObject(mfa, number)->kind == FILE_KIND_DIRECTORY ? number : 0;
}

static void registerPath(MemFileAccess *mfa, StringRef path, uintptr_t number) {
  char *copy = xmalloc(path.length + 1);
  if (path.length)
    memcpy(copy, path.data, path.length);
  copy[path.length] = '\0';
  bool inserted;
  StringRefVoidTableEntry *entry =
      StringRefVoidTable_insertKey(&mfa->paths_, StringRef_fromData(copy, path.length), &inserted);
  assert(inserted && "the path is registered already");
  entry->value = (void *)number;
}

static uintptr_t addObject(MemFileAccess *mfa, FileKind kind) {
  MemObject *obj = VarSizeVector_pushBack(&mfa->objects_);
  obj->kind = kind;
  obj->device = 1;
  obj->inode = mfa->objects_.size;
  obj->text = NULL;
  obj->length = 0;
  obj->unreadable = NULL;
  return mfa->objects_.size;
}

static uintptr_t addRegular(MemFileAccess *mfa, const char *text) {
  uintptr_t number = addObject(mfa, FILE_KIND_REGULAR);
  MemObject *obj = getObject(mfa, number);
  obj->length = strlen(text);
  obj->text = xstrdup(text);
  return number;
}

static void addParents(MemFileAccess *mfa, const char *path) {
  for (size_t i = 0; path[i]; ++i) {
    if (path[i] != '/' || i == 0)
      continue;
    StringRef prefix = StringRef_fromData(path, i);
    uintptr_t number = lookup(mfa, prefix);
    if (number) {
      assert(getObject(mfa, number)->kind == FILE_KIND_DIRECTORY && "a parent is not a directory");
      continue;
    }
    registerPath(mfa, prefix, addObject(mfa, FILE_KIND_DIRECTORY));
  }
}

static bool memStatus(void *context, const char *path, FileStatus *status) {
  MemFileAccess *mfa = context;
  ++mfa->statusCalls;
  uintptr_t number = lookup(mfa, StringRef_fromCString(path));
  if (!number)
    return false;
  const MemObject *obj = getObject(mfa, number);
  status->kind = obj->kind;
  status->device = obj->device;
  status->inode = obj->inode;
  return true;
}

static bool memRead(void *context, const char *path, BufferZ *content, const char **error) {
  MemFileAccess *mfa = context;
  ++mfa->readCalls;
  uintptr_t number = lookup(mfa, StringRef_fromCString(path));
  if (!number) {
    *error = "No such file or directory";
    return false;
  }
  MemObject *obj = getObject(mfa, number);
  if (obj->kind != FILE_KIND_REGULAR) {
    *error = "Is a directory";
    return false;
  }
  if (obj->unreadable) {
    *error = obj->unreadable;
    return false;
  }
  char *data = xmalloc(obj->length + 1);
  memcpy(data, obj->text, obj->length + 1);
  BufferZ_init(content, data, data + obj->length, BufferZ_standardMallocDestructor, NULL);
  return true;
}
