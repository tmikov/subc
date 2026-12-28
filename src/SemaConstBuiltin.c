/// \file SemaConstBuiltin.c
/// The calls of builtin functions in the constant evaluator (see SemaConst.c), as Clang 18's
/// evaluator folds them in C: which of their arguments the walk visits and evaluates, and their
/// values. `__builtin_constant_p` and the alignment builtins of an address; the bit operations
/// (`__builtin_clz`, `__builtin_ctz`, `__builtin_popcount`, `__builtin_parity`, `__builtin_ffs`,
/// `__builtin_clrsb`, with their `l` and `ll` forms, and `__builtin_bswap16/32/64`), a clz or ctz
/// of 0 not a constant; `__builtin_expect` and `__builtin_expect_with_probability`, of which only
/// the first argument is evaluated; `__builtin_fabs`, `__builtin_copysign`, `__builtin_fmax` and
/// `__builtin_fmin` (`f` and `l` forms too); the classifications of a floating value
/// (`__builtin_isnan`, `__builtin_isinf`, `__builtin_isfinite`, `__builtin_isnormal`,
/// `__builtin_isinf_sign`, and `__builtin_fpclassify`, which evaluates only the argument the class
/// selects), of the value as written, before its promotion to `double`; and `__builtin_strcmp`,
/// `__builtin_strncmp` and `__builtin_memcmp`, which read the characters through the evaluator,
/// with Clang's notes; and the lock-free builtins `__c11_atomic_is_lock_free`,
/// `__atomic_is_lock_free` and `__atomic_always_lock_free`, of a size and of the type of an address
/// that is not evaluated. Clang 18 folds neither `__builtin_signbit` nor the comparisons
/// (`__builtin_isless`...). The other builtins sema folds are SemaBuiltin.c's
/// (Sema_foldBuiltinCall()). Every value is computed in integer code, on the decoded floating
/// values (ConstFloat), for every format; a value of a format this host cannot compute gives an
/// unknown result.

#include "SemaConstInternal.h"

#include <string.h>

// ---------------------------------------------------------------------------------------------
// Calls without a known value

/// A call that does not fold although its arguments have values: no value, a failure without a
/// note at the call.
///
/// \param ev The evaluation.
/// \param e The call.
/// \param evaluated Whether it is evaluated.
/// \param r Receives the result.
static void fail(Evaluation *ev, const Expr *e, bool evaluated, NodeResult *r) {
  SemaConst_noValue(r);
  SemaConst_recordFailure(ev, evaluated, SemaConst_exprLoc(e));
}

/// A call whose argument is a value this host cannot compute: an unknown value of the type of
/// \p e (see ConstValue::known), with CONST_PROBLEM_NOT_EVALUABLE.
///
/// \param ev The evaluation.
/// \param e The call.
/// \param evaluated Whether it is evaluated.
/// \param cause The floating type that made it unknown (see ConstValue::unknownCause).
/// \param r Receives the result.
static void
unknownResult(Evaluation *ev, const Expr *e, bool evaluated, QualType cause, NodeResult *r) {
  r->ice = ICE_YES;
  r->hasValue = true;
  ConstValue_initUnknown(&r->value, ev->s->types, e->type, cause);
  ConstDetail d;
  SemaConst_startDetail(&d);
  d.problem = CONST_PROBLEM_NOT_EVALUABLE;
  d.type = e->type;
  d.floatType = cause;
  SemaConst_record(ev, evaluated, CONST_PROBLEM_NOT_EVALUABLE, &d, SemaConst_exprLoc(e), &r->value);
}

// ---------------------------------------------------------------------------------------------
// Addresses

/// \param tt The table.
/// \param a An address with a base.
/// \return the alignment Clang knows its base has (its getBaseAlignment()): of a declaration,
///   its `aligned` or `_Alignas` if it has one, else its type's, raised to 16 for an array of 16
///   bytes or more on x86-64 (the target's large-array alignment); of a literal, its type's.
static uint64_t baseAlignment(TypeTable *tt, const ConstAddress *a) {
  QualType t = a->baseType;
  if (a->baseKind == CONST_BASE_DECL) {
    const Decl *d = a->base.decl;
    unsigned attr = d->alignedAttr > d->alignAs ? d->alignedAttr : d->alignAs;
    if (attr)
      return attr;
    if (QualType_kind(t) == TY_FUNCTION || !QualType_isComplete(t))
      return 1;
    uint64_t align = QualType_alignOf(t);
    if (QualType_kind(t) == TY_ARRAY && TypeTable_target(tt)->arch == TARGET_ARCH_X86_64 &&
        QualType_hasConstantSize(t) && !QualType_isTooLarge(t) && QualType_sizeOf(t) >= 16 &&
        align < 16)
      align = 16;
    return align;
  }
  return QualType_isComplete(t) ? QualType_alignOf(t) : 1;
}

