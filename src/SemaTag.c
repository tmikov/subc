/// \file SemaTag.c
/// The tags of structures, unions and enumerations (Clang's ActOnTag()), the members of
/// structures and unions (its HandleField(), CheckFieldDecl(), VerifyBitField() and the anonymous
/// members of BuildAnonymousStructOrUnion()), their completion and layout at the closing brace
/// (ActOnFields()), and the tentative definitions left at the end of the translation unit, with
/// Clang 18's diagnostics and recovery. Enumerations' constants are in SemaEnum.c.

#include "SemaTagInternal.h"

#include "StringBuffer.h"
#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

/// A name among the members of the records being defined.
typedef struct MemberName {
  /// The name.
  Ident *id;
  /// The member that has it: a member of the record, or of one of its anonymous members.
  Decl *decl;
  /// The value of SemaTags::index_ for \c id before this entry (0 for none).
  uintptr_t prev;
} MemberName;

void Sema_initTags(Sema *s) {
  SemaTags *t = xmalloc(sizeof(SemaTags));
  GrowableBuffer_init(&t->frames_, 8 * sizeof(TagFrame));
  GrowableBuffer_init(&t->members_, 32 * sizeof(RecordMember));
  GrowableBuffer_init(&t->names_, 32 * sizeof(MemberName));
  UintptrVoidTable_init(&t->index_);
  GrowableBuffer_init(&t->enumConsts_, 32 * sizeof(Decl *));
  s->tags_ = t;
}

void Sema_doneTags(Sema *s) {
  SemaTags *t = s->tags_;
  GrowableBuffer_done(&t->frames_);
  GrowableBuffer_done(&t->members_);
  GrowableBuffer_done(&t->names_);
  UintptrVoidTable_done(&t->index_);
  GrowableBuffer_done(&t->enumConsts_);
  free(t);
  s->tags_ = NULL;
}

TagFrame *SemaTags_top(Sema *s) {
  GrowableBuffer *gb = &s->tags_->frames_;
  assert(gb->used >= sizeof(TagFrame) && "a definition is being parsed");
  return (TagFrame *)(gb->data + gb->used - sizeof(TagFrame));
}

void SemaTags_push(Sema *s, const TagFrame *frame) {
  GrowableBuffer_append(&s->tags_->frames_, frame, sizeof(*frame));
}

void SemaTags_pop(Sema *s) {
  s->tags_->frames_.used -= sizeof(TagFrame);
}

/// \param s The state.
/// \param t A structure, union or enumeration type.
/// \return the declaration of its definition being parsed, or NULL if it is not being defined.
static Decl *beingDefined(Sema *s, QualType t) {
  GrowableBuffer *gb = &s->tags_->frames_;
  size_t count = gb->used / sizeof(TagFrame);
  for (size_t i = count; i-- > 0;) {
    const TagFrame *f = &((const TagFrame *)gb->data)[i];
    if (QualType_isSame(f->type, QualType_unqualified(t)))
      return f->tag;
  }
  return NULL;
}

void Sema_noteIncompleteType(Sema *s, QualType t) {
  while (QualType_kind(t) == TY_ARRAY)
    t = ArrayType_element(t);
  TypeKind k = QualType_kind(t);
  if ((k != TY_STRUCT && k != TY_UNION && k != TY_ENUM) || QualType_isComplete(t))
    return;
  Decl *tag = TagType_decl(t);
  if (!tag)
    return;
  StringBuffer sb;
  StringBuffer_init(&sb);
  QualType_printQuoted(tag->type, &sb);
  Decl *def = beingDefined(s, t);
  if (def) {
    SourceMgr_reportNote(
        s->sm,
        def->nameRange.start,
        "definition of %s is not complete until the closing '}'",
        sb.data);
  } else {
    SourceMgr_reportNote(s->sm, tag->nameRange.start, "forward declaration of %s", sb.data);
  }
  StringBuffer_done(&sb);
}

