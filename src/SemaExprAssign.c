/// \file SemaExprAssign.c
/// The assignment conversion (C11 6.5.16.1) of the right operand of `=`, of an initializer and of
/// an argument, as Clang 18 checks it (its CheckAssignmentConstraints(),
/// CheckSingleAssignmentConstraints() and DiagnoseAssignmentResult()): one routine, its three
/// texts and carets, the null pointer constants, the arguments of a transparent union parameter
/// and the member of an overload set a target type selects. (The modifiable lvalues that the
/// assignments need are SemaExprLvalue.c's.)

#include "SemaExprInternal.h"
#include "SemaTag.h"

#include "StringBuffer.h"
#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

// ---------------------------------------------------------------------------------------------
// Diagnostics with notes

void Sema_reportWithNotes(
    Sema *s,
    WarningID id,
    SMLoc loc,
    const char *message,
    const DiagnosticInfo *notes,
    unsigned count) {
  DiagnosticInfo info = {
      .kind = id == WARN_NONE ? DIAG_KIND_ERROR : DIAG_KIND_WARNING,
      .warningId = id,
      .message = message,
      .primaryLoc = loc};
  // The notes go with the diagnostic, so that they are dropped with a dropped warning.
  for (unsigned i = 0; i < count && i < DIAG_MAX_NOTES; ++i)
    DiagnosticInfo_addNote(&info, &notes[i]);
  SourceMgr_reportDiagnostic(s->sm, &info);
  for (unsigned i = DIAG_MAX_NOTES; i < count; ++i)
    SourceMgr_reportDiagnostic(s->sm, &notes[i]);
}

// ---------------------------------------------------------------------------------------------
// The constraints

/// \param t A type.
/// \return its canonical form, unqualified.
static QualType canonicalUnqualified(QualType t) {
  return QualType_unqualified(QualType_canonical(t));
}

/// \param t A type.
/// \return whether it is a character type, plain, signed or unsigned (Clang's isCharType()).
static bool isCharType(QualType t) {
  TypeKind k = QualType_kind(t);
  return k == TY_CHAR || k == TY_SCHAR || k == TY_UCHAR;
}

/// \param s The state.
/// \param t The type a pointer points to, unqualified.
/// \return the type Clang compares it as when it looks for pointers that differ only in the
///   sign of their integer types: `unsigned char` for a character type, the unsigned type of a
///   signed integer type (an enumeration's of its integer type), \p t itself otherwise.
static QualType unsignedForSign(Sema *s, QualType t) {
  if (isCharType(t))
    return Sema_builtinType(s, TY_UCHAR);
  if (QualType_kind(t) == TY_ENUM && QualType_isComplete(t))
    t = canonicalUnqualified(EnumType_compatibleType(t));
  if (QualType_isIntegerType(t) && QualType_kind(t) != TY_ENUM &&
      TypeTable_isSignedInteger(s->types, t))
    return Sema_builtinType(s, (TypeKind)(QualType_kind(t) + 1));
  return t;
}

/// Clang's IsFunctionConversion(), for C: whether a pointer to a function that may return is
/// assigned to one to a function that does not.
///
/// \param s The state.
/// \param to The type pointed to by the pointer assigned to, canonical and unqualified.
/// \param from That of the value, likewise, compatible with it.
/// \return whether the two are the same but for the attribute `noreturn`, which \p to has and
///   \p from has not; function types, or pointers to them.
static bool addsNoReturn(Sema *s, QualType to, QualType from) {
  if (QualType_kind(to) != QualType_kind(from))
    return false;
  if (QualType_kind(to) == TY_POINTER) {
    to = PointerType_pointee(to);
    from = PointerType_pointee(from);
  } else if (QualType_kind(to) == TY_BLOCK_POINTER) {
    to = BlockPointerType_pointee(to);
    from = BlockPointerType_pointee(from);
  }
  return Type_isNoReturn(to.type) && !Type_isNoReturn(from.type) &&
      QualType_isSame(TypeTable_withNoReturn(s->types, to, false), from);
}

