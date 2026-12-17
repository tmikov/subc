#ifndef FILE_READER_H
#define FILE_READER_H

/// \file FileReader.h
/// Reads whole files and file descriptors into zero-terminated BufferZ instances.
///
/// By default every file is copied into a heap buffer with read() or pread(). The copy is private:
/// nothing another process does to the file afterwards can affect it. A regular file with a
/// positive size is read up to the size fstat() reported when reading started: if it is truncated
/// while being read, the buffer ends at the EOF that was found; if it grows, the extra data is not
/// read.
///
/// Memory mapping
/// --------------
/// Passing FILE_READER_ALLOW_MMAP lets large regular files be memory-mapped instead of copied.
/// The mapping is private and the terminating zero lives in a private page, so a file that grows
/// while mapped does not affect the buffer. A file that is *truncated* while mapped cannot be
/// protected against: on Linux, touching a page past the new end of the file raises SIGBUS
/// (macOS was seen to keep the old contents readable in a private mapping instead). The same
/// happens on any system if the page cannot be read from disk. Page contents can also change
/// if another process rewrites the file in place while it is mapped.
///
/// A process that passes FILE_READER_ALLOW_MMAP should therefore call
/// FileReader_installMmapFaultHandler(), which turns such a SIGBUS into a fatal error naming the
/// file. Signal handlers are process-wide, so this module never installs one by itself: only the
/// owner of the process can decide to. Mapping is not thread-safe.

#include "BufferZ.h"

#include <stdbool.h>

/// Flags for FileReader_readFd() and FileReader_readPath().
enum {
  /// Copy the file into a heap buffer with read() or pread().
  FILE_READER_DEFAULT = 0,
  /// Memory-map regular files of at least 16 KiB instead of copying them. Smaller files and
  /// non-regular files are still copied. See "Memory mapping" in the file comment.
  FILE_READER_ALLOW_MMAP = 1,
};

/// Reads an entire file descriptor into a BufferZ.
///
/// A regular file is read in full, starting at offset 0, regardless of the descriptor's current
/// position; the position is not changed. A regular file whose size fstat() reports as 0 (such as
/// a /proc file) is read the same way, until EOF. Anything else (a pipe, a terminal) is read from
/// the current position until EOF.
///
/// On success the buffer owns the memory and releases it in BufferZ_done(); its contents are
/// followed by a zero byte, at BufferZ_getEnd(). On failure the buffer is left uninitialized.
///
/// \param fd the file descriptor to read. A negative value fails.
/// \param name the name to report if the file is mapped and faults; may be NULL.
/// \param flags a combination of FILE_READER_* flags.
/// \param buffer the BufferZ to initialize. Must not be NULL.
/// \return true on success, false if reading failed (errno describes the error).
bool FileReader_readFd(int fd, const char *name, unsigned flags, BufferZ *buffer);

/// Opens a file read-only and reads it with FileReader_readFd(), passing the path as the name.
///
/// \param path the path of the file to read. NULL fails with errno set to EINVAL.
/// \param flags a combination of FILE_READER_* flags.
/// \param buffer the BufferZ to initialize. Must not be NULL.
/// \return true on success, false if the file could not be opened or read (errno describes the
///   error).
bool FileReader_readPath(const char *path, unsigned flags, BufferZ *buffer);

/// Finds the mapped file containing an address.
///
/// Only files that are currently mapped by this module are found, so this returns NULL for
/// every address when FILE_READER_ALLOW_MMAP has not been used. It is safe to call from a signal
/// handler, as long as the signal was raised by an access from the thread that maps files.
///
/// \param addr the address to look up.
/// \return the name of the file mapped at addr, "<unnamed file>" if none was given, or NULL if
///   addr is not inside a mapped file. The name is a copy owned by the mapped file's BufferZ: it
///   stays valid until that BufferZ is finalized.
const char *FileReader_findMappedFile(const void *addr);

/// Installs a SIGBUS handler that reports faults in mapped files.
///
/// When a mapped file is truncated, or a page of it cannot be read, the handler writes
/// "fatal error: <name>: file was truncated or could not be read while in use" to stderr and
/// calls _exit(1). Any other SIGBUS is passed on to the disposition that was in place before, as
/// if this handler had never been installed:
/// - A previous handler function is called directly with the original signal information. If it
///   was installed with SA_RESETHAND, later signals get the default action instead. Not on
///   macOS, where sigaction() does not report that flag of the previous action: the handler is
///   called for every such signal.
/// - An ignored signal is dropped. It is caught now rather than discarded by the kernel, so it
///   still interrupts the system call it arrives in: the handler is installed with SA_RESTART,
///   so most calls are restarted, but those that are never restarted (such as nanosleep() and
///   select()) fail with EINTR. A memory fault cannot be ignored, so it is treated as below.
/// - Otherwise (the default action, or a memory fault while SIGBUS is ignored) the handler
///   uninstalls itself and the default action terminates the process.
///
/// The handler stays installed in every case except the last. When the previous action is a
/// handler, its mask and its SA_RESTART, SA_ONSTACK and SA_NODEFER flags are kept, so it runs as
/// it asked to, and system calls interrupted by an unrelated SIGBUS behave as before.
///
/// Signal handlers are process-wide. Only the owner of the process should call this, and only
/// if it also passes FILE_READER_ALLOW_MMAP. Calling it again while the handler is installed has
/// no further effect.
///
/// \return true if the handler is installed.
bool FileReader_installMmapFaultHandler(void);

#endif // FILE_READER_H
