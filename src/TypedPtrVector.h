#ifndef TYPED_PTR_VECTOR_H
#define TYPED_PTR_VECTOR_H

/// \file TypedPtrVector.h
/// Type-safe vectors of pointers, implemented as thin wrappers over VoidVector.
///
/// DECLARE_TYPED_PTR_VECTOR(T, TypeName) declares a distinct struct type \c TypeName wrapping a
/// VoidVector, and inline functions mirroring the VoidVector API that take a \c TypeName * and
/// \c T * elements. Since every element type gets its own vector type, passing the wrong kind of
/// vector or element is a compile-time error. The contracts (non-NULL vector, pointer
/// invalidation, return values) are those of the corresponding VoidVector functions, except that
/// the element accessors take and return element values (\c T *) instead of pointers to the
/// elements: the elements are stored as \c void * objects, and accessing them through a \c T **
/// lvalue would violate C's aliasing rules.
///
/// Usage:
/// \code
///   DECLARE_TYPED_PTR_VECTOR(MyStruct, MyStructVector)
///
///   MyStructVector vec;
///   MyStructVector_init(&vec);
///   MyStructVector_pushBack(&vec, item);           // item must be a MyStruct *
///   MyStruct *retrieved = MyStructVector_at(&vec, 0);
///   MyStructVector_done(&vec);
/// \endcode

#include "VoidVector.h"