/// Clang's checkPointerTypesForAssignment(): a pointer assigned to a pointer of another type.
///
/// \param s The state.
/// \param lhs The pointer type assigned to, canonical and unqualified.
/// \param rhs The pointer type of the value, canonical and unqualified.
/// \return the result.
static AssignResult pointerAssignment(Sema *s, QualType lhs, QualType rhs) {
  QualType lp = PointerType_pointee(lhs), rp = PointerType_pointee(rhs);
  unsigned lq = QualType_elementQuals(lp), rq = QualType_elementQuals(rp);
  AssignResult result = ASSIGN_COMPATIBLE;
  // The type pointed to by the left one must have all the qualifiers of the right one's.
  if ((lq & rq) != rq)
    result = ASSIGN_DISCARDS_QUALIFIERS;
  TypeKind lk = QualType_kind(lp), rk = QualType_kind(rp);
  if (lk == TY_VOID)
    return rk == TY_FUNCTION ? ASSIGN_FUNCTION_VOID_POINTER : result;
  if (rk == TY_VOID)
    return lk == TY_FUNCTION ? ASSIGN_FUNCTION_VOID_POINTER : result;
  QualType lt = QualType_unqualified(lp), rt = QualType_unqualified(rp);
  if (QualType_compatibleUnqualified(lp, rp))
    return addsNoReturn(s, lt, rt) ? ASSIGN_INCOMPATIBLE_FUNCTION_POINTER : result;
  // Pointers to integer types that differ only in their sign.
  if (QualType_isSame(unsignedForSign(s, lt), unsignedForSign(s, rt)))
    return result != ASSIGN_COMPATIBLE ? result : ASSIGN_INCOMPATIBLE_POINTER_SIGN;
  // Pointers to pointers to the same type that differ in qualifiers at a deeper level.
  if (lk == TY_POINTER && rk == TY_POINTER) {
    while (QualType_kind(lt) == TY_POINTER && QualType_kind(rt) == TY_POINTER) {
      lt = PointerType_pointee(lt);
      rt = PointerType_pointee(rt);
    }
    if (QualType_isSameUnqualified(lt, rt))
      return ASSIGN_NESTED_QUALIFIERS;
  }
  if (lk == TY_FUNCTION && rk == TY_FUNCTION)
    return ASSIGN_INCOMPATIBLE_FUNCTION_POINTER;
  return ASSIGN_INCOMPATIBLE_POINTER;
}

AssignResult Sema_assignmentConstraints(Sema *s, QualType to, QualType from, CastKind *kind) {
  QualType lt = canonicalUnqualified(QualType_valueType(to)), rt = canonicalUnqualified(from);
  TypeKind lk = QualType_kind(lt), rk = QualType_kind(rt);
  *kind = CAST_NOOP;
  if (QualType_isSame(lt, rt))
    return ASSIGN_COMPATIBLE;
  if (QualType_isArithmeticType(lt) && QualType_isArithmeticType(rt))
    return ASSIGN_COMPATIBLE;
  if (lk == TY_POINTER) {
    if (rk == TY_POINTER) {
      *kind = Sema_cvrSimilar(rt, lt) ? CAST_NOOP : CAST_BITCAST;
      return pointerAssignment(s, lt, rt);
    }
    if (QualType_isIntegerType(rt)) {
      *kind = CAST_INTEGRAL_TO_POINTER;
      return ASSIGN_INT_TO_POINTER;
    }
    if (rk == TY_BLOCK_POINTER && QualType_kind(PointerType_pointee(lt)) == TY_VOID) {
      *kind = CAST_BITCAST;
      return ASSIGN_COMPATIBLE;
    }
    return ASSIGN_INCOMPATIBLE;
  }
  if (lk == TY_BLOCK_POINTER) {
    *kind = rk == TY_BLOCK_POINTER || rk == TY_POINTER ? CAST_BITCAST : CAST_INTEGRAL_TO_POINTER;
    switch (QualType_blockAssignment(lt, rt, false)) {
    case BLOCK_ASSIGN_COMPATIBLE:
      return ASSIGN_COMPATIBLE;
    case BLOCK_ASSIGN_INCOMPATIBLE_BLOCK:
      return ASSIGN_INCOMPATIBLE_BLOCK_POINTER;
    case BLOCK_ASSIGN_INT_TO_BLOCK:
      return ASSIGN_INT_TO_BLOCK_POINTER;
    default:
      return ASSIGN_INCOMPATIBLE;
    }
  }
  if (rk == TY_POINTER) {
    if (lk == TY_BOOL) {
      *kind = CAST_POINTER_TO_BOOLEAN;
      return ASSIGN_COMPATIBLE;
    }
    if (QualType_isIntegerType(lt)) {
      *kind = CAST_POINTER_TO_INTEGRAL;
      return ASSIGN_POINTER_TO_INT;
    }
    return ASSIGN_INCOMPATIBLE;
  }
  if ((lk == TY_STRUCT || lk == TY_UNION) && (rk == TY_STRUCT || rk == TY_UNION) &&
      QualType_compatible(lt, rt))
    return ASSIGN_COMPATIBLE;
  return ASSIGN_INCOMPATIBLE;
}

// ---------------------------------------------------------------------------------------------
// The diagnostics