bool Sema_hasFlexibleArray(QualType t) {
  TypeKind k = QualType_kind(t);
  if ((k != TY_STRUCT && k != TY_UNION) || !QualType_isComplete(t))
    return false;
  const Decl *tag = TagType_decl(t);
  return tag && tag->hasFlexibleArray;
}

// ---------------------------------------------------------------------------------------------
// Tags

/// \param kw KW_struct, KW_union or KW_enum.
/// \return the kind of type it makes.
static TypeKind kindOfKeyword(Keyword kw) {
  return kw == KW_struct ? TY_STRUCT : kw == KW_union ? TY_UNION : TY_ENUM;
}

/// \param tag A tag's declaration.
/// \return the declaration of its definition, among it and the earlier declarations of its
///   tag; NULL if it has none.
static Decl *definitionOf(Decl *tag) {
  for (Decl *p = tag; p; p = p->prev) {
    if (p->definition == DEF_FULL)
      return p;
  }
  return NULL;
}

/// Report an error named after the tag of \p head, with a note at \p prevLoc.
///
/// \param s The state.
/// \param head The head.
/// \param format The error, with one `%s` for the tag.
/// \param note The note.
/// \param prevLoc Where the note goes.
static void
tagError(Sema *s, const TagHead *head, const char *format, const char *note, SMLoc prevLoc) {
  SourceMgr_reportError(s->sm, head->nameRange.start, format, head->name->name->str.data);
  SourceMgr_reportNote(s->sm, prevLoc, "%s", note);
}

/// The redeclaration of an enumeration, as Clang's CheckEnumRedeclaration() checks it in C: two
/// fixed underlying types must be the same, and both or neither must be fixed.
///
/// \param s The state.
/// \param head The head of the redeclaration.
/// \param fixedType Its fixed underlying type, checked.
/// \param prev The earlier declaration of the enumeration.
/// \return false after an error.
static bool
checkEnumRedeclaration(Sema *s, const TagHead *head, QualType fixedType, const Decl *prev) {
  bool prevFixed = EnumType_isFixed(prev->type);
  if (head->fixed && prevFixed) {
    QualType old = EnumType_fixedType(prev->type);
    if (QualType_isSame(QualType_unqualified(fixedType), old))
      return true;
    StringBuffer now, was;
    StringBuffer_init(&now);
    StringBuffer_init(&was);
    QualType_printQuoted(fixedType, &now);
    QualType_printQuoted(old, &was);
    SourceMgr_reportError(
        s->sm,
        head->nameRange.start,
        "enumeration redeclared with different underlying type %s (was %s)",
        now.data,
        was.data);
    StringBuffer_done(&now);
    StringBuffer_done(&was);
  } else if (head->fixed != prevFixed) {
    SourceMgr_reportError(
        s->sm,
        head->nameRange.start,
        "enumeration previously declared with %sfixed underlying type",
        prevFixed ? "" : "non");
  } else {
    return true;
  }
  SourceMgr_reportNote(s->sm, prev->nameRange.start, "previous declaration is here");
  return false;
}

/// The extension Clang gives a reference to, or a declaration of, an enumeration without a fixed
/// underlying type: `ISO C forbids forward references to 'enum' types`, or after a definition
/// `redeclaration of already-defined enum 'E' is a GNU extension` with the note `previous
/// definition is here`.
///
/// \param s The state.
/// \param head The head.
/// \param prev The earlier declaration of the enumeration, or NULL.
static void warnForwardEnum(Sema *s, const TagHead *head, Decl *prev) {
  Decl *def = prev ? definitionOf(prev) : NULL;
  if (!def) {
    SourceMgr_reportWarning(
        s->sm,
        head->nameRange.start,
        WARN_FORWARD_REF_ENUM,
        "ISO C forbids forward references to 'enum' types");
    return;
  }
  DiagnosticInfo note = {
      .kind = DIAG_KIND_NOTE,
      .message = "previous definition is here",
      .primaryLoc = def->nameRange.start};
  StringBuffer sb;
  StringBuffer_init(&sb);
  StringBuffer_sprintf(
      &sb,
      "redeclaration of already-defined enum '%s' is a GNU extension",
      head->name->name->str.data);
  DiagnosticInfo info = {
      .kind = DIAG_KIND_WARNING,
      .warningId = WARN_FORWARD_REF_ENUM,
      .message = sb.data,
      .primaryLoc = head->nameRange.start};
  DiagnosticInfo_addNote(&info, &note);
  SourceMgr_reportDiagnostic(s->sm, &info);
  StringBuffer_done(&sb);
}

