/// \file SemaAttrTag.c
/// The attributes of structures, unions and enumerations: those of their definitions and of their
/// other declarations, and `transparent_union`, also on a typedef of a union, with the checks and
/// the diagnostics of Clang 18. The attributes of the other declarations are SemaAttr.c's.

#include "SemaAttrInternal.h"

#include "xmalloc.h"

#include <stdlib.h>
#include <string.h>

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
    Sema_warnIgnoredAttr(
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

bool Sema_typedefTransparentUnion(Sema *s, const Attr *a, QualType type) {
  if (!QualType_isComplete(type)) {
    Sema_warnIgnoredAttr(s, a, kNotUnionDefinition);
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
    Sema_warnIgnoredAttr(s, a, "'%s' attribute only applies to unions");
    return;
  }
  if (!definition) {
    Sema_warnIgnoredAttr(s, a, kNotUnionDefinition);
    return;
  }
  if (Sema_checkTransparentUnion(s, a, members, count))
    RecordType_setTransparentUnion(tag);
}

// ---------------------------------------------------------------------------------------------
// The attributes of tags

/// \param a An attribute.
/// \return whether it says something of the uses of the tag, so that each declaration of the tag
///   keeps those written on it (see DeclExtra::attrs).
static bool isAvailabilityAttr(const Attr *a) {
  return a->kind == ATTR_DEPRECATED || a->kind == ATTR_UNAVAILABLE;
}

/// Make room in DeclAttrs::kept for those attributes of \p attrs that a tag keeps.
///
/// \param s The state.
/// \param attrs The attributes.
/// \param out What they give, without any so far.
static void startKept(Sema *s, const AttrList *attrs, DeclAttrs *out) {
  size_t count = 0;
  for (const Attr *a = attrs->first; a; a = a->next)
    count += isAvailabilityAttr(a);
  if (count)
    out->kept = BumpAlloc_alloc(s->alloc, count * sizeof(*out->kept));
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
  unsigned on = Sema_attrOn(DECL_TAG, tag);
  AttrOwner owner = {DECL_TAG, on, NULL, NULL, &type};
  startKept(s, attrs, out);
  for (const Attr *a = attrs->first; a; a = a->next) {
    if (a->kind == ATTR_TRANSPARENT_UNION && QualType_kind(tag) == TY_UNION) {
      if (!Sema_checkAttr(s, a, on))
        continue;
      // After the keyword of a definition, Clang checks it once the union is complete (see
      // Sema_recheckTransparentUnion()).
      if (place == TAG_ATTRS_DECLARATION)
        Sema_warnIgnoredAttr(s, a, kNotUnionDefinition);
      else if (place == TAG_ATTRS_HEAD || Sema_checkTransparentUnion(s, a, members, count))
        out->transparentUnion = true;
      continue;
    }
    unsigned value;
    if (Sema_actOnAttr(s, &owner, a, out, &value) && isAvailabilityAttr(a))
      out->kept[out->keptCount++] = a;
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

/// \param a What the attributes of a tag give.
/// \return the TAG_ATTR_* bits of what they give.
static unsigned tagBits(const DeclAttrs *a) {
  return (a->packed ? TAG_ATTR_PACKED : 0) |
      (a->alignedAttr || a->alignHasError ? TAG_ATTR_ALIGNED : 0) |
      (a->deprecated ? TAG_ATTR_DEPRECATED : 0) | (a->unavailable ? TAG_ATTR_UNAVAILABLE : 0) |
      (a->unused ? TAG_ATTR_UNUSED : 0) | (a->mayAlias ? TAG_ATTR_MAY_ALIAS : 0) |
      (a->mode ? TAG_ATTR_MODE : 0) | (a->warnUnusedResult ? TAG_ATTR_WARN_UNUSED_RESULT : 0) |
      (a->flagEnum ? TAG_ATTR_FLAG_ENUM : 0) |
      (a->enumExtensibility ? TAG_ATTR_ENUM_EXTENSIBILITY : 0);
}

void Sema_recordTagAttrs(Decl *first, const DeclAttrs *a) {
  first->u.tag.attrBits |= tagBits(a);
  first->warnUnusedResult = first->warnUnusedResult || a->warnUnusedResult;
  if (a->enumExtensibility)
    first->u.tag.isOpenEnum = a->enumOpen;
}

void Sema_applyTagAttrs(Sema *s, Decl *tag, const DeclAttrs *a) {
  if (!a->keptCount)
    return;
  DeclExtra *extra = Decl_extraForWrite(tag, s->alloc);
  for (size_t i = 0; i < a->keptCount; ++i) {
    const Attr *kept = a->kept[i];
    if (kept->kind == ATTR_DEPRECATED && !tag->deprecated) {
      tag->deprecated = true;
      extra->deprecated = kept;
    } else if (kept->kind == ATTR_UNAVAILABLE && !tag->unavailable) {
      tag->unavailable = true;
      extra->unavailable = kept;
    }
  }
  if (!extra->attrCount) {
    extra->attrs = a->kept;
    extra->attrCount = a->keptCount;
    return;
  }
  // Those after the keyword, then those after the brace.
  size_t count = extra->attrCount + a->keptCount;
  const Attr **all = BumpAlloc_alloc(s->alloc, count * sizeof(*all));
  memcpy(all, extra->attrs, extra->attrCount * sizeof(*all));
  memcpy(all + extra->attrCount, a->kept, a->keptCount * sizeof(*all));
  extra->attrs = all;
  extra->attrCount = count;
}

/// The attributes of a declaration of, or a reference to, a tag after its definition (see
/// Sema_processTagDeclarationAttrs()).
///
/// \param s The state.
/// \param attrs The attributes.
/// \param type The tag's type, complete.
/// \param first The tag's first declaration.
/// \param out Receives what they give the declaration (see Sema_applyTagAttrs()).
static void attrsAfterDefinition(
    Sema *s,
    const AttrList *attrs,
    QualType type,
    const Decl *first,
    DeclAttrs *out) {
  memset(out, 0, sizeof(*out));
  startKept(s, attrs, out);
  bool isEnum = QualType_kind(type) == TY_ENUM;
  unsigned on = Sema_attrOn(DECL_TAG, type);
  for (const Attr *a = attrs->first; a; a = a->next) {
    unsigned bits;
    if (a->kind == ATTR_TRANSPARENT_UNION && QualType_kind(type) == TY_UNION) {
      if (Sema_checkAttr(s, a, on))
        Sema_warnIgnoredAttr(s, a, kNotUnionDefinition);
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
      AttrOwner owner = {DECL_TAG, on, NULL, NULL, &t};
      Sema_actOnAttr(s, &owner, a, &one, &value);
      if (value)
        one.alignedAttr = value;
      bits = tagBits(&one);
    }
    if (!(bits & ~first->u.tag.attrBits)) {
      if (bits && isAvailabilityAttr(a))
        out->kept[out->keptCount++] = a;
      continue;
    }
    // Clang warns about it too: issue 01a2ca68-dd69.
    if (bits == TAG_ATTR_UNAVAILABLE)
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

void Sema_processTagDeclarationAttrs(
    Sema *s,
    const AttrList *attrs,
    QualType type,
    bool forward,
    DeclAttrs *out) {
  Decl *first = TagType_decl(type);
  if (first && first->u.tag.definition)
    attrsAfterDefinition(s, attrs, type, first, out);
  else
    Sema_processTagAttrsAt(s, attrs, type, TAG_ATTRS_DECLARATION, NULL, 0, out);
  if (QualType_kind(type) != TY_ENUM) {
    const Attr *transparent = AttrList_find(attrs, ATTR_TRANSPARENT_UNION);
    if (transparent)
      Sema_recheckTransparentUnion(s, transparent, type, false, NULL, 0);
  }
  if (!forward || !first || first->u.tag.definition)
    return;
  Sema_recordTagAttrs(first, out);
  if (!definitionTakesForwardAttrs(s))
    return;
  first->packed = first->packed || out->packed;
  if (out->alignedAttr > first->alignedAttr)
    first->alignedAttr = out->alignedAttr;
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
