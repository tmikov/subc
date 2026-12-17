/// \file IncludeSearch.c
/// Implementation of IncludeSearch.

#include "IncludeSearch.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

/// The place of a file found with no place in the lists: in the directory of the including
/// file, or by an absolute name.
#define NO_PLACE SIZE_MAX

/// A directory of the lists.
typedef struct IncludeDir {
  /// The path, NUL-terminated, in the allocator of the search.
  StringRef path;
  /// The group.
  IncludeDirGroup group;
  /// What the FileAccess says about the path, while the lists are being fixed.
  FileStatus status;
} IncludeDir;

/// A found file: a distinct pair of a path and the place it was found through.
typedef struct IncludeRecord {
  /// The path, NUL-terminated, in the allocator of the search.
  StringRef path;
  /// The index of the directory in the fixed lists, or NO_PLACE.
  size_t place;
  /// The identity of the file.
  uintptr_t identity;
  /// Whether the file is a system header: it was found in a system or after directory.
  bool isSystem;
  /// The handle of the previous record with the same path, or 0.
  uintptr_t samePath;
} IncludeRecord;

/// \return a NUL-terminated copy of \p str in the allocator of \p is.
static StringRef copyString(IncludeSearch *is, StringRef str);

/// Fix the lists, unless they are fixed: order the directories by group and remove the
/// duplicates.
static void fixLists(IncludeSearch *is);

/// \return whether \p a and \p b name the same object.
static bool sameObject(const FileStatus *a, const FileStatus *b);

/// \return the identity of the object described by \p status, a new one if it has none yet.
static uintptr_t getIdentity(IncludeSearch *is, const FileStatus *status);

/// \return the handle of the record of (\p path, \p place), made if there is none yet. The
///   record gets the identity of \p status; if \p status is NULL, a new record gets a new
///   identity and an existing one keeps its identity.
static uintptr_t
getRecord(IncludeSearch *is, StringRef path, size_t place, const FileStatus *status);

/// \return the record with handle \p handle.
static IncludeRecord *getRecordByHandle(IncludeSearch *is, uintptr_t handle);

/// \return whether the candidate path is a regular file; \p status receives what the
///   FileAccess says about it.
static bool candidateIsRegular(IncludeSearch *is, FileStatus *status);

/// Describe the record with handle \p handle in \p file.
static void fillFile(IncludeSearch *is, uintptr_t handle, PPIncludeFile *file);

/// The find() of the handler (see PPIncludeHandler).
static bool searchFind(
    void *context,
    StringRef name,
    PPIncludeForm form,
    uintptr_t includer,
    unsigned flags,
    PPIncludeFile *file);

/// The load() of the handler (see PPIncludeHandler).
static bool
searchLoad(void *context, const PPIncludeFile *file, BufferZ *content, const char **error);

void IncludeSearch_init(IncludeSearch *is, const FileAccess *fa) {
  assert(is && fa && "the arguments must not be NULL");
  assert(fa->status && fa->read && "both functions of the FileAccess must be set");
  is->fa_ = *fa;
  BumpAlloc_init(&is->alloc_, 4096, 65536, 16384);
  VarSizeVector_init(&is->dirs_, sizeof(IncludeDir));
  is->fixed_ = false;
  is->firstNonQuote_ = 0;
  VarSizeVector_init(&is->records_, sizeof(IncludeRecord));
  StringRefVoidTable_initWithCapacity(&is->recordsByPath_, 64);
  StringRefVoidTable_initWithCapacity(&is->identities_, 64);
  is->identityCount_ = 0;
  StringBuffer_init(&is->candidate_);
}

void IncludeSearch_done(IncludeSearch *is) {
  assert(is && "the IncludeSearch must not be NULL");
  StringBuffer_done(&is->candidate_);
  StringRefVoidTable_done(&is->identities_);
  StringRefVoidTable_done(&is->recordsByPath_);
  VarSizeVector_done(&is->records_);
  VarSizeVector_done(&is->dirs_);
  BumpAlloc_done(&is->alloc_);
}

void IncludeSearch_addDir(IncludeSearch *is, IncludeDirGroup group, StringRef path) {
  assert(is && "the IncludeSearch must not be NULL");
  assert(!is->fixed_ && "directories cannot be added after the first lookup");
  assert(group >= INCLUDE_DIR_QUOTE && group <= INCLUDE_DIR_AFTER && "invalid group");
  IncludeDir *dir = VarSizeVector_pushBack(&is->dirs_);
  dir->path = copyString(is, path);
  dir->group = group;
}

uintptr_t IncludeSearch_addMainFile(IncludeSearch *is, StringRef path) {
  assert(is && "the IncludeSearch must not be NULL");
  StringBuffer_clear(&is->candidate_);
  if (path.length)
    StringBuffer_appendSequence(&is->candidate_, path.data, path.data + path.length);
  FileStatus status;
  bool exists = is->fa_.status(is->fa_.context, is->candidate_.data, &status);
  return getRecord(is, path, NO_PLACE, exists ? &status : NULL);
}

