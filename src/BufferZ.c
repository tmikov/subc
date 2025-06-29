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

/// Gets the start pointer of the buffer.
const char *BufferZ_getStart(const BufferZ *buffer) {
  if (!buffer) {
    return NULL;
  }
  return buffer->start;
}

/// Gets the end pointer of the buffer.
const char *BufferZ_getEnd(const BufferZ *buffer) {
  if (!buffer) {
    return NULL;
  }
  return buffer->end;
}

/// Gets the unique identifier of the buffer.
uint32_t BufferZ_getId(const BufferZ *buffer) {
  if (!buffer) {
    return 0;
  }
  return buffer->id;
}

/// Sets the unique identifier of the buffer.
void BufferZ_setId(BufferZ *buffer, uint32_t id) {
  if (!buffer) {
    return;
  }
  buffer->id = id;
}

/// Gets the name of the buffer.
const char *BufferZ_getName(const BufferZ *buffer) {
  if (!buffer) {
    return NULL;
  }
  return buffer->name;
}

/// Sets the name of the buffer.
void BufferZ_setName(BufferZ *buffer, const char *name) {
  if (!buffer) {
    return;
  }
  buffer->name = name;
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