#ifndef VAR_SIZE_FIFO_H
#define VAR_SIZE_FIFO_H

/// \file VarSizeFifo.h
/// FIFO queue implementation for variable-width elements with wrap-around support.
///
/// Uses power-of-2 sizing for efficient modulo operations via masking.

#include <stddef.h>

/// FIFO queue for variable-width elements.
typedef struct VarSizeFifo {
  /// Buffer containing elements.
  void *data;
  /// Width of each element in bytes.
  size_t elementWidth;
  /// Capacity of the buffer in elements (always power of 2).
  size_t capacity;
  /// Mask for fast modulo (capacity - 1).
  size_t mask;
  /// Index of the first element.
  size_t head;
  /// Number of elements in the queue.
  size_t count;
} VarSizeFifo;

/// Initialize a VarSizeFifo with specified capacity.
///
/// \param fifo the fifo to initialize
/// \param elementWidth width of each element in bytes
/// \param initialCapacity initial capacity (will be rounded up to power of 2)
void VarSizeFifo_initCapacity(VarSizeFifo *fifo, size_t elementWidth, size_t initialCapacity);

/// Free the fifo's storage.
///
/// \param fifo the fifo to finalize
void VarSizeFifo_done(VarSizeFifo *fifo);

/// Get a pointer to push a new element.
///
/// The caller must write the element data to the returned pointer.
/// The fifo grows if necessary to accommodate the new element.
///
/// \param fifo the fifo
/// \return pointer to storage for the new element
void *VarSizeFifo_push(VarSizeFifo *fifo);

/// Remove and return a pointer to the front element.
///
/// The returned pointer is only valid until the next fifo operation.
///
/// \param fifo the fifo
/// \return pointer to the popped element, or NULL if empty
void *VarSizeFifo_pop(VarSizeFifo *fifo);

/// Get a pointer to the front element without removing it.
///
/// \param fifo the fifo
/// \return pointer to the front element, or NULL if empty
void *VarSizeFifo_front(const VarSizeFifo *fifo);

/// Get a pointer to the back element without removing it.
///
/// \param fifo the fifo
/// \return pointer to the back element, or NULL if empty
void *VarSizeFifo_back(const VarSizeFifo *fifo);

/// Peek at an element relative to the front.
///
/// \param fifo the fifo
/// \param offset offset from front (0 = front element)
/// \return pointer to the element, or NULL if offset is out of bounds
void *VarSizeFifo_peekFront(const VarSizeFifo *fifo, size_t offset);

/// Peek at an element relative to the back.
///
/// \param fifo the fifo
/// \param offset offset from back (0 = back element)
/// \return pointer to the element, or NULL if offset is out of bounds
void *VarSizeFifo_peekBack(const VarSizeFifo *fifo, size_t offset);

/// Get the number of elements in the fifo.
///
/// \param fifo the fifo
/// \return number of elements
static inline size_t VarSizeFifo_size(const VarSizeFifo *fifo) {
  return fifo->count;
}

/// Remove all elements from the fifo.
///
/// \param fifo the fifo to clear
void VarSizeFifo_clear(VarSizeFifo *fifo);

/// Shrink the fifo to fit its current contents.
///
/// \param fifo the fifo
void VarSizeFifo_shrinkToFit(VarSizeFifo *fifo);

#endif