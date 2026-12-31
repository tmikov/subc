/// \file ConstAddress.c
/// The operations on address constants (declared in ConstValue.h): Clang 18's LValue and
/// SubobjectDesignator, their pointer arithmetic, differences, comparisons and truth, the checks
/// that an address may be a constant, and the texts of their problems in Clang's notes.

#include "ConstValueInternal.h"
#include "Decl.h"
#include "Expr.h"

#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

/// The bound Clang assumes for an array of unknown bound (its AssumedSizeForUnsizedArray).
#define UNSIZED_ARRAY_BOUND (UINT64_MAX / 2)

// ---------------------------------------------------------------------------------------------
// Bases and paths

void ConstAddress_initDecl(ConstAddress *a, const Decl *decl, QualType type) {
  memset(a, 0, sizeof(*a));
  a->baseKind = CONST_BASE_DECL;
  a->base.decl = decl->first;
  a->baseType = type;
  a->mostDerivedType = type;
}

void ConstAddress_initString(ConstAddress *a, const Expr *literal) {
  assert(
      (literal->kind == EXPR_STRING_LITERAL || literal->kind == EXPR_PREDEFINED) &&
      "a string literal");
  memset(a, 0, sizeof(*a));
  a->baseKind = CONST_BASE_STRING;
  a->base.string = literal;
  a->baseType = literal->type;
  a->mostDerivedType = literal->type;
}

void ConstAddress_initCompoundLiteral(ConstAddress *a, const ConstCompoundLiteral *literal) {
  memset(a, 0, sizeof(*a));
  a->baseKind = CONST_BASE_COMPOUND_LITERAL;
  a->base.literal = literal;
  a->baseType = literal->type;
  a->mostDerivedType = literal->type;
}

void ConstAddress_initMember(ConstAddress *a, const Expr *member) {
  assert(member->kind == EXPR_MEMBER && "a member access");
  memset(a, 0, sizeof(*a));
  a->baseKind = CONST_BASE_MEMBER;
  a->base.member = member;
  a->baseType = member->type;
  a->mostDerivedType = member->type;
}

void ConstAddress_initNull(ConstAddress *a, QualType pointee) {
  memset(a, 0, sizeof(*a));
  a->baseKind = CONST_BASE_NONE;
  a->isNull = true;
  a->mostDerivedType = pointee;
}

void ConstAddress_initInteger(ConstAddress *a, uint64_t value) {
  memset(a, 0, sizeof(*a));
  a->baseKind = CONST_BASE_NONE;
  a->offset = value;
  a->invalid = true;
}

void ConstValue_initAddress(ConstValue *v, QualType type, const ConstAddress *a) {
  memset(v, 0, sizeof(*v));
  v->type = type;
  v->kind = CONST_VALUE_ADDRESS;
  v->known = true;
  v->u.a = *a;
}

/// \param a An address.
/// \return the number of entries of its path.
static uint32_t pathLength(const ConstAddress *a) {
  return a->path ? a->path->length : 0;
}

/// Fill an entry of a path.
///
/// \param e The entry to fill.
/// \param parent The entry before it, or NULL; may be \p e's old parent.
/// \param record The structure or union of a member; a NULL type for an array element.
/// \param index The index of the member or of the element.
/// \return \p e.
static const ConstPathEntry *
writeEntry(ConstPathEntry *e, const ConstPathEntry *parent, QualType record, uint64_t index) {
  e->parent = parent;
  e->record = record;
  e->index = index;
  e->length = parent ? parent->length + 1 : 1;
  return e;
}

/// \param alloc The arena of the entries of the path.
/// \param parent The entry before the new one, or NULL.
/// \param record The structure or union of a member; a NULL type for an array element.
/// \param index The index of the member or of the element.
/// \return a new entry after \p parent.
static const ConstPathEntry *
pushEntry(BumpAlloc *alloc, const ConstPathEntry *parent, QualType record, uint64_t index) {
  return writeEntry(BumpAlloc_alloc(alloc, sizeof(ConstPathEntry)), parent, record, index);
}

/// The entry that replaces the last one of a path.
///
/// \param alloc The arena a new entry is made in if \p scratch is NULL.
/// \param scratch An entry its caller owns to write instead, or NULL (see ConstAddress_step()).
/// \param parent The entry before the new one, or NULL.
/// \param record The structure or union of a member; a NULL type for an array element.
/// \param index The index of the member or of the element.
/// \return the entry.
static const ConstPathEntry *replaceEntry(
    BumpAlloc *alloc,
    ConstPathEntry *scratch,
    const ConstPathEntry *parent,
    QualType record,
    uint64_t index) {
  if (scratch)
    return writeEntry(scratch, parent, record, index);
  return pushEntry(alloc, parent, record, index);
}