/// An alignment builtin whose first argument is an address (Clang's evaluation of
/// `__builtin_is_aligned`, `__builtin_align_up` and `__builtin_align_down` of a pointer; one given
/// as an integer is not a constant): known when the alignment of the base at the offset is enough,
/// or when the base's alignment is and the offset decides. An address without a base is its value
/// (Clang 18 crashes on it).
///
/// \param ev The evaluation.
/// \param e The call.
/// \param evaluated Whether it is evaluated.
/// \param id The builtin.
/// \param kids The results of its two arguments, the second a known integer.
/// \param r Receives the result.
static void alignBuiltin(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    BuiltinId id,
    const NodeResult *kids,
    NodeResult *r) {
  TypeTable *tt = ev->s->types;
  SemaConst_noValue(r);
  uint64_t align = ConstValue_int(&kids[1].value).lo;
  ConstAddress a = kids[0].value.u.a;
  if (!align || (align & (align - 1)))
    return;
  uint64_t base = a.baseKind == CONST_BASE_NONE ? UINT64_C(1) << 63 : baseAlignment(tt, &a);
  uint64_t low = a.offset & (~a.offset + 1);
  uint64_t at = a.offset && low < base ? low : base;
  if (id == BUILTIN_IS_ALIGNED) {
    if (at >= align || base >= align) {
      r->hasValue = true;
      r->ice = ICE_YES;
      ConstValue_initInt(&r->value, tt, e->type, Int128_fromU64(at >= align));
      return;
    }
  } else if (at >= align || base >= align) {
    if (at < align) {
      uint64_t down = a.offset & ~(align - 1);
      uint64_t moved = id == BUILTIN_ALIGN_DOWN ? down : down + align;
      if (moved != a.offset)
        a.isNull = false;
      a.offset = moved;
    }
    SemaConst_addressValue(r, e->type, &a);
    return;
  }
  ConstDetail d;
  SemaConst_startDetail(&d);
  ConstProblem p =
      id == BUILTIN_IS_ALIGNED ? CONST_PROBLEM_ALIGNMENT_COMPUTE : CONST_PROBLEM_ALIGNMENT_ADJUST;
  d.problem = p;
  d.hasValue = false;
  d.operand = Int128_fromU64(align);
  SemaConst_record(ev, evaluated, p, &d, SemaConst_exprLoc(e->u.call.args[0]), NULL);
}

bool SemaConst_addressBuiltin(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    BuiltinId id,
    const NodeResult *kids,
    NodeResult *r) {
  switch (id) {
  case BUILTIN_CONSTANT_P: {
    if (!kids[0].hasValue)
      return false;
    if (kids[0].undecidedCause.type && QualType_isArithmeticType(e->u.call.args[0]->type)) {
      unknownResult(ev, e, evaluated, kids[0].undecidedCause, r);
      return true;
    }
    if (kids[0].value.kind != CONST_VALUE_ADDRESS)
      return false;
    // Clang's EvaluateBuiltinConstantPForLValue(): an address without a base, or the start of a
    // string literal; nothing else is constant enough for GCC.
    const ConstAddress *a = &kids[0].value.u.a;
    bool constant = ConstAddress_isGlobal(a) &&
        (a->baseKind == CONST_BASE_NONE ||
         (a->baseKind == CONST_BASE_STRING && a->base.string->kind == EXPR_STRING_LITERAL &&
          a->offset == 0));
    r->ice = ICE_YES;
    r->hasValue = true;
    ConstValue_initInt(&r->value, ev->s->types, e->type, Int128_fromU64(constant));
    return true;
  }
  case BUILTIN_ALIGN_UP:
  case BUILTIN_ALIGN_DOWN:
  case BUILTIN_IS_ALIGNED:
    if (!kids[0].hasValue || !kids[1].hasValue)
      return false;
    for (unsigned i = 0; i < 2; ++i) {
      // An address given as an integer, `(long)&g`: Clang wants a number.
      const Expr *arg = e->u.call.args[i];
      if (kids[i].value.kind == CONST_VALUE_ADDRESS && QualType_isIntegerType(arg->type)) {
        SemaConst_noValue(r);
        SemaConst_recordFailure(ev, evaluated, SemaConst_exprLoc(arg));
        return true;
      }
    }
    for (unsigned i = 0; i < 2; ++i) {
      if (ConstValue_isKnown(&kids[i].value))
        continue;
      if (QualType_isIntegerType(e->type))
        unknownResult(ev, e, evaluated, kids[i].value.unknownCause, r);
      else
        fail(ev, e, evaluated, r);
      return true;
    }
    if (kids[0].value.kind != CONST_VALUE_ADDRESS)
      return false;
    alignBuiltin(ev, e, evaluated, id, kids, r);
    return true;
  default:
    return false;
  }
}

