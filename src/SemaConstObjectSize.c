/// \file SemaConstObjectSize.c
/// `__builtin_object_size` and `__builtin_dynamic_object_size` in the constant evaluator (see
/// SemaConst.c), as Clang 18's evaluator folds them (its tryEvaluateBuiltinObjectSize()): the bytes
/// from an address to the end of the object it is in, or of the part of it. The address may be
/// behind side effects (`(n++, arr)`), which are not evaluated, and it may be that of a member of
/// something nothing is known of (`p->a`), whose own size is known.

#include "SemaConstInternal.h"

#include "Init.h"
#include "SemaTag.h"

#include <stdlib.h>
#include <string.h>

const Expr *SemaConst_objectSizeOperand(const Expr *e) {
  for (;;) {
    e = Expr_ignoreParensAndSelections(e);
    if (e->kind != EXPR_CAST && e->kind != EXPR_IMPLICIT_CAST)
      return e;
    if (e->u.cast.castKind != CAST_NOOP && e->u.cast.castKind != CAST_BITCAST)
      return e;
    const Expr *operand = e->u.cast.operand;
    if (operand->category != VALUE_RVALUE || QualType_kind(operand->type) != TY_POINTER)
      return e;
    e = operand;
  }
}

/// What the evaluation around the operand of a `__builtin_object_size` was before it.
typedef struct SavedEvaluation {
  /// The evaluation.
  Evaluation ev;
  /// The size of Sema::evalOverflows_.
  size_t overflows;
} SavedEvaluation;

void SemaConst_enterObjectSizeOperand(Evaluation *ev) {
  SavedEvaluation saved = {*ev, ev->s->evalOverflows_.used};
  GrowableBuffer_append(&ev->s->evalSaved_, &saved, sizeof(saved));
  ev->ignoreSideEffects = true;
}

void SemaConst_leaveObjectSizeOperand(Evaluation *ev, bool evaluated) {
  GrowableBuffer *stack = &ev->s->evalSaved_;
  bool usesConstantP = ev->usesConstantP;
  stack->used -= sizeof(SavedEvaluation);
  const SavedEvaluation *saved = (const SavedEvaluation *)(stack->data + stack->used);
  *ev = saved->ev;
  ev->usesConstantP = usesConstantP;
  // Clang warns of an overflow in the operand, too.
  if (!evaluated)
    ev->s->evalOverflows_.used = saved->overflows;
}

bool SemaConst_keepsUnknownBase(const Expr *e, const Expr *child) {
  switch (e->kind) {
  case EXPR_PAREN:
  case EXPR_GENERIC:
  case EXPR_CHOOSE:
  case EXPR_MEMBER:
    return true;
  case EXPR_UNARY:
    return e->u.unary.op == EXPR_OP_ADDR || e->u.unary.op == EXPR_OP_DEREF ||
        e->u.unary.op == EXPR_OP_EXTENSION;
  case EXPR_CAST:
  case EXPR_IMPLICIT_CAST:
    if (e->u.cast.castKind == CAST_ARRAY_TO_POINTER_DECAY)
      return child->category == VALUE_LVALUE;
    return e->u.cast.castKind == CAST_NOOP || e->u.cast.castKind == CAST_BITCAST;
  case EXPR_BINARY:
    if (e->u.binary.op == EXPR_OP_COMMA)
      return child == e->u.binary.rhs;
    return QualType_kind(e->type) == TY_POINTER && QualType_kind(child->type) == TY_POINTER;
  case EXPR_CONDITIONAL:
    return child != e->u.conditional.cond;
  case EXPR_SUBSCRIPT:
    return child == (e->u.subscript.swapped ? e->u.subscript.rhs : e->u.subscript.lhs);
  default:
    return false;
  }
}

/// \param call A call.
/// \return the function it calls, NULL if it calls none by its name.
static const Decl *calledFunction(const Expr *call) {
  const Expr *callee = call->u.call.callee;
  while (callee->kind == EXPR_IMPLICIT_CAST)
    callee = callee->u.cast.operand;
  callee = Expr_ignoreParensAndSelections(callee);
  return callee->kind == EXPR_DECL_REF ? callee->u.declRef.decl : NULL;
}

