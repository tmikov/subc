/// \file growable_buffer.c
/// Implementation of growable buffer for dynamic memory allocation.

#include "GrowableBuffer.h"

#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

/// Initializes a growable buffer with the specified initial capacity.
void GrowableBuffer_init(GrowableBuffer *gb, size_t initialCapacity) {
  assert(gb && "growable buffer pointer must not be NULL");
  assert(initialCapacity > 0 && "initial capacity must be positive");

  gb->data = xmalloc(initialCapacity);
  gb->capacity = initialCapacity;
  gb->used = 0;
}

/// Ensures the buffer has at least the specified capacity.
void GrowableBuffer_ensureCapacity(GrowableBuffer *gb, size_t requiredCapacity) {
  assert(gb && "growable buffer pointer must not be NULL");

  if (gb->capacity >= requiredCapacity) {
    return;
  }

  // Calculate new capacity - at least double current, but enough for required
  size_t newCapacity = gb->capacity * 2;
  while (newCapacity < requiredCapacity) {
    newCapacity *= 2;
  }

  gb->data = xrealloc(gb->data, newCapacity);
  gb->capacity = newCapacity;
}

/// Appends data to the buffer.
void GrowableBuffer_append(GrowableBuffer *gb, const void *data, size_t size) {
  assert(gb && "growable buffer pointer must not be NULL");
  assert((data || size == 0) && "data pointer must not be NULL unless size is 0");

  if (size == 0) {
    return;
  }

  // Ensure we have enough space
  GrowableBuffer_ensureCapacity(gb, gb->used + size);

  // Copy the data
  memcpy(gb->data + gb->used, data, size);
  gb->used += size;
}

/// Appends a single character to the buffer.
void GrowableBuffer_appendChar(GrowableBuffer *gb, char ch) {
  GrowableBuffer_append(gb, &ch, 1);
}

/// Resets the buffer usage to zero without freeing memory.
void GrowableBuffer_clear(GrowableBuffer *gb) {
  assert(gb && "growable buffer pointer must not be NULL");
  gb->used = 0;
}

/// Finalizes the buffer and frees its allocated memory.
void GrowableBuffer_done(GrowableBuffer *gb) {
  if (gb && gb->data) {
    free(gb->data);
    gb->data = NULL;
    gb->capacity = 0;
    gb->used = 0;
  }
}