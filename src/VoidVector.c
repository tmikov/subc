/// Generated from vector.templ.c.
/// hash: 624e4069a8c3dfb5f17ce906153908b9
/// -DELEMENT_TYPE_DECL=
/// -DVectorTempl=VoidVector
/// -DELEMENT_TYPE=void *
/// -Dvector.templ.h=VoidVector.h

#line 1 "vector.templ.c"
#include "VoidVector.h"

#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

/// Initial capacity for new vectors
#define INITIAL_CAPACITY 8

/// Ensure vector has capacity for at least minCapacity elements
/// \param vector Vector to resize
/// \param minCapacity Minimum required capacity
static void ensureCapacity(VoidVector *vector, size_t minCapacity) {
  assert(vector != NULL && "vector cannot be NULL");

  if (vector->capacity >= minCapacity) {
    return;
  }

  // Calculate new capacity - double current capacity or use minCapacity, whichever is larger
  size_t newCapacity = vector->capacity * 2;
  if (newCapacity < minCapacity) {
    newCapacity = minCapacity;
  }

  // Reallocate data array
  vector->data = xrealloc(vector->data, newCapacity * sizeof(void *));
  vector->capacity = newCapacity;
}

void VoidVector_init(VoidVector *vector) {
  VoidVector_initWithCapacity(vector, INITIAL_CAPACITY);
}

void VoidVector_initWithCapacity(VoidVector *vector, size_t initialCapacity) {
  assert(vector != NULL && "vector cannot be NULL");

  vector->size = 0;
  vector->capacity = initialCapacity > 0 ? initialCapacity : INITIAL_CAPACITY;
  vector->data = xmalloc(vector->capacity * sizeof(void *));
}

void VoidVector_moveInit(VoidVector *dest, VoidVector *src) {
  *dest = *src;
  memset(src, 0, sizeof(*src));
}

void VoidVector_done(VoidVector *vector) {
  if (vector != NULL && vector->data != NULL) {
    free(vector->data);
    vector->data = NULL;
    vector->capacity = 0;
    vector->size = 0;
  }
}

void VoidVector_pushBackSlow(VoidVector *vector, void *value) {
  assert(vector != NULL && "vector cannot be NULL");

  // Ensure we have capacity for one more element
  ensureCapacity(vector, vector->size + 1);

  vector->data[vector->size] = value;
  vector->size++;
}

void **VoidVector_popBack(VoidVector *vector) {
  if (vector == NULL || vector->size == 0)
    return NULL;

  vector->size--;

  return &vector->data[vector->size];
}

void VoidVector_reserve(VoidVector *vector, size_t newCapacity) {
  assert(vector != NULL && "vector cannot be NULL");

  ensureCapacity(vector, newCapacity);
}

void VoidVector_resize(VoidVector *vector, size_t newSize, void *fillValue) {
  assert(vector != NULL && "vector cannot be NULL");

  if (newSize > vector->size) {
    // Growing - ensure capacity and fill new elements
    ensureCapacity(vector, newSize);

    // Fill new elements with fillValue
    for (size_t i = vector->size; i < newSize; i++) {
      vector->data[i] = fillValue;
    }
  }
  // If shrinking, we just update the size (no reallocation needed)

  vector->size = newSize;
}

void VoidVector_shrinkToFit(VoidVector *vector) {
  assert(vector != NULL && "vector cannot be NULL");

  if (vector->size >= vector->capacity)
    return;
  vector->data = xrealloc(vector->data, vector->size * sizeof(void *));
  vector->capacity = vector->size;
}

void VoidVector_clear(VoidVector *vector) {
  if (vector != NULL) {
    vector->size = 0;
  }
}

void VoidVector_insert(VoidVector *vector, size_t index, void *value) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(index <= vector->size && "index out of bounds");

  // Ensure capacity for one more element
  ensureCapacity(vector, vector->size + 1);

  // Shift elements to the right to make space
  if (index < vector->size) {
    memmove(
        &vector->data[index + 1], &vector->data[index], (vector->size - index) * sizeof(void *));
  }

  vector->data[index] = value;
  vector->size++;
}

bool VoidVector_erase(VoidVector *vector, size_t index, void **value_out) {
  if (vector == NULL || index >= vector->size) {
    return false;
  }

  if (value_out != NULL) {
    *value_out = vector->data[index];
  }

  // Shift elements to the left to fill the gap
  if (index < vector->size - 1) {
    memmove(
        &vector->data[index],
        &vector->data[index + 1],
        (vector->size - index - 1) * sizeof(void *));
  }

  vector->size--;
  return true;
}

bool VoidVector_eraseRange(VoidVector *vector, size_t first, size_t last) {
  if (vector == NULL || first > last || last > vector->size) {
    return false;
  }

  if (first == last) {
    return true; // Empty range, nothing to do
  }

  size_t elementsToRemove = last - first;

  // Shift elements after 'last' to position 'first'
  if (last < vector->size) {
    memmove(&vector->data[first], &vector->data[last], (vector->size - last) * sizeof(void *));
  }

  vector->size -= elementsToRemove;
  return true;
}