void ConstAddress_invalidate(ConstAddress *a) {
  a->invalid = true;
  a->path = NULL;
}

/// \param a An address whose path is known.
/// \return whether the subobject it designates is the first element of an array of unknown bound
///   (Clang's isMostDerivedAnUnsizedArray()).
static bool isUnsizedElement(const ConstAddress *a) {
  return pathLength(a) == 1 && a->firstEntryIsUnsizedArray;
}

bool ConstAddress_isOnePastTheEnd(const ConstAddress *a) {
  assert(!a->invalid && "a known path");
  if (a->onePastTheEnd)
    return true;
  return !isUnsizedElement(a) && a->mostDerivedIsArrayElement &&
      a->path->index == a->mostDerivedArraySize;
}

QualType ConstAddress_subobjectType(const ConstAddress *a) {
  assert(!a->invalid && "a known path");
  return a->mostDerivedType;
}

/// Record a problem that keeps the value.
///
/// \param d The detail.
/// \param p The problem.
/// \return \p p.
static ConstProblem keep(ConstDetail *d, ConstProblem p) {
  if (d->problem == CONST_PROBLEM_NONE)
    ConstValue_setProblem(d, p, false);
  return p;
}

/// Record a problem without a value.
///
/// \param d The detail.
/// \param p The problem.
/// \return \p p.
static ConstProblem fail(ConstDetail *d, ConstProblem p) {
  ConstValue_setProblem(d, p, false);
  d->hasValue = false;
  return p;
}

/// Clang's checkNullPointer(): a null pointer (whose path is known) cannot designate a
/// subobject; its path becomes unknown.
///
/// \param a The address.
/// \param kind What is done to it.
/// \param d The detail, which records CONST_PROBLEM_NULL_SUBOBJECT.
/// \return whether the path is known and \p a is not a null pointer.
static bool checkNull(ConstAddress *a, ConstSubobjectKind kind, ConstDetail *d) {
  if (a->invalid)
    return false;
  if (a->isNull) {
    keep(d, CONST_PROBLEM_NULL_SUBOBJECT);
    d->subobjectKind = kind;
    ConstAddress_invalidate(a);
    return false;
  }
  return true;
}

/// Clang's checkSubobject(): whether a subobject of what \p a designates may be added to its
/// path: not of a null pointer (but for an array's decay), not past the end of an object (its
/// path becomes unknown). An array of unknown bound has at least the element designated.
///
/// \param a The address.
/// \param kind What is done to it.
/// \param d The detail.
/// \return whether the entry may be added.
static bool checkSubobject(ConstAddress *a, ConstSubobjectKind kind, ConstDetail *d) {
  if (kind != CONST_SUBOBJECT_ARRAY_ELEMENT && !checkNull(a, kind, d))
    return false;
  if (a->invalid)
    return false;
  if (ConstAddress_isOnePastTheEnd(a)) {
    keep(d, CONST_PROBLEM_PAST_END_SUBOBJECT);
    d->subobjectKind = kind;
    ConstAddress_invalidate(a);
    return false;
  }
  return true;
}

ConstProblem ConstAddress_member(
    BumpAlloc *alloc,
    ConstAddress *a,
    QualType record,
    size_t index,
    ConstDetail *d) {
  ConstValue_detailInit(d);
  const RecordMember *m = RecordType_member(record, index);
  if (m->bitWidth >= 0) {
    // A bit-field has no address; a read of one goes through the value of its record.
    d->hasValue = false;
    return CONST_PROBLEM_NONE;
  }
  uint64_t offset = RecordType_memberBitOffset(record, index) / 8;
  a->offset += offset;
  if (offset)
    a->isNull = false;
  if (checkSubobject(a, CONST_SUBOBJECT_FIELD, d)) {
    a->path = pushEntry(alloc, a->path, record, index);
    a->mostDerivedType = m->type;
    a->mostDerivedIsArrayElement = false;
    a->mostDerivedArraySize = 0;
  }
  return d->problem;
}

ConstProblem ConstAddress_decay(BumpAlloc *alloc, ConstAddress *a, QualType array, ConstDetail *d) {
  ConstValue_detailInit(d);
  QualType elem = ArrayType_element(array);
  if (ArrayType_bound(array) == ARRAY_BOUND_CONSTANT && !QualType_isVariableArray(array)) {
    if (checkSubobject(a, CONST_SUBOBJECT_ARRAY_ELEMENT, d)) {
      a->path = pushEntry(alloc, a->path, (QualType){NULL, 0}, 0);
      a->mostDerivedType = elem;
      a->mostDerivedIsArrayElement = true;
      a->mostDerivedArraySize = ArrayType_size(array);
    }
    return d->problem;
  }
  if (pathLength(a)) {
    ConstAddress_invalidate(a);
    return keep(d, CONST_PROBLEM_UNSIZED_ARRAY_DECAY);
  }
  if (checkSubobject(a, CONST_SUBOBJECT_ARRAY_ELEMENT, d)) {
    a->firstEntryIsUnsizedArray = true;
    a->path = pushEntry(alloc, a->path, (QualType){NULL, 0}, 0);
    a->mostDerivedType = elem;
    a->mostDerivedIsArrayElement = true;
    a->mostDerivedArraySize = UNSIZED_ARRAY_BOUND;
  }
  return d->problem;
}

