/// \file xmalloc.c
/// Implementation of fail-fast memory allocation wrappers.

#include "xmalloc.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/// Compute nmemb * size, aborting with a message naming \p func if it overflows.
/// \param func name of the calling function, for the error message
/// \param nmemb number of elements
/// \param size size of each element in bytes
/// \return nmemb * size
static size_t checkedArraySize(const char *func, size_t nmemb, size_t size) {
  if (size != 0 && nmemb > SIZE_MAX / size) {
    fprintf(stderr, "%s: size of %zu elements of %zu bytes overflows\n", func, nmemb, size);
    abort();
  }
  return nmemb * size;
}

void *xmalloc(size_t size) {
  if (size == 0)
    size = 1;
  void *ptr = malloc(size);
  if (!ptr) {
    fprintf(stderr, "xmalloc: allocation of %zu bytes failed\n", size);
    abort();
  }
  return ptr;
}

void *xcalloc(size_t nmemb, size_t size) {
  // Don't rely on calloc() to reject an overflowing product: sanitizers intercept it and exit
  // without our message.
  checkedArraySize("xcalloc", nmemb, size);
  if (nmemb == 0 || size == 0)
    nmemb = size = 1;
  void *ptr = calloc(nmemb, size);
  if (!ptr) {
    fprintf(stderr, "xcalloc: allocation of %zu elements of %zu bytes failed\n", nmemb, size);
    abort();
  }
  return ptr;
}

void *xrealloc(void *ptr, size_t size) {
  if (size == 0)
    size = 1;
  void *newPtr = realloc(ptr, size);
  if (!newPtr) {
    fprintf(stderr, "xrealloc: reallocation to %zu bytes failed\n", size);
    abort();
  }
  return newPtr;
}

void *xmallocArray(size_t nmemb, size_t size) {
  return xmalloc(checkedArraySize("xmallocArray", nmemb, size));
}

void *xreallocArray(void *ptr, size_t nmemb, size_t size) {
  return xrealloc(ptr, checkedArraySize("xreallocArray", nmemb, size));
}

char *xstrdup(const char *s) {
  assert(s && "string to duplicate must not be NULL");

  size_t len = strlen(s) + 1;
  char *copy = xmalloc(len);
  memcpy(copy, s, len);
  return copy;
}
