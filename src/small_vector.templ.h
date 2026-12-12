#ifndef SMALL_VECTOR_TEMPL_H
#define SMALL_VECTOR_TEMPL_H

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

/// \file
/// Dynamic array implementation similar to C++ std::vector<> but with optional caller-provided
/// inline storage, used until the vector outgrows it.
///
/// All functions require a non-NULL vector pointer. Pointers into the vector (returned by at(),
/// front(), back() and popBack(), or taken from \c data) are invalidated by any operation that
/// may reallocate or move the storage: pushBack(), insert(), reserve(), resize(), shrinkToFit(),
/// move() and done(). Elements are passed by value, so pushing or inserting an element read from
/// the vector itself is safe.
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

/// Dynamic array of ELEMENT_TYPE elements with support for small inline storage.
/// Example usage:
/// \code
///   struct Foo {
///     SmallVectorTempl vector;
///     ELEMENT_TYPE inlineStorage[4];
///   };
///
///   struct Foo foo;
///   SmallVectorTempl_initInline(&foo.vector, foo.inlineStorage, 4);
///   ...
///   SmallVectorTempl_done(&foo.vector);
/// \endcode
typedef struct {
  /// Array of ELEMENT_TYPE elements: either \c inlineStorage or a heap block.
  ELEMENT_TYPE *data;
  /// Caller-provided inline (not heap allocated) storage, or NULL if there is none.
  ELEMENT_TYPE *inlineStorage;
  /// Number of elements currently stored
  size_t size;
  /// Current capacity (total allocated space). It can never be less than inlineCapacity.
  size_t capacity;
  /// Number of elements that fit in \c inlineStorage (0 if there is none).
  size_t inlineCapacity;
} SmallVectorTempl;

/// Initialize a vector without inline storage, with the specified initial heap capacity.
/// \param vector Pointer to vector to initialize (must not be NULL)
/// \param initialCapacity Initial capacity to allocate. 0 allocates nothing.
void SmallVectorTempl_initCapacity(SmallVectorTempl *vector, size_t initialCapacity);

/// Initialize a vector without inline storage, with default initial capacity
/// \param vector Pointer to vector to initialize (must not be NULL)
static inline void SmallVectorTempl_init(SmallVectorTempl *vector) {
  SmallVectorTempl_initCapacity(vector, 8);
}

/// Initialize a vector that uses the caller-provided \p inlineStorage until it needs more than
/// \p inlineCapacity elements. Nothing is allocated. The storage must outlive the vector; call
/// reserve() afterwards to preallocate a larger capacity.
/// \param vector Pointer to vector to initialize (must not be NULL)
/// \param inlineStorage Inline storage buffer (must not be NULL)
/// \param inlineCapacity Number of elements that fit in \p inlineStorage (must be > 0)
void SmallVectorTempl_initInline(
    SmallVectorTempl *vector,
    ELEMENT_TYPE *inlineStorage,
    size_t inlineCapacity);

/// Replace the contents of an initialized vector \p dest with those of \p src (similar to C++
/// move assignment). \p dest keeps its own inline storage: the elements are copied into it if
/// they fit, otherwise \p dest takes over the heap block of \p src (or a heap copy, if \p src
/// was using its inline storage). Without inline storage, \p dest takes over the heap block of
/// \p src even if \p src is empty, like VoidVector_move(). The old heap storage of \p dest is
/// freed, and \p src is left empty, as after done(). \param dest Initialized vector to move into
/// (must not be NULL) \param src Initialized vector to move from (must not be NULL, must not be \p
/// dest)
void SmallVectorTempl_move(SmallVectorTempl *dest, SmallVectorTempl *src);

/// Finalize a vector and free its heap memory. The vector is left empty, using its inline
/// storage (if any), so calling done() again is harmless and the vector may be reused.
/// \param vector Vector to finalize (must not be NULL)
void SmallVectorTempl_done(SmallVectorTempl *vector);

/// Access element at specified index
/// \param vector Vector to access (must not be NULL)
/// \param index Index of element to access (must be < size)
/// \return Pointer to the element at the specified index
static inline ELEMENT_TYPE *SmallVectorTempl_at(SmallVectorTempl *vector, size_t index) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(index < vector->size && "index out of bounds");
  return &vector->data[index];
}

