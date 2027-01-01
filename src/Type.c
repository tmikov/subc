/// \file Type.c
/// The type table: unique types, qualifiers and typedefs (sizes and alignments are in TypeSize.c,
/// printing in TypePrint.c, compatibility and composite types in TypeCompat.c, atomic types in
/// TypeAtomic.c, the built-in typedefs in TypeBuiltin.c, the function type under pointers and
/// arrays that an attribute is for in TypeNoReturn.c).

#include "Type.h"

#include "TypeInternal.h"
#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

/// The number of parameters TypeTable_function() adjusts in a local array before it needs the
/// heap.
#define LOCAL_PARAMS 8

// ---------------------------------------------------------------------------------------------
// Making types

/// \param tt The table.
/// \param kind The kind.
/// \return a new type in the table's arena, zeroed but for \p kind, canonical.
static Type *newType(TypeTable *tt, TypeKind kind) {
  Type *t = BumpAlloc_alloc(tt->alloc_, sizeof(Type));
  memset(t, 0, sizeof(*t));
  t->kind = kind;
  t->canon = (QualType){t, 0};
  return t;
}

Type *TypeTable_allocType(TypeTable *tt, TypeKind kind) {
  return newType(tt, kind);
}

/// \param h The hash so far.
/// \param v A value to add to it.
/// \return the combined hash.
static uint64_t hashMix(uint64_t h, uint64_t v) {
  return h ^ (v + UINT64_C(0x9e3779b97f4a7c15) + (h << 6) + (h >> 2));
}

/// \param h The hash so far.
/// \param t A type to add to it.
/// \return the combined hash.
static uint64_t hashQualType(uint64_t h, QualType t) {
  return hashMix(hashMix(h, (uint64_t)(uintptr_t)t.type), t.quals);
}

/// \param tt The table.
/// \param h A hash of a type's structure.
/// \return \p h as a key of TypeTable::unique_, which reserves 0 and ~0; 1 for every hash if
///   the table's hash is degenerate (see TypeTable_setDegenerateHash()).
static uintptr_t hashKey(const TypeTable *tt, uint64_t h) {
  if (tt->degenerateHash_)
    return 1;
  uintptr_t key = (uintptr_t)(h ^ (h >> 32));
  if (key == 0 || key == ~(uintptr_t)0)
    key = 1;
  return key;
}

uintptr_t TypeTable_derivedKey(const TypeTable *tt, TypeKind kind, QualType inner) {
  return hashKey(tt, hashQualType(hashMix(0, kind), inner));
}

/// \param a A type.
/// \param b A type of the same kind.
/// \return whether \p a and \p b have the same structure, for the kinds the table makes unique
///   through TypeTable::unique_.
static bool sameStructure(const Type *a, const Type *b) {
  switch (a->kind) {
  case TY_POINTER:
  case TY_BLOCK_POINTER:
    return QualType_equals(a->u.pointer.pointee, b->u.pointer.pointee);
  case TY_ARRAY:
    return QualType_equals(a->u.array.elem, b->u.array.elem) &&
        a->u.array.bound == b->u.array.bound && a->u.array.size == b->u.array.size &&
        a->u.array.boundOrigin == b->u.array.boundOrigin &&
        a->u.array.elemAlignLeftOut == b->u.array.elemAlignLeftOut;
  case TY_FUNCTION:
    if (!QualType_equals(a->u.function.ret, b->u.function.ret) ||
        a->u.function.count != b->u.function.count ||
        a->u.function.variadic != b->u.function.variadic ||
        a->u.function.prototyped != b->u.function.prototyped ||
        a->u.function.noReturn != b->u.function.noReturn)
      return false;
    for (size_t i = 0; i < a->u.function.count; ++i) {
      if (!QualType_equals(a->u.function.params[i], b->u.function.params[i]))
        return false;
    }
    return true;
  case TY_ATOMIC:
    return QualType_equals(a->u.atomic.value, b->u.atomic.value);
  case TY_ALIGNED:
    return a->u.aligned.underlying == b->u.aligned.underlying &&
        a->u.aligned.align == b->u.aligned.align;
  case TY_TYPEDEF:
    return a->u.typedef_.name == b->u.typedef_.name &&
        QualType_equals(a->u.typedef_.underlying, b->u.typedef_.underlying) &&
        a->u.typedef_.align == b->u.typedef_.align &&
        a->u.typedef_.warnsIfUnused == b->u.typedef_.warnsIfUnused;
  case TY_TYPEOF:
    return QualType_equals(a->u.typeof_.underlying, b->u.typeof_.underlying) &&
        a->u.typeof_.exprText == b->u.typeof_.exprText &&
        a->u.typeof_.isErrorMark == b->u.typeof_.isErrorMark &&
        (!a->u.typeof_.isErrorMark || a->error == b->error);
  default:
    assert(false && "the kind is not made unique by structure");
    return false;
  }
}

const Type *TypeTable_findUnique(TypeTable *tt, uintptr_t key, const Type *probe) {
  UintptrVoidTableEntry *entry = UintptrVoidTable_find(&tt->unique_, key);
  if (!entry)
    return NULL;
  for (const Type *t = entry->value; t; t = t->hashNext) {
    if (t->kind == probe->kind && sameStructure(t, probe))
      return t;
  }
  return NULL;
}

const Type *TypeTable_insertUnique(TypeTable *tt, uintptr_t key, const Type *probe) {
  Type *t = newType(tt, probe->kind);
  *t = *probe;
  if (!t->canon.type)
    t->canon = (QualType){t, 0};
  UintptrVoidTableEntry *entry = UintptrVoidTable_insertKey(&tt->unique_, key, NULL);
  t->hashNext = entry->value;
  entry->value = t;
  return t;
}

