/// \file SemaAttr.c
/// The attributes of declarations, as Clang 18's ProcessDeclAttributes() takes them: what each
/// attribute subc acts on gives a declaration, the checks Clang makes of each (its arguments,
/// what it applies to) with Clang's diagnostics, the `mode` attribute's integer types, and the
/// attributes of type names. Those of structures, unions and enumerations are SemaAttrTag.c's.

#include "SemaAttr.h"

#include "SemaAttrInternal.h"
#include "StringBuffer.h"
#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

/// The attributes of a declaration in an order, on the stack while there are few.
typedef struct AttrOrder {
  /// The attributes.
  const Attr **items;
  /// Their number.
  size_t count;
  /// The capacity of \c items.
  size_t capacity;
  /// The storage of \c items while it is small enough.
  const Attr *small[16];
} AttrOrder;

/// \param o The order to initialize, empty.
static void AttrOrder_init(AttrOrder *o) {
  o->items = o->small;
  o->count = 0;
  o->capacity = sizeof(o->small) / sizeof(o->small[0]);
}

/// \param o The order to free.
static void AttrOrder_done(AttrOrder *o) {
  if (o->items != o->small)
    free((void *)o->items);
}

/// Append an attribute.
///
/// \param o The order.
/// \param a The attribute.
static void AttrOrder_push(AttrOrder *o, const Attr *a) {
  if (o->count == o->capacity) {
    o->capacity *= 2;
    if (o->items == o->small) {
      const Attr **items = xmallocArray(o->capacity, sizeof(*items));
      memcpy(items, o->small, sizeof(o->small));
      o->items = items;
    } else {
      o->items = xreallocArray((void *)o->items, o->capacity, sizeof(*o->items));
    }
  }
  o->items[o->count++] = a;
}

/// Append the attributes of \p list.
///
/// \param o The order.
/// \param list The attributes.
static void AttrOrder_pushList(AttrOrder *o, const AttrList *list) {
  for (const Attr *a = list->first; a; a = a->next)
    AttrOrder_push(o, a);
}

/// Append the attributes after a declarator in Clang's order: each `__attribute__` list, the
/// last one first (Clang's Declarator::takeAttributes() puts each one before those it has).
///
/// \param o The order.
/// \param d The declarator.
static void AttrOrder_pushDeclarator(AttrOrder *o, const Declarator *d) {
  for (unsigned batch = d->attrBatches; batch-- > 0;) {
    for (const Attr *a = d->attrs.first; a; a = a->next) {
      if (a->batch == batch)
        AttrOrder_push(o, a);
    }
  }
}

/// \param a An attribute with a name.
/// \return its name as written.
static const char *nameOf(const Attr *a) {
  return a->name->name->str.data;
}

void Sema_warnIgnoredAttr(Sema *s, const Attr *a, const char *format) {
  SourceMgr_reportWarning(s->sm, a->loc, WARN_IGNORED_ATTRIBUTE, format, nameOf(a));
}

// ---------------------------------------------------------------------------------------------
// mode

/// The integer width of a machine mode, as Clang's parseModeAttrArg() reads it.
///
/// \param tt The types.
/// \param mode The mode, normalized (`QI`, not `__QI__`).
/// \param integer Receives whether it is an integer mode; false for a floating, complex or
///   vector mode Clang knows.
/// \return the width in bits of an integer mode (96 for `XI`, which no type has), 1 for a mode
///   of another kind; 0 for a name that is no mode.
static unsigned modeWidth(const TypeTable *tt, StringRef mode, bool *integer) {
  const Target *target = TypeTable_target(tt);
  *integer = true;
  if (StringRef_equals(mode, StringRef_fromCString("word")) ||
      StringRef_equals(mode, StringRef_fromCString("pointer")) ||
      StringRef_equals(mode, StringRef_fromCString("unwind_word")))
    return 8u * target->pointerSize;
  if (StringRef_equals(mode, StringRef_fromCString("byte")))
    return 8;
  // A vector mode: `V`, a power of two, a mode.
  size_t digits = 0;
  while (mode.length >= 4 && 1 + digits < mode.length && mode.data[1 + digits] >= '0' &&
         mode.data[1 + digits] <= '9')
    ++digits;
  if (mode.length >= 4 && mode.data[0] == 'V' && digits) {
    bool elementInteger;
    unsigned w = modeWidth(tt, StringRef_dropFront(mode, 1 + digits), &elementInteger);
    *integer = false;
    return w ? 1 : 0;
  }
  if (mode.length != 2)
    return 0;
  unsigned width;
  switch (mode.data[0]) {
  case 'Q':
    width = 8;
    break;
  case 'H':
    width = 16;
    break;
  case 'S':
    width = 32;
    break;
  case 'D':
    width = 64;
    break;
  case 'X':
    width = 96;
    break;
  case 'T':
    width = 128;
    break;
  case 'K':
  case 'I':
    // KF, KC, IF, IC: 128-bit floating types; KI and II are no modes.
    width = mode.data[1] == 'I' ? 0 : 128;
    break;
  default:
    return 0;
  }
  if (mode.data[1] == 'F' || mode.data[1] == 'C') {
    *integer = false;
    return width ? 1 : 0;
  }
  return mode.data[1] == 'I' ? width : 0;
}

