#ifndef HOST_FILE_ACCESS_H
#define HOST_FILE_ACCESS_H

/// \file HostFileAccess.h
/// A FileAccess on the host's file system.
///
/// status() uses stat(), so it follows symbolic links. read() copies the file into a heap
/// buffer with FileReader_readPath(), without memory mapping.
///
/// Relative paths mean what the operating system says at the moment of each call, so they
/// depend on the working directory of the process, which someone else may change. An embedder
/// that cannot accept this supplies absolute paths, or a FileAccess of its own.

#include "FileAccess.h"

/// The host's file system as a FileAccess. All fields are private.
typedef struct HostFileAccess {
  /// The reason of the last failed read, NUL-terminated.
  char error_[128];
} HostFileAccess;

/// Initialize a HostFileAccess.
///
/// \param hfa The object to initialize (must not be NULL).
void HostFileAccess_init(HostFileAccess *hfa);

/// Release a HostFileAccess. A FileAccess that uses it must not be used afterwards.
///
/// \param hfa The object to release (must not be NULL).
void HostFileAccess_done(HostFileAccess *hfa);

/// Fill in \p fa so that it uses \p hfa, which must outlive every use of \p fa.
///
/// \param hfa The HostFileAccess (must not be NULL).
/// \param fa Receives the FileAccess (must not be NULL).
void HostFileAccess_getFileAccess(HostFileAccess *hfa, FileAccess *fa);

#endif // HOST_FILE_ACCESS_H