/// Clang's adjustIndex(): move the index of the array element the path of \p a ends in by
/// \p count, checking the bounds.
///
/// \param alloc The arena of the entries of the path.
/// \param scratch The entry to write the new last entry of the path to, or NULL to make one in
///   \p alloc (see ConstAddress_step()).
/// \param a The address, its path known.
/// \param count The number of elements, not 0.
/// \param d The detail.
static void adjustIndex(
    BumpAlloc *alloc,
    ConstPathEntry *scratch,
    ConstAddress *a,
    Int128 count,
    ConstDetail *d) {
  const ConstPathEntry *last = a->path;
  if (isUnsizedElement(a)) {
    keep(d, CONST_PROBLEM_UNSIZED_ARRAY_INDEX);
    a->path = replaceEntry(alloc, scratch, last->parent, last->record, last->index + count.lo);
    return;
  }
  bool isArray = a->mostDerivedIsArrayElement;
  uint64_t index = isArray ? last->index : (uint64_t)a->onePastTheEnd;
  uint64_t bound = isArray ? a->mostDerivedArraySize : 1;
  Int128 low = Int128_neg(Int128_fromU64(index));
  Int128 high = Int128_fromU64(bound - index);
  if (Int128_scmp(count, low) < 0 || Int128_scmp(count, high) > 0) {
    keep(d, CONST_PROBLEM_ARRAY_INDEX);
    if (d->problem == CONST_PROBLEM_ARRAY_INDEX) {
      d->operand = Int128_add(count, Int128_fromU64(index));
      d->operandSigned = true;
      d->arraySize = bound;
      d->nonArray = !isArray;
    }
    ConstAddress_invalidate(a);
    return;
  }
  index += count.lo;
  if (isArray)
    a->path = replaceEntry(alloc, scratch, last->parent, last->record, index);
  else
    a->onePastTheEnd = index != 0;
}

/// ConstAddress_adjust() and ConstAddress_step().
///
/// \param alloc The arena of a new entry, or NULL with \p scratch.
/// \param scratch The entry to write a new last entry of the path to, or NULL.
/// \param a The address, changed.
/// \param count The number of elements, negative to move back.
/// \param size The size of an element in bytes.
/// \param d Receives what the operation reports.
/// \return the problem.
static ConstProblem adjust(
    BumpAlloc *alloc,
    ConstPathEntry *scratch,
    ConstAddress *a,
    Int128 count,
    uint64_t size,
    ConstDetail *d) {
  ConstValue_detailInit(d);
  if (Int128_isZero(count))
    return CONST_PROBLEM_NONE;
  a->offset += size * count.lo;
  if (checkNull(a, CONST_SUBOBJECT_ARITHMETIC, d))
    adjustIndex(alloc, scratch, a, count, d);
  a->isNull = false;
  return d->problem;
}

ConstProblem ConstAddress_adjust(
    BumpAlloc *alloc,
    ConstAddress *a,
    Int128 count,
    uint64_t size,
    ConstDetail *d) {
  return adjust(alloc, NULL, a, count, size, d);
}

ConstProblem ConstAddress_step(
    ConstAddress *a,
    Int128 count,
    uint64_t size,
    ConstPathEntry *scratch,
    ConstDetail *d) {
  return adjust(NULL, scratch, a, count, size, d);
}

/// The entries of a path, from the first.
typedef struct PathArray {
  /// The entries; \c inline_ or allocated.
  const ConstPathEntry **items;
  /// The number of entries.
  uint32_t count;
  /// Room for a short path.
  const ConstPathEntry *inline_[16];
} PathArray;

/// Collect the entries of the path of \p a, from the first.
///
/// \param p The array to fill (released with pathArrayDone()).
/// \param a An address whose path is known.
static void pathArrayInit(PathArray *p, const ConstAddress *a) {
  p->count = pathLength(a);
  p->items = p->count <= 16 ? p->inline_ : xmalloc(p->count * sizeof(*p->items));
  uint32_t i = p->count;
  for (const ConstPathEntry *e = a->path; e; e = e->parent)
    p->items[--i] = e;
}

/// Release what pathArrayInit() allocated.
///
/// \param p The array.
static void pathArrayDone(PathArray *p) {
  if (p->items != p->inline_)
    free(p->items);
}

