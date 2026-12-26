/// \file SemaExprCall.c
/// Calls (C11 6.5.2.2) with Clang 18's diagnostics: the called expression, its return type
/// complete, the number of the arguments against the prototype, each argument converted to its
/// parameter by the assignment conversion (see Sema_checkAssignment()) with the note at the
/// parameter, the default argument promotions of the others, calls to functions without a
/// prototype; and the overload sets of the `overloadable` functions, the member a call calls chosen
/// by the implicit conversions of its arguments as Clang ranks them in C.

#include "SemaExprInternal.h"
#include "SemaTag.h"

#include "StringBuffer.h"
#include "UintptrVoidTable.h"
#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

// ---------------------------------------------------------------------------------------------
// Overload sets

size_t Sema_overloadCandidates(Decl *d, Decl ***out) {
  size_t n = 0, capacity = 8;
  Decl **cands = xmalloc(capacity * sizeof(Decl *));
  // Each entity once, by its first declaration: the latest declaration of it the chain meets.
  UintptrVoidTable seen;
  UintptrVoidTable_init(&seen);
  for (Decl *c = d; c && c->kind == DECL_FUNCTION; c = c->shadowed) {
    bool inserted;
    UintptrVoidTable_insertKey(&seen, (uintptr_t)c->first, &inserted);
    if (!inserted)
      continue;
    if (n == capacity) {
      capacity *= 2;
      cands = xrealloc(cands, capacity * sizeof(Decl *));
    }
    cands[n++] = c;
  }
  UintptrVoidTable_done(&seen);
  *out = cands;
  return n;
}

bool Sema_isOverloadSet(const Decl *d) {
  if (!d->overloadSet)
    return false;
  for (const Decl *c = d->shadowed; c && c->kind == DECL_FUNCTION; c = c->shadowed) {
    if (c->first != d->first)
      return true;
  }
  return false;
}

void Sema_reportUnresolvedOverload(Sema *s, const Expr *e, SMLoc loc) {
  SourceMgr_reportError(
      s->sm,
      loc,
      "reference to overloaded function could not be resolved; did you mean to call it?");
  Decl **cands;
  size_t n = e->u.declRef.decl ? Sema_overloadCandidates(e->u.declRef.decl, &cands) : 0;
  for (size_t i = 0; i < n; ++i)
    SourceMgr_reportNote(s->sm, cands[i]->nameRange.start, "possible target for call");
  if (e->u.declRef.decl)
    free(cands);
}

/// The ranks of the implicit conversion of an argument to a parameter, from the best, as Clang
/// ranks them in C (its ImplicitConversionRank, the conversions C alone allows last).
typedef enum ConversionRank {
  /// The same type, a decay, or a qualification conversion (see isQualificationConversion()).
  RANK_EXACT,
  /// An integer promotion, `float` to `double`, `float` or `double` to `long double`.
  RANK_PROMOTION,
  /// Any other conversion of arithmetic values, a pointer to `void *` or `_Bool`, a null pointer
  /// constant to a pointer.
  RANK_CONVERSION,
  /// A conversion C's assignment allows that is none of those (`void *` to `int *`).
  RANK_C_ONLY,
  /// An incompatible pointer, or one that loses qualifiers: viable, but worse than any
  /// candidate without such a conversion.
  RANK_INCOMPATIBLE_POINTER,
  /// An argument passed to the `...` of a variadic candidate.
  RANK_ELLIPSIS,
  /// No conversion: the candidate is not viable.
  RANK_NONE,
} ConversionRank;

/// The conversion between the decay of an argument and the qualifications that end an implicit
/// conversion (Clang's Second of a StandardConversionSequence), as far as the ranking of two
/// conversions of the same argument tells them apart.
typedef enum SecondConversion {
  /// None.
  SECOND_IDENTITY,
  /// A pointer conversion: a null pointer constant to a pointer, a pointer to `void *`, a pointer
  /// to a pointer to a compatible type.
  SECOND_POINTER,
  /// Any other.
  SECOND_OTHER,
} SecondConversion;

/// The implicit conversion of an argument for one candidate.
typedef struct ArgConversion {
  /// Its rank.
  ConversionRank rank;
  /// Whether it converts a pointer to `_Bool`, which is worse than another conversion of its
  /// rank.
  bool pointerToBool;
  /// The conversion before the qualifications.
  SecondConversion second;
  /// Whether it ends in a qualification conversion (Clang's ICK_Qualification): qualifiers
  /// added to the type pointed to, at one level or more.
  bool qualification;
  /// Whether it converts a pointer to a pointer to `void`, which is worse than another
  /// conversion of its rank (Clang's isPointerConversionToVoidPointer()).
  bool toVoidPointer;
  /// Whether it converts a string literal to a pointer to unqualified characters, which Clang
  /// ranks as a qualification conversion that is never preferred to another
  /// (DeprecatedStringLiteralToCharPtr).
  bool stringToCharPointer;
  /// The type converted to after the pointer conversion, before the qualifications: the
  /// argument's or the parameter's type (Clang's ToType(1)), canonical and unqualified; for a
  /// conversion to `void *` the argument's pointee qualifiers kept, as Clang builds it.
  QualType middle;
  /// The parameter's type, canonical and unqualified.
  QualType target;
} ArgConversion;

