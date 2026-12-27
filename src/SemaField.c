/// \file SemaField.c
/// The members of structures and unions (Clang's HandleField(), CheckFieldDecl(), VerifyBitField()
/// and the anonymous members of BuildAnonymousStructOrUnion()), their completion and layout at the
/// closing brace (ActOnFields()), with Clang 18's diagnostics and recovery. The tags are in
/// SemaTag.c.

#include "SemaExprInternal.h"
#include "SemaTagInternal.h"

#include "StringBuffer.h"
#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

// ---------------------------------------------------------------------------------------------
// Member names

/// \param s The state.
/// \param id A name.
/// \return the member of that name of the record being defined (perhaps of one of its anonymous
///   members), or NULL.
static Decl *lookupMember(Sema *s, const Ident *id) {
  SemaTags *t = &s->tags_;
  UintptrVoidTableEntry *e = UintptrVoidTable_find(&t->index_, (uintptr_t)id);
  if (!e)
    return NULL;
  size_t i = (uintptr_t)e->value - 1;
  if (i < Sema_tagFrame(s)->nameStart)
    return NULL;
  return ((MemberName *)t->names_.data)[i].decl;
}

/// Make \p id a name of the record being defined, that of \p decl.
///
/// \param s The state.
/// \param id The name.
/// \param decl The member.
static void addMemberName(Sema *s, Ident *id, Decl *decl) {
  SemaTags *t = &s->tags_;
  UintptrVoidTableEntry *e = UintptrVoidTable_find(&t->index_, (uintptr_t)id);
  MemberName n = {id, decl, e ? (uintptr_t)e->value : 0};
  size_t i = t->names_.used / sizeof(MemberName);
  GrowableBuffer_append(&t->names_, &n, sizeof(n));
  UintptrVoidTable_set(&t->index_, (uintptr_t)id, (void *)(i + 1));
}

/// Forget the names of the record being defined, making those of the one it is nested in
/// visible again.
///
/// \param s The state.
/// \param start The index of its first name.
static void popMemberNames(Sema *s, size_t start) {
  SemaTags *t = &s->tags_;
  size_t count = t->names_.used / sizeof(MemberName);
  for (size_t i = count; i-- > start;) {
    const MemberName *n = &((const MemberName *)t->names_.data)[i];
    if (n->prev)
      UintptrVoidTable_set(&t->index_, (uintptr_t)n->id, (void *)n->prev);
    else
      UintptrVoidTable_remove(&t->index_, (uintptr_t)n->id);
  }
  t->names_.used = start * sizeof(MemberName);
}

// ---------------------------------------------------------------------------------------------
// Members

void Sema_startRecord(Sema *s, Decl *tag, const TagHead *head) {
  TagFrame f;
  memset(&f, 0, sizeof(f));
  f.tag = tag;
  f.type = QualType_unqualified(tag->type);
  f.kwLoc = head->kwLoc;
  f.memberStart = s->tags_.members_.used / sizeof(RecordMember);
  f.nameStart = s->tags_.names_.used / sizeof(MemberName);
  f.childStart = s->tags_.children_.used / sizeof(Decl *);
  f.packAtOpen = PragmaPack_current(&s->pack);
  f.invalid = tag->invalid;
  Sema_processTagAttrs(s, &head->attrs, tag->type, &f.keywordAttrs);
  Sema_takeForwardAttrs(s, tag->type, &f.keywordAttrs);
  f.keywordTransparent = AttrList_find(&head->attrs, ATTR_TRANSPARENT_UNION);
  Sema_pushTagFrame(s, &f);
}

/// \param s The state.
/// \param t An integer type or a complete enumeration type.
/// \return its width in bits.
static unsigned intWidthOf(Sema *s, QualType t) {
  if (QualType_kind(t) == TY_ENUM)
    t = EnumType_compatibleType(t);
  return TypeTable_intWidth(s->types, QualType_kind(t));
}

