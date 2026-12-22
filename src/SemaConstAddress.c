/// \file SemaConstAddress.c
/// The lvalues and addresses of the constant evaluator (see SemaConst.c): what a reference to
/// an object or function, a string literal, a subscript, a member access, `&` and `*` designate,
/// the conversions of pointers and of addresses converted to integers, pointer arithmetic and
/// comparisons, and the reads of the objects a constant expression may read (constant objects
/// with constant initializers, string literals), as Clang 18's evaluator does them in C, with the
/// notes it gives (ConstAddress.c holds the operations themselves).

#include "SemaConstInternal.h"

#include "Init.h"
#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

/// Start the detail of an operation: a value, no problem.
///
/// \param d The detail.
static void startDetail(ConstDetail *d) {
  memset(d, 0, sizeof(*d));
  d->hasValue = true;
}

/// Give \p r no value; not an integer constant expression.
///
/// \param r The result.
static void noValue(NodeResult *r) {
  r->ice = ICE_NO;
  r->hasValue = false;
}

/// Give \p r an address of type \p type.
///
/// \param r The result.
/// \param type The type.
/// \param a The address.
static void addressValue(NodeResult *r, QualType type, const ConstAddress *a) {
  r->ice = ICE_NO;
  r->hasValue = true;
  ConstValue_initAddress(&r->value, type, a);
}

/// \param t A type.
/// \param qual A qualifier bit.
/// \return whether \p t, or the innermost element type of an array, has \p qual.
static bool hasQual(QualType t, unsigned qual) {
  while (QualType_kind(t) == TY_ARRAY)
    t = ArrayType_element(t);
  return (QualType_quals(t) & qual) != 0;
}

/// \param t A type pointed to.
/// \param size Receives its size for pointer arithmetic: 1 for `void` and functions (GNU C).
/// \return whether it has one (Clang's HandleSizeof()): not for an incomplete type or a variable
///   length array.
static bool elementSize(QualType t, uint64_t *size) {
  TypeKind k = QualType_kind(t);
  if (k == TY_VOID || k == TY_FUNCTION) {
    *size = 1;
    return true;
  }
  if (!QualType_hasConstantSize(t) || QualType_isTooLarge(t))
    return false;
  *size = QualType_sizeOf(t);
  return true;
}

/// \param tt The table.
/// \param t An integer type or a complete enumeration type.
/// \return its width in bits.
static unsigned integerWidth(TypeTable *tt, QualType t) {
  if (QualType_kind(t) == TY_ENUM)
    t = EnumType_compatibleType(t);
  return TypeTable_intWidth(tt, QualType_kind(t));
}

bool SemaConst_truth(const NodeResult *r, bool *truth) {
  ConstDetail detail;
  return r->hasValue && ConstValue_isKnown(&r->value) &&
      ConstValue_isTrue(&r->value, truth, &detail) == CONST_PROBLEM_NONE && detail.hasValue;
}

void SemaConst_enter(Evaluation *ev, const Expr *e) {
  if (e->kind != EXPR_CAST && e->kind != EXPR_IMPLICIT_CAST)
    return;
  CastKind k = e->u.cast.castKind;
  if (k != CAST_POINTER_TO_INTEGRAL && k != CAST_INTEGRAL_TO_POINTER)
    return;
  ConstDetail d;
  startDetail(&d);
  d.problem = CONST_PROBLEM_INVALID_CAST;
  SemaConst_record(ev, true, CONST_PROBLEM_INVALID_CAST, &d, SemaConst_exprLoc(e), NULL);
}

// ---------------------------------------------------------------------------------------------
// Lvalues

/// A subscript: the pointer operand moved by the index (Clang's HandleLValueArrayAdjustment()).
///
/// \param ev The evaluation.
/// \param e The subscript.
/// \param evaluated Whether it is evaluated.
/// \param kids The results of its operands, in the order written.
/// \param r Receives its result.
static void subscriptNode(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    const NodeResult *kids,
    NodeResult *r) {
  bool swapped = e->u.subscript.swapped;
  const NodeResult *ptr = &kids[swapped ? 1 : 0], *idx = &kids[swapped ? 0 : 1];
  const Expr *idxExpr = swapped ? e->u.subscript.lhs : e->u.subscript.rhs;
  noValue(r);
  if (!ptr->hasValue || !idx->hasValue || ptr->value.kind != CONST_VALUE_ADDRESS)
    return;
  if (idx->value.kind != CONST_VALUE_INT || !ConstValue_isKnown(&idx->value)) {
    SemaConst_recordFailure(ev, evaluated, SemaConst_exprLoc(idxExpr));
    return;
  }
  uint64_t size;
  if (!elementSize(e->type, &size)) {
    SemaConst_recordFailure(ev, evaluated, SemaConst_exprLoc(e));
    return;
  }
  ConstAddress a = ptr->value.u.a;
  ConstDetail d;
  ConstProblem p = ConstAddress_adjust(ev->s->alloc, &a, ConstValue_int(&idx->value), size, &d);
  SemaConst_record(ev, evaluated, p, &d, SemaConst_exprLoc(e), NULL);
  addressValue(r, e->type, &a);
}

