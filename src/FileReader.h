#ifndef FILE_READER_H
#define FILE_READER_H

/// \file file_reader.h
/// File reading utilities for loading files and file descriptors into BufferZ.
///
/// This module provides functions to read entire files or file descriptors
/// into BufferZ instances. It handles both seekable files and non-seekable
/// inputs (like pipes or stdin) using a growable buffer approach. The module
/// ensures all buffers are properly zero-terminated and integrates with
/// BufferZ's ownership model.

#include "BufferZ.h"

#include <stdbool.h>

/// Reads an entire file descriptor into a BufferZ.
///
/// This function reads all data from the given file descriptor until EOF
/// is reached. It automatically optimizes for different input types:
/// - For regular files with non-page-aligned sizes, it uses memory mapping
///   for maximum performance (zero-copy, leveraging trailing page bytes)
/// - For regular files (seekable with known size), it pre-allocates the
///   exact buffer size needed for optimal memory usage and performance
/// - For non-seekable file descriptors (pipes, stdin, etc.), it uses a
///   growable buffer that starts at 4KB and doubles as needed
/// The resulting buffer is always zero-terminated.
///
/// The BufferZ takes ownership of the allocated memory and will
/// free it using the appropriate destructor when done() is called.
///
/// \param fd The file descriptor to read from
/// \param buffer The BufferZ to initialize with the file contents
/// \return true on success, false on error
bool FileReader_readFd(int fd, BufferZ *buffer);

/// Reads an entire file by path into a BufferZ.
///
/// This is a convenience function that opens the file at the given path
/// and reads it using FileReader_readFd(). The file is opened in read-only
/// mode.
///
/// \param path Path to the file to read
/// \param buffer The BufferZ to initialize with the file contents
/// \return true on success, false on error
bool FileReader_readPath(const char *path, BufferZ *buffer);

#endif // FILE_READER_H