/// Check the width of a bit-field as Clang's VerifyBitField() does in C.
///
/// \param s The state.
/// \param d The declarator of the member.
/// \param loc Where the member's diagnostics go.
/// \param type The member's type.
/// \param width The width expression.
/// \return the width, or -1 after an error, which makes the member invalid.
static int verifyBitField(Sema *s, const Declarator *d, SMLoc loc, QualType type, Expr *width) {
  const char *name = d->ident ? d->ident->name->str.data : NULL;
  // Its error was reported, also if it has a value.
  if (Expr_hasFlag(width, EXPR_FLAG_HAS_ERROR))
    return -1;
  if (!QualType_isIntegerType(type)) {
    if (!QualType_isComplete(type) && QualType_kind(type) != TY_FUNCTION) {
      Sema_errorIncomplete(s, loc, type, "field has incomplete type %T", type);
    } else if (name) {
      Sema_error(s, loc, "bit-field '%s' has non-integral type %T", name, type);
    } else {
      Sema_error(s, loc, "anonymous bit-field has non-integral type %T", type);
    }
    return -1;
  }
  ConstValue v;
  ConstStatus status = Sema_checkConstant(s, width, CONST_BIT_WIDTH, &v);
  if (status != CONST_STATUS_ICE && status != CONST_STATUS_FOLDED)
    return -1;
  StringBuffer sb;
  StringBuffer_init(&sb);
  int result = -1;
  Int128 n = ConstValue_int(&v);
  bool isSigned = TypeTable_isSignedInteger(s->types, v.type);
  ConstValue_format(s->types, &v, &sb);
  unsigned typeWidth = intWidthOf(s, type);
  if (Int128_isZero(n) && name) {
    SourceMgr_reportError(s->sm, loc, "named bit-field '%s' has zero width", name);
  } else if (isSigned && Int128_isNegative(n)) {
    if (name)
      SourceMgr_reportError(s->sm, loc, "bit-field '%s' has negative width (%s)", name, sb.data);
    else
      SourceMgr_reportError(s->sm, loc, "anonymous bit-field has negative width (%s)", sb.data);
  } else if (Int128_bitLength(n) > 61) {
    // Clang's limit: the active bits of a size in bits.
    if (name)
      SourceMgr_reportError(s->sm, loc, "bit-field '%s' is too wide (%s bits)", name, sb.data);
    else
      SourceMgr_reportError(s->sm, loc, "anonymous bit-field is too wide (%s bits)", sb.data);
  } else if (n.hi || n.lo > typeWidth) {
    SourceMgr_reportError(
        s->sm,
        loc,
        "width of%s bit-field%s%s%s (%s bits) exceeds the width of its type (%u bit%s)",
        name ? "" : " anonymous",
        name ? " '" : "",
        name ? name : "",
        name ? "'" : "",
        sb.data,
        typeWidth,
        typeWidth == 1 ? "" : "s");
  } else {
    result = (int)n.lo;
  }
  StringBuffer_done(&sb);
  return result;
}

/// The checks of Clang's CheckFieldDecl() on the type of a member before its bit-field: an
/// incomplete element type, an element of an invalid record (silently), then a variably modified
/// type, which is folded as at file scope; the last only of a member that is still valid.
///
/// \param s The state.
/// \param loc Where the member's diagnostics go.
/// \param type The type, replaced by the folded one.
/// \param valid Whether nothing made the member invalid yet.
/// \return whether the member is valid; false after an error.
static bool checkFieldType(Sema *s, SMLoc loc, QualType *type, bool valid) {
  QualType elem = *type;
  while (QualType_kind(elem) == TY_ARRAY)
    elem = ArrayType_element(elem);
  if (QualType_kind(elem) != TY_FUNCTION && !QualType_isComplete(elem)) {
    Sema_errorIncomplete(s, loc, elem, "field has incomplete type %T", elem);
    return false;
  }
  // A member of an invalid record makes its record invalid, silently (Clang's CheckFieldDecl());
  // one of its atomic type does not.
  TypeKind ek = QualType_kind(elem);
  if ((ek == TY_STRUCT || ek == TY_UNION) && RecordType_isInvalid(elem))
    return false;
  if (!valid)
    return false;
  QualType fixed;
  ConstValue bound;
  switch (Sema_foldVariablyModified(s, *type, &fixed, &bound)) {
  case VM_FOLD_NONE:
    return true;
  case VM_FOLD_FOLDED:
    SourceMgr_reportWarning(
        s->sm,
        loc,
        WARN_VLA_FOLDED,
        "variable length array folded to constant array as an extension");
    *type = fixed;
    return true;
  case VM_FOLD_NEGATIVE:
    SourceMgr_reportError(s->sm, loc, "array size is negative");
    return false;
  case VM_FOLD_TOO_LARGE: {
    StringBuffer sb;
    StringBuffer_init(&sb);
    ConstValue_format(s->types, &bound, &sb);
    SourceMgr_reportError(s->sm, loc, "array is too large (%s elements)", sb.data);
    StringBuffer_done(&sb);
    return false;
  }
  case VM_FOLD_NOT_CONSTANT:
  default:
    SourceMgr_reportError(
        s->sm,
        loc,
        "fields must have a constant size: 'variable length array in structure' extension will "
        "never be supported");
    return false;
  }
}