void IncludeSearch_getHandler(IncludeSearch *is, PPIncludeHandler *handler) {
  assert(is && handler && "the arguments must not be NULL");
  handler->context = is;
  handler->find = searchFind;
  handler->load = searchLoad;
}

size_t IncludeSearch_getDirCount(IncludeSearch *is) {
  assert(is && "the IncludeSearch must not be NULL");
  fixLists(is);
  return is->dirs_.size;
}

StringRef IncludeSearch_getDir(IncludeSearch *is, size_t index, IncludeDirGroup *group) {
  assert(is && "the IncludeSearch must not be NULL");
  fixLists(is);
  assert(index < is->dirs_.size && "index out of range");
  const IncludeDir *dir = VarSizeVector_at(&is->dirs_, index);
  if (group)
    *group = dir->group;
  return dir->path;
}

static StringRef copyString(IncludeSearch *is, StringRef str) {
  char *copy = BumpAlloc_alloc(&is->alloc_, str.length + 1);
  if (str.length)
    memcpy(copy, str.data, str.length);
  copy[str.length] = '\0';
  return StringRef_fromData(copy, str.length);
}

static bool sameObject(const FileStatus *a, const FileStatus *b) {
  return a->device == b->device && a->inode == b->inode;
}

static void fixLists(IncludeSearch *is) {
  if (is->fixed_)
    return;
  is->fixed_ = true;

  // Order the directories by group, keeping the order within each group, and drop those that
  // do not exist or are not directories.
  VarSizeVector lists;
  VarSizeVector_init(&lists, sizeof(IncludeDir));
  for (int group = INCLUDE_DIR_QUOTE; group <= INCLUDE_DIR_AFTER; ++group) {
    for (size_t i = 0; i != is->dirs_.size; ++i) {
      IncludeDir *dir = VarSizeVector_at(&is->dirs_, i);
      if ((int)dir->group != group)
        continue;
      if (!is->fa_.status(is->fa_.context, dir->path.data, &dir->status) ||
          dir->status.kind != FILE_KIND_DIRECTORY)
        continue;
      VarSizeVector_insert(&lists, lists.size, dir);
    }
  }
  VarSizeVector_move(&is->dirs_, &lists);

  // Drop the angled directories that are the same as a system or after directory, and the
  // duplicates within the quote group and within the other three groups taken together. An
  // angled directory is compared only with the system and after directories, which follow the
  // angled ones.
  size_t firstSystem = 0;
  while (firstSystem != is->dirs_.size &&
         ((IncludeDir *)VarSizeVector_at(&is->dirs_, firstSystem))->group <= INCLUDE_DIR_ANGLED)
    ++firstSystem;
  size_t kept = 0;
  for (size_t i = 0; i != is->dirs_.size; ++i) {
    IncludeDir *dir = VarSizeVector_at(&is->dirs_, i);
    bool drop = false;
    if (dir->group == INCLUDE_DIR_ANGLED) {
      for (size_t j = firstSystem; j != is->dirs_.size && !drop; ++j) {
        IncludeDir *other = VarSizeVector_at(&is->dirs_, j);
        drop = sameObject(&dir->status, &other->status);
      }
    }
    // The kept directories so far: compare with those of the same part of the lists. The
    // angled directories dropped above are not among them.
    for (size_t j = 0; j != kept && !drop; ++j) {
      IncludeDir *other = VarSizeVector_at(&is->dirs_, j);
      drop = (other->group == INCLUDE_DIR_QUOTE) == (dir->group == INCLUDE_DIR_QUOTE) &&
          sameObject(&dir->status, &other->status);
    }
    if (drop)
      continue;
    if (kept != i)
      memcpy(VarSizeVector_at(&is->dirs_, kept), dir, sizeof(IncludeDir));
    ++kept;
  }
  VarSizeVector_resize(&is->dirs_, kept, NULL);

  is->firstNonQuote_ = 0;
  while (is->firstNonQuote_ != is->dirs_.size &&
         ((IncludeDir *)VarSizeVector_at(&is->dirs_, is->firstNonQuote_))->group ==
             INCLUDE_DIR_QUOTE)
    ++is->firstNonQuote_;
}

static uintptr_t getIdentity(IncludeSearch *is, const FileStatus *status) {
  uint64_t key[2] = {status->device, status->inode};
  StringRef keyRef = StringRef_fromData((const char *)key, sizeof(key));
  StringRefVoidTableEntry *entry = StringRefVoidTable_find(&is->identities_, keyRef);
  if (entry)
    return (uintptr_t)entry->value;
  uintptr_t identity = ++is->identityCount_;
  StringRefVoidTable_set(&is->identities_, copyString(is, keyRef), (void *)identity);
  return identity;
}