/// Get the first element (front)
/// \param vector Vector to access (must not be NULL and not empty)
/// \return Pointer to the first element in the vector
static inline ELEMENT_TYPE *SmallVectorTempl_front(SmallVectorTempl *vector) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(vector->size > 0 && "vector cannot be empty");
  return &vector->data[0];
}

/// Get the last element (back)
/// \param vector Vector to access (must not be NULL and not empty)
/// \return Pointer to the last element in the vector
static inline ELEMENT_TYPE *SmallVectorTempl_back(SmallVectorTempl *vector) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(vector->size > 0 && "vector cannot be empty");
  return &vector->data[vector->size - 1];
}

/// Internal slow path of pushBack(), called when the vector must grow. Do not call directly.
/// \param vector Vector to modify (must not be NULL)
/// \param value Value to add
void SmallVectorTempl_pushBackSlow(SmallVectorTempl *vector, ELEMENT_TYPE value);

/// Add an element to the end of the vector. May reallocate, invalidating pointers into it.
/// \param vector Vector to modify (must not be NULL)
/// \param value Value to add
static inline void SmallVectorTempl_pushBack(SmallVectorTempl *vector, ELEMENT_TYPE value) {
  assert(vector != NULL && "vector cannot be NULL");

  if (vector->size < vector->capacity) {
    // Fast path - we have capacity
    vector->data[vector->size] = value;
    ++vector->size;
  } else {
    // Slow path - need to grow
    SmallVectorTempl_pushBackSlow(vector, value);
  }
}

/// Remove the last element and return a pointer to it. The element stays in the storage past the
/// end of the vector, so the pointer is valid only until the next operation that modifies it.
/// \param vector Vector to modify (must not be NULL, must not be empty)
/// \return pointer to the removed element
static inline ELEMENT_TYPE *SmallVectorTempl_popBack(SmallVectorTempl *vector) {
  assert(vector != NULL && "vector cannot be NULL");
  assert(vector->size != 0 && "vector cannot be empty");
  --vector->size;
  return &vector->data[vector->size];
}

/// Reserve capacity for at least the specified number of elements. May reallocate, invalidating
/// pointers into the vector.
/// \param vector Vector to modify (must not be NULL)
/// \param newCapacity Minimum capacity to ensure
void SmallVectorTempl_reserve(SmallVectorTempl *vector, size_t newCapacity);

/// Resize the vector to contain exactly the specified number of elements. May reallocate,
/// invalidating pointers into the vector.
/// \param vector Vector to modify (must not be NULL)
/// \param newSize New size for the vector
/// \param fillValue Value to assign to the new elements if growing
void SmallVectorTempl_resize(SmallVectorTempl *vector, size_t newSize, ELEMENT_TYPE fillValue);

/// Shrink the capacity to the current size, releasing unused heap memory. If the elements fit in
/// the inline storage, they are moved back into it and the heap block is freed. May reallocate,
/// invalidating pointers into the vector.
/// \param vector Vector to modify (must not be NULL)
void SmallVectorTempl_shrinkToFit(SmallVectorTempl *vector);

/// Remove all elements from the vector (but keep capacity)
/// \param vector Vector to clear (must not be NULL)
void SmallVectorTempl_clear(SmallVectorTempl *vector);

/// Insert an element at the specified position, shifting the following elements up. May
/// reallocate, invalidating pointers into the vector.
/// \param vector Vector to modify (must not be NULL)
/// \param index Position to insert at (must be <= size)
/// \param value Value to insert
void SmallVectorTempl_insert(SmallVectorTempl *vector, size_t index, ELEMENT_TYPE value);

/// Remove the element at the specified position, shifting the following elements down.
/// \param vector Vector to modify (must not be NULL)
/// \param index Position to remove from
/// \param valueOut If not NULL, receives the removed element. It may point into the vector
///   itself: the element is stored after the others have been shifted.
/// \return true if the element was removed, false if \p index >= size (nothing is changed)
bool SmallVectorTempl_erase(SmallVectorTempl *vector, size_t index, ELEMENT_TYPE *valueOut);

/// Remove the elements in the range [first, last), shifting the following elements down.
/// \param vector Vector to modify (must not be NULL)
/// \param first First index to remove (inclusive)
/// \param last Last index to remove (exclusive)
/// \return true if the range was removed (an empty range is valid), false if first > last or
///   last > size (nothing is changed)
bool SmallVectorTempl_eraseRange(SmallVectorTempl *vector, size_t first, size_t last);

#endif // SMALL_VECTOR_TEMPL_H