/// When Clang computes a call of a function that subc does not.
typedef enum FoldRule {
  /// Never, but it knows the number of bytes that the result points to.
  FOLDS_SIZE,
  /// Always: it goes by the types of the arguments.
  FOLDS_ALWAYS,
  /// With constant arguments.
  FOLDS_VALUES,
  /// With the addresses of constant characters and constant arguments.
  FOLDS_CHARS,
  /// With 0 bytes to copy.
  FOLDS_NOTHING_COPIED,
} FoldRule;

/// A function of the library, also after `__builtin_`, or with that alone.
typedef struct FoldedFunction {
  /// Its name.
  const char *name;
  /// When Clang computes it.
  FoldRule rule;
  /// Whether it is no function without `__builtin_`.
  bool builtinOnly;
} FoldedFunction;

/// The functions that Clang 18 computes, measured with a call of each of `builtins.def`, but for
/// those that subc computes too.
static const FoldedFunction kFolded[] = {
    {"aligned_alloc", FOLDS_SIZE, false},
    {"assume_aligned", FOLDS_VALUES, true},
    {"bcmp", FOLDS_CHARS, false},
    {"bitreverse16", FOLDS_VALUES, true},
    {"bitreverse32", FOLDS_VALUES, true},
    {"bitreverse64", FOLDS_VALUES, true},
    {"bitreverse8", FOLDS_VALUES, true},
    {"calloc", FOLDS_SIZE, false},
    {"char_memchr", FOLDS_CHARS, true},
    {"clzs", FOLDS_VALUES, true},
    {"ctzs", FOLDS_VALUES, true},
    {"isfpclass", FOLDS_VALUES, true},
    {"issignaling", FOLDS_VALUES, true},
    {"issubnormal", FOLDS_VALUES, true},
    {"iszero", FOLDS_VALUES, true},
    {"launder", FOLDS_VALUES, true},
    {"malloc", FOLDS_SIZE, false},
    {"memalign", FOLDS_SIZE, false},
    {"memchr", FOLDS_CHARS, false},
    {"memcmp", FOLDS_CHARS, false},
    {"memcpy", FOLDS_NOTHING_COPIED, false},
    {"memmove", FOLDS_NOTHING_COPIED, false},
    {"os_log_format_buffer_size", FOLDS_ALWAYS, true},
    {"realloc", FOLDS_SIZE, false},
    {"rotateleft16", FOLDS_VALUES, true},
    {"rotateleft32", FOLDS_VALUES, true},
    {"rotateleft64", FOLDS_VALUES, true},
    {"rotateleft8", FOLDS_VALUES, true},
    {"rotateright16", FOLDS_VALUES, true},
    {"rotateright32", FOLDS_VALUES, true},
    {"rotateright64", FOLDS_VALUES, true},
    {"rotateright8", FOLDS_VALUES, true},
    {"strchr", FOLDS_CHARS, false},
    {"strcmp", FOLDS_CHARS, false},
    {"strlen", FOLDS_CHARS, false},
    {"strncmp", FOLDS_CHARS, false},
    {"wcschr", FOLDS_CHARS, false},
    {"wcscmp", FOLDS_CHARS, false},
    {"wcslen", FOLDS_CHARS, false},
    {"wcsncmp", FOLDS_CHARS, false},
    {"wmemchr", FOLDS_CHARS, false},
    {"wmemcmp", FOLDS_CHARS, false},
    {"wmemcpy", FOLDS_NOTHING_COPIED, false},
    {"wmemmove", FOLDS_NOTHING_COPIED, false},
};

/// \param key A name.
/// \param item A FoldedFunction.
/// \return their order.
static int compareName(const void *key, const void *item) {
  return strcmp(key, ((const FoldedFunction *)item)->name);
}

/// \param e An expression.
/// \return what gives it its value, through parentheses, selections, conversions but for the read
///   of an object, and commas.
static const Expr *ignoreCastsAndCommas(const Expr *e) {
  for (;;) {
    e = Expr_ignoreParensAndSelections(e);
    if ((e->kind == EXPR_CAST || e->kind == EXPR_IMPLICIT_CAST) &&
        e->u.cast.castKind != CAST_LVALUE_TO_RVALUE)
      e = e->u.cast.operand;
    else if (e->kind == EXPR_BINARY && e->u.binary.op == EXPR_OP_COMMA)
      e = e->u.binary.rhs;
    else
      return e;
  }
}

