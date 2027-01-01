/// \file TypeCompat.c
/// Compatible types and composite types (C11 6.2.7), what an argument is converted to, and what the
/// assignment conversion makes of a block pointer.

#include "Type.h"

#include "GrowableBuffer.h"
#include "TypeInternal.h"
#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>

/// The number of parameters a composite function type builds in a local array before it needs
/// the heap.
#define LOCAL_PARAMS 8

/// \param t A type.
/// \return the canonical form of \p t with a TY_ALIGNED type looked through; the qualifiers
///   kept (on the element of an array).
static QualType canonicalBase(QualType t) {
  QualType c = QualType_canonical(t);
  if (c.type->kind == TY_ALIGNED)
    c.type = c.type->u.aligned.underlying;
  return c;
}

/// QualType_compatible(), or QualType_compatibleButQualifiers().
///
/// \param a A type.
/// \param b A type.
/// \param loose Whether qualifiers are ignored, but those of the elements of arrays.
/// \return whether they are compatible.
static bool compatible(QualType a, QualType b, bool loose);

/// \param t A canonical type, unqualified.
/// \return the compatible integer type of \p t if it is a complete enumeration, else NULL.
static const Type *enumIntegerType(const Type *t) {
  return t->kind == TY_ENUM ? t->u.tag.compatible : NULL;
}

/// \param param The type of a parameter of a prototype.
/// \return whether the default argument promotions leave \p param unchanged, as a prototype
///   compatible with a function without one needs (C11 6.7.6.3p15). An enumeration is judged
///   by its compatible integer type; an incomplete one is not left unchanged (Clang). An atomic
///   type is judged by the type it wraps, that of the argument's value (GCC; Clang 18 leaves
///   every atomic type unchanged).
static bool survivesPromotions(QualType param) {
  const Type *base = canonicalBase(param).type;
  if (base->kind == TY_ATOMIC)
    base = canonicalBase(base->u.atomic.value).type;
  if (base->kind == TY_ENUM) {
    base = enumIntegerType(base);
    if (!base)
      return false;
  }
  switch (base->kind) {
  case TY_BOOL:
  case TY_CHAR:
  case TY_SCHAR:
  case TY_UCHAR:
  case TY_SHORT:
  case TY_USHORT:
  case TY_FLOAT:
    return false;
  default:
    return true;
  }
}

/// \param u The type of a parameter.
/// \param t The type of the parameter of another function type at the same place.
/// \param member Receives, when the function returns true, the type of the member, unqualified
///   (may be NULL).
/// \return whether \p u is a transparent union one of whose members has a type compatible with
///   \p t, qualifiers aside (the GNU rule Clang's mergeTransparentUnionType() applies); the first
///   such member.
static bool transparentMember(QualType u, QualType t, QualType *member) {
  if (!RecordType_isTransparentUnion(u))
    return false;
  QualType target = QualType_unqualified(t);
  size_t count = RecordType_memberCount(u);
  for (size_t i = 0; i < count; ++i) {
    QualType m = QualType_unqualified(RecordType_member(u, i)->type);
    if (QualType_compatible(m, target)) {
      if (member)
        *member = m;
      return true;
    }
  }
  return false;
}

/// \param a The type of a parameter.
/// \param b The type of the parameter of another function type at the same place.
/// \param loose See compatible().
/// \return whether they are compatible as parameters: compatible types, or a transparent union
///   and the type of one of its members (see transparentMember()).
static bool compatibleParams(QualType a, QualType b, bool loose) {
  return compatible(a, b, loose) || transparentMember(a, b, NULL) || transparentMember(b, a, NULL);
}

/// \param a A canonical array type.
/// \param b A canonical array type.
/// \return whether the bounds let them be compatible (C11 6.7.6.2p6): not two constant bounds that
///   differ. Also not where the elements are of variable length, as in `int[2][n]` and
///   `int[3][n]`, of which Clang says nothing: they break the same rule. Of bounds with an error
///   only two let them, as in Clang, whatever their expressions.
static bool compatibleBounds(const Type *a, const Type *b) {
  if ((a->u.array.bound == ARRAY_BOUND_ERROR) != (b->u.array.bound == ARRAY_BOUND_ERROR))
    return false;
  return a->u.array.bound != ARRAY_BOUND_CONSTANT || b->u.array.bound != ARRAY_BOUND_CONSTANT ||
      a->u.array.size == b->u.array.size;
}