const Type *TypeTable_alignedType(TypeTable *tt, const Type *underlying, unsigned align) {
  assert(
      underlying->kind != TY_ALIGNED && underlying->canon.type == underlying &&
      underlying->canon.quals == 0 && "the underlying type must be canonical");
  Type probe;
  memset(&probe, 0, sizeof(probe));
  probe.kind = TY_ALIGNED;
  probe.u.aligned.table = tt;
  probe.u.aligned.underlying = underlying;
  probe.u.aligned.align = align;
  probe.error = underlying->error;
  uintptr_t key =
      hashKey(tt, hashMix(hashMix(hashMix(0, TY_ALIGNED), (uint64_t)(uintptr_t)underlying), align));
  const Type *found = TypeTable_findUnique(tt, key, &probe);
  return found ? found : TypeTable_insertUnique(tt, key, &probe);
}

/// \param error A TypeError.
/// \param part A type that another is made of.
/// \return the stronger of \p error and that of \p part.
static TypeError worseError(TypeError error, QualType part) {
  return part.type->error > error ? part.type->error : error;
}

/// \param tt The table.
/// \param t An array type.
/// \return the key of \p t in TypeTable::unique_.
static uintptr_t arrayKey(const TypeTable *tt, const Type *t) {
  uint64_t h = hashQualType(hashMix(0, TY_ARRAY), t->u.array.elem);
  h = hashMix(hashMix(h, t->u.array.bound), t->u.array.size);
  h = hashMix(h, t->u.array.elemAlignLeftOut);
  return hashKey(tt, hashMix(h, (uint64_t)(uintptr_t)t->u.array.boundOrigin));
}

/// \param elem The element type of an array.
/// \return whether an `aligned` typedef gave it an alignment that an array of it can leave out
///   (see Type::u.array.elemAlignLeftOut).
static bool hasAlignToLeaveOut(QualType elem) {
  const Type *c = elem.type->canon.type;
  return c->kind == TY_ALIGNED && Type_canonIsComplete(c) &&
      Type_canonAlign(c->u.aligned.underlying) != c->u.aligned.align;
}

/// Make an array type.
///
/// \param tt The table.
/// \param elem The element type.
/// \param bound The kind of bound.
/// \param size The number of elements of an ARRAY_BOUND_CONSTANT array.
/// \param sizeExpr The size expression of an array whose bound has one (ArrayBound_hasOrigin()), or
///   of an ARRAY_BOUND_CONSTANT one of arrays of variable length (of others it is left out).
/// \param boundOrigin For an array with a size expression: NULL to make a new one, or the one this
///   is a form of, to find or make that form.
/// \param elemAlignLeftOut Whether to leave out the alignment an `aligned` typedef gave \p elem,
///   if one did.
/// \return the array type.
static const Type *makeArray(
    TypeTable *tt,
    QualType elem,
    ArrayBound bound,
    uint64_t size,
    const void *sizeExpr,
    const Type *boundOrigin,
    bool elemAlignLeftOut) {
  elemAlignLeftOut = elemAlignLeftOut && hasAlignToLeaveOut(elem);
  // Whether each such array is a type of its own.
  bool own = ArrayBound_hasOrigin(bound) ||
      (bound == ARRAY_BOUND_CONSTANT && sizeExpr && QualType_isVariableArray(elem));
  Type probe;
  memset(&probe, 0, sizeof(probe));
  probe.kind = TY_ARRAY;
  probe.u.array.table = tt;
  probe.u.array.elem = elem;
  probe.u.array.bound = bound;
  probe.u.array.size = bound == ARRAY_BOUND_CONSTANT ? size : 0;
  probe.u.array.sizeExpr = own ? sizeExpr : NULL;
  probe.u.array.boundOrigin = own ? boundOrigin : NULL;
  probe.u.array.elemAlignLeftOut = elemAlignLeftOut;
  // `[*]` stands for a bound that is not constant (C11 6.7.6.2p4).
  bool surely = bound == ARRAY_BOUND_VARIABLE || bound == ARRAY_BOUND_STAR;
  bool variable = surely || bound == ARRAY_BOUND_NOT_COMPUTED;
  const Type *under = QualType_canonBase(elem);
  probe.variablyModified = variable || under->variablyModified;
  probe.variableArray = variable || (bound == ARRAY_BOUND_CONSTANT && under->variableArray);
  probe.surelyModified = surely || under->surelyModified;
  probe.surelyVariable = surely || (probe.variableArray && under->surelyVariable);
  probe.error = worseError(bound == ARRAY_BOUND_ERROR ? TYPE_ERROR_WRITTEN : TYPE_ERROR_NONE, elem);

  if (own && !boundOrigin) {
    // A new array, its own origin. It is recorded under that origin, so that a form of it with
    // the same element is itself. Its canonical form, if it is not canonical, is a form of it.
    Type *t = newType(tt, TY_ARRAY);
    t->variablyModified = probe.variablyModified;
    t->variableArray = probe.variableArray;
    t->surelyModified = probe.surelyModified;
    t->surelyVariable = probe.surelyVariable;
    t->error = probe.error;
    t->u.array = probe.u.array;
    t->u.array.boundOrigin = t;
    UintptrVoidTableEntry *entry = UintptrVoidTable_insertKey(&tt->unique_, arrayKey(tt, t), NULL);
    t->hashNext = entry->value;
    entry->value = t;
    QualType canonElem = QualType_canonical(elem);
    if (!QualType_equals(canonElem, elem))
      t->canon =
          (QualType){makeArray(tt, canonElem, bound, size, sizeExpr, t, elemAlignLeftOut), 0};
    return t;
  }

  uintptr_t key = arrayKey(tt, &probe);
  const Type *found = TypeTable_findUnique(tt, key, &probe);
  if (found)
    return found;
  QualType canonElem = QualType_canonical(elem);
  if (!QualType_equals(canonElem, elem))
    probe.canon = (QualType){
        makeArray(tt, canonElem, bound, size, sizeExpr, boundOrigin, elemAlignLeftOut), 0};
  return TypeTable_insertUnique(tt, key, &probe);
}