/// A member access: the member of the structure or union designated, or pointed to.
///
/// \param ev The evaluation.
/// \param e The member access.
/// \param evaluated Whether it is evaluated.
/// \param base The result of its operand.
/// \param r Receives its result.
static void
memberNode(Evaluation *ev, const Expr *e, bool evaluated, const NodeResult *base, NodeResult *r) {
  noValue(r);
  if (!base->hasValue)
    return;
  if (base->value.kind != CONST_VALUE_ADDRESS) {
    // A structure or union that is not an object: no value of the evaluator's.
    SemaConst_recordFailure(ev, evaluated, e->loc);
    return;
  }
  ConstAddress a = base->value.u.a;
  ConstDetail d;
  ConstProblem p =
      ConstAddress_member(ev->s->alloc, &a, e->u.member.record, e->u.member.memberIndex, &d);
  if (!d.hasValue)
    return;
  SemaConst_record(ev, evaluated, p, &d, e->loc, NULL);
  addressValue(r, e->type, &a);
}

void SemaConst_lvalueNode(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    const NodeResult *kids,
    NodeResult *r) {
  ConstAddress a;
  switch (e->kind) {
  case EXPR_DECL_REF:
    ConstAddress_initDecl(&a, e->u.declRef.decl, e->type);
    addressValue(r, e->type, &a);
    return;
  case EXPR_STRING_LITERAL:
  case EXPR_PREDEFINED:
    ConstAddress_initString(&a, e);
    addressValue(r, e->type, &a);
    return;
  case EXPR_COMPOUND_LITERAL:
    ConstAddress_initCompoundLiteral(&a, e->u.compound.object);
    addressValue(r, e->type, &a);
    return;
  case EXPR_SUBSCRIPT:
    subscriptNode(ev, e, evaluated, kids, r);
    return;
  case EXPR_MEMBER:
    memberNode(ev, e, evaluated, &kids[0], r);
    return;
  default:
    // `&` of an lvalue, `*` of a pointer: the same address, of the node's type.
    assert(e->kind == EXPR_UNARY && "& or *");
    *r = kids[0];
    r->ice = ICE_NO;
    if (r->hasValue && r->value.kind == CONST_VALUE_ADDRESS)
      r->value.type = e->type;
    else
      r->hasValue = false;
    return;
  }
}

// ---------------------------------------------------------------------------------------------
// Reads

/// Read element \p index of the characters of a string literal.
///
/// \param ev The evaluation.
/// \param literal The string literal or the predefined identifier.
/// \param index The element, below the bound of its array.
/// \param type The type read.
/// \param r Receives the value.
static void
readChar(Evaluation *ev, const Expr *literal, uint64_t index, QualType type, NodeResult *r) {
  if (literal->kind == EXPR_PREDEFINED)
    literal = literal->u.predefined.string;
  uint64_t unit = 0;
  if (index < literal->u.string.length) {
    LiteralEncoding enc = literal->u.string.encoding;
    if (enc == LITERAL_ENCODING_ORDINARY || enc == LITERAL_ENCODING_UTF8)
      unit = (unsigned char)literal->u.string.data[index];
    else
      unit = ((const uint32_t *)(const void *)literal->u.string.data)[index];
  }
  r->hasValue = true;
  ConstValue_initInt(&r->value, ev->s->types, type, Int128_fromU64(unit));
}

/// Read a character of an array a string literal initializes, or of a string literal, through
/// a path that designates one of its elements.
///
/// \param ev The evaluation.
/// \param evaluated Whether the read is evaluated.
/// \param literal The string literal.
/// \param a The address read.
/// \param type The type read.
/// \param loc Where the read is.
/// \param r Receives the value.
static void readString(
    Evaluation *ev,
    bool evaluated,
    const Expr *literal,
    const ConstAddress *a,
    QualType type,
    SMLoc loc,
    NodeResult *r) {
  if (!a->path || a->path->length != 1 || a->path->record.type || ConstAddress_isOnePastTheEnd(a) ||
      a->onePastTheEnd) {
    SemaConst_recordFailure(ev, evaluated, loc);
    return;
  }
  readChar(ev, literal, a->path->index, type, r);
}