/// What Clang's ConversionFixItGenerator suggests for a conversion between a pointer and what it
/// points to, which ends the text of the diagnostic.
typedef enum ConversionFix {
  /// Nothing.
  FIX_NONE,
  /// `; dereference with *`.
  FIX_DEREFERENCE,
  /// `; take the address with &`.
  FIX_TAKE_ADDRESS,
  /// `; remove *`.
  FIX_REMOVE_DEREFERENCE,
  /// `; remove &`.
  FIX_REMOVE_TAKE_ADDRESS,
} ConversionFix;

/// \param a The qualifiers of a type.
/// \param b The qualifiers of another type.
/// \return whether \p a has all of \p b.
static bool atLeastAsQualified(unsigned a, unsigned b) {
  return (a & b) == b;
}

/// Clang's compareTypesSimple(): whether \p from converts to \p to without a conversion of its
/// value, as the suggestion needs it.
///
/// \param from A canonical type.
/// \param to A canonical type.
/// \return whether it does.
static bool convertsSimply(QualType from, QualType to) {
  if (!atLeastAsQualified(QualType_elementQuals(to), QualType_elementQuals(from)))
    return false;
  if (QualType_kind(from) == TY_POINTER && QualType_kind(to) == TY_POINTER) {
    from = PointerType_pointee(from);
    to = PointerType_pointee(to);
  }
  return QualType_isSameUnqualified(from, to) &&
      atLeastAsQualified(QualType_elementQuals(to), QualType_elementQuals(from));
}

/// Whether a value of type \p from converts implicitly to \p to as overload resolution in C sees
/// it (Clang's TryCopyInitialization() check of a candidate's suggestion): arithmetic types, or
/// what the assignment conversion allows, incompatible pointers included.
///
/// \param s The state.
/// \param from A canonical type.
/// \param to A canonical type.
/// \return whether it does.
static bool convertsImplicitly(Sema *s, QualType from, QualType to) {
  // An atomic object converts as the value read from it, to the value a parameter holds.
  from = QualType_valueType(from);
  to = QualType_valueType(to);
  if (QualType_isArithmeticType(from) && QualType_isArithmeticType(to))
    return true;
  CastKind kind;
  switch (Sema_assignmentConstraints(s, to, from, &kind)) {
  case ASSIGN_COMPATIBLE:
  case ASSIGN_DISCARDS_QUALIFIERS:
  case ASSIGN_INCOMPATIBLE_POINTER:
  case ASSIGN_INCOMPATIBLE_POINTER_SIGN:
    return true;
  default:
    return false;
  }
}

/// \param e An expression.
/// \return \p e with its implicit conversions looked through (not its parentheses).
static const Expr *ignoreImpCasts(const Expr *e) {
  while (e->kind == EXPR_IMPLICIT_CAST)
    e = e->u.cast.operand;
  return e;
}

/// \param e An expression.
/// \param op A unary operator.
/// \return whether \p e is \p op.
static bool isUnary(const Expr *e, ExprOp op) {
  return e->kind == EXPR_UNARY && e->u.unary.op == op;
}

/// Clang's ConversionFixItGenerator::tryToFixConversion(), for the text only.
///
/// \param s The state.
/// \param full The value converted.
/// \param fromType Its type, as the diagnostic names it.
/// \param toType The type it is converted to.
/// \param loose Whether a type that converts implicitly suits (see convertsImplicitly()), as
///   for a candidate of overload resolution, rather than only the same type.
/// \return the suggestion.
static ConversionFix
fixConversion(Sema *s, const Expr *full, QualType fromType, QualType toType, bool loose) {
  const Expr *e = ignoreImpCasts(full);
  QualType from = QualType_canonical(fromType), to = QualType_canonical(toType);
  if (QualType_kind(from) == TY_POINTER &&
      (loose ? convertsImplicitly(s, QualType_unqualified(PointerType_pointee(from)), to)
             : convertsSimply(PointerType_pointee(from), to))) {
    const Expr *inner = Expr_ignoreParens(e);
    while (inner->kind == EXPR_CAST || inner->kind == EXPR_IMPLICIT_CAST)
      inner = Expr_ignoreParens(inner->u.cast.operand);
    if (Sema_isNullPointerConstant(s, inner))
      return FIX_NONE;
    return isUnary(e, EXPR_OP_ADDR) ? FIX_REMOVE_TAKE_ADDRESS : FIX_DEREFERENCE;
  }
  if (QualType_kind(to) == TY_POINTER) {
    // Only the address of an lvalue, not of a bit-field, nor of a pointer for a `void *`.
    if (e->category != VALUE_LVALUE || Expr_refersToBitField(e))
      return FIX_NONE;
    if (QualType_kind(from) == TY_POINTER && QualType_kind(PointerType_pointee(to)) == TY_VOID)
      return FIX_NONE;
    QualType address = Sema_pointerTo(s, from);
    if (loose ? convertsImplicitly(s, address, to) : convertsSimply(address, to))
      return isUnary(e, EXPR_OP_DEREF) ? FIX_REMOVE_DEREFERENCE : FIX_TAKE_ADDRESS;
  }
  return FIX_NONE;
}