/// \param s The state.
/// \param loc A location.
/// \return \p loc as Clang prints the place of an anonymous tag, `file:line:column`, in the
///   compilation's arena; NULL if it has no place.
static const char *tagWhere(Sema *s, SMLoc loc) {
  SourceBufferLineInfo info;
  SMLoc fileLoc = SourceMgr_getFileLoc(s->sm, loc);
  if (!SourceMgr_getLineInfo(s->sm, fileLoc, &info))
    return NULL;
  StringBuffer text;
  StringBuffer_init(&text);
  StringBuffer_sprintf(
      &text,
      "%s:%zu:%zu",
      info.logicalFileName ? info.logicalFileName->str.data : "",
      info.logicalLineNo,
      (size_t)(fileLoc - info.lineContents.data) + 1);
  char *where = BumpAlloc_alloc(s->alloc, text.length + 1);
  memcpy(where, text.data, text.length + 1);
  StringBuffer_done(&text);
  return where;
}

/// \param s The state.
/// \param kind TY_STRUCT, TY_UNION or TY_ENUM.
/// \param fixedType The fixed underlying type of an enumeration, checked; a NULL type for none.
/// \param name The tag, or NULL.
/// \param loc Where an anonymous tag is declared.
/// \return a new type for the tag.
static QualType newTagType(Sema *s, TypeKind kind, QualType fixedType, Ident *name, SMLoc loc) {
  const UniqString *tag = name ? name->name : NULL;
  QualType t;
  if (kind != TY_ENUM)
    t = TypeTable_newRecord(s->types, kind == TY_UNION, tag);
  else if (fixedType.type)
    t = TypeTable_newFixedEnum(s->types, tag, fixedType);
  else
    t = TypeTable_newEnum(s->types, tag);
  if (!name) {
    const char *where = tagWhere(s, loc);
    if (where)
      TagType_setWhere(t, where);
  }
  return t;
}

/// The check of Clang's CheckEnumUnderlyingType(): an integer type (but an enumeration), else
/// `non-integral type 'T' is an invalid underlying type`.
///
/// \param s The state.
/// \param head A head with a fixed underlying type.
/// \return the type, or `int` after the error.
static QualType checkUnderlyingType(Sema *s, const TagHead *head) {
  TypeKind k = QualType_kind(head->fixedType);
  if (k >= TY_BOOL && k <= TY_UINT128)
    return head->fixedType;
  StringBuffer sb;
  StringBuffer_init(&sb);
  QualType_printQuoted(head->fixedType, &sb);
  SourceMgr_reportError(
      s->sm, head->fixedLoc, "non-integral type %s is an invalid underlying type", sb.data);
  StringBuffer_done(&sb);
  return TypeTable_builtin(s->types, TY_INT);
}

/// Append a tag's type for a diagnostic as Clang quotes the canonical type of a tag declared in
/// a prototype: an anonymous one is `'enum (unnamed at t.c:1:8)'`.
///
/// \param s The state.
/// \param type The tag's type.
/// \param loc Where the tag is declared.
/// \param out Receives the text.
static void appendTagTypeQuoted(Sema *s, QualType type, SMLoc loc, StringBuffer *out) {
  const char *where = TagType_tag(type) ? NULL : tagWhere(s, loc);
  if (!where) {
    QualType_printQuoted(type, out);
    return;
  }
  TypeKind k = QualType_kind(type);
  StringBuffer_append(out, k == TY_ENUM ? "'enum" : k == TY_UNION ? "'union" : "'struct");
  StringBuffer_append(out, " (unnamed at ");
  StringBuffer_append(out, where);
  StringBuffer_append(out, ")'");
}