bool ConstAddress_isAtEnd(const ConstAddress *a) {
  assert(!a->invalid && "a known path");
  PathArray p;
  pathArrayInit(&p, a);
  QualType t = a->baseType;
  bool atEnd = true;
  for (uint32_t i = 0; i < p.count && atEnd; ++i) {
    const ConstPathEntry *e = p.items[i];
    if (e->record.type) {
      atEnd = RecordType_isLastMember(e->record, (size_t)e->index);
      t = RecordType_member(e->record, (size_t)e->index)->type;
      continue;
    }
    // Nothing is known of the bound of an array without one, so any element may be its last.
    bool unsized = i == 0 && a->firstEntryIsUnsizedArray;
    atEnd = i + 1 == p.count || unsized || e->index + 1 == ArrayType_size(t);
    t = ArrayType_element(t);
  }
  pathArrayDone(&p);
  return atEnd;
}

/// Clang's FindDesignatorMismatch().
///
/// \param a The entries of a path.
/// \param b The entries of another path from the same base.
/// \param wasArrayIndex Receives whether they differ in an array index.
/// \return the number of leading entries they share.
static uint32_t findMismatch(const PathArray *a, const PathArray *b, bool *wasArrayIndex) {
  uint32_t n = a->count < b->count ? a->count : b->count;
  *wasArrayIndex = false;
  for (uint32_t i = 0; i < n; ++i) {
    const ConstPathEntry *x = a->items[i], *y = b->items[i];
    if (x->index != y->index || x->record.type != y->record.type) {
      *wasArrayIndex = !x->record.type;
      return i;
    }
  }
  return n;
}

/// Clang's AreElementsOfSameArray().
///
/// \param a An address whose path is known.
/// \param b An address of the same base whose path is known.
/// \return whether they designate elements of the same array (or the same non-array object).
static bool sameArray(const ConstAddress *a, const ConstAddress *b) {
  if (pathLength(a) != pathLength(b))
    return false;
  PathArray pa, pb;
  pathArrayInit(&pa, a);
  pathArrayInit(&pb, b);
  bool wasArrayIndex;
  uint32_t common = findMismatch(&pa, &pb, &wasArrayIndex);
  bool same = common >= pa.count - (a->mostDerivedIsArrayElement ? 1 : 0);
  pathArrayDone(&pa);
  pathArrayDone(&pb);
  return same;
}

ConstProblem ConstAddress_difference(
    TypeTable *tt,
    const ConstAddress *a,
    const ConstAddress *b,
    QualType pointee,
    uint64_t size,
    QualType type,
    ConstValue *out,
    ConstDetail *d) {
  ConstValue_detailInit(d);
  assert(ConstAddress_sameBase(a, b) && "pointers into the same object");
  if (!a->invalid && !b->invalid && !sameArray(a, b))
    keep(d, CONST_PROBLEM_NOT_SAME_ARRAY);
  if (size == 0) {
    fail(d, CONST_PROBLEM_SUBTRACT_ZERO_SIZE);
    d->type = pointee;
    return d->problem;
  }
  // The offsets as signed 64-bit numbers, their difference exact, divided toward zero.
  Int128 diff = Int128_sub(Int128_fromS64((int64_t)a->offset), Int128_fromS64((int64_t)b->offset));
  Int128 quotient, remainder;
  Int128_sdivmod(diff, Int128_fromU64(size), &quotient, &remainder);
  ConstValue_setResult(out, d, tt, type, quotient);
  if (Int128_scmp(ConstValue_int(out), quotient) != 0) {
    // Clang's HandleOverflow(): the value wraps.
    if (d->problem == CONST_PROBLEM_NONE) {
      ConstValue_setProblem(d, CONST_PROBLEM_OVERFLOW, true);
      d->exact = Int256_fromInt128(quotient, true);
    } else {
      d->undefined = true;
    }
  }
  return d->problem;
}

bool ConstAddress_sameBase(const ConstAddress *a, const ConstAddress *b) {
  if (a->baseKind != b->baseKind)
    return false;
  switch (a->baseKind) {
  case CONST_BASE_NONE:
    return true;
  case CONST_BASE_DECL:
    return a->base.decl == b->base.decl;
  case CONST_BASE_STRING:
    return a->base.string == b->base.string;
  case CONST_BASE_COMPOUND_LITERAL:
    return a->base.literal == b->base.literal;
  case CONST_BASE_MEMBER:
    return a->base.member == b->base.member;
  }
  return false;
}

bool ConstAddress_isTrue(const ConstAddress *a, bool *result) {
  if (a->baseKind == CONST_BASE_NONE) {
    *result = a->offset != 0;
    return true;
  }
  *result = true;
  return a->baseKind != CONST_BASE_DECL || !Decl_isWeak(a->base.decl->first);
}

