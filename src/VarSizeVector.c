#include "VarSizeVector.h"

#include "xmalloc.h"

#include <assert.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

// To save typing
#define isInlineStorage(vector) VarSizeVector_isInlineStorage(vector)

/// Ensure vector has capacity for at least minCapacity elements
/// \param vector Vector to resize
/// \param minCapacity Minimum required capacity
static void ensureCapacity(VarSizeVector *vector, size_t minCapacity) {
  assert(vector != NULL && "vector cannot be NULL");

  if (vector->capacity >= minCapacity)
    return;

  // Calculate new capacity - double current capacity or use minCapacity, whichever is larger
  size_t newCapacity = vector->capacity * 2;
  if (newCapacity < minCapacity)
    newCapacity = minCapacity;

  // Reallocate data array.
  // NOTE: Since the capacity is insufficient and is at least inlineCapacity, then we must always
  // transition into dynamic storage.

  if (isInlineStorage(vector)) {
    void *newData = xmalloc(newCapacity * vector->elementWidth);
    memcpy(newData, vector->data, vector->size * vector->elementWidth);
    vector->data = newData;
  } else {
    // Already on heap, just reallocate
    vector->data = xrealloc(vector->data, newCapacity * vector->elementWidth);
  }

  vector->capacity = newCapacity;
}

void VarSizeVector_init(VarSizeVector *vector, size_t elementWidth) {
  VarSizeVector_initWithCapacity(vector, elementWidth, 8);
}

void VarSizeVector_initWithCapacity(
    VarSizeVector *vector,
    size_t elementWidth,
    size_t initialCapacity) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(elementWidth > 0 && "elementWidth must be greater than 0");

  vector->size = 0;
  vector->elementWidth = elementWidth;
  vector->capacity = initialCapacity;
  vector->data = initialCapacity ? xmalloc(vector->capacity * vector->elementWidth) : NULL;
  vector->inlineStorage = NULL;
  vector->inlineCapacity = 0;
}

void VarSizeVector_initWithInlineStorage(
    VarSizeVector *vector,
    size_t elementWidth,
    size_t initialCapacity,
    void *inlineStorage,
    size_t inlineCapacity) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(elementWidth > 0 && "elementWidth must be greater than 0");
  assert(
      !inlineStorage == !inlineCapacity &&
      "inlineStorage must be provided if inlineCapacity is non-zero");

  vector->size = 0;
  vector->elementWidth = elementWidth;
  vector->data = inlineStorage;
  vector->inlineStorage = inlineStorage;
  vector->capacity = inlineCapacity;
  vector->inlineCapacity = inlineCapacity;

  ensureCapacity(vector, initialCapacity);
}

void VarSizeVector_done(VarSizeVector *vector) {
  if (!isInlineStorage(vector))
    free(vector->data);

  // Reset to an empty but valid state
  vector->data = vector->inlineStorage;
  vector->capacity = vector->inlineCapacity;
  vector->size = 0;
}

void *VarSizeVector_pushBackSlow(VarSizeVector *vector) {
  assert(vector != NULL && "vector cannot be NULL");

  // Ensure we have capacity for one more element
  ensureCapacity(vector, vector->size + 1);

  return (char *)vector->data + (vector->size++ * vector->elementWidth);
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
  if (vector != NULL)
    vector->size = 0;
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

void VarSizeVector_shrinkToFit(VarSizeVector *vector) {
  assert(vector != NULL && "vector cannot be NULL");

  if (vector->size >= vector->capacity)
    return;
  // If we are using inline storage, it is already shrunk.
  if (isInlineStorage(vector))
    return;

  // If the size is less than or equal to inline capacity, we can switch back to inline storage.
  if (vector->size <= vector->inlineCapacity) {
    memcpy(vector->inlineStorage, vector->data, vector->size * vector->elementWidth);
    free(vector->data);
    vector->data = vector->inlineStorage;
    vector->capacity = vector->inlineCapacity;
  } else {
    vector->data = xrealloc(vector->data, vector->size * vector->elementWidth);
    vector->capacity = vector->size;
  }
}

void VarSizeVector_move(VarSizeVector *dest, VarSizeVector *src) {
  assert(dest != src && "dst and src cannot be the same");
  assert(dest->elementWidth == src->elementWidth && "src element width mismatch");

  // Free dest memory and reset it to inline storage.
  VarSizeVector_done(dest);

  // Can source data fit into dest's inline storage?
  if (src->size <= dest->inlineCapacity) {
    memcpy(dest->inlineStorage, src->data, src->size * src->elementWidth);
    dest->data = dest->inlineStorage;
    dest->size = src->size;
  } else {
    // Source data is too large for dest's inline storage.
    if (isInlineStorage(src)) {
      dest->data = xmalloc(src->size * src->elementWidth);
      memcpy(dest->data, src->data, src->size * src->elementWidth);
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
  VarSizeVector_done(src);
}