// ---------------------------------------------------------------------------------------------
// The shape of the walk

/// \param id A builtin.
/// \return the number of arguments of the calls of \p id that fold, or 0 for a builtin whose
///   arguments the walk does not visit.
static unsigned foldedArity(BuiltinId id) {
  switch (id) {
  case BUILTIN_CONSTANT_P:
  case BUILTIN_CLZ:
  case BUILTIN_CTZ:
  case BUILTIN_POPCOUNT:
  case BUILTIN_PARITY:
  case BUILTIN_FFS:
  case BUILTIN_CLRSB:
  case BUILTIN_BSWAP:
  case BUILTIN_FABS:
  case BUILTIN_ISNAN:
  case BUILTIN_ISINF:
  case BUILTIN_ISFINITE:
  case BUILTIN_ISNORMAL:
  case BUILTIN_ISINF_SIGN:
    return 1;
  case BUILTIN_ALIGN_UP:
  case BUILTIN_ALIGN_DOWN:
  case BUILTIN_IS_ALIGNED:
  case BUILTIN_COPYSIGN:
  case BUILTIN_FMAX:
  case BUILTIN_FMIN:
  case BUILTIN_STRCMP:
    return 2;
  case BUILTIN_STRNCMP:
  case BUILTIN_MEMCMP:
    return 3;
  case BUILTIN_FPCLASSIFY:
    return 6;
  default:
    return 0;
  }
}

/// \param id A builtin.
/// \return whether it is one of the lock-free builtins.
static bool isLockFree(BuiltinId id) {
  return id == BUILTIN_C11_ATOMIC_IS_LOCK_FREE || id == BUILTIN_ATOMIC_IS_LOCK_FREE ||
      id == BUILTIN_ATOMIC_ALWAYS_LOCK_FREE;
}

unsigned SemaConst_builtinChildCount(const Expr *call, BuiltinId id) {
  // Only the first argument of `__builtin_expect` is evaluated (Clang's Visit(E->getArg(0))), and
  // the size of the lock-free builtins.
  if (id == BUILTIN_EXPECT || isLockFree(id))
    return call->u.call.argCount ? 1 : 0;
  unsigned n = foldedArity(id);
  // A variadic builtin called with another number of arguments does not fold.
  return call->u.call.argCount == n ? n : 0;
}

const Expr *SemaConst_builtinChild(const Expr *call, BuiltinId id, unsigned i) {
  Expr *const *args = call->u.call.args;
  switch (id) {
  case BUILTIN_FPCLASSIFY:
    // The value classified first, then the five results.
    return i == 0 ? args[5] : args[i - 1];
  default:
    return args[i];
  }
}

/// \param f A floating value, known.
/// \return the argument of `__builtin_fpclassify` its class selects: 0 for a NaN, 1 for an
///   infinity, 2 for a normal value, 3 for a subnormal one, 4 for a zero.
static unsigned fpclassifyIndex(const ConstFloat *f) {
  switch (f->cls) {
  case CONST_FLOAT_NAN:
    return 0;
  case CONST_FLOAT_INF:
    return 1;
  case CONST_FLOAT_FINITE:
    return ConstFloat_isNormal(f) ? 2 : 3;
  default:
    return 4;
  }
}

/// \param r The result of an argument.
/// \return whether it is a real floating value this host computed.
static bool isKnownFloat(const NodeResult *r) {
  return r->hasValue && r->value.kind == CONST_VALUE_FLOAT && ConstValue_isKnown(&r->value);
}