/// Add a member to the record being defined.
///
/// \param s The state.
/// \param decl The member's declaration.
/// \param bitWidth Its width, or -1.
/// \param a What its attributes give.
static void addMember(Sema *s, Decl *decl, int bitWidth, const DeclAttrs *a) {
  RecordMember m;
  memset(&m, 0, sizeof(m));
  m.name = decl->ident ? decl->ident->name : NULL;
  m.type = decl->type;
  m.bitWidth = bitWidth;
  m.alignedAttr = a->alignedAttr;
  m.alignAs = a->alignAs;
  m.packed = a->packed;
  m.decl = decl;
  GrowableBuffer_append(&s->tags_.members_, &m, sizeof(m));
  Sema_addTagChild(s, decl);
  if (decl->invalid)
    Sema_tagFrame(s)->invalid = true;
}

Decl *Sema_actOnField(Sema *s, const DeclSpec *spec, Declarator *d, Expr *bitWidth) {
  DeclSpec ds = *spec;
  SMLoc loc = d->ident ? d->nameRange.start : ds.range.start;
  QualType base = Sema_declSpecToType(s, &ds, loc, &d->invalid);
  QualType type = Sema_typeForDeclarator(s, base, d);
  bool valid = !d->invalid && !ds.invalid;
  // As in Clang, a type with an error in it makes the member an invalid `int`.
  if (Sema_writtenTypeHasError(type)) {
    type = TypeTable_builtin(s->types, TY_INT);
    valid = false;
  }
  Decl *prev = d->ident ? lookupMember(s, d->ident) : NULL;
  valid = checkFieldType(s, loc, &type, valid);
  int width = -1;
  if (bitWidth && valid) {
    width = verifyBitField(s, d, loc, type, bitWidth);
    valid = width >= 0;
  }
  // An invalid member is no bit-field for the checks of its attributes.
  if (!valid)
    bitWidth = NULL;
  if (prev) {
    SourceMgr_reportError(s->sm, loc, "duplicate member '%s'", d->ident->name->str.data);
    SourceMgr_reportNote(s->sm, prev->nameRange.start, "previous declaration is here");
    valid = false;
  }
  if (bitWidth) {
    for (const Attr *a = ds.attrs.first; a && !ds.alignAsDropped; a = a->next) {
      if (a->kind == ATTR_ALIGNAS)
        SourceMgr_reportError(
            s->sm, a->loc, "'_Alignas' attribute cannot be applied to a bit-field");
    }
    ds.alignAsDropped = true;
  }
  DeclAttrs attrs;
  Sema_processDeclAttrs(s, DECL_FIELD, &ds, d, false, &type, &attrs);
  if (!attrs.invalid)
    Sema_checkAlignasUnderalignment(s, &attrs, type);
  SMRange range = {ds.any ? ds.range.start : d->range.start, d->range.end};
  SMRange nameRange = d->ident ? d->nameRange : (SMRange){loc, loc};
  Decl *decl = Decl_create(s->alloc, DECL_FIELD, d->ident, nameRange, range, type);
  Sema_applyDeclAttrs(s, decl, &attrs, d);
  decl->packed = attrs.packed;
  if (!valid)
    decl->invalid = true;
  // As in Clang, an invalid duplicate does not take the name.
  if (d->ident && !(decl->invalid && prev))
    addMemberName(s, d->ident, decl);
  addMember(s, decl, decl->invalid ? -1 : width, &attrs);
  return decl;
}