bool ConstAddress_isGlobal(const ConstAddress *a) {
  if (a->isOfValue)
    return false;
  switch (a->baseKind) {
  case CONST_BASE_NONE:
  case CONST_BASE_STRING:
    return true;
  case CONST_BASE_DECL:
    return a->base.decl->kind == DECL_FUNCTION || a->base.decl->duration == STORAGE_STATIC;
  case CONST_BASE_COMPOUND_LITERAL:
    return a->base.literal->isStatic;
  case CONST_BASE_MEMBER:
    return false;
  }
  return false;
}

// ---------------------------------------------------------------------------------------------
// Comparisons

/// \param a An address.
/// \return whether its base is a literal (Clang's IsLiteralLValue()): a string literal or a
///   compound literal.
static bool isLiteral(const ConstAddress *a) {
  return a->baseKind == CONST_BASE_STRING || a->baseKind == CONST_BASE_COMPOUND_LITERAL;
}

/// \param a An address.
/// \return whether it is one past the end of its complete object (Clang's
///   isOnePastTheEndOfCompleteObject()).
static bool isPastCompleteObject(const ConstAddress *a) {
  if (a->baseKind == CONST_BASE_NONE)
    return false;
  if (!a->invalid && !ConstAddress_isOnePastTheEnd(a))
    return false;
  if (!QualType_isComplete(a->baseType))
    return true;
  return QualType_hasConstantSize(a->baseType) && !QualType_isTooLarge(a->baseType) &&
      a->offset == QualType_sizeOf(a->baseType);
}

/// \param a An address.
/// \return whether its base is an object of an array type of size zero or of unknown bound
///   (Clang's isZeroSized()).
static bool isZeroSized(const ConstAddress *a) {
  if (a->baseKind != CONST_BASE_DECL || a->base.decl->kind != DECL_VAR)
    return false;
  QualType t = a->baseType;
  if (QualType_kind(t) != TY_ARRAY)
    return false;
  return !QualType_isComplete(t) ||
      (QualType_hasConstantSize(t) && !QualType_isTooLarge(t) && QualType_sizeOf(t) == 0);
}

/// Record a failed comparison of different bases, with the operands its text prints.
///
/// \param tt The table.
/// \param d The detail.
/// \param p The problem.
/// \param a The left operand.
/// \param b The right operand.
/// \param reversed Whether the text prints the right operand first.
/// \return \p p.
static ConstProblem failComparison(
    TypeTable *tt,
    ConstDetail *d,
    ConstProblem p,
    const ConstValue *a,
    const ConstValue *b,
    bool reversed) {
  fail(d, p);
  d->types = tt;
  d->addresses[0] = reversed ? b->u.a : a->u.a;
  d->addressTypes[0] = reversed ? b->type : a->type;
  d->addresses[1] = reversed ? a->u.a : b->u.a;
  d->addressTypes[1] = reversed ? a->type : b->type;
  return p;
}

/// Compare two addresses with different bases.
///
/// \param tt The table.
/// \param op The comparison.
/// \param a The left operand.
/// \param b The right operand.
/// \param equal Receives whether they are equal (false) when the comparison has a value.
/// \param d The detail.
/// \return the problem.
static ConstProblem compareBases(
    TypeTable *tt,
    ConstOp op,
    const ConstValue *a,
    const ConstValue *b,
    bool *equal,
    ConstDetail *d) {
  const ConstAddress *x = &a->u.a, *y = &b->u.a;
  *equal = false;
  if (op != CONST_OP_EQ && op != CONST_OP_NE)
    return failComparison(tt, d, CONST_PROBLEM_COMPARE_UNSPECIFIED, a, b, false);
  bool xNumeric = x->baseKind == CONST_BASE_NONE && x->offset != 0;
  bool yNumeric = y->baseKind == CONST_BASE_NONE && y->offset != 0;
  if (xNumeric || yNumeric)
    return failComparison(
        tt, d, CONST_PROBLEM_COMPARE_NUMERIC, a, b, y->baseKind == CONST_BASE_NONE);
  bool bothBased = x->baseKind != CONST_BASE_NONE && y->baseKind != CONST_BASE_NONE;
  if ((isLiteral(x) || isLiteral(y)) && bothBased)
    return failComparison(tt, d, CONST_PROBLEM_COMPARE_LITERALS, a, b, false);
  bool xWeak = x->baseKind == CONST_BASE_DECL && Decl_isWeak(x->base.decl->first);
  bool yWeak = y->baseKind == CONST_BASE_DECL && Decl_isWeak(y->base.decl->first);
  if (xWeak || yWeak) {
    failComparison(tt, d, CONST_PROBLEM_COMPARE_WEAK, a, b, !xWeak);
    d->decl = xWeak ? x->base.decl : y->base.decl;
    return d->problem;
  }
  if (x->baseKind != CONST_BASE_NONE && x->offset == 0 && isPastCompleteObject(y))
    return failComparison(tt, d, CONST_PROBLEM_COMPARE_PAST_END, a, b, true);
  if (y->baseKind != CONST_BASE_NONE && y->offset == 0 && isPastCompleteObject(x))
    return failComparison(tt, d, CONST_PROBLEM_COMPARE_PAST_END, a, b, false);
  if ((y->baseKind != CONST_BASE_NONE && isZeroSized(x)) ||
      (x->baseKind != CONST_BASE_NONE && isZeroSized(y)))
    return failComparison(tt, d, CONST_PROBLEM_COMPARE_ZERO_SIZED, a, b, false);
  return CONST_PROBLEM_NONE;
}