/// Clang's IsQualificationConversion() (C++'s rules, which Clang's overload resolution applies in
/// C): \p from and \p to, unwrapped together through pointers and through arrays of the same
/// bound, differ only by qualifiers \p to adds at levels below the top, every level above one
/// that adds some having `const` in \p to.
///
/// \param from A type.
/// \param to Another.
/// \return whether \p from converts to \p to by a qualification conversion.
static bool isQualificationConversion(QualType from, QualType to) {
  from = QualType_unqualified(QualType_canonical(from));
  to = QualType_unqualified(QualType_canonical(to));
  if (QualType_isSame(from, to))
    return false;
  bool previousConst = true, unwrapped = false;
  for (;;) {
    // The qualifiers of the level unwrapped: of the type pointed to; none for the element of an
    // array, whose qualifiers Clang's canonical types put on the array.
    unsigned fq = 0, tq = 0;
    TypeKind fk = QualType_kind(from), tk = QualType_kind(to);
    if (fk == TY_POINTER && tk == TY_POINTER) {
      from = PointerType_pointee(from);
      to = PointerType_pointee(to);
      fq = QualType_elementQuals(from);
      tq = QualType_elementQuals(to);
    } else if (
        fk == TY_ARRAY && tk == TY_ARRAY && ArrayType_bound(from) == ArrayType_bound(to) &&
        (ArrayType_bound(from) == ARRAY_BOUND_CONSTANT ||
         ArrayType_bound(from) == ARRAY_BOUND_UNKNOWN) &&
        ArrayType_size(from) == ArrayType_size(to)) {
      from = ArrayType_element(from);
      to = ArrayType_element(to);
    } else {
      break;
    }
    if ((tq & fq) != fq || (fq != tq && !previousConst))
      return false;
    previousConst = previousConst && (tq & QUAL_CONST);
    unwrapped = true;
  }
  return unwrapped && QualType_isSame(QualType_unqualified(from), QualType_unqualified(to));
}

/// \param arg The argument, converted (see Sema_defaultConversion()).
/// \param param The parameter's type, canonical and unqualified.
/// \return whether \p arg is a string literal that Clang's overload resolution converts to
///   \p param, a pointer to unqualified characters, by a qualification conversion
///   (IsStringLiteralToNonConstPointerConversion()): an ordinary literal to `char *`, a wide one
///   to a pointer to a type compatible with `wchar_t`.
static bool isStringToCharPointer(const Expr *arg, QualType param) {
  const Expr *e = Expr_ignoreParens(arg);
  if (e->kind != EXPR_IMPLICIT_CAST || e->u.cast.castKind != CAST_ARRAY_TO_POINTER_DECAY)
    return false;
  e = Expr_ignoreParens(e->u.cast.operand);
  if (e->kind != EXPR_STRING_LITERAL || QualType_kind(param) != TY_POINTER)
    return false;
  QualType pointee = PointerType_pointee(param);
  if (QualType_quals(pointee))
    return false;
  switch (e->u.string.encoding) {
  case LITERAL_ENCODING_ORDINARY:
    return QualType_kind(pointee) == TY_CHAR;
  case LITERAL_ENCODING_WIDE:
    return QualType_compatible(pointee, ArrayType_element(e->type));
  default:
    return false;
  }
}

