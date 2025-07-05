#include "vector.templ.h"

#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

/// Initial capacity for new vectors
#define INITIAL_CAPACITY 8

/// Ensure vector has capacity for at least minCapacity elements
/// \param vector Vector to resize
/// \param minCapacity Minimum required capacity
static void ensureCapacity(VectorTempl *vector, size_t minCapacity) {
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
  vector->data = xrealloc(vector->data, newCapacity * sizeof(ELEMENT_TYPE));
  vector->capacity = newCapacity;
}

void VectorTempl_init(VectorTempl *vector) {
  VectorTempl_initWithCapacity(vector, INITIAL_CAPACITY);
}

void VectorTempl_initWithCapacity(VectorTempl *vector, size_t initialCapacity) {
  assert(vector != NULL && "vector cannot be NULL");

  vector->size = 0;
  vector->capacity = initialCapacity > 0 ? initialCapacity : INITIAL_CAPACITY;
  vector->data = xmalloc(vector->capacity * sizeof(ELEMENT_TYPE));
}

void VectorTempl_moveInit(VectorTempl *dest, VectorTempl *src) {
  *dest = *src;
  memset(src, 0, sizeof(*src));
}

void VectorTempl_done(VectorTempl *vector) {
  if (vector != NULL && vector->data != NULL) {
    free(vector->data);
    vector->data = NULL;
    vector->capacity = 0;
    vector->size = 0;
  }
}

void VectorTempl_pushBackSlow(VectorTempl *vector, ELEMENT_TYPE value) {
  assert(vector != NULL && "vector cannot be NULL");

  // Ensure we have capacity for one more element
  ensureCapacity(vector, vector->size + 1);

  vector->data[vector->size] = value;
  vector->size++;
}

ELEMENT_TYPE *VectorTempl_popBack(VectorTempl *vector) {
  if (vector == NULL || vector->size == 0)
    return NULL;

  vector->size--;

  return &vector->data[vector->size];
}

void VectorTempl_reserve(VectorTempl *vector, size_t newCapacity) {
  assert(vector != NULL && "vector cannot be NULL");

  ensureCapacity(vector, newCapacity);
}

void VectorTempl_resize(VectorTempl *vector, size_t newSize, ELEMENT_TYPE fillValue) {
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

void VectorTempl_shrinkToFit(VectorTempl *vector) {
  assert(vector != NULL && "vector cannot be NULL");

  if (vector->size >= vector->capacity)
    return;
  vector->data = xrealloc(vector->data, vector->size * sizeof(ELEMENT_TYPE));
  vector->capacity = vector->size;
}

void VectorTempl_clear(VectorTempl *vector) {
  if (vector != NULL) {
    vector->size = 0;
  }
}

void VectorTempl_insert(VectorTempl *vector, size_t index, ELEMENT_TYPE value) {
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
  vector->size++;
}

bool VectorTempl_erase(VectorTempl *vector, size_t index, ELEMENT_TYPE *value_out) {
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
        (vector->size - index - 1) * sizeof(ELEMENT_TYPE));
  }

  vector->size--;
  return true;
}

bool VectorTempl_eraseRange(VectorTempl *vector, size_t first, size_t last) {
  if (vector == NULL || first > last || last > vector->size) {
    return false;
  }

  if (first == last) {
    return true; // Empty range, nothing to do
  }

  size_t elementsToRemove = last - first;

  // Shift elements after 'last' to position 'first'
  if (last < vector->size) {
    memmove(
        &vector->data[first], &vector->data[last], (vector->size - last) * sizeof(ELEMENT_TYPE));
  }

  vector->size -= elementsToRemove;
  return true;
}
