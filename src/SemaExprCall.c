/// \file SemaExprCall.c
/// Calls (C11 6.5.2.2) with Clang 18's diagnostics: the called expression, the number of the
/// arguments against the prototype, each argument converted to its parameter by the assignment
/// conversion (see Sema_checkAssignment()) with the note at the parameter, the default argument
/// promotions of the others, calls to functions without a prototype; and the overload sets of
/// the `overloadable` functions, the member a call calls chosen by the implicit conversions of
/// its arguments as Clang ranks them in C.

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
  /// The same type, a decay, or a pointer to more qualified a type.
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

/// The implicit conversion of an argument for one candidate.
typedef struct ArgConversion {
  /// Its rank.
  ConversionRank rank;
  /// Whether it converts a pointer to `_Bool`, which is worse than another conversion of its
  /// rank.
  bool pointerToBool;
} ArgConversion;

/// \param s The state.
/// \param arg The argument, converted (see Sema_defaultConversion()).
/// \param param The parameter's type.
/// \return the implicit conversion of \p arg to \p param.
static ArgConversion argConversion(Sema *s, const Expr *arg, QualType param) {
  ArgConversion c = {RANK_NONE, false};
  QualType a = QualType_unqualified(QualType_canonical(arg->type));
  QualType p = QualType_unqualified(QualType_canonical(param));
  TypeKind ak = QualType_kind(a), pk = QualType_kind(p);
  if (QualType_isSame(a, p)) {
    c.rank = RANK_EXACT;
    return c;
  }
  if (ak == TY_POINTER && pk == TY_POINTER) {
    QualType ap = PointerType_pointee(a), pp = PointerType_pointee(p);
    unsigned aq = QualType_quals(ap), pq = QualType_quals(pp);
    if ((pq & aq) == aq && QualType_isSame(QualType_unqualified(ap), QualType_unqualified(pp))) {
      c.rank = RANK_EXACT;
      return c;
    }
    if ((pq & aq) == aq && QualType_kind(pp) == TY_VOID && QualType_kind(ap) != TY_FUNCTION) {
      c.rank = RANK_CONVERSION;
      return c;
    }
  }
  if (QualType_isArithmeticType(a) && QualType_isArithmeticType(p)) {
    if (QualType_isIntegerType(a) && QualType_isIntegerType(p) && pk != TY_BOOL) {
      const RecordMember *bf = Expr_bitField(arg);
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
  if ((pk == TY_POINTER || pk == TY_BLOCK_POINTER) && Sema_isNullPointerConstant(s, arg)) {
    c.rank = RANK_CONVERSION;
    return c;
  }
  if (pk == TY_BOOL && (ak == TY_POINTER || ak == TY_BLOCK_POINTER)) {
    c.rank = RANK_CONVERSION;
    c.pointerToBool = true;
    return c;
  }
  if (QualType_compatible(a, p)) {
    c.rank = RANK_CONVERSION;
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
/// \return below 0 if \p a is better, above 0 if \p b is, 0 if neither.
static int compareConversions(ArgConversion a, ArgConversion b) {
  if (a.rank != b.rank)
    return a.rank < b.rank ? -1 : 1;
  if (a.pointerToBool != b.pointerToBool)
    return a.pointerToBool ? 1 : -1;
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

/// Choose the member of an overload set a call calls, as Clang's overload resolution does in C:
/// each candidate that takes that many arguments, each converting implicitly to its parameter, is
/// viable; the best is the one better than every other (see betterCandidate()). Otherwise Clang's
/// `call to 'f' is ambiguous` with the note `candidate function` at each of the best, or `no
/// matching function for call to 'f'` with a note at each candidate saying why it is not viable,
/// at the callee.
///
/// \param s The state.
/// \param ref The reference to the set.
/// \param args The arguments, converted.
/// \param count Their number.
/// \return the declaration called, or NULL after the error.
/// Whether one candidate's note comes before another's.
///
/// \param a A candidate.
/// \param b Another.
/// \param count The number of arguments.
/// \return whether \p a comes first.
typedef bool (*CandidateOrder)(const Candidate *a, const Candidate *b, unsigned count);

/// \param a A candidate.
/// \param b Another.
/// \param count The number of arguments (unused).
/// \return whether \p a is declared before \p b.
static bool declaredBefore(const Candidate *a, const Candidate *b, unsigned count) {
  (void)count;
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

static Decl *resolveOverload(Sema *s, const Expr *ref, Expr *const *args, unsigned count) {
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
                              : (ArgConversion){RANK_ELLIPSIS, false};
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
      sortCandidates(order, ordered, declaredBefore, count);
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

Expr *Sema_actOnCall(
    Sema *s,
    Expr *callee,
    SMLoc lparenLoc,
    Expr **args,
    unsigned count,
    SMRange rparen) {
  if (!callee)
    return NULL;
  for (unsigned i = 0; i < count; ++i) {
    if (!args[i])
      return NULL;
  }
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
      chosen = resolveOverload(s, named, converted, count);
    free(converted);
    if (!chosen)
      return NULL;
    callee = Sema_makeDeclRef(s, chosen, named->range);
    callee->kind = EXPR_DECL_REF;
  }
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
  QualType ret = QualType_unqualified(FunctionType_returnAsWritten(fnType));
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
  } else if (FunctionType_isPrototyped(fnType)) {
    if (!checkArgumentCount(s, fnType, fn, block, args, count, rparen.start) ||
        !convertArguments(s, fnType, fn, args, count))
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
  if (count) {
    e->u.call.args = BumpAlloc_alloc(s->alloc, count * sizeof(Expr *));
    memcpy(e->u.call.args, args, count * sizeof(Expr *));
  }
  return Sema_finishExpr(e);
}