/// \param t A type.
/// \return whether what it points to, or its element, is the plain `char` type.
static bool pointsToPlainChar(QualType t) {
  TypeKind k = QualType_kind(t);
  if (k == TY_POINTER)
    return QualType_kind(PointerType_pointee(t)) == TY_CHAR;
  if (k == TY_ARRAY)
    return QualType_kind(ArrayType_element(t)) == TY_CHAR;
  return false;
}

/// Append the text of a type of an assignment conversion to \p out: \p t quoted, or for an
/// overload set Clang's `'<overloaded function type>'`.
///
/// \param out Receives the text.
/// \param t The type.
/// \param overloaded Whether it is the type of a reference to an overload set.
static void appendType(StringBuffer *out, QualType t, bool overloaded) {
  if (overloaded)
    StringBuffer_append(out, "'<overloaded function type>'");
  else
    QualType_printQuoted(t, out);
}

/// Report the result of an assignment conversion that is not ASSIGN_COMPATIBLE, as Clang's
/// DiagnoseAssignmentResult() does, with the note at the parameter of an argument and \p extra
/// notes after it.
///
/// \param s The state.
/// \param result The result.
/// \param site Where the conversion is.
/// \param dst The type converted to.
/// \param src The type of the value, as written (before its conversions).
/// \param srcExpr The value.
/// \param overloaded Whether the value is a reference to an overload set.
/// \param extra Notes to add (may be NULL if \p extraCount is 0).
/// \param extraCount Their number.
/// \return false if it is an error that makes the conversion invalid.
static bool diagnoseAssignment(
    Sema *s,
    AssignResult result,
    const AssignSite *site,
    QualType dst,
    QualType src,
    const Expr *srcExpr,
    bool overloaded,
    const DiagnosticInfo *extra,
    unsigned extraCount) {
  const char *prefix = "";
  WarningID id = WARN_NONE;
  bool fix = false;
  switch (result) {
  case ASSIGN_COMPATIBLE:
    return true;
  case ASSIGN_POINTER_TO_INT:
    prefix = "incompatible pointer to integer conversion ";
    id = WARN_INT_CONVERSION;
    fix = true;
    break;
  case ASSIGN_INT_TO_POINTER:
    prefix = "incompatible integer to pointer conversion ";
    id = WARN_INT_CONVERSION;
    fix = true;
    break;
  case ASSIGN_INCOMPATIBLE_FUNCTION_POINTER:
    prefix = "incompatible function pointer types ";
    id = WARN_INCOMPATIBLE_FUNCTION_POINTER_TYPES;
    fix = true;
    break;
  case ASSIGN_INCOMPATIBLE_POINTER:
    prefix = "incompatible pointer types ";
    id = WARN_INCOMPATIBLE_POINTER_TYPES;
    fix = true;
    break;
  case ASSIGN_INCOMPATIBLE_POINTER_SIGN:
    id = WARN_POINTER_SIGN;
    break;
  case ASSIGN_FUNCTION_VOID_POINTER:
    id = WARN_VOID_FUNCTION_POINTER_CONVERSION;
    break;
  case ASSIGN_DISCARDS_QUALIFIERS:
  case ASSIGN_NESTED_QUALIFIERS:
    id = WARN_DISCARDS_QUALIFIERS;
    break;
  case ASSIGN_INT_TO_BLOCK_POINTER:
    prefix = "invalid block pointer conversion ";
    break;
  case ASSIGN_INCOMPATIBLE_BLOCK_POINTER:
    prefix = "incompatible block pointer types ";
    break;
  case ASSIGN_INCOMPATIBLE:
    fix = true;
    break;
  }
  bool incompatible = result == ASSIGN_INCOMPATIBLE;
  // The value is named first when it is passed or returned, the object when one is assigned or
  // initialized.
  bool passing = site->context == ASSIGN_PASSING;
  bool sourceFirst = passing || site->context == ASSIGN_RETURNING;
  QualType first = sourceFirst ? src : dst, second = sourceFirst ? dst : src;
  bool firstOverloaded = sourceFirst && overloaded, secondOverloaded = !sourceFirst && overloaded;
  StringBuffer msg;
  StringBuffer_init(&msg);
  StringBuffer_append(&msg, prefix);
  switch (site->context) {
  case ASSIGN_ASSIGNING:
    StringBuffer_append(&msg, "assigning to ");
    appendType(&msg, first, firstOverloaded);
    StringBuffer_append(&msg, incompatible ? " from incompatible type " : " from ");
    break;
  case ASSIGN_PASSING:
    StringBuffer_append(&msg, "passing ");
    appendType(&msg, first, firstOverloaded);
    StringBuffer_append(
        &msg, incompatible ? " to parameter of incompatible type " : " to parameter of type ");
    break;
  case ASSIGN_INITIALIZING:
    StringBuffer_append(&msg, "initializing ");
    appendType(&msg, first, firstOverloaded);
    StringBuffer_append(
        &msg,
        incompatible ? " with an expression of incompatible type "
                     : " with an expression of type ");
    break;
  case ASSIGN_RETURNING:
    StringBuffer_append(&msg, "returning ");
    appendType(&msg, first, firstOverloaded);
    StringBuffer_append(
        &msg,
        incompatible ? " from a function with incompatible result type "
                     : " from a function with result type ");
    break;
  }
  appendType(&msg, second, secondOverloaded);
  switch (result) {
  case ASSIGN_INCOMPATIBLE_POINTER_SIGN:
    StringBuffer_append(
        &msg,
        pointsToPlainChar(first) || pointsToPlainChar(second)
            ? " converts between pointers to integer types where one is of the unique plain "
              "'char' type and the other is not"
            : " converts between pointers to integer types with different sign");
    break;
  case ASSIGN_FUNCTION_VOID_POINTER:
    StringBuffer_append(&msg, " converts between void pointer and function pointer");
    break;
  case ASSIGN_DISCARDS_QUALIFIERS:
    StringBuffer_append(&msg, " discards qualifiers");
    break;
  case ASSIGN_NESTED_QUALIFIERS:
    StringBuffer_append(&msg, " discards qualifiers in nested pointer types");
    break;
  default:
    break;
  }
  if (fix && !overloaded) {
    static const char *const fixText[] = {
        [FIX_NONE] = "",
        [FIX_DEREFERENCE] = "; dereference with *",
        [FIX_TAKE_ADDRESS] = "; take the address with &",
        [FIX_REMOVE_DEREFERENCE] = "; remove *",
        [FIX_REMOVE_TAKE_ADDRESS] = "; remove &",
    };
    StringBuffer_append(&msg, fixText[fixConversion(s, srcExpr, src, dst, false)]);
  }
  DiagnosticInfo *notes = xmalloc((extraCount + 1) * sizeof(DiagnosticInfo));
  unsigned count = 0;
  StringBuffer noteText;
  StringBuffer_init(&noteText);
  if (passing && site->paramLoc) {
    if (site->paramName) {
      StringBuffer_appendSprintf(
          &noteText, "passing argument to parameter '%s' here", site->paramName);
    } else {
      StringBuffer_append(&noteText, "passing argument to parameter here");
    }
    notes[count++] = (DiagnosticInfo){
        .kind = DIAG_KIND_NOTE, .message = noteText.data, .primaryLoc = site->paramLoc};
  }
  for (unsigned i = 0; i < extraCount; ++i)
    notes[count++] = extra[i];
  Sema_reportWithNotes(s, id, site->loc, msg.data, notes, count);
  free(notes);
  StringBuffer_done(&noteText);
  StringBuffer_done(&msg);
  return id != WARN_NONE;
}

