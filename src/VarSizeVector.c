#include "VarSizeVector.h"

#include "xmalloc.h"

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/// Check whether an element passed by pointer overlaps the storage of \p vector (all \c capacity
/// elements, including the ones past \c size, such as an element returned by popBack()).
/// \param vector the vector (must not be NULL)
/// \param element pointer to \c elementWidth bytes
/// \return true if the element overlaps the vector's storage
static bool overlapsStorage(const VarSizeVector *vector, const void *element) {
  if (vector->data == NULL)
    return false;
  // Compare as integers: relational comparison of pointers into different objects is undefined.
  uintptr_t start = (uintptr_t)vector->data;
  uintptr_t addr = (uintptr_t)element;
  return addr < start + vector->capacity * vector->elementWidth &&
      addr + vector->elementWidth > start;
}

/// If an element passed by pointer aliases the vector's storage, copy it to a new heap block, so
/// that it survives the vector moving or overwriting its elements. Aliasing is rare, so the cost
/// of the allocation does not matter.
/// \param vector the vector (must not be NULL)
/// \param element pointer to the \c elementWidth bytes to copy
/// \return the heap copy, which the caller must free, or NULL if \p element does not overlap the
///   vector's storage
static void *copyIfAliased(const VarSizeVector *vector, const void *element) {
  if (!overlapsStorage(vector, element))
    return NULL;
  void *copy = xmalloc(vector->elementWidth);
  memcpy(copy, element, vector->elementWidth);
  return copy;
}

/// Ensure vector has capacity for at least minCapacity elements
/// \param vector Vector to resize
/// \param minCapacity Minimum required capacity
static void ensureCapacity(VarSizeVector *vector, size_t minCapacity) {
  assert(vector != NULL && "vector cannot be NULL");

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

  if (VarSizeVector_isInlineStorage(vector)) {
    void *newData = xmallocArray(newCapacity, vector->elementWidth);
    // Without inline storage, data is NULL and size is 0; memcpy must not see a NULL pointer.
    if (vector->size)
      memcpy(newData, vector->data, vector->size * vector->elementWidth);
    vector->data = newData;
  } else {
    // Already on heap, just reallocate
    vector->data = xreallocArray(vector->data, newCapacity, vector->elementWidth);
  }

  vector->capacity = newCapacity;
}

void VarSizeVector_initCapacity(
    VarSizeVector *vector,
    size_t elementWidth,
    size_t initialCapacity) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(elementWidth > 0 && "elementWidth must be greater than 0");

  vector->size = 0;
  vector->elementWidth = elementWidth;
  vector->capacity = initialCapacity;
  vector->data = initialCapacity ? xmallocArray(vector->capacity, vector->elementWidth) : NULL;
  vector->inlineStorage = NULL;
  vector->inlineCapacity = 0;
}

void VarSizeVector_initInline(
    VarSizeVector *vector,
    size_t elementWidth,
    void *inlineStorage,
    size_t inlineCapacity) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(elementWidth > 0 && "elementWidth must be greater than 0");
  assert(inlineCapacity != 0 && "inlineCapacity must be non-zero");
  assert(inlineStorage && "inlineStorage must be provided");

  vector->size = 0;
  vector->elementWidth = elementWidth;
  vector->data = inlineStorage;
  vector->inlineStorage = inlineStorage;
  vector->capacity = inlineCapacity;
  vector->inlineCapacity = inlineCapacity;
}

void VarSizeVector_done(VarSizeVector *vector) {
  assert(vector != NULL && "vector cannot be NULL");

  if (!VarSizeVector_isInlineStorage(vector))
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
    // Growing may move the storage, and filling may overwrite an element past size, so copy
    // fillElement out first if it aliases the vector.
    void *fillCopy = fillElement ? copyIfAliased(vector, fillElement) : NULL;
    if (fillCopy)
      fillElement = fillCopy;

    // Growing - ensure capacity and fill new elements
    ensureCapacity(vector, newSize);

    // Fill new elements with fillElement
    if (fillElement != NULL) {
      for (size_t i = vector->size; i < newSize; ++i) {
        void *dest = (char *)vector->data + (i * vector->elementWidth);
        memcpy(dest, fillElement, vector->elementWidth);
      }
    } else {
      // Zero-initialize new elements if no fillElement provided
      void *dest = (char *)vector->data + (vector->size * vector->elementWidth);
      size_t bytesToZero = (newSize - vector->size) * vector->elementWidth;
      memset(dest, 0, bytesToZero);
    }
    free(fillCopy);
  }
  // If shrinking, we just update the size (no reallocation needed)

  vector->size = newSize;
}

