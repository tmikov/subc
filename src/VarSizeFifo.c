/// \file VarSizeFifo.c
/// Implementation of FIFO queue for variable-width elements.

#include "VarSizeFifo.h"

#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

/// Round up to next power of 2.
static size_t roundUpPowerOf2(size_t n) {
  if (n == 0)
    return 1;

  // If already power of 2, return as is
  if ((n & (n - 1)) == 0)
    return n;

  // Round up
  n--;
  n |= n >> 1;
  n |= n >> 2;
  n |= n >> 4;
  n |= n >> 8;
  n |= n >> 16;
  if (sizeof(size_t) > 4) {
    n |= n >> 32;
  }
  n++;
  return n;
}

void VarSizeFifo_initCapacity(VarSizeFifo *fifo, size_t elementWidth, size_t initialCapacity) {
  assert(fifo && "fifo must not be NULL");
  assert(elementWidth > 0 && "elementWidth must be positive");

  size_t capacity = initialCapacity == 0 ? 0 : roundUpPowerOf2(initialCapacity);

  fifo->elementWidth = elementWidth;
  fifo->capacity = capacity;
  fifo->mask = capacity ? capacity - 1 : 0;
  fifo->head = 0;
  fifo->count = 0;

  if (capacity > 0) {
    fifo->data = xmalloc(capacity * elementWidth);
  } else {
    fifo->data = NULL;
  }
}

void VarSizeFifo_done(VarSizeFifo *fifo) {
  assert(fifo && "fifo must not be NULL");

  free(fifo->data);
  fifo->data = NULL;
  fifo->capacity = 0;
  fifo->mask = 0;
  fifo->head = 0;
  fifo->count = 0;
}

void *VarSizeFifo_push(VarSizeFifo *fifo) {
  assert(fifo && "fifo must not be NULL");

  if (fifo->count >= fifo->capacity) {
    // Need to grow - double the capacity
    size_t oldCapacity = fifo->capacity;
    size_t newCapacity = oldCapacity == 0 ? 8 : oldCapacity * 2;
    void *newData = xmalloc(newCapacity * fifo->elementWidth);

    if (fifo->count > 0) {
      // Copy data in correct order to new buffer
      size_t tail = (fifo->head + fifo->count) & fifo->mask;

      if (tail > fifo->head || tail == 0) {
        // Data is contiguous: [head...tail)
        memcpy(
            newData,
            (char *)fifo->data + fifo->head * fifo->elementWidth,
            fifo->count * fifo->elementWidth);
      } else {
        // Data wraps: [head...end][0...tail)
        size_t endCount = oldCapacity - fifo->head;
        size_t wrapCount = tail;

        // Copy [head...end)
        memcpy(
            newData,
            (char *)fifo->data + fifo->head * fifo->elementWidth,
            endCount * fifo->elementWidth);

        // Copy [0...tail)
        memcpy(
            (char *)newData + endCount * fifo->elementWidth,
            fifo->data,
            wrapCount * fifo->elementWidth);
      }
    }

    free(fifo->data);
    fifo->data = newData;
    fifo->capacity = newCapacity;
    fifo->mask = newCapacity - 1;
    fifo->head = 0; // Data now starts at beginning of new buffer
  }

  size_t pushIndex = (fifo->head + fifo->count) & fifo->mask;
  void *result = (char *)fifo->data + pushIndex * fifo->elementWidth;
  fifo->count++;
  return result;
}

void *VarSizeFifo_pop(VarSizeFifo *fifo) {
  assert(fifo && "fifo must not be NULL");

  if (fifo->count == 0)
    return NULL;

  void *result = (char *)fifo->data + fifo->head * fifo->elementWidth;
  fifo->head = (fifo->head + 1) & fifo->mask;
  fifo->count--;

  if (fifo->count == 0) {
    fifo->head = 0; // Reset for consistency
  }

  return result;
}

void *VarSizeFifo_front(const VarSizeFifo *fifo) {
  assert(fifo && "fifo must not be NULL");

  if (fifo->count == 0)
    return NULL;

  return (char *)fifo->data + fifo->head * fifo->elementWidth;
}

void *VarSizeFifo_back(const VarSizeFifo *fifo) {
  assert(fifo && "fifo must not be NULL");

  if (fifo->count == 0)
    return NULL;

  size_t backIndex = (fifo->head + fifo->count - 1) & fifo->mask;
  return (char *)fifo->data + backIndex * fifo->elementWidth;
}

void *VarSizeFifo_peekFront(const VarSizeFifo *fifo, size_t offset) {
  assert(fifo && "fifo must not be NULL");

  if (offset >= fifo->count)
    return NULL;

  size_t index = (fifo->head + offset) & fifo->mask;
  return (char *)fifo->data + index * fifo->elementWidth;
}

void *VarSizeFifo_peekBack(const VarSizeFifo *fifo, size_t offset) {
  assert(fifo && "fifo must not be NULL");

  if (offset >= fifo->count)
    return NULL;

  size_t index = (fifo->head + fifo->count - 1 - offset) & fifo->mask;
  return (char *)fifo->data + index * fifo->elementWidth;
}

void VarSizeFifo_clear(VarSizeFifo *fifo) {
  assert(fifo && "fifo must not be NULL");

  fifo->head = 0;
  fifo->count = 0;
}

void VarSizeFifo_shrinkToFit(VarSizeFifo *fifo) {
  assert(fifo && "fifo must not be NULL");

  if (fifo->count == 0) {
    // Free all memory
    free(fifo->data);
    fifo->data = NULL;
    fifo->capacity = 0;
    fifo->mask = 0;
    fifo->head = 0;
    return;
  }

  size_t newCapacity = roundUpPowerOf2(fifo->count);

  if (newCapacity < fifo->capacity) {
    void *newData = xmalloc(newCapacity * fifo->elementWidth);

    // Calculate tail position
    size_t tail = (fifo->head + fifo->count) & fifo->mask;

    if (tail > fifo->head || tail == 0) {
      // Data is contiguous: [head...tail)
      memcpy(
          newData,
          (char *)fifo->data + fifo->head * fifo->elementWidth,
          fifo->count * fifo->elementWidth);
    } else {
      // Data wraps: [head...end)[0...tail)
      size_t endCount = fifo->capacity - fifo->head;
      size_t wrapCount = tail;

      // Copy [head...end)
      memcpy(
          newData,
          (char *)fifo->data + fifo->head * fifo->elementWidth,
          endCount * fifo->elementWidth);

      // Copy [0...tail)
      memcpy(
          (char *)newData + endCount * fifo->elementWidth,
          fifo->data,
          wrapCount * fifo->elementWidth);
    }

    free(fifo->data);
    fifo->data = newData;
    fifo->capacity = newCapacity;
    fifo->mask = newCapacity - 1;
    fifo->head = 0;
  }
}