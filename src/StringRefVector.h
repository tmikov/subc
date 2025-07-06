/// Generated from vector.templ.h.
/// hash: 20560b03b603c2d72ec9dee2e0cac817
/// -DELEMENT_TYPE_DECL=#include "StringRef.h"
/// -DVectorTempl=StringRefVector
/// -DELEMENT_TYPE=StringRef
/// -DVECTOR_TEMPL=STRINGREF_VECTOR
/// -Dvector.templ.h=StringRefVector.h

#line 1 "vector.templ.h"
#ifndef STRINGREF_VECTOR_H
#define STRINGREF_VECTOR_H

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

/// \file
/// Dynamic array implementation, similar to C++ std::vector<>.

/// Element type for the vector

#include "StringRef.h"

/// Dynamic array of StringRef elements
typedef struct {
  /// Array of StringRef elements
  StringRef *data;
  /// Number of elements currently stored
  size_t size;
  /// Current capacity (total allocated space)
  size_t capacity;
} StringRefVector;

/// Initialize a vector with specified initial capacity
/// \param vector Pointer to vector to initialize (must not be NULL)
/// \param initialCapacity Initial capacity to allocate
void StringRefVector_initCapacity(StringRefVector *vector, size_t initialCapacity);

/// Initialize a vector with default initial capacity
/// \param vector Pointer to vector to initialize (must not be NULL)
static inline void StringRefVector_init(StringRefVector *vector) {
  StringRefVector_initCapacity(vector, 8);
}

/// Initialize a vector by moving from another vector. Somewhat similar to C++ move semantics, but
/// the destination vector MUST NOT already be initialized.
void StringRefVector_moveInit(StringRefVector *dest, StringRefVector *src);

/// Finalize a vector and free its allocated memory
/// \param vector Vector to finalize (can be NULL)
void StringRefVector_done(StringRefVector *vector);

/// Access element at specified index
/// \param vector Vector to access (must not be NULL)
/// \param index Index of element to access (must be valid)
/// \return Element at the specified index
static inline StringRef *StringRefVector_at(StringRefVector *vector, size_t index) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(index < vector->size && "index out of bounds");
  return &vector->data[index];
}

/// Get the first element (front)
/// \param vector Vector to access (must not be NULL and not empty)
/// \return First element in the vector
static inline StringRef *StringRefVector_front(StringRefVector *vector) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(vector->size > 0 && "vector cannot be empty");
  return &vector->data[0];
}

/// Get the last element (back)
/// \param vector Vector to access (must not be NULL and not empty)
/// \return Last element in the vector
static inline StringRef *StringRefVector_back(StringRefVector *vector) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(vector->size > 0 && "vector cannot be empty");
  return &vector->data[vector->size - 1];
}

/// Internal slow-path for pushBack when growth is needed
/// \param vector Vector to modify
/// \param value Value to add
void StringRefVector_pushBackSlow(StringRefVector *vector, StringRef value);

/// Add element to the end of the vector (fast inline path)
/// \param vector Vector to modify (must not be NULL)
/// \param value Value to add
static inline void StringRefVector_pushBack(StringRefVector *vector, StringRef value) {
  assert(vector != NULL && "vector cannot be NULL");

  if (vector->size < vector->capacity) {
    // Fast path - we have capacity
    vector->data[vector->size] = value;
    vector->size++;
  } else {
    // Slow path - need to grow
    StringRefVector_pushBackSlow(vector, value);
  }
}

/// Remove and return the last element
/// \param vector Vector to modify
/// \param value_out Pointer to store the removed element (can be NULL)
/// \return pointer to the removed element, or NULL if vector is empty
StringRef *StringRefVector_popBack(StringRefVector *vector);

/// Reserve capacity for at least the specified number of elements
/// \param vector Vector to modify
/// \param newCapacity Minimum capacity to ensure
void StringRefVector_reserve(StringRefVector *vector, size_t newCapacity);

/// Resize the vector to contain exactly the specified number of elements
/// \param vector Vector to modify
/// \param newSize New size for the vector
/// \param fillValue Value to use for new elements if growing (can be NULL)
void StringRefVector_resize(StringRefVector *vector, size_t newSize, StringRef fillValue);

/// Shrink the vector to fit its current size (release unused capacity)
void StringRefVector_shrinkToFit(StringRefVector *vector);

/// Remove all elements from the vector (but keep capacity)
/// \param vector Vector to clear
void StringRefVector_clear(StringRefVector *vector);

/// Insert element at specified position
/// \param vector Vector to modify
/// \param index Position to insert at (0 <= index <= size)
/// \param value Value to insert
void StringRefVector_insert(StringRefVector *vector, size_t index, StringRef value);

/// Remove element at specified position
/// \param vector Vector to modify
/// \param index Position to remove from (0 <= index < size)
/// \param value_out Pointer to store removed element (can be NULL)
/// \return true if successful, false on error
bool StringRefVector_erase(StringRefVector *vector, size_t index, StringRef *value_out);

/// Remove elements in range [first, last)
/// \param vector Vector to modify
/// \param first First index to remove (inclusive)
/// \param last Last index to remove (exclusive)
/// \return true if successful, false on error
bool StringRefVector_eraseRange(StringRefVector *vector, size_t first, size_t last);

#endif // STRINGREF_VECTOR_H
