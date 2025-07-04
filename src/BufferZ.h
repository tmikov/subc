#ifndef BUFFERZ_H
#define BUFFERZ_H

/// \file bufferz.h
/// BufferZ - Zero-terminated immutable buffer abstraction.
///
/// BufferZ represents an immutable, zero-terminated buffer that takes ownership
/// of existing memory. It provides safe access to the buffer's start and end
/// pointers along with a unique identifier and optional name. The buffer does
/// not copy the data; instead, it takes ownership and relies on a custom
/// destructor to properly clean up the underlying memory when the BufferZ is
/// destroyed.
///
/// This abstraction is useful for managing string-like data with custom memory
/// management strategies while providing a uniform interface. The struct is
/// non-opaque, allowing direct field access for performance when needed.

#include <assert.h>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>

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
/// \param buffer The BufferZ being destroyed (for context/debugging)
/// \param context User-provided context data passed to the destructor
typedef void (*BufferZDestructor)(const BufferZ *buffer, void *context);

/// Standard destructor for heap-allocated buffers. Calls free() on the contents
/// of the buffer.
void BufferZ_standardMallocDestructor(const BufferZ *buffer, void *context);

/// Structure representing a zero-terminated immutable buffer.
///
/// This structure holds all the necessary data for managing a
/// zero-terminated buffer, including ownership transfer and cleanup.
struct BufferZ {
  /// Pointer to the beginning of the buffer data.
  const char *start;

  /// Pointer to the zero terminator.
  const char *end;

  /// Unique identifier for this buffer.
  BufferID id;

  /// Name of the buffer (not owned by BufferZ).
  const char *name;

  /// Custom destructor function for cleaning up the buffer data.
  BufferZDestructor customDestroy;

  /// User-provided context passed to the destructor.
  void *context;
};

/// Initialize a BufferZ taking ownership of the provided buffer.
///
/// The BufferZ takes ownership of the memory between start and end.
/// The caller must ensure that:
/// - The buffer is zero-terminated (end points to the null terminator)
/// - The memory remains valid until the custom destructor is called
/// - The custom destructor properly frees the memory (if provided)
///
/// \param buffer The BufferZ to initialize
/// \param start Pointer to the beginning of the buffer
/// \param end Pointer to the zero terminator
/// \param customDestroy Function to call when destroying the buffer (may be NULL)
/// \param context User context passed to the destructor
void BufferZ_init(
    BufferZ *buffer,
    const char *start,
    const char *end,
    BufferZDestructor customDestroy,
    void *context);

/// Initialize a BufferZ by moving from another BufferZ (similar to C++ move semantics).
void BufferZ_moveInit(BufferZ *dest, BufferZ *src);

/// Gets the start pointer of the buffer.
///
/// \param buffer The BufferZ instance
/// \return Pointer to the beginning of the buffer data
static inline const char *BufferZ_getStart(const BufferZ *buffer) {
  assert(buffer != NULL && "buffer cannot be NULL");
  return buffer->start;
}

/// Gets the end pointer of the buffer.
///
/// The end pointer points to the zero terminator, not past it.
///
/// \param buffer The BufferZ instance
/// \return Pointer to the zero terminator
static inline const char *BufferZ_getEnd(const BufferZ *buffer) {
  assert(buffer != NULL && "buffer cannot be NULL");
  return buffer->end;
}

/// Gets the unique identifier of the buffer.
///
/// \param buffer The BufferZ instance
/// \return The unique identifier assigned to this buffer
static inline BufferID BufferZ_getId(const BufferZ *buffer) {
  assert(buffer != NULL && "buffer cannot be NULL");
  return buffer->id;
}

/// Sets the unique identifier of the buffer.
///
/// \param buffer The BufferZ instance
/// \param id The unique identifier to assign to this buffer
static inline void BufferZ_setId(BufferZ *buffer, BufferID id) {
  assert(buffer != NULL && "buffer cannot be NULL");
  buffer->id = id;
}

/// Gets the name of the buffer.
///
/// The name is not owned by the buffer and may be NULL.
///
/// \param buffer The BufferZ instance
/// \return The name assigned to this buffer, or NULL if none
static inline const char *BufferZ_getName(const BufferZ *buffer) {
  assert(buffer != NULL && "buffer cannot be NULL");
  return buffer->name;
}

/// Sets the name of the buffer.
///
/// The name is not owned by the buffer. The caller must ensure the
/// string remains valid for the lifetime of the BufferZ.
///
/// \param buffer The BufferZ instance
/// \param name The name to assign to this buffer (may be NULL)
static inline void BufferZ_setName(BufferZ *buffer, const char *name) {
  assert(buffer != NULL && "buffer cannot be NULL");
  buffer->name = name;
}

/// Finalize a BufferZ instance.
///
/// Calls the custom destructor (if provided) to clean up the underlying buffer data.
/// This function does not free the BufferZ structure itself, as it may be
/// stack-allocated or embedded in another structure.
///
/// \param buffer The BufferZ instance to finalize
void BufferZ_done(BufferZ *buffer);

#endif // BUFFERZ_H
