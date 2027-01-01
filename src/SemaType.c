/// \file SemaType.c
/// Declarators to types: the derivations of a declarator, applied to the type of the declaration
/// specifiers (Clang's GetFullTypeForDeclarator()), with Clang 18's diagnostics and recovery. The
/// specifiers are SemaDeclSpec.c's.

#include "SemaExprInternal.h"
#include "SemaQual.h"
#include "SemaTag.h"

#include "StringBuffer.h"
#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>

/// Append the name of the entity of \p d for a diagnostic, as Clang's
/// getPrintableNameForEntity() does: its name, or `type name` for an abstract declarator.
///
/// \param d The declarator.
/// \param out Receives the text.
static void appendEntityName(const Declarator *d, StringBuffer *out) {
  if (d->ident)
    StringBuffer_append(out, d->ident->name->str.data);
  else
    StringBuffer_append(out, "type name");
}

/// The value of a bound, as Clang's DefaultLvalueConversion() reads it before the type of the bound
/// is looked at: an array or a function, which is an error as a bound, does not decay.
///
/// \param s The state.
/// \param size The bound as written.
/// \return the value read from it; \p size if it is none that is read.
static Expr *boundValue(Sema *s, Expr *size) {
  bool read = size->category == VALUE_LVALUE && QualType_kind(size->type) != TY_ARRAY;
  return read ? Sema_defaultConversion(s, size) : size;
}

/// Record that the bound of an array of variable length runs, unless the array may be one of
/// constant length for Clang.
///
/// \param s The state.
/// \param c The array derivation.
/// \param array Its type, an array of variable length.
/// \return \p array.
static QualType withBoundRun(Sema *s, const DeclChunk *c, QualType array) {
  if (!QualType_isSizeNotComputed(array))
    Sema_setBoundRuns(s, c->u.array.bound);
  return array;
}