bool SemaConst_isBuiltinChildEvaluated(BuiltinId id, unsigned i, const NodeResult *done) {
  switch (id) {
  case BUILTIN_CONSTANT_P:
    // It folds its operand without evaluating it.
    return false;
  case BUILTIN_FPCLASSIFY:
    if (i == 0)
      return true;
    return isKnownFloat(&done[0]) && fpclassifyIndex(ConstValue_float(&done[0].value)) == i - 1;
  default:
    return true;
  }
}

// ---------------------------------------------------------------------------------------------
// Values

/// Give \p r an integer value of the type of \p e; an integer constant expression.
///
/// \param ev The evaluation.
/// \param e The call.
/// \param v The value.
/// \param r Receives the result.
static void intResult(Evaluation *ev, const Expr *e, Int128 v, NodeResult *r) {
  r->ice = ICE_YES;
  r->hasValue = true;
  ConstValue_initInt(&r->value, ev->s->types, e->type, v);
}

/// \param v A value of at most 64 bits.
/// \return the number of its bits set.
static unsigned popcount64(uint64_t v) {
  unsigned n = 0;
  for (; v; v &= v - 1)
    ++n;
  return n;
}

/// \param v A value other than 0.
/// \return the number of its trailing zero bits.
static unsigned ctz64(uint64_t v) {
  unsigned n = 0;
  for (; !(v & 1); v >>= 1)
    ++n;
  return n;
}

/// \param v A value.
/// \return the number of its significant bits (0 for 0).
static unsigned bitLength64(uint64_t v) {
  unsigned n = 0;
  for (; v; v >>= 1)
    ++n;
  return n;
}

/// The bit operations and `__builtin_bswap*` of an integer, in the width of its parameter's
/// type: Clang's values; a clz or ctz of 0 is not a constant.
///
/// \param ev The evaluation.
/// \param e The call.
/// \param evaluated Whether it is evaluated.
/// \param id The builtin.
/// \param arg The result of the argument, with a value.
/// \param r Receives the result.
static void foldBits(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    BuiltinId id,
    const NodeResult *arg,
    NodeResult *r) {
  const ConstValue *v = &arg->value;
  if (v->kind != CONST_VALUE_INT) {
    // An address given as an integer, `(long)&g`.
    SemaConst_noValue(r);
    SemaConst_recordFailure(ev, evaluated, SemaConst_exprLoc(e->u.call.args[0]));
    return;
  }
  if (!ConstValue_isKnown(v)) {
    unknownResult(ev, e, evaluated, v->unknownCause, r);
    return;
  }
  QualType t = ConstValue_type(v);
  unsigned width = TypeTable_intWidth(ev->s->types, QualType_kind(t));
  uint64_t mask = width >= 64 ? UINT64_MAX : (UINT64_C(1) << width) - 1;
  uint64_t x = ConstValue_int(v).lo & mask;
  uint64_t result = 0;
  switch (id) {
  case BUILTIN_CLZ:
  case BUILTIN_CTZ:
    if (!x) {
      fail(ev, e, evaluated, r);
      return;
    }
    result = id == BUILTIN_CLZ ? width - bitLength64(x) : ctz64(x);
    break;
  case BUILTIN_POPCOUNT:
    result = popcount64(x);
    break;
  case BUILTIN_PARITY:
    result = popcount64(x) & 1;
    break;
  case BUILTIN_FFS:
    result = x ? ctz64(x) + 1 : 0;
    break;
  case BUILTIN_CLRSB: {
    // The bits after the sign bit that equal it.
    uint64_t y = (x >> (width - 1)) & 1 ? ~x & mask : x;
    result = width - bitLength64(y) - 1;
    break;
  }
  default:
    for (unsigned i = 0; i < width; i += 8)
      result |= ((x >> i) & 0xff) << (width - 8 - i);
    break;
  }
  intResult(ev, e, Int128_fromU64(result), r);
}