/// \param s The state.
/// \param arg The argument, converted (see Sema_defaultConversion()).
/// \param param The parameter's type.
/// \return the implicit conversion of \p arg to \p param (Clang's IsStandardConversion() in an
///   overload resolution in C); to an atomic type, that to the type it holds, as in Clang's
///   tryAtomicConversion().
static ArgConversion argConversion(Sema *s, const Expr *arg, QualType param) {
  ArgConversion c;
  memset(&c, 0, sizeof(c));
  c.rank = RANK_NONE;
  QualType a = QualType_unqualified(QualType_canonical(arg->type));
  QualType p = QualType_unqualified(QualType_canonical(QualType_valueType(param)));
  c.middle = a;
  c.target = p;
  TypeKind ak = QualType_kind(a), pk = QualType_kind(p);
  if (QualType_isSame(a, p)) {
    c.rank = RANK_EXACT;
    if (isStringToCharPointer(arg, p)) {
      c.qualification = true;
      c.stringToCharPointer = true;
    }
    return c;
  }
  if ((pk == TY_POINTER || pk == TY_BLOCK_POINTER) && Sema_isNullPointerConstant(s, arg)) {
    // Before the qualifiers: `(void *)0` to `const void *` too is a pointer conversion.
    c.rank = RANK_CONVERSION;
    c.second = SECOND_POINTER;
    c.middle = p;
    c.toVoidPointer =
        ak == TY_POINTER && pk == TY_POINTER && QualType_kind(PointerType_pointee(p)) == TY_VOID;
    return c;
  }
  if (ak == TY_POINTER && pk == TY_POINTER) {
    if (isQualificationConversion(a, p)) {
      c.rank = RANK_EXACT;
      c.qualification = true;
      return c;
    }
    QualType ap = PointerType_pointee(a), pp = PointerType_pointee(p);
    unsigned aq = QualType_elementQuals(ap), pq = QualType_quals(pp);
    if ((pq & aq) == aq && QualType_kind(pp) == TY_VOID && QualType_kind(ap) != TY_FUNCTION) {
      // To a pointer to `void` qualified as the argument's pointee, then the qualifiers.
      c.rank = RANK_CONVERSION;
      c.second = SECOND_POINTER;
      c.toVoidPointer = true;
      c.qualification = pq != aq;
      c.middle =
          TypeTable_pointer(s->types, QualType_withQuals(TypeTable_builtin(s->types, TY_VOID), aq));
      return c;
    }
  }
  if (QualType_isArithmeticType(a) && QualType_isArithmeticType(p)) {
    c.second = SECOND_OTHER;
    if (QualType_isIntegerType(a) && QualType_isIntegerType(p) && pk != TY_BOOL) {
      // As Clang's IsIntegralPromotion(), which takes the promoted type of an enumeration before it
      // looks at the width of a bit-field, unlike the promotions of operands.
      const RecordMember *bf = ak == TY_ENUM ? NULL : Expr_sourceBitField(arg);
      QualType promoted = bf && bf->bitWidth > 0
          ? TypeTable_promoteBitField(s->types, a, (unsigned)bf->bitWidth)
          : TypeTable_promote(s->types, a);
      if (!QualType_isSame(promoted, a) && QualType_isSame(promoted, p)) {
        c.rank = RANK_PROMOTION;
        return c;
      }
    }
    if ((ak == TY_FLOAT && (pk == TY_DOUBLE || pk == TY_LDOUBLE)) ||
        (ak == TY_DOUBLE && pk == TY_LDOUBLE)) {
      c.rank = RANK_PROMOTION;
      return c;
    }
    c.rank = RANK_CONVERSION;
    return c;
  }
  c.second = SECOND_OTHER;
  if (pk == TY_BOOL && (ak == TY_POINTER || ak == TY_BLOCK_POINTER)) {
    c.rank = RANK_CONVERSION;
    c.pointerToBool = true;
    return c;
  }
  if (QualType_compatible(a, p)) {
    // Pointers to compatible types (their qualifiers the same) are a pointer conversion.
    c.rank = RANK_CONVERSION;
    if (ak == TY_POINTER) {
      c.second = SECOND_POINTER;
      c.middle = p;
    }
    return c;
  }
  CastKind kind;
  switch (Sema_assignmentConstraints(s, p, a, &kind)) {
  case ASSIGN_COMPATIBLE:
    c.rank = RANK_C_ONLY;
    break;
  case ASSIGN_DISCARDS_QUALIFIERS:
  case ASSIGN_INCOMPATIBLE_POINTER:
  case ASSIGN_INCOMPATIBLE_POINTER_SIGN:
    c.rank = RANK_INCOMPATIBLE_POINTER;
    break;
  default:
    break;
  }
  return c;
}

/// \param a An argument's conversion for one candidate.
/// \param b Its conversion for another.
/// \return below 0 if \p a is better, above 0 if \p b is, 0 if neither (Clang's
///   CompareStandardConversionSequences() in C): the identity is better than any other
///   conversion, and so is one without the qualifications another ends in but the same
///   otherwise; then the better rank; then one that converts no pointer to `_Bool`, then none to
///   `void *`; then, of two that add qualifiers, the one whose type converts to the other's by a
///   qualification conversion, unless it is a string literal's.
static int compareConversions(ArgConversion a, ArgConversion b) {
  bool aIdentity = a.rank == RANK_EXACT && a.second == SECOND_IDENTITY && !a.qualification;
  bool bIdentity = b.rank == RANK_EXACT && b.second == SECOND_IDENTITY && !b.qualification;
  if (aIdentity != bIdentity)
    return aIdentity ? -1 : 1;
  if (a.rank != b.rank)
    return a.rank < b.rank ? -1 : 1;
  if (a.second == b.second && a.qualification != b.qualification &&
      Sema_cvrSimilar(a.middle, b.middle))
    return a.qualification ? 1 : -1;
  if (a.pointerToBool != b.pointerToBool)
    return a.pointerToBool ? 1 : -1;
  if (a.toVoidPointer != b.toVoidPointer)
    return a.toVoidPointer ? 1 : -1;
  if (a.qualification && b.qualification && a.second == b.second &&
      !QualType_isSame(a.target, b.target)) {
    bool pickA = !a.stringToCharPointer && isQualificationConversion(a.target, b.target);
    bool pickB = !b.stringToCharPointer && isQualificationConversion(b.target, a.target);
    if (pickA != pickB)
      return pickA ? -1 : 1;
  }
  return 0;
}

/// Why a candidate is not viable.
typedef enum CandidateFailure {
  /// It is viable.
  FAIL_NONE,
  /// A conversion of an argument fails.
  FAIL_CONVERSION,
  /// Too many arguments.
  FAIL_TOO_MANY,
  /// Too few arguments.
  FAIL_TOO_FEW,
} CandidateFailure;

/// A candidate of an overload set for a call.
typedef struct Candidate {
  /// Its declaration.
  Decl *decl;
  /// Why it is not viable, or FAIL_NONE.
  CandidateFailure failure;
  /// For FAIL_CONVERSION, the argument that fails.
  unsigned badArg;
  /// Whether it is one of the best, which an ambiguity lists (Clang's Best flag).
  bool best;
  /// The conversions of the arguments, one per argument, in a block of the resolution.
  ArgConversion *conv;
} Candidate;

