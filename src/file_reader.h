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

#include "bufferz.h"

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
/// The returned BufferZ takes ownership of the allocated memory and will
/// free it using the standard destructor when destroyed.
///
/// \param fd The file descriptor to read from
/// \param id Unique identifier for the created BufferZ
/// \return New BufferZ containing the file contents, or NULL on error
BufferZ *fileReader_readFd(int fd, uint32_t id);

/// Reads an entire file by path into a BufferZ.
///
/// This is a convenience function that opens the file at the given path
/// and reads it using fileReader_readFd(). The file is opened in read-only
/// mode.
///
/// \param path Path to the file to read
/// \param id Unique identifier for the created BufferZ
/// \return New BufferZ containing the file contents, or NULL on error
BufferZ *fileReader_readPath(const char *path, uint32_t id);

#endif // FILE_READER_H