/// \param e An argument.
/// \return whether it may be the address of characters that a constant expression reads: those of a
///   string literal or of a constant object.
static bool mayPointToConstant(const Expr *e) {
  // From a sum to its pointer.
  for (e = ignoreCastsAndCommas(e); e->kind == EXPR_BINARY && QualType_kind(e->type) == TY_POINTER;
       e = ignoreCastsAndCommas(e))
    e = QualType_kind(e->u.binary.lhs->type) == TY_POINTER ? e->u.binary.lhs : e->u.binary.rhs;
  return e->kind != EXPR_DECL_REF || QualType_hasElementQual(e->type, QUAL_CONST);
}

/// \param call A call.
/// \return the function of kFolded that it calls; NULL if it calls none.
static const FoldedFunction *foldedFunction(const Expr *call) {
  static const char kPrefix[] = "__builtin_";
  const Decl *d = calledFunction(call);
  if (!d || d->kind != DECL_FUNCTION)
    return NULL;
  const char *name = Decl_name(d);
  bool isBuiltin = strncmp(name, kPrefix, sizeof(kPrefix) - 1) == 0;
  if (isBuiltin)
    name += sizeof(kPrefix) - 1;
  const FoldedFunction *f =
      bsearch(name, kFolded, sizeof(kFolded) / sizeof(kFolded[0]), sizeof(kFolded[0]), compareName);
  return f && (isBuiltin || !f->builtinOnly) ? f : NULL;
}

bool SemaConst_isAllocation(const Expr *call) {
  const Decl *d = calledFunction(call);
  if (d && d->kind == DECL_FUNCTION && d->allocSize)
    return true;
  const FoldedFunction *f = foldedFunction(call);
  return f && f->rule == FOLDS_SIZE;
}

bool Sema_isFoldedByClang(const Expr *call) {
  // The only one that goes by no value is a builtin function for sema too, so that it is not asked
  // about here. The arguments come first: most calls have one that is never a constant.
  for (unsigned i = 0; i < call->u.call.argCount; ++i) {
    if (Expr_hasFlag(call->u.call.args[i], EXPR_FLAG_NEVER_CONSTANT))
      return false;
  }
  const FoldedFunction *f = foldedFunction(call);
  return f && f->rule != FOLDS_SIZE;
}

bool SemaConst_isCallNotComputed(const Expr *call) {
  const FoldedFunction *f = foldedFunction(call);
  if (!f || f->rule == FOLDS_SIZE)
    return false;
  if (f->rule == FOLDS_ALWAYS)
    return true;
  for (unsigned i = 0; i < call->u.call.argCount; ++i) {
    // What is left of a comma is passed over in the operand of a `__builtin_object_size`.
    const Expr *arg = call->u.call.args[i], *value = ignoreCastsAndCommas(arg);
    if (Expr_hasFlag(value, EXPR_FLAG_NEVER_CONSTANT))
      return false;
    if (f->rule == FOLDS_CHARS && QualType_kind(arg->type) == TY_POINTER &&
        !mayPointToConstant(arg))
      return false;
    if (f->rule == FOLDS_NOTHING_COPIED && i == 2 &&
        (value->kind != EXPR_INT_LITERAL || !Int128_isZero(value->u.intLiteral.value)))
      return false;
  }
  return true;
}

unsigned SemaConst_argumentsToFold(const Expr *call) {
  // No function of the table has more; one declared with others is not that function.
  enum { MOST = 8 };
  const FoldedFunction *f = call->u.call.argCount <= MOST ? foldedFunction(call) : NULL;
  return f && (f->rule == FOLDS_VALUES || f->rule == FOLDS_CHARS || f->rule == FOLDS_NOTHING_COPIED)
      ? call->u.call.argCount
      : 0;
}