/// Record a failure of a read of a constant object with its note, and the note `declared here`
/// its report adds.
///
/// \param ev The evaluation.
/// \param evaluated Whether the read is evaluated.
/// \param p The problem.
/// \param decl The object.
/// \param loc Where the read is.
static void failRead(Evaluation *ev, bool evaluated, ConstProblem p, const Decl *decl, SMLoc loc) {
  ConstDetail d;
  startDetail(&d);
  d.problem = p;
  d.hasValue = false;
  d.decl = decl;
  SemaConst_record(ev, evaluated, p, &d, loc, NULL);
}

/// \param t A type.
/// \return whether it is an array, structure or union type.
static bool isAggregate(QualType t) {
  TypeKind k = QualType_kind(t);
  return k == TY_ARRAY || k == TY_STRUCT || k == TY_UNION;
}

/// Give \p r the value zero of \p type, as a hole of an initializer has it: a null pointer, or
/// 0; a whole structure, union or array a value that is not computed.
///
/// \param ev The evaluation.
/// \param type The type.
/// \param r Receives the value.
static void zeroValue(Evaluation *ev, QualType type, NodeResult *r) {
  TypeTable *tt = ev->s->types;
  r->hasValue = true;
  TypeKind k = QualType_kind(type);
  if (k == TY_POINTER || k == TY_BLOCK_POINTER) {
    ConstAddress a;
    ConstAddress_initNull(&a, k == TY_POINTER ? PointerType_pointee(type) : type);
    ConstValue_initAddress(&r->value, type, &a);
    return;
  }
  if (isAggregate(type)) {
    ConstValue_initAggregate(&r->value, tt, type);
    return;
  }
  ConstValue zero;
  ConstValue_initInt(&zero, tt, TypeTable_builtin(tt, TY_INT), Int128_fromU64(0));
  ConstDetail d;
  startDetail(&d);
  ConstValue_convert(tt, &zero, type, &r->value, &d);
}

/// Make \p a, the address of an object, designate the subobject of it that entries \p from to
/// \p n of a path designate in another object of its type.
///
/// \param ev The evaluation.
/// \param a The address, its path known.
/// \param entries The entries of the other path, from the first.
/// \param from The first entry to follow.
/// \param n The number of entries.
/// \return false if a subobject has no address the evaluator follows (the path is then unknown).
static bool followPath(
    Evaluation *ev,
    ConstAddress *a,
    const ConstPathEntry *const *entries,
    size_t from,
    size_t n) {
  BumpAlloc *alloc = ev->s->alloc;
  ConstDetail d;
  for (size_t i = from; i < n && !a->invalid; ++i) {
    const ConstPathEntry *e = entries[i];
    if (e->record.type) {
      ConstAddress_member(alloc, a, e->record, (size_t)e->index, &d);
      continue;
    }
    QualType array = a->mostDerivedType;
    uint64_t size;
    if (QualType_kind(array) != TY_ARRAY || !elementSize(ArrayType_element(array), &size))
      return false;
    ConstAddress_decay(alloc, a, array, &d);
    if (e->index)
      ConstAddress_adjust(alloc, a, Int128_fromU64(e->index), size, &d);
  }
  return !a->invalid;
}