/// \param a A viable candidate.
/// \param b Another.
/// \param count The number of arguments.
/// \return whether \p a is better than \p b (Clang's isBetterOverloadCandidate() in C): no
///   incompatible pointer conversion where \p b has one, else no worse conversion and a better
///   one.
static bool betterCandidate(const Candidate *a, const Candidate *b, unsigned count) {
  bool better = false;
  for (unsigned i = 0; i < count; ++i) {
    bool aBad = a->conv[i].rank == RANK_INCOMPATIBLE_POINTER;
    bool bBad = b->conv[i].rank == RANK_INCOMPATIBLE_POINTER;
    if (aBad != bBad) {
      if (aBad)
        return false;
      better = true;
    }
  }
  if (better)
    return true;
  for (unsigned i = 0; i < count; ++i) {
    int c = compareConversions(a->conv[i], b->conv[i]);
    if (c > 0)
      return false;
    if (c < 0)
      better = true;
  }
  return better;
}

/// \param n A number from 1.
/// \return its English ordinal suffix.
static const char *ordinalSuffix(unsigned n) {
  if (n % 100 >= 11 && n % 100 <= 13)
    return "th";
  return n % 10 == 1 ? "st" : n % 10 == 2 ? "nd" : n % 10 == 3 ? "rd" : "th";
}

/// \param c A candidate.
/// \param count The number of arguments.
/// \return how far its number of parameters is from \p count.
static unsigned arityDistance(const Candidate *c, unsigned count) {
  size_t n = FunctionType_paramCount(c->decl->type);
  return (unsigned)(n > count ? n - count : count - n);
}

/// \param a A candidate that is not viable.
/// \param b Another.
/// \param count The number of arguments.
/// \return whether Clang lists \p a before \p b (its CompareOverloadCandidatesForDisplay()): a
///   failed conversion before a wrong number of arguments, which go by their distance from the
///   number of parameters, too many first; the conversions by the place of the candidate.
static bool listedBefore(const Candidate *a, const Candidate *b, unsigned count) {
  bool aArity = a->failure != FAIL_CONVERSION, bArity = b->failure != FAIL_CONVERSION;
  if (aArity != bArity)
    return bArity;
  if (aArity) {
    unsigned da = arityDistance(a, count), db = arityDistance(b, count);
    if (da != db)
      return da < db;
    if (a->failure != b->failure)
      return a->failure == FAIL_TOO_MANY;
    return false;
  }
  return a->decl->nameRange.start < b->decl->nameRange.start;
}

/// Append Clang's note about a candidate that is not viable to \p out.
///
/// \param s The state.
/// \param out Receives the text.
/// \param c The candidate.
/// \param args The arguments, converted.
/// \param count Their number.
static void
notViableNote(Sema *s, StringBuffer *out, const Candidate *c, Expr *const *args, unsigned count) {
  QualType fn = c->decl->type;
  size_t n = FunctionType_paramCount(fn);
  StringBuffer_append(out, "candidate function not viable: ");
  if (c->failure == FAIL_CONVERSION) {
    const Expr *arg = args[c->badArg];
    QualType from = arg->type, to = FunctionType_param(fn, c->badArg);
    // Clang names the type of an atomic object, before its value is read.
    if (arg->kind == EXPR_IMPLICIT_CAST && arg->u.cast.castKind == CAST_ATOMIC_TO_NON_ATOMIC)
      from = arg->u.cast.operand->type;
    QualType pointee = QualType_kind(from) == TY_POINTER ? PointerType_pointee(from) : from;
    bool incomplete = QualType_kind(pointee) == TY_VOID || !QualType_isComplete(pointee);
    StringBuffer_append(
        out,
        incomplete ? "cannot convert argument of incomplete type " : "no known conversion from ");
    QualType_printQuoted(from, out);
    StringBuffer_append(out, " to ");
    QualType_printQuoted(to, out);
    StringBuffer_appendSprintf(
        out, " for %u%s argument", c->badArg + 1, ordinalSuffix(c->badArg + 1));
    StringBuffer_append(out, Sema_argumentFixText(s, arg, from, to));
    return;
  }
  bool variadic = FunctionType_isVariadic(fn);
  const char *mode = c->failure == FAIL_TOO_FEW && variadic ? "at least " : "";
  const Decl *p0 = c->decl->u.function.paramCount ? c->decl->u.function.params[0] : NULL;
  if (n == 1 && p0 && p0->ident) {
    StringBuffer_appendSprintf(
        out, "requires %ssingle argument '%s', but ", *mode ? "at least " : "", Decl_name(p0));
    if (count == 0)
      StringBuffer_append(out, "no arguments were provided");
    else
      StringBuffer_appendSprintf(out, "%u arguments were provided", count);
    return;
  }
  StringBuffer_appendSprintf(
      out,
      "requires %s%zu argument%s, but %u %s provided",
      mode,
      n,
      n == 1 ? "" : "s",
      count,
      count == 1 ? "was" : "were");
}

/// Whether one candidate's note comes before another's.
///
/// \param a A candidate.
/// \param b Another.
/// \param count The number of arguments.
/// \return whether \p a comes first.
typedef bool (*CandidateOrder)(const Candidate *a, const Candidate *b, unsigned count);

/// \param a One of the best candidates of an ambiguous call.
/// \param b Another.
/// \param count The number of arguments.
/// \return whether Clang lists \p a before \p b (CompareOverloadCandidatesForDisplay() for
///   viable candidates): by the ranks of their conversions, the first argument where they differ
///   deciding, then by their places.
static bool rankedBefore(const Candidate *a, const Candidate *b, unsigned count) {
  for (unsigned i = 0; i < count; ++i) {
    if (a->conv[i].rank != b->conv[i].rank)
      return a->conv[i].rank < b->conv[i].rank;
  }
  return a->decl->nameRange.start < b->decl->nameRange.start;
}