/// `__builtin_fabs`, `__builtin_copysign`, `__builtin_fmax` and `__builtin_fmin` of values of
/// their parameters' type.
///
/// \param ev The evaluation.
/// \param e The call.
/// \param evaluated Whether it is evaluated.
/// \param id The builtin.
/// \param kids The results of the arguments, with values.
/// \param r Receives the result.
static void foldFloat(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    BuiltinId id,
    const NodeResult *kids,
    NodeResult *r) {
  unsigned n = id == BUILTIN_FABS ? 1 : 2;
  for (unsigned i = 0; i < n; ++i) {
    if (kids[i].value.kind != CONST_VALUE_FLOAT) {
      fail(ev, e, evaluated, r);
      return;
    }
    if (!ConstValue_isKnown(&kids[i].value)) {
      unknownResult(ev, e, evaluated, kids[i].value.unknownCause, r);
      return;
    }
  }
  const ConstFloat *a = ConstValue_float(&kids[0].value);
  const ConstFloat *b = n == 2 ? ConstValue_float(&kids[1].value) : a;
  ConstFloat f;
  switch (id) {
  case BUILTIN_FABS:
    ConstFloat_abs(a, &f);
    break;
  case BUILTIN_COPYSIGN:
    ConstFloat_copySign(a, b, &f);
    break;
  case BUILTIN_FMAX:
    ConstFloat_maxnum(a, b, &f);
    break;
  default:
    ConstFloat_minnum(a, b, &f);
    break;
  }
  r->ice = ICE_NO;
  r->hasValue = true;
  ConstValue_initFloat(&r->value, ev->s->types, e->type, &f);
}

/// The classifications of a floating value (`__builtin_isnan`...), as written; an argument of
/// another type (which Clang rejects) does not fold.
///
/// \param ev The evaluation.
/// \param e The call.
/// \param evaluated Whether it is evaluated.
/// \param id The builtin.
/// \param arg The result of the argument, with a value.
/// \param r Receives the result.
static void foldClass(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    BuiltinId id,
    const NodeResult *arg,
    NodeResult *r) {
  if (arg->value.kind != CONST_VALUE_FLOAT) {
    fail(ev, e, evaluated, r);
    return;
  }
  if (!ConstValue_isKnown(&arg->value)) {
    unknownResult(ev, e, evaluated, arg->value.unknownCause, r);
    return;
  }
  const ConstFloat *f = ConstValue_float(&arg->value);
  int64_t v;
  switch (id) {
  case BUILTIN_ISNAN:
    v = f->cls == CONST_FLOAT_NAN;
    break;
  case BUILTIN_ISINF:
    v = f->cls == CONST_FLOAT_INF;
    break;
  case BUILTIN_ISFINITE:
    v = f->cls == CONST_FLOAT_ZERO || f->cls == CONST_FLOAT_FINITE;
    break;
  case BUILTIN_ISNORMAL:
    v = ConstFloat_isNormal(f);
    break;
  default:
    v = f->cls != CONST_FLOAT_INF ? 0 : f->negative ? -1 : 1;
    break;
  }
  intResult(ev, e, Int128_fromS64(v), r);
}

/// `__builtin_fpclassify`: the value of the argument the class of the sixth selects (see
/// SemaConst_builtinChild()), the only one of the five evaluated.
///
/// \param ev The evaluation.
/// \param e The call.
/// \param evaluated Whether it is evaluated.
/// \param kids The results of the value classified, then of the five arguments.
/// \param r Receives the result.
static void foldFpclassify(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    const NodeResult *kids,
    NodeResult *r) {
  if (!kids[0].hasValue) {
    SemaConst_noValue(r);
    return;
  }
  if (kids[0].value.kind != CONST_VALUE_FLOAT) {
    fail(ev, e, evaluated, r);
    return;
  }
  if (!ConstValue_isKnown(&kids[0].value)) {
    unknownResult(ev, e, evaluated, kids[0].value.unknownCause, r);
    return;
  }
  const NodeResult *chosen = &kids[1 + fpclassifyIndex(ConstValue_float(&kids[0].value))];
  if (!chosen->hasValue) {
    SemaConst_noValue(r);
    return;
  }
  if (chosen->value.kind != CONST_VALUE_INT || !ConstValue_isKnown(&chosen->value)) {
    fail(ev, e, evaluated, r);
    return;
  }
  intResult(ev, e, ConstValue_int(&chosen->value), r);
}

/// \param t A type.
/// \return whether it is a character type of one byte (Clang's isOneByteCharacterType()).
static bool isOneByteCharacter(QualType t) {
  TypeKind k = QualType_kind(t);
  return k == TY_CHAR || k == TY_SCHAR || k == TY_UCHAR;
}