/// A level of the walk of the members of an anonymous member.
typedef struct AnonLevel {
  /// The record whose members are walked.
  QualType type;
  /// The index of the next member.
  size_t next;
} AnonLevel;

/// Make the names of the members of the anonymous member \p decl names of the record being
/// defined, those of its own anonymous members too, as Clang's
/// InjectAnonymousStructOrUnionMembers() does; one that is already a member's is `member of
/// anonymous struct redeclares 'a'`, with the note `previous declaration is here`.
///
/// \param s The state.
/// \param type The anonymous member's record type, complete.
/// \return false after an error.
static bool injectAnonymousMembers(Sema *s, QualType type) {
  GrowableBuffer stack;
  GrowableBuffer_init(&stack, 8 * sizeof(AnonLevel));
  AnonLevel first = {type, 0};
  GrowableBuffer_append(&stack, &first, sizeof(first));
  bool ok = true;
  while (stack.used) {
    AnonLevel *top = (AnonLevel *)(stack.data + stack.used - sizeof(AnonLevel));
    if (top->next == RecordType_memberCount(top->type)) {
      stack.used -= sizeof(AnonLevel);
      continue;
    }
    QualType owner = top->type;
    const RecordMember *m = RecordType_member(owner, top->next++);
    Decl *member = m->decl;
    if (!m->name) {
      TypeKind k = QualType_kind(m->type);
      if (m->bitWidth < 0 && (k == TY_STRUCT || k == TY_UNION)) {
        AnonLevel inner = {m->type, 0};
        GrowableBuffer_append(&stack, &inner, sizeof(inner));
      }
      continue;
    }
    Ident *id = member->ident;
    Decl *prev = lookupMember(s, id);
    if (prev) {
      SourceMgr_reportError(
          s->sm,
          member->nameRange.start,
          "member of anonymous %s redeclares '%s'",
          TypeKind_tagKeyword(QualType_kind(type)),
          id->name->str.data);
      SourceMgr_reportNote(s->sm, prev->nameRange.start, "previous declaration is here");
      ok = false;
      continue;
    }
    addMemberName(s, id, member);
    ++Sema_tagFrame(s)->injectedNames;
  }
  GrowableBuffer_done(&stack);
  return ok;
}

void Sema_actOnMemberNoDeclarators(Sema *s, const DeclSpec *ds) {
  bool isTag = ds->type == TST_STRUCT || ds->type == TST_UNION || ds->type == TST_ENUM;
  // As Clang's ParsedFreeStandingDeclSpec() in a record, in its order.
  if (isTag && ds->tagDecl->invalid)
    return;
  if (ds->quals & QUAL_RESTRICT)
    SourceMgr_reportError(s->sm, ds->restrictLoc, "restrict requires a pointer or reference");
  if ((ds->type == TST_STRUCT || ds->type == TST_UNION) && !ds->tagDecl->ident &&
      ds->tagDefinition) {
    // An anonymous member (C11 6.7.2.1p13).
    Declarator d;
    memset(&d, 0, sizeof(d));
    d.context = DECLARATOR_MEMBER;
    d.nameRange.start = d.nameRange.end = ds->tagDecl->nameRange.start;
    d.range = ds->range;
    QualType type = Sema_declSpecToType(s, ds, ds->range.start, &d.invalid);
    if (QualType_kind(type) == TY_ATOMIC) {
      QualType record = TypeTable_anonymousAtomic(s->types, AtomicType_valueAsWritten(type));
      type = QualType_withQuals(record, QualType_quals(type));
    }
    DeclAttrs attrs;
    Sema_processDeclAttrs(s, DECL_FIELD, ds, &d, false, &type, &attrs);
    Decl *decl = Decl_create(s->alloc, DECL_FIELD, NULL, d.nameRange, ds->range, type);
    Sema_applyDeclAttrs(s, decl, &attrs, &d);
    decl->packed = attrs.packed;
    if (!injectAnonymousMembers(s, type) || attrs.invalid)
      decl->invalid = true;
    addMember(s, decl, -1, &attrs);
    return;
  }
  // After a type specifier reported as an error, Clang says nothing more. In a record, only an
  // enumeration without a tag declares something (its constants).
  if (ds->type == TST_ERROR && !ds->typeHasError)
    return;
  if (!isTag || ds->tagDecl->ident) {
    SourceMgr_reportWarningWithRange(
        s->sm, ds->range, WARN_NO_DECLARATORS, "declaration does not declare anything");
    return;
  }
  Sema_warnTagDeclSpecifiers(s, ds);
}