/// Read the subobject of an object an initializer tree initializes (Clang's extractSubobject()
/// on the value of the initializer): the path of the address is followed down the tree; a hole
/// is zero; an element of an array a string literal initializes is its character; a leaf has
/// the value the evaluation of the initializer kept (see Sema_checkStaticInit()); a whole
/// structure, union or array read is a value that is not computed. A subobject of a leaf of a
/// whole aggregate that reads an object (`{cs, 3}`, Init::source) is that object's: the read goes
/// on there, as Clang evaluates the copy. An update (which the initializer of an object read has
/// not, see Sema_cacheConstantObject()), a subobject of another expression of a whole aggregate,
/// an inactive member of a union, a leaf whose value was not kept, and an address one past the
/// end are not read.
///
/// \param ev The evaluation.
/// \param evaluated Whether the read is evaluated.
/// \param init The initializer of the object.
/// \param a The address read, its path known.
/// \param type The type read, unqualified.
/// \param loc Where the read is.
/// \param r Receives the value.
/// \param next Receives, when the read goes on in another object, the address of the subobject
///   read there.
/// \param nextLoc Receives, when the read goes on in another object, where that read is: the
///   start of the leaf's lvalue.
/// \return whether the read goes on in another object.
static bool readInit(
    Evaluation *ev,
    bool evaluated,
    const Init *init,
    const ConstAddress *a,
    QualType type,
    SMLoc loc,
    NodeResult *r,
    ConstAddress *next,
    SMLoc *nextLoc) {
  if (a->onePastTheEnd || ConstAddress_isOnePastTheEnd(a)) {
    SemaConst_recordFailure(ev, evaluated, loc);
    return false;
  }
  size_t n = a->path ? a->path->length : 0;
  const ConstPathEntry *local[16];
  const ConstPathEntry **entries = n <= 16 ? local : xmalloc(n * sizeof(*entries));
  size_t i = n;
  for (const ConstPathEntry *e = a->path; e; e = e->parent)
    entries[--i] = e;
  const Init *cur = init;
  bool failed = false, goesOn = false;
  for (i = 0; i < n && cur && !failed && !goesOn; ++i) {
    uint64_t index = entries[i]->index;
    switch (cur->kind) {
    case INIT_LIST:
      if (QualType_kind(cur->type) == TY_UNION && cur->u.list.unionMember != index) {
        const RecordMember *read = RecordType_member(cur->type, index);
        const RecordMember *active = cur->u.list.unionMember == SIZE_MAX
            ? NULL
            : RecordType_member(cur->type, cur->u.list.unionMember);
        ConstDetail d;
        startDetail(&d);
        d.problem = CONST_PROBLEM_READ_INACTIVE_MEMBER;
        d.hasValue = false;
        d.members[0] = read->name ? read->name->data : "";
        d.members[1] = active && active->name ? active->name->data : "";
        SemaConst_record(ev, evaluated, CONST_PROBLEM_READ_INACTIVE_MEMBER, &d, loc, NULL);
        noValue(r);
        if (entries != local)
          free(entries);
        return false;
      }
      cur = Init_slot(cur, index);
      break;
    case INIT_STRING:
      if (i + 1 != n || entries[i]->record.type) {
        failed = true;
        break;
      }
      readChar(ev, Expr_ignoreParens(cur->u.string.literal), index, type, r);
      if (entries != local)
        free(entries);
      return false;
    case INIT_EXPR:
      if (!cur->source) {
        failed = true;
        break;
      }
      // The copy of an object: the read goes on in it.
      *next = *cur->source;
      failed = !followPath(ev, next, entries, i, n);
      goesOn = !failed;
      *nextLoc = SemaConst_copiedLvalue(cur->u.expr)->range.start;
      break;
    default:
      failed = true;
      break;
    }
  }
  if (entries != local)
    free(entries);
  if (goesOn)
    return true;
  if (failed) {
    SemaConst_recordFailure(ev, evaluated, loc);
    return false;
  }
  if (cur && cur->kind == INIT_LIST && !isAggregate(cur->type) &&
      QualType_kind(cur->type) != TY_COMPLEX)
    cur = Init_slot(cur, 0);
  if (!cur) {
    zeroValue(ev, type, r);
    return false;
  }
  if (cur->kind == INIT_EXPR && cur->value && !isAggregate(type)) {
    r->hasValue = true;
    r->value = *cur->value;
    r->value.type = type;
    return false;
  }
  if (isAggregate(type) && (cur->kind != INIT_EXPR || cur->value)) {
    zeroValue(ev, type, r);
    return false;
  }
  SemaConst_recordFailure(ev, evaluated, loc);
  return false;
}

/// Read an object of a declaration (Clang's findCompleteObject() and evaluateVarDeclInit() in
/// C): a non-volatile object of a constant type whose definition has a constant initializer
/// (Sema_cacheConstantObject() evaluated it), or an array of characters a string literal
/// initializes; an object of another type than an integer type is not a C++ constant expression
/// but folds (CONST_PROBLEM_READ_CONST).
///
/// \param ev The evaluation.
/// \param evaluated Whether the read is evaluated.
/// \param a The address read, of a declaration, its path known.
/// \param type The type read, unqualified.
/// \param loc Where the read is.
/// \param r Receives the value.
/// \param next Receives, when the read goes on in another object, the address read there (see
///   readInit()).
/// \param nextLoc Receives, when the read goes on in another object, where that read is.
/// \return whether the read goes on in another object.
static bool readDecl(
    Evaluation *ev,
    bool evaluated,
    const ConstAddress *a,
    QualType type,
    SMLoc loc,
    NodeResult *r,
    ConstAddress *next,
    SMLoc *nextLoc) {
  const Decl *decl = a->base.decl;
  if (decl->kind != DECL_VAR || hasQual(a->baseType, QUAL_VOLATILE) ||
      !hasQual(a->baseType, QUAL_CONST)) {
    SemaConst_recordFailure(ev, evaluated, loc);
    return false;
  }
  if (!QualType_isIntegerType(a->baseType)) {
    ConstDetail d;
    startDetail(&d);
    d.problem = CONST_PROBLEM_READ_CONST;
    SemaConst_record(ev, evaluated, CONST_PROBLEM_READ_CONST, &d, loc, NULL);
  }
  const Decl *def = Decl_defs(decl)->lastValid;
  const Init *init = def ? def->u.var.init : NULL;
  if (!init) {
    failRead(ev, evaluated, CONST_PROBLEM_VAR_INIT_UNKNOWN, decl, loc);
    return false;
  }
  bool isString = init->kind == INIT_STRING;
  if (!isString && def->u.var.constStatus == VAR_CONST_NOT_CONSTANT) {
    failRead(ev, evaluated, CONST_PROBLEM_VAR_INIT_NOT_CONSTANT, decl, loc);
    return false;
  }
  if (!isString && def->u.var.constStatus != VAR_CONST_VALUE) {
    SemaConst_recordFailure(ev, evaluated, loc);
    return false;
  }
  if (ConstAddress_isWeakDecl(decl)) {
    failRead(ev, evaluated, CONST_PROBLEM_VAR_INIT_WEAK, decl, loc);
    return false;
  }
  if (isString || isAggregate(def->type))
    return readInit(ev, evaluated, init, a, type, loc, r, next, nextLoc);
  if (a->path || a->onePastTheEnd) {
    SemaConst_recordFailure(ev, evaluated, loc);
    return false;
  }
  r->hasValue = true;
  r->value = *def->u.var.constValue;
  r->value.type = type;
  return false;
}

