#ifndef VAR_SIZE_VECTOR_H
#define VAR_SIZE_VECTOR_H

#include "CompilerSupport.h"

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

/// \file VarSizeVector.h
/// Dynamic array implementation for elements of variable width specified at construction time,
/// with optional caller-provided inline storage, used until the vector outgrows it.
///
/// All functions require a non-NULL vector pointer. Pointers into the vector (returned by at(),
/// atEnd(), front(), back(), begin(), end(), pushBack() and popBack(), or taken from \c data) are
/// invalidated by any operation that may reallocate or move the storage: pushBack(), insert(),
/// reserve(), resize(), shrinkToFit(), move() and done(). insert() and resize() accept an element
/// pointing into the vector itself; pushBack() returns uninitialized storage, so copying an
/// element of the vector into it is NOT safe (the source may move when the vector grows): use
/// insert() at index \c size instead.
///
/// Like xmalloc(), the functions never fail: running out of memory, or a capacity whose size in
/// bytes does not fit in size_t, aborts the program.

/// Dynamic array of variable-width elements
typedef struct {
  /// Array of raw bytes containing elements: either \c inlineStorage or a heap block. NULL when
  /// there is no inline storage and nothing has been allocated.
  void *data;
  /// Pointer to caller-provided inline storage (NULL if no inline storage)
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

/// Initialize a vector without inline storage, with the specified initial heap capacity.
/// \param vector Pointer to vector to initialize (must not be NULL)
/// \param elementWidth Width of each element in bytes (must be > 0)
/// \param initialCapacity Initial capacity to allocate. 0 allocates nothing.
void VarSizeVector_initCapacity(VarSizeVector *vector, size_t elementWidth, size_t initialCapacity);

/// Initialize a vector without inline storage, with default initial capacity
/// \param vector Pointer to vector to initialize (must not be NULL)
/// \param elementWidth Width of each element in bytes (must be > 0)
static inline void VarSizeVector_init(VarSizeVector *vector, size_t elementWidth) {
  VarSizeVector_initCapacity(vector, elementWidth, 8);
}

/// Initialize a vector that uses the caller-provided \p inlineStorage until it needs more than
/// \p inlineCapacity elements. Nothing is allocated. The storage must outlive the vector; call
/// reserve() afterwards to preallocate a larger capacity.
/// \param vector Pointer to vector to initialize (must not be NULL)
/// \param elementWidth Width of each element in bytes (must be > 0)
/// \param inlineStorage Inline storage buffer of \p inlineCapacity elements, suitably aligned for
///   the element type (e.g. an array of it). NULL if and only if \p inlineCapacity is 0, which is
///   equivalent to initCapacity(vector, elementWidth, 0).
/// \param inlineCapacity Number of elements that fit in \p inlineStorage
void VarSizeVector_initInline(
    VarSizeVector *vector,
    size_t elementWidth,
    void *inlineStorage,
    size_t inlineCapacity);

/// Finalize a vector and free its heap memory. The vector is left empty, using its inline
/// storage (if any), so calling done() again is harmless and the vector may be reused.
/// \param vector Vector to finalize (must not be NULL)
void VarSizeVector_done(VarSizeVector *vector);

/// Access element at specified index
/// \param vector Vector to access (must not be NULL)
/// \param index Index of element to access (must be < size)
/// \return Pointer to element at the specified index
static inline void *VarSizeVector_at(VarSizeVector *vector, size_t index) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(index < vector->size && "index out of bounds");
  return (char *)vector->data + (index * vector->elementWidth);
}

/// Return a pointer to the specified element to use as an "end" pointer. Unlike at(), \p index
/// may be equal to size.
/// \param vector Vector to access (must not be NULL)
/// \param index Index of the element (must be <= size)
/// \return Pointer to the element at the specified index, or one past the last element. May be
///   NULL if the vector has no storage (then \p index is 0).
static inline void *VarSizeVector_atEnd(VarSizeVector *vector, size_t index) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(index <= vector->size && "index out of bounds");
  // Avoid NULL + 0, which is undefined behaviour, when the vector has no storage.
  return index ? (char *)vector->data + (index * vector->elementWidth) : vector->data;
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

/// Get the begin iterator (pointer to the first element). The vector may be empty.
/// \param vector Vector to access (must not be NULL)
/// \return Pointer to the first element. May be NULL if the vector has no storage.
static inline void *VarSizeVector_begin(VarSizeVector *vector) {
  assert(vector != NULL && "vector cannot be NULL");
  return vector->data;
}

/// Get the end iterator (pointer one past the last element). The vector may be empty.
/// \param vector Vector to access (must not be NULL)
/// \return Pointer one past the last element. May be NULL if the vector has no storage.
static inline void *VarSizeVector_end(VarSizeVector *vector) {
  assert(vector != NULL && "vector cannot be NULL");
  return VarSizeVector_atEnd(vector, vector->size);
}