/// The type of an array derivation of \p elem, as Clang's BuildArrayType() checks it.
///
/// \param s The state.
/// \param d The declarator, made invalid by an error.
/// \param c The array derivation.
/// \param elem The element type.
/// \param star Whether the bound is `[*]` (where it is allowed).
/// \return the array type, ARRAY_BOUND_ERROR if an error leaves the value of the bound unknown;
///   `int` after an error here.
static QualType arrayType(Sema *s, Declarator *d, const DeclChunk *c, QualType elem, bool star) {
  TypeTable *tt = s->types;
  if (QualType_kind(elem) == TY_FUNCTION) {
    StringBuffer sb;
    StringBuffer_init(&sb);
    StringBuffer_pushBack(&sb, '\'');
    appendEntityName(d, &sb);
    StringBuffer_append(&sb, "' declared as array of functions of type ");
    QualType_printQuoted(elem, &sb);
    SourceMgr_reportError(s->sm, c->loc, "%s", sb.data);
    StringBuffer_done(&sb);
    d->invalid = true;
    return TypeTable_builtin(tt, TY_INT);
  }
  if (!QualType_isComplete(elem)) {
    Sema_errorIncomplete(s, c->loc, elem, "array has incomplete element type %T", elem);
    d->invalid = true;
    return TypeTable_builtin(tt, TY_INT);
  }
  if (Sema_hasFlexibleArray(elem)) {
    Sema_warning(
        s,
        c->loc,
        WARN_FLEXIBLE_ARRAY_EXTENSION,
        "%T may not be used as an array element due to flexible array member",
        elem);
  }
  // Clang's checkArrayElementAlignment(): only an `aligned` typedef can make the size of an
  // element no multiple of its alignment (see QualType_elementAlignOf() for an atomic one). An
  // element that is an array passed it when it was made (its own innermost element is this one's),
  // so only a non-array element is checked.
  if (QualType_kind(elem) != TY_ARRAY && QualType_hasConstantSize(elem) &&
      !QualType_isTooLarge(elem) && QualType_sizeOf(elem) % QualType_elementAlignOf(elem) != 0) {
    Sema_error(
        s,
        c->loc,
        "size of array element of type %T (%llu bytes) isn't a multiple of its alignment "
        "(%u bytes)",
        elem,
        (unsigned long long)QualType_sizeOf(elem),
        QualType_elementAlignOf(elem));
    d->invalid = true;
    return TypeTable_builtin(tt, TY_INT);
  }
  if (star)
    return TypeTable_declaredArray(tt, elem, ARRAY_BOUND_STAR, 0, NULL);
  Expr *size = c->u.array.size;
  if (!size)
    return TypeTable_declaredArray(tt, elem, ARRAY_BOUND_UNKNOWN, 0, NULL);
  if (!Sema_checkUnevaluatedOperand(s, size)) {
    d->invalid = true;
    return TypeTable_builtin(tt, TY_INT);
  }
  // The type keeps the bound, with the conversion made here.
  BumpAlloc *saved = Sema_setArena(s, s->alloc);
  size = boundValue(s, size);
  Sema_setArena(s, saved);
  ConstValue v;
  switch (Sema_checkConstant(s, size, CONST_ARRAY_SIZE_FILE, &v)) {
  case CONST_STATUS_ICE:
    break;
  case CONST_STATUS_UNKNOWN:
    return TypeTable_declaredArray(tt, elem, ARRAY_BOUND_ERROR, 0, size);
  case CONST_STATUS_INVALID:
    d->invalid = true;
    return TypeTable_builtin(tt, TY_INT);
  default: {
    // Not an integer constant expression: a declaration that cannot have a variable length
    // array folds it (see Sema_foldVariablyModified()).
    ArrayBound bound =
        Sema_mayBeIntegerConstantExpr(s, size) ? ARRAY_BOUND_NOT_COMPUTED : ARRAY_BOUND_VARIABLE;
    return withBoundRun(s, c, TypeTable_declaredArray(tt, elem, bound, 0, size));
  }
  }
  Int128 n = ConstValue_int(&v);
  if (TypeTable_isSignedInteger(tt, v.type) && Int128_isNegative(n)) {
    if (d->ident) {
      SourceMgr_reportError(
          s->sm,
          size->range.start,
          "'%s' declared as an array with a negative size",
          d->ident->name->str.data);
    } else {
      SourceMgr_reportError(s->sm, size->range.start, "array size is negative");
    }
    d->invalid = true;
    return TypeTable_builtin(tt, TY_INT);
  }
  if (Int128_isZero(n)) {
    SourceMgr_reportWarning(
        s->sm, size->range.start, WARN_ZERO_LENGTH_ARRAY, "zero size arrays are an extension");
  }
  uint64_t bound = n.hi ? UINT64_MAX : n.lo;
  // An array of arrays of variable length is one itself (C11 6.7.6.2p4). Clang does not check the
  // value of its bound, but C11 6.7.6.2p1 is about each constant bound. No bound is less than 1, so
  // that the array has as many elements at least.
  bool variable = QualType_isVariableArray(elem);
  QualType least = elem;
  while (variable && QualType_kind(least) == TY_ARRAY)
    least = ArrayType_element(least);
  // A bound beyond 64 bits makes an array too large anyway, unless its element has no size. An
  // element that is a record too large to have a size (see QualType_isTooLarge()) makes any array
  // too large; Clang, which wraps the size of such a record modulo 2^64 bits, may accept the
  // array (silently, with the wrapped size): a deviation, as that size is meaningless.
  QualType t = TypeTable_declaredArray(tt, least, ARRAY_BOUND_CONSTANT, bound, NULL);
  if (QualType_isTooLarge(t)) {
    StringBuffer sb;
    StringBuffer_init(&sb);
    ConstValue_format(tt, &v, &sb);
    SourceMgr_reportError(s->sm, size->range.start, "array is too large (%s elements)", sb.data);
    StringBuffer_done(&sb);
    d->invalid = true;
    return TypeTable_builtin(tt, TY_INT);
  }
  if (!variable)
    return t;
  // The expression stays for the compatibility of the type.
  return withBoundRun(s, c, TypeTable_declaredArray(tt, elem, ARRAY_BOUND_CONSTANT, bound, size));
}

