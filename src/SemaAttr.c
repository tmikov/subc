/// \file SemaAttr.c
/// The attributes of declarations, as Clang 18's ProcessDeclAttributes() takes them: what each
/// attribute subc acts on gives a declaration, the checks Clang makes of each (its arguments,
/// what it applies to) with Clang's diagnostics, the `mode` attribute's integer types, and the
/// attributes of type names and of structures, unions and enumerations.

#include "SemaAttr.h"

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

/// Report `'x' attribute takes no arguments` if \p a has any.
///
/// \param s The state.
/// \param a The attribute.
/// \return whether it has none.
static bool checkNoArguments(Sema *s, const Attr *a) {
  if (!a->argCount)
    return true;
  SourceMgr_reportError(s->sm, a->loc, "'%s' attribute takes no arguments", nameOf(a));
  return false;
}

/// Report an attribute without effect where it is written: \p format at it, with its name for
/// the first `%s`.
///
/// \param s The state.
/// \param a The attribute.
/// \param format The text.
static void warnIgnored(Sema *s, const Attr *a, const char *format) {
  SourceMgr_reportWarning(s->sm, a->loc, WARN_IGNORED_ATTRIBUTE, format, nameOf(a));
}

// ---------------------------------------------------------------------------------------------
// transparent_union

/// The text of Clang's warning for `transparent_union` on a union that is not defined there.
static const char kNotUnionDefinition[] =
    "transparent_union attribute can only be applied to a union definition; attribute ignored";

/// \param t A type.
/// \return whether it has a floating representation (Clang's hasFloatingRepresentation()): a
///   real floating type, or a complex type of one.
static bool isFloatingRepresentation(QualType t) {
  if (QualType_kind(t) == TY_COMPLEX)
    t = ComplexType_element(t);
  return QualType_isRealFloatingType(t);
}

/// \param t The type of a member of a union: a complete object type or a function type.
/// \return its size in bits as Clang's getTypeSize() has it: 0 for a function and for an array of
///   variable length, errors at their declarations. For a type that is too large it is the largest
///   size, where Clang's wraps around at 64 bits and depends on the type.
static uint64_t sizeInBits(QualType t) {
  if (!QualType_hasConstantSize(t))
    return 0;
  return QualType_isTooLarge(t) ? UINT64_MAX - 7 : QualType_sizeOf(t) * 8;
}

/// \param t The type of a member of a union: a complete object type or a function type.
/// \return its alignment in bits as Clang's getTypeAlign() has it: 32 for a function.
static uint64_t alignInBits(QualType t) {
  return QualType_kind(t) == TY_FUNCTION ? 32 : (uint64_t)QualType_alignOf(t) * 8;
}

/// \param t The type of a member of a union.
/// \return whether it has neither a size nor an alignment.
static bool isIncompleteMember(QualType t) {
  return QualType_kind(t) != TY_FUNCTION && !QualType_isComplete(t);
}

bool Sema_checkTransparentUnion(Sema *s, const Attr *a, const RecordMember *members, size_t count) {
  if (!count) {
    warnIgnored(
        s,
        a,
        "transparent union definition must contain at least one field; transparent_union "
        "attribute ignored");
    return false;
  }
  const Decl *first = members[0].decl;
  QualType firstType = members[0].type;
  if (isFloatingRepresentation(firstType)) {
    Sema_warning(
        s,
        first->nameRange.start,
        WARN_IGNORED_ATTRIBUTE,
        "first field of a transparent union cannot have floating point type %T; "
        "transparent_union attribute ignored",
        firstType);
    return false;
  }
  if (isIncompleteMember(firstType))
    return false;
  uint64_t firstSize = sizeInBits(firstType), firstAlign = alignInBits(firstType);
  for (size_t i = 1; i < count; ++i) {
    QualType t = members[i].type;
    if (isIncompleteMember(t))
      return false;
    uint64_t size = sizeInBits(t), align = alignInBits(t);
    if (size == firstSize && align <= firstAlign)
      continue;
    // Clang reports the size if it differs, else the alignment, as an `unsigned int`.
    bool isSize = size != firstSize;
    const Decl *d = members[i].decl;
    SourceMgr_reportWarning(
        s->sm,
        d->nameRange.start,
        WARN_IGNORED_ATTRIBUTE,
        "%s of field '%s' (%u bits) does not match the %s of the first field in transparent "
        "union; transparent_union attribute ignored",
        isSize ? "size" : "alignment",
        d->ident ? d->ident->name->str.data : "",
        (unsigned)(isSize ? size : align),
        isSize ? "size" : "alignment");
    SourceMgr_reportNote(
        s->sm,
        first->nameRange.start,
        "%s of first field is %u bits",
        isSize ? "size" : "alignment",
        (unsigned)(isSize ? firstSize : firstAlign));
    return false;
  }
  return true;
}

