/// Generated from small_vector.templ.c.
/// hash: 961986bb3f0ee31ef644a0438a72d282
/// -DELEMENT_TYPE_DECL=
/// -DSmallVectorTempl=SmallVoidVector
/// -DELEMENT_TYPE=void *
/// -DSMALL_VECTOR_TEMPL=SMALL_VOID_VECTOR
/// -Dsmall_vector.templ.h=SmallVoidVector.h

// clang-format off

#line 1 "small_vector.templ.c"
#include "SmallVoidVector.h"

#include "xmalloc.h"

#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/// \param vector Vector to check
/// \return true if the vector is using inline storage.
static inline bool isInlineStorage(SmallVoidVector *vector) {
  return vector->data == vector->inlineStorage;
}

/// Ensure vector has capacity for at least minCapacity elements
/// \param vector Vector to resize
/// \param minCapacity Minimum required capacity
static void ensureCapacity(SmallVoidVector *vector, size_t minCapacity) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(vector->capacity >= vector->inlineCapacity && "capacity must be at least inlineCapacity");

  if (vector->capacity >= minCapacity)
    return;

  // Calculate new capacity - double current capacity or use minCapacity, whichever is larger.
  // If doubling overflows, ask for SIZE_MAX elements: the allocation then aborts.
  size_t newCapacity = vector->capacity <= SIZE_MAX / 2 ? vector->capacity * 2 : SIZE_MAX;
  if (newCapacity < minCapacity)
    newCapacity = minCapacity;

  // Reallocate data array.
  // NOTE: Since the capacity is insufficient and is at least inlineCapacity, then we must always
  // transition into dynamic storage.

  if (isInlineStorage(vector)) {
    // If we are using inline storage, we need to allocate new memory.
    void * *newData = xmallocArray(newCapacity, sizeof(void *));
    // Without inline storage, data is NULL and size is 0; memcpy must not see a NULL pointer.
    if (vector->size)
      memcpy(newData, vector->inlineStorage, vector->size * sizeof(void *));
    vector->data = newData;
  } else {
    // Otherwise, we can just reallocate the existing data.
    vector->data = xreallocArray(vector->data, newCapacity, sizeof(void *));
  }
  vector->capacity = newCapacity;
}

void SmallVoidVector_initCapacity(SmallVoidVector *vector, size_t initialCapacity) {
  assert(vector != NULL && "vector cannot be NULL");

  vector->data = initialCapacity ? xmallocArray(initialCapacity, sizeof(void *)) : NULL;
  vector->inlineStorage = NULL;
  vector->size = 0;
  vector->capacity = initialCapacity;
  vector->inlineCapacity = 0;
}

void SmallVoidVector_initInline(
    SmallVoidVector *vector,
    void * *inlineStorage,
    size_t inlineCapacity) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(inlineCapacity != 0 && "inlineCapacity must be non-zero");
  assert(inlineStorage && "inlineStorage must be provided");

  vector->data = inlineStorage;
  vector->inlineStorage = inlineStorage;
  vector->size = 0;
  vector->capacity = inlineCapacity;
  vector->inlineCapacity = inlineCapacity;
}

void SmallVoidVector_move(SmallVoidVector *dest, SmallVoidVector *src) {
  assert(dest != NULL && "dest cannot be NULL");
  assert(src != NULL && "src cannot be NULL");
  assert(dest != src && "dest and src cannot be the same");

  // Free dest memory and reset it to inline storage.
  SmallVoidVector_done(dest);

  // Copy the elements into dest's inline storage if they fit. Without inline storage, dest takes
  // over the heap block of src, even an empty one, like VoidVector_move(); if src has no heap
  // block and is empty, there is nothing to take over or copy.
  bool copyToInline = dest->inlineCapacity != 0 ? src->size <= dest->inlineCapacity
                                                : src->size == 0 && isInlineStorage(src);
  if (copyToInline) {
    // dest->inlineStorage may be NULL (with size 0); memcpy must not see a NULL pointer.
    if (src->size)
      memcpy(dest->inlineStorage, src->data, src->size * sizeof(void *));
    dest->data = dest->inlineStorage;
    dest->size = src->size;
  } else {
    // dest has no inline storage, or the elements don't fit in it.
    if (isInlineStorage(src)) {
      dest->data = xmallocArray(src->size, sizeof(void *));
      memcpy(dest->data, src->data, src->size * sizeof(void *));
      dest->size = src->size;
      dest->capacity = src->size;
    } else {
      // Transfer the existing heap allocated buffer.
      dest->data = src->data;
      dest->size = src->size;
      dest->capacity = src->capacity;

      // Reset the source to inline storage state.
      src->data = src->inlineStorage;
      src->size = 0;
      src->capacity = src->inlineCapacity;
    }
  }

  // Free the source vector's heap data if it is still there.
  SmallVoidVector_done(src);
}

