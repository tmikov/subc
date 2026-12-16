#ifndef MEM_FILE_ACCESS_H
#define MEM_FILE_ACCESS_H

/// \file MemFileAccess.h
/// A FileAccess over a file system held in memory, for tests.
///
/// The file system is a table from paths to objects: regular files with a text, and
/// directories. Paths are compared as written, without normalization, with one exception: a
/// directory is also found with one '/' after its name ("i/" is the directory "i"), as stat()
/// does. Adding a path follows the same rule: adding "i/" adds the directory "i", and a path is
/// registered already if a lookup of it finds an object. A path that is not registered does not
/// exist, also when it would name a registered object after resolving "..". Several paths can
/// name one object (see MemFileAccess_addAlias()). Every object is numbered from 1 in the order
/// it is added; it is on device 1 and its inode is its number, unless
/// MemFileAccess_setDeviceInode() changes them.

#include "FileAccess.h"
#include "StringRefVoidTable.h"
#include "VarSizeVector.h"

#include <stddef.h>
#include <stdint.h>

/// A file system in memory. The fields not ending with '_' are public.
typedef struct MemFileAccess {
  /// The objects (MemObject, private to MemFileAccess.c); the number of an object is its
  /// index + 1.
  VarSizeVector objects_;
  /// Map from a path (its characters owned by the table, as a heap copy) to the number of the
  /// object it names, cast to a pointer.
  StringRefVoidTable paths_;
  /// The number of calls of status() so far.
  size_t statusCalls;
  /// The number of calls of read() so far.
  size_t readCalls;
} MemFileAccess;

/// Initialize an empty file system.
///
/// \param mfa The object to initialize (must not be NULL).
void MemFileAccess_init(MemFileAccess *mfa);

/// Release a file system. A FileAccess that uses it must not be used afterwards; the contents
/// returned by read() stay valid.
///
/// \param mfa The object to release (must not be NULL).
void MemFileAccess_done(MemFileAccess *mfa);

/// Add a regular file; every directory part of \p path becomes a directory.
///
/// \param mfa The file system (must not be NULL).
/// \param path The path, not empty and not registered yet (copied).
/// \param text The NUL-terminated text of the file (copied).
void MemFileAccess_addFile(MemFileAccess *mfa, const char *path, const char *text);

/// Add a directory, and every directory part of \p path as a directory. Nothing happens if the
/// directory exists. A path with one '/' at the end adds the directory without it.
///
/// \param mfa The file system (must not be NULL).
/// \param path The path (copied), not empty, and not registered or a directory.
void MemFileAccess_addDir(MemFileAccess *mfa, const char *path);

/// Make \p path name the same object as the existing \p target (same device and inode). Every
/// directory part of \p path becomes a directory.
///
/// \param mfa The file system (must not be NULL).
/// \param path The new path, not empty, not ending with '/' and not registered yet (copied). An
///   alias of a directory is also found with one '/' after its name, like any directory.
/// \param target A registered path.
void MemFileAccess_addAlias(MemFileAccess *mfa, const char *path, const char *target);

/// Make \p path name a new regular file with the text \p text, as if the file were deleted and
/// written again: the new object has a new inode. The other paths of the old object still name
/// the old object.
///
/// \param mfa The file system (must not be NULL).
/// \param path A registered path of a regular file.
/// \param text The NUL-terminated text of the new file (copied).
void MemFileAccess_replaceFile(MemFileAccess *mfa, const char *path, const char *text);

/// Make reads of \p path, and of every other path of its object, fail with \p reason.
///
/// \param mfa The file system (must not be NULL).
/// \param path A registered path.
/// \param reason The NUL-terminated reason (copied). It may be the reason an earlier read
///   returned.
void MemFileAccess_setUnreadable(MemFileAccess *mfa, const char *path, const char *reason);

/// Make the object of \p path report \p device and \p inode in its status. The caller keeps
/// the (device, inode) of distinct objects distinct, unless they are to look like one object.
///
/// \param mfa The file system (must not be NULL).
/// \param path A registered path.
/// \param device The device.
/// \param inode The inode.
void MemFileAccess_setDeviceInode(
    MemFileAccess *mfa,
    const char *path,
    uint64_t device,
    uint64_t inode);

/// Fill in \p fa so that it uses \p mfa, which must outlive every use of \p fa. read() returns
/// a heap copy of the text of its own on every call, which does not refer to \p mfa.
///
/// \param mfa The file system (must not be NULL).
/// \param fa Receives the FileAccess (must not be NULL).
void MemFileAccess_getFileAccess(MemFileAccess *mfa, FileAccess *fa);

#endif // MEM_FILE_ACCESS_H