/// Check the parameters of type `void` of a function derivation (C11 6.7.6.3p10), as Clang does:
/// one among others, or before `...`, is `'void' must be the first and only parameter if
/// specified` at its name (in an identifier list, there; or where its name would be), and one alone
/// with a name `argument may not have 'void' type`; each such parameter becomes an `int`. A lone
/// unnamed one is `(void)`; qualified, it is `'void' as parameter must not have type qualifiers`
/// at the `(`; so is an atomic one, as in GCC.
///
/// \param s The state.
/// \param c The function derivation.
static void checkVoidParams(Sema *s, const DeclChunk *c) {
  size_t n = c->u.function.paramCount;
  for (size_t i = 0; i < n; ++i) {
    Decl *p = c->u.function.params[i];
    if (!Sema_isVoidObject(p->type))
      continue;
    const char *problem = NULL;
    if (n != 1 || c->u.function.variadic) {
      problem = "'void' must be the first and only parameter if specified";
    } else if (p->ident) {
      problem = "argument may not have 'void' type";
    } else {
      if (QualType_quals(p->type) || QualType_kind(p->type) == TY_ATOMIC)
        SourceMgr_reportError(s->sm, c->loc, "'void' as parameter must not have type qualifiers");
      return;
    }
    SMLoc loc = c->u.function.identList ? c->u.function.names[i].range.start : p->nameRange.start;
    SourceMgr_reportError(s->sm, loc, "%s", problem);
    p->type = p->u.param.writtenType = TypeTable_builtin(s->types, TY_INT);
  }
}

/// The type of a function derivation returning \p ret, as Clang's GetFullTypeForDeclarator()
/// checks it.
///
/// \param s The state.
/// \param d The declarator, made invalid by an error.
/// \param c The function derivation.
/// \param ret The return type.
/// \return the function type.
static QualType functionType(Sema *s, Declarator *d, const DeclChunk *c, QualType ret) {
  TypeTable *tt = s->types;
  TypeKind rk = QualType_kind(ret);
  if (rk == TY_FUNCTION || rk == TY_ARRAY) {
    // Nothing is reported of an array whose specifiers have an error, but the type is not known
    // then, also under a typedef name.
    bool unknown = d->invalid && QualType_hasError(ret);
    if (!d->invalid) {
      Sema_error(
          s,
          c->loc,
          rk == TY_FUNCTION ? "function cannot return function type %T"
                            : "function cannot return array type %T",
          ret);
    }
    d->invalid = true;
    ret = TypeTable_builtin(tt, TY_INT);
    if (unknown)
      ret = TypeTable_withError(tt, ret, TYPE_ERROR_LASTING);
  }
  // C11 6.9.1p3: a definition does not return a qualified void, nor an atomic one.
  if (Sema_isVoidObject(ret) && (rk == TY_ATOMIC || QualType_quals(ret)) && d->isDefinition) {
    Sema_warning(
        s,
        c->loc,
        WARN_QUALIFIED_VOID_RETURN,
        "function cannot return qualified void type %T",
        ret);
  }
  // Clang allows `...` alone on an `overloadable` function.
  if (c->u.function.variadic && c->u.function.paramCount == 0 && !d->overloadable) {
    SourceMgr_reportError(
        s->sm, c->u.function.ellipsisLoc, "ISO C requires a named parameter before '...'");
  }
  // An identifier list is allowed only in the declarator of a function definition (C11
  // 6.7.6.3p3), where its identifiers are declared by the declaration list.
  if (c->u.function.identList && !(d->isDefinition && c == &d->chunks[0])) {
    SourceMgr_reportError(
        s->sm,
        c->u.function.names[0].range.start,
        "a parameter list without types is only allowed in a function definition");
    d->invalid = true;
  }
  if (!c->u.function.prototyped && !c->u.function.paramCount)
    return TypeTable_function(tt, ret, NULL, 0, false, false);
  checkVoidParams(s, c);
  size_t count = DeclChunk_paramCount(c);
  QualType small[8];
  QualType *params = count <= 8 ? small : xmallocArray(count, sizeof(QualType));
  // The parameters' own types keep the qualifiers written on them and in their brackets, which
  // the function type keeps as sugar (see TypeTable_function()).
  for (size_t i = 0; i < count; ++i) {
    const Decl *p = c->u.function.params[i];
    params[i] = c->u.function.prototyped ? p->type : TypeTable_promoteParam(tt, p->type);
    // An error in a bound that its pointer does not show, or that shows only when the bound is
    // evaluated.
    TypeError error = QualType_error(p->u.param.writtenType);
    if (error == TYPE_ERROR_NONE && Sema_writtenTypeHasError(p->u.param.writtenType))
      error = TYPE_ERROR_CONTAINED;
    if (error > QualType_error(p->type))
      params[i] = TypeTable_withError(tt, params[i], error);
  }
  QualType t = TypeTable_function(tt, ret, params, count, c->u.function.variadic, true);
  if (params != small)
    free(params);
  return t;
}