/// An lvalue converted to its value (Clang's handleLValueToRValueConversion()).
///
/// \param ev The evaluation.
/// \param lvalue The lvalue: where the read is (the start of its conversion, as Clang's), and
///   the type read.
/// \param evaluated Whether it is evaluated.
/// \param a The address of the object read.
/// \param r Receives the value.
static void readObject(
    Evaluation *ev,
    const Expr *lvalue,
    bool evaluated,
    const ConstAddress *a,
    NodeResult *r) {
  QualType lvalueType = lvalue->type, type = QualType_unqualified(lvalue->type);
  SMLoc loc = lvalue->range.start;
  noValue(r);
  if (a->invalid)
    // The path is unknown: the problem that made it so is the note, if any.
    return;
  bool isVolatile = hasQual(lvalueType, QUAL_VOLATILE);
  // A read that goes on in the object a leaf of a whole aggregate copies (see readInit()): in a
  // loop, as long as such copies are chained.
  ConstAddress cur = *a, next;
  for (;; cur = next) {
    if (cur.baseKind == CONST_BASE_STRING && !isVolatile) {
      readString(ev, evaluated, cur.base.string, &cur, type, loc, r);
      return;
    }
    if (cur.baseKind == CONST_BASE_NONE) {
      ConstDetail d;
      startDetail(&d);
      d.problem = CONST_PROBLEM_READ_NULL;
      d.hasValue = false;
      SemaConst_record(ev, evaluated, CONST_PROBLEM_READ_NULL, &d, loc, NULL);
      return;
    }
    if (cur.baseKind == CONST_BASE_COMPOUND_LITERAL && !isVolatile) {
      // Clang's rule for GCC: an element of a compound literal of an array type is read only if
      // the type is constant.
      const ConstCompoundLiteral *literal = cur.base.literal;
      if (QualType_kind(literal->type) == TY_ARRAY && !isAggregate(type) &&
          !hasQual(literal->type, QUAL_CONST)) {
        ConstDetail d;
        startDetail(&d);
        d.problem = CONST_PROBLEM_READ_COMPOUND_LITERAL;
        d.hasValue = false;
        d.literal = literal->expr;
        SemaConst_record(ev, evaluated, CONST_PROBLEM_READ_COMPOUND_LITERAL, &d, loc, NULL);
        return;
      }
      if (literal->updateLoc) {
        // Clang's evaluation of the initializer stops at the update.
        SemaConst_recordFailure(ev, evaluated, literal->updateLoc);
        return;
      }
      if (!readInit(ev, evaluated, literal->expr->u.compound.init, &cur, type, loc, r, &next, &loc))
        return;
      continue;
    }
    if (isVolatile || cur.baseKind != CONST_BASE_DECL) {
      SemaConst_recordFailure(ev, evaluated, loc);
      return;
    }
    if (!readDecl(ev, evaluated, &cur, type, loc, r, &next, &loc))
      return;
  }
}

void SemaConst_readLvalue(Evaluation *ev, const Expr *lvalue, bool evaluated, NodeResult *r) {
  if (!r->hasValue || r->value.kind != CONST_VALUE_ADDRESS) {
    noValue(r);
    return;
  }
  ConstAddress a = r->value.u.a;
  readObject(ev, lvalue, evaluated, &a, r);
}

// ---------------------------------------------------------------------------------------------
// Conversions

