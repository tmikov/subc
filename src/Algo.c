/// \file Algo.c
/// Implementation of the generic binary search algorithms.

#include "Algo.h"

#include <assert.h>

/// Helper macro to get element at index i. Must not be used when base may be NULL.
#define ELEMENT_AT(base, i, width) ((const char *)(base) + (i) * (width))

const void *Algo_lowerBound(
    const void *base,
    size_t nel,
    size_t width,
    const void *value,
    AlgoLessFunc less,
    void *context) {
  assert((base != NULL || nel == 0) && "base may be NULL only if nel is 0");
  assert(value != NULL && "value must not be NULL");
  assert(less != NULL && "less must not be NULL");
  assert(width > 0 && "width must be greater than 0");

  // An empty array may have a NULL base, and NULL + 0 is undefined.
  if (nel == 0)
    return base;

  size_t left = 0;
  size_t right = nel;

  while (left < right) {
    size_t mid = left + (right - left) / 2;
    const void *midElement = ELEMENT_AT(base, mid, width);

    if (less(midElement, value, context))
      left = mid + 1;
    else
      right = mid;
  }

  return ELEMENT_AT(base, left, width);
}

const void *Algo_upperBound(
    const void *base,
    size_t nel,
    size_t width,
    const void *value,
    AlgoLessFunc less,
    void *context) {
  assert((base != NULL || nel == 0) && "base may be NULL only if nel is 0");
  assert(value != NULL && "value must not be NULL");
  assert(less != NULL && "less must not be NULL");
  assert(width > 0 && "width must be greater than 0");

  // An empty array may have a NULL base, and NULL + 0 is undefined.
  if (nel == 0)
    return base;

  size_t left = 0;
  size_t right = nel;

  while (left < right) {
    size_t mid = left + (right - left) / 2;
    const void *midElement = ELEMENT_AT(base, mid, width);

    if (!less(value, midElement, context))
      left = mid + 1;
    else
      right = mid;
  }

  return ELEMENT_AT(base, left, width);
}

AlgoRange Algo_equalRange(
    const void *base,
    size_t nel,
    size_t width,
    const void *value,
    AlgoLessFunc less,
    void *context) {
  assert((base != NULL || nel == 0) && "base may be NULL only if nel is 0");
  assert(value != NULL && "value must not be NULL");
  assert(less != NULL && "less must not be NULL");
  assert(width > 0 && "width must be greater than 0");

  AlgoRange range;
  range.first = Algo_lowerBound(base, nel, width, value, less, context);
  range.last = Algo_upperBound(base, nel, width, value, less, context);

  return range;
}

const void *Algo_binarySearch(
    const void *base,
    size_t nel,
    size_t width,
    const void *value,
    AlgoLessFunc less,
    void *context) {
  assert((base != NULL || nel == 0) && "base may be NULL only if nel is 0");
  assert(value != NULL && "value must not be NULL");
  assert(less != NULL && "less must not be NULL");
  assert(width > 0 && "width must be greater than 0");

  // An empty array may have a NULL base, and NULL + 0 is undefined.
  if (nel == 0)
    return NULL;

  const void *pos = Algo_lowerBound(base, nel, width, value, less, context);

  // Check if we're past the end
  if (pos == ELEMENT_AT(base, nel, width))
    return NULL;

  // lower_bound found first element where !(element < value)
  // If !(value < element), then element == value
  return !less(value, pos, context) ? pos : NULL;
}
