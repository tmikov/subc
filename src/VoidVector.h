/// Generated from vector.templ.h.
/// hash: d30d52e4e47bf5f01e9d63b93af3ac4d
/// -DELEMENT_TYPE_DECL=
/// -DVectorTempl=VoidVector
/// -DELEMENT_TYPE=void *
/// -DVECTOR_TEMPL=VOID_VECTOR

// clang-format off

#line 1 "vector.templ.h"
#pragma once

#ifndef VOID_VECTOR_H
#define VOID_VECTOR_H

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

/// \file
/// Dynamic array implementation, similar to C++ std::vector<>.

/// Element type for the vector






/// Dynamic array of void * elements
typedef struct {
  /// Array of void * elements
  void * *data;
  /// Number of elements currently stored
  size_t size;
  /// Current capacity (total allocated space)
  size_t capacity;
} VoidVector;

/// Initialize a vector with specified initial capacity
/// \param vector Pointer to vector to initialize (must not be NULL)
/// \param initialCapacity Initial capacity to allocate
void VoidVector_initCapacity(VoidVector *vector, size_t initialCapacity);

/// Initialize a vector with default initial capacity
/// \param vector Pointer to vector to initialize (must not be NULL)
static inline void VoidVector_init(VoidVector *vector) {
  VoidVector_initCapacity(vector, 8);
}

/// Initialize a vector by moving from another vector. Somewhat similar to C++ move semantics, but
/// the destination vector MUST NOT already be initialized.
void VoidVector_moveInit(VoidVector *dest, VoidVector *src);

/// Finalize a vector and free its allocated memory
/// \param vector Vector to finalize (can be NULL)
void VoidVector_done(VoidVector *vector);

/// Access element at specified index
/// \param vector Vector to access (must not be NULL)
/// \param index Index of element to access (must be valid)
/// \return Element at the specified index
static inline void * *VoidVector_at(VoidVector *vector, size_t index) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(index < vector->size && "index out of bounds");
  return &vector->data[index];
}

/// Get the first element (front)
/// \param vector Vector to access (must not be NULL and not empty)
/// \return First element in the vector
static inline void * *VoidVector_front(VoidVector *vector) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(vector->size > 0 && "vector cannot be empty");
  return &vector->data[0];
}

/// Get the last element (back)
/// \param vector Vector to access (must not be NULL and not empty)
/// \return Last element in the vector
static inline void * *VoidVector_back(VoidVector *vector) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(vector->size > 0 && "vector cannot be empty");
  return &vector->data[vector->size - 1];
}

/// Internal slow-path for pushBack when growth is needed
/// \param vector Vector to modify
/// \param value Value to add
void VoidVector_pushBackSlow(VoidVector *vector, void * value);

/// Add element to the end of the vector (fast inline path)
/// \param vector Vector to modify (must not be NULL)
/// \param value Value to add
static inline void VoidVector_pushBack(VoidVector *vector, void * value) {
  assert(vector != NULL && "vector cannot be NULL");

  if (vector->size < vector->capacity) {
    // Fast path - we have capacity
    vector->data[vector->size] = value;
    vector->size++;
  } else {
    // Slow path - need to grow
    VoidVector_pushBackSlow(vector, value);
  }
}

/// Remove and return the last element
/// \param vector Vector to modify
/// \param value_out Pointer to store the removed element (can be NULL)
/// \return pointer to the removed element, or NULL if vector is empty
void * *VoidVector_popBack(VoidVector *vector);

/// Reserve capacity for at least the specified number of elements
/// \param vector Vector to modify
/// \param newCapacity Minimum capacity to ensure
void VoidVector_reserve(VoidVector *vector, size_t newCapacity);

/// Resize the vector to contain exactly the specified number of elements
/// \param vector Vector to modify
/// \param newSize New size for the vector
/// \param fillValue Value to use for new elements if growing (can be NULL)
void VoidVector_resize(VoidVector *vector, size_t newSize, void * fillValue);

/// Shrink the vector to fit its current size (release unused capacity)
void VoidVector_shrinkToFit(VoidVector *vector);

/// Remove all elements from the vector (but keep capacity)
/// \param vector Vector to clear
void VoidVector_clear(VoidVector *vector);

/// Insert element at specified position
/// \param vector Vector to modify
/// \param index Position to insert at (0 <= index <= size)
/// \param value Value to insert
void VoidVector_insert(VoidVector *vector, size_t index, void * value);

/// Remove element at specified position
/// \param vector Vector to modify
/// \param index Position to remove from (0 <= index < size)
/// \param value_out Pointer to store removed element (can be NULL)
/// \return true if successful, false on error
bool VoidVector_erase(VoidVector *vector, size_t index, void * *value_out);

/// Remove elements in range [first, last)
/// \param vector Vector to modify
/// \param first First index to remove (inclusive)
/// \param last Last index to remove (exclusive)
/// \return true if successful, false on error
bool VoidVector_eraseRange(VoidVector *vector, size_t first, size_t last);

#endif // VOID_VECTOR_H