/// Sort candidates stably (a merge sort): equal ones keep their order.
///
/// \param items The candidates, sorted in place.
/// \param n Their number.
/// \param before The order.
/// \param count The number of arguments, for \p before.
static void sortCandidates(Candidate **items, size_t n, CandidateOrder before, unsigned count) {
  if (n < 2)
    return;
  Candidate **tmp = xmalloc(n * sizeof(Candidate *));
  for (size_t width = 1; width < n; width *= 2) {
    for (size_t lo = 0; lo < n; lo += 2 * width) {
      size_t mid = lo + width < n ? lo + width : n;
      size_t hi = lo + 2 * width < n ? lo + 2 * width : n;
      size_t i = lo, j = mid, k = lo;
      while (i < mid && j < hi)
        tmp[k++] = before(items[j], items[i], count) ? items[j++] : items[i++];
      while (i < mid)
        tmp[k++] = items[i++];
      while (j < hi)
        tmp[k++] = items[j++];
    }
    memcpy(items, tmp, n * sizeof(Candidate *));
  }
  free(tmp);
}

/// \param cands The candidates of a call that chooses none of them.
/// \param n Their number.
/// \param viable Whether only those that are viable count.
/// \return the return type of all of them as written, or a NULL type if they do not all have the
///   same, invalid declarations not counted.
static QualType commonReturnType(const Candidate *cands, size_t n, bool viable) {
  QualType common = {NULL, 0};
  for (size_t i = 0; i < n; ++i) {
    if ((viable && cands[i].failure != FAIL_NONE) || cands[i].decl->invalid)
      continue;
    QualType t = FunctionType_returnAsWritten(cands[i].decl->type);
    if (common.type && !QualType_equals(common, t))
      return (QualType){NULL, 0};
    common = t;
  }
  return common;
}

/// Choose the member of an overload set a call calls, as Clang's overload resolution does in C:
/// each candidate that takes that many arguments, each converting implicitly to its parameter, is
/// viable; the best is the one better than every other (see betterCandidate()). Otherwise Clang's
/// `call to 'f' is ambiguous` with the note `candidate function` at each of the best (in the
/// order of rankedBefore()), or `no matching function for call to 'f'` with a note at each
/// candidate saying why it is not viable, at the callee.
///
/// \param s The state.
/// \param ref The reference to the set.
/// \param args The arguments, converted.
/// \param count Their number.
/// \param type Set after the error to the type the call has whichever was meant (Clang's
///   chooseRecoveryType()): the return type of the viable candidates, or of all if none is
///   viable, where it is the same; left as it is otherwise.
/// \return the declaration called, or NULL after the error.
static Decl *
resolveOverload(Sema *s, const Expr *ref, Expr *const *args, unsigned count, QualType *type) {
  Decl **decls;
  size_t n = Sema_overloadCandidates(ref->u.declRef.decl, &decls);
  Candidate *cands = xcalloc(n ? n : 1, sizeof(Candidate));
  size_t convCount = n * count;
  ArgConversion *convs = xcalloc(convCount ? convCount : 1, sizeof(ArgConversion));
  for (size_t i = 0; i < n; ++i) {
    Candidate *c = &cands[i];
    c->decl = decls[i];
    c->conv = convs + i * count;
    QualType t = c->decl->type;
    size_t params = FunctionType_paramCount(t);
    bool variadic = FunctionType_isVariadic(t);
    if (count < params) {
      c->failure = FAIL_TOO_FEW;
      continue;
    }
    if (count > params && !variadic) {
      c->failure = FAIL_TOO_MANY;
      continue;
    }
    for (unsigned j = 0; j < count; ++j) {
      c->conv[j] = j < params ? argConversion(s, args[j], FunctionType_param(t, j))
                              : (ArgConversion){.rank = RANK_ELLIPSIS};
      if (c->conv[j].rank == RANK_NONE) {
        c->failure = FAIL_CONVERSION;
        c->badArg = j;
        break;
      }
    }
  }
  free(decls);
  // Clang's BestViableFunction(): the best of a tournament, then every viable candidate it is
  // not better than, and every one those are not better than, is one of the best too.
  Candidate *best = NULL;
  for (size_t i = 0; i < n; ++i) {
    if (cands[i].failure == FAIL_NONE && (!best || betterCandidate(&cands[i], best, count)))
      best = &cands[i];
  }
  Decl *result = NULL;
  Candidate **order = xmalloc((n ? n : 1) * sizeof(Candidate *));
  size_t ordered = 0;
  const char *name = Decl_name(ref->u.declRef.decl);
  if (best) {
    bool ambiguous = false;
    size_t pending = 0;
    best->best = true;
    order[pending++] = best;
    while (pending) {
      const Candidate *cur = order[--pending];
      for (size_t i = 0; i < n; ++i) {
        Candidate *c = &cands[i];
        if (c->failure == FAIL_NONE && !c->best && !betterCandidate(cur, c, count)) {
          c->best = true;
          order[pending++] = c;
          ambiguous = true;
        }
      }
    }
    if (!ambiguous) {
      result = best->decl;
    } else {
      SourceMgr_reportError(s->sm, ref->range.start, "call to '%s' is ambiguous", name);
      for (size_t i = 0; i < n; ++i) {
        if (cands[i].best)
          order[ordered++] = &cands[i];
      }
      sortCandidates(order, ordered, rankedBefore, count);
      for (size_t i = 0; i < ordered; ++i)
        SourceMgr_reportNote(s->sm, order[i]->decl->nameRange.start, "candidate function");
    }
  } else {
    SourceMgr_reportError(s->sm, ref->range.start, "no matching function for call to '%s'", name);
    for (size_t i = 0; i < n; ++i)
      order[ordered++] = &cands[i];
    sortCandidates(order, ordered, listedBefore, count);
    for (size_t i = 0; i < ordered; ++i) {
      StringBuffer text;
      StringBuffer_init(&text);
      notViableNote(s, &text, order[i], args, count);
      SourceMgr_reportNote(s->sm, order[i]->decl->nameRange.start, "%s", text.data);
      StringBuffer_done(&text);
    }
  }
  if (!result) {
    QualType common = commonReturnType(cands, n, best != NULL);
    if (common.type)
      *type = common;
  }
  free(order);
  free(convs);
  free(cands);
  return result;
}

