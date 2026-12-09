#ifndef VAR_SIZE_FIFO_H
#define VAR_SIZE_FIFO_H

/// \file VarSizeFifo.h
/// FIFO queue implementation for variable-width elements with wrap-around support.
///
/// The elements live in a ring buffer whose capacity is always a power of 2, so indices wrap with
/// a mask. All functions require a non-NULL fifo pointer. Pointers to elements (returned by
/// push(), pop(), peekFront() and peekBack()) are invalidated by push() when it grows the buffer,
/// and by shrinkToFit() and done(). Removing an element (pop() or clear()) frees its slot for
/// reuse, so a pointer to a removed element, including the one pop() returns, is valid only until
/// the next push(), clear(), shrinkToFit() or done(): a push() that does not grow the buffer may
/// store the new element in that slot.
///
/// Like xmalloc(), the functions never fail: running out of memory, or a capacity whose size in
/// bytes does not fit in size_t, aborts the program.

#include <assert.h>
#include <stddef.h>

/// FIFO queue for variable-width elements. All fields are private: use the functions below.
typedef struct VarSizeFifo {
  /// Ring buffer containing the elements, NULL if nothing is allocated.
  void *data_;
  /// Width of each element in bytes.
  size_t elementWidth_;
  /// Capacity of the buffer in elements (0 or a power of 2).
  size_t capacity_;
  /// Index of the front element in the buffer.
  size_t head_;
  /// Number of elements in the queue.
  size_t size_;
} VarSizeFifo;

/// Initialize a VarSizeFifo with the specified capacity.
///
/// \param fifo the fifo to initialize (must not be NULL)
/// \param elementWidth width of each element in bytes (must be > 0)
/// \param initialCapacity initial capacity, rounded up to a power of 2. 0 allocates nothing.
void VarSizeFifo_initCapacity(VarSizeFifo *fifo, size_t elementWidth, size_t initialCapacity);

/// Initialize a VarSizeFifo with the default capacity.
///
/// \param fifo the fifo to initialize (must not be NULL)
/// \param elementWidth width of each element in bytes (must be > 0)
static inline void VarSizeFifo_init(VarSizeFifo *fifo, size_t elementWidth) {
  VarSizeFifo_initCapacity(fifo, elementWidth, 8);
}

/// Free the fifo's storage. The fifo is left empty with no storage, so calling done() again is
/// harmless and the fifo may be reused as if initialized with capacity 0.
///
/// \param fifo the fifo to finalize (must not be NULL)
void VarSizeFifo_done(VarSizeFifo *fifo);

/// Add a new element at the back and return a pointer to its storage, which the caller must then
/// initialize. The fifo grows if necessary, invalidating pointers to its elements, so the new
/// element must not be initialized from another element of the fifo.
///
/// \param fifo the fifo (must not be NULL)
/// \return pointer to storage for the new element
void *VarSizeFifo_push(VarSizeFifo *fifo);

/// Remove the front element and return a pointer to it. The element stays in the buffer, so the
/// pointer is valid only until the next push(), clear(), shrinkToFit() or done().
///
/// \param fifo the fifo (must not be NULL)
/// \return pointer to the popped element, or NULL if the fifo is empty
void *VarSizeFifo_pop(VarSizeFifo *fifo);

/// Get a pointer to an element counting from the front, without removing it.
///
/// \param fifo the fifo (must not be NULL)
/// \param offset offset from the front (0 = front element)
/// \return pointer to the element, or NULL if \p offset >= size
void *VarSizeFifo_peekFront(const VarSizeFifo *fifo, size_t offset);

/// Get a pointer to an element counting from the back, without removing it.
///
/// \param fifo the fifo (must not be NULL)
/// \param offset offset from the back (0 = back element)
/// \return pointer to the element, or NULL if \p offset >= size
void *VarSizeFifo_peekBack(const VarSizeFifo *fifo, size_t offset);

/// Get the number of elements in the fifo.
///
/// \param fifo the fifo (must not be NULL)
/// \return number of elements
static inline size_t VarSizeFifo_size(const VarSizeFifo *fifo) {
  assert(fifo && "fifo must not be NULL");
  return fifo->size_;
}

/// Remove all elements from the fifo, keeping its capacity.
///
/// \param fifo the fifo to clear (must not be NULL)
void VarSizeFifo_clear(VarSizeFifo *fifo);

/// Shrink the capacity to the smallest power of 2 that holds the current elements, or free the
/// buffer if the fifo is empty.
///
/// \param fifo the fifo (must not be NULL)
void VarSizeFifo_shrinkToFit(VarSizeFifo *fifo);

#endif // VAR_SIZE_FIFO_H
