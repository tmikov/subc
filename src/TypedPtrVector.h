#ifndef TYPED_PTR_VECTOR_H
#define TYPED_PTR_VECTOR_H

/// \file TypedPtrVector.h
/// Type-safe vectors of pointers, implemented as thin wrappers over VoidVector.
///
/// DECLARE_TYPED_PTR_VECTOR(T, TypeName) declares a distinct struct type \c TypeName wrapping a
/// VoidVector, and inline functions mirroring the VoidVector API that take a \c TypeName * and
/// \c T * elements. Since every element type gets its own vector type, passing the wrong kind of
/// vector or element is a compile-time error. The contracts (non-NULL vector, return values) are
/// those of the corresponding VoidVector functions, except that the element accessors take and
/// return element values (\c T *) instead of pointers to the elements: the elements are stored as
/// \c void * objects, and accessing them through a \c T ** lvalue would violate C's aliasing
/// rules.
///
/// Since the accessors return the stored pointers themselves, no vector operation invalidates
/// them. The vector does not own the objects it points to: removing elements, clear() and done()
/// never free them, so the caller must free them separately if needed. \c T may be qualified
/// (e.g. <tt>const Foo</tt>); the pointers are stored as \c void * and converted back to \c T *
/// on access, so the objects are never accessed through the vector.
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

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

