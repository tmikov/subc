/// Generated from vector.templ.c.
/// hash: 8b42159ead6e27acd275b07f9c07f480
/// -DELEMENT_TYPE_DECL=
/// -DVectorTempl=VoidVector
/// -DELEMENT_TYPE=void *
/// -Dvector.templ.h=VoidVector.h

// clang-format off

#line 1 "vector.templ.c"
#include "VoidVector.h"

#include "xmalloc.h"

#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/// Ensure vector has capacity for at least minCapacity elements
/// \param vector Vector to resize
/// \param minCapacity Minimum required capacity
static void ensureCapacity(VoidVector *vector, size_t minCapacity) {
  assert(vector != NULL && "vector cannot be NULL");

  if (vector->capacity >= minCapacity)
    return;

  // Calculate new capacity - double current capacity or use minCapacity, whichever is larger.
  // If doubling overflows, ask for SIZE_MAX elements: the allocation then aborts.
  size_t newCapacity = vector->capacity <= SIZE_MAX / 2 ? vector->capacity * 2 : SIZE_MAX;
  if (newCapacity < minCapacity)
    newCapacity = minCapacity;

  // Reallocate data array
  vector->data = xreallocArray(vector->data, newCapacity, sizeof(void *));
  vector->capacity = newCapacity;
}

void VoidVector_initCapacity(VoidVector *vector, size_t initialCapacity) {
  assert(vector != NULL && "vector cannot be NULL");

  vector->size = 0;
  vector->capacity = initialCapacity;
  vector->data = initialCapacity ? xmallocArray(vector->capacity, sizeof(void *)) : NULL;
}

void VoidVector_moveInit(VoidVector *dest, VoidVector *src) {
  assert(dest != NULL && "dest cannot be NULL");
  assert(src != NULL && "src cannot be NULL");
  assert(dest != src && "dest and src cannot be the same");

  *dest = *src;
  src->data = NULL;
  src->size = 0;
  src->capacity = 0;
}

void VoidVector_move(VoidVector *dest, VoidVector *src) {
  assert(dest != NULL && "dest cannot be NULL");
  assert(src != NULL && "src cannot be NULL");
  assert(dest != src && "dest and src cannot be the same");

  VoidVector_done(dest);
  VoidVector_moveInit(dest, src);
}

void VoidVector_done(VoidVector *vector) {
  assert(vector != NULL && "vector cannot be NULL");

  free(vector->data);
  vector->data = NULL;
  vector->capacity = 0;
  vector->size = 0;
}

void VoidVector_pushBackSlow(VoidVector *vector, void * value) {
  assert(vector != NULL && "vector cannot be NULL");

  // Ensure we have capacity for one more element
  ensureCapacity(vector, vector->size + 1);

  vector->data[vector->size] = value;
  ++vector->size;
}

void * *VoidVector_popBack(VoidVector *vector) {
  assert(vector != NULL && "vector cannot be NULL");

  if (vector->size == 0)
    return NULL;

  --vector->size;
  return &vector->data[vector->size];
}

void VoidVector_reserve(VoidVector *vector, size_t newCapacity) {
  assert(vector != NULL && "vector cannot be NULL");

  ensureCapacity(vector, newCapacity);
}

void VoidVector_resize(VoidVector *vector, size_t newSize, void * fillValue) {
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

void VoidVector_shrinkToFit(VoidVector *vector) {
  assert(vector != NULL && "vector cannot be NULL");

  if (vector->size >= vector->capacity)
    return;
  if (vector->size == 0) {
    free(vector->data);
    vector->data = NULL;
  } else {
    vector->data = xreallocArray(vector->data, vector->size, sizeof(void *));
  }
  vector->capacity = vector->size;
}

void VoidVector_clear(VoidVector *vector) {
  assert(vector != NULL && "vector cannot be NULL");

  vector->size = 0;
}

void VoidVector_insert(VoidVector *vector, size_t index, void * value) {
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

bool VoidVector_erase(VoidVector *vector, size_t index, void * *valueOut) {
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

bool VoidVector_eraseRange(VoidVector *vector, size_t first, size_t last) {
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