/// \param a The address an argument gives.
/// \return whether a constant expression may read characters there: those of a string or compound
///   literal, or of an object of a constant type whose initializer may be constant.
static bool mayReadAt(const ConstAddress *a) {
  if (a->baseKind == CONST_BASE_STRING || a->baseKind == CONST_BASE_COMPOUND_LITERAL)
    return true;
  if (a->baseKind != CONST_BASE_DECL || a->base.decl->kind != DECL_VAR ||
      !QualType_hasElementQual(a->baseType, QUAL_CONST) ||
      QualType_hasElementQual(a->baseType, QUAL_VOLATILE))
    return false;
  const Decl *def = Decl_defs(a->base.decl)->lastValid;
  return def && def->u.var.init && def->u.var.constStatus != VAR_CONST_NOT_CONSTANT;
}

/// \param r The result of an argument.
/// \return whether it is an integer that is known not to be 0.
static bool isKnownNotZero(const NodeResult *r) {
  return r->hasValue && ConstValue_isKnown(&r->value) && r->value.kind == CONST_VALUE_INT &&
      !Int128_isZero(ConstValue_int(&r->value));
}

bool SemaConst_mayFoldCall(const Expr *call, const NodeResult *args) {
  const FoldedFunction *f = foldedFunction(call);
  unsigned count = call->u.call.argCount;
  for (unsigned i = 0; i < count; ++i) {
    if (!args[i].hasValue && !args[i].notComputed)
      return false;
  }
  // The third argument is a number of characters: with 0 nothing is read or copied.
  bool someChars = count < 3 || isKnownNotZero(&args[2]);
  if (f->rule == FOLDS_NOTHING_COPIED)
    return !someChars;
  for (unsigned i = 0; f->rule == FOLDS_CHARS && someChars && i < count && i < 2; ++i) {
    if (args[i].hasValue && args[i].value.kind == CONST_VALUE_ADDRESS &&
        !mayReadAt(&args[i].value.u.a))
      return false;
  }
  return true;
}

bool SemaConst_unknownBase(const Expr *e, const NodeResult *kids, NodeResult *r) {
  if (e->kind != EXPR_MEMBER || kids[0].hasValue)
    return false;
  ConstAddress a;
  ConstAddress_initMember(&a, e);
  SemaConst_addressValue(r, e->type, &a);
  return true;
}

/// \param t A type (may be NULL).
/// \param size Receives its size.
/// \param isVariable Set if it has none because it is known only when the program runs; otherwise
///   left as it is.
/// \return whether it has one (Clang's CheckedHandleSizeof()).
static bool sizeOfObject(QualType t, uint64_t *size, bool *isVariable) {
  if (t.type && QualType_isComplete(t) && !QualType_hasConstantSize(t))
    *isVariable = true;
  return t.type && !Sema_isVoidObject(t) && QualType_kind(t) != TY_FUNCTION &&
      SemaConst_elementSize(t, size);
}

/// \param a An address.
/// \param size Receives the size of the whole object it is in: of a variable by its first
///   declaration, as in Clang (none for that of `extern int a[]; extern int a[4];`), with what the
///   initializer of a flexible array member adds to it; of a compound literal.
/// \param isVariable As for sizeOfObject().
/// \return whether it is known: not that of a string literal or a function.
static bool wholeSize(const ConstAddress *a, uint64_t *size, bool *isVariable) {
  if (a->baseKind == CONST_BASE_COMPOUND_LITERAL)
    return sizeOfObject(a->base.literal->type, size, isVariable);
  if (a->baseKind != CONST_BASE_DECL ||
      (a->base.decl->kind != DECL_VAR && a->base.decl->kind != DECL_PARAM))
    return false;
  const Decl *d = a->base.decl;
  if (!sizeOfObject(d->type, size, isVariable))
    return false;
  if (d->kind != DECL_VAR || QualType_kind(d->type) != TY_STRUCT || !Sema_hasFlexibleArray(d->type))
    return true;
  // Clang's getFlexibleArrayInitChars().
  const Init *init = d->u.var.init;
  size_t last = RecordType_memberCount(d->type) - 1;
  const Init *slot = init && init->kind == INIT_LIST ? Init_slot(init, last) : NULL;
  uint64_t arraySize;
  if (!slot || QualType_kind(slot->type) != TY_ARRAY ||
      !sizeOfObject(slot->type, &arraySize, isVariable))
    return true;
  uint64_t end = RecordType_memberBitOffset(d->type, last) / 8 + arraySize;
  if (end > *size)
    *size = end;
  return true;
}