Decl *Sema_actOnTag(Sema *s, const TagHead *head) {
  TypeKind kind = kindOfKeyword(head->keyword);
  QualType fixedType = head->fixed ? checkUnderlyingType(s, head) : (QualType){NULL, 0};
  Ident *name = head->name;
  bool invalid = false;
  Decl *prev = NULL;
  if (name) {
    prev = head->use == TAG_REFERENCE ? Scope_lookup(name, NS_TAG)
                                      : Scope_lookupCurrent(&s->scopes, name, NS_TAG);
  }
  if (prev) {
    TypeKind prevKind = QualType_kind(prev->type);
    if (prevKind != kind) {
      SourceMgr_reportError(
          s->sm,
          head->kwLoc,
          "use of '%s' with tag type that does not match previous declaration",
          name->name->str.data);
      SourceMgr_reportNote(s->sm, prev->nameRange.start, "previous use is here");
      if (prevKind != TY_ENUM && kind != TY_ENUM) {
        kind = prevKind;
      } else {
        // A new anonymous tag, so that the earlier one stays as it is.
        name = NULL;
        prev = NULL;
        invalid = true;
      }
    }
  }
  if (prev && kind == TY_ENUM) {
    if (head->use == TAG_REFERENCE)
      return prev;
    if (!checkEnumRedeclaration(s, head, fixedType, prev))
      return head->use == TAG_DECLARATION ? prev : NULL;
  }
  if (prev && head->use == TAG_REFERENCE)
    return prev;
  if (prev && head->use == TAG_DEFINITION) {
    Decl *nested = beingDefined(s, prev->type);
    Decl *def = nested ? NULL : definitionOf(prev);
    if (nested || def) {
      if (nested) {
        tagError(
            s,
            head,
            "nested redefinition of '%s'",
            "previous definition is here",
            prev->nameRange.start);
      } else {
        tagError(
            s, head, "redefinition of '%s'", "previous definition is here", def->nameRange.start);
      }
      name = NULL;
      prev = NULL;
      invalid = true;
    }
  }
  if (kind == TY_ENUM && head->use != TAG_DEFINITION && !invalid && !head->fixed)
    warnForwardEnum(s, head, prev);

  // An anonymous tag made in recovery is where the tag was written, as in Clang.
  SMRange nameRange = head->name ? head->nameRange : (SMRange){head->kwLoc, head->kwLoc};
  SMRange range = {head->kwLoc, nameRange.end};
  QualType type = prev ? prev->type : newTagType(s, kind, fixedType, name, nameRange.start);
  Decl *d = Decl_create(s->alloc, DECL_TAG, name, nameRange, range, type);
  d->invalid = invalid;
  if (head->use == TAG_DEFINITION)
    d->definition = DEF_FULL;
  if (prev) {
    d->prev = prev;
    d->first = prev->first;
  }
  if (!TagType_decl(type))
    TagType_setDecl(type, d);
  if ((name || kind == TY_ENUM) && !prev && Scope_currentKind(&s->scopes) == SCOPE_PROTOTYPE) {
    StringBuffer sb;
    StringBuffer_init(&sb);
    appendTagTypeQuoted(s, type, nameRange.start, &sb);
    SourceMgr_reportWarning(
        s->sm,
        nameRange.start,
        WARN_DECL_IN_PARAM_LIST,
        "declaration of %s will not be visible outside of this function",
        sb.data);
    StringBuffer_done(&sb);
  }
  if (name)
    Scope_declare(&s->scopes, d, NS_TAG);
  else
    Scope_recordHidden(&s->scopes, d);
  // Those of a definition are taken when its body starts.
  if (head->use != TAG_DEFINITION && head->attrs.first) {
    DeclAttrs attrs;
    Sema_processTagAttrs(s, &head->attrs, type, &attrs);
    if (kind == TY_ENUM && EnumType_isFixed(type) && attrs.alignedAttr)
      TypeTable_alignFixedEnum(s->types, type, attrs.alignedAttr);
  }
  return d;
}