/// \param a A canonical array type.
/// \param b A canonical array type.
/// \param loose See compatible().
/// \return whether they are compatible.
static bool compatibleArrays(const Type *a, const Type *b, bool loose) {
  QualType x = a->u.array.elem;
  QualType y = b->u.array.elem;
  return (!loose || canonicalBase(x).quals == canonicalBase(y).quals) && compatible(x, y, loose) &&
      compatibleBounds(a, b);
}

/// \param proto A canonical function type with a prototype.
/// \return whether it is compatible with a function type without one of a compatible return
///   type.
static bool prototypeMatchesNone(const Type *proto) {
  if (proto->u.function.variadic)
    return false;
  for (size_t i = 0; i < proto->u.function.count; ++i) {
    if (!survivesPromotions(proto->u.function.params[i]))
      return false;
  }
  return true;
}

/// \param a A canonical function type.
/// \param b A canonical function type.
/// \param loose See compatible().
/// \return whether they are compatible.
static bool compatibleFunctions(const Type *a, const Type *b, bool loose) {
  if (!compatible(a->u.function.ret, b->u.function.ret, loose))
    return false;
  if (!a->u.function.prototyped || !b->u.function.prototyped) {
    if (a->u.function.prototyped)
      return prototypeMatchesNone(a);
    if (b->u.function.prototyped)
      return prototypeMatchesNone(b);
    return true;
  }
  if (a->u.function.count != b->u.function.count ||
      a->u.function.variadic != b->u.function.variadic)
    return false;
  for (size_t i = 0; i < a->u.function.count; ++i) {
    if (!compatibleParams(a->u.function.params[i], b->u.function.params[i], loose))
      return false;
  }
  return true;
}

static bool compatible(QualType a, QualType b, bool loose) {
  QualType ca = canonicalBase(a);
  QualType cb = canonicalBase(b);
  if (!loose && ca.quals != cb.quals)
    return false;
  if (ca.type == cb.type)
    return true;
  if (ca.type->kind != cb.type->kind) {
    // An enumeration and its compatible integer type (C11 6.7.2.2p4).
    return enumIntegerType(ca.type) == cb.type || enumIntegerType(cb.type) == ca.type;
  }
  switch (ca.type->kind) {
  case TY_POINTER:
  case TY_BLOCK_POINTER:
    return compatible(ca.type->u.pointer.pointee, cb.type->u.pointer.pointee, loose);
  case TY_ARRAY:
    return compatibleArrays(ca.type, cb.type, loose);
  case TY_FUNCTION:
    return compatibleFunctions(ca.type, cb.type, loose);
  case TY_ATOMIC:
    return compatible(ca.type->u.atomic.value, cb.type->u.atomic.value, loose);
  default:
    // The built-in and complex types are unique, records and enumerations unique by identity.
    return false;
  }
}

bool QualType_compatible(QualType a, QualType b) {
  return compatible(a, b, false);
}

bool QualType_compatibleButQualifiers(QualType a, QualType b) {
  return compatible(a, b, true);
}

bool QualType_compatibleUnqualified(QualType a, QualType b) {
  while (QualType_kind(a) == TY_ARRAY && QualType_kind(b) == TY_ARRAY) {
    if (!compatibleBounds(QualType_canonBase(a), QualType_canonBase(b)))
      return false;
    a = ArrayType_element(a);
    b = ArrayType_element(b);
  }
  return QualType_compatible(QualType_unqualified(a), QualType_unqualified(b));
}

/// \param h A hash.
/// \param v A value.
/// \return \p h with \p v mixed in (FNV-1a over the bytes of \p v).
static uint64_t mixHash(uint64_t h, uint64_t v) {
  for (unsigned i = 0; i < 8; ++i) {
    h ^= (v >> (8 * i)) & 0xff;
    h *= UINT64_C(0x100000001b3);
  }
  return h;
}

/// A type still to hash (see QualType_compatibilityHashes()).
typedef struct {
  QualType type;
  /// Whether it is (in) a parameter: then only the full hash takes it.
  bool param;
} HashItem;

