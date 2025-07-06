#pragma once

#ifndef VECTOR_TEMPL_H
#define VECTOR_TEMPL_H

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

/// \file
/// Dynamic array implementation, similar to C++ std::vector<>.

/// Element type for the vector
#ifdef TEMPL_TOOL
ELEMENT_TYPE_DECL
#else
typedef void *ELEMENT_TYPE;
#endif

/// Dynamic array of ELEMENT_TYPE elements
typedef struct {
  /// Array of ELEMENT_TYPE elements
  ELEMENT_TYPE *data;
  /// Number of elements currently stored
  size_t size;
  /// Current capacity (total allocated space)
  size_t capacity;
} VectorTempl;

/// Initialize a vector with specified initial capacity
/// \param vector Pointer to vector to initialize (must not be NULL)
/// \param initialCapacity Initial capacity to allocate
void VectorTempl_initCapacity(VectorTempl *vector, size_t initialCapacity);

/// Initialize a vector with default initial capacity
/// \param vector Pointer to vector to initialize (must not be NULL)
static inline void VectorTempl_init(VectorTempl *vector) {
  VectorTempl_initCapacity(vector, 8);
}

/// Initialize a vector by moving from another vector. Somewhat similar to C++ move semantics, but
/// the destination vector MUST NOT already be initialized.
void VectorTempl_moveInit(VectorTempl *dest, VectorTempl *src);

/// Finalize a vector and free its allocated memory
/// \param vector Vector to finalize (can be NULL)
void VectorTempl_done(VectorTempl *vector);

/// Access element at specified index
/// \param vector Vector to access (must not be NULL)
/// \param index Index of element to access (must be valid)
/// \return Element at the specified index
static inline ELEMENT_TYPE *VectorTempl_at(VectorTempl *vector, size_t index) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(index < vector->size && "index out of bounds");
  return &vector->data[index];
}

/// Get the first element (front)
/// \param vector Vector to access (must not be NULL and not empty)
/// \return First element in the vector
static inline ELEMENT_TYPE *VectorTempl_front(VectorTempl *vector) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(vector->size > 0 && "vector cannot be empty");
  return &vector->data[0];
}

/// Get the last element (back)
/// \param vector Vector to access (must not be NULL and not empty)
/// \return Last element in the vector
static inline ELEMENT_TYPE *VectorTempl_back(VectorTempl *vector) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(vector->size > 0 && "vector cannot be empty");
  return &vector->data[vector->size - 1];
}

/// Internal slow-path for pushBack when growth is needed
/// \param vector Vector to modify
/// \param value Value to add
void VectorTempl_pushBackSlow(VectorTempl *vector, ELEMENT_TYPE value);

/// Add element to the end of the vector (fast inline path)
/// \param vector Vector to modify (must not be NULL)
/// \param value Value to add
static inline void VectorTempl_pushBack(VectorTempl *vector, ELEMENT_TYPE value) {
  assert(vector != NULL && "vector cannot be NULL");

  if (vector->size < vector->capacity) {
    // Fast path - we have capacity
    vector->data[vector->size] = value;
    vector->size++;
  } else {
    // Slow path - need to grow
    VectorTempl_pushBackSlow(vector, value);
  }
}

/// Remove and return the last element
/// \param vector Vector to modify
/// \param value_out Pointer to store the removed element (can be NULL)
/// \return pointer to the removed element, or NULL if vector is empty
ELEMENT_TYPE *VectorTempl_popBack(VectorTempl *vector);

/// Reserve capacity for at least the specified number of elements
/// \param vector Vector to modify
/// \param newCapacity Minimum capacity to ensure
void VectorTempl_reserve(VectorTempl *vector, size_t newCapacity);

/// Resize the vector to contain exactly the specified number of elements
/// \param vector Vector to modify
/// \param newSize New size for the vector
/// \param fillValue Value to use for new elements if growing (can be NULL)
void VectorTempl_resize(VectorTempl *vector, size_t newSize, ELEMENT_TYPE fillValue);

/// Shrink the vector to fit its current size (release unused capacity)
void VectorTempl_shrinkToFit(VectorTempl *vector);

/// Remove all elements from the vector (but keep capacity)
/// \param vector Vector to clear
void VectorTempl_clear(VectorTempl *vector);

/// Insert element at specified position
/// \param vector Vector to modify
/// \param index Position to insert at (0 <= index <= size)
/// \param value Value to insert
void VectorTempl_insert(VectorTempl *vector, size_t index, ELEMENT_TYPE value);

/// Remove element at specified position
/// \param vector Vector to modify
/// \param index Position to remove from (0 <= index < size)
/// \param value_out Pointer to store removed element (can be NULL)
/// \return true if successful, false on error
bool VectorTempl_erase(VectorTempl *vector, size_t index, ELEMENT_TYPE *value_out);

/// Remove elements in range [first, last)
/// \param vector Vector to modify
/// \param first First index to remove (inclusive)
/// \param last Last index to remove (exclusive)
/// \return true if successful, false on error
bool VectorTempl_eraseRange(VectorTempl *vector, size_t first, size_t last);

#endif // VECTOR_TEMPL_H
