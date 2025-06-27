/// \file xmalloc.c
/// Implementation of fail-fast memory allocation wrappers.

#include "xmalloc.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/// Allocates memory or aborts on failure.
void *xmalloc(size_t size) {
  void *ptr = malloc(size);
  if (!ptr && size != 0) {
    fprintf(stderr, "xmalloc: allocation of %zu bytes failed\n", size);
    abort();
  }
  return ptr;
}

/// Allocates zero-initialized memory or aborts on failure.
void *xcalloc(size_t nmemb, size_t size) {
  void *ptr = calloc(nmemb, size);
  if (!ptr && nmemb != 0 && size != 0) {
    fprintf(stderr, "xcalloc: allocation of %zu elements of %zu bytes failed\n", nmemb, size);
    abort();
  }
  return ptr;
}

/// Reallocates memory or aborts on failure.
void *xrealloc(void *ptr, size_t size) {
  void *newPtr = realloc(ptr, size);
  if (!newPtr && size != 0) {
    fprintf(stderr, "xrealloc: reallocation to %zu bytes failed\n", size);
    abort();
  }
  return newPtr;
}

/// Duplicates a string or aborts on failure.
char *xstrdup(const char *s) {
  if (!s) {
    return NULL;
  }

  size_t len = strlen(s) + 1;
  char *copy = xmalloc(len);
  memcpy(copy, s, len);
  return copy;
}