void VarSizeVector_clear(VarSizeVector *vector) {
  assert(vector != NULL && "vector cannot be NULL");

  vector->size = 0;
}

void VarSizeVector_insert(VarSizeVector *vector, size_t index, const void *element) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(element != NULL && "element cannot be NULL");
  assert(index <= vector->size && "index out of bounds");

  // Growing may move the storage and shifting may overwrite the element, so copy it out first
  // if it aliases the vector.
  void *elementCopy = copyIfAliased(vector, element);
  if (elementCopy)
    element = elementCopy;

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
  ++vector->size;
  free(elementCopy);
}

bool VarSizeVector_erase(VarSizeVector *vector, size_t index, void *elementOut) {
  assert(vector != NULL && "vector cannot be NULL");

  if (index >= vector->size)
    return false;

  // If elementOut points into the vector, the shift may overwrite it: save the element and store
  // it after the shift. Aliasing is rare, so the cost of the allocation does not matter.
  void *erased = (char *)vector->data + (index * vector->elementWidth);
  void *saved = NULL;
  if (elementOut != NULL) {
    if (overlapsStorage(vector, elementOut)) {
      saved = xmalloc(vector->elementWidth);
      memcpy(saved, erased, vector->elementWidth);
    } else {
      memcpy(elementOut, erased, vector->elementWidth);
    }
  }

  // Shift elements to the left to fill the gap
  if (index < vector->size - 1) {
    void *dest = (char *)vector->data + (index * vector->elementWidth);
    void *src = (char *)vector->data + ((index + 1) * vector->elementWidth);
    size_t bytesToMove = (vector->size - index - 1) * vector->elementWidth;
    memmove(dest, src, bytesToMove);
  }
  --vector->size;

  if (saved) {
    memcpy(elementOut, saved, vector->elementWidth);
    free(saved);
  }
  return true;
}

bool VarSizeVector_eraseRange(VarSizeVector *vector, size_t first, size_t last) {
  assert(vector != NULL && "vector cannot be NULL");

  if (first > last || last > vector->size)
    return false;

  if (first == last)
    return true; // Empty range, nothing to do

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
  if (VarSizeVector_isInlineStorage(vector))
    return;

  // If the size is less than or equal to inline capacity, we can switch back to inline storage.
  if (vector->size <= vector->inlineCapacity) {
    // inlineStorage may be NULL (with size 0); memcpy must not see a NULL pointer.
    if (vector->size)
      memcpy(vector->inlineStorage, vector->data, vector->size * vector->elementWidth);
    free(vector->data);
    vector->data = vector->inlineStorage;
    vector->capacity = vector->inlineCapacity;
  } else {
    vector->data = xreallocArray(vector->data, vector->size, vector->elementWidth);
    vector->capacity = vector->size;
  }
}

void VarSizeVector_move(VarSizeVector *dest, VarSizeVector *src) {
  assert(dest != NULL && "dest cannot be NULL");
  assert(src != NULL && "src cannot be NULL");
  assert(dest != src && "dest and src cannot be the same");
  assert(dest->elementWidth == src->elementWidth && "src element width mismatch");

  // Free dest memory and reset it to inline storage.
  VarSizeVector_done(dest);

  // Copy the elements into dest's inline storage if they fit. Without inline storage, dest takes
  // over the heap block of src, even an empty one, like VoidVector_move(); if src has no heap
  // block and is empty, there is nothing to take over or copy.
  bool copyToInline = dest->inlineCapacity != 0
      ? src->size <= dest->inlineCapacity
      : src->size == 0 && VarSizeVector_isInlineStorage(src);
  if (copyToInline) {
    // dest->inlineStorage may be NULL (with size 0); memcpy must not see a NULL pointer.
    if (src->size)
      memcpy(dest->inlineStorage, src->data, src->size * src->elementWidth);
    dest->data = dest->inlineStorage;
    dest->size = src->size;
  } else {
    // dest has no inline storage, or the elements don't fit in it.
    if (VarSizeVector_isInlineStorage(src)) {
      dest->data = xmallocArray(src->size, src->elementWidth);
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