void SmallVoidVector_done(SmallVoidVector *vector) {
  assert(vector != NULL && "vector cannot be NULL");

  if (!isInlineStorage(vector))
    free(vector->data);

  // Leave the vector in a valid but empty state.
  vector->data = vector->inlineStorage;
  vector->size = 0;
  vector->capacity = vector->inlineCapacity;
}

void SmallVoidVector_pushBackSlow(SmallVoidVector *vector, void * value) {
  assert(vector != NULL && "vector cannot be NULL");

  // Ensure we have capacity for one more element
  ensureCapacity(vector, vector->size + 1);

  vector->data[vector->size] = value;
  ++vector->size;
}

void SmallVoidVector_reserve(SmallVoidVector *vector, size_t newCapacity) {
  assert(vector != NULL && "vector cannot be NULL");

  ensureCapacity(vector, newCapacity);
}

void SmallVoidVector_resize(SmallVoidVector *vector, size_t newSize, void * fillValue) {
  assert(vector != NULL && "vector cannot be NULL");

  if (newSize > vector->size) {
    // Growing - ensure capacity and fill new elements
    ensureCapacity(vector, newSize);

    // Fill new elements with fillValue
    for (size_t i = vector->size; i < newSize; ++i)
      vector->data[i] = fillValue;
  }
  // If shrinking, we just update the size (no reallocation needed)

  vector->size = newSize;
}

void SmallVoidVector_shrinkToFit(SmallVoidVector *vector) {
  assert(vector != NULL && "vector cannot be NULL");

  if (vector->size >= vector->capacity)
    return;
  // If we are using inline storage, it is already shrunk.
  if (isInlineStorage(vector))
    return;

  // If the size is less than or equal to inline capacity, we can switch back to inline storage.
  if (vector->size <= vector->inlineCapacity) {
    // inlineStorage may be NULL (with size 0); memcpy must not see a NULL pointer.
    if (vector->size)
      memcpy(vector->inlineStorage, vector->data, vector->size * sizeof(void *));
    free(vector->data);
    vector->data = vector->inlineStorage;
    vector->capacity = vector->inlineCapacity;
  } else {
    vector->data = xreallocArray(vector->data, vector->size, sizeof(void *));
    vector->capacity = vector->size;
  }
}

void SmallVoidVector_clear(SmallVoidVector *vector) {
  assert(vector != NULL && "vector cannot be NULL");

  vector->size = 0;
}

void SmallVoidVector_insert(SmallVoidVector *vector, size_t index, void * value) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(index <= vector->size && "index out of bounds");

  // Ensure capacity for one more element
  ensureCapacity(vector, vector->size + 1);

  // Shift elements to the right to make space
  if (index < vector->size) {
    memmove(
        &vector->data[index + 1],
        &vector->data[index],
        (vector->size - index) * sizeof(void *));
  }

  vector->data[index] = value;
  ++vector->size;
}

bool SmallVoidVector_erase(SmallVoidVector *vector, size_t index, void * *valueOut) {
  assert(vector != NULL && "vector cannot be NULL");

  if (index >= vector->size)
    return false;

  // Read the element before shifting and store it after, so valueOut may point into the vector.
  void * erased = vector->data[index];

  // Shift elements to the left to fill the gap
  if (index < vector->size - 1) {
    memmove(
        &vector->data[index],
        &vector->data[index + 1],
        (vector->size - index - 1) * sizeof(void *));
  }
  --vector->size;

  if (valueOut != NULL)
    *valueOut = erased;
  return true;
}

bool SmallVoidVector_eraseRange(SmallVoidVector *vector, size_t first, size_t last) {
  assert(vector != NULL && "vector cannot be NULL");

  if (first > last || last > vector->size)
    return false;

  if (first == last)
    return true; // Empty range, nothing to do

  size_t elementsToRemove = last - first;

  // Shift elements after 'last' to position 'first'
  if (last < vector->size) {
    memmove(
        &vector->data[first], &vector->data[last], (vector->size - last) * sizeof(void *));
  }

  vector->size -= elementsToRemove;
  return true;
}
