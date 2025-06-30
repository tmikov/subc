/// \file bufferz.c
/// Implementation of BufferZ - Zero-terminated immutable buffer abstraction.

#include "BufferZ.h"

#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>

/// Creates a new BufferZ taking ownership of the provided buffer.
BufferZ *
BufferZ_create(const char *start, const char *end, BufferZDestructor customDestroy, void *context) {
  if (!start || !end || end < start) {
    return NULL;
  }

  assert(*end == '\0' && "end pointer must point to null terminator");

  BufferZ *buffer = xmalloc(sizeof(BufferZ));
  buffer->start = start;
  buffer->end = end;
  buffer->id = 0;
  buffer->name = NULL;
  buffer->customDestroy = customDestroy;
  buffer->context = context;

  return buffer;
}

/// Destroys a BufferZ instance.
void BufferZ_destroy(BufferZ *buffer) {
  if (!buffer) {
    return;
  }

  if (buffer->customDestroy) {
    buffer->customDestroy(buffer, buffer->context);
  }

  free(buffer);
}