/// Record a conversion between object pointers, Clang's note for one to another type than
/// `void *`, and make the path unknown.
///
/// \param ev The evaluation.
/// \param e The conversion.
/// \param evaluated Whether it is evaluated.
/// \param a The address converted.
static void bitCast(Evaluation *ev, const Expr *e, bool evaluated, ConstAddress *a) {
  QualType from = e->u.cast.operand->type;
  if (QualType_kind(e->type) == TY_POINTER &&
      QualType_kind(PointerType_pointee(e->type)) == TY_VOID)
    return;
  ConstDetail d;
  startDetail(&d);
  d.problem = CONST_PROBLEM_INVALID_CAST;
  if (QualType_kind(from) == TY_POINTER && QualType_kind(PointerType_pointee(from)) == TY_VOID) {
    d.castFrom = from;
    d.castFromValid = !a->invalid && !a->isNull;
  }
  SemaConst_record(ev, evaluated, CONST_PROBLEM_INVALID_CAST, &d, SemaConst_exprLoc(e), NULL);
  ConstAddress_invalidate(a);
}

/// A pointer converted to an integer (Clang's CK_PointerToIntegral; its note was recorded on the
/// way down): an address with a base stays an address, if the integer has the pointer's width;
/// one without a base becomes its value.
///
/// \param ev The evaluation.
/// \param e The conversion.
/// \param evaluated Whether it is evaluated.
/// \param a The address converted.
/// \param r Receives the result.
static void
pointerToInteger(Evaluation *ev, const Expr *e, bool evaluated, ConstAddress a, NodeResult *r) {
  TypeTable *tt = ev->s->types;
  unsigned pointerBits = TypeTable_target(tt)->pointerSize * 8u;
  if (a.baseKind != CONST_BASE_NONE) {
    if (integerWidth(tt, e->type) != pointerBits) {
      SemaConst_recordFailure(ev, evaluated, SemaConst_exprLoc(e));
      return;
    }
    ConstAddress_invalidate(&a);
    addressValue(r, e->type, &a);
    return;
  }
  uint64_t value = pointerBits >= 64 ? a.offset : a.offset & ((UINT64_C(1) << pointerBits) - 1);
  r->hasValue = true;
  ConstValue_initInt(&r->value, tt, e->type, Int128_fromU64(value));
}

/// \param r A result.
/// \param tt The table.
/// \param type An integer type.
/// \param a An address.
/// \return whether its truth is known; if so, \p r receives it as an integer of \p type.
static bool truthValue(NodeResult *r, TypeTable *tt, QualType type, const ConstAddress *a) {
  bool truth;
  if (!ConstAddress_isTrue(a, &truth))
    return false;
  r->hasValue = true;
  ConstValue_initInt(&r->value, tt, type, Int128_fromU64(truth));
  return true;
}

bool SemaConst_addressCast(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    const NodeResult *a,
    NodeResult *r) {
  TypeTable *tt = ev->s->types;
  CastKind k = e->u.cast.castKind;
  const Expr *operand = e->u.cast.operand;
  bool operandAddress = a->hasValue && a->value.kind == CONST_VALUE_ADDRESS;
  if (k != CAST_LVALUE_TO_RVALUE && QualType_isArithmeticType(e->type) &&
      QualType_isArithmeticType(operand->type) && !operandAddress)
    return false;
  noValue(r);
  if (!a->hasValue)
    return true;
  ConstAddress addr;
  if (operandAddress)
    addr = a->value.u.a;
  ConstDetail d;
  switch (k) {
  case CAST_LVALUE_TO_RVALUE:
    if (operandAddress)
      readObject(ev, operand, evaluated, &addr, r);
    return true;
  case CAST_TO_VOID:
    r->hasValue = true;
    r->value = a->value;
    return true;
  case CAST_NULL_TO_POINTER:
    ConstAddress_initNull(
        &addr, QualType_kind(e->type) == TY_POINTER ? PointerType_pointee(e->type) : e->type);
    addressValue(r, e->type, &addr);
    return true;
  case CAST_INTEGRAL_TO_POINTER:
    if (!operandAddress) {
      if (a->value.kind != CONST_VALUE_INT || !ConstValue_isKnown(&a->value))
        break;
      unsigned bits = TypeTable_target(tt)->pointerSize * 8u;
      uint64_t v = ConstValue_int(&a->value).lo;
      ConstAddress_initInteger(&addr, bits >= 64 ? v : v & ((UINT64_C(1) << bits) - 1));
    }
    addressValue(r, e->type, &addr);
    return true;
  default:
    break;
  }
  if (!operandAddress) {
    // A union, or a value of another kind than the conversion needs.
    if (k != CAST_TO_UNION)
      SemaConst_recordFailure(ev, evaluated, SemaConst_exprLoc(e));
    return true;
  }
  switch (k) {
  case CAST_ARRAY_TO_POINTER_DECAY: {
    ConstProblem p = ConstAddress_decay(ev->s->alloc, &addr, operand->type, &d);
    SemaConst_record(ev, evaluated, p, &d, SemaConst_exprLoc(e), NULL);
    addressValue(r, e->type, &addr);
    return true;
  }
  case CAST_FUNCTION_TO_POINTER_DECAY:
  case CAST_BUILTIN_FN_TO_FN_PTR:
  case CAST_NOOP:
    addressValue(r, e->type, &addr);
    return true;
  case CAST_BITCAST:
    bitCast(ev, e, evaluated, &addr);
    addressValue(r, e->type, &addr);
    return true;
  case CAST_POINTER_TO_BOOLEAN:
  case CAST_INTEGRAL_TO_BOOLEAN:
    truthValue(r, tt, e->type, &addr);
    return true;
  case CAST_POINTER_TO_INTEGRAL:
    pointerToInteger(ev, e, evaluated, addr, r);
    return true;
  case CAST_INTEGRAL:
    // Kept only by a conversion to an integer of the same width.
    if (integerWidth(tt, e->type) == integerWidth(tt, operand->type))
      addressValue(r, e->type, &addr);
    return true;
  default:
    // An integer is needed (Clang's EvaluateInteger()).
    SemaConst_recordFailure(ev, evaluated, SemaConst_exprLoc(operand));
    return true;
  }
}