/// \param t An array type.
/// \param quals Qualifiers.
/// \return the array type of the element of \p t with \p quals added.
static const Type *qualifyArray(const Type *t, unsigned quals) {
  return TypeTable_arrayForm(t->u.array.table, t, QualType_withQuals(t->u.array.elem, quals));
}

QualType QualType_withQuals(QualType t, unsigned quals) {
  quals |= t.quals;
  if (quals == 0)
    return t;
  if (t.type->kind == TY_ARRAY)
    return (QualType){qualifyArray(t.type, quals), 0};
  if (t.type->kind == TY_ALIGNED && t.type->u.aligned.underlying->kind == TY_ARRAY) {
    const Type *arr = qualifyArray(t.type->u.aligned.underlying, quals);
    return (QualType){
        TypeTable_alignedType(t.type->u.aligned.table, arr, t.type->u.aligned.align), 0};
  }
  return (QualType){t.type, quals};
}

QualType QualType_canonical(QualType t) {
  QualType c = t.type->canon;
  return QualType_withQuals(c, t.quals);
}

bool QualType_equals(QualType a, QualType b) {
  return a.type == b.type && a.quals == b.quals;
}

bool QualType_isSameUnqualified(QualType a, QualType b) {
  while (!QualType_isSame(a, b) && QualType_kind(a) == TY_ARRAY && QualType_kind(b) == TY_ARRAY) {
    // A bound with a size expression is its own.
    ArrayBound bound = ArrayType_bound(a);
    if (bound != ArrayType_bound(b) || ArrayType_size(a) != ArrayType_size(b) ||
        ArrayType_sizeExpr(a) || ArrayBound_hasOrigin(bound) || bound == ARRAY_BOUND_STAR)
      return false;
    a = ArrayType_element(a);
    b = ArrayType_element(b);
  }
  return QualType_isSame(QualType_unqualified(a), QualType_unqualified(b));
}

/// \param tt The table.
/// \param kind The kind.
/// \param size The size.
/// \param align The alignment.
/// \return a new canonical scalar type.
static const Type *newScalar(TypeTable *tt, TypeKind kind, uint64_t size, unsigned align) {
  Type *t = newType(tt, kind);
  t->size = size;
  t->align = align;
  return t;
}

void TypeTable_setSizeExprPrinter(TypeTable *tt, TypeSizeExprPrinter printer, void *ctx) {
  tt->sizeExprPrinter_ = printer;
  tt->sizeExprPrinterCtx_ = ctx;
}

void TypeTable_init(TypeTable *tt, const Target *target, BumpAlloc *alloc, StringTable *strings) {
  memset(tt, 0, sizeof(*tt));
  tt->target_ = target;
  tt->strings_ = strings;
  tt->alloc_ = alloc;
  UintptrVoidTable_init(&tt->unique_);

  tt->builtin_[TY_VOID] = newScalar(tt, TY_VOID, 0, 0);
  tt->builtin_[TY_BOOL] = newScalar(tt, TY_BOOL, 1, 1);
  for (TypeKind k = TY_CHAR; k <= TY_UCHAR; ++k)
    tt->builtin_[k] = newScalar(tt, k, 1, 1);
  tt->builtin_[TY_SHORT] = newScalar(tt, TY_SHORT, target->shortSize, target->shortSize);
  tt->builtin_[TY_USHORT] = newScalar(tt, TY_USHORT, target->shortSize, target->shortSize);
  tt->builtin_[TY_INT] = newScalar(tt, TY_INT, target->intSize, target->intSize);
  tt->builtin_[TY_UINT] = newScalar(tt, TY_UINT, target->intSize, target->intSize);
  tt->builtin_[TY_LONG] = newScalar(tt, TY_LONG, target->longSize, target->longSize);
  tt->builtin_[TY_ULONG] = newScalar(tt, TY_ULONG, target->longSize, target->longSize);
  tt->builtin_[TY_LLONG] = newScalar(tt, TY_LLONG, target->longLongSize, target->longLongSize);
  tt->builtin_[TY_ULLONG] = newScalar(tt, TY_ULLONG, target->longLongSize, target->longLongSize);
  tt->builtin_[TY_INT128] = newScalar(tt, TY_INT128, target->int128Size, target->int128Align);
  tt->builtin_[TY_UINT128] = newScalar(tt, TY_UINT128, target->int128Size, target->int128Align);
  tt->builtin_[TY_FLOAT16] = newScalar(tt, TY_FLOAT16, 2, 2);
  tt->builtin_[TY_FLOAT] = newScalar(tt, TY_FLOAT, target->floatSize, target->floatSize);
  tt->builtin_[TY_DOUBLE] = newScalar(tt, TY_DOUBLE, target->doubleSize, target->doubleSize);
  tt->builtin_[TY_LDOUBLE] =
      newScalar(tt, TY_LDOUBLE, target->longDoubleSize, target->longDoubleAlign);
  tt->unknown_ = newScalar(tt, TY_UNKNOWN, 0, 0);
}

void TypeTable_done(TypeTable *tt) {
  UintptrVoidTable_done(&tt->unique_);
}

void TypeTable_setDegenerateHash(TypeTable *tt) {
  assert(UintptrVoidTable_size(&tt->unique_) == 0 && "no type made unique by structure yet");
  tt->degenerateHash_ = true;
}

const Target *TypeTable_target(const TypeTable *tt) {
  return tt->target_;
}

QualType TypeTable_builtin(TypeTable *tt, TypeKind kind) {
  assert(kind <= TY_LDOUBLE && "not a built-in kind");
  return (QualType){tt->builtin_[kind], 0};
}

QualType TypeTable_unknown(TypeTable *tt) {
  return (QualType){tt->unknown_, 0};
}