// ---------------------------------------------------------------------------------------------
// The closing brace

/// \param d A member.
/// \return where its diagnostics go: its name, or where it would be.
static SMLoc memberLoc(const Decl *d) {
  return d->nameRange.start;
}

/// \param d A member.
/// \return its name for a diagnostic: empty for an unnamed one, as in Clang.
static const char *memberName(const Decl *d) {
  return d->ident ? d->ident->name->str.data : "";
}

/// The checks of Clang's ActOnFields() on each valid member, in order (see Sema_finishRecord()).
///
/// \param s The state.
/// \param f The record's frame.
/// \param members Its members.
/// \param count Their number.
/// \return whether the record has a flexible array member, or a member of a type that has one.
static bool checkMembers(Sema *s, TagFrame *f, RecordMember *members, size_t count) {
  bool isUnion = QualType_kind(f->type) == TY_UNION;
  unsigned named = f->injectedNames;
  bool flexible = false;
  for (size_t i = 0; i < count; ++i) {
    Decl *d = members[i].decl;
    if (d->invalid) {
      f->invalid = true;
      continue;
    }
    bool last = i + 1 == count;
    QualType t = d->type;
    TypeKind k = QualType_kind(t);
    if (k == TY_FUNCTION) {
      SourceMgr_reportError(
          s->sm, memberLoc(d), "field '%s' declared as a function", memberName(d));
      d->invalid = f->invalid = true;
      continue;
    }
    if (k == TY_ARRAY && ArrayType_bound(t) == ARRAY_BOUND_UNKNOWN) {
      if (!isUnion && !last) {
        Sema_error(
            s,
            memberLoc(d),
            "flexible array member '%s' with type %T is not at the end of struct",
            memberName(d),
            t);
        SourceMgr_reportNote(
            s->sm, memberLoc(members[i + 1].decl), "next field declaration is here");
        d->invalid = f->invalid = true;
        continue;
      }
      if (isUnion) {
        SourceMgr_reportError(
            s->sm,
            memberLoc(d),
            "flexible array member '%s' in a union is not allowed",
            memberName(d));
      } else if (named < 1) {
        SourceMgr_reportError(
            s->sm,
            memberLoc(d),
            "flexible array member '%s' not allowed in otherwise empty struct",
            memberName(d));
      }
      flexible = true;
    } else if (Sema_hasFlexibleArray(t)) {
      flexible = true;
      if (!isUnion && !last) {
        Sema_warning(
            s,
            memberLoc(d),
            WARN_VARIABLE_SIZED_TYPE_NOT_AT_END,
            "field '%s' with variable sized type %T not at the end of a struct or class is a GNU "
            "extension",
            memberName(d),
            t);
      } else if (!isUnion) {
        SourceMgr_reportWarning(
            s->sm,
            memberLoc(d),
            WARN_FLEXIBLE_ARRAY_EXTENSION,
            "'%s' may not be nested in a struct due to flexible array member",
            memberName(d));
      }
    }
    if (d->ident)
      ++named;
  }
  return flexible;
}