// ---------------------------------------------------------------------------------------------
// Operators

void SemaConst_addressUnary(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    const NodeResult *a,
    NodeResult *r) {
  noValue(r);
  if (e->u.unary.op == EXPR_OP_LNOT) {
    bool truth;
    if (!ConstAddress_isTrue(&a->value.u.a, &truth))
      return;
    r->hasValue = true;
    ConstValue_initInt(&r->value, ev->s->types, e->type, Int128_fromU64(!truth));
    return;
  }
  SemaConst_recordFailure(ev, evaluated, e->loc);
}

/// \param e An expression.
/// \return whether its type is a pointer type.
static bool isPointer(const Expr *e) {
  return QualType_kind(e->type) == TY_POINTER;
}

/// Pointer arithmetic: a pointer plus or minus an integer.
///
/// \param ev The evaluation.
/// \param e The operator.
/// \param evaluated Whether it is evaluated.
/// \param kids The results of its operands.
/// \param r Receives the result.
static void pointerArithmetic(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    const NodeResult *kids,
    NodeResult *r) {
  bool ptrLeft = isPointer(e->u.binary.lhs);
  const ConstValue *ptr = &kids[ptrLeft ? 0 : 1].value, *idx = &kids[ptrLeft ? 1 : 0].value;
  const Expr *idxExpr = ptrLeft ? e->u.binary.rhs : e->u.binary.lhs;
  if (ptr->kind != CONST_VALUE_ADDRESS || idx->kind != CONST_VALUE_INT ||
      !ConstValue_isKnown(idx)) {
    SemaConst_recordFailure(ev, evaluated, SemaConst_exprLoc(idxExpr));
    return;
  }
  uint64_t size;
  if (!elementSize(
          PointerType_pointee((ptrLeft ? e->u.binary.lhs : e->u.binary.rhs)->type), &size)) {
    SemaConst_recordFailure(ev, evaluated, e->loc);
    return;
  }
  Int128 count = ConstValue_int(idx);
  if (e->u.binary.op == EXPR_OP_SUB)
    count = Int128_neg(count);
  ConstAddress a = ptr->u.a;
  ConstDetail d;
  ConstProblem p = ConstAddress_adjust(ev->s->alloc, &a, count, size, &d);
  SemaConst_record(ev, evaluated, p, &d, e->loc, NULL);
  addressValue(r, e->type, &a);
}

/// The difference of two pointers.
///
/// \param ev The evaluation.
/// \param e The operator.
/// \param evaluated Whether it is evaluated.
/// \param kids The results of its operands.
/// \param r Receives the result.
static void pointerDifference(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    const NodeResult *kids,
    NodeResult *r) {
  const ConstValue *a = &kids[0].value, *b = &kids[1].value;
  QualType pointee = PointerType_pointee(e->u.binary.lhs->type);
  uint64_t size;
  if (a->kind != CONST_VALUE_ADDRESS || b->kind != CONST_VALUE_ADDRESS ||
      !ConstAddress_sameBase(&a->u.a, &b->u.a) || !elementSize(pointee, &size)) {
    SemaConst_recordFailure(ev, evaluated, e->loc);
    return;
  }
  ConstDetail d;
  ConstProblem p = ConstAddress_difference(
      ev->s->types, &a->u.a, &b->u.a, pointee, size, e->type, &r->value, &d);
  r->hasValue = d.hasValue;
  SemaConst_record(ev, evaluated, p, &d, e->loc, &r->value);
}