/// `transparent_union` on a typedef of a union, as Clang's handleTransparentUnionAttr() takes
/// it: on a union not defined, `transparent_union attribute can only be applied to a union
/// definition; attribute ignored`; else the union is checked (see Sema_checkTransparentUnion())
/// and becomes transparent.
///
/// \param s The state.
/// \param a The attribute.
/// \param type The union type.
/// \return whether the union is transparent.
static bool typedefTransparentUnion(Sema *s, const Attr *a, QualType type) {
  if (!QualType_isComplete(type)) {
    warnIgnored(s, a, kNotUnionDefinition);
    return false;
  }
  size_t count = RecordType_memberCount(type);
  RecordMember *members = count ? xmallocArray(count, sizeof(RecordMember)) : NULL;
  for (size_t i = 0; i < count; ++i)
    members[i] = *RecordType_member(type, i);
  bool ok = Sema_checkTransparentUnion(s, a, members, count);
  free(members);
  if (ok)
    RecordType_setTransparentUnion(type);
  return ok;
}

void Sema_recheckTransparentUnion(
    Sema *s,
    const Attr *a,
    QualType tag,
    bool definition,
    const RecordMember *members,
    size_t count) {
  if (QualType_kind(tag) != TY_UNION) {
    warnIgnored(s, a, "'%s' attribute only applies to unions");
    return;
  }
  if (!definition) {
    warnIgnored(s, a, kNotUnionDefinition);
    return;
  }
  if (Sema_checkTransparentUnion(s, a, members, count))
    RecordType_setTransparentUnion(tag);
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
/// \param kind The kind of the declaration.
/// \param a The attribute.
/// \param type The type of the declaration, replaced.
/// \param out What the attributes give: made invalid by a mode subc does not support.
/// \return whether Clang keeps the attribute on the declaration.
static bool actOnMode(Sema *s, DeclKind kind, const Attr *a, QualType *type, DeclAttrs *out) {
  if (kind == DECL_FUNCTION || kind == DECL_TAG) {
    SourceMgr_reportError(
        s->sm,
        a->loc,
        "'%s' attribute only applies to variables, enums, typedefs, and non-static data members",
        nameOf(a));
    return false;
  }
  if (a->argCount != 1) {
    SourceMgr_reportError(s->sm, a->loc, "'%s' attribute takes one argument", nameOf(a));
    return false;
  }
  if (!a->u.mode.ident) {
    SourceMgr_reportError(s->sm, a->loc, "'%s' attribute requires an identifier", nameOf(a));
    return false;
  }
  StringRef written = a->u.mode.ident->name->str;
  StringRef mode = Attr_normalizeName(written);
  bool integer;
  unsigned width = modeWidth(s->types, mode, &integer);
  if (!width) {
    SourceMgr_reportError(s->sm, a->loc, "unknown machine mode '%s'", written.data);
    return false;
  }
  if (!integer) {
    SourceMgr_reportError(s->sm, a->loc, "machine mode '%s' is not supported", written.data);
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

/// Report `noreturn` on a type that is not a function type, as Clang's type attribute does.
///
/// \param s The state.
/// \param a The attribute.
/// \param type The type.
static void checkNoreturnType(Sema *s, const Attr *a, QualType type) {
  Sema_warning(
      s,
      a->loc,
      WARN_IGNORED_ATTRIBUTE,
      "'%s' only applies to function types; type here is %T",
      nameOf(a),
      type);
}

/// \param kind The kind of a declaration.
/// \param type Its type.
/// \return whether `noreturn` applies to it: a function, or a type that is a function type
///   under pointers, block pointers and arrays (Clang gives it to the innermost function type).
static bool takesNoreturn(DeclKind kind, QualType type) {
  if (kind == DECL_FUNCTION)
    return true;
  for (;;) {
    switch (QualType_kind(type)) {
    case TY_POINTER:
      type = PointerType_pointee(type);
      continue;
    case TY_BLOCK_POINTER:
      type = BlockPointerType_pointee(type);
      continue;
    case TY_ARRAY:
      type = ArrayType_element(type);
      continue;
    case TY_FUNCTION:
      return true;
    default:
      return false;
    }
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
/// \param ds Its specifiers.
/// \param a The attribute.
/// \param type The type of the declaration.
/// \param out What the attributes give.
/// \param value Receives its alignment, 0 for one with an error in it.
/// \return false after an error, or if nothing is left of its operand.
static bool alignedValue(
    Sema *s,
    DeclKind kind,
    const DeclSpec *ds,
    const Attr *a,
    QualType type,
    DeclAttrs *out,
    unsigned *value) {
  if (a->argCount > 1) {
    SourceMgr_reportError(s->sm, a->loc, "'%s' attribute takes no more than 1 argument", nameOf(a));
    return false;
  }
  if (!a->argCount) {
    *value = TypeTable_target(s->types)->defaultAttributeAligned;
    return true;
  }
  if (!a->u.align.expr) {
    if (a->u.align.stringLoc) {
      SourceMgr_reportError(
          s->sm, a->u.align.stringLoc, "'%s' attribute requires integer constant", nameOf(a));
    }
    return false;
  }
  Expr *e = a->u.align.expr;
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

/// Act on one attribute of a declaration (see Sema_processDeclAttrs()).
///
/// \param s The state.
/// \param kind The kind of the declaration.
/// \param ds Its specifiers.
/// \param isInline Whether `inline` is written on it.
/// \param a The attribute.
/// \param type The type of the declaration, replaced by `mode`.
/// \param out What the attributes give.
/// \param value Receives the alignment of `aligned`, 0 after an error.
/// \return whether Clang keeps the attribute on the declaration (see DeclExtra::attrs).
static bool actOnAttr(
    Sema *s,
    DeclKind kind,
    const DeclSpec *ds,
    bool isInline,
    const Attr *a,
    QualType *type,
    DeclAttrs *out,
    unsigned *value) {
  *value = 0;
  switch (a->kind) {
  case ATTR_UNKNOWN:
    SourceMgr_reportWarning(
        s->sm, a->loc, WARN_UNKNOWN_ATTRIBUTE, "unknown attribute '%s' ignored", nameOf(a));
    return false;
  case ATTR_OTHER:
    if (a->info->action == ATTR_IGNORE)
      warnIgnored(s, a, "'%s' attribute ignored");
    else if (a->info->action == ATTR_REJECT)
      out->invalid = true;
    // Clang keeps those on a declaration; it reports them after a definition.
    return (kind == DECL_FUNCTION && (a->info->flags & ATTR_FLAG_KEPT_FUNCTION)) ||
        (kind == DECL_VAR && (a->info->flags & ATTR_FLAG_KEPT_OBJECT));
  case ATTR_MS_STRUCT:
    if (kind == DECL_TAG && QualType_kind(*type) != TY_ENUM) {
      SourceMgr_reportError(s->sm, a->loc, "'%s' attribute is not supported", nameOf(a));
      out->invalid = true;
    } else {
      warnIgnored(s, a, "'%s' attribute only applies to structs, unions, and classes");
    }
    return false;
  case ATTR_ALIGNAS: {
    if (!ds || ds->alignAsDropped)
      return false;
    unsigned align = a->u.align.typeAlign;
    if (!a->u.align.isType &&
        (!a->u.align.expr || !Sema_checkAlignment(s, a->u.align.expr, a->loc, true, &align)))
      return false;
    dropAlignWithError(a->u.align.expr, out, &align);
    out->hasAlignAs = true;
    out->alignAsLoc = a->loc;
    if (align > out->alignAs)
      out->alignAs = align;
    return true;
  }
  case ATTR_ALIGNED:
    return alignedValue(s, kind, ds, a, *type, out, value);
  case ATTR_PACKED:
    if (!checkNoArguments(s, a))
      return false;
    // It applies to records, enumerations and members; Clang ignores it elsewhere.
    if (kind == DECL_TAG || kind == DECL_FIELD)
      out->packed = true;
    else
      warnIgnored(s, a, "'%s' attribute ignored");
    return false;
  case ATTR_NORETURN:
    if (!checkNoArguments(s, a))
      return false;
    if (kind == DECL_TAG)
      warnIgnored(s, a, "'%s' attribute only applies to functions and methods");
    else if (!takesNoreturn(kind, *type))
      checkNoreturnType(s, a, *type);
    else if (kind == DECL_FUNCTION) {
      out->noreturn = true;
    }
    // A type attribute in Clang: a function type's, not kept on the declaration.
    return false;
  case ATTR_DEPRECATED:
    if (a->argCount > 2) {
      SourceMgr_reportError(
          s->sm, a->loc, "'%s' attribute takes no more than 2 arguments", nameOf(a));
      return false;
    }
    out->deprecated = true;
    out->deprecatedMessage = a->u.message;
    return true;
  case ATTR_UNUSED:
    if (!checkNoArguments(s, a))
      return false;
    out->unused = true;
    return true;
  case ATTR_MAY_ALIAS:
    if (!checkNoArguments(s, a))
      return false;
    out->mayAlias = true;
    return true;
  case ATTR_TRANSPARENT_UNION:
    if (!checkNoArguments(s, a))
      return false;
    if ((kind != DECL_TYPEDEF && kind != DECL_TAG) || QualType_kind(*type) != TY_UNION) {
      warnIgnored(s, a, "'%s' attribute only applies to unions");
      return false;
    }
    if (kind == DECL_TYPEDEF && !typedefTransparentUnion(s, a, *type))
      return false;
    out->transparentUnion = true;
    return true;
  case ATTR_GNU_INLINE:
    if (kind != DECL_FUNCTION) {
      warnIgnored(s, a, "'%s' attribute only applies to functions");
      return false;
    }
    if (!checkNoArguments(s, a))
      return false;
    if (!isInline) {
      warnIgnored(
          s, a, "'%s' attribute requires function to be marked 'inline', attribute ignored");
      return false;
    }
    out->gnuInline = true;
    return true;
  case ATTR_OVERLOADABLE:
    if (kind != DECL_FUNCTION) {
      SourceMgr_reportError(s->sm, a->loc, "'%s' attribute only applies to functions", nameOf(a));
      return false;
    }
    if (!checkNoArguments(s, a))
      return false;
    out->overloadable = true;
    return false;
  case ATTR_MODE:
    // On an enumeration it changes its integer type, which its code applies.
    if (kind == DECL_TAG && QualType_kind(*type) == TY_ENUM) {
      out->mode = a;
      return true;
    }
    return actOnMode(s, kind, a, type, out);
  }
  assert(false && "not reached");
  return false;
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
    bool isInline,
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
  // Clang takes `noreturn`, a type attribute, with the type, before the others.
  for (int pass = 0; pass < 2; ++pass) {
    for (size_t i = 0; i < o.count; ++i) {
      const Attr *a = o.items[i];
      if ((a->kind == ATTR_NORETURN) != (pass == 0))
        continue;
      if (actOnAttr(s, kind, ds, isInline, a, type, out, &values[i]))
        kept[out->keptCount++] = a;
      if (a->kind == ATTR_ALIGNED && values[i] > out->alignedAttr)
        out->alignedAttr = values[i];
    }
  }
  if (kind == DECL_TYPEDEF)
    out->alignedAttr = typedefAligned(s, ds, d, &o, values);
  out->kept = out->keptCount ? kept : NULL;
  free(values);
  AttrOrder_done(&o);
}

void Sema_applyDeclAttrs(Sema *s, Decl *decl, const DeclAttrs *a, const Declarator *d) {
  decl->alignAs = a->alignAs;
  decl->hasAlignAs = decl->ownAlignAs = a->hasAlignAs;
  decl->alignedAttr = a->alignedAttr;
  decl->alignHasError = a->alignHasError;
  decl->alignUnknown = a->alignUnknown;
  decl->noreturn = decl->noreturn || a->noreturn;
  decl->deprecated = a->deprecated;
  decl->unused = a->unused;
  decl->mayAlias = a->mayAlias;
  decl->transparentUnion = a->transparentUnion;
  decl->gnuInline = a->gnuInline;
  decl->overloadable = a->overloadable;
  if (a->invalid)
    decl->invalid = true;
  bool asmLabel = d->asmLabel.data && (decl->kind == DECL_VAR || decl->kind == DECL_FUNCTION);
  // The rarer data, out of the declaration (see DeclExtra).
  if (!a->hasAlignAs && !a->deprecatedMessage.data && !a->keptCount && !asmLabel)
    return;
  DeclExtra *extra = Decl_extraForWrite(decl, s->alloc);
  extra->alignAsLoc = a->alignAsLoc;
  extra->errorAlign = a->errorAlign;
  extra->deprecatedMessage = a->deprecatedMessage;
  extra->attrs = a->kept;
  extra->attrCount = a->keptCount;
  if (asmLabel) {
    extra->asmLabel = d->asmLabel;
    extra->asmLabelLoc = d->asmLoc;
    decl->ownAsmLabel = true;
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
  // Clang takes `noreturn` with the type, before it looks at the others.
  const AttrList *lists[3] = {&ds->attrs, &d->attrs, &d->chunkAttrs};
  for (size_t i = 0; i < 3; ++i) {
    for (const Attr *a = lists[i]->first; a; a = a->next) {
      if (a->kind == ATTR_NORETURN && !a->argCount && !takesNoreturn(DECL_VAR, type))
        checkNoreturnType(s, a, type);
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
  return actOnMode(s, DECL_VAR, mode, type, &out);
}

void Sema_processTagAttrs(Sema *s, const AttrList *attrs, QualType tag, DeclAttrs *out) {
  Sema_processTagAttrsAt(s, attrs, tag, TAG_ATTRS_HEAD, NULL, 0, out);
}

void Sema_processTagAttrsAt(
    Sema *s,
    const AttrList *attrs,
    QualType tag,
    TagAttrPlace place,
    const RecordMember *members,
    size_t count,
    DeclAttrs *out) {
  memset(out, 0, sizeof(*out));
  QualType type = tag;
  for (const Attr *a = attrs->first; a; a = a->next) {
    if (a->kind == ATTR_TRANSPARENT_UNION && QualType_kind(tag) == TY_UNION) {
      if (!checkNoArguments(s, a))
        continue;
      // After the keyword of a definition, Clang checks it once the union is complete (see
      // Sema_recheckTransparentUnion()).
      if (place == TAG_ATTRS_DECLARATION)
        warnIgnored(s, a, kNotUnionDefinition);
      else if (place == TAG_ATTRS_HEAD || Sema_checkTransparentUnion(s, a, members, count))
        out->transparentUnion = true;
      continue;
    }
    unsigned value;
    actOnAttr(s, DECL_TAG, NULL, false, a, &type, out, &value);
    if (value)
      out->alignedAttr = TypeTable_typeAligned(s->types, out->alignedAttr, value);
  }
}

// ---------------------------------------------------------------------------------------------
// The attributes of the declarations of a tag

/// \param s The state.
/// \return whether the definition of a structure, union or enumeration takes the attributes of
///   its earlier declarations, as Clang does (on the macOS targets); GCC drops them (on the Linux
///   targets, whose layout follows GCC).
static bool definitionTakesForwardAttrs(Sema *s) {
  return TypeTable_target(s->types)->os != TARGET_SYS_LINUX;
}

unsigned DeclAttrs_tagBits(const DeclAttrs *a) {
  return (a->packed ? TAG_ATTR_PACKED : 0) |
      (a->alignedAttr || a->alignHasError ? TAG_ATTR_ALIGNED : 0) |
      (a->deprecated ? TAG_ATTR_DEPRECATED : 0) | (a->unused ? TAG_ATTR_UNUSED : 0) |
      (a->mayAlias ? TAG_ATTR_MAY_ALIAS : 0) | (a->mode ? TAG_ATTR_MODE : 0);
}

/// The attributes of a declaration of, or a reference to, a tag after its definition (see
/// Sema_processTagDeclarationAttrs()).
///
/// \param s The state.
/// \param attrs The attributes.
/// \param type The tag's type, complete.
/// \param first The tag's first declaration.
static void attrsAfterDefinition(Sema *s, const AttrList *attrs, QualType type, const Decl *first) {
  bool isEnum = QualType_kind(type) == TY_ENUM;
  for (const Attr *a = attrs->first; a; a = a->next) {
    unsigned bits;
    if (a->kind == ATTR_TRANSPARENT_UNION && QualType_kind(type) == TY_UNION) {
      if (checkNoArguments(s, a))
        warnIgnored(s, a, kNotUnionDefinition);
      continue;
    }
    if (a->kind == ATTR_MS_STRUCT && !isEnum) {
      // Kept by Clang, which does not reject it once the layout is done.
      bits = TAG_ATTR_MS_STRUCT;
    } else {
      DeclAttrs one;
      memset(&one, 0, sizeof(one));
      QualType t = type;
      unsigned value;
      actOnAttr(s, DECL_TAG, NULL, false, a, &t, &one, &value);
      if (value)
        one.alignedAttr = value;
      bits = DeclAttrs_tagBits(&one);
    }
    if (!(bits & ~first->u.tag.attrBits))
      continue;
    SourceMgr_reportWarning(
        s->sm,
        a->loc,
        WARN_ATTRIBUTE_AFTER_DEFINITION,
        "attribute declaration must precede definition");
    SourceMgr_reportNote(
        s->sm, first->u.tag.definition->nameRange.start, "previous definition is here");
  }
}

void Sema_processTagDeclarationAttrs(Sema *s, const AttrList *attrs, QualType type, bool forward) {
  Decl *first = TagType_decl(type);
  DeclAttrs a;
  if (first && first->u.tag.definition)
    attrsAfterDefinition(s, attrs, type, first);
  else
    Sema_processTagAttrsAt(s, attrs, type, TAG_ATTRS_DECLARATION, NULL, 0, &a);
  if (QualType_kind(type) != TY_ENUM) {
    const Attr *transparent = AttrList_find(attrs, ATTR_TRANSPARENT_UNION);
    if (transparent)
      Sema_recheckTransparentUnion(s, transparent, type, false, NULL, 0);
  }
  if (!forward || !first || first->u.tag.definition)
    return;
  first->u.tag.attrBits |= DeclAttrs_tagBits(&a);
  if (!definitionTakesForwardAttrs(s))
    return;
  first->packed = first->packed || a.packed;
  if (a.alignedAttr > first->alignedAttr)
    first->alignedAttr = a.alignedAttr;
}

void Sema_takeForwardAttrs(Sema *s, QualType type, DeclAttrs *a) {
  (void)s;
  const Decl *first = TagType_decl(type);
  if (!first)
    return;
  a->packed = a->packed || first->packed;
  // As the macOS targets combine them (see TypeTable_typeAligned()): the largest.
  if (first->alignedAttr > a->alignedAttr)
    a->alignedAttr = first->alignedAttr;
}