/// \param tt The types.
/// \param width A width in bits.
/// \param isSigned Whether the type is signed.
/// \return the integer type of that width (Clang's getIntTypeForBitwidth()), or {NULL, 0} if
///   there is none.
static QualType intTypeOfWidth(TypeTable *tt, unsigned width, bool isSigned) {
  static const TypeKind kinds[][2] = {
      {TY_UCHAR, TY_SCHAR},
      {TY_USHORT, TY_SHORT},
      {TY_UINT, TY_INT},
      {TY_ULONG, TY_LONG},
      {TY_ULLONG, TY_LLONG},
      {TY_UINT128, TY_INT128},
  };
  for (size_t i = 0; i < sizeof(kinds) / sizeof(kinds[0]); ++i) {
    if (TypeTable_intWidth(tt, kinds[i][1]) == width)
      return TypeTable_builtin(tt, kinds[i][isSigned]);
  }
  QualType none = {NULL, 0};
  return none;
}

/// Act on `mode` (see Sema_processDeclAttrs()), as Clang's AddModeAttr() does.
///
/// \param s The state.
/// \param a The attribute.
/// \param type The type of the declaration, replaced.
/// \param out What the attributes give: made invalid by a mode subc does not support.
/// \return whether Clang keeps the attribute on the declaration.
static bool actOnMode(Sema *s, const Attr *a, QualType *type, DeclAttrs *out) {
  const Ident *name = Attr_firstArg(a)->ident;
  if (!name) {
    SourceMgr_reportError(s->sm, a->loc, "'%s' attribute requires an identifier", nameOf(a));
    return false;
  }
  StringRef written = name->name->str;
  StringRef mode = Attr_normalizeName(written);
  bool integer;
  unsigned width = modeWidth(s->types, mode, &integer);
  if (!width) {
    SourceMgr_reportError(s->sm, a->loc, "unknown machine mode '%s'", written.data);
    return false;
  }
  if (!integer) {
    SourceMgr_reportError(s->sm, a->loc, "machine mode '%s' is not supported yet", written.data);
    out->invalid = true;
    return false;
  }
  QualType old = *type;
  // As in Clang, a type that depends on an error is left alone.
  if (QualType_hasError(old))
    return true;
  bool isInteger = QualType_isIntegerType(old);
  if (!isInteger) {
    TypeKind k = QualType_kind(old);
    bool primitive = (k >= TY_VOID && k <= TY_LDOUBLE) ||
        (k == TY_COMPLEX && QualType_isRealFloatingType(ComplexType_element(old)));
    SourceMgr_reportError(
        s->sm,
        a->loc,
        primitive ? "type of machine mode does not match type of base type"
                  : "mode attribute only supported for integer and floating-point types");
  }
  // As in Clang, the type changes after those errors too.
  QualType t =
      intTypeOfWidth(s->types, width, isInteger && TypeTable_isSignedInteger(s->types, old));
  if (!t.type) {
    SourceMgr_reportError(s->sm, a->loc, "unsupported machine mode '%s'", written.data);
    return false;
  }
  *type = t;
  return true;
}

// ---------------------------------------------------------------------------------------------
// Declarations

/// Report an attribute of function types on a type that is none, as Clang's type attributes do.
///
/// \param s The state.
/// \param a The attribute.
/// \param type The type.
static void checkFunctionTypeAttr(Sema *s, const Attr *a, QualType type) {
  Sema_warning(
      s,
      a->loc,
      WARN_IGNORED_ATTRIBUTE,
      "'%s' only applies to function types; type here is %T",
      nameOf(a),
      type);
}