QualType TypeTable_complex(TypeTable *tt, TypeKind elementKind) {
  assert(elementKind >= TY_CHAR && elementKind <= TY_LDOUBLE && "not a complex element kind");
  if (!tt->complex_[elementKind]) {
    const Type *elem = tt->builtin_[elementKind];
    Type *t = newType(tt, TY_COMPLEX);
    t->size = 2 * elem->size;
    t->align = elem->align;
    t->u.complex.elem = elem;
    tt->complex_[elementKind] = t;
  }
  return (QualType){tt->complex_[elementKind], 0};
}

/// \param tt The table.
/// \param kind TY_POINTER or TY_BLOCK_POINTER.
/// \param pointee The type pointed to.
/// \return the pointer type of that kind, with the size and alignment of a data pointer.
static QualType makePointer(TypeTable *tt, TypeKind kind, QualType pointee) {
  Type probe;
  memset(&probe, 0, sizeof(probe));
  probe.kind = kind;
  probe.size = tt->target_->pointerSize;
  probe.align = tt->target_->pointerSize;
  probe.variablyModified = QualType_isVariablyModified(pointee);
  probe.surelyModified = QualType_canonBase(pointee)->surelyModified;
  probe.error = pointee.type->error;
  probe.u.pointer.pointee = pointee;
  uintptr_t key = TypeTable_derivedKey(tt, kind, pointee);
  const Type *found = TypeTable_findUnique(tt, key, &probe);
  if (found)
    return (QualType){found, 0};
  QualType canonPointee = QualType_canonical(pointee);
  if (!QualType_equals(canonPointee, pointee))
    probe.canon = makePointer(tt, kind, canonPointee);
  return (QualType){TypeTable_insertUnique(tt, key, &probe), 0};
}

QualType TypeTable_pointer(TypeTable *tt, QualType pointee) {
  return makePointer(tt, TY_POINTER, pointee);
}

QualType TypeTable_blockPointer(TypeTable *tt, QualType pointee) {
  assert(QualType_kind(pointee) == TY_FUNCTION && "a block of a function type");
  return makePointer(tt, TY_BLOCK_POINTER, pointee);
}

const Type *TypeTable_arrayForm(TypeTable *tt, const Type *array, QualType elem) {
  assert(array->kind == TY_ARRAY && "not an array type");
  return makeArray(
      tt,
      elem,
      array->u.array.bound,
      array->u.array.size,
      array->u.array.sizeExpr,
      array->u.array.boundOrigin,
      array->u.array.elemAlignLeftOut);
}

QualType TypeTable_array(
    TypeTable *tt,
    QualType elem,
    ArrayBound bound,
    uint64_t size,
    const void *sizeExpr) {
  return (QualType){makeArray(tt, elem, bound, size, sizeExpr, NULL, false), 0};
}

QualType TypeTable_paramType(TypeTable *tt, QualType t, unsigned bracketQuals, bool bracketAtomic) {
  QualType bare = QualType_desugarTop(t);
  const Type *base = bare.type->kind == TY_ALIGNED ? bare.type->u.aligned.underlying : bare.type;
  if (base->kind == TY_ARRAY) {
    QualType p = TypeTable_pointer(tt, QualType_withQuals(base->u.array.elem, bare.quals));
    if (bracketAtomic) {
      p = TypeTable_atomic(tt, p);
      bracketQuals &= ~(unsigned)QUAL_RESTRICT;
    }
    return QualType_withQuals(p, bracketQuals);
  }
  assert(bracketQuals == 0 && !bracketAtomic && "qualifiers in brackets but no array");
  if (base->kind == TY_FUNCTION)
    return TypeTable_pointer(tt, (QualType){t.type, 0});
  return t;
}

/// \param tt The table.
/// \param param A parameter type as written.
/// \return \p param adjusted: an array to a pointer to its element, a function to a pointer to
///   it; any other type as it is, its sugar and top-level qualifiers kept.
static QualType adjustParam(TypeTable *tt, QualType param) {
  QualType bare = QualType_desugarTop(param);
  const Type *base = bare.type->kind == TY_ALIGNED ? bare.type->u.aligned.underlying : bare.type;
  if (base->kind == TY_ARRAY || base->kind == TY_FUNCTION)
    return TypeTable_paramType(tt, param, 0, false);
  return param;
}

/// Make a function type from adjusted parameters.
///
/// \param tt The table.
/// \param ret The return type.
/// \param params The adjusted parameter types.
/// \param count Their number.
/// \param variadic Whether the parameters end in `...`.
/// \param prototyped Whether it has a prototype.
/// \param noReturn Whether it has the attribute `noreturn`.
/// \return the function type.
static const Type *makeFunction(
    TypeTable *tt,
    QualType ret,
    const QualType *params,
    size_t count,
    bool variadic,
    bool prototyped,
    bool noReturn) {
  Type probe;
  memset(&probe, 0, sizeof(probe));
  probe.kind = TY_FUNCTION;
  probe.u.function.ret = ret;
  probe.u.function.params = params;
  probe.u.function.count = count;
  probe.u.function.variadic = variadic;
  probe.u.function.prototyped = prototyped;
  probe.u.function.noReturn = noReturn;
  probe.variablyModified = QualType_isVariablyModified(ret);
  probe.surelyModified = QualType_canonBase(ret)->surelyModified;
  probe.error = ret.type->error;
  // As in Clang, a function type without a prototype is known whatever it returns.
  if (!prototyped && probe.error > TYPE_ERROR_CONTAINED)
    probe.error = TYPE_ERROR_CONTAINED;
  uint64_t h = hashQualType(hashMix(0, TY_FUNCTION), ret);
  h = hashMix(hashMix(hashMix(hashMix(h, count), variadic), prototyped), noReturn);
  for (size_t i = 0; i < count; ++i) {
    h = hashQualType(h, params[i]);
    probe.error = worseError(probe.error, params[i]);
  }
  uintptr_t key = hashKey(tt, h);
  const Type *found = TypeTable_findUnique(tt, key, &probe);
  if (found)
    return found;

  QualType local[LOCAL_PARAMS] = {{NULL, 0}};
  QualType *canonParams = count <= LOCAL_PARAMS ? local : xmalloc(count * sizeof(QualType));
  QualType canonRet = QualType_canonical(ret);
  bool canonical = QualType_equals(canonRet, ret);
  for (size_t i = 0; i < count; ++i) {
    // The top-level qualifiers of a parameter are not part of the type (C11 6.7.6.3p15); the
    // alignment an `aligned` typedef gave it, in its TY_ALIGNED type, is.
    canonParams[i] = (QualType){QualType_canonical(params[i]).type, 0};
    canonical = canonical && QualType_equals(canonParams[i], params[i]);
  }
  if (!canonical) {
    probe.canon = (QualType){
        makeFunction(tt, canonRet, canonParams, count, variadic, prototyped, noReturn), 0};
  }
  if (canonParams != local)
    free(canonParams);

  if (count) {
    QualType *copy = BumpAlloc_alloc(tt->alloc_, count * sizeof(QualType));
    memcpy(copy, params, count * sizeof(QualType));
    probe.u.function.params = copy;
  }
  return TypeTable_insertUnique(tt, key, &probe);
}