// ---------------------------------------------------------------------------------------------
// Calls

/// The default argument promotions (C11 6.5.2.2p6) of an argument without a parameter: its
/// default conversions, the integer promotions, `float` to `double`; an argument of an
/// incomplete type is Clang's `argument type 'T' is incomplete`.
///
/// \param s The state.
/// \param e The argument (must not be NULL).
/// \return its conversion, or NULL after an error.
static Expr *promoteArgument(Sema *s, Expr *e) {
  e = Sema_usualUnaryConversion(s, e);
  if (!e)
    return NULL;
  if (QualType_kind(e->type) == TY_VOID || !QualType_isComplete(e->type)) {
    Sema_error(s, e->range.start, "argument type %T is incomplete", e->type);
    if (QualType_kind(e->type) != TY_VOID)
      Sema_noteIncompleteType(s, e->type);
    return NULL;
  }
  if (QualType_kind(e->type) == TY_FLOAT)
    e = Sema_implicitCast(s, e, Sema_builtinType(s, TY_DOUBLE), CAST_FLOATING);
  return e;
}

/// \param fn The function a call names, or NULL.
/// \return whether Clang's notes name its declaration: it is not a builtin, nor a library
///   function Clang knows.
static bool notesCallee(const Decl *fn) {
  return fn && !fn->implicit && !Sema_isTableBuiltin(fn) && Sema_findBuiltin(Decl_name(fn)) < 0;
}

/// Check the number of the arguments of a call to a function with a prototype, as Clang's
/// ConvertArgumentsForCall() does: too few, `too few arguments to function call, expected 2, have
/// 1` at the `)` (`expected at least 1` for a variadic function, `single argument 'x' was not
/// specified` for one named parameter); too many, `too many arguments to function call, expected
/// 0, have 1` at the first one too many (`expected single argument 'x', have 2 arguments`); with
/// the note `'f' declared here` at the function the call names, unless it is a builtin.
///
/// \param s The state.
/// \param fnType The function type.
/// \param fn The function the call names, or NULL.
/// \param block Whether the call is to a block pointer (`... to block call ...`).
/// \param args The arguments.
/// \param count Their number.
/// \param rparenLoc The `)`.
/// \return false after the error.
static bool checkArgumentCount(
    Sema *s,
    QualType fnType,
    const Decl *fn,
    bool block,
    Expr *const *args,
    unsigned count,
    SMLoc rparenLoc) {
  const char *what = block ? "block" : "function";
  size_t params = FunctionType_paramCount(fnType);
  bool variadic = FunctionType_isVariadic(fnType);
  const Decl *p0 = fn && fn->kind == DECL_FUNCTION && fn->u.function.paramCount
      ? fn->u.function.params[0]
      : NULL;
  const char *p0Name = p0 && p0->ident ? Decl_name(p0) : NULL;
  if (count < params) {
    if (params == 1 && p0Name) {
      SourceMgr_reportError(
          s->sm,
          rparenLoc,
          variadic ? "too few arguments to %s call, at least argument '%s' must be specified"
                   : "too few arguments to %s call, single argument '%s' was not specified",
          what,
          p0Name);
    } else {
      SourceMgr_reportError(
          s->sm,
          rparenLoc,
          "too few arguments to %s call, expected %s%zu, have %u",
          what,
          variadic ? "at least " : "",
          params,
          count);
    }
  } else if (count > params && !variadic) {
    if (params == 1 && p0Name) {
      SourceMgr_reportError(
          s->sm,
          args[params]->range.start,
          "too many arguments to %s call, expected single argument '%s', have %u arguments",
          what,
          p0Name,
          count);
    } else {
      SourceMgr_reportError(
          s->sm,
          args[params]->range.start,
          "too many arguments to %s call, expected %zu, have %u",
          what,
          params,
          count);
    }
  } else {
    return true;
  }
  if (notesCallee(fn))
    SourceMgr_reportNote(s->sm, fn->nameRange.start, "'%s' declared here", Decl_name(fn));
  return false;
}

