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
#include <sys/mman.h>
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

/// Memory-mapped file destructor context.
///
/// This structure holds the information needed to properly unmap a memory-mapped
/// file when the BufferZ is destroyed.
typedef struct {
  /// Pointer to the mapped memory region.
  void *mappedAddress;
  /// Size of the mapped region in bytes.
  size_t mappedSize;
} MmapContext;

/// Destructor for memory-mapped files.
///
/// This destructor unmaps a memory-mapped file region using the information
/// stored in the MmapContext. It also frees the context structure itself.
///
/// \param buffer The BufferZ being destroyed (unused)
/// \param context Pointer to MmapContext containing mapping information
static void fileReader_mmapDestructor(const BufferZ *buffer, void *context) {
  (void)buffer; // Unused parameter

  if (!context) {
    return;
  }

  MmapContext *mmapCtx = (MmapContext *)context;

  if (mmapCtx->mappedAddress && mmapCtx->mappedAddress != MAP_FAILED) {
    munmap(mmapCtx->mappedAddress, mmapCtx->mappedSize);
  }

  free(mmapCtx);
}

/// Reads a file using memory mapping optimization.
///
/// This function uses mmap to map the file directly into memory when the file
/// size is not aligned to the page boundary. This provides the best performance
/// as no memory allocation or copying is needed, and the trailing zero byte
/// after the page boundary serves as the null terminator.
///
/// \param fd The file descriptor to read from (must be seekable)
/// \param fileSize The size of the file in bytes (must not be page-aligned)
/// \param id Unique identifier for the created BufferZ
/// \return New BufferZ containing the file contents, or NULL on error
static BufferZ *fileReader_readMmapFd(int fd, size_t fileSize, uint32_t id) {
  // Get page size for alignment check
  long pageSize = getpagesize();
  if (pageSize <= 0) {
    return NULL;
  }

  // Verify file size is not page-aligned (our optimization requirement)
  if (fileSize % pageSize == 0) {
    return NULL;
  }

  // Calculate mapping size (round up to next page boundary)
  size_t mappingSize = ((fileSize + pageSize - 1) / pageSize) * pageSize;

  // Map the file into memory
  void *mappedAddr = mmap(NULL, mappingSize, PROT_READ, MAP_PRIVATE, fd, 0);
  if (mappedAddr == MAP_FAILED) {
    return NULL;
  }

  // Create context for destructor
  MmapContext *mmapCtx = xmalloc(sizeof(MmapContext));
  mmapCtx->mappedAddress = mappedAddr;
  mmapCtx->mappedSize = mappingSize;

  // Create BufferZ with memory-mapped data
  // The zero byte after fileSize is guaranteed to exist due to page alignment
  BufferZ *result = bufferZ_create(
      (const char *)mappedAddr,
      (const char *)mappedAddr + fileSize,
      id,
      fileReader_mmapDestructor,
      mmapCtx);

  if (!result) {
    // Failed to create BufferZ, clean up
    munmap(mappedAddr, mappingSize);
    free(mmapCtx);
    return NULL;
  }

  return result;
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
    size_t fileSize = (size_t)fileStat.st_size;

    // Try mmap optimization first (for non-page-aligned files)
    BufferZ *mmapResult = fileReader_readMmapFd(fd, fileSize, id);
    if (mmapResult) {
      return mmapResult;
    }

    // Fall back to regular seekable file reading
    return fileReader_readSeekableFd(fd, fileSize, id);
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