/// Read one character of a string compared.
///
/// \param ev The evaluation.
/// \param evaluated Whether it is evaluated.
/// \param a The address of the character.
/// \param loc Where the read is: the call.
/// \param out Receives the character, zero-extended from its type's width.
/// \param run Receives the number of characters from it on that have its value at once (see
///   SemaConst_readAddress()), at least 1.
/// \return whether the read has an integer value.
static bool readUnit(
    Evaluation *ev,
    bool evaluated,
    const ConstAddress *a,
    SMLoc loc,
    uint64_t *out,
    uint64_t *run) {
  NodeResult r;
  SemaConst_readAddress(ev, evaluated, a, a->mostDerivedType, loc, &r, run);
  if (!r.hasValue || r.value.kind != CONST_VALUE_INT || !ConstValue_isKnown(&r.value))
    return false;
  unsigned width = TypeTable_intWidth(ev->s->types, QualType_kind(a->mostDerivedType));
  uint64_t mask = width >= 64 ? UINT64_MAX : (UINT64_C(1) << width) - 1;
  *out = ConstValue_int(&r.value).lo & mask;
  return true;
}

/// `__builtin_strcmp`, `__builtin_strncmp` and `__builtin_memcmp` (Clang's evaluation of
/// them): the characters read in turn through the evaluator, from the addresses the arguments
/// give, as unsigned characters, -1, 0 or 1; strings stop at their null character, a length of
/// 0 compares equal without a read. A null pointer is Clang's note `read of dereferenced null
/// pointer...` at the call; memcmp of arrays of other types than the one-byte characters its
/// note CONST_PROBLEM_MEMCMP_UNSUPPORTED. Clang reads the characters one by one, without a limit
/// on the steps; here a stretch of characters that hold one value in both (a hole, a GNU range,
/// the zeros after a string) is one step, the same characters skipped at once, so that the cost
/// is bounded by the initializers rather than by the bounds of the arrays; a step allocates
/// nothing.
///
/// \param ev The evaluation.
/// \param e The call.
/// \param evaluated Whether it is evaluated.
/// \param id The builtin.
/// \param kids The results of the arguments, with values.
/// \param r Receives the result.
static void foldCompare(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    BuiltinId id,
    const NodeResult *kids,
    NodeResult *r) {
  if (kids[0].value.kind != CONST_VALUE_ADDRESS || kids[1].value.kind != CONST_VALUE_ADDRESS) {
    fail(ev, e, evaluated, r);
    return;
  }
  uint64_t max = UINT64_MAX;
  if (id != BUILTIN_STRCMP) {
    const ConstValue *n = &kids[2].value;
    if (n->kind != CONST_VALUE_INT) {
      fail(ev, e, evaluated, r);
      return;
    }
    if (!ConstValue_isKnown(n)) {
      unknownResult(ev, e, evaluated, n->unknownCause, r);
      return;
    }
    max = ConstValue_int(n).lo;
  }
  if (!max) {
    intResult(ev, e, Int128_fromU64(0), r);
    return;
  }
  ConstAddress a = kids[0].value.u.a, b = kids[1].value.u.a;
  SMLoc loc = SemaConst_exprLoc(e);
  ConstDetail d;
  SemaConst_startDetail(&d);
  if (a.invalid || b.invalid) {
    // The path is unknown: the problem that made it so is the note, if any.
    SemaConst_noValue(r);
    return;
  }
  if (a.isNull || b.isNull) {
    d.problem = CONST_PROBLEM_READ_NULL;
    d.hasValue = false;
    SemaConst_noValue(r);
    SemaConst_record(ev, evaluated, CONST_PROBLEM_READ_NULL, &d, loc, NULL);
    return;
  }
  if (id == BUILTIN_MEMCMP &&
      (!isOneByteCharacter(a.mostDerivedType) || !isOneByteCharacter(b.mostDerivedType))) {
    d.problem = CONST_PROBLEM_MEMCMP_UNSUPPORTED;
    d.hasValue = false;
    d.addressTypes[0] = a.mostDerivedType;
    d.addressTypes[1] = b.mostDerivedType;
    SemaConst_noValue(r);
    SemaConst_record(ev, evaluated, CONST_PROBLEM_MEMCMP_UNSUPPORTED, &d, loc, NULL);
    return;
  }
  bool stopAtNull = id != BUILTIN_MEMCMP;
  // The last entries of the two paths as they move, written in place.
  ConstPathEntry *scratch = BumpAlloc_alloc(ev->s->cur, 2 * sizeof(ConstPathEntry));
  while (max) {
    ++ev->s->compareSteps;
    uint64_t ca, cb, runA, runB;
    if (!readUnit(ev, evaluated, &a, loc, &ca, &runA) ||
        !readUnit(ev, evaluated, &b, loc, &cb, &runB)) {
      SemaConst_noValue(r);
      return;
    }
    if (ca != cb) {
      intResult(ev, e, Int128_fromS64(ca < cb ? -1 : 1), r);
      return;
    }
    if (stopAtNull && !ca)
      break;
    // The characters on to the end of the shorter stretch are the same: on past them as Clang
    // goes on one element at a time (HandleLValueArrayAdjustment()), within the bounds or one
    // past the end, where the next read fails.
    uint64_t count = runA < runB ? runA : runB;
    if (count > max)
      count = max;
    max -= count;
    ConstProblem pa = ConstAddress_step(&a, Int128_fromU64(count), 1, &scratch[0], &d);
    SemaConst_record(ev, evaluated, pa, &d, loc, NULL);
    ConstProblem pb = ConstAddress_step(&b, Int128_fromU64(count), 1, &scratch[1], &d);
    SemaConst_record(ev, evaluated, pb, &d, loc, NULL);
  }
  intResult(ev, e, Int128_fromU64(0), r);
}