/// \param a An attribute.
/// \return whether Clang takes it with the type of a declarator, before the others.
static bool isFunctionTypeAttr(const Attr *a) {
  return a->kind == ATTR_NORETURN || a->kind == ATTR_CALLING_CONV || a->kind == ATTR_NOCF_CHECK;
}

/// \param d A declarator.
/// \param type The type it makes.
/// \param a One of its attributes.
/// \return whether Clang takes the attribute out of the list, for the type: a function derivation
///   has it then, or nothing. It stays if the type of the specifiers takes it.
static bool isTakenFromList(const Declarator *d, QualType type, const Attr *a) {
  if (!isFunctionTypeAttr(a))
    return false;
  for (size_t i = 0; i < d->chunkCount; ++i) {
    if (d->chunks[i].kind == CHUNK_FUNCTION)
      return true;
  }
  return a->kind != ATTR_NOCF_CHECK && !QualType_hasFunctionUnder(type);
}

/// \param d A declarator.
/// \param type The type it makes.
/// \param o The attributes of its declaration in Clang's order.
/// \param i The index of the first one of the declarator, less than their number.
/// \return the first one of the declarator that Clang leaves in the list, or the one at \p i.
static const Attr *
firstOfDeclarator(const Declarator *d, QualType type, const AttrOrder *o, size_t i) {
  size_t first = i;
  while (first < o->count && isTakenFromList(d, type, o->items[first]))
    ++first;
  return o->items[first < o->count ? first : i];
}

/// Warn about a calling convention the target does not have.
///
/// \param s The state.
/// \param a The attribute.
static void checkCallingConvention(Sema *s, const Attr *a) {
  bool x86 = TypeTable_target(s->types)->arch == TARGET_ARCH_X86_64;
  if (!(a->info->flags & (x86 ? ATTR_FLAG_CALL_X86_64 : ATTR_FLAG_CALL_AARCH64)))
    Sema_warnIgnoredAttr(s, a, "'%s' calling convention is not supported for this target");
}

/// Warn about a `nocf_check` that a type takes. Clang looks neither at the type nor at the
/// arguments, and writes the name in this way however it is spelled.
///
/// \param s The state.
/// \param a The attribute.
static void warnNocfCheck(Sema *s, const Attr *a) {
  SourceMgr_reportWarning(
      s->sm,
      a->loc,
      WARN_IGNORED_ATTRIBUTE,
      "'nocf_check' attribute ignored; use -fcf-protection to enable the attribute");
}

/// Check an attribute of function types, which is not kept on the declaration (see
/// Sema_processDeclAttrs()): `noreturn` is in its type already (see Sema_typeForDeclarator()).
///
/// \param s The state.
/// \param kind The kind of the declaration.
/// \param a The attribute.
/// \param type The type of the declaration.
static void checkDeclFunctionTypeAttr(Sema *s, DeclKind kind, const Attr *a, QualType type) {
  if (kind == DECL_TAG || kind == DECL_LABEL || kind == DECL_ENUM_CONST) {
    if (a->kind == ATTR_NOCF_CHECK)
      Sema_checkAttr(s, a, Sema_attrOn(kind, type));
    else if (Sema_checkAttrArgCount(s, a))
      Sema_warnIgnoredAttr(s, a, "'%s' attribute only applies to functions and methods");
  } else if (a->kind == ATTR_NOCF_CHECK) {
    if (!a->isReported)
      warnNocfCheck(s, a);
  } else if (!QualType_hasFunctionUnder(type)) {
    if (a->kind != ATTR_NORETURN || Sema_checkAttrArgCount(s, a))
      checkFunctionTypeAttr(s, a, type);
  } else if (Sema_checkAttrArgCount(s, a) && a->kind != ATTR_NORETURN) {
    checkCallingConvention(s, a);
  }
}

/// Take an alignment with an error in it out of what the attributes give: it is not applied, and
/// only the check of the natural alignment counts its value (see DeclAttrs::errorAlign).
///
/// \param e The operand of `_Alignas` or `aligned`, or NULL.
/// \param out What the attributes give.
/// \param align Its value, 0 if it is not known; 0 after an error in the operand.
static void dropAlignWithError(const Expr *e, DeclAttrs *out, unsigned *align) {
  if (!Expr_hasFlag(e, EXPR_FLAG_HAS_ERROR))
    return;
  out->alignHasError = true;
  if (Expr_hasFlag(e, EXPR_FLAG_VALUE_UNKNOWN))
    out->alignUnknown = true;
  if (*align > out->errorAlign)
    out->errorAlign = *align;
  *align = 0;
}