QualType TypeTable_function(
    TypeTable *tt,
    QualType ret,
    const QualType *params,
    size_t count,
    bool variadic,
    bool prototyped) {
  assert((prototyped || (count == 0 && !variadic)) && "an unprototyped function has no params");
  QualType local[LOCAL_PARAMS] = {{NULL, 0}};
  QualType *adjusted = count <= LOCAL_PARAMS ? local : xmalloc(count * sizeof(QualType));
  for (size_t i = 0; i < count; ++i)
    adjusted[i] = adjustParam(tt, params[i]);
  const Type *t = makeFunction(tt, ret, adjusted, count, variadic, prototyped, false);
  if (adjusted != local)
    free(adjusted);
  return (QualType){t, 0};
}

QualType TypeTable_withNoReturn(TypeTable *tt, QualType function, bool noReturn) {
  assert(QualType_kind(function) == TY_FUNCTION && "not a function type");
  if (Type_isNoReturn(function.type) == noReturn)
    return function;
  const Type *f = QualType_desugarTop(function).type;
  if (f->kind == TY_ALIGNED)
    f = f->u.aligned.underlying;
  const Type *made = makeFunction(
      tt,
      f->u.function.ret,
      f->u.function.params,
      f->u.function.count,
      f->u.function.variadic,
      f->u.function.prototyped,
      noReturn);
  QualType t = {made, 0};
  return function.type->error > made->error ? TypeTable_withError(tt, t, function.type->error) : t;
}

bool Type_isNoReturn(const Type *t) {
  const Type *f = QualType_canonBase((QualType){t, 0});
  return f->kind == TY_FUNCTION && f->u.function.noReturn;
}

/// \param tt The table.
/// \param underlying The type the typedef stands for.
/// \param align 0, or the alignment an `aligned` attribute gave the typedef.
/// \return the canonical form of a typedef of \p underlying with \p align.
static QualType typedefCanonical(TypeTable *tt, QualType underlying, unsigned align) {
  QualType c = QualType_canonical(underlying);
  if (align == 0)
    return c;
  const Type *base = c.type->kind == TY_ALIGNED ? c.type->u.aligned.underlying : c.type;
  return (QualType){TypeTable_alignedType(tt, base, align), c.quals};
}

/// TypeTable_typedef() and TypeTable_warnedTypedef().
///
/// \param tt The table.
/// \param name The name.
/// \param underlying The type it stands for.
/// \param align 0, or its alignment.
/// \param warned Whether it has the attribute `warn_unused_result`.
/// \return the typedef type.
static QualType makeTypedef(
    TypeTable *tt,
    const UniqString *name,
    QualType underlying,
    unsigned align,
    bool warned) {
  assert(name && "a typedef has a name");
  assert((align & (align - 1)) == 0 && "the alignment is a power of two");
  assert(align <= TYPE_MAX_ALIGN && "the alignment is at most TYPE_MAX_ALIGN");
  Type probe;
  memset(&probe, 0, sizeof(probe));
  probe.kind = TY_TYPEDEF;
  probe.u.typedef_.name = name;
  probe.u.typedef_.underlying = underlying;
  probe.u.typedef_.align = align;
  probe.u.typedef_.warnsIfUnused = warned || QualType_warnsIfUnused(underlying);
  uint64_t h = hashQualType(hashMix(hashMix(0, TY_TYPEDEF), (uint64_t)(uintptr_t)name), underlying);
  uintptr_t key = hashKey(tt, hashMix(h, align));
  const Type *found = TypeTable_findUnique(tt, key, &probe);
  if (found)
    return (QualType){found, 0};
  probe.canon = typedefCanonical(tt, underlying, align);
  probe.error =
      underlying.type->error == TYPE_ERROR_LASTING ? TYPE_ERROR_LASTING : probe.canon.type->error;
  return (QualType){TypeTable_insertUnique(tt, key, &probe), 0};
}

QualType
TypeTable_typedef(TypeTable *tt, const UniqString *name, QualType underlying, unsigned align) {
  return makeTypedef(tt, name, underlying, align, false);
}

QualType TypeTable_warnedTypedef(
    TypeTable *tt,
    const UniqString *name,
    QualType underlying,
    unsigned align) {
  return makeTypedef(tt, name, underlying, align, true);
}

