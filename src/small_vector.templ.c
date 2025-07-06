#include "small_vector.templ.h"

#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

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

  // Calculate new capacity - double current capacity or use minCapacity, whichever is larger
  size_t newCapacity = vector->capacity * 2;
  if (newCapacity < minCapacity)
    newCapacity = minCapacity;

  // Reallocate data array.
  // NOTE: Since the capacity is insufficient and is at least inlineCapacity, then we must always
  // transition into dynamic storage.

  if (isInlineStorage(vector)) {
    // If we are using inline storage, we need to allocate new memory.
    vector->data = xmalloc(newCapacity * sizeof(ELEMENT_TYPE));
    memcpy(vector->data, vector->inlineStorage, vector->size * sizeof(ELEMENT_TYPE));
  } else {
    // Otherwise, we can just reallocate the existing data.
    vector->data = xrealloc(vector->data, newCapacity * sizeof(ELEMENT_TYPE));
  }
  vector->capacity = newCapacity;
}

void SmallVectorTempl_initCapacity(SmallVectorTempl *vector, size_t initialCapacity) {
  assert(vector != NULL && "vector cannot be NULL");

  vector->data = initialCapacity ? xmalloc(vector->capacity * sizeof(ELEMENT_TYPE)) : NULL;
  vector->inlineStorage = NULL;
  vector->size = 0;
  vector->capacity = initialCapacity;
  vector->inlineCapacity = 0;
}

void SmallVectorTempl_initInline(
    SmallVectorTempl *vector,
    size_t initialCapacity,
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

  ensureCapacity(vector, initialCapacity);
}

void SmallVectorTempl_move(SmallVectorTempl *dest, SmallVectorTempl *src) {
  assert(dest != src && "dst and src cannot be the same");

  // Free dest memory and reset it to inline storage.
  SmallVectorTempl_done(dest);

  // Can source data fit into dest's inline storage?
  if (src->size <= dest->inlineCapacity) {
    memcpy(dest->inlineStorage, src->data, src->size * sizeof(ELEMENT_TYPE));
    dest->data = dest->inlineStorage;
    dest->size = src->size;
  } else {
    // Source data is too large for dest's inline storage.
    if (isInlineStorage(src)) {
      dest->data = xmalloc(src->size * sizeof(ELEMENT_TYPE));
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
  if (!isInlineStorage(vector) && vector->data != NULL)
    free(vector->data);

  // Leave the source in a valid but empty state.
  vector->data = vector->inlineStorage;
  vector->size = 0;
  vector->capacity = vector->inlineCapacity;
}

void SmallVectorTempl_pushBackSlow(SmallVectorTempl *vector, ELEMENT_TYPE value) {
  assert(vector != NULL && "vector cannot be NULL");

  // Ensure we have capacity for one more element
  ensureCapacity(vector, vector->size + 1);

  vector->data[vector->size] = value;
  vector->size++;
}

ELEMENT_TYPE *SmallVectorTempl_popBack(SmallVectorTempl *vector) {
  if (vector == NULL || vector->size == 0)
    return NULL;

  vector->size--;

  return &vector->data[vector->size];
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
    for (size_t i = vector->size; i < newSize; i++) {
      vector->data[i] = fillValue;
    }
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
    memcpy(vector->inlineStorage, vector->data, vector->size * sizeof(ELEMENT_TYPE));
    free(vector->data);
    vector->data = vector->inlineStorage;
    vector->capacity = vector->inlineCapacity;
  } else {
    vector->data = xrealloc(vector->data, vector->size * sizeof(ELEMENT_TYPE));
    vector->capacity = vector->size;
  }
}

void SmallVectorTempl_clear(SmallVectorTempl *vector) {
  if (vector != NULL) {
    vector->size = 0;
  }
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
  vector->size++;
}

bool SmallVectorTempl_erase(SmallVectorTempl *vector, size_t index, ELEMENT_TYPE *value_out) {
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

bool SmallVectorTempl_eraseRange(SmallVectorTempl *vector, size_t first, size_t last) {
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
