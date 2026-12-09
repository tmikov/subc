#ifndef BUFFERZ_H
#define BUFFERZ_H

/// \file BufferZ.h
/// BufferZ - Zero-terminated immutable buffer abstraction.
///
/// BufferZ describes an immutable, zero-terminated range of characters. It
/// never copies the data and works in one of two modes, chosen at
/// initialization:
/// - Owning: a destructor is supplied, and BufferZ_done() calls it to release
///   the memory (for example BufferZ_standardMallocDestructor() for memory
///   from the malloc family).
/// - View: the destructor is NULL, and the BufferZ merely refers to memory
///   owned by someone else, which must outlive it.
///
/// A BufferZ also carries an identifier, which SourceMgr assigns.
///
/// The struct is non-opaque, allowing direct field access for performance
/// when needed.

#include <assert.h>
#include <limits.h>
#include <stddef.h>

// Forward declaration for use in struct
typedef struct BufferZ BufferZ;

/// Buffer identifier type.
typedef unsigned int BufferID;

/// Invalid buffer ID constant.
#define INVALID_BUFFER_ID UINT_MAX

/// Custom destructor function pointer type.
///
/// This function is called when a BufferZ is destroyed, allowing custom
/// cleanup of the underlying buffer memory.
///
/// \param buffer The BufferZ being destroyed; its fields are still intact
/// \param context User-provided context data passed to the destructor
typedef void (*BufferZDestructor)(const BufferZ *buffer, void *context);

/// Standard destructor for heap-allocated buffers. Calls free() on the start
/// pointer of the buffer.
///
/// \param buffer The BufferZ being destroyed, must not be NULL; its start was
///   allocated with the malloc family (including xmalloc)
/// \param context Unused
void BufferZ_standardMallocDestructor(const BufferZ *buffer, void *context);

/// Structure representing a zero-terminated immutable buffer.
///
/// A finalized or moved-from BufferZ is empty: start and end are NULL, the id
/// is INVALID_BUFFER_ID and there is no destructor.
struct BufferZ {
  /// Pointer to the beginning of the buffer data.
  const char *start;

  /// Pointer to the zero terminator.
  const char *end;

  /// Identifier of this buffer, INVALID_BUFFER_ID until one is assigned.
  BufferID id;

  /// Custom destructor function for cleaning up the buffer data, or NULL if
  /// the buffer is a non-owning view.
  BufferZDestructor customDestroy;

  /// User-provided context passed to the destructor.
  void *context;
};

/// Initialize a BufferZ referring to the provided zero-terminated memory.
///
/// If \p customDestroy is not NULL, the BufferZ takes ownership of the memory
/// and BufferZ_done() calls the destructor. If it is NULL, the BufferZ is a
/// view and the caller keeps ownership. The id is set to INVALID_BUFFER_ID.
///
/// The caller must ensure that:
/// - The buffer is zero-terminated (end points to the null terminator)
/// - For an owning BufferZ, the memory remains valid until the destructor
///   runs; for a view, for as long as the BufferZ (or one moved from it) is
///   used
/// - The custom destructor, if provided, properly frees the memory
///
/// \param buffer The BufferZ to initialize, must not be NULL
/// \param start Pointer to the beginning of the buffer, must not be NULL
/// \param end Pointer to the zero terminator, must not be NULL and must not be
///   before \p start
/// \param customDestroy Function to call when destroying the buffer, or NULL
///   for a non-owning view
/// \param context User context passed to the destructor
void BufferZ_init(
    BufferZ *buffer,
    const char *start,
    const char *end,
    BufferZDestructor customDestroy,
    void *context);

/// Initialize a BufferZ by moving from another BufferZ (similar to C++ move
/// semantics).
///
/// \p dest receives all of \p src's fields, including the id and the
/// ownership of the data. \p src is left empty (see BufferZ), so calling
/// BufferZ_done() on it is harmless. Pointers into the data stay valid.
///
/// \param dest The BufferZ to initialize, must not be NULL. Any previous
///   contents are overwritten without being finalized.
/// \param src The BufferZ to move from, must not be NULL and must not be
///   \p dest
void BufferZ_moveInit(BufferZ *dest, BufferZ *src);

/// Gets the start pointer of the buffer.
///
/// \param buffer The BufferZ instance, must not be NULL
/// \return Pointer to the beginning of the buffer data
static inline const char *BufferZ_getStart(const BufferZ *buffer) {
  assert(buffer != NULL && "buffer cannot be NULL");
  return buffer->start;
}

/// Gets the end pointer of the buffer.
///
/// The end pointer points to the zero terminator, not past it.
///
/// \param buffer The BufferZ instance, must not be NULL
/// \return Pointer to the zero terminator
static inline const char *BufferZ_getEnd(const BufferZ *buffer) {
  assert(buffer != NULL && "buffer cannot be NULL");
  return buffer->end;
}

/// Gets the identifier of the buffer.
///
/// \param buffer The BufferZ instance, must not be NULL
/// \return The identifier assigned to this buffer, or INVALID_BUFFER_ID
static inline BufferID BufferZ_getId(const BufferZ *buffer) {
  assert(buffer != NULL && "buffer cannot be NULL");
  return buffer->id;
}

/// Sets the identifier of the buffer.
///
/// \param buffer The BufferZ instance, must not be NULL
/// \param id The identifier to assign to this buffer
static inline void BufferZ_setId(BufferZ *buffer, BufferID id) {
  assert(buffer != NULL && "buffer cannot be NULL");
  buffer->id = id;
}

/// Finalize a BufferZ instance.
///
/// Calls the custom destructor (if provided) to clean up the underlying buffer
/// data, then leaves the BufferZ empty (see BufferZ), so calling
/// BufferZ_done() again is harmless. This function does not free the BufferZ
/// structure itself, as it may be stack-allocated or embedded in another
/// structure.
///
/// \param buffer The BufferZ instance to finalize, must not be NULL
void BufferZ_done(BufferZ *buffer);

#endif // BUFFERZ_H
