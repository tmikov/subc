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

void SemaConst_startDetail(ConstDetail *d) {
  memset(d, 0, sizeof(*d));
  d->hasValue = true;
}

void SemaConst_noValue(NodeResult *r) {
  r->ice = ICE_NO;
  r->hasValue = false;
}

void SemaConst_addressValue(NodeResult *r, QualType type, const ConstAddress *a) {
  r->ice = ICE_NO;
  r->hasValue = true;
  ConstValue_initAddress(&r->value, type, a);
}

/// \param t A type pointed to.
/// \param size Receives its size for pointer arithmetic: 1 for `void` and functions (GNU C).
/// \return whether it has one (Clang's HandleSizeof()): not for an incomplete type or a variable
///   length array.
static bool elementSize(QualType t, uint64_t *size) {
  if (Sema_isVoidObject(t) || QualType_kind(t) == TY_FUNCTION) {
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
  SemaConst_startDetail(&d);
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
  SemaConst_noValue(r);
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
  SemaConst_addressValue(r, e->type, &a);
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
  SemaConst_noValue(r);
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
  SemaConst_addressValue(r, e->type, &a);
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
    SemaConst_addressValue(r, e->type, &a);
    return;
  case EXPR_STRING_LITERAL:
  case EXPR_PREDEFINED:
    ConstAddress_initString(&a, e);
    SemaConst_addressValue(r, e->type, &a);
    return;
  case EXPR_COMPOUND_LITERAL:
    ConstAddress_initCompoundLiteral(&a, e->u.compound.object);
    SemaConst_addressValue(r, e->type, &a);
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
  SemaConst_startDetail(&d);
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
  SemaConst_startDetail(&d);
  ConstValue_convert(tt, &zero, type, &r->value, &d);
}

Init *SemaConst_unbracedPart(Init *part) {
  while (part && part->kind == INIT_LIST && QualType_kind(part->type) != TY_COMPLEX)
    part = Init_slot(part, 0);
  return part;
}

bool SemaConst_complexOfList(TypeTable *tt, const Init *list, QualType type, ConstValue *out) {
  QualType partType = ComplexType_element(type);
  ConstValue parts[2];
  for (unsigned i = 0; i < 2; ++i) {
    const Init *part =
        SemaConst_unbracedPart(i < Init_entryCount(list) ? Init_slot(list, i) : NULL);
    ConstDetail d;
    SemaConst_startDetail(&d);
    ConstValue zero;
    ConstValue_initInt(&zero, tt, TypeTable_builtin(tt, TY_INT), Int128_fromU64(0));
    const ConstValue *v = &zero;
    if (part) {
      if (part->kind != INIT_EXPR || !part->value)
        return false;
      v = part->value;
      if (QualType_kind(part->type) == TY_COMPLEX) {
        // The whole value, already converted to the list's type by the check of the list: only
        // the sugar of the type changes.
        assert(
            QualType_isSame(QualType_unqualified(part->type), QualType_unqualified(type)) &&
            "a complex part has the list's type");
        *out = *v;
        out->type = type;
        return true;
      }
    }
    if (ConstValue_convert(tt, v, partType, &parts[i], &d) != CONST_PROBLEM_NONE)
      return false;
  }
  if (QualType_isRealFloatingType(partType))
    ConstValue_initComplexFloat(out, tt, type, &parts[0].u.f, &parts[1].u.f);
  else
    ConstValue_initComplexInt(out, tt, type, parts[0].u.i, parts[1].u.i);
  return true;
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

/// Record Clang's note for a read of a member of a union that is not its active member.
///
/// \param ev The evaluation.
/// \param evaluated Whether the read is evaluated.
/// \param type The union type.
/// \param read The index of the member read.
/// \param active The index of the active member; SIZE_MAX for none.
/// \param loc Where the read is.
static void inactiveMember(
    Evaluation *ev,
    bool evaluated,
    QualType type,
    size_t read,
    size_t active,
    SMLoc loc) {
  const RecordMember *rm = RecordType_member(type, read);
  const RecordMember *am = active == SIZE_MAX ? NULL : RecordType_member(type, active);
  ConstDetail d;
  SemaConst_startDetail(&d);
  d.problem = CONST_PROBLEM_READ_INACTIVE_MEMBER;
  d.hasValue = false;
  d.members[0] = rm->name ? rm->name->data : "";
  d.members[1] = am && am->name ? am->name->data : "";
  SemaConst_record(ev, evaluated, CONST_PROBLEM_READ_INACTIVE_MEMBER, &d, loc, NULL);
}

/// \param type A union type.
/// \return the member a hole of an initializer makes active, as Clang's evaluator zeroes a union
///   (RecordExprEvaluator::ZeroInitialization()): the first that is not an unnamed bit-field;
///   SIZE_MAX if there is none.
static size_t implicitActiveMember(QualType type) {
  size_t n = RecordType_memberCount(type);
  for (size_t i = 0; i < n; ++i) {
    const RecordMember *m = RecordType_member(type, i);
    if (m->name || m->bitWidth < 0)
      return i;
  }
  return SIZE_MAX;
}

/// Give \p run, if not NULL, the number of elements of the array of the element \p a designates
/// from it through \p last, within the bound of the array (see SemaConst_readAddress()).
///
/// \param run Receives the number, or NULL.
/// \param a The address read, of an element that is not one past the end.
/// \param last The last element of the stretch from it on that holds one value.
static void setRun(uint64_t *run, const ConstAddress *a, uint64_t last) {
  if (!run || !a->mostDerivedIsArrayElement ||
      (a->firstEntryIsUnsizedArray && a->path->length == 1))
    return;
  uint64_t index = a->path->index;
  uint64_t end = a->mostDerivedArraySize - 1;
  if (last < end)
    end = last;
  *run = end - index + 1;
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
/// \param run If not NULL, receives the number of elements that hold the value read (see
///   SemaConst_readAddress()); 1 when the read goes on in another object.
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
    SMLoc *nextLoc,
    uint64_t *run) {
  if (run)
    *run = 1;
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
        inactiveMember(ev, evaluated, cur->type, index, cur->u.list.unionMember, loc);
        SemaConst_noValue(r);
        if (entries != local)
          free(entries);
        return false;
      }
      if (run && i + 1 == n && !entries[i]->record.type) {
        // The element read: the stretch of elements that hold the same node (the elements
        // after the slots of a dense list are holes).
        uint64_t last;
        bool past = !cur->sparse && index >= cur->u.list.count;
        cur = Init_stretch(cur, index, &last);
        setRun(run, a, past ? UINT64_MAX : last);
        break;
      }
      cur = Init_slot(cur, index);
      break;
    case INIT_STRING:
      if (i + 1 != n || entries[i]->record.type) {
        failed = true;
        break;
      }
      readChar(ev, Expr_ignoreParens(cur->u.string.literal), index, type, r);
      // The elements after the characters copied are zero.
      setRun(run, a, index >= cur->u.string.length ? UINT64_MAX : index);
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
  bool inactive = false;
  if (!cur && !failed && !goesOn) {
    // A hole above the subobject read: the rest of the path is in a zeroed object, each union
    // of which has its first member active.
    for (size_t j = i; j < n && !inactive; ++j) {
      QualType record = entries[j]->record;
      if (!record.type || QualType_kind(record) != TY_UNION)
        continue;
      size_t active = implicitActiveMember(record);
      if (entries[j]->index != active) {
        inactiveMember(ev, evaluated, record, (size_t)entries[j]->index, active, loc);
        inactive = true;
      }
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
  if (inactive) {
    SemaConst_noValue(r);
    return false;
  }
  if (cur && cur->kind == INIT_LIST && QualType_kind(cur->type) == TY_COMPLEX) {
    if (SemaConst_complexOfList(ev->s->types, cur, type, &r->value))
      r->hasValue = true;
    else
      SemaConst_recordFailure(ev, evaluated, loc);
    return false;
  }
  if (cur && cur->kind == INIT_LIST && !isAggregate(cur->type))
    cur = Init_slot(cur, 0);
  if (!cur) {
    if (i < n)
      // A hole holds the whole array of the element read: every element of it is zero.
      setRun(run, a, UINT64_MAX);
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
/// \param run As for readInit().
/// \return whether the read goes on in another object.
static bool readDecl(
    Evaluation *ev,
    bool evaluated,
    const ConstAddress *a,
    QualType type,
    SMLoc loc,
    NodeResult *r,
    ConstAddress *next,
    SMLoc *nextLoc,
    uint64_t *run) {
  const Decl *decl = a->base.decl;
  if (decl->kind != DECL_VAR || QualType_hasElementQual(a->baseType, QUAL_VOLATILE) ||
      !QualType_hasElementQual(a->baseType, QUAL_CONST)) {
    SemaConst_recordFailure(ev, evaluated, loc);
    return false;
  }
  if (!QualType_isIntegerType(a->baseType)) {
    ConstDetail d;
    SemaConst_startDetail(&d);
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
    return readInit(ev, evaluated, init, a, type, loc, r, next, nextLoc, run);
  if (a->path || a->onePastTheEnd) {
    SemaConst_recordFailure(ev, evaluated, loc);
    return false;
  }
  r->hasValue = true;
  r->value = *def->u.var.constValue;
  r->value.type = type;
  return false;
}

void SemaConst_readAddress(
    Evaluation *ev,
    bool evaluated,
    const ConstAddress *a,
    QualType lvalueType,
    SMLoc loc,
    NodeResult *r,
    uint64_t *run) {
  QualType type = QualType_valueType(lvalueType);
  SemaConst_noValue(r);
  if (run)
    *run = 1;
  if (a->invalid)
    // The path is unknown: the problem that made it so is the note, if any.
    return;
  bool isVolatile = QualType_hasElementQual(lvalueType, QUAL_VOLATILE);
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
      SemaConst_startDetail(&d);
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
          !QualType_hasElementQual(literal->type, QUAL_CONST)) {
        ConstDetail d;
        SemaConst_startDetail(&d);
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
      if (!readInit(
              ev, evaluated, literal->expr->u.compound.init, &cur, type, loc, r, &next, &loc, run))
        return;
      continue;
    }
    if (isVolatile || cur.baseKind != CONST_BASE_DECL) {
      SemaConst_recordFailure(ev, evaluated, loc);
      return;
    }
    if (!readDecl(ev, evaluated, &cur, type, loc, r, &next, &loc, run))
      return;
  }
}

void SemaConst_readLvalue(Evaluation *ev, const Expr *lvalue, bool evaluated, NodeResult *r) {
  if (!r->hasValue || r->value.kind != CONST_VALUE_ADDRESS) {
    SemaConst_noValue(r);
    return;
  }
  ConstAddress a = r->value.u.a;
  // Where the read is: the start of the conversion, as Clang's.
  SemaConst_readAddress(ev, evaluated, &a, lvalue->type, lvalue->range.start, r, NULL);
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
  QualType from = e->u.cast.operand->type, to = QualType_valueType(e->type);
  if (QualType_kind(to) == TY_POINTER && QualType_kind(PointerType_pointee(to)) == TY_VOID)
    return;
  ConstDetail d;
  SemaConst_startDetail(&d);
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
  QualType type = QualType_valueType(e->type);
  if (a.baseKind != CONST_BASE_NONE) {
    if (integerWidth(tt, type) != pointerBits) {
      SemaConst_recordFailure(ev, evaluated, SemaConst_exprLoc(e));
      return;
    }
    ConstAddress_invalidate(&a);
    SemaConst_addressValue(r, type, &a);
    return;
  }
  uint64_t value = pointerBits >= 64 ? a.offset : a.offset & ((UINT64_C(1) << pointerBits) - 1);
  r->hasValue = true;
  ConstValue_initInt(&r->value, tt, type, Int128_fromU64(value));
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

bool SemaConst_integerToPointer(
    NodeResult *r,
    const TypeTable *tt,
    const ConstValue *v,
    QualType type) {
  if (v->kind != CONST_VALUE_INT || !ConstValue_isKnown(v))
    return false;
  unsigned bits = TypeTable_target(tt)->pointerSize * 8u;
  uint64_t offset = ConstValue_int(v).lo;
  ConstAddress a;
  ConstAddress_initInteger(&a, bits >= 64 ? offset : offset & ((UINT64_C(1) << bits) - 1));
  SemaConst_addressValue(r, type, &a);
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
  // The evaluation has the values of atomic types with the types those hold.
  QualType type = QualType_valueType(e->type);
  bool operandAddress = a->hasValue && a->value.kind == CONST_VALUE_ADDRESS;
  if (k != CAST_LVALUE_TO_RVALUE && QualType_isArithmeticType(type) &&
      QualType_isArithmeticType(operand->type) && !operandAddress)
    return false;
  SemaConst_noValue(r);
  if (!a->hasValue)
    return true;
  ConstAddress addr;
  if (operandAddress)
    addr = a->value.u.a;
  ConstDetail d;
  switch (k) {
  case CAST_LVALUE_TO_RVALUE:
    if (operandAddress)
      SemaConst_readAddress(ev, evaluated, &addr, operand->type, operand->range.start, r, NULL);
    return true;
  case CAST_TO_VOID:
    r->hasValue = true;
    r->value = a->value;
    return true;
  case CAST_NULL_TO_POINTER:
    ConstAddress_initNull(
        &addr, QualType_kind(type) == TY_POINTER ? PointerType_pointee(type) : type);
    SemaConst_addressValue(r, type, &addr);
    return true;
  case CAST_INTEGRAL_TO_POINTER:
    if (operandAddress)
      SemaConst_addressValue(r, type, &addr);
    else if (!SemaConst_integerToPointer(r, tt, &a->value, type))
      break;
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
    SemaConst_addressValue(r, type, &addr);
    return true;
  }
  case CAST_FUNCTION_TO_POINTER_DECAY:
  case CAST_BUILTIN_FN_TO_FN_PTR:
  case CAST_NOOP:
    SemaConst_addressValue(r, type, &addr);
    return true;
  case CAST_BITCAST:
    bitCast(ev, e, evaluated, &addr);
    SemaConst_addressValue(r, type, &addr);
    return true;
  case CAST_POINTER_TO_BOOLEAN:
  case CAST_INTEGRAL_TO_BOOLEAN:
    truthValue(r, tt, type, &addr);
    return true;
  case CAST_POINTER_TO_INTEGRAL:
    pointerToInteger(ev, e, evaluated, addr, r);
    return true;
  case CAST_INTEGRAL:
    // Kept only by a conversion to an integer of the same width.
    if (integerWidth(tt, type) == integerWidth(tt, operand->type))
      SemaConst_addressValue(r, type, &addr);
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
  SemaConst_noValue(r);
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
  SemaConst_addressValue(r, e->type, &a);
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
  SemaConst_noValue(r);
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
    SemaConst_addressValue(r, e->type, &result);
    return true;
  }
  if (!(op == EXPR_OP_SUB && addrLeft && addrRight))
    SemaConst_recordFailure(ev, evaluated, e->loc);
  return true;
}