/// Declare the vector type \p TypeName holding \c T * elements, and its functions.
///
/// \param T The element type without the pointer (e.g. MyStruct for MyStruct *)
/// \param TypeName The name of the vector type, also the prefix of its functions
///
/// Declared type:
/// - \c TypeName: struct with a single private field, <tt>VoidVector vec_</tt>. Use the
///   functions below rather than the field.
///
/// Declared functions (see the VoidVector function of the same name):
/// - void TypeName_initCapacity(TypeName *vector, size_t initialCapacity)
/// - void TypeName_init(TypeName *vector)
/// - void TypeName_moveInit(TypeName *dest, TypeName *src)
/// - void TypeName_move(TypeName *dest, TypeName *src)
/// - void TypeName_done(TypeName *vector)
/// - size_t TypeName_size(const TypeName *vector)
/// - T *TypeName_at(const TypeName *vector, size_t index): the element at \p index (< size)
/// - void TypeName_set(TypeName *vector, size_t index, T *value): replace the element at
///   \p index (< size)
/// - T *TypeName_front(const TypeName *vector): the first element (must not be empty)
/// - T *TypeName_back(const TypeName *vector): the last element (must not be empty)
/// - void TypeName_pushBack(TypeName *vector, T *value)
/// - T *TypeName_popBack(TypeName *vector): remove and return the last element, or return NULL
///   if the vector is empty
/// - void TypeName_reserve(TypeName *vector, size_t newCapacity)
/// - void TypeName_resize(TypeName *vector, size_t newSize, T *fillValue)
/// - void TypeName_shrinkToFit(TypeName *vector)
/// - void TypeName_clear(TypeName *vector)
/// - void TypeName_insert(TypeName *vector, size_t index, T *value)
/// - bool TypeName_erase(TypeName *vector, size_t index, T **value_out)
/// - bool TypeName_eraseRange(TypeName *vector, size_t first, size_t last)
#define DECLARE_TYPED_PTR_VECTOR(T, TypeName)                                             \
                                                                                          \
  /** Vector of T pointers. */                                                            \
  typedef struct TypeName {                                                               \
    /** The underlying untyped vector (private: use the TypeName functions). */           \
    VoidVector vec_;                                                                      \
  } TypeName;                                                                             \
                                                                                          \
  /** Type-safe VoidVector_initCapacity. */                                               \
  static inline void TypeName##_initCapacity(TypeName *vector, size_t initialCapacity) {  \
    VoidVector_initCapacity(&vector->vec_, initialCapacity);                              \
  }                                                                                       \
                                                                                          \
  /** Type-safe VoidVector_init. */                                                       \
  static inline void TypeName##_init(TypeName *vector) {                                  \
    VoidVector_init(&vector->vec_);                                                       \
  }                                                                                       \
                                                                                          \
  /** Type-safe VoidVector_moveInit. */                                                   \
  static inline void TypeName##_moveInit(TypeName *dest, TypeName *src) {                 \
    VoidVector_moveInit(&dest->vec_, &src->vec_);                                         \
  }                                                                                       \
                                                                                          \
  /** Type-safe VoidVector_move. */                                                       \
  static inline void TypeName##_move(TypeName *dest, TypeName *src) {                     \
    VoidVector_move(&dest->vec_, &src->vec_);                                             \
  }                                                                                       \
                                                                                          \
  /** Type-safe VoidVector_done. */                                                       \
  static inline void TypeName##_done(TypeName *vector) {                                  \
    VoidVector_done(&vector->vec_);                                                       \
  }                                                                                       \
                                                                                          \
  /** Number of elements in the vector. */                                                \
  static inline size_t TypeName##_size(const TypeName *vector) {                          \
    return vector->vec_.size;                                                             \
  }                                                                                       \
                                                                                          \
  /** The element at index (< size). */                                                   \
  static inline T *TypeName##_at(const TypeName *vector, size_t index) {                  \
    assert(index < vector->vec_.size && "index out of bounds");                           \
    return (T *)vector->vec_.data[index];                                                 \
  }                                                                                       \
                                                                                          \
  /** Replace the element at index (< size). */                                           \
  static inline void TypeName##_set(TypeName *vector, size_t index, T *value) {           \
    *VoidVector_at(&vector->vec_, index) = value;                                         \
  }                                                                                       \
                                                                                          \
  /** The first element (the vector must not be empty). */                                \
  static inline T *TypeName##_front(const TypeName *vector) {                             \
    return TypeName##_at(vector, 0);                                                      \
  }                                                                                       \
                                                                                          \
  /** The last element (the vector must not be empty). */                                 \
  static inline T *TypeName##_back(const TypeName *vector) {                              \
    assert(vector->vec_.size > 0 && "vector cannot be empty");                            \
    return TypeName##_at(vector, vector->vec_.size - 1);                                  \
  }                                                                                       \
                                                                                          \
  /** Type-safe VoidVector_pushBack. */                                                   \
  static inline void TypeName##_pushBack(TypeName *vector, T *value) {                    \
    VoidVector_pushBack(&vector->vec_, value);                                            \
  }                                                                                       \
                                                                                          \
  /** Remove and return the last element, or return NULL if the vector is empty. */       \
  static inline T *TypeName##_popBack(TypeName *vector) {                                 \
    void **popped = VoidVector_popBack(&vector->vec_);                                    \
    return popped ? (T *)*popped : NULL;                                                  \
  }                                                                                       \
                                                                                          \
  /** Type-safe VoidVector_reserve. */                                                    \
  static inline void TypeName##_reserve(TypeName *vector, size_t newCapacity) {           \
    VoidVector_reserve(&vector->vec_, newCapacity);                                       \
  }                                                                                       \
                                                                                          \
  /** Type-safe VoidVector_resize. */                                                     \
  static inline void TypeName##_resize(TypeName *vector, size_t newSize, T *fillValue) {  \
    VoidVector_resize(&vector->vec_, newSize, fillValue);                                 \
  }                                                                                       \
                                                                                          \
  /** Type-safe VoidVector_shrinkToFit. */                                                \
  static inline void TypeName##_shrinkToFit(TypeName *vector) {                           \
    VoidVector_shrinkToFit(&vector->vec_);                                                \
  }                                                                                       \
                                                                                          \
  /** Type-safe VoidVector_clear. */                                                      \
  static inline void TypeName##_clear(TypeName *vector) {                                 \
    VoidVector_clear(&vector->vec_);                                                      \
  }                                                                                       \
                                                                                          \
  /** Type-safe VoidVector_insert. */                                                     \
  static inline void TypeName##_insert(TypeName *vector, size_t index, T *value) {        \
    VoidVector_insert(&vector->vec_, index, value);                                       \
  }                                                                                       \
                                                                                          \
  /** Type-safe VoidVector_erase. */                                                      \
  static inline bool TypeName##_erase(TypeName *vector, size_t index, T **value_out) {    \
    void *erased;                                                                         \
    if (!VoidVector_erase(&vector->vec_, index, &erased))                                 \
      return false;                                                                       \
    if (value_out)                                                                        \
      *value_out = (T *)erased;                                                           \
    return true;                                                                          \
  }                                                                                       \
                                                                                          \
  /** Type-safe VoidVector_eraseRange. */                                                 \
  static inline bool TypeName##_eraseRange(TypeName *vector, size_t first, size_t last) { \
    return VoidVector_eraseRange(&vector->vec_, first, last);                             \
  }

#endif // TYPED_PTR_VECTOR_H