/// Act on `aligned` for a declaration (see Sema_processDeclAttrs()).
///
/// \param s The state.
/// \param kind The kind of the declaration.
/// \param a The attribute.
/// \param type The type of the declaration.
/// \param out What the attributes give.
/// \param value Receives its alignment, 0 for one with an error in it.
/// \return false after an error, or if nothing is left of its operand.
static bool alignedValue(
    Sema *s,
    DeclKind kind,
    const Attr *a,
    QualType type,
    DeclAttrs *out,
    unsigned *value) {
  if (!a->argCount) {
    *value = TypeTable_target(s->types)->defaultAttributeAligned;
    return true;
  }
  Expr *e = Attr_firstArg(a)->expr;
  if (kind == DECL_TYPEDEF && Expr_hasFlag(e, EXPR_FLAG_VALUE_UNKNOWN) &&
      !QualType_hasError(type)) {
    SourceMgr_reportError(
        s->sm, a->loc, "requested alignment is dependent but declaration is not dependent");
    return false;
  }
  if (!Sema_checkAlignment(s, e, a->loc, false, value))
    return false;
  dropAlignWithError(e, out, value);
  return true;
}

/// `enum_extensibility` on an enumeration. Of several the first one counts, as in Clang.
///
/// \param s The state.
/// \param a The attribute.
/// \param out What the attributes give.
/// \return whether Clang keeps the attribute.
static bool actOnEnumExtensibility(Sema *s, const Attr *a, DeclAttrs *out) {
  const Ident *name = Attr_firstArg(a)->ident;
  if (!name) {
    SourceMgr_reportError(
        s->sm, a->loc, "'%s' attribute requires parameter 0 to be an identifier", nameOf(a));
    return false;
  }
  const char *kind = name->name->str.data;
  bool open = !strcmp(kind, "open");
  if (!open && strcmp(kind, "closed") != 0) {
    SourceMgr_reportWarning(
        s->sm,
        a->loc,
        WARN_IGNORED_ATTRIBUTE,
        "'%s' attribute argument not supported: '%s'",
        nameOf(a),
        kind);
    return false;
  }
  if (!out->enumExtensibility)
    out->enumOpen = open;
  out->enumExtensibility = true;
  return true;
}