/// \param ptr The address argument of a lock-free builtin, converted to `const volatile void *`.
/// \param size A size, a power of two or 0.
/// \return whether the address tells that its object is aligned to \p size: a null pointer
///   constant, which stands for an object of the usual alignment, or, before the implicit
///   conversions, an array or a pointer whose elements are.
static bool isAlignedToSize(const Expr *ptr, uint64_t size) {
  for (; ptr->kind == EXPR_IMPLICIT_CAST; ptr = ptr->u.cast.operand) {
    if (ptr->u.cast.castKind == CAST_NULL_TO_POINTER)
      return true;
  }
  QualType t = QualType_valueType(ptr->type);
  if (QualType_kind(t) == TY_ARRAY)
    t = ArrayType_element(t);
  else if (QualType_kind(t) == TY_POINTER)
    t = PointerType_pointee(t);
  else if (QualType_kind(t) != TY_FUNCTION)
    return false;
  // Clang aligns every function to 4.
  if (QualType_kind(t) == TY_FUNCTION)
    return size <= 4;
  return QualType_isComplete(t) && QualType_alignOf(t) >= size;
}

/// `__c11_atomic_is_lock_free`, `__atomic_is_lock_free` and `__atomic_always_lock_free`, as Clang
/// folds them: true for a size that the target's instructions take, a power of two (or 0), when the
/// object is known to be aligned to it (see isAlignedToSize()), as those of an atomic type and of
/// size 1 are. Anything else is known when the program runs: no constant, but for
/// `__atomic_always_lock_free`, which is false.
///
/// \param ev The evaluation.
/// \param e The call.
/// \param evaluated Whether it is evaluated.
/// \param id The builtin.
/// \param kid The result of the size.
/// \param r Receives the result.
static void foldLockFree(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    BuiltinId id,
    const NodeResult *kid,
    NodeResult *r) {
  if (kid->value.kind != CONST_VALUE_INT || !ConstValue_isKnown(&kid->value)) {
    // An address given as the size: Clang wants a number.
    SemaConst_noValue(r);
    SemaConst_recordFailure(ev, evaluated, SemaConst_exprLoc(e->u.call.args[0]));
    return;
  }
  uint64_t size = ConstValue_int(&kid->value).lo;
  bool yes = size <= TypeTable_target(ev->s->types)->maxAtomicInlineSize &&
      (size & (size - 1)) == 0 &&
      (size == 1 || id == BUILTIN_C11_ATOMIC_IS_LOCK_FREE ||
       isAlignedToSize(e->u.call.args[1], size));
  if (yes || id == BUILTIN_ATOMIC_ALWAYS_LOCK_FREE)
    intResult(ev, e, Int128_fromU64(yes), r);
  else
    fail(ev, e, evaluated, r);
}