// ---------------------------------------------------------------------------------------------
// Member names

/// \param s The state.
/// \param id A name.
/// \return the member of that name of the record being defined (perhaps of one of its anonymous
///   members), or NULL.
static Decl *lookupMember(Sema *s, const Ident *id) {
  SemaTags *t = s->tags_;
  UintptrVoidTableEntry *e = UintptrVoidTable_find(&t->index_, (uintptr_t)id);
  if (!e)
    return NULL;
  size_t i = (uintptr_t)e->value - 1;
  if (i < SemaTags_top(s)->nameStart)
    return NULL;
  return ((MemberName *)t->names_.data)[i].decl;
}

/// Make \p id a name of the record being defined, that of \p decl.
///
/// \param s The state.
/// \param id The name.
/// \param decl The member.
static void addMemberName(Sema *s, Ident *id, Decl *decl) {
  SemaTags *t = s->tags_;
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
  SemaTags *t = s->tags_;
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
  f.memberStart = s->tags_->members_.used / sizeof(RecordMember);
  f.nameStart = s->tags_->names_.used / sizeof(MemberName);
  f.packAtOpen = PragmaPack_current(&s->pack);
  f.invalid = tag->invalid;
  Sema_processTagAttrs(s, &head->attrs, tag->type, &f.keywordAttrs);
  SemaTags_push(s, &f);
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
  StringBuffer sb;
  StringBuffer_init(&sb);
  int result = -1;
  if (!QualType_isIntegerType(type)) {
    QualType_printQuoted(type, &sb);
    if (!QualType_isComplete(type) && QualType_kind(type) != TY_FUNCTION) {
      SourceMgr_reportError(s->sm, loc, "field has incomplete type %s", sb.data);
      Sema_noteIncompleteType(s, type);
    } else if (name) {
      SourceMgr_reportError(s->sm, loc, "bit-field '%s' has non-integral type %s", name, sb.data);
    } else {
      SourceMgr_reportError(s->sm, loc, "anonymous bit-field has non-integral type %s", sb.data);
    }
    StringBuffer_done(&sb);
    return -1;
  }
  ConstValue v;
  ConstStatus status = Sema_checkConstant(s, width, CONST_BIT_WIDTH, &v);
  if (status != CONST_STATUS_ICE && status != CONST_STATUS_FOLDED) {
    StringBuffer_done(&sb);
    return -1;
  }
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
/// type, which is folded as at file scope.
///
/// \param s The state.
/// \param loc Where the member's diagnostics go.
/// \param type The type, replaced by the folded one.
/// \return false after an error, which makes the member invalid.
static bool checkFieldType(Sema *s, SMLoc loc, QualType *type) {
  QualType elem = *type;
  while (QualType_kind(elem) == TY_ARRAY)
    elem = ArrayType_element(elem);
  if (QualType_kind(elem) != TY_FUNCTION && !QualType_isComplete(elem)) {
    StringBuffer sb;
    StringBuffer_init(&sb);
    QualType_printQuoted(elem, &sb);
    SourceMgr_reportError(s->sm, loc, "field has incomplete type %s", sb.data);
    StringBuffer_done(&sb);
    Sema_noteIncompleteType(s, elem);
    return false;
  }
  // A member of an invalid record makes its record invalid, silently (Clang's CheckFieldDecl()).
  TypeKind ek = QualType_kind(elem);
  if ((ek == TY_STRUCT || ek == TY_UNION) && RecordType_isInvalid(elem))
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
  GrowableBuffer_append(&s->tags_->members_, &m, sizeof(m));
  if (decl->invalid)
    SemaTags_top(s)->invalid = true;
}

Decl *Sema_actOnField(Sema *s, const DeclSpec *spec, Declarator *d, Expr *bitWidth) {
  DeclSpec ds = *spec;
  SMLoc loc = d->ident ? d->nameRange.start : ds.range.start;
  QualType type = Sema_typeForDeclarator(s, Sema_declSpecToType(s, &ds, loc), d);
  bool invalid = d->invalid || ds.invalid;
  Decl *prev = d->ident ? lookupMember(s, d->ident) : NULL;
  if (!checkFieldType(s, loc, &type))
    invalid = true;
  int width = -1;
  if (bitWidth && !invalid) {
    width = verifyBitField(s, d, loc, type, bitWidth);
    if (width < 0)
      invalid = true;
  }
  if (prev) {
    SourceMgr_reportError(s->sm, loc, "duplicate member '%s'", d->ident->name->str.data);
    SourceMgr_reportNote(s->sm, prev->nameRange.start, "previous declaration is here");
    invalid = true;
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
  if (!invalid && !attrs.invalid)
    Sema_checkAlignasUnderalignment(s, &attrs, type);
  SMRange range = {ds.any ? ds.range.start : d->range.start, d->range.end};
  SMRange nameRange = d->ident ? d->nameRange : (SMRange){loc, loc};
  Decl *decl = Decl_create(s->alloc, DECL_FIELD, d->ident, nameRange, range, type);
  Sema_applyDeclAttrs(decl, &attrs, d);
  decl->packed = attrs.packed;
  if (invalid)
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
          QualType_kind(type) == TY_UNION ? "union" : "struct",
          id->name->str.data);
      SourceMgr_reportNote(s->sm, prev->nameRange.start, "previous declaration is here");
      ok = false;
      continue;
    }
    addMemberName(s, id, member);
    ++SemaTags_top(s)->injectedNames;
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
    QualType type = Sema_declSpecToType(s, ds, ds->range.start);
    DeclAttrs attrs;
    Sema_processDeclAttrs(s, DECL_FIELD, ds, &d, false, &type, &attrs);
    Decl *decl = Decl_create(s->alloc, DECL_FIELD, NULL, d.nameRange, ds->range, type);
    Sema_applyDeclAttrs(decl, &attrs, &d);
    decl->packed = attrs.packed;
    if (!injectAnonymousMembers(s, type) || attrs.invalid)
      decl->invalid = true;
    addMember(s, decl, -1, &attrs);
    return;
  }
  // After a type specifier reported as an error, Clang says nothing more. In a record, only an
  // enumeration without a tag declares something (its constants).
  if (ds->type == TST_ERROR)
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
      StringBuffer sb;
      StringBuffer_init(&sb);
      QualType_printQuoted(t, &sb);
      if (!isUnion && !last) {
        SourceMgr_reportError(
            s->sm,
            memberLoc(d),
            "flexible array member '%s' with type %s is not at the end of struct",
            memberName(d),
            sb.data);
        SourceMgr_reportNote(
            s->sm, memberLoc(members[i + 1].decl), "next field declaration is here");
        StringBuffer_done(&sb);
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
      StringBuffer_done(&sb);
      flexible = true;
    } else if (Sema_hasFlexibleArray(t)) {
      flexible = true;
      if (!isUnion && !last) {
        StringBuffer sb;
        StringBuffer_init(&sb);
        QualType_printQuoted(t, &sb);
        SourceMgr_reportWarning(
            s->sm,
            memberLoc(d),
            WARN_VARIABLE_SIZED_TYPE_NOT_AT_END,
            "field '%s' with variable sized type %s not at the end of a struct or class is a GNU "
            "extension",
            memberName(d),
            sb.data);
        StringBuffer_done(&sb);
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
  SemaTags *tags = s->tags_;
  TagFrame *f = SemaTags_top(s);
  assert(f->tag == tag && "the record being defined");
  RecordMember *members = (RecordMember *)tags->members_.data + f->memberStart;
  size_t count = tags->members_.used / sizeof(RecordMember) - f->memberStart;
  bool flexible = checkMembers(s, f, members, count);

  DeclAttrs after;
  Sema_processTagAttrs(s, attrs, tag->type, &after);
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
    const char *what = QualType_kind(f->type) == TY_UNION ? "union" : "struct";
    if (!count) {
      SourceMgr_reportWarning(
          s->sm, f->kwLoc, WARN_EMPTY_STRUCT, "empty %s is a GNU extension", what);
    } else {
      SourceMgr_reportWarning(
          s->sm, f->kwLoc, WARN_EMPTY_STRUCT, "%s without named members is a GNU extension", what);
    }
  }

  popMemberNames(s, f->nameStart);
  tags->members_.used = f->memberStart * sizeof(RecordMember);
  SemaTags_pop(s);
}

