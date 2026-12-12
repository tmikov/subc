#include "small_vector.templ.h"

#include "xmalloc.h"

#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/// \param vector Vector to check
/// \return true if the vector is using inline storage.
static inline bool isInlineStorage(SmallVectorTempl *vector) {
  return vector->data == vector->inlineStorage;
}

/// Ensure vector has capacity for at least minCapacity elements
/// \param vector Vector to resize
/// \param minCapacity Minimum required capacity
static void ensureCapacity(SmallVectorTempl *vector, size_t minCapacity) {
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
    ELEMENT_TYPE *newData = xmallocArray(newCapacity, sizeof(ELEMENT_TYPE));
    // Without inline storage, data is NULL and size is 0; memcpy must not see a NULL pointer.
    if (vector->size)
      memcpy(newData, vector->inlineStorage, vector->size * sizeof(ELEMENT_TYPE));
    vector->data = newData;
  } else {
    // Otherwise, we can just reallocate the existing data.
    vector->data = xreallocArray(vector->data, newCapacity, sizeof(ELEMENT_TYPE));
  }
  vector->capacity = newCapacity;
}

void SmallVectorTempl_initCapacity(SmallVectorTempl *vector, size_t initialCapacity) {
  assert(vector != NULL && "vector cannot be NULL");

  vector->data = initialCapacity ? xmallocArray(initialCapacity, sizeof(ELEMENT_TYPE)) : NULL;
  vector->inlineStorage = NULL;
  vector->size = 0;
  vector->capacity = initialCapacity;
  vector->inlineCapacity = 0;
}

void SmallVectorTempl_initInline(
    SmallVectorTempl *vector,
    ELEMENT_TYPE *inlineStorage,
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

void SmallVectorTempl_move(SmallVectorTempl *dest, SmallVectorTempl *src) {
  assert(dest != NULL && "dest cannot be NULL");
  assert(src != NULL && "src cannot be NULL");
  assert(dest != src && "dest and src cannot be the same");

  // Free dest memory and reset it to inline storage.
  SmallVectorTempl_done(dest);

  // Copy the elements into dest's inline storage if they fit. Without inline storage, dest takes
  // over the heap block of src, even an empty one, like VoidVector_move(); if src has no heap
  // block and is empty, there is nothing to take over or copy.
  bool copyToInline = dest->inlineCapacity != 0 ? src->size <= dest->inlineCapacity
                                                : src->size == 0 && isInlineStorage(src);
  if (copyToInline) {
    // dest->inlineStorage may be NULL (with size 0); memcpy must not see a NULL pointer.
    if (src->size)
      memcpy(dest->inlineStorage, src->data, src->size * sizeof(ELEMENT_TYPE));
    dest->data = dest->inlineStorage;
    dest->size = src->size;
  } else {
    // dest has no inline storage, or the elements don't fit in it.
    if (isInlineStorage(src)) {
      dest->data = xmallocArray(src->size, sizeof(ELEMENT_TYPE));
      memcpy(dest->data, src->data, src->size * sizeof(ELEMENT_TYPE));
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
  SmallVectorTempl_done(src);
}

void SmallVectorTempl_done(SmallVectorTempl *vector) {
  assert(vector != NULL && "vector cannot be NULL");

  if (!isInlineStorage(vector))
    free(vector->data);

  // Leave the vector in a valid but empty state.
  vector->data = vector->inlineStorage;
  vector->size = 0;
  vector->capacity = vector->inlineCapacity;
}

void SmallVectorTempl_pushBackSlow(SmallVectorTempl *vector, ELEMENT_TYPE value) {
  assert(vector != NULL && "vector cannot be NULL");

  // Ensure we have capacity for one more element
  ensureCapacity(vector, vector->size + 1);

  vector->data[vector->size] = value;
  ++vector->size;
}

void SmallVectorTempl_reserve(SmallVectorTempl *vector, size_t newCapacity) {
  assert(vector != NULL && "vector cannot be NULL");

  ensureCapacity(vector, newCapacity);
}

void SmallVectorTempl_resize(SmallVectorTempl *vector, size_t newSize, ELEMENT_TYPE fillValue) {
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

void SmallVectorTempl_shrinkToFit(SmallVectorTempl *vector) {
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
      memcpy(vector->inlineStorage, vector->data, vector->size * sizeof(ELEMENT_TYPE));
    free(vector->data);
    vector->data = vector->inlineStorage;
    vector->capacity = vector->inlineCapacity;
  } else {
    vector->data = xreallocArray(vector->data, vector->size, sizeof(ELEMENT_TYPE));
    vector->capacity = vector->size;
  }
}

void SmallVectorTempl_clear(SmallVectorTempl *vector) {
  assert(vector != NULL && "vector cannot be NULL");

  vector->size = 0;
}

void SmallVectorTempl_insert(SmallVectorTempl *vector, size_t index, ELEMENT_TYPE value) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(index <= vector->size && "index out of bounds");

  // Ensure capacity for one more element
  ensureCapacity(vector, vector->size + 1);

  // Shift elements to the right to make space
  if (index < vector->size) {
    memmove(
        &vector->data[index + 1],
        &vector->data[index],
        (vector->size - index) * sizeof(ELEMENT_TYPE));
  }

  vector->data[index] = value;
  ++vector->size;
}

bool SmallVectorTempl_erase(SmallVectorTempl *vector, size_t index, ELEMENT_TYPE *valueOut) {
  assert(vector != NULL && "vector cannot be NULL");

  if (index >= vector->size)
    return false;

  // Read the element before shifting and store it after, so valueOut may point into the vector.
  ELEMENT_TYPE erased = vector->data[index];

  // Shift elements to the left to fill the gap
  if (index < vector->size - 1) {
    memmove(
        &vector->data[index],
        &vector->data[index + 1],
        (vector->size - index - 1) * sizeof(ELEMENT_TYPE));
  }
  --vector->size;

  if (valueOut != NULL)
    *valueOut = erased;
  return true;
}

bool SmallVectorTempl_eraseRange(SmallVectorTempl *vector, size_t first, size_t last) {
  assert(vector != NULL && "vector cannot be NULL");

  if (first > last || last > vector->size)
    return false;

  if (first == last)
    return true; // Empty range, nothing to do

  size_t elementsToRemove = last - first;

  // Shift elements after 'last' to position 'first'
  if (last < vector->size) {
    memmove(
        &vector->data[first], &vector->data[last], (vector->size - last) * sizeof(ELEMENT_TYPE));
  }

  vector->size -= elementsToRemove;
  return true;
}