bool QualType_compatibilityHashes(QualType t, uint64_t *full, uint64_t *reduced) {
  uint64_t f = UINT64_C(0xcbf29ce484222325), r = f;
  bool wildcard = false;
  // The parameters make a tree of types: walk it off the machine stack.
  size_t count = 0, capacity = 8;
  HashItem *pending = xmalloc(capacity * sizeof(HashItem));
  pending[count++] = (HashItem){t, false};
  while (count) {
    HashItem item = pending[--count];
    QualType c = canonicalBase(item.type);
    const Type *base = c.type;
    if (enumIntegerType(base))
      base = enumIntegerType(base);
    uint64_t token = c.quals;
    QualType next = {NULL, 0};
    switch (base->kind) {
    case TY_POINTER:
    case TY_BLOCK_POINTER:
      token = token * 64 + (uint64_t)base->kind;
      next = base->u.pointer.pointee;
      break;
    case TY_ATOMIC:
      token = token * 64 + (uint64_t)base->kind;
      next = base->u.atomic.value;
      break;
    case TY_ARRAY:
      token = token * 64 + (uint64_t)base->kind;
      if (base->u.array.bound == ARRAY_BOUND_CONSTANT)
        f = mixHash(f, base->u.array.size);
      else if (base->u.array.bound == ARRAY_BOUND_ERROR)
        f = mixHash(f, UINT64_MAX); // the bounds with an error, compatible with one another alone
      else
        wildcard = true;
      next = base->u.array.elem;
      break;
    case TY_FUNCTION: {
      token = token * 64 + (uint64_t)base->kind;
      next = base->u.function.ret;
      if (!base->u.function.prototyped) {
        wildcard = true;
        break;
      }
      f = mixHash(f, base->u.function.count * 2 + base->u.function.variadic);
      size_t n = base->u.function.count;
      if (count + n + 1 > capacity) {
        while (count + n + 1 > capacity)
          capacity *= 2;
        pending = xrealloc(pending, capacity * sizeof(HashItem));
      }
      // Popped after the return type, the first parameter first.
      for (size_t i = n; i-- > 0;) {
        QualType param = base->u.function.params[i];
        // A transparent union parameter is compatible with the types of its members.
        if (RecordType_isTransparentUnion(param))
          wildcard = true;
        pending[count++] = (HashItem){param, true};
      }
      break;
    }
    default:
      // The other types are compatible only with themselves.
      token = (uint64_t)(uintptr_t)base * 8 + c.quals;
      break;
    }
    f = mixHash(f, token);
    if (!item.param)
      r = mixHash(r, token);
    if (next.type) {
      if (count == capacity) {
        capacity *= 2;
        pending = xrealloc(pending, capacity * sizeof(HashItem));
      }
      pending[count++] = (HashItem){next, item.param};
    }
  }
  free(pending);
  *full = f;
  *reduced = r;
  return wildcard;
}

bool QualType_isSame(QualType a, QualType b) {
  QualType ca = canonicalBase(a);
  QualType cb = canonicalBase(b);
  if (ca.quals != cb.quals)
    return false;
  if (ca.type == cb.type)
    return true;
  if (ca.type->kind != cb.type->kind)
    return false;
  const Type *ta = ca.type;
  const Type *tb = cb.type;
  switch (ta->kind) {
  case TY_POINTER:
  case TY_BLOCK_POINTER:
    return QualType_isSame(ta->u.pointer.pointee, tb->u.pointer.pointee);
  case TY_ATOMIC:
    return QualType_isSame(ta->u.atomic.value, tb->u.atomic.value);
  case TY_ARRAY:
    return ta->u.array.bound == tb->u.array.bound && ta->u.array.size == tb->u.array.size &&
        ta->u.array.boundOrigin == tb->u.array.boundOrigin &&
        QualType_isSame(ta->u.array.elem, tb->u.array.elem);
  case TY_FUNCTION:
    if (ta->u.function.prototyped != tb->u.function.prototyped ||
        ta->u.function.variadic != tb->u.function.variadic ||
        ta->u.function.noReturn != tb->u.function.noReturn ||
        ta->u.function.count != tb->u.function.count ||
        !QualType_isSame(ta->u.function.ret, tb->u.function.ret))
      return false;
    for (size_t i = 0; i < ta->u.function.count; ++i) {
      if (!QualType_isSame(ta->u.function.params[i], tb->u.function.params[i]))
        return false;
    }
    return true;
  default:
    return false;
  }
}

