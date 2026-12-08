#ifndef XMALLOC_H
#define XMALLOC_H

/// \file xmalloc.h
/// Fail-fast memory allocation wrappers.
///
/// This module provides wrapper functions around the standard memory allocation
/// functions (malloc, calloc, realloc) that never return NULL. Instead, they
/// print an error message to stderr and abort the program on allocation failure.
///
/// A request for zero bytes is treated as a request for one byte, so every call
/// returns a distinct, non-NULL block that must eventually be passed to free().
///
/// This approach simplifies error handling throughout the codebase by eliminating
/// the need to check allocation results and propagate errors. On modern systems
/// with memory overcommit, allocation failures are rare and usually indicate
/// severe system problems where termination is appropriate.

#include "CompilerSupport.h"

#include <stddef.h>

/// Allocates memory or aborts on failure.
///
/// This is a wrapper around malloc() that never returns NULL. If allocation
/// fails, an error message is printed to stderr and the program is terminated
/// with abort().
///
/// \param size Number of bytes to allocate. 0 is treated as 1.
/// \return Pointer to allocated memory (never NULL)
void *xmalloc(size_t size) COMPILER_MALLOC;

/// Allocates zero-initialized memory or aborts on failure.
///
/// This is a wrapper around calloc() that never returns NULL. If allocation
/// fails (including when nmemb * size overflows), an error message is printed
/// to stderr and the program is terminated with abort().
///
/// \param nmemb Number of elements to allocate
/// \param size Size of each element in bytes. If nmemb or size is 0, one
///   zero-initialized byte is allocated.
/// \return Pointer to allocated and zero-initialized memory (never NULL)
void *xcalloc(size_t nmemb, size_t size) COMPILER_MALLOC;

/// Reallocates memory or aborts on failure.
///
/// This is a wrapper around realloc() that never returns NULL. If allocation
/// fails, an error message is printed to stderr and the program is terminated
/// with abort(). Unlike realloc(), a size of 0 does not free \p ptr: it is
/// treated as 1, so the result is a valid one-byte block. Use free() to release
/// memory.
///
/// \param ptr Pointer to previously allocated memory, or NULL to allocate a new
///   block. On return it is invalid; use the returned pointer instead.
/// \param size New size in bytes. 0 is treated as 1.
/// \return Pointer to reallocated memory (never NULL)
void *xrealloc(void *ptr, size_t size);

/// Duplicates a string or aborts on failure.
///
/// This is a wrapper around strdup() that never returns NULL. If allocation
/// fails, an error message is printed to stderr and the program is terminated
/// with abort().
///
/// \param s String to duplicate, must not be NULL
/// \return Pointer to duplicated string (never NULL), to be released with free()
char *xstrdup(const char *s) COMPILER_MALLOC;

#endif // XMALLOC_H