// ---------------------------------------------------------------------------------------------
// The end of the translation unit

/// The state of an object at the end of the translation unit, by its first declaration: bits.
enum {
  /// One of its declarations is a definition.
  TENTATIVE_DEFINED = 1,
  /// A tentative definition of it was seen (walking the declarations backwards): the earlier
  /// ones do not act as its definition.
  TENTATIVE_SEEN = 2,
};

void Sema_actOnEndOfTranslationUnit(Sema *s) {
  size_t count = Scope_fileDeclCount(&s->scopes);
  // Linear: the state of each object, keyed by its first declaration.
  UintptrVoidTable state;
  UintptrVoidTable_init(&state);
  for (size_t i = 0; i < count; ++i) {
    const Decl *d = Scope_fileDecl(&s->scopes, i);
    if (d->kind == DECL_VAR && d->definition == DEF_FULL)
      UintptrVoidTable_set(&state, (uintptr_t)d->first, (void *)(uintptr_t)TENTATIVE_DEFINED);
  }
  // The last tentative definition of each object without a definition acts as one: found
  // backwards, checked in order.
  GrowableBuffer acting;
  GrowableBuffer_init(&acting, 16 * sizeof(Decl *));
  for (size_t i = count; i-- > 0;) {
    Decl *d = Scope_fileDecl(&s->scopes, i);
    if (d->kind != DECL_VAR || d->definition != DEF_TENTATIVE)
      continue;
    UintptrVoidTableEntry *e = UintptrVoidTable_find(&state, (uintptr_t)d->first);
    uintptr_t bits = e ? (uintptr_t)e->value : 0;
    UintptrVoidTable_set(&state, (uintptr_t)d->first, (void *)(bits | TENTATIVE_SEEN));
    if (!bits && !d->invalid)
      GrowableBuffer_append(&acting, &d, sizeof(d));
  }
  UintptrVoidTable_done(&state);
  for (size_t i = acting.used / sizeof(Decl *); i-- > 0;) {
    Decl *d = ((Decl **)acting.data)[i];
    QualType t = d->type;
    if (QualType_kind(t) == TY_ARRAY && ArrayType_bound(t) == ARRAY_BOUND_UNKNOWN) {
      SourceMgr_reportWarning(
          s->sm,
          d->nameRange.start,
          WARN_TENTATIVE_INCOMPLETE_ARRAY,
          "tentative array definition assumed to have one element");
      d->type = TypeTable_array(s->types, ArrayType_element(t), ARRAY_BOUND_CONSTANT, 1, NULL);
      continue;
    }
    if (QualType_isComplete(t))
      continue;
    d->invalid = true;
    // The type of an invalid tag (a recovery) was reported already.
    TypeKind k = QualType_kind(t);
    if ((k == TY_STRUCT || k == TY_UNION || k == TY_ENUM) && TagType_decl(t) &&
        TagType_decl(t)->invalid)
      continue;
    StringBuffer sb;
    StringBuffer_init(&sb);
    QualType_printQuoted(t, &sb);
    SourceMgr_reportError(
        s->sm,
        d->nameRange.start,
        "tentative definition has type %s that is never completed",
        sb.data);
    StringBuffer_done(&sb);
    Sema_noteIncompleteType(s, t);
  }
  GrowableBuffer_done(&acting);
}