/// \param t A type without its sugar at the top (see QualType_desugarTop()).
/// \return the type of \p t with a TY_ALIGNED type looked through.
static const Type *bareType(QualType t) {
  return t.type->kind == TY_ALIGNED ? t.type->u.aligned.underlying : t.type;
}

/// The most types commonType() looks at the parts of in one call: function types whose parameters
/// are pointers to function types would else take exponential time, and its recursion is as deep as
/// the types nest. The parts past it are as the first type has them, the same types.
#define COMMON_TYPE_LIMIT 1000

/// TypeTable_commonType(), with what is left of its limit.
///
/// \param tt The table.
/// \param a A type.
/// \param b The same type.
/// \param left How many types may still be made anew, of COMMON_TYPE_LIMIT.
/// \return the type, with the qualifiers of the two.
static QualType commonType(TypeTable *tt, QualType a, QualType b, unsigned *left);

/// commonType() for two types that share no sugar at the top: the type made anew of the common
/// types of their parts.
///
/// \param tt The table.
/// \param a A type.
/// \param b The same type.
/// \param left As for commonType().
/// \return the type, without qualifiers of its own.
static QualType commonOfParts(TypeTable *tt, QualType a, QualType b, unsigned *left) {
  const Type *bare = bareType(QualType_desugarTop(a));
  if (bare == bareType(QualType_desugarTop(b)))
    return (QualType){bare, 0};
  switch (bare->kind) {
  case TY_POINTER:
    return TypeTable_pointer(
        tt, commonType(tt, PointerType_pointeeAsWritten(a), PointerType_pointeeAsWritten(b), left));
  case TY_BLOCK_POINTER:
    return TypeTable_blockPointer(
        tt,
        commonType(
            tt, BlockPointerType_pointeeAsWritten(a), BlockPointerType_pointeeAsWritten(b), left));
  case TY_ATOMIC:
    return TypeTable_atomic(
        tt, commonType(tt, AtomicType_valueAsWritten(a), AtomicType_valueAsWritten(b), left));
  case TY_ARRAY: {
    QualType elem =
        commonType(tt, ArrayType_elementAsWritten(a), ArrayType_elementAsWritten(b), left);
    return (QualType){TypeTable_arrayForm(tt, bare, elem), 0};
  }
  case TY_FUNCTION: {
    size_t count = bare->u.function.count;
    QualType local[LOCAL_PARAMS];
    QualType *params = count <= LOCAL_PARAMS ? local : xmalloc(count * sizeof(QualType));
    // Without the qualifiers of the parameters themselves, which are no part of the function type.
    for (size_t i = 0; i < count; ++i)
      params[i] = commonType(
          tt,
          QualType_unqualified(FunctionType_paramAsWritten(a, i)),
          QualType_unqualified(FunctionType_paramAsWritten(b, i)),
          left);
    QualType ret =
        commonType(tt, FunctionType_returnAsWritten(a), FunctionType_returnAsWritten(b), left);
    QualType result = TypeTable_function(
        tt, ret, params, count, bare->u.function.variadic, bare->u.function.prototyped);
    if (params != local)
      free(params);
    return TypeTable_withNoReturn(tt, result, bare->u.function.noReturn);
  }
  default:
    assert(false && "the other types are unique");
    return (QualType){bare, 0};
  }
}

/// \param t A type.
/// \return the number of names (see Type_isNamingSugar()) from \p t to the type they stand for.
static size_t nameCount(const Type *t) {
  size_t n = 0;
  for (; Type_isNamingSugar(t); t = Type_namedType(t).type)
    ++n;
  return n;
}

/// \param a A type.
/// \param b The same type.
/// \return the first type that the typedef names of both lead to, NULL if there is none. Linear in
///   their number: once they meet, they stay together.
static const Type *commonName(const Type *a, const Type *b) {
  size_t na = nameCount(a), nb = nameCount(b);
  for (; na > nb; --na)
    a = Type_namedType(a).type;
  for (; nb > na; --nb)
    b = Type_namedType(b).type;
  for (; a != b; a = Type_namedType(a).type, b = Type_namedType(b).type) {
    if (na-- == 0)
      return NULL;
  }
  return a;
}

static QualType commonType(TypeTable *tt, QualType a, QualType b, unsigned *left) {
  if (QualType_equals(a, b))
    return a;
  QualType common = {commonName(a.type, b.type), 0};
  if (!common.type) {
    if (*left == 0)
      return a;
    --*left;
    common = commonOfParts(tt, a, b, left);
  }
  // Its own qualifiers are not written again.
  return QualType_withQuals(common, QualType_elementQuals(a) & ~QualType_elementQuals(common));
}