ConstProblem ConstAddress_compare(
    TypeTable *tt,
    ConstOp op,
    const ConstValue *a,
    const ConstValue *b,
    QualType type,
    ConstValue *out,
    ConstDetail *d) {
  ConstValue_detailInit(d);
  const ConstAddress *x = &a->u.a, *y = &b->u.a;
  int cmp;
  if (!ConstAddress_sameBase(x, y)) {
    bool equal;
    if (compareBases(tt, op, a, b, &equal, d) != CONST_PROBLEM_NONE)
      return d->problem;
    cmp = equal ? 0 : 1;
  } else {
    // Unsigned, in the width of a pointer.
    unsigned width = TypeTable_target(tt)->pointerSize * 8u;
    uint64_t mask = width >= 64 ? UINT64_MAX : (UINT64_C(1) << width) - 1;
    uint64_t l = x->offset & mask, r = y->offset & mask;
    bool relational = op != CONST_OP_EQ && op != CONST_OP_NE;
    if (x->baseKind != CONST_BASE_NONE && relational) {
      // Only addresses within the object compare.
      QualType base = x->baseType;
      if (!QualType_hasConstantSize(base) || QualType_isTooLarge(base) ||
          l > QualType_sizeOf(base) || r > QualType_sizeOf(base)) {
        d->hasValue = false;
        return CONST_PROBLEM_NONE;
      }
    }
    cmp = l < r ? -1 : l > r ? 1 : 0;
  }
  bool truth = false;
  switch (op) {
  case CONST_OP_LT:
    truth = cmp < 0;
    break;
  case CONST_OP_GT:
    truth = cmp > 0;
    break;
  case CONST_OP_LE:
    truth = cmp <= 0;
    break;
  case CONST_OP_GE:
    truth = cmp >= 0;
    break;
  case CONST_OP_EQ:
    truth = cmp == 0;
    break;
  case CONST_OP_NE:
    truth = cmp != 0;
    break;
  default:
    assert(false && "a comparison");
    break;
  }
  ConstValue_setResult(out, d, tt, type, Int128_fromU64(truth));
  return CONST_PROBLEM_NONE;
}

// ---------------------------------------------------------------------------------------------
// Texts

/// Append the name of the base of \p a, as Clang prints it.
///
/// \param tt The table.
/// \param a An address with a base.
/// \param out Receives the text.
static void formatBase(TypeTable *tt, const ConstAddress *a, StringBuffer *out) {
  switch (a->baseKind) {
  case CONST_BASE_DECL:
    StringBuffer_append(out, Decl_name(a->base.decl));
    return;
  case CONST_BASE_STRING:
    Expr_print(a->base.string, tt, false, out);
    return;
  case CONST_BASE_COMPOUND_LITERAL:
    Expr_print(a->base.literal->expr, tt, false, out);
    return;
  case CONST_BASE_MEMBER:
    Expr_print(a->base.member, tt, false, out);
    return;
  case CONST_BASE_NONE:
    break;
  }
  assert(false && "a base");
}

/// Append the name of a member as Clang prints the entry of a path: its name, or for an
/// anonymous member the name of its structure or union, `struct S::(anonymous at t.c:1:20)`.
///
/// \param record The structure or union.
/// \param index The index of the member.
/// \param out Receives the text.
static void formatMember(QualType record, uint64_t index, StringBuffer *out) {
  const RecordMember *m = RecordType_member(record, (size_t)index);
  if (m->name) {
    StringBuffer_append(out, m->name->str.data);
    return;
  }
  StringBuffer type;
  StringBuffer_init(&type);
  QualType_print(QualType_unqualified(m->type), &type);
  const char *at = strstr(type.data, " at ");
  StringBuffer_append(out, TypeKind_tagKeyword(QualType_kind(m->type)));
  StringBuffer_pushBack(out, ' ');
  const UniqString *parent = TagType_tag(record);
  if (parent)
    StringBuffer_appendSprintf(out, "%s::", parent->data);
  StringBuffer_append(out, "(anonymous");
  StringBuffer_append(out, at ? at : ")");
  StringBuffer_done(&type);
}

