#ifndef GROWABLE_BUFFER_H
#define GROWABLE_BUFFER_H

/// \file growable_buffer.h
/// Growable buffer for dynamic memory allocation.
///
/// GrowableBuffer provides a simple, efficient way to accumulate data of
/// unknown size. The buffer automatically grows as needed, doubling its
/// capacity when more space is required. This module is particularly useful
/// for reading files or streams where the total size is not known in advance.

#include <stddef.h>

/// Growable buffer structure for accumulating data dynamically.
///
/// This is a non-opaque struct allowing direct access to fields when needed.
/// The buffer owns its allocated memory and is responsible for freeing it.
typedef struct GrowableBuffer {
  /// Pointer to the allocated buffer.
  char *data;

  /// Current capacity of the allocated buffer in bytes.
  size_t capacity;

  /// Number of bytes actually used in the buffer.
  size_t used;
} GrowableBuffer;

/// Initializes a growable buffer with the specified initial capacity.
///
/// The buffer is allocated with the given initial capacity and usage is set
/// to zero. The caller must call GrowableBuffer_free() when done to avoid
/// memory leaks. Never fails - aborts on allocation failure.
///
/// \param gb Pointer to the GrowableBuffer to initialize
/// \param initialCapacity Initial allocation size in bytes (must be > 0)
void GrowableBuffer_init(GrowableBuffer *gb, size_t initialCapacity);

/// Ensures the buffer has at least the specified capacity.
///
/// If the current capacity is insufficient, the buffer is reallocated to
/// accommodate the requested size. The new capacity will be at least double
/// the current capacity to minimize reallocations. Never fails - aborts on
/// allocation failure.
///
/// \param gb Pointer to the GrowableBuffer
/// \param requiredCapacity Minimum capacity needed in bytes
void GrowableBuffer_ensureCapacity(GrowableBuffer *gb, size_t requiredCapacity);

/// Appends data to the buffer.
///
/// Copies the specified data to the end of the buffer, growing the buffer
/// if necessary. Updates the 'used' field to reflect the new size. Never
/// fails - aborts on allocation failure.
///
/// \param gb Pointer to the GrowableBuffer
/// \param data Pointer to the data to append
/// \param size Number of bytes to append
void GrowableBuffer_append(GrowableBuffer *gb, const void *data, size_t size);

/// Appends a single character to the buffer.
///
/// This is a convenience function for appending individual bytes. Never
/// fails - aborts on allocation failure.
///
/// \param gb Pointer to the GrowableBuffer
/// \param ch Character to append
void GrowableBuffer_appendChar(GrowableBuffer *gb, char ch);

/// Resets the buffer usage to zero without freeing memory.
///
/// This allows reusing the buffer without reallocating. The capacity
/// remains unchanged, but 'used' is set to 0.
///
/// \param gb Pointer to the GrowableBuffer
void GrowableBuffer_clear(GrowableBuffer *gb);

/// Finalizes the buffer and frees its allocated memory.
///
/// After calling this function, the buffer should not be used unless
/// re-initialized with GrowableBuffer_init().
///
/// \param gb Pointer to the GrowableBuffer to finalize
void GrowableBuffer_done(GrowableBuffer *gb);

#endif // GROWABLE_BUFFER_H