QualType TypeTable_typeof(TypeTable *tt, QualType underlying) {
  Type probe;
  memset(&probe, 0, sizeof(probe));
  probe.kind = TY_TYPEOF;
  probe.u.typeof_.underlying = underlying;
  uintptr_t key = TypeTable_derivedKey(tt, TY_TYPEOF, underlying);
  const Type *found = TypeTable_findUnique(tt, key, &probe);
  if (found)
    return (QualType){found, 0};
  probe.canon = QualType_canonical(underlying);
  probe.error = underlying.type->error;
  return (QualType){TypeTable_insertUnique(tt, key, &probe), 0};
}

QualType TypeTable_withError(TypeTable *tt, QualType t, TypeError error) {
  Type probe;
  memset(&probe, 0, sizeof(probe));
  probe.kind = TY_TYPEOF;
  probe.u.typeof_.underlying = t;
  probe.u.typeof_.isErrorMark = true;
  probe.error = worseError(error, t);
  uintptr_t key = hashKey(tt, hashQualType(hashMix(hashMix(0, TY_TYPEOF), probe.error), t));
  const Type *found = TypeTable_findUnique(tt, key, &probe);
  if (found)
    return (QualType){found, 0};
  probe.canon = QualType_canonical(t);
  return (QualType){TypeTable_insertUnique(tt, key, &probe), 0};
}

QualType
TypeTable_typeofExpr(TypeTable *tt, QualType underlying, const char *text, struct Expr *operand) {
  assert((!operand || QualType_isVariablyModified(underlying)) && "the operand is evaluated");
  Type *t = newType(tt, TY_TYPEOF);
  t->u.typeof_.underlying = underlying;
  t->u.typeof_.exprText = text;
  t->u.typeof_.operand = operand;
  t->canon = QualType_canonical(underlying);
  t->error = underlying.type->error;
  return (QualType){t, 0};
}

/// \param t An array type of constant size, not too large.
/// \return whether its size is no multiple of the alignment an `aligned` typedef gave it, if one
///   did.
static bool isOffItsAlign(QualType t) {
  unsigned align = QualType_alignedAttr(t);
  return align != 0 && QualType_sizeOf(t) % align != 0;
}

/// \param t An array type as a declaration names it.
/// \return whether GCC refuses an array of \p t although the typedef that names it includes a
///   qualifier: the qualifiers were first added to an array type whose size is no multiple of its
///   alignment, as `const A` is where `A` is an `int[3]` aligned to 8. GCC accepts it, to leave the
///   alignment out, if the innermost elements are written with a typedef, or if no typedef names
///   the qualified type, only `__typeof__`.
static bool isRefusedQualifiedElement(QualType t) {
  QualType inner = {t.type, 0};
  while (QualType_kind(inner) == TY_ARRAY)
    inner = ArrayType_elementAsWritten(inner);
  while (inner.type->kind == TY_TYPEOF)
    inner = Type_namedType(inner.type);
  if (inner.type->canon.type != inner.type)
    return false;
  bool byTypedef = false;
  for (const Type *s = t.type; Type_isNamingSugar(s); s = Type_namedType(s).type) {
    byTypedef = byTypedef || s->kind == TY_TYPEDEF;
    QualType named = {Type_namedType(s).type, 0};
    if (Type_namedType(s).quals != 0 && QualType_elementQuals(named) == 0)
      return byTypedef && QualType_hasConstantSize(named) && !QualType_isTooLarge(named) &&
          isOffItsAlign(named);
  }
  return false;
}

/// \param t A type as a declaration names it.
/// \return whether it is an array type that GCC refuses, as at some depth in it the size of the
///   elements of an array is no multiple of their alignment.
static bool isRefusedArray(QualType t) {
  if (QualType_kind(t) != TY_ARRAY || !QualType_hasConstantSize(t) || QualType_isTooLarge(t))
    return false;
  for (;;) {
    QualType elem = ArrayType_elementAsWritten(t);
    if (QualType_kind(elem) != TY_ARRAY)
      return false;
    const Type *array = QualType_desugarTop(t).type;
    if (array->kind == TY_ALIGNED)
      array = array->u.aligned.underlying;
    if (!array->u.array.elemAlignLeftOut &&
        (isOffItsAlign(elem) || isRefusedQualifiedElement(elem)))
      return true;
    t = elem;
  }
}

/// \param tt The table.
/// \param t A type as a declaration names it.
/// \return the qualifiers that the typedef or `__typeof__` that names \p t includes, on its
///   innermost element if it is an array: what makes the declaration leave out the alignment an
///   `aligned` typedef gave \p t (see TypeTable_declaredArray()). 0 if nothing is to be left out:
///   on the macOS targets, of a type without such an alignment, of an array type GCC refuses, and
///   of an atomic type or an array of atomic elements, which are accessed with instructions that
///   need their alignment.
static unsigned qualsAgainstAlign(const TypeTable *tt, QualType t) {
  if (!followsGcc(tt->target_) || !QualType_alignedAttr(t))
    return 0;
  QualType inner = {t.type, 0};
  while (QualType_kind(inner) == TY_ARRAY)
    inner = ArrayType_element(inner);
  return QualType_kind(inner) == TY_ATOMIC || isRefusedArray(t) ? 0 : QualType_quals(inner);
}

/// \param tt The table.
/// \param t A type to which an `aligned` typedef gave an alignment.
/// \return the same type under the same name, without that alignment.
static QualType withoutTypedefAlign(TypeTable *tt, QualType t) {
  QualType bare = QualType_desugarTop((QualType){t.type, 0});
  if (bare.type->kind == TY_ALIGNED)
    bare.type = bare.type->u.aligned.underlying;
  bare = QualType_withQuals((QualType){bare.type, 0}, bare.quals);
  if (t.type->kind == TY_TYPEDEF)
    bare = makeTypedef(tt, t.type->u.typedef_.name, bare, 0, t.type->u.typedef_.warnsIfUnused);
  else if (t.type->kind == TY_TYPEOF && t.type->u.typeof_.exprText)
    bare = TypeTable_typeofExpr(tt, bare, t.type->u.typeof_.exprText, t.type->u.typeof_.operand);
  else if (t.type->kind == TY_TYPEOF && t.type->u.typeof_.isErrorMark)
    bare = TypeTable_withError(tt, bare, t.type->error);
  else if (t.type->kind == TY_TYPEOF)
    bare = TypeTable_typeof(tt, bare);
  return QualType_withQuals(bare, t.quals);
}

