/// \file
/// Type-safe wrappers for VoidVector specialized for pointer types.
///
/// This header provides macros to generate type-safe wrapper functions for VoidVector
/// operations when working with specific pointer types. The wrappers provide compile-time
/// type checking while maintaining the efficiency of the underlying VoidVector implementation.
///
/// Usage:
///   #include "TypedPtrVector.h"
///   DECLARE_TYPED_PTR_VECTOR(MyStruct, MyStructVector)
///
///   VoidVector vec;
///   VoidVector_init(&vec);
///   MyStruct *item = malloc(sizeof(MyStruct));
///   MyStructVector_pushBack(&vec, item);           // Type-safe: MyStruct* → void*
///   MyStruct **ref = MyStructVector_at(&vec, 0);   // Type-safe: void** → MyStruct**
///   MyStruct *retrieved = *ref;                    // Clean dereferencing

#ifndef TYPED_PTR_VECTOR_H
#define TYPED_PTR_VECTOR_H

#include "VoidVector.h"

/// Generate type-safe wrapper functions for VoidVector specialized for pointer types
///
/// This macro creates inline wrapper functions that provide type safety when working
/// with VoidVector instances containing pointers of a specific type. All operations
/// are zero-cost abstractions that simply cast between void* and T*.
///
/// \param T The element type (without the pointer - e.g., MyStruct for MyStruct*)
/// \param TypeName The prefix for generated function names (e.g., MyStructVector)
///
/// Generated functions:
/// - T **TypeName_at(VoidVector *vector, size_t index)
/// - T **TypeName_front(VoidVector *vector)
/// - T **TypeName_back(VoidVector *vector)
/// - T **TypeName_popBack(VoidVector *vector)
/// - void TypeName_pushBack(VoidVector *vector, T *value)
/// - void TypeName_resize(VoidVector *vector, size_t newSize, T *fillValue)
/// - void TypeName_insert(VoidVector *vector, size_t index, T *value)
/// - bool TypeName_erase(VoidVector *vector, size_t index, T **value_out)
///
/// Example:
///   DECLARE_TYPED_PTR_VECTOR(ParseNode, ParseNodeVector)
///
///   VoidVector nodes;
///   VoidVector_init(&nodes);
///   ParseNode *node = malloc(sizeof(ParseNode));
///
///   ParseNodeVector_pushBack(&nodes, node);        // Type-safe input
///   ParseNode **nodeRef = ParseNodeVector_at(&nodes, 0);  // Type-safe output
///   ParseNode *retrieved = *nodeRef;               // No casting needed
#define DECLARE_TYPED_PTR_VECTOR(T, TypeName)                                              \
                                                                                           \
  /** Access element at specified index (type-safe version of VoidVector_at) */            \
  static inline T **TypeName##_at(VoidVector *vector, size_t index) {                      \
    return (T **)VoidVector_at(vector, index);                                             \
  }                                                                                        \
                                                                                           \
  /** Get the first element (type-safe version of VoidVector_front) */                     \
  static inline T **TypeName##_front(VoidVector *vector) {                                 \
    return (T **)VoidVector_front(vector);                                                 \
  }                                                                                        \
                                                                                           \
  /** Get the last element (type-safe version of VoidVector_back) */                       \
  static inline T **TypeName##_back(VoidVector *vector) {                                  \
    return (T **)VoidVector_back(vector);                                                  \
  }                                                                                        \
                                                                                           \
  /** Remove and return the last element (type-safe version of VoidVector_popBack) */      \
  static inline T **TypeName##_popBack(VoidVector *vector) {                               \
    return (T **)VoidVector_popBack(vector);                                               \
  }                                                                                        \
                                                                                           \
  /** Add element to the end (type-safe version of VoidVector_pushBack) */                 \
  static inline void TypeName##_pushBack(VoidVector *vector, T *value) {                   \
    VoidVector_pushBack(vector, (void *)value);                                            \
  }                                                                                        \
                                                                                           \
  /** Resize vector with fill value (type-safe version of VoidVector_resize) */            \
  static inline void TypeName##_resize(VoidVector *vector, size_t newSize, T *fillValue) { \
    VoidVector_resize(vector, newSize, (void *)fillValue);                                 \
  }                                                                                        \
                                                                                           \
  /** Insert element at position (type-safe version of VoidVector_insert) */               \
  static inline void TypeName##_insert(VoidVector *vector, size_t index, T *value) {       \
    VoidVector_insert(vector, index, (void *)value);                                       \
  }                                                                                        \
                                                                                           \
  /** Remove element at position (type-safe version of VoidVector_erase) */                \
  static inline bool TypeName##_erase(VoidVector *vector, size_t index, T **value_out) {   \
    return VoidVector_erase(vector, index, (void **)value_out);                            \
  }                                                                                        \
                                                                                           \
  /** Get number of elements */                                                            \
  static inline size_t TypeName##_size(VoidVector *vector) {                               \
    return vector->size;                                                                   \
  }                                                                                        \
                                                                                           \
  /** Get pointer to data array */                                                         \
  static inline T **TypeName##_data(VoidVector *vector) {                                  \
    return (T **)vector->data;                                                             \
  }                                                                                        \
                                                                                           \
  /** Initialize vector (type-safe version of VoidVector_init) */                          \
  static inline void TypeName##_init(VoidVector *vector) {                                 \
    VoidVector_init(vector);                                                               \
  }                                                                                        \
                                                                                           \
  /** Destroy vector (type-safe version of VoidVector_done) */                             \
  static inline void TypeName##_done(VoidVector *vector) {                                 \
    VoidVector_done(vector);                                                               \
  }

#endif // TYPED_PTR_VECTOR_H