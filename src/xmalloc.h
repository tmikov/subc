#ifndef XMALLOC_H
#define XMALLOC_H

/// \file xmalloc.h
/// Fail-fast memory allocation wrappers.
///
/// This module provides wrapper functions around the standard memory allocation
/// functions (malloc, calloc, realloc) that never return NULL. Instead, they
/// print an error message to stderr and abort the program on allocation failure.
///
/// This approach simplifies error handling throughout the codebase by eliminating
/// the need to check allocation results and propagate errors. On modern systems
/// with memory overcommit, allocation failures are rare and usually indicate
/// severe system problems where termination is appropriate.

#include <stddef.h>

/// GCC malloc attribute for optimization hints.
#ifdef __GNUC__
#define MALLOC_ATTR __attribute__((malloc))
#else
#define MALLOC_ATTR
#endif

/// Allocates memory or aborts on failure.
///
/// This is a wrapper around malloc() that never returns NULL. If allocation
/// fails, an error message is printed to stderr and the program is terminated
/// with abort().
///
/// \param size Number of bytes to allocate
/// \return Pointer to allocated memory (never NULL)
void *xmalloc(size_t size) MALLOC_ATTR;

/// Allocates zero-initialized memory or aborts on failure.
///
/// This is a wrapper around calloc() that never returns NULL. If allocation
/// fails, an error message is printed to stderr and the program is terminated
/// with abort().
///
/// \param nmemb Number of elements to allocate
/// \param size Size of each element in bytes
/// \return Pointer to allocated and zero-initialized memory (never NULL)
void *xcalloc(size_t nmemb, size_t size) MALLOC_ATTR;

/// Reallocates memory or aborts on failure.
///
/// This is a wrapper around realloc() that never returns NULL (unless size is 0).
/// If allocation fails, an error message is printed to stderr and the program
/// is terminated with abort().
///
/// \param ptr Pointer to previously allocated memory (may be NULL)
/// \param size New size in bytes
/// \return Pointer to reallocated memory (never NULL unless size is 0)
void *xrealloc(void *ptr, size_t size);

/// Duplicates a string or aborts on failure.
///
/// This is a wrapper around strdup() that never returns NULL. If allocation
/// fails, an error message is printed to stderr and the program is terminated
/// with abort().
///
/// \param s String to duplicate
/// \return Pointer to duplicated string (never NULL)
char *xstrdup(const char *s) MALLOC_ATTR;

#endif // XMALLOC_H