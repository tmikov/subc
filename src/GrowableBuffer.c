/// \file GrowableBuffer.c
/// Implementation of growable buffer for dynamic memory allocation.

#include "GrowableBuffer.h"

#include "xmalloc.h"

#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void GrowableBuffer_init(GrowableBuffer *gb, size_t initialCapacity) {
  assert(gb && "growable buffer pointer must not be NULL");
  assert(initialCapacity > 0 && "initial capacity must be positive");

  gb->data = xmalloc(initialCapacity);
  gb->capacity = initialCapacity;
  gb->used = 0;
}

void GrowableBuffer_ensureCapacity(GrowableBuffer *gb, size_t requiredCapacity) {
  assert(gb && "growable buffer pointer must not be NULL");

  if (gb->capacity >= requiredCapacity)
    return;

  // At least double the current capacity, but enough for required. Starting from the required
  // capacity, rather than doubling until it is reached, also works when the capacity is 0.
  size_t newCapacity = gb->capacity <= SIZE_MAX / 2 ? gb->capacity * 2 : SIZE_MAX;
  if (newCapacity < requiredCapacity)
    newCapacity = requiredCapacity;

  gb->data = xrealloc(gb->data, newCapacity);
  gb->capacity = newCapacity;
}

void GrowableBuffer_append(GrowableBuffer *gb, const void *data, size_t size) {
  assert(gb && "growable buffer pointer must not be NULL");
  assert((data || size == 0) && "data pointer must not be NULL unless size is 0");

  if (size == 0)
    return;

  assert(size <= SIZE_MAX - gb->used && "buffer size overflow");
  GrowableBuffer_ensureCapacity(gb, gb->used + size);

  memcpy(gb->data + gb->used, data, size);
  gb->used += size;
}

void GrowableBuffer_appendChar(GrowableBuffer *gb, char ch) {
  GrowableBuffer_append(gb, &ch, 1);
}

void GrowableBuffer_clear(GrowableBuffer *gb) {
  assert(gb && "growable buffer pointer must not be NULL");
  gb->used = 0;
}

char *GrowableBuffer_steal(GrowableBuffer *gb) {
  assert(gb && "growable buffer pointer must not be NULL");

  char *data = gb->data;
  gb->data = NULL;
  gb->capacity = 0;
  gb->used = 0;
  return data;
}

void GrowableBuffer_done(GrowableBuffer *gb) {
  assert(gb && "growable buffer pointer must not be NULL");

  free(GrowableBuffer_steal(gb));
}