static uintptr_t
getRecord(IncludeSearch *is, StringRef path, size_t place, const FileStatus *status) {
  // A real key must have data that is not NULL.
  if (!path.data)
    path.data = "";
  StringRefVoidTableEntry *entry = StringRefVoidTable_find(&is->recordsByPath_, path);
  uintptr_t newest = entry ? (uintptr_t)entry->value : 0;
  for (uintptr_t h = newest; h; h = getRecordByHandle(is, h)->samePath) {
    IncludeRecord *rec = getRecordByHandle(is, h);
    if (rec->place != place)
      continue;
    // The path may name another file than when the record was made.
    if (status)
      rec->identity = getIdentity(is, status);
    return h;
  }

  IncludeRecord *rec = VarSizeVector_pushBack(&is->records_);
  rec->path = entry ? getRecordByHandle(is, newest)->path : copyString(is, path);
  rec->place = place;
  rec->identity = status ? getIdentity(is, status) : ++is->identityCount_;
  rec->isSystem = false;
  if (place != NO_PLACE) {
    IncludeDirGroup group = ((IncludeDir *)VarSizeVector_at(&is->dirs_, place))->group;
    rec->isSystem = group == INCLUDE_DIR_SYSTEM || group == INCLUDE_DIR_AFTER;
  }
  rec->samePath = newest;
  uintptr_t handle = is->records_.size;
  StringRefVoidTable_set(&is->recordsByPath_, rec->path, (void *)handle);
  return handle;
}

static IncludeRecord *getRecordByHandle(IncludeSearch *is, uintptr_t handle) {
  assert(handle >= 1 && handle <= is->records_.size && "unknown handle");
  return VarSizeVector_at(&is->records_, handle - 1);
}

static bool candidateIsRegular(IncludeSearch *is, FileStatus *status) {
  return is->fa_.status(is->fa_.context, is->candidate_.data, status) &&
      status->kind == FILE_KIND_REGULAR;
}

static void fillFile(IncludeSearch *is, uintptr_t handle, PPIncludeFile *file) {
  const IncludeRecord *rec = getRecordByHandle(is, handle);
  file->handle = handle;
  file->identity = rec->identity;
  file->name = rec->path;
  file->isSystem = rec->isSystem;
}

static bool searchFind(
    void *context,
    StringRef name,
    PPIncludeForm form,
    uintptr_t includer,
    unsigned flags,
    PPIncludeFile *file) {
  IncludeSearch *is = context;
  assert((flags & ~(unsigned)PP_INCLUDE_FLAG_NEXT) == 0 && "unknown flags");
  bool next = (flags & PP_INCLUDE_FLAG_NEXT) != 0;
  assert(name.length && "the name must not be empty");
  fixLists(is);
  StringBuffer *cand = &is->candidate_;
  FileStatus status;

  // A path ends at a NUL byte: a name with one names no file.
  if (memchr(name.data, '\0', name.length))
    return false;

  // An absolute name is that path, with no search.
  if (name.data[0] == '/') {
    StringBuffer_clear(cand);
    StringBuffer_appendSequence(cand, name.data, name.data + name.length);
    if (!candidateIsRegular(is, &status))
      return false;
    fillFile(
        is, getRecord(is, StringRef_fromData(cand->data, cand->length), NO_PLACE, &status), file);
    return true;
  }

  // The directory of the including file; never for #include_next.
  if (form == PP_INCLUDE_QUOTED && includer && !next) {
    StringRef incPath = getRecordByHandle(is, includer)->path;
    size_t slash = StringRef_rfind(incPath, '/');
    StringBuffer_clear(cand);
    if (slash != (size_t)-1)
      StringBuffer_appendSequence(cand, incPath.data, incPath.data + slash + 1);
    StringBuffer_appendSequence(cand, name.data, name.data + name.length);
    if (candidateIsRegular(is, &status)) {
      fillFile(
          is, getRecord(is, StringRef_fromData(cand->data, cand->length), NO_PLACE, &status), file);
      return true;
    }
  }

  // The lists. #include_next goes on after the place of the including file, for both forms, or
  // searches them all if that file has no place.
  size_t start = form == PP_INCLUDE_QUOTED ? 0 : is->firstNonQuote_;
  if (next) {
    size_t place = includer ? getRecordByHandle(is, includer)->place : NO_PLACE;
    start = place == NO_PLACE ? 0 : place + 1;
  }
  for (size_t i = start; i != is->dirs_.size; ++i) {
    StringRef dir = ((IncludeDir *)VarSizeVector_at(&is->dirs_, i))->path;
    StringBuffer_clear(cand);
    StringBuffer_appendSequence(cand, dir.data, dir.data + dir.length);
    if (!dir.length || dir.data[dir.length - 1] != '/')
      StringBuffer_pushBack(cand, '/');
    StringBuffer_appendSequence(cand, name.data, name.data + name.length);
    if (!candidateIsRegular(is, &status))
      continue;
    fillFile(is, getRecord(is, StringRef_fromData(cand->data, cand->length), i, &status), file);
    return true;
  }
  return false;
}

static bool
searchLoad(void *context, const PPIncludeFile *file, BufferZ *content, const char **error) {
  IncludeSearch *is = context;
  assert(file && "the file must not be NULL");
  fixLists(is);
  const IncludeRecord *rec = getRecordByHandle(is, file->handle);
  return is->fa_.read(is->fa_.context, rec->path.data, content, error);
}