QualType TypeTable_commonType(TypeTable *tt, QualType a, QualType b) {
  assert(QualType_isSame(a, b) && "not the same type");
  unsigned left = COMMON_TYPE_LIMIT;
  return commonType(tt, a, b, &left);
}

/// A composite type, and which of the two types it was made from it is, alignment aside (see
/// QualType_isSame()). Known of the parts of two types, this tells the same of
/// the types without comparing the parts again.
typedef struct Composite {
  /// The composite type.
  QualType type;
  /// Whether it is the first type.
  bool isA;
  /// Whether it is the second type, the one preferred.
  bool isB;
} Composite;

/// \param tt The table.
/// \param a A type.
/// \param b The type preferred, compatible with \p a.
/// \return their composite type (see TypeTable_composite()): \p b if it is the same as \p b, else
///   \p a if it is the same as \p a.
static Composite composite(TypeTable *tt, QualType a, QualType b);

/// \param bound The bound of an array.
/// \return how strongly the bound decides the bound of a composite array type (C11 6.2.7p3):
///   a constant bound most, also over an array of variable length, where Clang does not follow C11
///   (see TypeTable_composite()); then a variable one or `[*]` alike (Clang 18 makes both a
///   variable array type and keeps the preferred side of two), then an unknown one. A bound with
///   an error only ever meets another one: the preferred side.
static unsigned boundRank(ArrayBound bound) {
  switch (bound) {
  case ARRAY_BOUND_CONSTANT:
    return 2;
  case ARRAY_BOUND_VARIABLE:
  case ARRAY_BOUND_NOT_COMPUTED:
  case ARRAY_BOUND_STAR:
  case ARRAY_BOUND_ERROR:
    return 1;
  case ARRAY_BOUND_UNKNOWN:
  default:
    return 0;
  }
}

/// \param tt The table.
/// \param a The canonical type of \p wholeA, its TY_ALIGNED type looked through.
/// \param b The canonical type of \p wholeB, its TY_ALIGNED type looked through.
/// \param wholeA An array type.
/// \param wholeB The array type preferred.
/// \return their composite type: the side with the bound the composite takes, whole, if its
///   element already is the composite element (\p wholeB first); else a new array of the
///   composite element with that bound.
static Composite
compositeArray(TypeTable *tt, const Type *a, const Type *b, QualType wholeA, QualType wholeB) {
  Composite elem =
      composite(tt, ArrayType_elementAsWritten(wholeA), ArrayType_elementAsWritten(wholeB));
  unsigned rankA = boundRank(a->u.array.bound);
  unsigned rankB = boundRank(b->u.array.bound);
  bool sameBound = a->u.array.bound == b->u.array.bound && a->u.array.size == b->u.array.size &&
      a->u.array.boundOrigin == b->u.array.boundOrigin;
  if (rankB >= rankA && elem.isB)
    return (Composite){wholeB, sameBound && elem.isA, true};
  if (rankA >= rankB && elem.isA)
    return (Composite){wholeA, true, false};
  const Type *pick = rankB >= rankA ? b : a;
  return (Composite){{TypeTable_arrayForm(tt, pick, elem.type), 0}, false, false};
}

/// \param tt The table.
/// \param a The type of a parameter.
/// \param b The type of the parameter preferred, compatible with \p a as a parameter (see
///   compatibleParams()).
/// \return their composite type: for a transparent union and another type, the composite of that
///   type and the union's member compatible with it, as in Clang.
static Composite compositeParam(TypeTable *tt, QualType a, QualType b) {
  if (QualType_compatible(a, b))
    return composite(tt, a, b);
  // The composite is never the union.
  QualType member;
  if (transparentMember(a, b, &member)) {
    Composite c = composite(tt, member, QualType_unqualified(b));
    c.isA = false;
    return c;
  }
  bool found = transparentMember(b, a, &member);
  assert(found && "the parameters are not compatible");
  (void)found;
  Composite c = composite(tt, QualType_unqualified(a), member);
  c.isB = false;
  return c;
}

