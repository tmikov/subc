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
/// IMPORTANT: The order and types of parameters a and b depend on which
/// algorithm calls this function:
/// - lowerBound: a is an element pointer, b is the search value
/// - upperBound: a is the search value, b is an element pointer
/// - binarySearch and equalRange: both orderings are used
///
/// lowerBound and upperBound each call the function in only one order, so with
/// them the search value may have a different type than the elements (for
/// example a bare key), and the function only needs to handle that one order.
/// binarySearch and equalRange call it in both orders, so the function must
/// handle both; in practice the search value then has the element type.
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
/// Returns a pointer to the first element in the sorted range of \p nel elements
/// starting at \p base that is not less than (i.e., greater or equal to) value,
/// or the end of the range, (const char *)base + nel * width, if no such element
/// is found. If nel is 0, returns base (which may be NULL).
///
/// This is equivalent to std::lower_bound in C++.
///
/// COMPARISON ORDER: This function always calls the comparison function as
/// less(element, value, context), where element is a pointer to an array
/// element and value is the search value. This allows the value parameter
/// to be a different type than the array elements, as long as the comparison
/// function is prepared to handle this asymmetry.
///
/// \param base Pointer to the first element of the sorted array; may be NULL only if nel is 0
/// \param nel Number of elements in the array
/// \param width Size of each element in bytes, must be greater than 0
/// \param value Value to search for, must not be NULL
/// \param less Less-than comparison function, must not be NULL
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
/// Returns a pointer to the first element in the sorted range of \p nel elements
/// starting at \p base that is greater than value, or the end of the range,
/// (const char *)base + nel * width, if no such element is found. If nel is 0,
/// returns base (which may be NULL).
///
/// This is equivalent to std::upper_bound in C++.
///
/// COMPARISON ORDER: This function always calls the comparison function as
/// less(value, element, context), where value is the search value and element
/// is a pointer to an array element. Note that this is the REVERSE order
/// compared to lowerBound. This allows the value parameter to be a different
/// type than the array elements, as long as the comparison function is
/// prepared to handle this asymmetry.
///
/// \param base Pointer to the first element of the sorted array; may be NULL only if nel is 0
/// \param nel Number of elements in the array
/// \param width Size of each element in bytes, must be greater than 0
/// \param value Value to search for, must not be NULL
/// \param less Less-than comparison function, must not be NULL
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
/// first == last == lower_bound(value). If nel is 0, both are base.
///
/// This is equivalent to std::equal_range in C++.
///
/// COMPARISON ORDER: This function internally calls both lowerBound and
/// upperBound, which means the comparison function will be called with
/// BOTH orderings:
/// - less(element, value, context) via lowerBound
/// - less(value, element, context) via upperBound
///
/// Therefore, the comparison function must be able to correctly compare
/// the value pointer with pointers to array elements in both parameter
/// orders.
///
/// \param base Pointer to the first element of the sorted array; may be NULL only if nel is 0
/// \param nel Number of elements in the array
/// \param width Size of each element in bytes, must be greater than 0
/// \param value Value to search for, must not be NULL
/// \param less Less-than comparison function, must not be NULL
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
/// COMPARISON ORDER: This function internally calls lowerBound and then
/// performs an additional comparison, which means the comparison function
/// will be called with BOTH orderings:
/// - less(element, value, context) via lowerBound
/// - less(value, element, context) for the equality check
///
/// Therefore, the comparison function must be able to correctly compare
/// the value pointer with pointers to array elements in both parameter
/// orders.
///
/// \param base Pointer to the first element of the sorted array; may be NULL only if nel is 0
/// \param nel Number of elements in the array
/// \param width Size of each element in bytes, must be greater than 0
/// \param value Value to search for, must not be NULL
/// \param less Less-than comparison function, must not be NULL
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