QualType SemaConst_undecidedCall(BuiltinId id, const NodeResult *kids, unsigned count) {
  const QualType none = {NULL, 0};
  const NodeResult *decider;
  switch (id) {
  case BUILTIN_CLZ:
  case BUILTIN_CTZ:
    // Of 0.
    decider = &kids[0];
    break;
  case BUILTIN_ALIGN_UP:
  case BUILTIN_ALIGN_DOWN:
  case BUILTIN_IS_ALIGNED:
    // For an alignment that is not a power of 2.
    decider = &kids[1];
    break;
  case BUILTIN_STRNCMP:
  case BUILTIN_MEMCMP:
    // Past the end of an object.
    decider = &kids[2];
    break;
  case BUILTIN_FPCLASSIFY: {
    // Where the argument selected has no value.
    bool all = true;
    for (unsigned i = 1; i < count; ++i)
      all = all && kids[i].hasValue;
    if (all)
      return none;
    decider = &kids[0];
    break;
  }
  default:
    return none;
  }
  return count && !ConstValue_isKnown(&decider->value) ? decider->value.unknownCause : none;
}

bool SemaConst_foldBuiltin(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    BuiltinId id,
    const NodeResult *kids,
    NodeResult *r) {
  unsigned count = SemaConst_builtinChildCount(e, id);
  switch (id) {
  case BUILTIN_EXPECT:
  case BUILTIN_CLZ:
  case BUILTIN_CTZ:
  case BUILTIN_POPCOUNT:
  case BUILTIN_PARITY:
  case BUILTIN_FFS:
  case BUILTIN_CLRSB:
  case BUILTIN_BSWAP:
  case BUILTIN_FABS:
  case BUILTIN_COPYSIGN:
  case BUILTIN_FMAX:
  case BUILTIN_FMIN:
  case BUILTIN_ISNAN:
  case BUILTIN_ISINF:
  case BUILTIN_ISFINITE:
  case BUILTIN_ISNORMAL:
  case BUILTIN_ISINF_SIGN:
  case BUILTIN_STRCMP:
  case BUILTIN_STRNCMP:
  case BUILTIN_MEMCMP:
  case BUILTIN_C11_ATOMIC_IS_LOCK_FREE:
  case BUILTIN_ATOMIC_IS_LOCK_FREE:
  case BUILTIN_ATOMIC_ALWAYS_LOCK_FREE:
    break;
  case BUILTIN_FPCLASSIFY:
    if (count)
      foldFpclassify(ev, e, evaluated, kids, r);
    else
      fail(ev, e, evaluated, r);
    return true;
  default:
    return false;
  }
  if (!count) {
    fail(ev, e, evaluated, r);
    return true;
  }
  for (unsigned i = 0; i < count; ++i) {
    if (!kids[i].hasValue) {
      // Its own failure is recorded.
      SemaConst_noValue(r);
      return true;
    }
  }
  switch (id) {
  case BUILTIN_EXPECT: {
    // The first argument, converted to `long` already: a number, or an address given as one,
    // which is not an integer constant expression.
    ConstDetail d;
    if (kids[0].value.kind == CONST_VALUE_ADDRESS) {
      SemaConst_addressValue(r, e->type, &kids[0].value.u.a);
      break;
    }
    r->hasValue = true;
    r->ice = ICE_YES;
    ConstValue_convert(ev->s->types, &kids[0].value, e->type, &r->value, &d);
    break;
  }
  case BUILTIN_FABS:
  case BUILTIN_COPYSIGN:
  case BUILTIN_FMAX:
  case BUILTIN_FMIN:
    foldFloat(ev, e, evaluated, id, kids, r);
    break;
  case BUILTIN_ISNAN:
  case BUILTIN_ISINF:
  case BUILTIN_ISFINITE:
  case BUILTIN_ISNORMAL:
  case BUILTIN_ISINF_SIGN:
    foldClass(ev, e, evaluated, id, &kids[0], r);
    break;
  case BUILTIN_STRCMP:
  case BUILTIN_STRNCMP:
  case BUILTIN_MEMCMP:
    foldCompare(ev, e, evaluated, id, kids, r);
    break;
  case BUILTIN_C11_ATOMIC_IS_LOCK_FREE:
  case BUILTIN_ATOMIC_IS_LOCK_FREE:
  case BUILTIN_ATOMIC_ALWAYS_LOCK_FREE:
    foldLockFree(ev, e, evaluated, id, &kids[0], r);
    break;
  default:
    foldBits(ev, e, evaluated, id, &kids[0], r);
    break;
  }
  return true;
}
