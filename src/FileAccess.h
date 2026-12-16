#ifndef FILE_ACCESS_H
#define FILE_ACCESS_H

/// \file FileAccess.h
/// The two operations the include search needs from a file system: examine a path and read a
/// whole file. An embedder supplies them as a FileAccess; HostFileAccess is the one that uses
/// the host's file system.

#include "BufferZ.h"

#include <stdbool.h>
#include <stdint.h>

/// What a path names.
typedef enum FileKind {
  FILE_KIND_REGULAR, ///< A regular file.
  FILE_KIND_DIRECTORY, ///< A directory.
  FILE_KIND_OTHER, ///< Anything else, such as a FIFO or a device.
} FileKind;

/// What is known about a path. Two paths name the same object exactly when their devices
/// and inodes are equal.
typedef struct FileStatus {
  /// What the path names.
  FileKind kind;
  /// The device that holds the object.
  uint64_t device;
  /// The number of the object within its device.
  uint64_t inode;
} FileStatus;

/// A file system, as a context and the functions that use it.
typedef struct FileAccess {
  /// Passed to both functions.
  void *context;
  /// Examine a path.
  /// \param context The FileAccess's context.
  /// \param path The NUL-terminated path.
  /// \param status Receives what is known about the path, on success.
  /// \return false if nothing exists at \p path or it cannot be examined.
  bool (*status)(void *context, const char *path, FileStatus *status);
  /// Read a whole file. On failure \p error receives a reason, valid until the next call.
  /// \param context The FileAccess's context.
  /// \param path The NUL-terminated path.
  /// \param content Receives the content on success: the bytes of the file followed by a zero
  ///   byte, in memory of its own for every call.
  /// \param error On failure, receives a NUL-terminated reason, such as "Permission denied".
  /// \return false if the file cannot be read.
  bool (*read)(void *context, const char *path, BufferZ *content, const char **error);
} FileAccess;

#endif // FILE_ACCESS_H
