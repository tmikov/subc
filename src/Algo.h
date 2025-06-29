#ifndef ALGO_H
#define ALGO_H

/// \file Algo.h
/// Generic binary search algorithms for sorted arrays.
///
/// This module provides C implementations of common binary search algorithms
/// similar to C++ STL's std::lower_bound, std::upper_bound, and std::equal_range.
/// Unlike standard C library functions like bsearch and qsort, these functions
/// support a context pointer for the comparison callback, allowing for more
/// flexible comparisons without global state.
///
/// All algorithms assume the input array is sorted according to the comparison
/// function. The behavior is undefined if the array is not properly sorted.
///
/// Key features:
/// - Generic implementation works with any element type
/// - Context pointer support for stateful comparisons
/// - STL-compatible semantics for boundary conditions
/// - Efficient O(log n) binary search implementation

#include <stdbool.h>
#include <stddef.h>

/// Less-than comparison function type with context support.
///
/// The function should return true if a < b, false otherwise.
/// This predicate defines a strict weak ordering on the elements.
///
/// The context parameter allows passing additional state to the comparison
/// function without using global variables.
///
/// \param a First element to compare
/// \param b Second element to compare
/// \param context User-provided context for the comparison
/// \return true if a < b, false otherwise
typedef bool (*AlgoLessFunc)(const void *a, const void *b, void *context);

/// Result structure for equal_range operations.
///
/// Represents a range [first, last) of elements that compare equal to a value.
/// If no equal elements are found, first == last.
typedef struct AlgoRange {
  /// Pointer to the first element in the range
  const void *first;
  /// Pointer to one past the last element in the range
  const void *last;
} AlgoRange;

/// Finds the first element not less than the given value.
///
/// Returns a pointer to the first element in the sorted range [base, base + nel)
/// that is not less than (i.e., greater or equal to) value, or base + nel if
/// no such element is found.
///
/// This is equivalent to std::lower_bound in C++.
///
/// \param base Pointer to the first element of the sorted array
/// \param nel Number of elements in the array
/// \param width Size of each element in bytes
/// \param value Value to search for
/// \param less Less-than comparison function
/// \param context Context passed to the comparison function
/// \return Pointer to the first element >= value, or end of array
const void *Algo_lowerBound(
    const void *base,
    size_t nel,
    size_t width,
    const void *value,
    AlgoLessFunc less,
    void *context);

/// Finds the first element greater than the given value.
///
/// Returns a pointer to the first element in the sorted range [base, base + nel)
/// that is greater than value, or base + nel if no such element is found.
///
/// This is equivalent to std::upper_bound in C++.
///
/// \param base Pointer to the first element of the sorted array
/// \param nel Number of elements in the array
/// \param width Size of each element in bytes
/// \param value Value to search for
/// \param less Less-than comparison function
/// \param context Context passed to the comparison function
/// \return Pointer to the first element > value, or end of array
const void *Algo_upperBound(
    const void *base,
    size_t nel,
    size_t width,
    const void *value,
    AlgoLessFunc less,
    void *context);

/// Finds the range of elements equal to the given value.
///
/// Returns a range [first, last) containing all elements that compare equal
/// to value. If no equal elements are found, returns an empty range where
/// first == last == lower_bound(value).
///
/// This is equivalent to std::equal_range in C++.
///
/// \param base Pointer to the first element of the sorted array
/// \param nel Number of elements in the array
/// \param width Size of each element in bytes
/// \param value Value to search for
/// \param less Less-than comparison function
/// \param context Context passed to the comparison function
/// \return Range of elements equal to value
AlgoRange Algo_equalRange(
    const void *base,
    size_t nel,
    size_t width,
    const void *value,
    AlgoLessFunc less,
    void *context);

/// Performs a binary search for the given value.
///
/// Returns a pointer to an element that compares equal to value, or NULL
/// if no such element exists. If multiple elements compare equal to value,
/// returns a pointer to any one of them.
///
/// This is similar to bsearch but with context support.
///
/// \param base Pointer to the first element of the sorted array
/// \param nel Number of elements in the array
/// \param width Size of each element in bytes
/// \param value Value to search for
/// \param less Less-than comparison function
/// \param context Context passed to the comparison function
/// \return Pointer to a matching element, or NULL if not found
const void *Algo_binarySearch(
    const void *base,
    size_t nel,
    size_t width,
    const void *value,
    AlgoLessFunc less,
    void *context);

#endif // ALGO_H