/// Internal slow path of pushBack(), called when the vector must grow. Do not call directly.
/// \param vector Vector to modify (must not be NULL)
/// \return Pointer to the new, uninitialized element
void *VarSizeVector_pushBackSlow(VarSizeVector *vector);

/// Extend the vector by one element and return a pointer to the new element, which the caller
/// must then initialize. May reallocate, invalidating pointers into the vector, so the new
/// element must not be initialized through a pointer into the vector: in
/// <tt>*(T *)pushBack(v) = *src</tt>, where \c src points into \c v (or is computed by at() on
/// the right-hand side, which may be evaluated first), the read can hit freed memory. Use
/// insert() at index \c size to append a copy of an element of the vector.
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

/// Pop the last element from the vector, which must not be empty. Unlike the popBack() of
/// VoidVector and SmallVector, which return NULL for an empty vector, popping an empty
/// VarSizeVector is a precondition violation: it asserts, and in release builds the result is
/// undefined.
/// \param vector Vector to modify (must not be NULL, must not be empty)
/// \return a pointer to the popped element. It stays in the storage past the end of the vector,
///   so the pointer is valid only until the next operation that modifies the vector.
static inline void *VarSizeVector_popBack(VarSizeVector *vector) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(vector->size != 0 && "vector cannot be empty");
  --vector->size;
  return (char *)vector->data + (vector->size * vector->elementWidth);
}

/// Reserve capacity for at least the specified number of elements. May reallocate, invalidating
/// pointers into the vector.
/// \param vector Vector to modify (must not be NULL)
/// \param newCapacity Minimum capacity to ensure
void VarSizeVector_reserve(VarSizeVector *vector, size_t newCapacity);

/// Resize the vector to contain exactly the specified number of elements. May reallocate,
/// invalidating pointers into the vector.
/// \param vector Vector to modify (must not be NULL)
/// \param newSize New size for the vector
/// \param fillElement Element copied into each new element if growing. May point into the vector
///   itself. If NULL, new elements are zero-filled.
void VarSizeVector_resize(VarSizeVector *vector, size_t newSize, const void *fillElement);

/// Remove all elements from the vector (but keep capacity)
/// \param vector Vector to clear (must not be NULL)
void VarSizeVector_clear(VarSizeVector *vector);

/// Insert a copy of an element at the specified position, shifting the following elements up.
/// May reallocate, invalidating pointers into the vector. Inserting at index \c size appends.
/// \param vector Vector to modify (must not be NULL)
/// \param index Position to insert at (must be <= size)
/// \param element Pointer to the element to copy (must not be NULL). May point to an element of
///   the vector itself.
void VarSizeVector_insert(VarSizeVector *vector, size_t index, const void *element);

/// Remove the element at the specified position, shifting the following elements down.
/// \param vector Vector to modify (must not be NULL)
/// \param index Position to remove from
/// \param elementOut If not NULL, receives a copy of the removed element (\c elementWidth bytes).
///   It must not overlap the vector's storage (asserted).
/// \return true if the element was removed, false if \p index >= size (nothing is changed)
bool VarSizeVector_erase(VarSizeVector *vector, size_t index, void *elementOut);

/// Remove the elements in the range [first, last), shifting the following elements down.
/// \param vector Vector to modify (must not be NULL)
/// \param first First index to remove (inclusive)
/// \param last Last index to remove (exclusive)
/// \return true if the range was removed (an empty range is valid), false if first > last or
///   last > size (nothing is changed)
bool VarSizeVector_eraseRange(VarSizeVector *vector, size_t first, size_t last);

/// Shrink the capacity to the current size, releasing unused heap memory. If the elements fit in
/// the inline storage, they are moved back into it and the heap block is freed. May reallocate,
/// invalidating pointers into the vector.
/// \param vector Vector to shrink (must not be NULL)
void VarSizeVector_shrinkToFit(VarSizeVector *vector);

/// Replace the contents of an initialized vector \p dest with those of \p src (similar to C++
/// move assignment). \p dest keeps its own inline storage: the elements are copied into it if
/// they fit, otherwise \p dest takes over the heap block of \p src (or a heap copy, if \p src
/// was using its inline storage). The old heap storage of \p dest is freed, and \p src is left
/// empty, as after done().
/// \param dest Initialized vector to move into (must not be NULL). Its elementWidth must match
///   that of \p src.
/// \param src Initialized vector to move from (must not be NULL, must not be \p dest)
void VarSizeVector_move(VarSizeVector *dest, VarSizeVector *src);

/// Check whether the vector is not using heap storage.
/// \param vector Vector to check (must not be NULL)
/// \return true if the vector uses its inline storage, or has neither inline storage nor a heap
///   block (\c data is NULL); false if it uses heap storage
static inline bool VarSizeVector_isInlineStorage(const VarSizeVector *vector) {
  assert(vector != NULL && "vector cannot be NULL");
  return vector->data == vector->inlineStorage;
}

#endif // VAR_SIZE_VECTOR_H