/// Convert the arguments of a call to a function with a prototype: each one with a parameter by
/// the assignment conversion (its parameter's type complete, else Clang's `argument type 'T' is
/// incomplete`), with the note at the parameter of the function the call names; the others by
/// the default argument promotions.
///
/// \param s The state.
/// \param fnType The function type.
/// \param fn The function the call names, or NULL.
/// \param args The arguments, converted in place.
/// \param count Their number.
/// \return false after an error.
static bool
convertArguments(Sema *s, QualType fnType, const Decl *fn, Expr **args, unsigned count) {
  size_t params = FunctionType_paramCount(fnType);
  bool ok = true;
  for (unsigned i = 0; i < count; ++i) {
    if (i >= params) {
      args[i] = promoteArgument(s, args[i]);
      ok = ok && args[i];
      continue;
    }
    QualType pt = QualType_unqualified(FunctionType_paramAsWritten(fnType, i));
    if (QualType_kind(pt) != TY_VOID && !QualType_isComplete(pt)) {
      Sema_error(s, args[i]->range.start, "argument type %T is incomplete", pt);
      Sema_noteIncompleteType(s, pt);
      return false;
    }
    AssignSite site = {ASSIGN_PASSING, args[i]->range.start, NULL, NULL};
    if (fn && fn->kind == DECL_FUNCTION && i < fn->u.function.paramCount) {
      const Decl *p = fn->u.function.params[i];
      site.paramLoc = p->nameRange.start;
      site.paramName = p->ident ? Decl_name(p) : NULL;
    } else if (notesCallee(fn)) {
      // A function declared by a typedef of its type: its parameters are at its name.
      site.paramLoc = fn->nameRange.start;
    }
    args[i] = Sema_checkAssignment(s, pt, args[i], &site);
    if (!args[i])
      return false;
  }
  return ok;
}

/// \param callee The called expression, before its conversions.
/// \return the function a call names (Clang's NDecl in BuildCallExpr()), for its diagnostics: a
///   reference to a function, through parentheses, `__extension__`, `_Generic` and
///   `__builtin_choose_expr`, and a `&` before it; NULL otherwise.
static const Decl *calleeDecl(const Expr *callee) {
  bool addressOf = false;
  for (;;) {
    if (callee->kind == EXPR_PAREN)
      callee = callee->u.paren.sub;
    else if (callee->kind == EXPR_UNARY && callee->u.unary.op == EXPR_OP_EXTENSION)
      callee = callee->u.unary.operand;
    else if (callee->kind == EXPR_GENERIC)
      callee = callee->u.generic.assocs[callee->u.generic.selected].expr;
    else if (callee->kind == EXPR_CHOOSE)
      callee = callee->u.choose.chooseLhs ? callee->u.choose.lhs : callee->u.choose.rhs;
    else if (!addressOf && callee->kind == EXPR_UNARY && callee->u.unary.op == EXPR_OP_ADDR) {
      // Then parentheses alone.
      addressOf = true;
      callee = callee->u.unary.operand;
      while (callee->kind == EXPR_PAREN)
        callee = callee->u.paren.sub;
      break;
    } else
      break;
  }
  return callee->kind == EXPR_DECL_REF && callee->u.declRef.decl->kind == DECL_FUNCTION
      ? callee->u.declRef.decl
      : NULL;
}

/// Check that a call's return type is complete, or `void` (Clang's CheckCallReturnType()):
/// otherwise `calling 'f' with incomplete return type 'T'` at the callee with the note `'f'
/// declared here`, or `calling function with incomplete return type 'T'` when the call names no
/// function, then the note of the incomplete type; whether the result is used or not, evaluated
/// or not.
///
/// \param s The state.
/// \param ret The type of the value of the call.
/// \param loc The start of the callee.
/// \param fn The function the call names (see calleeDecl()), or NULL.
/// \return false after the error.
static bool checkReturnType(Sema *s, QualType ret, SMLoc loc, const Decl *fn) {
  if (QualType_kind(ret) == TY_VOID || QualType_isComplete(ret))
    return true;
  if (fn) {
    Sema_error(s, loc, "calling '%s' with incomplete return type %T", Decl_name(fn), ret);
    SourceMgr_reportNote(s->sm, fn->nameRange.start, "'%s' declared here", Decl_name(fn));
  } else {
    Sema_error(s, loc, "calling function with incomplete return type %T", ret);
  }
  Sema_noteIncompleteType(s, ret);
  return false;
}