// ---------------------------------------------------------------------------------------------
// Overload sets resolved by their target type

/// \param n A number from 1.
/// \return its English ordinal suffix: "st", "nd", "rd" or "th".
static const char *ordinalSuffix(unsigned n) {
  if (n % 100 >= 11 && n % 100 <= 13)
    return "th";
  switch (n % 10) {
  case 1:
    return "st";
  case 2:
    return "nd";
  case 3:
    return "rd";
  default:
    return "th";
  }
}

/// Append to \p out Clang's note about a candidate whose type is not the target's (its
/// note_ovl_candidate with HandleFunctionTypeMismatch()): `candidate function`, then `has
/// different number of parameters (expected 1 but has 2)`, `has type mismatch at 1st parameter
/// (expected 'int' but has 'double')` or `has different return type ('float' expected but has
/// 'int')`.
///
/// \param out Receives the text.
/// \param target The target function type, or a NULL type if the target is not a pointer to a
///   function.
/// \param fn The candidate's function type.
static void candidateMismatch(StringBuffer *out, QualType target, QualType fn) {
  StringBuffer_append(out, "candidate function");
  if (!target.type || !FunctionType_isPrototyped(target) || !FunctionType_isPrototyped(fn))
    return;
  size_t n = FunctionType_paramCount(target), m = FunctionType_paramCount(fn);
  if (n != m) {
    StringBuffer_appendSprintf(
        out, " has different number of parameters (expected %zu but has %zu)", n, m);
    return;
  }
  for (size_t i = 0; i < n; ++i) {
    QualType a = FunctionType_param(target, i), b = FunctionType_param(fn, i);
    if (!QualType_isSame(QualType_unqualified(a), QualType_unqualified(b))) {
      StringBuffer_appendSprintf(
          out, " has type mismatch at %zu%s parameter (expected ", i + 1, ordinalSuffix(i + 1));
      QualType_printQuoted(a, out);
      StringBuffer_append(out, " but has ");
      QualType_printQuoted(b, out);
      StringBuffer_append(out, ")");
      return;
    }
  }
  QualType ra = FunctionType_return(target), rb = FunctionType_return(fn);
  if (!QualType_isSame(ra, rb)) {
    StringBuffer_append(out, " has different return type (");
    QualType_printQuoted(ra, out);
    StringBuffer_append(out, " expected but has ");
    QualType_printQuoted(rb, out);
    StringBuffer_append(out, ")");
  }
}