/// \param m A member of a valid record being completed.
/// \param last Whether it is the last one.
/// \return whether the layout takes it: a flexible array member only last (one in a union that
///   is not last is left out).
static bool layoutTakes(const RecordMember *m, bool last) {
  QualType t = m->type;
  if (QualType_kind(t) == TY_ARRAY && ArrayType_bound(t) == ARRAY_BOUND_UNKNOWN)
    return last;
  return true;
}

void Sema_finishRecord(Sema *s, Decl *tag, const AttrList *attrs) {
  SemaTags *tags = &s->tags_;
  TagFrame *f = Sema_tagFrame(s);
  assert(f->tag == tag && "the record being defined");
  RecordMember *members = (RecordMember *)tags->members_.data + f->memberStart;
  size_t count = tags->members_.used / sizeof(RecordMember) - f->memberStart;
  bool flexible = checkMembers(s, f, members, count);

  DeclAttrs after;
  Sema_processTagAttrsAt(s, attrs, tag->type, TAG_ATTRS_AFTER_BRACE, members, count, &after);
  RecordAttrs ra;
  memset(&ra, 0, sizeof(ra));
  ra.packed = f->keywordAttrs.packed || after.packed;
  ra.alignedAttr = f->keywordAttrs.alignedAttr;
  if (after.alignedAttr)
    ra.alignedAttr = TypeTable_typeAligned(s->types, ra.alignedAttr, after.alignedAttr);
  ra.pragmaPackAtOpen = f->packAtOpen;
  ra.pragmaPackAtClose = PragmaPack_current(&s->pack);

  if (f->keywordAttrs.invalid || after.invalid)
    f->invalid = true;
  if (f->invalid) {
    // As in Clang, an invalid record has size 1 and alignment 1.
    TypeTable_completeInvalidRecord(s->types, tag->type, members, count);
    tag->invalid = true;
  } else {
    RecordMember *laid = count ? xmallocArray(count, sizeof(RecordMember)) : NULL;
    size_t n = 0;
    for (size_t i = 0; i < count; ++i) {
      if (layoutTakes(&members[i], i + 1 == count))
        laid[n++] = members[i];
    }
    TypeTable_completeRecord(s->types, tag->type, laid, n, &ra);
    free(laid);
  }
  tag->packed = ra.packed;
  tag->alignedAttr = ra.alignedAttr;
  Decl *first = TagType_decl(tag->type);
  if (first)
    first->hasFlexibleArray = flexible;

  // An empty record, or one whose members are all unnamed bit-fields (Clang's NonBitFields).
  size_t nonBitFields = 0;
  for (size_t i = 0; i < count; ++i) {
    if (members[i].name || members[i].bitWidth < 0)
      ++nonBitFields;
  }
  if (!nonBitFields) {
    const char *what = TypeKind_tagKeyword(QualType_kind(f->type));
    if (!count) {
      SourceMgr_reportWarning(
          s->sm, f->kwLoc, WARN_EMPTY_STRUCT, "empty %s is a GNU extension", what);
    } else {
      SourceMgr_reportWarning(
          s->sm, f->kwLoc, WARN_EMPTY_STRUCT, "%s without named members is a GNU extension", what);
    }
  }

  if (after.transparentUnion)
    RecordType_setTransparentUnion(tag->type);
  if (f->keywordTransparent)
    Sema_recheckTransparentUnion(s, f->keywordTransparent, tag->type, true, members, count);
  if (first) {
    first->u.tag.attrBits |= DeclAttrs_tagBits(&f->keywordAttrs) | DeclAttrs_tagBits(&after);
    first->u.tag.definition = tag;
  }

  popMemberNames(s, f->nameStart);
  tags->members_.used = f->memberStart * sizeof(RecordMember);
  Sema_setTagChildren(
      s,
      tag,
      (Decl **)tags->children_.data + f->childStart,
      tags->children_.used / sizeof(Decl *) - f->childStart);
  tags->children_.used = f->childStart * sizeof(Decl *);
  Sema_popTagFrame(s);
}