/// Sema_actOnCall() for a callee and arguments that are there.
///
/// \param s The state.
/// \param callee The called expression.
/// \param lparenLoc The `(`.
/// \param args The arguments, in the compilation's arena, converted in place; the node has them.
/// \param count Their number.
/// \param rparen The `)`.
/// \param type Set to the type the call has all the same after an error, if it is known (see
///   resolveOverload()).
/// \return the node, or NULL after an error.
static Expr *checkedCall(
    Sema *s,
    Expr *callee,
    SMLoc lparenLoc,
    Expr **args,
    unsigned count,
    SMRange rparen,
    QualType *type) {
  if (Expr_isUnchecked(callee) || Sema_hasUnchecked(args, count))
    return Sema_uncheckedCall(s, callee, args, count, rparen);
  SMLoc calleeLoc = callee->range.start;
  const Expr *named = Expr_ignoreParens(callee);
  if (named->kind == EXPR_OVERLOAD_REF && !named->u.declRef.decl) {
    // The empty set of a keyword's typo correction.
    Sema_reportUnresolvedOverload(s, named, callee->range.start);
    return NULL;
  }
  if (named->kind == EXPR_OVERLOAD_REF) {
    // Each argument converted, as overload resolution sees it.
    Expr **converted = xmalloc((count ? count : 1) * sizeof(Expr *));
    Decl *chosen = NULL;
    unsigned i = 0;
    for (; i < count; ++i) {
      converted[i] = Sema_defaultConversion(s, args[i]);
      if (!converted[i])
        break;
    }
    if (i == count)
      chosen = resolveOverload(s, named, converted, count, type);
    free(converted);
    if (!chosen)
      return NULL;
    callee = Sema_makeDeclRef(s, chosen, named->range);
    callee->kind = EXPR_DECL_REF;
  }
  const Decl *noted = calleeDecl(callee);
  named = Expr_ignoreParens(callee);
  const Decl *fn = named->kind == EXPR_DECL_REF && named->u.declRef.decl->kind == DECL_FUNCTION
      ? named->u.declRef.decl
      : NULL;
  BuiltinId builtin = fn ? Sema_builtinId(fn) : BUILTIN_NONE;
  if (fn && Sema_builtinMustBeCalled(fn)) {
    callee =
        Sema_implicitCast(s, callee, Sema_pointerTo(s, callee->type), CAST_BUILTIN_FN_TO_FN_PTR);
  } else {
    callee = Sema_defaultConversion(s, callee);
    if (!callee)
      return NULL;
  }
  QualType ct = callee->type;
  bool block = QualType_kind(ct) == TY_BLOCK_POINTER;
  if (!block &&
      (QualType_kind(ct) != TY_POINTER || QualType_kind(PointerType_pointee(ct)) != TY_FUNCTION)) {
    Sema_error(s, lparenLoc, "called object type %T is not a function or function pointer", ct);
    return NULL;
  }
  QualType fnType = block ? BlockPointerType_pointee(ct) : Sema_pointee(s, ct);
  // The value of the call has no atomic type (C17 6.7.6.3p5): that of a function that returns one
  // has the type it holds.
  QualType ret = QualType_valueType(FunctionType_returnAsWritten(fnType));
  if (Sema_isCustomBuiltin(builtin)) {
    if (!Sema_checkCustomBuiltinCall(s, builtin, callee, args, count, rparen.start))
      return NULL;
  } else if (fn && Sema_isTypecheckedBuiltin(fn)) {
    TypecheckedCall call = {named->range, args, count, rparen.start, {0}, NULL};
    if (!Sema_checkTypecheckedBuiltinCall(s, fn, &call))
      return NULL;
    ret = call.result;
    if (call.callTo) {
      Expr *to = Sema_makeDeclRef(s, call.callTo, named->range);
      callee = Sema_implicitCast(s, to, Sema_pointerTo(s, to->type), CAST_BUILTIN_FN_TO_FN_PTR);
    }
  } else if (!checkReturnType(s, ret, calleeLoc, noted)) {
    return NULL;
  } else if (FunctionType_isPrototyped(fnType)) {
    if (!checkArgumentCount(s, fnType, noted, block, args, count, rparen.start) ||
        !convertArguments(s, fnType, noted, args, count))
      return NULL;
  } else {
    // Not for a function sema declared (undeclared, a builtin), nor one declared in a system
    // header, where the warning is off.
    bool quiet = fn &&
        (fn->implicit || Sema_isTableBuiltin(fn) ||
         SourceMgr_isInSystemHeader(s->sm, fn->nameRange.start));
    if (count > 0 && !quiet) {
      if (fn) {
        Sema_warning(
            s,
            lparenLoc,
            WARN_DEPRECATED_NON_PROTOTYPE,
            "passing arguments to '%s' without a prototype is deprecated in all versions of C and "
            "is not supported in C23",
            Decl_name(fn));
      } else {
        Sema_warning(
            s,
            lparenLoc,
            WARN_DEPRECATED_NON_PROTOTYPE,
            "passing arguments to a function without a prototype is deprecated in all versions of "
            "C and is not supported in C23");
      }
    }
    for (unsigned i = 0; i < count; ++i) {
      args[i] = promoteArgument(s, args[i]);
      if (!args[i])
        return NULL;
    }
  }
  SMRange range = {callee->range.start, rparen.end};
  Expr *e = Expr_create(s->alloc, EXPR_CALL, ret, range, callee->range.start);
  e->u.call.callee = callee;
  e->u.call.argCount = count;
  e->u.call.args = args;
  return Sema_finishExpr(e);
}

Expr *Sema_actOnCall(
    Sema *s,
    Expr *callee,
    SMLoc lparenLoc,
    Expr *const *args,
    unsigned count,
    SMRange rparen) {
  if (!callee)
    return NULL;
  Expr **converted = NULL;
  if (count) {
    converted = BumpAlloc_alloc(s->alloc, count * sizeof(Expr *));
    memcpy(converted, args, count * sizeof(Expr *));
  }
  QualType type = {NULL, 0};
  Expr *e = checkedCall(s, callee, lparenLoc, converted, count, rparen, &type);
  if (e)
    return e;
  // The callee and the arguments as written.
  Expr **subs = xmalloc((1 + (size_t)count) * sizeof(Expr *));
  subs[0] = callee;
  for (unsigned i = 0; i < count; ++i)
    subs[1 + i] = args[i];
  SMRange range = {callee->range.start, rparen.end};
  e = Sema_recoveryExpr(s, range, range.start, subs, 1 + (size_t)count);
  free(subs);
  if (type.type) {
    e->type = type;
    e->category = VALUE_RVALUE;
    Sema_finishExpr(e);
  }
  return e;
}