bool SemaConst_addressBinary(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    const NodeResult *kids,
    NodeResult *r) {
  ExprOp op = e->u.binary.op;
  const ConstValue *a = &kids[0].value, *b = &kids[1].value;
  bool lhsPtr = isPointer(e->u.binary.lhs), rhsPtr = isPointer(e->u.binary.rhs);
  if (!lhsPtr && !rhsPtr && a->kind != CONST_VALUE_ADDRESS && b->kind != CONST_VALUE_ADDRESS)
    return false;
  noValue(r);
  if (isPointer(e)) {
    pointerArithmetic(ev, e, evaluated, kids, r);
    return true;
  }
  if (lhsPtr && rhsPtr && op == EXPR_OP_SUB) {
    pointerDifference(ev, e, evaluated, kids, r);
    return true;
  }
  if (lhsPtr && rhsPtr && ExprOp_isComparison(op)) {
    ConstDetail d;
    ConstProblem p = a->kind == CONST_VALUE_ADDRESS && b->kind == CONST_VALUE_ADDRESS
        ? ConstAddress_compare(
              ev->s->types,
              (ConstOp)(CONST_OP_LT + (op - EXPR_OP_LT)),
              a,
              b,
              e->type,
              &r->value,
              &d)
        : CONST_PROBLEM_NONE;
    if (a->kind != CONST_VALUE_ADDRESS || b->kind != CONST_VALUE_ADDRESS ||
        (!d.hasValue && p == CONST_PROBLEM_NONE)) {
      SemaConst_recordFailure(ev, evaluated, e->loc);
      return true;
    }
    r->hasValue = d.hasValue;
    SemaConst_record(ev, evaluated, p, &d, e->loc, NULL);
    return true;
  }
  // An address converted to an integer: only an integer added to it or subtracted from it keeps
  // it (Clang's `(unsigned long)&a + 4`); the difference of two is not a constant.
  bool addrLeft = a->kind == CONST_VALUE_ADDRESS, addrRight = b->kind == CONST_VALUE_ADDRESS;
  if ((op == EXPR_OP_ADD && addrLeft != addrRight) ||
      (op == EXPR_OP_SUB && addrLeft && !addrRight)) {
    const ConstValue *addr = addrLeft ? a : b, *n = addrLeft ? b : a;
    if (n->kind != CONST_VALUE_INT || !ConstValue_isKnown(n)) {
      SemaConst_recordFailure(ev, evaluated, e->loc);
      return true;
    }
    ConstAddress result = addr->u.a;
    uint64_t v = ConstValue_int(n).lo;
    result.offset = op == EXPR_OP_SUB ? result.offset - v : result.offset + v;
    addressValue(r, e->type, &result);
    return true;
  }
  if (!(op == EXPR_OP_SUB && addrLeft && addrRight))
    SemaConst_recordFailure(ev, evaluated, e->loc);
  return true;
}

// ---------------------------------------------------------------------------------------------
// Builtins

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
  if (QualType_kind(t) == TY_ARRAY)
    t = ArrayType_element(t);
  return QualType_isComplete(t) ? QualType_alignOf(t) : 1;
}

/// An alignment builtin whose first argument is an address (Clang's evaluation of
/// `__builtin_is_aligned`, `__builtin_align_up` and `__builtin_align_down` of a pointer): known
/// when the alignment of the base at the offset is enough, or when the base's alignment is and
/// the offset decides. An address without a base is its value (Clang 18 crashes on it).
///
/// \param ev The evaluation.
/// \param e The call.
/// \param evaluated Whether it is evaluated.
/// \param id The builtin.
/// \param kids The results of its two arguments.
/// \param r Receives the result.
static void alignBuiltin(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    BuiltinId id,
    const NodeResult *kids,
    NodeResult *r) {
  TypeTable *tt = ev->s->types;
  noValue(r);
  if (!kids[1].hasValue || kids[1].value.kind != CONST_VALUE_INT ||
      !ConstValue_isKnown(&kids[1].value))
    return;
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
    addressValue(r, e->type, &a);
    return;
  }
  ConstDetail d;
  startDetail(&d);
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
    if (!kids[0].hasValue || kids[0].value.kind != CONST_VALUE_ADDRESS)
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
    if (!kids[0].hasValue || kids[0].value.kind != CONST_VALUE_ADDRESS)
      return false;
    alignBuiltin(ev, e, evaluated, id, kids, r);
    return true;
  default:
    return false;
  }
}