/// Convert a reference to an overload set (under parentheses, or the operand of `&`) to \p to,
/// as Clang's ResolveAddressOfOverloadedFunction() selects the member: the one whose function
/// type is the type \p to points to, or that type with the attribute `noreturn`. Without one,
/// Clang's error, `initializing 'T' with an expression of incompatible type '<overloaded function
/// type>'`, with a note at each candidate.
///
/// \param s The state.
/// \param to The target type.
/// \param from The reference.
/// \param ovl The reference to the set in it.
/// \param site Where the conversion is.
/// \return the reference to the member, converted to a pointer; NULL after the error.
static Expr *
resolveOverloadByTarget(Sema *s, QualType to, Expr *from, const Expr *ovl, const AssignSite *site) {
  QualType target = {NULL, 0};
  if (QualType_kind(to) == TY_POINTER && QualType_kind(PointerType_pointee(to)) == TY_FUNCTION)
    target = PointerType_pointee(to);
  Decl **cands;
  size_t n = Sema_overloadCandidates(ovl->u.declRef.decl, &cands);
  Decl *d = NULL;
  for (size_t i = 0; target.type && i < n && !d; ++i) {
    QualType fn = cands[i]->type;
    if (!Type_isNoReturn(target.type))
      fn = TypeTable_withNoReturn(s->types, fn, false);
    if (QualType_isSame(fn, target))
      d = cands[i];
  }
  if (d) {
    free(cands);
    Expr *ref = Sema_referToChosen(s, from, d);
    return ref ? Sema_defaultConversion(s, ref) : NULL;
  }
  DiagnosticInfo *notes = xmalloc((n ? n : 1) * sizeof(DiagnosticInfo));
  StringBuffer *texts = xmalloc((n ? n : 1) * sizeof(StringBuffer));
  for (size_t i = 0; i < n; ++i) {
    StringBuffer_init(&texts[i]);
    candidateMismatch(&texts[i], target, cands[i]->type);
    notes[i] = (DiagnosticInfo){
        .kind = DIAG_KIND_NOTE, .message = texts[i].data, .primaryLoc = cands[i]->nameRange.start};
  }
  diagnoseAssignment(s, ASSIGN_INCOMPATIBLE, site, to, to, from, true, notes, (unsigned)n);
  for (size_t i = 0; i < n; ++i)
    StringBuffer_done(&texts[i]);
  free(texts);
  free(notes);
  free(cands);
  return NULL;
}

// ---------------------------------------------------------------------------------------------
// The conversion

/// Convert the value of an assignment conversion that was checked. The value of an object of
/// atomic type is converted to the type it holds first, as for an object of that type; but the
/// conversions that Clang only accepts with a diagnostic are, as in Clang, one conversion to the
/// atomic type.
///
/// \param s The state.
/// \param from The value, after its default conversions.
/// \param to The type to convert it to.
/// \param result What Sema_assignmentConstraints() gave.
/// \param kind The kind of the conversion it gave.
/// \return the value converted to \p to.
static Expr *convertAssigned(Sema *s, Expr *from, QualType to, AssignResult result, CastKind kind) {
  QualType value = QualType_valueType(to);
  if (result != ASSIGN_COMPATIBLE)
    return Sema_implicitCast(s, from, to, kind);
  if (QualType_isArithmeticType(value) && QualType_isArithmeticType(from->type) &&
      !QualType_isSame(from->type, value))
    kind = Sema_prepareScalarCast(s, &from, value);
  return Sema_implicitStore(s, from, to, kind);
}

