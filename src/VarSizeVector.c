#include "VarSizeVector.h"

#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

/// Initial capacity for new vectors
#define INITIAL_CAPACITY 8

/// Ensure vector has capacity for at least minCapacity elements
/// \param vector Vector to resize
/// \param minCapacity Minimum required capacity
static void ensureCapacity(VarSizeVector *vector, size_t minCapacity) {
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
  vector->data = xrealloc(vector->data, newCapacity * vector->elementWidth);
  vector->capacity = newCapacity;
}

void VarSizeVector_init(VarSizeVector *vector, size_t elementWidth) {
  VarSizeVector_initWithCapacity(vector, elementWidth, INITIAL_CAPACITY);
}

void VarSizeVector_initWithCapacity(
    VarSizeVector *vector,
    size_t elementWidth,
    size_t initialCapacity) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(elementWidth > 0 && "elementWidth must be greater than 0");

  vector->size = 0;
  vector->elementWidth = elementWidth;
  vector->capacity = initialCapacity > 0 ? initialCapacity : INITIAL_CAPACITY;
  vector->data = xmalloc(vector->capacity * vector->elementWidth);
}

void VarSizeVector_done(VarSizeVector *vector) {
  if (vector != NULL && vector->data != NULL) {
    free(vector->data);
    vector->data = NULL;
    vector->capacity = 0;
    vector->size = 0;
    vector->elementWidth = 0;
  }
}

void VarSizeVector_pushBackSlow(VarSizeVector *vector, const void *element) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(element != NULL && "element cannot be NULL");

  // Ensure we have capacity for one more element
  ensureCapacity(vector, vector->size + 1);

  void *dest = (char *)vector->data + (vector->size * vector->elementWidth);
  memcpy(dest, element, vector->elementWidth);
  vector->size++;
}

bool VarSizeVector_popBack(VarSizeVector *vector, void *element_out) {
  if (vector == NULL || vector->size == 0)
    return false;

  vector->size--;

  if (element_out != NULL) {
    void *src = (char *)vector->data + (vector->size * vector->elementWidth);
    memcpy(element_out, src, vector->elementWidth);
  }

  return true;
}

void VarSizeVector_reserve(VarSizeVector *vector, size_t newCapacity) {
  assert(vector != NULL && "vector cannot be NULL");

  ensureCapacity(vector, newCapacity);
}

void VarSizeVector_resize(VarSizeVector *vector, size_t newSize, const void *fillElement) {
  assert(vector != NULL && "vector cannot be NULL");

  if (newSize > vector->size) {
    // Growing - ensure capacity and fill new elements
    ensureCapacity(vector, newSize);

    // Fill new elements with fillElement
    if (fillElement != NULL) {
      for (size_t i = vector->size; i < newSize; i++) {
        void *dest = (char *)vector->data + (i * vector->elementWidth);
        memcpy(dest, fillElement, vector->elementWidth);
      }
    } else {
      // Zero-initialize new elements if no fillElement provided
      void *dest = (char *)vector->data + (vector->size * vector->elementWidth);
      size_t bytesToZero = (newSize - vector->size) * vector->elementWidth;
      memset(dest, 0, bytesToZero);
    }
  }
  // If shrinking, we just update the size (no reallocation needed)

  vector->size = newSize;
}

void VarSizeVector_clear(VarSizeVector *vector) {
  if (vector != NULL) {
    vector->size = 0;
  }
}

void VarSizeVector_insert(VarSizeVector *vector, size_t index, const void *element) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(element != NULL && "element cannot be NULL");
  assert(index <= vector->size && "index out of bounds");

  // Ensure capacity for one more element
  ensureCapacity(vector, vector->size + 1);

  // Shift elements to the right to make space
  if (index < vector->size) {
    void *src = (char *)vector->data + (index * vector->elementWidth);
    void *dest = (char *)vector->data + ((index + 1) * vector->elementWidth);
    size_t bytesToMove = (vector->size - index) * vector->elementWidth;
    memmove(dest, src, bytesToMove);
  }

  void *insertDest = (char *)vector->data + (index * vector->elementWidth);
  memcpy(insertDest, element, vector->elementWidth);
  vector->size++;
}

bool VarSizeVector_erase(VarSizeVector *vector, size_t index, void *element_out) {
  if (vector == NULL || index >= vector->size) {
    return false;
  }

  if (element_out != NULL) {
    void *src = (char *)vector->data + (index * vector->elementWidth);
    memcpy(element_out, src, vector->elementWidth);
  }

  // Shift elements to the left to fill the gap
  if (index < vector->size - 1) {
    void *dest = (char *)vector->data + (index * vector->elementWidth);
    void *src = (char *)vector->data + ((index + 1) * vector->elementWidth);
    size_t bytesToMove = (vector->size - index - 1) * vector->elementWidth;
    memmove(dest, src, bytesToMove);
  }

  vector->size--;
  return true;
}

bool VarSizeVector_eraseRange(VarSizeVector *vector, size_t first, size_t last) {
  if (vector == NULL || first > last || last > vector->size) {
    return false;
  }

  if (first == last) {
    return true; // Empty range, nothing to do
  }

  size_t elementsToRemove = last - first;

  // Shift elements after 'last' to position 'first'
  if (last < vector->size) {
    void *dest = (char *)vector->data + (first * vector->elementWidth);
    void *src = (char *)vector->data + (last * vector->elementWidth);
    size_t bytesToMove = (vector->size - last) * vector->elementWidth;
    memmove(dest, src, bytesToMove);
  }

  vector->size -= elementsToRemove;
  return true;
}