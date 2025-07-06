/// Generated from small_vector.templ.c.
/// hash: 994f2b4b1a2ba0f8080e3f567b6a1637
/// -DELEMENT_TYPE_DECL=
/// -DSmallVectorTempl=SmallVoidVector
/// -DELEMENT_TYPE=void *
/// -DVECTOR_TEMPL=SMALL_VOID_VECTOR
/// -Dsmall_vector.templ.h=SmallVoidVector.h

// clang-format off

#line 1 "small_vector.templ.c"
#include "SmallVoidVector.h"

#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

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

  // Calculate new capacity - double current capacity or use minCapacity, whichever is larger
  size_t newCapacity = vector->capacity * 2;
  if (newCapacity < minCapacity)
    newCapacity = minCapacity;

  // Reallocate data array.
  // NOTE: Since the capacity is insufficient and is at least inlineCapacity, then we must always
  // transition into dynamic storage.

  if (isInlineStorage(vector)) {
    // If we are using inline storage, we need to allocate new memory.
    vector->data = xmalloc(newCapacity * sizeof(void *));
    memcpy(vector->data, vector->inlineStorage, vector->size * sizeof(void *));
  } else {
    // Otherwise, we can just reallocate the existing data.
    vector->data = xrealloc(vector->data, newCapacity * sizeof(void *));
  }
  vector->capacity = newCapacity;
}

void SmallVoidVector_initCapacity(SmallVoidVector *vector, size_t initialCapacity) {
  assert(vector != NULL && "vector cannot be NULL");

  vector->data = initialCapacity ? xmalloc(vector->capacity * sizeof(void *)) : NULL;
  vector->inlineStorage = NULL;
  vector->size = 0;
  vector->capacity = initialCapacity;
  vector->inlineCapacity = 0;
}

void SmallVoidVector_initInline(
    SmallVoidVector *vector,
    size_t initialCapacity,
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

  ensureCapacity(vector, initialCapacity);
}

void SmallVoidVector_move(SmallVoidVector *dest, SmallVoidVector *src) {
  assert(dest != src && "dst and src cannot be the same");

  // Free dest memory and reset it to inline storage.
  SmallVoidVector_done(dest);

  // Can source data fit into dest's inline storage?
  if (src->size <= dest->inlineCapacity) {
    memcpy(dest->inlineStorage, src->data, src->size * sizeof(void *));
    dest->data = dest->inlineStorage;
    dest->size = src->size;
  } else {
    // Source data is too large for dest's inline storage.
    if (isInlineStorage(src)) {
      dest->data = xmalloc(src->size * sizeof(void *));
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
  if (!isInlineStorage(vector) && vector->data != NULL)
    free(vector->data);

  // Leave the source in a valid but empty state.
  vector->data = vector->inlineStorage;
  vector->size = 0;
  vector->capacity = vector->inlineCapacity;
}

void SmallVoidVector_pushBackSlow(SmallVoidVector *vector, void * value) {
  assert(vector != NULL && "vector cannot be NULL");

  // Ensure we have capacity for one more element
  ensureCapacity(vector, vector->size + 1);

  vector->data[vector->size] = value;
  vector->size++;
}

void * *SmallVoidVector_popBack(SmallVoidVector *vector) {
  if (vector == NULL || vector->size == 0)
    return NULL;

  vector->size--;

  return &vector->data[vector->size];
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
    for (size_t i = vector->size; i < newSize; i++) {
      vector->data[i] = fillValue;
    }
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
    memcpy(vector->inlineStorage, vector->data, vector->size * sizeof(void *));
    free(vector->data);
    vector->data = vector->inlineStorage;
    vector->capacity = vector->inlineCapacity;
  } else {
    vector->data = xrealloc(vector->data, vector->size * sizeof(void *));
    vector->capacity = vector->size;
  }
}

void SmallVoidVector_clear(SmallVoidVector *vector) {
  if (vector != NULL) {
    vector->size = 0;
  }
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
  vector->size++;
}

bool SmallVoidVector_erase(SmallVoidVector *vector, size_t index, void * *value_out) {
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

bool SmallVoidVector_eraseRange(SmallVoidVector *vector, size_t first, size_t last) {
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
        &vector->data[first], &vector->data[last], (vector->size - last) * sizeof(void *));
  }

  vector->size -= elementsToRemove;
  return true;
}
