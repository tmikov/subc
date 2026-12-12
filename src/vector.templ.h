#ifndef VECTOR_TEMPL_H
#define VECTOR_TEMPL_H

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

/// \file
/// Dynamic array implementation, similar to C++ std::vector<>.
///
/// All functions require a non-NULL vector pointer. Pointers into the vector (returned by at(),
/// front(), back() and popBack(), or taken from \c data) are invalidated by any operation that
/// may reallocate the storage: pushBack(), insert(), reserve(), resize(), shrinkToFit(), move()
/// and done(). Elements are passed by value, so pushing or inserting an element read from the
/// vector itself is safe.
///
/// Like xmalloc(), the functions never fail: running out of memory, or a capacity whose size in
/// bytes does not fit in size_t, aborts the program.

// ELEMENT_TYPE_DECL expands to whatever the element type needs (e.g. an #include), or nothing.
#ifdef TEMPL_TOOL
ELEMENT_TYPE_DECL
#else
/// Placeholder element type, used only when the template itself is compiled.
typedef void *ELEMENT_TYPE;
#endif

/// Dynamic array of ELEMENT_TYPE elements
typedef struct {
  /// Array of ELEMENT_TYPE elements. NULL exactly when the capacity is 0.
  ELEMENT_TYPE *data;
  /// Number of elements currently stored
  size_t size;
  /// Current capacity (total allocated space)
  size_t capacity;
} VectorTempl;

/// Initialize a vector with specified initial capacity
/// \param vector Pointer to vector to initialize (must not be NULL)
/// \param initialCapacity Initial capacity to allocate. 0 allocates nothing.
void VectorTempl_initCapacity(VectorTempl *vector, size_t initialCapacity);

/// Initialize a vector with default initial capacity
/// \param vector Pointer to vector to initialize (must not be NULL)
static inline void VectorTempl_init(VectorTempl *vector) {
  VectorTempl_initCapacity(vector, 8);
}

/// Initialize \p dest by taking over the storage of \p src, leaving \p src empty with no storage.
/// \p dest must NOT already be initialized (its contents are overwritten without being freed);
/// use VectorTempl_move() for an initialized destination.
/// \param dest Uninitialized vector to initialize (must not be NULL)
/// \param src Initialized vector to move from (must not be NULL, must not be \p dest)
void VectorTempl_moveInit(VectorTempl *dest, VectorTempl *src);

/// Replace the contents of an initialized vector \p dest with those of \p src (similar to C++
/// move assignment). The old storage of \p dest is freed, and \p src is left empty with no
/// storage.
/// \param dest Initialized vector to move into (must not be NULL)
/// \param src Initialized vector to move from (must not be NULL, must not be \p dest)
void VectorTempl_move(VectorTempl *dest, VectorTempl *src);

/// Finalize a vector and free its allocated memory. The vector is left empty with no storage,
/// so calling done() again is harmless, and the vector may be reused as if initialized with
/// capacity 0.
/// \param vector Vector to finalize (must not be NULL)
void VectorTempl_done(VectorTempl *vector);

/// Access element at specified index
/// \param vector Vector to access (must not be NULL)
/// \param index Index of element to access (must be < size)
/// \return Pointer to the element at the specified index
static inline ELEMENT_TYPE *VectorTempl_at(VectorTempl *vector, size_t index) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(index < vector->size && "index out of bounds");
  return &vector->data[index];
}

/// Get the first element (front)
/// \param vector Vector to access (must not be NULL and not empty)
/// \return Pointer to the first element in the vector
static inline ELEMENT_TYPE *VectorTempl_front(VectorTempl *vector) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(vector->size > 0 && "vector cannot be empty");
  return &vector->data[0];
}

/// Get the last element (back)
/// \param vector Vector to access (must not be NULL and not empty)
/// \return Pointer to the last element in the vector
static inline ELEMENT_TYPE *VectorTempl_back(VectorTempl *vector) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(vector->size > 0 && "vector cannot be empty");
  return &vector->data[vector->size - 1];
}

/// Internal slow path of pushBack(), called when the vector must grow. Do not call directly.
/// \param vector Vector to modify (must not be NULL)
/// \param value Value to add
void VectorTempl_pushBackSlow(VectorTempl *vector, ELEMENT_TYPE value);

/// Add an element to the end of the vector. May reallocate, invalidating pointers into it.
/// \param vector Vector to modify (must not be NULL)
/// \param value Value to add
static inline void VectorTempl_pushBack(VectorTempl *vector, ELEMENT_TYPE value) {
  assert(vector != NULL && "vector cannot be NULL");

  if (vector->size < vector->capacity) {
    // Fast path - we have capacity
    vector->data[vector->size] = value;
    ++vector->size;
  } else {
    // Slow path - need to grow
    VectorTempl_pushBackSlow(vector, value);
  }
}

/// Remove the last element and return a pointer to it. The element stays in the storage past the
/// end of the vector, so the pointer is valid only until the next operation that modifies it.
/// \param vector Vector to modify (must not be NULL, must not be empty)
/// \return pointer to the removed element
static inline ELEMENT_TYPE *VectorTempl_popBack(VectorTempl *vector) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(vector->size != 0 && "vector cannot be empty");
  --vector->size;
  return &vector->data[vector->size];
}

/// Reserve capacity for at least the specified number of elements. May reallocate, invalidating
/// pointers into the vector.
/// \param vector Vector to modify (must not be NULL)
/// \param newCapacity Minimum capacity to ensure
void VectorTempl_reserve(VectorTempl *vector, size_t newCapacity);

/// Resize the vector to contain exactly the specified number of elements. May reallocate,
/// invalidating pointers into the vector.
/// \param vector Vector to modify (must not be NULL)
/// \param newSize New size for the vector
/// \param fillValue Value to assign to the new elements if growing
void VectorTempl_resize(VectorTempl *vector, size_t newSize, ELEMENT_TYPE fillValue);

/// Shrink the capacity to the current size, releasing unused memory. May reallocate, invalidating
/// pointers into the vector. An empty vector is left with no storage (\c data is NULL and the
/// capacity is 0).
/// \param vector Vector to modify (must not be NULL)
void VectorTempl_shrinkToFit(VectorTempl *vector);

/// Remove all elements from the vector (but keep capacity)
/// \param vector Vector to clear (must not be NULL)
void VectorTempl_clear(VectorTempl *vector);

/// Insert an element at the specified position, shifting the following elements up. May
/// reallocate, invalidating pointers into the vector.
/// \param vector Vector to modify (must not be NULL)
/// \param index Position to insert at (must be <= size)
/// \param value Value to insert
void VectorTempl_insert(VectorTempl *vector, size_t index, ELEMENT_TYPE value);

/// Remove the element at the specified position, shifting the following elements down.
/// \param vector Vector to modify (must not be NULL)
/// \param index Position to remove from
/// \param valueOut If not NULL, receives the removed element. It may point into the vector
///   itself: the element is stored after the others have been shifted.
/// \return true if the element was removed, false if \p index >= size (nothing is changed)
bool VectorTempl_erase(VectorTempl *vector, size_t index, ELEMENT_TYPE *valueOut);

/// Remove the elements in the range [first, last), shifting the following elements down.
/// \param vector Vector to modify (must not be NULL)
/// \param first First index to remove (inclusive)
/// \param last Last index to remove (exclusive)
/// \return true if the range was removed (an empty range is valid), false if first > last or
///   last > size (nothing is changed)
bool VectorTempl_eraseRange(VectorTempl *vector, size_t first, size_t last);

#endif // VECTOR_TEMPL_H