bool Sema_actOnAttr(
    Sema *s,
    const AttrOwner *owner,
    const Attr *a,
    DeclAttrs *out,
    unsigned *value) {
  DeclKind kind = owner->kind;
  const DeclSpec *ds = owner->ds;
  QualType *type = owner->type;
  *value = 0;
  if (a->kind == ATTR_ALIGNAS) {
    if (!ds || ds->alignAsDropped)
      return false;
    unsigned align = a->typeAlign;
    Expr *e = Attr_firstArg(a)->expr;
    if (!a->isType && (!e || !Sema_checkAlignment(s, e, a->loc, true, &align)))
      return false;
    dropAlignWithError(e, out, &align);
    out->hasAlignAs = true;
    out->alignAsLoc = a->loc;
    if (align > out->alignAs)
      out->alignAs = align;
    return true;
  }
  if (a->info && a->info->action == ATTR_REJECT && a->kind == ATTR_OTHER) {
    // The parser has reported it.
    out->invalid = true;
    return false;
  }
  if (isFunctionTypeAttr(a)) {
    checkDeclFunctionTypeAttr(s, kind, a, *type);
    return false;
  }
  if (!Sema_checkAttr(s, a, owner->on))
    return false;
  switch (a->kind) {
  case ATTR_MS_STRUCT:
    SourceMgr_reportError(s->sm, a->loc, "'%s' attribute is not supported", nameOf(a));
    out->invalid = true;
    return false;
  case ATTR_ALIGNED:
    return alignedValue(s, kind, a, *type, out, value);
  case ATTR_PACKED:
    // It applies to records, enumerations and members; Clang ignores it elsewhere.
    if (kind == DECL_TAG || kind == DECL_FIELD)
      out->packed = true;
    else
      Sema_warnIgnoredAttr(s, a, "'%s' attribute ignored");
    return false;
  case ATTR_DEPRECATED:
    // Of several the first one counts, as in Clang.
    if (!out->deprecated)
      out->deprecated = a;
    return true;
  case ATTR_UNAVAILABLE:
    if (!out->unavailable)
      out->unavailable = a;
    return true;
  case ATTR_UNUSED:
    out->unused = true;
    return true;
  case ATTR_MAY_ALIAS:
    out->mayAlias = true;
    return true;
  case ATTR_TRANSPARENT_UNION:
    if ((kind != DECL_TYPEDEF && kind != DECL_TAG) || QualType_kind(*type) != TY_UNION) {
      Sema_warnIgnoredAttr(s, a, "'%s' attribute only applies to unions");
      return false;
    }
    if (kind == DECL_TYPEDEF && !Sema_typedefTransparentUnion(s, a, *type))
      return false;
    out->transparentUnion = true;
    return true;
  case ATTR_GNU_INLINE:
    if (!(owner->on & ATTR_ON_INLINE)) {
      Sema_warnIgnoredAttr(
          s, a, "'%s' attribute requires function to be marked 'inline', attribute ignored");
      return false;
    }
    out->gnuInline = true;
    return true;
  case ATTR_OVERLOADABLE:
    out->overloadable = true;
    return false;
  case ATTR_MODE:
    // On an enumeration it changes its integer type, which its code applies.
    if (kind == DECL_TAG) {
      out->mode = a;
      return true;
    }
    return actOnMode(s, a, type, out);
  case ATTR_FLAG_ENUM:
    out->flagEnum = true;
    return true;
  case ATTR_ENUM_EXTENSIBILITY:
    return actOnEnumExtensibility(s, a, out);
  case ATTR_CLEANUP:
  case ATTR_SECTION:
  case ATTR_ALIAS:
  case ATTR_IFUNC:
  case ATTR_WEAK:
  case ATTR_WEAK_IMPORT:
  case ATTR_WEAKREF:
  case ATTR_TLS_MODEL:
  case ATTR_PURE:
  case ATTR_CONST:
  case ATTR_WARN_UNUSED_RESULT:
  case ATTR_NAKED:
  case ATTR_USED:
  case ATTR_NOMERGE:
  case ATTR_POINTER_RESULT:
  case ATTR_RETURNS_NONNULL:
  case ATTR_NONNULL:
  case ATTR_SENTINEL:
    return Sema_actOnEntityAttr(s, owner, a, out);
  default:
    // Clang keeps those on a declaration; it reports them after a definition.
    return (kind == DECL_FUNCTION && (a->info->flags & ATTR_FLAG_KEPT_FUNCTION)) ||
        (kind == DECL_VAR && (a->info->flags & ATTR_FLAG_KEPT_OBJECT));
  }
}

/// \param o The attributes of a declaration in Clang's order, and their values.
/// \param values The alignment of each `aligned` attribute of \p o, 0 after an error.
/// \param a An attribute of \p o.
/// \return the value of \p a.
static unsigned valueOf(const AttrOrder *o, const unsigned *values, const Attr *a) {
  for (size_t i = 0; i < o->count; ++i) {
    if (o->items[i] == a)
      return values[i];
  }
  return 0;
}

/// Combine the `aligned` attributes of a typedef as the target's reference compiler does: in
/// GCC's order, those among the derivations of the declarator, those after it, those before it
/// (after a comma), those of the specifiers after the type specifier, then those before it, each
/// group as written (see TypeTable_typeAligned()).
///
/// \param s The state.
/// \param ds The specifiers.
/// \param d The declarator.
/// \param o The attributes in Clang's order.
/// \param values The alignment of each attribute of \p o (0 for none).
/// \return the alignment, or 0.
static unsigned typedefAligned(
    Sema *s,
    const DeclSpec *ds,
    const Declarator *d,
    const AttrOrder *o,
    const unsigned *values) {
  unsigned align = 0;
  for (const Attr *a = d->chunkAttrs.first; a; a = a->next) {
    unsigned v = a->kind == ATTR_ALIGNED ? valueOf(o, values, a) : 0;
    if (v)
      align = TypeTable_typeAligned(s->types, align, v);
  }
  // Those after the declarator, then those before it.
  for (int before = 0; before < 2; ++before) {
    for (const Attr *a = d->attrs.first; a; a = a->next) {
      bool isBefore = d->leadingAttrs && a->batch == 0;
      unsigned v = a->kind == ATTR_ALIGNED && isBefore == (before != 0) ? valueOf(o, values, a) : 0;
      if (v)
        align = TypeTable_typeAligned(s->types, align, v);
    }
  }
  for (int before = 0; before < 2; ++before) {
    for (const Attr *a = ds->attrs.first; a; a = a->next) {
      unsigned v =
          a->kind == ATTR_ALIGNED && a->beforeTypeSpec == (before != 0) ? valueOf(o, values, a) : 0;
      if (v)
        align = TypeTable_typeAligned(s->types, align, v);
    }
  }
  return align;
}

