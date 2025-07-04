/// \file bufferz.c
/// Implementation of BufferZ - Zero-terminated immutable buffer abstraction.

#include "BufferZ.h"

#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

void BufferZ_standardMallocDestructor(const BufferZ *buffer, void *context) {
  free((void *)buffer->start);
}

/// Initialize a BufferZ taking ownership of the provided buffer.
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
  buffer->name = NULL;
  buffer->customDestroy = customDestroy;
  buffer->context = context;
}

void BufferZ_moveInit(BufferZ *dest, BufferZ *src) {
  *dest = *src;
  memset(src, 0, sizeof(*src));
}

/// Finalize a BufferZ instance.
void BufferZ_done(BufferZ *buffer) {
  assert(buffer != NULL && "buffer cannot be NULL");

  if (buffer->customDestroy) {
    buffer->customDestroy(buffer, buffer->context);
  }

  // Clear all fields
  buffer->start = NULL;
  buffer->end = NULL;
  buffer->id = 0;
  buffer->name = NULL;
  buffer->customDestroy = NULL;
  buffer->context = NULL;
}
