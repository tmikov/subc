#ifndef GROWABLE_BUFFER_H
#define GROWABLE_BUFFER_H

/// \file GrowableBuffer.h
/// Growable buffer for dynamic memory allocation.
///
/// GrowableBuffer provides a simple, efficient way to accumulate data of unknown size. The buffer
/// automatically grows as needed, at least doubling its capacity (or growing straight to the
/// required size if that is larger). This module is particularly useful for reading files or
/// streams where the total size is not known in advance.

#include <stddef.h>

/// Growable buffer structure for accumulating data dynamically.
///
/// This is a non-opaque struct allowing direct access to fields when needed: callers may write
/// into data[used .. capacity) after GrowableBuffer_ensureCapacity() and then advance 'used'.
/// The buffer owns its allocated memory and is responsible for freeing it.
///
/// A zero-initialized buffer, or one finalized with GrowableBuffer_done(), is a valid empty
/// buffer with no memory (data is NULL and capacity is 0); it grows on demand.
typedef struct GrowableBuffer {
  /// Pointer to the allocated buffer, or NULL if capacity is 0.
  char *data;

  /// Current capacity of the allocated buffer in bytes.
  size_t capacity;

  /// Number of bytes actually used in the buffer. Never exceeds capacity.
  size_t used;
} GrowableBuffer;

/// Initializes a growable buffer with the specified initial capacity.
///
/// The buffer is allocated with the given initial capacity and usage is set
/// to zero. The caller must call GrowableBuffer_done() (or take the memory with
/// GrowableBuffer_steal()) to avoid memory leaks. Never fails - aborts on
/// allocation failure.
///
/// \param gb Pointer to the GrowableBuffer to initialize, must not be NULL
/// \param initialCapacity Initial allocation size in bytes (must be > 0)
void GrowableBuffer_init(GrowableBuffer *gb, size_t initialCapacity);

/// Ensures the buffer has at least the specified capacity.
///
/// If the current capacity is insufficient, the buffer is reallocated to
/// the larger of double the current capacity and \p requiredCapacity, which
/// invalidates pointers into the old data. Never fails - aborts on allocation
/// failure.
///
/// \param gb Pointer to the GrowableBuffer, must not be NULL
/// \param requiredCapacity Minimum capacity needed in bytes
void GrowableBuffer_ensureCapacity(GrowableBuffer *gb, size_t requiredCapacity);

/// Appends data to the buffer.
///
/// Copies the specified data to the end of the buffer, growing the buffer
/// if necessary. Updates the 'used' field to reflect the new size. Never
/// fails - aborts on allocation failure.
///
/// \param gb Pointer to the GrowableBuffer, must not be NULL
/// \param data Pointer to the data to append, must not be NULL unless size is 0.
///   It must not point into the buffer itself, since growing may move it.
/// \param size Number of bytes to append. gb->used + size must not exceed SIZE_MAX.
void GrowableBuffer_append(GrowableBuffer *gb, const void *data, size_t size);

/// Appends a single character to the buffer.
///
/// This is a convenience function for appending individual bytes. Never
/// fails - aborts on allocation failure.
///
/// \param gb Pointer to the GrowableBuffer, must not be NULL
/// \param ch Character to append
void GrowableBuffer_appendChar(GrowableBuffer *gb, char ch);

/// Resets the buffer usage to zero without freeing memory.
///
/// This allows reusing the buffer without reallocating. The capacity
/// remains unchanged, but 'used' is set to 0.
///
/// \param gb Pointer to the GrowableBuffer, must not be NULL
void GrowableBuffer_clear(GrowableBuffer *gb);

/// Takes ownership of the buffer's memory and leaves the buffer empty.
///
/// Read 'used' before calling this if the size of the data is needed. Afterwards the buffer is
/// in the same state as after GrowableBuffer_done(): it owns no memory and can be reused or
/// finalized.
///
/// \param gb Pointer to the GrowableBuffer, must not be NULL
/// \return The former data pointer, the same allocation of 'capacity' bytes with its contents
///   unchanged, including any bytes written past 'used' (NULL if the buffer had no memory). The
///   caller must release it with free().
char *GrowableBuffer_steal(GrowableBuffer *gb);

/// Finalizes the buffer and frees its allocated memory.
///
/// The buffer is left empty with no memory (data NULL, capacity and used 0), so calling
/// GrowableBuffer_done() again is harmless, and the buffer can still be appended to.
///
/// \param gb Pointer to the GrowableBuffer to finalize, must not be NULL
void GrowableBuffer_done(GrowableBuffer *gb);

#endif // GROWABLE_BUFFER_H