/// Clang's CheckTransparentUnionArgumentConstraints(): an argument of a parameter of a
/// transparent union type initializes the first member that takes it: a pointer member a null
/// pointer constant or a `void *`, any member a value its assignment constraints accept. The value
/// is converted to the type of the member with its qualifiers.
///
/// \param s The state.
/// \param to The parameter's type, a transparent union.
/// \param from The argument, converted (see Sema_defaultConversion()).
/// \return the union, or NULL if no member takes the argument.
static Expr *transparentUnionArgument(Sema *s, QualType to, Expr *from) {
  size_t count = RecordType_memberCount(to);
  for (size_t i = 0; i < count; ++i) {
    QualType mt = RecordType_member(to, i)->type;
    Expr *converted = NULL;
    if (QualType_kind(mt) == TY_POINTER) {
      if (QualType_kind(from->type) == TY_POINTER &&
          QualType_kind(PointerType_pointee(from->type)) == TY_VOID)
        converted = Sema_implicitCast(s, from, mt, CAST_BITCAST);
      else if (Sema_isNullPointerConstant(s, from))
        converted = Sema_implicitCast(s, from, mt, CAST_NULL_TO_POINTER);
    }
    CastKind kind;
    if (!converted && Sema_assignmentConstraints(s, mt, from->type, &kind) == ASSIGN_COMPATIBLE) {
      converted = convertAssigned(s, from, mt, ASSIGN_COMPATIBLE, kind);
    }
    if (converted) {
      Expr *u = Expr_create(
          s->cur, EXPR_TRANSPARENT_UNION, QualType_unqualified(to), from->range, from->range.start);
      u->u.unionArg.operand = converted;
      u->u.unionArg.memberIndex = i;
      return Sema_finishExpr(u);
    }
  }
  return NULL;
}

Expr *Sema_checkAssignment(Sema *s, QualType to, Expr *from, const AssignSite *site) {
  if (Expr_isUnchecked(from))
    return from;
  QualType src = from->type;
  const Expr *ovl = Sema_overloadPlaceholder(from);
  Expr *original = from;
  if (ovl) {
    from = resolveOverloadByTarget(s, to, from, ovl, site);
    if (!from)
      return NULL;
    src = from->type;
  } else {
    from = Sema_defaultConversion(s, from);
    if (!from)
      return NULL;
  }
  QualType dst = QualType_unqualified(to);
  TypeKind dk = QualType_kind(QualType_valueType(to));
  // A null pointer constant becomes any pointer, an atomic one too, in one conversion, which alone
  // Clang makes to the qualified type, but for a member of a transparent union.
  if (dk == TY_POINTER || dk == TY_BLOCK_POINTER) {
    NullPointerKind npk = Sema_nullPointerKind(s, from);
    if (npk != NULL_POINTER_NONE) {
      if (npk == NULL_POINTER_ZERO_EXPRESSION && QualType_kind(from->type) != TY_POINTER &&
          s->context.kind != EVAL_UNEVALUATED) {
        Sema_warning(
            s,
            Sema_exprLoc(from),
            WARN_NON_LITERAL_NULL_CONVERSION,
            "expression which evaluates to zero treated as a null pointer constant of type %T",
            to);
      }
      return Sema_implicitCast(s, from, to, CAST_NULL_TO_POINTER);
    }
  }
  CastKind kind;
  AssignResult result = Sema_assignmentConstraints(s, dst, from->type, &kind);
  if (result != ASSIGN_COMPATIBLE && site->context == ASSIGN_PASSING &&
      QualType_kind(dst) == TY_UNION && RecordType_isTransparentUnion(dst)) {
    Expr *u = transparentUnionArgument(s, to, from);
    if (u)
      return u;
  }
  if (!diagnoseAssignment(s, result, site, to, src, ovl ? from : original, false, NULL, 0))
    return NULL;
  return convertAssigned(s, from, dst, result, kind);
}

const char *Sema_argumentFixText(Sema *s, const Expr *arg, QualType from, QualType to) {
  switch (fixConversion(s, arg, from, to, true)) {
  case FIX_DEREFERENCE:
    return "; dereference the argument with *";
  case FIX_TAKE_ADDRESS:
    return "; take the address of the argument with &";
  case FIX_REMOVE_DEREFERENCE:
    return "; remove *";
  case FIX_REMOVE_TAKE_ADDRESS:
    return "; remove &";
  default:
    return "";
  }
}

// ---------------------------------------------------------------------------------------------
// Assignments

/// \param s The state.
/// \param loc A location.
/// \return whether \p loc is in a macro expansion.
static bool inMacro(Sema *s, SMLoc loc) {
  SourceExpansionInfo info;
  return SourceMgr_getExpansionInfo(s->sm, loc, &info);
}