QualType TypeTable_declaredQualified(TypeTable *tt, QualType t, unsigned quals) {
  if (QualType_kind(t) == TY_ARRAY) {
    unsigned named = qualsAgainstAlign(tt, t);
    if (named && ((t.quals | quals) & ~named))
      t = withoutTypedefAlign(tt, t);
  }
  return QualType_withQuals(t, quals);
}

QualType TypeTable_declaredArray(
    TypeTable *tt,
    QualType elem,
    ArrayBound bound,
    uint64_t size,
    const void *sizeExpr) {
  unsigned named = qualsAgainstAlign(tt, elem);
  if (named && (elem.quals & ~named))
    elem = withoutTypedefAlign(tt, elem);
  else if (
      named && !ArrayBound_hasOrigin(bound) && QualType_kind(elem) == TY_ARRAY &&
      isRefusedQualifiedElement(elem))
    named = 0;
  return (QualType){makeArray(tt, elem, bound, size, sizeExpr, NULL, named != 0), 0};
}

/// \param tt The table.
/// \param kind TY_STRUCT, TY_UNION or TY_ENUM.
/// \param tag The tag, or NULL.
/// \return a new incomplete record or enumeration type.
static Type *newTagType(TypeTable *tt, TypeKind kind, const UniqString *tag) {
  Type *t = newType(tt, kind);
  t->u.tag.tag = tag;
  return t;
}

QualType TypeTable_newRecord(TypeTable *tt, bool isUnion, const UniqString *tag) {
  return (QualType){newTagType(tt, isUnion ? TY_UNION : TY_STRUCT, tag), 0};
}

QualType TypeTable_newEnum(TypeTable *tt, const UniqString *tag) {
  return (QualType){newTagType(tt, TY_ENUM, tag), 0};
}

void TagType_setWhere(QualType t, const char *where) {
  Type *c = (Type *)QualType_canonBase(t);
  assert(
      (c->kind == TY_STRUCT || c->kind == TY_UNION || c->kind == TY_ENUM) && !c->u.tag.tag &&
      "an anonymous tag");
  c->u.tag.where = where;
}

QualType TypeTable_newFixedEnum(TypeTable *tt, const UniqString *tag, QualType underlying) {
  const Type *c = QualType_canonBase(underlying);
  if (c->kind == TY_ENUM) {
    assert(c->u.tag.complete && "a complete enumeration type");
    c = c->u.tag.compatible;
  }
  assert(c->kind >= TY_BOOL && c->kind <= TY_UINT128 && "an integer type");
  Type *t = newTagType(tt, TY_ENUM, tag);
  t->u.tag.fixed = QualType_unqualified(underlying);
  t->u.tag.compatible = c;
  t->size = c->size;
  t->align = c->align;
  t->u.tag.complete = true;
  return (QualType){t, 0};
}

// ---------------------------------------------------------------------------------------------
// Queries

TypeKind QualType_typeKind(QualType t) {
  return t.type->kind;
}

TypeKind QualType_kind(QualType t) {
  return QualType_canonBase(t)->kind;
}

unsigned QualType_quals(QualType t) {
  if (QualType_canonBase(t)->kind == TY_ARRAY)
    return 0;
  return t.type->canon.quals | t.quals;
}

bool QualType_isVariablyModified(QualType t) {
  return QualType_canonBase(t)->variablyModified;
}

void QualType_setBoundsChecked(QualType t) {
  ((Type *)QualType_canonBase(t))->boundsChecked = true;
}

bool QualType_boundsChecked(QualType t) {
  return QualType_canonBase(t)->boundsChecked;
}

bool QualType_isRecord(QualType t) {
  TypeKind k = QualType_kind(t);
  return k == TY_STRUCT || k == TY_UNION;
}

bool QualType_isVariableArray(QualType t) {
  return QualType_canonBase(t)->variableArray;
}

bool QualType_isSizeNotComputed(QualType t) {
  const Type *c = QualType_canonBase(t);
  return c->variableArray && !c->surelyVariable;
}

bool QualType_areBoundsNotComputed(QualType t) {
  const Type *c = QualType_canonBase(t);
  return c->variablyModified && !c->surelyModified;
}

bool QualType_hasError(QualType t) {
  return t.type->error >= TYPE_ERROR_WRITTEN;
}

TypeError QualType_error(QualType t) {
  return t.type->error;
}

unsigned QualType_elementQuals(QualType t) {
  while (QualType_kind(t) == TY_ARRAY)
    t = ArrayType_element(t);
  return QualType_quals(t);
}

bool QualType_hasElementQual(QualType t, unsigned qual) {
  return (QualType_elementQuals(t) & qual) != 0;
}

unsigned QualType_alignedAttr(QualType t) {
  const Type *c = t.type->canon.type;
  return c->kind == TY_ALIGNED ? c->u.aligned.align : 0;
}

bool TypeTable_isSignedInteger(const TypeTable *tt, QualType t) {
  const Type *c = QualType_canonBase(t);
  if (c->kind == TY_ENUM) {
    assert(c->u.tag.complete && "a complete enumeration type");
    c = c->u.tag.compatible;
  }
  switch (c->kind) {
  case TY_CHAR:
    return tt->target_->charSigned;
  case TY_SCHAR:
  case TY_SHORT:
  case TY_INT:
  case TY_LONG:
  case TY_LLONG:
  case TY_INT128:
    return true;
  case TY_BOOL:
  case TY_UCHAR:
  case TY_USHORT:
  case TY_UINT:
  case TY_ULONG:
  case TY_ULLONG:
  case TY_UINT128:
  // Not an integer type: the type of its value may be one.
  case TY_ATOMIC:
    return false;
  default:
    assert(false && "not an integer type");
    return false;
  }
}