size_t DeclChunk_paramCount(const DeclChunk *c) {
  assert(c->kind == CHUNK_FUNCTION && "a function derivation");
  if (c->u.function.paramCount == 1 && !c->u.function.variadic) {
    const Decl *p = c->u.function.params[0];
    if (!p->ident && Sema_isVoidObject(p->u.param.writtenType))
      return 0;
  }
  return c->u.function.paramCount;
}

/// \param d A declarator.
/// \param i The index of one of its derivations.
/// \return whether a pointer or an array derivation applies after it (Clang's
///   hasOuterPointerLikeChunk()): one written closer to the name.
static bool hasOuterPointerLike(const Declarator *d, size_t i) {
  while (i-- > 0) {
    if (d->chunks[i].kind != CHUNK_FUNCTION)
      return true;
  }
  return false;
}

/// The type of the array derivation \p i of \p d, as Clang's GetFullTypeForDeclarator() checks
/// it before BuildArrayType(): `[*]` outside a prototype (`star modifier used outside of function
/// prototype`, the bound unknown), then `static` or qualifiers outside a parameter (`'static'
/// used in array declarator outside of function prototype`, `type qualifier ...`) and in a
/// derivation that is not the outermost (`... used in non-outermost array type derivation`), each
/// making the declarator invalid.
///
/// \param s The state.
/// \param d The declarator.
/// \param i The index of the derivation.
/// \param elem The element type.
/// \return the array type, or `int` after an error that drops it.
static QualType arrayChunkType(Sema *s, Declarator *d, size_t i, QualType elem) {
  const DeclChunk *c = &d->chunks[i];
  bool param = d->context == DECLARATOR_PARAM || d->context == DECLARATOR_LISTED_PARAM;
  bool star = c->u.array.isStar;
  bool isStatic = c->u.array.isStatic;
  if (star && d->context != DECLARATOR_PARAM) {
    SourceMgr_reportError(s->sm, c->loc, "star modifier used outside of function prototype");
    star = false;
    d->invalid = true;
  }
  if (isStatic || c->u.array.quals || c->u.array.atomic) {
    if (!param) {
      SourceMgr_reportError(
          s->sm,
          c->loc,
          "%s used in array declarator outside of function prototype",
          isStatic ? "'static'" : "type qualifier");
      // Dropped: the next check names a qualifier, as Clang's does.
      isStatic = false;
      d->invalid = true;
    }
    if (hasOuterPointerLike(d, i)) {
      SourceMgr_reportError(
          s->sm,
          c->loc,
          "%s used in non-outermost array type derivation",
          isStatic ? "'static'" : "type qualifier");
      d->invalid = true;
    }
  }
  return arrayType(s, d, c, elem, star);
}

/// Add the qualifiers after the `*` or `^` of a derivation, which are all reported at it.
///
/// \param s The state.
/// \param d The declarator.
/// \param c The derivation.
/// \param t The type of the pointer or block pointer.
/// \param pointee See Sema_qualifiedType().
/// \return the qualified type.
static QualType
pointerChunkType(Sema *s, Declarator *d, const DeclChunk *c, QualType t, const QualType *pointee) {
  WrittenQuals w = {c->u.pointer.quals, c->u.pointer.atomic, c->loc, c->loc, c->loc};
  return Sema_qualifiedType(s, t, &w, pointee, &d->invalid);
}