/// Clang's warning for `x =- 1`, where `-=` may have been meant: the right operand of `=` (under
/// one implicit conversion) is unary `+` or `-` written right after the `=`, with a space after
/// it (`x =-1` is quiet), outside macros: `use of unary operator that may be intended as compound
/// assignment (-=)`.
///
/// \param s The state.
/// \param opLoc The `=`.
/// \param rhs The right operand, before its conversion.
static void warnNotCompoundAssign(Sema *s, SMLoc opLoc, const Expr *rhs) {
  if (rhs->kind == EXPR_IMPLICIT_CAST)
    rhs = rhs->u.cast.operand;
  if (rhs->kind != EXPR_UNARY ||
      (rhs->u.unary.op != EXPR_OP_PLUS && rhs->u.unary.op != EXPR_OP_MINUS))
    return;
  SMLoc uop = rhs->loc, sub = rhs->u.unary.operand->range.start;
  if (inMacro(s, opLoc) || inMacro(s, uop) || inMacro(s, sub) || uop != opLoc + 1 ||
      sub == opLoc + 2)
    return;
  SourceMgr_reportWarning(
      s->sm,
      opLoc,
      WARN_NOT_COMPOUND_ASSIGN,
      "use of unary operator that may be intended as compound assignment (%s=)",
      rhs->u.unary.op == EXPR_OP_PLUS ? "+" : "-");
}

/// Sema_actOnAssign() for two operands.
///
/// \param s The state.
/// \param op The operator.
/// \param opLoc Where it is.
/// \param lhs The left operand.
/// \param rhs The right operand.
/// \return the node, or NULL after an error.
static Expr *checkedAssign(Sema *s, ExprOp op, SMLoc opLoc, Expr *lhs, Expr *rhs) {
  if (Expr_isUnchecked(lhs) || Expr_isUnchecked(rhs))
    return Sema_uncheckedAssign(s, op, opLoc, lhs, rhs);
  if (!Sema_checkUnevaluatedOperand(s, lhs))
    return NULL;
  // The type of the value the object gets (C11 6.5.16p3), of an atomic object the type it holds.
  QualType type = QualType_valueType(lhs->type);
  QualType computeType = {NULL, 0};
  AssignSite site = {ASSIGN_ASSIGNING, opLoc, NULL, NULL};
  if (op == EXPR_OP_ASSIGN) {
    Sema_noteModifiedParam(lhs);
    if (!Sema_checkModifiableLvalue(s, lhs, opLoc))
      return NULL;
    warnNotCompoundAssign(s, opLoc, rhs);
    rhs = Sema_checkAssignment(s, lhs->type, rhs, &site);
    if (!rhs)
      return NULL;
  } else {
    // The value of the left operand, converted as the binary operator converts it, gives the
    // type of the operation; the node keeps the left operand itself. The operands are checked
    // before the left one is found modifiable, as in Clang, which reads it for a shift alone, and
    // converts it first only there: an array is no operand of the others, as it is.
    Expr *value;
    if (op == EXPR_OP_SHL_ASSIGN || op == EXPR_OP_SHR_ASSIGN) {
      value = Sema_usualUnaryConversion(s, lhs);
      rhs = value ? Sema_usualUnaryConversion(s, rhs) : NULL;
    } else {
      rhs = Sema_usualUnaryConversion(s, rhs);
      value = QualType_kind(lhs->type) == TY_ARRAY
          ? lhs
          : Sema_promoteOperand(s, Sema_unreadConversion(s, lhs));
    }
    if (!value || !rhs)
      return NULL;
    computeType = Sema_checkCompoundOperands(s, ExprOp_compoundBinary(op), opLoc, &value, &rhs);
    if (!computeType.type || !Sema_checkModifiableLvalue(s, lhs, opLoc))
      return NULL;
    CastKind kind;
    AssignResult result = Sema_assignmentConstraints(s, lhs->type, computeType, &kind);
    if (!diagnoseAssignment(s, result, &site, lhs->type, computeType, rhs, false, NULL, 0))
      return NULL;
  }
  Sema_warnNullDereference(s, lhs);
  Expr *e = Expr_create(s->cur, EXPR_ASSIGN, type, Sema_spanning(lhs, rhs), opLoc);
  e->u.assign.op = op;
  e->u.assign.lhs = lhs;
  e->u.assign.rhs = rhs;
  e->u.assign.computeType = computeType;
  Sema_checkArrayAccess(s, lhs);
  Sema_checkArrayAccess(s, rhs);
  return Sema_finishExpr(e);
}

Expr *Sema_actOnAssign(Sema *s, ExprOp op, SMLoc opLoc, Expr *lhs, Expr *rhs) {
  if (!lhs || !rhs)
    return NULL;
  Expr *e = checkedAssign(s, op, opLoc, lhs, rhs);
  return e ? e : Sema_recoveryOver(s, (Expr *[]){lhs, rhs}, 2);
}
