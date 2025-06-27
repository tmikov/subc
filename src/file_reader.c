/// \file file_reader.c
/// Implementation of file reading utilities for BufferZ.

#include "file_reader.h"

#include "growable_buffer.h"
#include "xmalloc.h"

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/// Initial buffer size for reading non-seekable file descriptors.
#define INITIAL_BUFFER_SIZE 4096

/// Standard destructor for heap-allocated buffers.
///
/// This destructor is used internally by fileReader functions to clean up
/// malloc'd buffers. It simply calls free() on the context pointer.
///
/// \param buffer The BufferZ being destroyed (unused)
/// \param context Pointer to the malloc'd buffer to free
static void fileReader_standardDestructor(const BufferZ *buffer, void *context) {
  (void)buffer; // Unused parameter
  free(context);
}

/// Reads a seekable file descriptor with known size into a BufferZ.
///
/// This function optimizes reading of regular files by allocating the exact
/// buffer size needed based on the file size from fstat. It reads the entire
/// file in one or more read operations into the pre-allocated buffer.
///
/// \param fd The file descriptor to read from (must be seekable)
/// \param fileSize The size of the file in bytes
/// \param id Unique identifier for the created BufferZ
/// \return New BufferZ containing the file contents, or NULL on error
static BufferZ *fileReader_readSeekableFd(int fd, size_t fileSize, uint32_t id) {
  // Allocate buffer for file content plus null terminator
  char *buffer = xmalloc(fileSize + 1);

  size_t totalRead = 0;

  // Read loop - handle partial reads
  while (totalRead < fileSize) {
    ssize_t bytesRead = read(fd, buffer + totalRead, fileSize - totalRead);

    if (bytesRead < 0) {
      // Error occurred
      free(buffer);
      return NULL;
    }

    if (bytesRead == 0) {
      // Unexpected EOF - file was truncated
      break;
    }

    totalRead += bytesRead;
  }

  // Add null terminator
  buffer[totalRead] = '\0';

  // Create BufferZ taking ownership of the buffer
  BufferZ *result =
      bufferZ_create(buffer, buffer + totalRead, id, fileReader_standardDestructor, buffer);

  if (!result) {
    // Failed to create BufferZ, clean up
    free(buffer);
    return NULL;
  }

  // Success - BufferZ now owns the buffer
  return result;
}

/// Reads an entire file descriptor into a BufferZ.
BufferZ *fileReader_readFd(int fd, uint32_t id) {
  if (fd < 0) {
    return NULL;
  }

  // Try to get file statistics to optimize for seekable files
  struct stat fileStat;
  if (fstat(fd, &fileStat) == 0 && S_ISREG(fileStat.st_mode) && fileStat.st_size > 0) {
    // Regular file with known size - use optimized path
    return fileReader_readSeekableFd(fd, (size_t)fileStat.st_size, id);
  }

  // Fall back to growable buffer for non-seekable or unknown size
  GrowableBuffer gb;
  growableBuffer_init(&gb, INITIAL_BUFFER_SIZE);

  // Read loop - read chunks until EOF
  while (1) {
    // Ensure we have space for more data plus null terminator
    growableBuffer_ensureCapacity(&gb, gb.used + INITIAL_BUFFER_SIZE + 1);

    // Calculate available space (use all of it - null terminator added later)
    size_t availableSpace = gb.capacity - gb.used;

    // Read into all available space
    ssize_t bytesRead = read(fd, gb.data + gb.used, availableSpace);

    if (bytesRead < 0) {
      // Error occurred
      growableBuffer_free(&gb);
      return NULL;
    }

    if (bytesRead == 0) {
      // EOF reached
      break;
    }

    gb.used += bytesRead;
  }

  // Add null terminator
  growableBuffer_appendChar(&gb, '\0');

  // Create BufferZ taking ownership of the buffer
  // Note: end should point to the null terminator, which is at gb.used - 1
  BufferZ *result =
      bufferZ_create(gb.data, gb.data + gb.used - 1, id, fileReader_standardDestructor, gb.data);

  if (!result) {
    // Failed to create BufferZ, clean up
    growableBuffer_free(&gb);
    return NULL;
  }

  // Success - BufferZ now owns the buffer
  return result;
}

/// Reads an entire file by path into a BufferZ.
BufferZ *fileReader_readPath(const char *path, uint32_t id) {
  if (!path) {
    return NULL;
  }

  int fd = open(path, O_RDONLY);
  if (fd < 0) {
    return NULL;
  }

  BufferZ *result = fileReader_readFd(fd, id);

  // Always close the file descriptor
  close(fd);

  return result;
}