#ifndef VAR_SIZE_VECTOR_H
#define VAR_SIZE_VECTOR_H

#include "CompilerSupport.h"

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

/// \file
/// Dynamic array implementation for elements of variable width specified at construction time.

/// Dynamic array of variable-width elements
typedef struct {
  /// Array of raw bytes containing elements
  void *data;
  /// Pointer to inline storage (NULL if no inline storage)
  void *inlineStorage;
  /// Width of each element in bytes
  size_t elementWidth;
  /// Number of elements currently stored
  size_t size;
  /// Current capacity (total allocated space in elements)
  size_t capacity;
  /// Capacity of inline storage in elements (0 if no inline storage)
  size_t inlineCapacity;
} VarSizeVector;

/// Initialize a vector with specified initial capacity
/// \param vector Pointer to vector to initialize (must not be NULL)
/// \param elementWidth Width of each element in bytes (must be > 0)
/// \param initialCapacity Initial capacity to allocate
void VarSizeVector_initCapacity(VarSizeVector *vector, size_t elementWidth, size_t initialCapacity);

/// Initialize a vector with default initial capacity
/// \param vector Pointer to vector to initialize (must not be NULL)
/// \param elementWidth Width of each element in bytes (must be > 0)
static inline void VarSizeVector_init(VarSizeVector *vector, size_t elementWidth) {
  VarSizeVector_initCapacity(vector, elementWidth, 8);
}

/// Initialize a vector with inline storage. Both inlineStorage and inlineCapacity must either
/// be provided or both be NULL.
/// \param vector Pointer to vector to initialize (must not be NULL)
/// \param initialCapacity Initial capacity to allocate. Could be 0 or larger than
///   \c inlineCapacity.
/// \param elementWidth Width of each element in bytes (must be > 0)
/// \param inlineStorage Pointer to inline storage buffer
/// \param inlineCapacity Number of elements that fit in inline storage.
void VarSizeVector_initInline(
    VarSizeVector *vector,
    size_t elementWidth,
    size_t initialCapacity,
    void *inlineStorage,
    size_t inlineCapacity);

/// Finalize a vector and free its allocated memory
/// \param vector Vector to finalize (can be NULL)
void VarSizeVector_done(VarSizeVector *vector);

/// Access element at specified index
/// \param vector Vector to access (must not be NULL)
/// \param index Index of element to access (must be valid)
/// \return Pointer to element at the specified index
static inline void *VarSizeVector_at(VarSizeVector *vector, size_t index) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(index < vector->size && "index out of bounds");
  return (char *)vector->data + (index * vector->elementWidth);
}

/// Return a pointer to the specified element to use as an "end" pointer.
/// \param vector Vector to access (must not be NULL)
/// \param index Index of element to access  - must be <= size.
/// \return Pointer to element at the specified index
static inline void *VarSizeVector_atEnd(VarSizeVector *vector, size_t index) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(index <= vector->size && "index out of bounds");
  return (char *)vector->data + (index * vector->elementWidth);
}

/// Get the first element (front)
/// \param vector Vector to access (must not be NULL and not empty)
/// \return Pointer to first element in the vector
static inline void *VarSizeVector_front(VarSizeVector *vector) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(vector->size > 0 && "vector cannot be empty");
  return vector->data;
}

/// Get the last element (back)
/// \param vector Vector to access (must not be NULL and not empty)
/// \return Pointer to last element in the vector
static inline void *VarSizeVector_back(VarSizeVector *vector) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(vector->size > 0 && "vector cannot be empty");
  return (char *)vector->data + ((vector->size - 1) * vector->elementWidth);
}

/// Get the begin iterator (pointer to first element)
/// \param vector Vector to access (must not be NULL and not empty)
static inline void *VarSizeVector_begin(VarSizeVector *vector) {
  assert(vector != NULL && "vector cannot be NULL");
  return vector->data;
}

/// Get the end iterator.
/// \param vector Vector to access (must not be NULL and not empty)
static inline void *VarSizeVector_end(VarSizeVector *vector) {
  assert(vector != NULL && "vector cannot be NULL");
  return (char *)vector->data + (vector->size * vector->elementWidth);
}