/// \param tt The table.
/// \param a The canonical type of \p wholeA, its TY_ALIGNED type looked through.
/// \param b The canonical type of \p wholeB, its TY_ALIGNED type looked through.
/// \param wholeA A function type.
/// \param wholeB The function type preferred.
/// \param noReturn Whether the composite type has the attribute `noreturn`.
/// \return their composite type: \p wholeB if each of its parts already is the composite part,
///   else \p wholeA if each of its parts is, else a new function type of the composite parts (a
///   prototype if either has one).
static Composite compositeFunction(
    TypeTable *tt,
    const Type *a,
    const Type *b,
    QualType wholeA,
    QualType wholeB,
    bool noReturn) {
  Composite ret =
      composite(tt, FunctionType_returnAsWritten(wholeA), FunctionType_returnAsWritten(wholeB));
  unsigned quals = canonicalBase(wholeB).quals;
  bool allA = ret.isA && a->u.function.noReturn == noReturn;
  bool allB = ret.isB && b->u.function.noReturn == noReturn;
  if (!a->u.function.prototyped || !b->u.function.prototyped) {
    // The prototype, if either has one, with its own parameter types: the side without one
    // is not the composite.
    allA = allA && !b->u.function.prototyped;
    allB = allB && !a->u.function.prototyped;
    if (allB)
      return (Composite){wholeB, allA, true};
    if (allA)
      return (Composite){wholeA, true, false};
    // Neither side is the composite: a new type, whose parameters are those of the prototype.
    if (b->u.function.prototyped) {
      a = b;
      wholeA = wholeB;
    } else {
      b = a;
      wholeB = wholeA;
    }
  }
  size_t count = b->u.function.count;
  QualType local[LOCAL_PARAMS];
  QualType *params = count <= LOCAL_PARAMS ? local : xmalloc(count * sizeof(QualType));
  for (size_t i = 0; i < count; ++i) {
    // Without the qualifiers of the parameters themselves, which are no part of the function type.
    Composite param = compositeParam(
        tt,
        QualType_unqualified(FunctionType_paramAsWritten(wholeA, i)),
        QualType_unqualified(FunctionType_paramAsWritten(wholeB, i)));
    params[i] = param.type;
    allA = allA && param.isA;
    allB = allB && param.isB;
  }
  QualType result;
  if (allB) {
    result = wholeB;
  } else if (allA) {
    result = wholeA;
  } else {
    result = TypeTable_function(
        tt, ret.type, params, count, b->u.function.variadic, b->u.function.prototyped);
    result = QualType_withQuals(TypeTable_withNoReturn(tt, result, noReturn), quals);
  }
  if (params != local)
    free(params);
  return (Composite){result, allA, allB};
}

static Composite composite(TypeTable *tt, QualType a, QualType b) {
  QualType ca = canonicalBase(a);
  QualType cb = canonicalBase(b);
  if (ca.type == cb.type)
    return (Composite){b, true, true};
  if (ca.type->kind != cb.type->kind) {
    // An enumeration and its compatible integer type: the integer type, as Clang gives it.
    assert(
        (enumIntegerType(ca.type) == cb.type || enumIntegerType(cb.type) == ca.type) &&
        "the types are not compatible");
    return ca.type->kind == TY_ENUM ? (Composite){b, false, true} : (Composite){a, true, false};
  }
  Composite part;
  switch (ca.type->kind) {
  case TY_POINTER:
    part = composite(tt, PointerType_pointeeAsWritten(a), PointerType_pointeeAsWritten(b));
    break;
  case TY_BLOCK_POINTER:
    part =
        composite(tt, BlockPointerType_pointeeAsWritten(a), BlockPointerType_pointeeAsWritten(b));
    break;
  case TY_ATOMIC:
    part = composite(tt, AtomicType_valueAsWritten(a), AtomicType_valueAsWritten(b));
    break;
  case TY_ARRAY:
    return compositeArray(tt, ca.type, cb.type, a, b);
  case TY_FUNCTION:
    return compositeFunction(
        tt, ca.type, cb.type, a, b, ca.type->u.function.noReturn || cb.type->u.function.noReturn);
  default:
    assert(false && "the types are not compatible");
    return (Composite){b, false, true};
  }
  if (part.isB)
    return (Composite){b, part.isA, true};
  if (part.isA)
    return (Composite){a, true, false};
  QualType whole = ca.type->kind == TY_POINTER ? TypeTable_pointer(tt, part.type)
      : ca.type->kind == TY_ATOMIC             ? TypeTable_atomic(tt, part.type)
                                               : TypeTable_blockPointer(tt, part.type);
  return (Composite){QualType_withQuals(whole, cb.quals), false, false};
}

