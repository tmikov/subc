#ifndef SEMAQUAL_H
#define SEMAQUAL_H

/// \file SemaQual.h
/// Type qualifiers and atomic types, as declarations make them: Clang's BuildQualifiedType() and
/// BuildAtomicType(), with Clang 18's diagnostics.

#include "Sema.h"

/// Type qualifiers written together, among the specifiers of a declaration or after a `*`.
typedef struct WrittenQuals {
  /// The qualifiers but `_Atomic` (QUAL_*).
  unsigned quals;
  /// Whether `_Atomic` is among them.
  bool atomic;
  /// Where the `_Atomic` is reported.
  SMLoc atomicLoc;
  /// Where a `restrict` on a type that is not atomic, or is atomic without \c atomic, is reported.
  SMLoc restrictLoc;
  /// Where a `restrict` on the atomic type that \c atomic makes is reported.
  SMLoc loc;
} WrittenQuals;

/// Add qualifiers to a type (C11 6.7.3).
///
/// `_Atomic` makes the atomic type of \p t without its qualifiers, which go on the atomic type
/// (see TypeTable_atomicQualified()); on an array or a function type it is Clang's error `_Atomic
/// cannot be applied to array type 'T' ` (`function type`, `incomplete type` for an array of
/// unknown bound). A type that is incomplete otherwise is accepted: unlike Clang 18, C11 and GCC
/// allow it.
///
/// `restrict` goes only on a pointer to an object or incomplete type (C11 6.7.3p2); otherwise it is
/// reported and dropped: `restrict requires a pointer or reference ('int' is invalid)`, also on an
/// atomic pointer, `pointer to function type 'T' may not be 'restrict' qualified`.
///
/// \param s The state (must not be NULL).
/// \param t The type.
/// \param w The qualifiers (must not be NULL).
/// \param pointee For a pointer type made from it, the type pointed to as written; NULL for
///   another type, or to take the one \p t names (see PointerType_pointeeAsWritten()).
/// \param invalid Set to true if `_Atomic` cannot be applied; left alone otherwise (must not be
///   NULL).
/// \return the qualified type; \p t itself if `_Atomic` cannot be applied.
QualType Sema_qualifiedType(
    Sema *s,
    QualType t,
    const WrittenQuals *w,
    const QualType *pointee,
    bool *invalid);

/// The type of the specifier `_Atomic ( type-name )` (C11 6.7.2.4). An array, a function, an atomic
/// or a qualified type is Clang's error `_Atomic cannot be applied to array type 'T' ` (`function
/// type`, `atomic type`, `qualified type`; `incomplete type` for an array of unknown bound); any
/// other incomplete type is accepted, as in Sema_qualifiedType().
///
/// \param s The state (must not be NULL).
/// \param value The type of the type name.
/// \param loc The `_Atomic`.
/// \param invalid Set to true after the error; left alone otherwise (must not be NULL).
/// \return the atomic type, or `int` after the error.
QualType Sema_atomicType(Sema *s, QualType value, SMLoc loc, bool *invalid);

#endif // SEMAQUAL_H