/// The type of a block pointer derivation to \p pointee, as Clang's GetFullTypeForDeclarator()
/// and BuildBlockPointerType() check it. On a target without Blocks (see Target::blocks) the `^`
/// is Clang's error `blocks support disabled - compile with -fblocks or pick a deployment target
/// that supports them`, and the type is made all the same. A pointee that is not a function
/// type is `block pointer to non-function type is invalid` at the declarator's name (or where
/// it would be): the declarator is invalid, the derivation's qualifiers are dropped unchecked,
/// and the derivations outside it apply to `int`.
///
/// \param s The state.
/// \param d The declarator.
/// \param c The block pointer derivation.
/// \param pointee The type it points to.
/// \return the block pointer type, qualified, or `int` after an error.
static QualType blockPointerType(Sema *s, Declarator *d, const DeclChunk *c, QualType pointee) {
  TypeTable *tt = s->types;
  Sema_checkBlocks(s, c->loc);
  if (QualType_kind(pointee) != TY_FUNCTION) {
    SourceMgr_reportError(
        s->sm, d->nameRange.start, "block pointer to non-function type is invalid");
    d->invalid = true;
    return TypeTable_builtin(tt, TY_INT);
  }
  return pointerChunkType(s, d, c, TypeTable_blockPointer(tt, pointee), NULL);
}

/// Clang's -Wstrict-prototypes, at the end of the type of a declarator: each function derivation
/// without parameters, a prototype nor an identifier list is the extension `a function
/// declaration without a prototype is deprecated in all versions of C` at its `(`; `a block
/// declaration without a prototype is deprecated ` (the trailing space is Clang's) when a block
/// pointer derivation is written between it and the previous function derivation (or the name).
///
/// \param s The state.
/// \param d The declarator.
static void warnStrictPrototypes(Sema *s, const Declarator *d) {
  bool block = false;
  for (size_t i = 0; i < d->chunkCount; ++i) {
    const DeclChunk *c = &d->chunks[i];
    if (c->kind == CHUNK_POINTER && c->u.pointer.block)
      block = true;
    if (c->kind != CHUNK_FUNCTION)
      continue;
    if (!c->u.function.prototyped && !c->u.function.identList) {
      SourceMgr_reportWarning(
          s->sm,
          c->loc,
          WARN_STRICT_PROTOTYPES,
          "a %s declaration without a prototype is deprecated %s",
          block ? "block" : "function",
          block ? "" : "in all versions of C");
    }
    block = false;
  }
}

/// \param d A declarator.
/// \return the index of its function derivation closest to the name; Declarator::chunkCount without
///   one.
static size_t firstFunctionChunk(const Declarator *d) {
  size_t i = 0;
  while (i < d->chunkCount && d->chunks[i].kind != CHUNK_FUNCTION)
    ++i;
  return i;
}

QualType Sema_typeForDeclarator(Sema *s, const DeclSpec *ds, QualType base, Declarator *d) {
  // The function derivation that the attributes of the whole declaration are for.
  size_t noReturn = d->chunkCount;
  bool isWhole = Attr_hasNoReturn(ds->attrs.first) || Attr_hasNoReturn(d->attrs.first);
  if (isWhole)
    noReturn = firstFunctionChunk(d);
  QualType t = base;
  if (d->noReturn || (isWhole && noReturn == d->chunkCount))
    t = TypeTable_withNoReturnUnder(
        s->types, base, d->chunkCount == 0 && d->context != DECLARATOR_TYPE_NAME);
  // Whether the next function derivation has an attribute written before it.
  bool isNext = d->noReturn && !QualType_hasFunctionUnder(base);
  for (size_t i = d->chunkCount; i-- > 0;) {
    const DeclChunk *c = &d->chunks[i];
    switch (c->kind) {
    case CHUNK_POINTER: {
      isNext = isNext || c->u.pointer.noReturn;
      if (c->u.pointer.block) {
        t = blockPointerType(s, d, c, t);
        break;
      }
      QualType pointee = t;
      t = pointerChunkType(s, d, c, TypeTable_pointer(s->types, t), &pointee);
      break;
    }
    case CHUNK_ARRAY:
      t = arrayChunkType(s, d, i, t);
      break;
    case CHUNK_FUNCTION:
      t = functionType(s, d, c, t);
      if (isNext || c->u.function.noReturn || i == noReturn)
        t = TypeTable_withNoReturn(s->types, t, true);
      isNext = false;
      break;
    }
  }
  warnStrictPrototypes(s, d);
  return t;
}