/// \param a An address.
/// \return whether the path of \p a is known and leads to the base itself, or to an element of the
///   array of unknown bound that the base is (Clang's refersToCompleteObject()).
static bool isWholeObject(const ConstAddress *a) {
  if (a->invalid)
    return false;
  if (a->path)
    return a->firstEntryIsUnsizedArray && !a->path->parent;
  return a->baseKind != CONST_BASE_MEMBER;
}

/// \param a An address.
/// \return whether it is in an array at the very end of a structure nothing is known of, which code
///   from before C99 makes longer than its bound (Clang's isUserWritingOffTheEnd()).
static bool isInTrailingArray(const ConstAddress *a) {
  if (a->baseKind != CONST_BASE_MEMBER || !a->mostDerivedIsArrayElement)
    return false;
  const Expr *m = a->base.member;
  return RecordType_isLastMember(m->u.member.record, m->u.member.memberIndex) &&
      ConstAddress_isAtEnd(a);
}

/// Clang's determineEndOffset().
///
/// \param a An address.
/// \param type The second argument of the builtin: 0 and 2 ask for the whole object, 1 and 3 for
///   the closest part of it, 2 and 3 for the least it can be.
/// \param end Receives the offset of the end of that from the base of \p a.
/// \param isVariable As for sizeOfObject().
/// \return whether it is known.
static bool endOffset(const ConstAddress *a, unsigned type, uint64_t *end, bool *isVariable) {
  bool whole = isWholeObject(a);
  if (!(type & 1) || a->invalid || whole)
    return (type != 3 || whole) && wholeSize(a, end, isVariable);
  if (type == 1 && isInTrailingArray(a))
    return false;
  uint64_t size, left;
  if (!sizeOfObject(ConstAddress_subobjectType(a), &size, isVariable))
    return false;
  if (a->mostDerivedIsArrayElement)
    left = a->mostDerivedArraySize <= a->path->index ? 0 : a->mostDerivedArraySize - a->path->index;
  else
    left = !ConstAddress_isOnePastTheEnd(a);
  *end = a->offset + size * left;
  return true;
}

void SemaConst_objectSizeNode(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    const NodeResult *kids,
    NodeResult *r) {
  const NodeResult *type = &kids[0], *address = &kids[1];
  uint64_t size;
  bool isVariable = false;
  TreeRef operand = {.sort = TREE_EXPR, .node = e->u.call.args[0]};
  SemaConst_noValue(r);
  if (type->hasValue && type->value.kind == CONST_VALUE_INT && ConstValue_isKnown(&type->value) &&
      ConstValue_int(&type->value).lo <= 3) {
    unsigned t = (unsigned)ConstValue_int(&type->value).lo;
    if (address->hasValue && address->value.kind == CONST_VALUE_ADDRESS) {
      const ConstAddress *a = &address->value.u.a;
      r->hasValue = true;
      if ((int64_t)a->offset < 0)
        size = 0;
      else if (endOffset(a, t, &size, &isVariable))
        size = (int64_t)size <= (int64_t)a->offset ? 0 : size - a->offset;
      else
        r->hasValue = false;
    }
    if (!r->hasValue && !address->notComputed &&
        Sema_hasSideEffects(ev->s, operand, SIDE_EFFECTS_POSSIBLE)) {
      r->hasValue = true;
      size = t & 2 ? 0 : UINT64_MAX;
    }
  } else if (type->hasValue ? !ConstValue_isKnown(&type->value) : type->notComputed) {
    // Of an address that has no value either, Clang may still know what it says of side effects.
    r->notComputed = !address->hasValue && !address->notComputed &&
        Sema_hasSideEffects(ev->s, operand, SIDE_EFFECTS_POSSIBLE);
  }
  if (!r->hasValue) {
    // That of an array of variable length fails where its size is asked for.
    SemaConst_recordFailure(
        ev, evaluated, isVariable ? SemaConst_exprLoc(e->u.call.args[0]) : e->loc);
    return;
  }
  r->ice = ICE_YES;
  ConstValue_initInt(&r->value, ev->s->types, e->type, Int128_fromU64(size));
}
