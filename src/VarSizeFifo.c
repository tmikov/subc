/// \file VarSizeFifo.c
/// Implementation of FIFO queue for variable-width elements.

#include "VarSizeFifo.h"

#include "xmalloc.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/// Round a capacity up to the next power of 2. Aborts (also with NDEBUG) if \p n is larger than
/// the largest power of 2 representable in size_t.
/// \param n the capacity to round up (must be > 0)
/// \return the smallest power of 2 >= \p n
static size_t roundUpPowerOf2(size_t n) {
  assert(n > 0 && "n must be positive");
  if (n > SIZE_MAX / 2 + 1) {
    fprintf(stderr, "VarSizeFifo: capacity of %zu elements is too large\n", n);
    abort();
  }
  size_t p = 1;
  while (p < n)
    p <<= 1;
  return p;
}

/// Get a pointer to the element at \p offset from the front.
/// \param fifo the fifo (must not be NULL)
/// \param offset offset from the front (must be < capacity)
/// \return pointer to the element's storage
static void *slot(const VarSizeFifo *fifo, size_t offset) {
  size_t index = (fifo->head_ + offset) & (fifo->capacity_ - 1);
  return (char *)fifo->data_ + index * fifo->elementWidth_;
}

/// Move the elements into a new buffer of \p newCapacity elements, front first, and free the old
/// buffer.
/// \param fifo the fifo (must not be NULL)
/// \param newCapacity capacity of the new buffer (a power of 2, must be >= size)
static void relocate(VarSizeFifo *fifo, size_t newCapacity) {
  assert(newCapacity >= fifo->size_ && "new capacity is too small");
  assert((newCapacity & (newCapacity - 1)) == 0 && "capacity must be a power of 2");

  void *newData = xmallocArray(newCapacity, fifo->elementWidth_);

  if (fifo->size_ > 0) {
    // The elements occupy [head, head + size), which may wrap around the end of the buffer.
    size_t firstCount = fifo->capacity_ - fifo->head_;
    if (firstCount > fifo->size_)
      firstCount = fifo->size_;
    size_t wrapCount = fifo->size_ - firstCount;

    memcpy(
        newData,
        (char *)fifo->data_ + fifo->head_ * fifo->elementWidth_,
        firstCount * fifo->elementWidth_);
    if (wrapCount > 0) {
      memcpy(
          (char *)newData + firstCount * fifo->elementWidth_,
          fifo->data_,
          wrapCount * fifo->elementWidth_);
    }
  }

  free(fifo->data_);
  fifo->data_ = newData;
  fifo->capacity_ = newCapacity;
  fifo->head_ = 0;
}

void VarSizeFifo_initCapacity(VarSizeFifo *fifo, size_t elementWidth, size_t initialCapacity) {
  assert(fifo && "fifo must not be NULL");
  assert(elementWidth > 0 && "elementWidth must be positive");

  size_t capacity = initialCapacity == 0 ? 0 : roundUpPowerOf2(initialCapacity);

  fifo->data_ = capacity ? xmallocArray(capacity, elementWidth) : NULL;
  fifo->elementWidth_ = elementWidth;
  fifo->capacity_ = capacity;
  fifo->head_ = 0;
  fifo->size_ = 0;
}

void VarSizeFifo_done(VarSizeFifo *fifo) {
  assert(fifo && "fifo must not be NULL");

  free(fifo->data_);
  fifo->data_ = NULL;
  fifo->capacity_ = 0;
  fifo->head_ = 0;
  fifo->size_ = 0;
}

void *VarSizeFifo_push(VarSizeFifo *fifo) {
  assert(fifo && "fifo must not be NULL");

  if (fifo->size_ == fifo->capacity_)
    relocate(fifo, fifo->capacity_ == 0 ? 8 : roundUpPowerOf2(fifo->capacity_ + 1));

  return slot(fifo, fifo->size_++);
}

void *VarSizeFifo_pop(VarSizeFifo *fifo) {
  assert(fifo && "fifo must not be NULL");

  if (fifo->size_ == 0)
    return NULL;

  void *result = slot(fifo, 0);
  fifo->head_ = (fifo->head_ + 1) & (fifo->capacity_ - 1);
  if (--fifo->size_ == 0)
    fifo->head_ = 0; // Start over at the beginning of the buffer.

  return result;
}

void *VarSizeFifo_peekFront(const VarSizeFifo *fifo, size_t offset) {
  assert(fifo && "fifo must not be NULL");

  if (offset >= fifo->size_)
    return NULL;
  return slot(fifo, offset);
}

void *VarSizeFifo_peekBack(const VarSizeFifo *fifo, size_t offset) {
  assert(fifo && "fifo must not be NULL");

  if (offset >= fifo->size_)
    return NULL;
  return slot(fifo, fifo->size_ - 1 - offset);
}

void VarSizeFifo_clear(VarSizeFifo *fifo) {
  assert(fifo && "fifo must not be NULL");

  fifo->head_ = 0;
  fifo->size_ = 0;
}

void VarSizeFifo_shrinkToFit(VarSizeFifo *fifo) {
  assert(fifo && "fifo must not be NULL");

  if (fifo->size_ == 0) {
    // Free all memory
    VarSizeFifo_done(fifo);
    return;
  }

  size_t newCapacity = roundUpPowerOf2(fifo->size_);
  if (newCapacity < fifo->capacity_)
    relocate(fifo, newCapacity);
}