/// Declare the vector type \p TypeName holding \c T * elements, and its functions.
///
/// \param T The element type without the pointer (e.g. MyStruct for MyStruct *). May be
///   qualified (e.g. const MyStruct).
/// \param TypeName The name of the vector type, also the prefix of its functions
///
/// Declared type:
/// - \c TypeName: struct with a single private field, <tt>VoidVector vec_</tt>. Use the
///   functions below rather than the field.
///
/// Declared functions (see the VoidVector function of the same name). All of them assert that
/// their vector arguments are not NULL.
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
///   if the vector is empty. If the vector may hold NULL elements, NULL is ambiguous: check
///   size() first.
/// - void TypeName_reserve(TypeName *vector, size_t newCapacity)
/// - void TypeName_resize(TypeName *vector, size_t newSize, T *fillValue)
/// - void TypeName_shrinkToFit(TypeName *vector)
/// - void TypeName_clear(TypeName *vector)
/// - void TypeName_insert(TypeName *vector, size_t index, T *value)
/// - bool TypeName_erase(TypeName *vector, size_t index, T **valueOut): \p valueOut (if not
///   NULL) receives the removed element; it is left unchanged when erase() fails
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
    assert(vector != NULL && "vector cannot be NULL");                                    \
    VoidVector_initCapacity(&vector->vec_, initialCapacity);                              \
  }                                                                                       \
                                                                                          \
  /** Type-safe VoidVector_init. */                                                       \
  static inline void TypeName##_init(TypeName *vector) {                                  \
    assert(vector != NULL && "vector cannot be NULL");                                    \
    VoidVector_init(&vector->vec_);                                                       \
  }                                                                                       \
                                                                                          \
  /** Type-safe VoidVector_moveInit. */                                                   \
  static inline void TypeName##_moveInit(TypeName *dest, TypeName *src) {                 \
    assert(dest != NULL && "dest cannot be NULL");                                        \
    assert(src != NULL && "src cannot be NULL");                                          \
    VoidVector_moveInit(&dest->vec_, &src->vec_);                                         \
  }                                                                                       \
                                                                                          \
  /** Type-safe VoidVector_move. */                                                       \
  static inline void TypeName##_move(TypeName *dest, TypeName *src) {                     \
    assert(dest != NULL && "dest cannot be NULL");                                        \
    assert(src != NULL && "src cannot be NULL");                                          \
    VoidVector_move(&dest->vec_, &src->vec_);                                             \
  }                                                                                       \
                                                                                          \
  /** Type-safe VoidVector_done. */                                                       \
  static inline void TypeName##_done(TypeName *vector) {                                  \
    assert(vector != NULL && "vector cannot be NULL");                                    \
    VoidVector_done(&vector->vec_);                                                       \
  }                                                                                       \
                                                                                          \
  /** Number of elements in the vector. */                                                \
  static inline size_t TypeName##_size(const TypeName *vector) {                          \
    assert(vector != NULL && "vector cannot be NULL");                                    \
    return vector->vec_.size;                                                             \
  }                                                                                       \
                                                                                          \
  /** The element at index (< size). */                                                   \
  static inline T *TypeName##_at(const TypeName *vector, size_t index) {                  \
    assert(vector != NULL && "vector cannot be NULL");                                    \
    assert(index < vector->vec_.size && "index out of bounds");                           \
    return (T *)vector->vec_.data[index];                                                 \
  }                                                                                       \
                                                                                          \
  /** Replace the element at index (< size). */                                           \
  static inline void TypeName##_set(TypeName *vector, size_t index, T *value) {           \
    assert(vector != NULL && "vector cannot be NULL");                                    \
    *VoidVector_at(&vector->vec_, index) = (void *)value;                                 \
  }                                                                                       \
                                                                                          \
  /** The first element (the vector must not be empty). */                                \
  static inline T *TypeName##_front(const TypeName *vector) {                             \
    assert(vector != NULL && "vector cannot be NULL");                                    \
    return TypeName##_at(vector, 0);                                                      \
  }                                                                                       \
                                                                                          \
  /** The last element (the vector must not be empty). */                                 \
  static inline T *TypeName##_back(const TypeName *vector) {                              \
    assert(vector != NULL && "vector cannot be NULL");                                    \
    assert(vector->vec_.size > 0 && "vector cannot be empty");                            \
    return TypeName##_at(vector, vector->vec_.size - 1);                                  \
  }                                                                                       \
                                                                                          \
  /** Type-safe VoidVector_pushBack. */                                                   \
  static inline void TypeName##_pushBack(TypeName *vector, T *value) {                    \
    assert(vector != NULL && "vector cannot be NULL");                                    \
    VoidVector_pushBack(&vector->vec_, (void *)value);                                    \
  }                                                                                       \
                                                                                          \
  /** Remove and return the last element; NULL if empty or if the element is NULL. */     \
  static inline T *TypeName##_popBack(TypeName *vector) {                                 \
    assert(vector != NULL && "vector cannot be NULL");                                    \
    void **popped = VoidVector_popBack(&vector->vec_);                                    \
    return popped ? (T *)*popped : NULL;                                                  \
  }                                                                                       \
                                                                                          \
  /** Type-safe VoidVector_reserve. */                                                    \
  static inline void TypeName##_reserve(TypeName *vector, size_t newCapacity) {           \
    assert(vector != NULL && "vector cannot be NULL");                                    \
    VoidVector_reserve(&vector->vec_, newCapacity);                                       \
  }                                                                                       \
                                                                                          \
  /** Type-safe VoidVector_resize. */                                                     \
  static inline void TypeName##_resize(TypeName *vector, size_t newSize, T *fillValue) {  \
    assert(vector != NULL && "vector cannot be NULL");                                    \
    VoidVector_resize(&vector->vec_, newSize, (void *)fillValue);                         \
  }                                                                                       \
                                                                                          \
  /** Type-safe VoidVector_shrinkToFit. */                                                \
  static inline void TypeName##_shrinkToFit(TypeName *vector) {                           \
    assert(vector != NULL && "vector cannot be NULL");                                    \
    VoidVector_shrinkToFit(&vector->vec_);                                                \
  }                                                                                       \
                                                                                          \
  /** Type-safe VoidVector_clear. */                                                      \
  static inline void TypeName##_clear(TypeName *vector) {                                 \
    assert(vector != NULL && "vector cannot be NULL");                                    \
    VoidVector_clear(&vector->vec_);                                                      \
  }                                                                                       \
                                                                                          \
  /** Type-safe VoidVector_insert. */                                                     \
  static inline void TypeName##_insert(TypeName *vector, size_t index, T *value) {        \
    assert(vector != NULL && "vector cannot be NULL");                                    \
    VoidVector_insert(&vector->vec_, index, (void *)value);                               \
  }                                                                                       \
                                                                                          \
  /** Type-safe VoidVector_erase. */                                                      \
  static inline bool TypeName##_erase(TypeName *vector, size_t index, T **valueOut) {     \
    assert(vector != NULL && "vector cannot be NULL");                                    \
    void *erased;                                                                         \
    if (!VoidVector_erase(&vector->vec_, index, &erased))                                 \
      return false;                                                                       \
    if (valueOut)                                                                         \
      *valueOut = (T *)erased;                                                            \
    return true;                                                                          \
  }                                                                                       \
                                                                                          \
  /** Type-safe VoidVector_eraseRange. */                                                 \
  static inline bool TypeName##_eraseRange(TypeName *vector, size_t first, size_t last) { \
    assert(vector != NULL && "vector cannot be NULL");                                    \
    return VoidVector_eraseRange(&vector->vec_, first, last);                             \
  }

#endif // TYPED_PTR_VECTOR_H
