/// \file BufferZ.c
/// Implementation of BufferZ - Zero-terminated immutable buffer abstraction.

#include "BufferZ.h"

#include <assert.h>
#include <stdlib.h>

/// Leaves a BufferZ empty: no data, no id and no destructor.
///
/// \param buffer The BufferZ to clear
static void BufferZ_clear(BufferZ *buffer) {
  buffer->start = NULL;
  buffer->end = NULL;
  buffer->id = INVALID_BUFFER_ID;
  buffer->customDestroy = NULL;
  buffer->context = NULL;
}

void BufferZ_standardMallocDestructor(const BufferZ *buffer, void *context) {
  assert(buffer != NULL && "buffer cannot be NULL");
  (void)context;
  free((void *)buffer->start);
}

void BufferZ_init(
    BufferZ *buffer,
    const char *start,
    const char *end,
    BufferZDestructor customDestroy,
    void *context) {
  assert(buffer != NULL && "buffer cannot be NULL");
  assert(start != NULL && "start cannot be NULL");
  assert(end != NULL && "end cannot be NULL");
  assert(end >= start && "end must be greater than or equal to start");
  assert(*end == '\0' && "end pointer must point to null terminator");

  buffer->start = start;
  buffer->end = end;
  buffer->id = INVALID_BUFFER_ID;
  buffer->customDestroy = customDestroy;
  buffer->context = context;
}

void BufferZ_moveInit(BufferZ *dest, BufferZ *src) {
  assert(dest != NULL && "dest cannot be NULL");
  assert(src != NULL && "src cannot be NULL");
  assert(dest != src && "dest and src must be different");

  *dest = *src;
  BufferZ_clear(src);
}

void BufferZ_done(BufferZ *buffer) {
  assert(buffer != NULL && "buffer cannot be NULL");

  if (buffer->customDestroy)
    buffer->customDestroy(buffer, buffer->context);
  BufferZ_clear(buffer);
}