void Sema_processDeclAttrs(
    Sema *s,
    DeclKind kind,
    const DeclSpec *ds,
    const Declarator *d,
    unsigned on,
    QualType *type,
    DeclAttrs *out) {
  memset(out, 0, sizeof(*out));
  AttrOrder o;
  AttrOrder_init(&o);
  AttrOrder_pushList(&o, &ds->attrs);
  AttrOrder_pushList(&o, &d->chunkAttrs);
  AttrOrder_pushDeclarator(&o, d);
  if (!o.count) {
    AttrOrder_done(&o);
    return;
  }
  unsigned *values = xmallocArray(o.count, sizeof(unsigned));
  const Attr **kept = BumpAlloc_alloc(s->alloc, o.count * sizeof(const Attr *));
  out->kept = kept;
  AttrOwner owner = {kind, on, ds, d, type};
  size_t specCount = 0;
  for (const Attr *a = ds->attrs.first; a; a = a->next)
    ++specCount;
  // Clang takes the attributes of function types with the type, before the others.
  for (int pass = 0; pass < 2; ++pass) {
    for (size_t i = 0; i < o.count; ++i) {
      const Attr *a = o.items[i];
      if (isFunctionTypeAttr(a) == (pass == 0)) {
        if (Sema_actOnAttr(s, &owner, a, out, &values[i]))
          kept[out->keptCount++] = Sema_withoutArgExprs(s, a);
        if (a->kind == ATTR_ALIGNED && values[i] > out->alignedAttr)
          out->alignedAttr = values[i];
      }
      if (pass == 1 && (i + 1 == specCount || i + 1 == o.count))
        Sema_finishAttrList(
            s,
            &owner,
            i < specCount ? o.items[0] : firstOfDeclarator(d, *type, &o, specCount),
            out);
    }
  }
  for (Attr *a = ds->attrs.first; a; a = a->next)
    a->isReported = a->kind == ATTR_NOCF_CHECK;
  if (kind == DECL_TYPEDEF)
    out->alignedAttr = typedefAligned(s, ds, d, &o, values);
  if (!out->keptCount)
    out->kept = NULL;
  free(values);
  AttrOrder_done(&o);
}

void Sema_applyDeclAttrs(Sema *s, Decl *decl, const DeclAttrs *a, const Declarator *d) {
  decl->alignAs = a->alignAs;
  decl->hasAlignAs = decl->ownAlignAs = a->hasAlignAs;
  decl->alignedAttr = a->alignedAttr;
  decl->alignHasError = a->alignHasError;
  decl->alignUnknown = a->alignUnknown;
  decl->deprecated = a->deprecated != NULL;
  decl->unavailable = a->unavailable != NULL;
  decl->unused = a->unused;
  decl->mayAlias = a->mayAlias;
  decl->transparentUnion = a->transparentUnion;
  decl->gnuInline = a->gnuInline;
  decl->overloadable = a->overloadable;
  decl->isPure = a->isPure;
  decl->isConst = a->isConst;
  decl->warnUnusedResult = a->warnUnusedResult;
  decl->allocSize = a->allocSize;
  if (a->invalid)
    decl->invalid = true;
  bool asmLabel = d->asmLabel.data && (decl->kind == DECL_VAR || decl->kind == DECL_FUNCTION);
  // The rarer data, out of the declaration (see DeclExtra).
  if (!a->hasAlignAs && !a->keptCount && !asmLabel && !a->cleanup)
    return;
  DeclExtra *extra = Decl_extraForWrite(decl, s->alloc);
  extra->alignAsLoc = a->alignAsLoc;
  extra->errorAlign = a->errorAlign;
  extra->deprecated = a->deprecated;
  extra->unavailable = a->unavailable;
  extra->attrs = a->kept;
  extra->attrCount = a->keptCount;
  extra->cleanup = a->cleanup;
  extra->nonNull = a->nonNull;
  extra->sentinel = a->sentinel;
  extra->returnsNonNullLoc = a->returnsNonNullLoc;
  if (asmLabel) {
    extra->asmLabel = d->asmLabel;
    extra->asmLabelLoc = d->asmLoc;
    decl->ownAsmLabel = true;
  }
}