/// Internal slow-path for pushBack when growth is needed
/// Extend the vector by one element and return a pointer to the new element.
/// The new element must then be initialized by the caller.
/// \param vector Vector to modify (must not be NULL)
/// \return Pointer to the new element
void *VarSizeVector_pushBackSlow(VarSizeVector *vector);

/// Extend the vector by one element and return a pointer to the new element.
/// The new element must then be initialized by the caller.
/// \param vector Vector to modify (must not be NULL)
/// \return Pointer to the new element
static inline void *VarSizeVector_pushBack(VarSizeVector *vector) {
  assert(vector != NULL && "vector cannot be NULL");

  if (LIKELY(vector->size < vector->capacity)) {
    // Fast path - we have capacity
    return (char *)vector->data + (vector->size++ * vector->elementWidth);
  } else {
    // Slow path - need to grow
    return VarSizeVector_pushBackSlow(vector);
  }
}

/// Pop the last element from the vector, which must not be empty.
/// \param vector Vector to modify (must not be NULL)
/// \return a pointer to the popped element (still in the vector)
static inline void *VarSizeVector_popBack(VarSizeVector *vector) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(vector->size != 0 && "vector cannot be empty");
  --vector->size;
  return (char *)vector->data + (vector->size * vector->elementWidth);
}

/// Reserve capacity for at least the specified number of elements
/// \param vector Vector to modify (must not be NULL)
/// \param newCapacity Minimum capacity to ensure
void VarSizeVector_reserve(VarSizeVector *vector, size_t newCapacity);

/// Resize the vector to contain exactly the specified number of elements
/// \param vector Vector to modify (must not be NULL)
/// \param newSize New size for the vector
/// \param fillElement Pointer to element to use for new elements if growing (can be NULL)
void VarSizeVector_resize(VarSizeVector *vector, size_t newSize, const void *fillElement);

/// Remove all elements from the vector (but keep capacity)
/// \param vector Vector to clear (must not be NULL)
void VarSizeVector_clear(VarSizeVector *vector);

/// Insert element at specified position
/// \param vector Vector to modify (must not be NULL)
/// \param index Position to insert at (0 <= index <= size)
/// \param element Pointer to element to insert (must not be NULL)
void VarSizeVector_insert(VarSizeVector *vector, size_t index, const void *element);

/// Remove element at specified position
/// \param vector Vector to modify (must not be NULL)
/// \param index Position to remove from (0 <= index < size)
/// \param element_out Pointer to store removed element (can be NULL)
/// \return true if successful, false on error
bool VarSizeVector_erase(VarSizeVector *vector, size_t index, void *element_out);

/// Remove elements in range [first, last)
/// \param vector Vector to modify (must not be NULL)
/// \param first First index to remove (inclusive)
/// \param last Last index to remove (exclusive)
/// \return true if successful, false on error
bool VarSizeVector_eraseRange(VarSizeVector *vector, size_t first, size_t last);

/// Shrink vector capacity to fit its current size
/// If the vector has inline storage and size <= inlineCapacity, moves data back to inline storage
/// \param vector Vector to shrink (must not be NULL)
void VarSizeVector_shrinkToFit(VarSizeVector *vector);

/// Move-initialize dst from src, leaving src in valid empty state
/// \param dest Destination vector to initialize (must be already initialized).
///   its elementWidth must match src's elementWidth.
/// \param src Source vector to move from
void VarSizeVector_move(VarSizeVector *dest, VarSizeVector *src);

/// Check if vector is currently using inline storage
/// \param vector Vector to check (must not be NULL)
/// \return true if using inline storage, false if using heap storage
static inline bool VarSizeVector_isInlineStorage(const VarSizeVector *vector) {
  assert(vector != NULL && "vector cannot be NULL");
  // Note that this returns true for NULL inline storage, which is technically correct.
  // An empty array is in inline storage by definition.
  return vector->data == vector->inlineStorage;
}

#endif // VAR_SIZE_VECTOR_H