void ConstAddress_format(TypeTable *tt, const ConstAddress *a, QualType type, StringBuffer *out) {
  if (a->baseKind == CONST_BASE_NONE) {
    if (a->isNull) {
      StringBuffer_append(out, "0");
      return;
    }
    StringBuffer_pushBack(out, '(');
    QualType_print(type, out);
    StringBuffer_appendSprintf(out, ")%lld", (long long)(int64_t)a->offset);
    return;
  }
  if (a->invalid) {
    // No path: the offset, in elements of the type pointed to when it is a multiple of its size,
    // else in bytes.
    int64_t offset = (int64_t)a->offset;
    QualType pointee = QualType_kind(type) == TY_POINTER ? PointerType_pointee(type) : type;
    int64_t size = 0;
    if (QualType_hasConstantSize(pointee) && !QualType_isTooLarge(pointee))
      size = (int64_t)QualType_sizeOf(pointee);
    if (offset && (size == 0 || offset % size)) {
      StringBuffer_append(out, "(char*)");
      size = 1;
    }
    StringBuffer_pushBack(out, '&');
    formatBase(tt, a, out);
    if (offset)
      StringBuffer_appendSprintf(out, " + %lld", (long long)(offset / size));
    return;
  }
  StringBuffer_pushBack(out, '&');
  formatBase(tt, a, out);
  PathArray p;
  pathArrayInit(&p, a);
  for (uint32_t i = 0; i < p.count; ++i) {
    const ConstPathEntry *e = p.items[i];
    if (e->record.type) {
      StringBuffer_pushBack(out, '.');
      formatMember(e->record, e->index, out);
    } else {
      StringBuffer_appendSprintf(out, "[%llu]", (unsigned long long)e->index);
    }
  }
  pathArrayDone(&p);
  if (a->onePastTheEnd)
    StringBuffer_append(out, " + 1");
}

/// \param kind A ConstSubobjectKind.
/// \return what Clang's texts say was done.
static const char *subobjectText(unsigned kind) {
  switch (kind) {
  case CONST_SUBOBJECT_FIELD:
    return "access field of";
  case CONST_SUBOBJECT_ARRAY_ELEMENT:
    return "access array element of";
  default:
    return "perform pointer arithmetic on";
  }
}

