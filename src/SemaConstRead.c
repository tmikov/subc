/// \file SemaConstRead.c
/// The reads of the constant evaluator (see SemaConst.c): of the objects a constant expression may
/// read, constant objects with constant initializers, compound literals and string literals,
/// through their addresses (SemaConstAddress.c), as Clang 18's evaluator does them in C, with the
/// notes it gives.

#include "SemaConstInternal.h"

#include "Init.h"
#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>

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
  d.type = decl->type;
  SemaConst_record(ev, evaluated, p, &d, loc, NULL);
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
  BumpAlloc *alloc = ev->s->cur;
  ConstDetail d;
  for (size_t i = from; i < n && !a->invalid; ++i) {
    const ConstPathEntry *e = entries[i];
    if (e->record.type) {
      ConstAddress_member(alloc, a, e->record, (size_t)e->index, &d);
      continue;
    }
    QualType array = a->mostDerivedType;
    uint64_t size;
    if (QualType_kind(array) != TY_ARRAY || !SemaConst_elementSize(ArrayType_element(array), &size))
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
/// is zero; an element of an array a string literal initializes is its character; an atomic
/// subobject is read as one of the type it holds (Init_valueNode()); a leaf has the value the
/// evaluation of the initializer kept (see Sema_checkStaticInit()); a whole structure, union or
/// array read is a value that is not computed. A subobject of a leaf of a whole aggregate that
/// reads an object (`{cs, 3}`, Init::source) is that object's: the read goes on there, as Clang
/// evaluates the copy. What the changes of an update do not initialize is read from its base. A
/// subobject of another expression of a whole aggregate, an inactive member of a union, a leaf
/// whose value was not kept, and an address one past the end are not read.
///
/// \param ev The evaluation.
/// \param evaluated Whether the read is evaluated.
/// \param init The initializer of the object.
/// \param mode The mode of its values: of a compound literal, the one in which it is read.
/// \param a The address read, its path known.
/// \param type The type read, unqualified.
/// \param loc Where the read is.
/// \param r Receives the value.
/// \param next Receives, when the read goes on in another object, the address of the subobject
///   read there.
/// \param nextMode Receives, when the read goes on in another object, the mode in which that one is
///   read (Init::sourceMode).
/// \param copyLoc Receives, when the read goes on in another object, where that one is copied: the
///   start of the leaf's lvalue.
/// \param run If not NULL, receives the number of elements that hold the value read (see
///   SemaConst_readAddress()); when the read goes on in another object, the most elements from
///   the one read on that are read there.
/// \return whether the read goes on in another object.
static bool readInit(
    Evaluation *ev,
    bool evaluated,
    const Init *init,
    ConstMode mode,
    const ConstAddress *a,
    QualType type,
    SMLoc loc,
    NodeResult *r,
    ConstAddress *next,
    ConstMode *nextMode,
    SMLoc *copyLoc,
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
  const Init *cur = init, *base = NULL;
  const Expr *lvalue;
  InitReading reading;
  // The base of the innermost update on the way, how many entries of the path lead to it, and the
  // last element of the stretch its changes leave to it.
  size_t baseDepth = 0;
  uint64_t baseLast = UINT64_MAX;
  bool failed = false, goesOn = false;
  i = 0;
  while (cur && !failed && !goesOn) {
    cur = Init_valueNode(cur);
    if (cur->kind == INIT_UPDATE) {
      base = cur->u.update.base;
      baseDepth = i;
      cur = cur->u.update.updater;
      continue;
    }
    if (i == n)
      break;
    const Init *list = cur;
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
        if (past)
          last = UINT64_MAX;
        if (last < baseLast)
          baseLast = last;
        setRun(run, a, baseLast);
        break;
      }
      cur = Init_slot(cur, index);
      break;
    case INIT_STRING:
      if (i + 1 != n || entries[i]->record.type) {
        failed = true;
        break;
      }
      readChar(ev, Expr_ignoreParensAndSelections(cur->u.string.literal), index, type, r);
      // The elements after the characters copied are zero.
      setRun(run, a, index >= cur->u.string.length ? baseLast : index);
      if (entries != local)
        free(entries);
      return false;
    case INIT_EXPR:
      reading = SemaConst_reading(cur, mode);
      if (!reading.source) {
        // Clang reads it, from the value.
        r->notComputed = true;
        failed = true;
        break;
      }
      // The copy of an object: the read goes on in it.
      *next = *reading.source;
      *nextMode = (ConstMode)reading.sourceMode;
      failed = !followPath(ev, next, entries, i, n);
      goesOn = !failed;
      setRun(run, a, baseLast);
      lvalue = SemaConst_copiedLvalue(cur->u.expr);
      *copyLoc = (lvalue ? lvalue : cur->u.expr)->range.start;
      break;
    default:
      failed = true;
      break;
    }
    ++i;
    if (!cur && list->keepHoles) {
      assert(base && "only the changes of an update keep what is in their holes");
      cur = base;
      i = baseDepth;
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
  cur = Init_valueNode(cur);
  if (cur && cur->kind == INIT_LIST && QualType_kind(cur->type) == TY_COMPLEX) {
    if (SemaConst_complexOfList(ev->s->types, cur, mode, type, &r->value))
      r->hasValue = true;
    else
      SemaConst_recordFailure(ev, evaluated, loc);
    return false;
  }
  if (cur && cur->kind == INIT_LIST && !SemaConst_isAggregate(cur->type))
    cur = Init_slot(cur, 0);
  if (!cur) {
    if (i < n)
      // A hole holds the whole array of the element read: every element of it is zero.
      setRun(run, a, baseLast);
    r->hasValue = true;
    SemaConst_zeroValue(ev->s->types, type, &r->value);
    return false;
  }
  const ConstValue *value = cur->kind == INIT_EXPR ? SemaConst_reading(cur, mode).value : NULL;
  if (value && !SemaConst_isAggregate(type)) {
    r->hasValue = true;
    r->value = *value;
    r->value.type = type;
    return false;
  }
  if (SemaConst_isAggregate(type) && (cur->kind != INIT_EXPR || value)) {
    r->hasValue = true;
    SemaConst_zeroValue(ev->s->types, type, &r->value);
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
/// \param nextMode Receives, then, the mode in which it is read there.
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
    ConstMode *nextMode,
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
  bool notComputed =
      def->u.var.constStatus == VAR_CONST_NOT_COMPUTED || (def->u.var.isGuessed && ev->forWarning);
  if (!isString && (notComputed || def->u.var.constStatus == VAR_CONST_NOT_CONSTANT)) {
    r->notComputed = notComputed;
    failRead(ev, evaluated, CONST_PROBLEM_VAR_INIT_NOT_CONSTANT, decl, loc);
    return false;
  }
  if (def->u.var.constStatus == VAR_CONST_UNKNOWN) {
    failRead(ev, evaluated, CONST_PROBLEM_VAR_INIT_ERROR, def, loc);
    return false;
  }
  if (!isString && def->u.var.constStatus != VAR_CONST_VALUE) {
    SemaConst_recordFailure(ev, evaluated, loc);
    return false;
  }
  if (Decl_isWeak(decl->first)) {
    failRead(ev, evaluated, CONST_PROBLEM_VAR_INIT_WEAK, decl, loc);
    return false;
  }
  if (isString || SemaConst_isAggregate(QualType_valueType(def->type))) {
    // The copy was made when the object was initialized: this read is where it was. The values are
    // those of the one evaluation of the object, whatever reads it.
    SMLoc copyLoc;
    return readInit(
        ev, evaluated, init, CONST_MODE_REQUIRED, a, type, loc, r, next, nextMode, &copyLoc, run);
  }
  if (a->path || a->onePastTheEnd) {
    SemaConst_recordFailure(ev, evaluated, loc);
    return false;
  }
  r->hasValue = true;
  r->value = *def->u.var.constValue;
  r->value.type = type;
  return false;
}

/// Record what the initializer of a compound literal reports where the literal is read.
///
/// \param ev The evaluation.
/// \param evaluated Whether the read is evaluated.
/// \param p What it reports.
/// \param mode The mode of the read; receives that under which the values are kept.
/// \param r Its result; receives NodeResult::notComputed.
/// \return whether there are values.
static bool recordInit(
    Evaluation *ev,
    bool evaluated,
    const ConstInitProblem *p,
    ConstMode *mode,
    NodeResult *r) {
  const ConstInitOutcome *o = &p->outcomes[*mode];
  if (evaluated) {
    ev->usesConstantP = ev->usesConstantP || p->usesConstantP;
    if (*mode == CONST_MODE_REQUIRED)
      SemaConst_recordState(ev, &p->state, p->loc);
    else if (o->failed)
      SemaConst_recordFailure(ev, true, NULL);
    ev->state.undefined = ev->state.undefined || o->undefined;
    ev->sideEffects = ev->sideEffects || o->sideEffects;
    ev->passedNotComputed = ev->passedNotComputed || o->passedNotComputed;
  }
  r->notComputed = o->notComputed;
  *mode = (ConstMode)o->values;
  return o->hasValues;
}

/// \param run A number of elements, lowered to \p most; or NULL.
/// \param most Lowered to \p run.
static void limitRun(uint64_t *run, uint64_t *most) {
  if (!run)
    return;
  if (*run < *most)
    *most = *run;
  *run = *most;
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
  // The most elements a run may have, by the updates of the initializers read before.
  uint64_t most = UINT64_MAX;
  // How a compound literal is read, and whether what its initializer reports is known: it is part
  // of what that of the literal that copies it did, or of what the read of the whole value did.
  bool isKnown = a->readMode;
  ConstMode mode = isKnown ? (ConstMode)(a->readMode - 1) : SemaConst_mode(ev, evaluated);
  ConstMode nextMode = mode;
  for (;; cur = next, mode = nextMode, isKnown = true) {
    if (run)
      *run = 1;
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
      const ConstCompoundLiteral *literal = cur.base.literal;
      // As in Clang, its initializer is evaluated before anything is read.
      if (literal->updateLoc) {
        // That evaluation stops at the update.
        SemaConst_recordFailure(ev, evaluated, literal->updateLoc);
        return;
      }
      // Clang's rule for GCC: an element of a compound literal of an array type is read only if
      // the type is constant.
      bool isRefused = QualType_kind(literal->type) == TY_ARRAY && !SemaConst_isAggregate(type) &&
          !QualType_hasElementQual(literal->type, QUAL_CONST);
      if (!literal->problem) {
        // The same in each mode.
        mode = CONST_MODE_REQUIRED;
      } else if (!recordInit(ev, evaluated && !isKnown, literal->problem, &mode, r)) {
        r->notComputed = r->notComputed && !isRefused;
        return;
      }
      if (isRefused) {
        ConstDetail d;
        SemaConst_startDetail(&d);
        d.problem = CONST_PROBLEM_READ_COMPOUND_LITERAL;
        d.hasValue = false;
        d.literal = literal->expr;
        SemaConst_record(ev, evaluated, CONST_PROBLEM_READ_COMPOUND_LITERAL, &d, loc, NULL);
        return;
      }
      bool goesOn = readInit(
          ev,
          evaluated,
          literal->expr->u.compound.init,
          mode,
          &cur,
          type,
          loc,
          r,
          &next,
          &nextMode,
          &loc,
          run);
      limitRun(run, &most);
      if (!goesOn)
        return;
      continue;
    }
    if (isVolatile || cur.baseKind != CONST_BASE_DECL) {
      SemaConst_recordFailure(ev, evaluated, loc);
      return;
    }
    bool goesOn = readDecl(ev, evaluated, &cur, type, loc, r, &next, &nextMode, run);
    limitRun(run, &most);
    if (!goesOn)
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
