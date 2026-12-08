/// \file xmalloc.c
/// Implementation of fail-fast memory allocation wrappers.

#include "xmalloc.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

char *xstrdup(const char *s) {
  assert(s && "string to duplicate must not be NULL");

  size_t len = strlen(s) + 1;
  char *copy = xmalloc(len);
  memcpy(copy, s, len);
  return copy;
}