void Sema_inheritAvailability(Sema *s, Decl *decl, const Decl *old) {
  if (old->deprecated && !decl->deprecated) {
    decl->deprecated = true;
    Decl_extraForWrite(decl, s->alloc)->deprecated = Decl_extra(old)->deprecated;
  }
  if (old->unavailable && !decl->unavailable) {
    decl->unavailable = true;
    Decl_extraForWrite(decl, s->alloc)->unavailable = Decl_extra(old)->unavailable;
  }
}

void Sema_checkAlignasUnderalignment(Sema *s, const DeclAttrs *a, QualType type) {
  // Clang gives a function type, of an invalid member, an alignment of 4, but for the
  // `aligned` of its typedef name.
  bool function = QualType_kind(type) == TY_FUNCTION;
  if (!a->hasAlignAs || a->alignUnknown || QualType_hasError(type) ||
      (!function && !QualType_isComplete(type)))
    return;
  unsigned align = a->alignAs > a->alignedAttr ? a->alignAs : a->alignedAttr;
  if (a->errorAlign > align)
    align = a->errorAlign;
  unsigned natural = function ? QualType_alignedAttr(type) : QualType_alignOf(type);
  if (!natural)
    natural = 4;
  if (!align || align >= natural)
    return;
  Sema_error(
      s,
      a->alignAsLoc,
      "requested alignment is less than minimum alignment of %u for type %T",
      natural,
      type);
}

/// The check of Sema_checkTypeNameAttrs() on the attributes of one list.
///
/// \param s The state.
/// \param list The attributes.
static void checkUnusedAttrs(Sema *s, const AttrList *list) {
  for (const Attr *a = list->first; a; a = a->next) {
    if (a->kind == ATTR_UNKNOWN) {
      SourceMgr_reportWarning(
          s->sm, a->loc, WARN_UNKNOWN_ATTRIBUTE, "unknown attribute '%s' ignored", nameOf(a));
    } else if (a->kind == ATTR_ALIGNAS || !(a->info->flags & ATTR_FLAG_TYPE)) {
      SourceMgr_reportWarning(
          s->sm,
          a->loc,
          WARN_ATTRIBUTE_NOT_ON_DECL,
          "'%s' attribute ignored when parsing type",
          a->kind == ATTR_ALIGNAS ? "_Alignas" : nameOf(a));
    }
  }
}

void Sema_checkTypeNameAttrs(Sema *s, const DeclSpec *ds, const Declarator *d, QualType type) {
  // Clang takes those of function types with the type, before it looks at the others.
  const AttrList *lists[3] = {&ds->attrs, &d->attrs, &d->chunkAttrs};
  for (size_t i = 0; i < 3; ++i) {
    for (const Attr *a = lists[i]->first; a; a = a->next) {
      if (!isFunctionTypeAttr(a))
        continue;
      if (a->kind == ATTR_NOCF_CHECK) {
        warnNocfCheck(s, a);
        continue;
      }
      bool isOnFunction = QualType_hasFunctionUnder(type);
      if ((isOnFunction || a->kind == ATTR_NORETURN) && !Sema_checkAttrArgCount(s, a))
        continue;
      if (!isOnFunction)
        checkFunctionTypeAttr(s, a, type);
      else if (a->kind != ATTR_NORETURN)
        checkCallingConvention(s, a);
    }
  }
  checkUnusedAttrs(s, &ds->attrs);
  checkUnusedAttrs(s, &d->attrs);
  checkUnusedAttrs(s, &d->chunkAttrs);
}

bool Sema_enumModeType(Sema *s, const Attr *mode, QualType *type) {
  DeclAttrs out;
  memset(&out, 0, sizeof(out));
  *type = TypeTable_builtin(s->types, TY_INT);
  return actOnMode(s, mode, type, &out);
}