void ConstAddress_formatProblem(ConstProblem p, const ConstDetail *d, StringBuffer *out) {
  char buf[INT128_DECIMAL_SIZE];
  switch (p) {
  case CONST_PROBLEM_INVALID_CAST:
    if (!d->castFrom.type) {
      StringBuffer_append(out, "this conversion is not allowed in a constant expression");
      return;
    }
    StringBuffer_append(out, "cast from ");
    QualType_printQuoted(d->castFrom, out);
    StringBuffer_append(out, " is not allowed in a constant expression");
    if (d->castFromValid)
      StringBuffer_append(out, " in C++ standards before C++2c");
    return;
  case CONST_PROBLEM_ARRAY_INDEX:
    Int128_toDecimal(d->operand, d->operandSigned, buf);
    StringBuffer_appendSprintf(out, "cannot refer to element %s of ", buf);
    if (d->nonArray) {
      StringBuffer_append(out, "non-array object");
    } else {
      StringBuffer_appendSprintf(
          out,
          "array of %llu element%s",
          (unsigned long long)d->arraySize,
          d->arraySize == 1 ? "" : "s");
    }
    StringBuffer_append(out, " in a constant expression");
    return;
  case CONST_PROBLEM_UNSIZED_ARRAY_INDEX:
    StringBuffer_append(
        out, "indexing of array without known bound is not allowed in a constant expression");
    return;
  case CONST_PROBLEM_UNSIZED_ARRAY_DECAY:
    StringBuffer_append(
        out, "array-to-pointer decay of array member without known bound is not supported");
    return;
  case CONST_PROBLEM_NULL_SUBOBJECT:
    StringBuffer_appendSprintf(out, "cannot %s null pointer", subobjectText(d->subobjectKind));
    return;
  case CONST_PROBLEM_PAST_END_SUBOBJECT:
    StringBuffer_appendSprintf(
        out, "cannot %s pointer past the end of object", subobjectText(d->subobjectKind));
    return;
  case CONST_PROBLEM_NOT_SAME_ARRAY:
    StringBuffer_append(out, "subtracted pointers are not elements of the same array");
    return;
  case CONST_PROBLEM_READ_INACTIVE_MEMBER:
    StringBuffer_appendSprintf(
        out,
        "read of member '%s' of union with active member '%s' is not allowed in a constant "
        "expression",
        d->members[0],
        d->members[1]);
    return;
  case CONST_PROBLEM_READ_CONST:
  case CONST_PROBLEM_READ_COMPOUND_LITERAL:
    StringBuffer_append(out, "subexpression not valid in a constant expression");
    return;
  case CONST_PROBLEM_COMPARE_UNSPECIFIED:
  case CONST_PROBLEM_COMPARE_ZERO_SIZED:
    StringBuffer_append(
        out,
        p == CONST_PROBLEM_COMPARE_UNSPECIFIED ? "comparison between '"
                                               : "comparison of pointers '");
    ConstAddress_format(d->types, &d->addresses[0], d->addressTypes[0], out);
    StringBuffer_append(out, "' and '");
    ConstAddress_format(d->types, &d->addresses[1], d->addressTypes[1], out);
    StringBuffer_append(
        out,
        p == CONST_PROBLEM_COMPARE_UNSPECIFIED ? "' has unspecified value"
                                               : "' to unrelated zero-sized objects");
    return;
  case CONST_PROBLEM_COMPARE_NUMERIC:
    StringBuffer_append(out, "comparison of numeric address '");
    ConstAddress_format(d->types, &d->addresses[0], d->addressTypes[0], out);
    StringBuffer_append(out, "' with pointer '");
    ConstAddress_format(d->types, &d->addresses[1], d->addressTypes[1], out);
    StringBuffer_append(out, "' can only be performed at runtime");
    return;
  case CONST_PROBLEM_COMPARE_LITERALS:
    StringBuffer_append(out, "comparison of addresses of literals has unspecified value");
    return;
  case CONST_PROBLEM_COMPARE_WEAK:
    StringBuffer_append(out, "comparison against address of weak declaration '");
    ConstAddress_format(d->types, &d->addresses[0], d->addressTypes[0], out);
    StringBuffer_append(out, "' can only be performed at runtime");
    return;
  case CONST_PROBLEM_COMPARE_PAST_END:
    StringBuffer_append(out, "comparison against pointer '");
    ConstAddress_format(d->types, &d->addresses[0], d->addressTypes[0], out);
    StringBuffer_append(
        out, "' that points past the end of a complete object has unspecified value");
    return;
  case CONST_PROBLEM_SUBTRACT_ZERO_SIZE:
    StringBuffer_append(out, "subtraction of pointers to type ");
    QualType_printQuoted(d->type, out);
    StringBuffer_append(out, " of zero size");
    return;
  case CONST_PROBLEM_READ_NULL:
    StringBuffer_append(
        out, "read of dereferenced null pointer is not allowed in a constant expression");
    return;
  case CONST_PROBLEM_VAR_INIT_UNKNOWN:
    StringBuffer_appendSprintf(out, "initializer of '%s' is unknown", Decl_name(d->decl));
    return;
  case CONST_PROBLEM_VAR_INIT_NOT_CONSTANT:
    StringBuffer_appendSprintf(
        out, "initializer of '%s' is not a constant expression", Decl_name(d->decl));
    return;
  case CONST_PROBLEM_VAR_INIT_ERROR:
    StringBuffer_appendSprintf(
        out, "read of variable '%s' of non-integral, non-enumeration type ", Decl_name(d->decl));
    QualType_printQuoted(d->type, out);
    StringBuffer_append(out, " is not allowed in a constant expression");
    return;
  case CONST_PROBLEM_VAR_INIT_WEAK:
    StringBuffer_appendSprintf(
        out,
        "initializer of weak variable '%s' is not considered constant because it may be "
        "different at runtime",
        Decl_name(d->decl));
    return;
  case CONST_PROBLEM_ALIGNMENT_COMPUTE:
    Int128_toDecimal(d->operand, false, buf);
    StringBuffer_appendSprintf(
        out, "cannot constant evaluate whether run-time alignment is at least %s", buf);
    return;
  case CONST_PROBLEM_ALIGNMENT_ADJUST:
    Int128_toDecimal(d->operand, false, buf);
    StringBuffer_appendSprintf(
        out, "cannot constant evaluate the result of adjusting alignment to %s", buf);
    return;
  case CONST_PROBLEM_MEMCMP_UNSUPPORTED:
    StringBuffer_append(out, "constant evaluation of '__builtin_memcmp' between arrays of types ");
    QualType_printQuoted(d->addressTypes[0], out);
    StringBuffer_append(out, " and ");
    QualType_printQuoted(d->addressTypes[1], out);
    StringBuffer_append(
        out, " is not supported; only arrays of narrow character types can be compared");
    return;
  default:
    break;
  }
  assert(false && "a problem of addresses");
}
