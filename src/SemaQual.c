/// \file SemaQual.c
/// Type qualifiers and atomic types, as declarations make them.

#include "SemaQual.h"

/// Report a type `_Atomic` cannot be applied to, as Clang's BuildAtomicType() checks it, in its
/// order. The blank that ends the text is Clang's.
///
/// \param s The state.
/// \param t The type.
/// \param loc The `_Atomic`.
/// \param specifier Whether it is the specifier, whose type may not be qualified nor atomic.
/// \return whether \p t was reported.
static bool reportNotAtomicable(Sema *s, QualType t, SMLoc loc, bool specifier) {
  const char *kind = NULL;
  TypeKind k = QualType_kind(t);
  if (k == TY_ARRAY)
    kind = QualType_isComplete(t) ? "array" : "incomplete";
  else if (k == TY_FUNCTION)
    kind = "function";
  else if (specifier && k == TY_ATOMIC)
    kind = "atomic";
  else if (specifier && QualType_quals(t))
    kind = "qualified";
  if (!kind)
    return false;
  Sema_error(s, loc, "_Atomic cannot be applied to %s type %T ", kind, t);
  return true;
}

QualType Sema_atomicType(Sema *s, QualType value, SMLoc loc, bool *invalid) {
  if (reportNotAtomicable(s, value, loc, true)) {
    *invalid = true;
    return TypeTable_builtin(s->types, TY_INT);
  }
  return TypeTable_atomic(s->types, value);
}

QualType Sema_qualifiedType(
    Sema *s,
    QualType t,
    const WrittenQuals *w,
    const QualType *pointee,
    bool *invalid) {
  unsigned quals = w->quals;
  SMLoc restrictLoc = w->restrictLoc;
  if (w->atomic && QualType_kind(t) != TY_ATOMIC) {
    if (reportNotAtomicable(s, t, w->atomicLoc, false)) {
      *invalid = true;
      return t;
    }
    // The qualifiers of a typedef are checked again on the atomic type.
    t = TypeTable_atomicQualified(s->types, t);
    quals |= t.quals;
    t.quals = 0;
    restrictLoc = w->loc;
  }
  if (!(quals & QUAL_RESTRICT))
    return TypeTable_declaredQualified(s->types, t, quals);
  bool pointer = QualType_kind(t) == TY_POINTER;
  QualType shown = !pointer ? t : pointee ? *pointee : PointerType_pointeeAsWritten(t);
  if (pointer && QualType_kind(shown) != TY_FUNCTION)
    return QualType_withQuals(t, quals);
  // As in Clang, a type that depends on an error may be a pointer.
  if (!pointer && QualType_hasError(t))
    return TypeTable_declaredQualified(s->types, t, quals & ~(unsigned)QUAL_RESTRICT);
  if (pointer)
    Sema_error(
        s, restrictLoc, "pointer to function type %T may not be 'restrict' qualified", shown);
  else
    Sema_error(s, restrictLoc, "restrict requires a pointer or reference (%T is invalid)", shown);
  return TypeTable_declaredQualified(s->types, t, quals & ~(unsigned)QUAL_RESTRICT);
}
