#ifndef VOID_VECTOR_H
#define VOID_VECTOR_H

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

/// \file
/// Dynamic array implementation for void* elements, similar to C++ std::vector<void*>.

/// Element type for the vector
typedef void *ELEMENT_TYPE;

/// Initial capacity for new vectors
#define VOID_VECTOR_INITIAL_CAPACITY 8

/// Dynamic array of ELEMENT_TYPE elements
typedef struct {
  /// Array of ELEMENT_TYPE elements
  ELEMENT_TYPE *data;
  /// Number of elements currently stored
  size_t size;
  /// Current capacity (total allocated space)
  size_t capacity;
} VoidVector;

/// Create a new vector with initial capacity
/// \return Pointer to new vector
VoidVector *voidVector_create(void);

/// Create a new vector with specified initial capacity
/// \param initialCapacity Initial capacity to allocate
/// \return Pointer to new vector
VoidVector *voidVector_createWithCapacity(size_t initialCapacity);

/// Destroy a vector and free all memory
/// \param vector Vector to destroy (can be NULL)
void voidVector_destroy(VoidVector *vector);

/// Access element at specified index
/// \param vector Vector to access (must not be NULL)
/// \param index Index of element to access (must be valid)
/// \return Element at the specified index
static inline ELEMENT_TYPE *voidVector_at(VoidVector *vector, size_t index) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(index < vector->size && "index out of bounds");
  return &vector->data[index];
}

/// Get the first element (front)
/// \param vector Vector to access (must not be NULL and not empty)
/// \return First element in the vector
static inline ELEMENT_TYPE *voidVector_front(VoidVector *vector) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(vector->size > 0 && "vector cannot be empty");
  return &vector->data[0];
}

/// Get the last element (back)
/// \param vector Vector to access (must not be NULL and not empty)
/// \return Last element in the vector
static inline ELEMENT_TYPE *voidVector_back(VoidVector *vector) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(vector->size > 0 && "vector cannot be empty");
  return &vector->data[vector->size - 1];
}

/// Internal slow-path for pushBack when growth is needed
/// \param vector Vector to modify
/// \param value Value to add
void voidVector_pushBackSlow(VoidVector *vector, ELEMENT_TYPE value);

/// Add element to the end of the vector (fast inline path)
/// \param vector Vector to modify (must not be NULL)
/// \param value Value to add
static inline void voidVector_pushBack(VoidVector *vector, ELEMENT_TYPE value) {
  assert(vector != NULL && "vector cannot be NULL");

  if (vector->size < vector->capacity) {
    // Fast path - we have capacity
    vector->data[vector->size] = value;
    vector->size++;
  } else {
    // Slow path - need to grow
    voidVector_pushBackSlow(vector, value);
  }
}

/// Remove and return the last element
/// \param vector Vector to modify
/// \param value_out Pointer to store the removed element (can be NULL)
/// \return pointer to the removed element, or NULL if vector is empty
ELEMENT_TYPE *voidVector_popBack(VoidVector *vector);

/// Reserve capacity for at least the specified number of elements
/// \param vector Vector to modify
/// \param newCapacity Minimum capacity to ensure
void voidVector_reserve(VoidVector *vector, size_t newCapacity);

/// Resize the vector to contain exactly the specified number of elements
/// \param vector Vector to modify
/// \param newSize New size for the vector
/// \param fillValue Value to use for new elements if growing (can be NULL)
void voidVector_resize(VoidVector *vector, size_t newSize, ELEMENT_TYPE fillValue);

/// Remove all elements from the vector (but keep capacity)
/// \param vector Vector to clear
void voidVector_clear(VoidVector *vector);

/// Insert element at specified position
/// \param vector Vector to modify
/// \param index Position to insert at (0 <= index <= size)
/// \param value Value to insert
void voidVector_insert(VoidVector *vector, size_t index, ELEMENT_TYPE value);

/// Remove element at specified position
/// \param vector Vector to modify
/// \param index Position to remove from (0 <= index < size)
/// \param value_out Pointer to store removed element (can be NULL)
/// \return true if successful, false on error
bool voidVector_erase(VoidVector *vector, size_t index, ELEMENT_TYPE *value_out);

/// Remove elements in range [first, last)
/// \param vector Vector to modify
/// \param first First index to remove (inclusive)
/// \param last Last index to remove (exclusive)
/// \return true if successful, false on error
bool voidVector_eraseRange(VoidVector *vector, size_t first, size_t last);

#endif // VOID_VECTOR_H