QualType TypeTable_composite(TypeTable *tt, QualType a, QualType b) {
  assert(QualType_compatible(a, b) && "the types are not compatible");
  return composite(tt, a, b).type;
}

QualType TypeTable_conditionalComposite(TypeTable *tt, QualType a, QualType b) {
  assert(QualType_compatible(a, b) && "the types are not compatible");
  const Type *ca = canonicalBase(a).type, *cb = canonicalBase(b).type;
  if (ca->kind != TY_FUNCTION || ca->u.function.noReturn == cb->u.function.noReturn)
    return composite(tt, a, b).type;
  return compositeFunction(tt, ca, cb, a, b, false).type;
}

/// TypeTable_passedParam() of a type that is variably modified and was not asked for before.
///
/// \param tt The table.
/// \param t The type.
/// \return the type to which an argument is converted.
static QualType makePassedParam(TypeTable *tt, QualType t) {
  // The types with an array of variable length in them, outermost first, then what is under them,
  // which stays.
  GrowableBuffer layers;
  GrowableBuffer_init(&layers, 8 * sizeof(QualType));
  while (QualType_isVariablyModified(t)) {
    QualType under;
    TypeKind k = QualType_kind(t);
    if (k == TY_POINTER)
      under = PointerType_pointeeAsWritten(t);
    else if (k == TY_ARRAY)
      under = ArrayType_elementAsWritten(t);
    else if (k == TY_ATOMIC)
      under = AtomicType_valueAsWritten(t);
    else
      break;
    GrowableBuffer_append(&layers, &t, sizeof(t));
    t = under;
  }
  const QualType *l = (const QualType *)layers.data;
  for (size_t i = layers.used / sizeof(QualType); i-- > 0;) {
    TypeKind k = QualType_kind(l[i]);
    if (k == TY_ARRAY) {
      ArrayBound bound = ArrayType_bound(l[i]);
      if (bound == ARRAY_BOUND_VARIABLE || bound == ARRAY_BOUND_NOT_COMPUTED)
        bound = ARRAY_BOUND_STAR;
      t = TypeTable_array(tt, t, bound, ArrayType_size(l[i]), NULL);
    } else {
      t = k == TY_POINTER ? TypeTable_pointer(tt, t) : TypeTable_atomic(tt, t);
      t = QualType_withQuals(t, QualType_quals(l[i]));
    }
  }
  GrowableBuffer_done(&layers);
  return t;
}

QualType TypeTable_passedParam(TypeTable *tt, QualType t) {
  if (!QualType_isVariablyModified(t))
    return t;
  // Asked for each argument of each call.
  if (!t.type->passed.type)
    ((Type *)t.type)->passed = makePassedParam(tt, (QualType){t.type, 0});
  return QualType_withQuals(t.type->passed, t.quals);
}

/// \param t A type.
/// \return whether it is a pointer to `void`, of any qualifiers.
static bool isVoidPointer(QualType t) {
  return QualType_kind(t) == TY_POINTER && QualType_kind(PointerType_pointee(t)) == TY_VOID;
}

BlockAssignment QualType_blockAssignment(QualType to, QualType from, bool nullPointerConstant) {
  bool toBlock = QualType_kind(to) == TY_BLOCK_POINTER;
  bool fromBlock = QualType_kind(from) == TY_BLOCK_POINTER;
  if (!toBlock && !fromBlock)
    return BLOCK_ASSIGN_NONE;
  if (toBlock && fromBlock) {
    return QualType_compatible(BlockPointerType_pointee(to), BlockPointerType_pointee(from))
        ? BLOCK_ASSIGN_COMPATIBLE
        : BLOCK_ASSIGN_INCOMPATIBLE_BLOCK;
  }
  if (toBlock) {
    if (nullPointerConstant || isVoidPointer(from))
      return BLOCK_ASSIGN_COMPATIBLE;
    return QualType_isIntegerType(from) ? BLOCK_ASSIGN_INT_TO_BLOCK : BLOCK_ASSIGN_INCOMPATIBLE;
  }
  return isVoidPointer(to) ? BLOCK_ASSIGN_COMPATIBLE : BLOCK_ASSIGN_INCOMPATIBLE;
}