QualType PointerType_pointeeAsWritten(QualType t) {
  QualType bare = QualType_desugarTop(t);
  if (bare.type->kind != TY_POINTER)
    return PointerType_pointee(t);
  return bare.type->u.pointer.pointee;
}

QualType PointerType_pointee(QualType t) {
  const Type *p = QualType_canonBase(t);
  assert(p->kind == TY_POINTER && "not a pointer type");
  return p->u.pointer.pointee;
}

QualType BlockPointerType_pointee(QualType t) {
  const Type *p = QualType_canonBase(t);
  assert(p->kind == TY_BLOCK_POINTER && "not a block pointer type");
  return p->u.pointer.pointee;
}

QualType BlockPointerType_pointeeAsWritten(QualType t) {
  QualType bare = QualType_desugarTop(t);
  if (bare.type->kind != TY_BLOCK_POINTER)
    return BlockPointerType_pointee(t);
  return bare.type->u.pointer.pointee;
}

/// \param t A type.
/// \return the canonical array type of \p t, looking through a TY_ALIGNED type.
static const Type *canonArray(QualType t) {
  const Type *a = QualType_canonBase(t);
  assert(a->kind == TY_ARRAY && "not an array type");
  return a;
}

QualType ArrayType_element(QualType t) {
  return QualType_withQuals(canonArray(t)->u.array.elem, t.type->canon.quals | t.quals);
}

QualType ArrayType_elementAsWritten(QualType t) {
  QualType bare = QualType_desugarTop(t);
  if (bare.type->kind != TY_ARRAY)
    return ArrayType_element(t);
  return QualType_withQuals(bare.type->u.array.elem, bare.quals);
}

QualType ComplexType_element(QualType t) {
  const Type *c = QualType_canonBase(t);
  assert(c->kind == TY_COMPLEX && "not a complex type");
  return (QualType){c->u.complex.elem, 0};
}

ArrayBound ArrayType_bound(QualType t) {
  return canonArray(t)->u.array.bound;
}

uint64_t ArrayType_size(QualType t) {
  return canonArray(t)->u.array.size;
}

const void *ArrayType_sizeExpr(QualType t) {
  return canonArray(t)->u.array.sizeExpr;
}

/// \param t A type.
/// \return the canonical function type of \p t.
static const Type *canonFunction(QualType t) {
  const Type *f = QualType_canonBase(t);
  assert(f->kind == TY_FUNCTION && "not a function type");
  return f;
}

QualType FunctionType_return(QualType t) {
  return canonFunction(t)->u.function.ret;
}

QualType FunctionType_returnAsWritten(QualType t) {
  QualType bare = QualType_desugarTop(t);
  if (bare.type->kind != TY_FUNCTION)
    return FunctionType_return(t);
  return bare.type->u.function.ret;
}

size_t FunctionType_paramCount(QualType t) {
  return canonFunction(t)->u.function.count;
}

QualType FunctionType_param(QualType t, size_t i) {
  const Type *f = canonFunction(t);
  assert(i < f->u.function.count && "no such parameter");
  return f->u.function.params[i];
}

QualType FunctionType_paramAsWritten(QualType t, size_t i) {
  QualType bare = QualType_desugarTop(t);
  if (bare.type->kind != TY_FUNCTION)
    return FunctionType_param(t, i);
  assert(i < bare.type->u.function.count && "no such parameter");
  return bare.type->u.function.params[i];
}

bool FunctionType_isVariadic(QualType t) {
  return canonFunction(t)->u.function.variadic;
}

bool FunctionType_isPrototyped(QualType t) {
  return canonFunction(t)->u.function.prototyped;
}

const UniqString *TagType_tag(QualType t) {
  const Type *c = QualType_canonBase(t);
  assert(
      (c->kind == TY_STRUCT || c->kind == TY_UNION || c->kind == TY_ENUM) &&
      "not a structure, union or enumeration type");
  return c->u.tag.tag;
}

/// \param t A type.
/// \return the canonical structure, union or enumeration type of \p t, writable.
static Type *tagType(QualType t) {
  const Type *c = QualType_canonBase(t);
  assert(
      (c->kind == TY_STRUCT || c->kind == TY_UNION || c->kind == TY_ENUM) &&
      "not a structure, union or enumeration type");
  // Records and enumerations are made by newTagType(), writable, and changed after they are
  // made (completed, given their declaration).
  return (Type *)c;
}

struct Decl *TagType_decl(QualType t) {
  return tagType(t)->u.tag.decl;
}

void TagType_setDecl(QualType t, struct Decl *decl) {
  tagType(t)->u.tag.decl = decl;
}

QualType TypedefType_underlying(QualType t) {
  assert(t.type->kind == TY_TYPEDEF && "not a typedef");
  return t.type->u.typedef_.underlying;
}

bool QualType_warnsIfUnused(QualType t) {
  while (t.type->kind == TY_TYPEOF)
    t = t.type->u.typeof_.underlying;
  return t.type->kind == TY_TYPEDEF && t.type->u.typedef_.warnsIfUnused;
}

struct Expr *Type_typeofOperand(const struct Type *t) {
  return t->kind == TY_TYPEOF ? t->u.typeof_.operand : NULL;
}

QualType TypeofType_underlying(QualType t) {
  assert(t.type->kind == TY_TYPEOF && "not a typeof");
  return t.type->u.typeof_.underlying;
}

bool QualType_isNamed(QualType t) {
  while (t.type->kind == TY_TYPEOF && t.type->u.typeof_.isErrorMark)
    t = t.type->u.typeof_.underlying;
  return t.type->kind == TY_TYPEDEF || t.type->kind == TY_TYPEOF;
}
