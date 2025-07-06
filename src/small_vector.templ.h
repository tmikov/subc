#pragma once

#ifndef SMALLVECTOR_TEMPL_H
#define SMALLVECTOR_TEMPL_H

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

/// \file
/// Dynamic array implementation similar to C++ std::vector<> but with inline storage.

/// Element type for the vector
#ifdef TEMPL_TOOL
ELEMENT_TYPE_DECL
#else
typedef void *ELEMENT_TYPE;
#endif

/// Dynamic array of ELEMENT_TYPE elements with support for small inline storage.
/// Example usage:
/// \code
///   struct Foo {
///     SmallVectorTempl vector;
///     ELEMENT_TYPE inlineStorage[4];
/// \endcode
typedef struct {
  /// Array of ELEMENT_TYPE elements
  ELEMENT_TYPE *data;
  /// "Inline" (not heap allocated) storage for small vectors.
  ELEMENT_TYPE *inlineStorage;
  /// Number of elements currently stored
  size_t size;
  /// Current capacity (total allocated space). It can never be less than inlineCapacity.
  size_t capacity;
  /// Number of elements inline following this struct.
  size_t inlineCapacity;
} SmallVectorTempl;

/// Initialize a vector with specified initial capacity
/// \param vector Pointer to vector to initialize (must not be NULL)
/// \param initialCapacity Initial capacity to allocate
void SmallVectorTempl_initCapacity(SmallVectorTempl *vector, size_t initialCapacity);

/// Initialize a vector with default initial capacity
/// \param vector Pointer to vector to initialize (must not be NULL)
static inline void SmallVectorTempl_init(SmallVectorTempl *vector) {
  SmallVectorTempl_initCapacity(vector, 8);
}

/// Initialize a vector with inline storage. Both inlineStorage and inlineCapacity must either
/// be provided or both be NULL.
/// \param vector Pointer to vector to initialize (must not be NULL)
/// \param initialCapacity Initial capacity to allocate. Could be 0 or larger than
///   \c inlineCapacity.
/// \param elementWidth Width of each element in bytes (must be > 0)
/// \param inlineStorage Pointer to inline storage buffer
/// \param inlineCapacity Number of elements that fit in inline storage.
void SmallVectorTempl_initInline(
    SmallVectorTempl *vector,
    size_t initialCapacity,
    ELEMENT_TYPE *inlineStorage,
    size_t inlineCapacity);

/// Initialize a vector by moving from another vector (similar to C++ move semantics).
/// The destination vector MUST already be initialized.
void SmallVectorTempl_move(SmallVectorTempl *dest, SmallVectorTempl *src);

/// Finalize a vector and free its allocated memory
/// \param vector Vector to finalize (can be NULL)
void SmallVectorTempl_done(SmallVectorTempl *vector);

/// Access element at specified index
/// \param vector Vector to access (must not be NULL)
/// \param index Index of element to access (must be valid)
/// \return Element at the specified index
static inline ELEMENT_TYPE *SmallVectorTempl_at(SmallVectorTempl *vector, size_t index) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(index < vector->size && "index out of bounds");
  return &vector->data[index];
}

/// Get the first element (front)
/// \param vector Vector to access (must not be NULL and not empty)
/// \return First element in the vector
static inline ELEMENT_TYPE *SmallVectorTempl_front(SmallVectorTempl *vector) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(vector->size > 0 && "vector cannot be empty");
  return &vector->data[0];
}

/// Get the last element (back)
/// \param vector Vector to access (must not be NULL and not empty)
/// \return Last element in the vector
static inline ELEMENT_TYPE *SmallVectorTempl_back(SmallVectorTempl *vector) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(vector->size > 0 && "vector cannot be empty");
  return &vector->data[vector->size - 1];
}

/// Internal slow-path for pushBack when growth is needed
/// \param vector Vector to modify
/// \param value Value to add
void SmallVectorTempl_pushBackSlow(SmallVectorTempl *vector, ELEMENT_TYPE value);

/// Add element to the end of the vector (fast inline path)
/// \param vector Vector to modify (must not be NULL)
/// \param value Value to add
static inline void SmallVectorTempl_pushBack(SmallVectorTempl *vector, ELEMENT_TYPE value) {
  assert(vector != NULL && "vector cannot be NULL");

  if (vector->size < vector->capacity) {
    // Fast path - we have capacity
    vector->data[vector->size] = value;
    vector->size++;
  } else {
    // Slow path - need to grow
    SmallVectorTempl_pushBackSlow(vector, value);
  }
}

/// Remove and return the last element
/// \param vector Vector to modify
/// \param value_out Pointer to store the removed element (can be NULL)
/// \return pointer to the removed element, or NULL if vector is empty
ELEMENT_TYPE *SmallVectorTempl_popBack(SmallVectorTempl *vector);

/// Reserve capacity for at least the specified number of elements
/// \param vector Vector to modify
/// \param newCapacity Minimum capacity to ensure
void SmallVectorTempl_reserve(SmallVectorTempl *vector, size_t newCapacity);

/// Resize the vector to contain exactly the specified number of elements
/// \param vector Vector to modify
/// \param newSize New size for the vector
/// \param fillValue Value to use for new elements if growing (can be NULL)
void SmallVectorTempl_resize(SmallVectorTempl *vector, size_t newSize, ELEMENT_TYPE fillValue);

/// Shrink the vector to fit its current size (release unused capacity)
void SmallVectorTempl_shrinkToFit(SmallVectorTempl *vector);

/// Remove all elements from the vector (but keep capacity)
/// \param vector Vector to clear
void SmallVectorTempl_clear(SmallVectorTempl *vector);

/// Insert element at specified position
/// \param vector Vector to modify
/// \param index Position to insert at (0 <= index <= size)
/// \param value Value to insert
void SmallVectorTempl_insert(SmallVectorTempl *vector, size_t index, ELEMENT_TYPE value);

/// Remove element at specified position
/// \param vector Vector to modify
/// \param index Position to remove from (0 <= index < size)
/// \param value_out Pointer to store removed element (can be NULL)
/// \return true if successful, false on error
bool SmallVectorTempl_erase(SmallVectorTempl *vector, size_t index, ELEMENT_TYPE *value_out);

/// Remove elements in range [first, last)
/// \param vector Vector to modify
/// \param first First index to remove (inclusive)
/// \param last Last index to remove (exclusive)
/// \return true if successful, false on error
bool SmallVectorTempl_eraseRange(SmallVectorTempl *vector, size_t first, size_t last);

#endif // SMALLVECTOR_TEMPL_H
