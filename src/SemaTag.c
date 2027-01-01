/// \file SemaTag.c
/// The tags of structures, unions and enumerations (Clang's ActOnTag()) and the state of their
/// definitions, with Clang 18's diagnostics and recovery. The members of structures and unions are
/// in SemaField.c, the constants of enumerations in SemaEnum.c.

#include "SemaTagInternal.h"

#include "StringBuffer.h"

#include <assert.h>
#include <limits.h>
#include <string.h>

void Sema_initTags(Sema *s) {
  SemaTags *t = &s->tags_;
  GrowableBuffer_init(&t->frames_, 8 * sizeof(TagFrame));
  GrowableBuffer_init(&t->members_, 32 * sizeof(RecordMember));
  GrowableBuffer_init(&t->names_, 32 * sizeof(MemberName));
  UintptrVoidTable_init(&t->index_);
  GrowableBuffer_init(&t->enumConsts_, 32 * sizeof(Decl *));
  GrowableBuffer_init(&t->children_, 32 * sizeof(Decl *));
}

void Sema_doneTags(Sema *s) {
  SemaTags *t = &s->tags_;
  GrowableBuffer_done(&t->frames_);
  GrowableBuffer_done(&t->members_);
  GrowableBuffer_done(&t->names_);
  UintptrVoidTable_done(&t->index_);
  GrowableBuffer_done(&t->enumConsts_);
  GrowableBuffer_done(&t->children_);
}

bool Sema_addTagChild(Sema *s, Decl *d) {
  if (!s->tags_.frames_.used || QualType_kind(Sema_tagFrame(s)->type) == TY_ENUM)
    return false;
  GrowableBuffer_append(&s->tags_.children_, &d, sizeof(d));
  return true;
}

void Sema_setTagChildren(Sema *s, Decl *tag, Decl *const *children, size_t count) {
  assert(count <= UINT_MAX && "too many children");
  tag->u.tag.children = NULL;
  tag->u.tag.childCount = (unsigned)count;
  if (count) {
    tag->u.tag.children = BumpAlloc_alloc(s->alloc, count * sizeof(Decl *));
    memcpy(tag->u.tag.children, children, count * sizeof(Decl *));
  }
}

TagFrame *Sema_tagFrame(Sema *s) {
  GrowableBuffer *gb = &s->tags_.frames_;
  assert(gb->used >= sizeof(TagFrame) && "a definition is being parsed");
  return (TagFrame *)(gb->data + gb->used - sizeof(TagFrame));
}

void Sema_pushTagFrame(Sema *s, const TagFrame *frame) {
  GrowableBuffer_append(&s->tags_.frames_, frame, sizeof(*frame));
}

void Sema_popTagFrame(Sema *s) {
  s->tags_.frames_.used -= sizeof(TagFrame);
}

/// \param s The state.
/// \param t A structure, union or enumeration type.
/// \return the frame of its definition being parsed, or NULL if it is not being defined.
static const TagFrame *beingDefined(Sema *s, QualType t) {
  GrowableBuffer *gb = &s->tags_.frames_;
  size_t count = gb->used / sizeof(TagFrame);
  for (size_t i = count; i-- > 0;) {
    const TagFrame *f = &((const TagFrame *)gb->data)[i];
    if (QualType_isSame(f->type, QualType_unqualified(t)))
      return f;
  }
  return NULL;
}

/// \param t A type.
/// \return what makes it incomplete, if it is: the element of an array, the value of an atomic
/// type.
static QualType incompletePart(QualType t) {
  while (QualType_kind(t) == TY_ARRAY)
    t = ArrayType_element(t);
  return QualType_valueType(t);
}

bool Sema_isIncompleteReported(Sema *s, QualType t) {
  t = incompletePart(t);
  const TagFrame *f = beingDefined(s, t);
  if (f)
    return f->invalid;
  TypeKind k = QualType_kind(t);
  const Decl *tag = k == TY_STRUCT || k == TY_UNION || k == TY_ENUM ? TagType_decl(t) : NULL;
  return tag && tag->invalid;
}

bool Sema_makeIncompleteTypeNote(Sema *s, QualType t, StringBuffer *text, DiagnosticInfo *note) {
  t = incompletePart(t);
  TypeKind k = QualType_kind(t);
  if ((k != TY_STRUCT && k != TY_UNION && k != TY_ENUM) || QualType_isComplete(t))
    return false;
  Decl *tag = TagType_decl(t);
  if (!tag)
    return false;
  const TagFrame *f = beingDefined(s, t);
  const Decl *def = f ? f->tag : NULL;
  StringBuffer_append(text, def ? "definition of " : "forward declaration of ");
  QualType_printQuoted(tag->type, text);
  if (def)
    StringBuffer_append(text, " is not complete until the closing '}'");
  memset(note, 0, sizeof(*note));
  note->kind = DIAG_KIND_NOTE;
  note->message = text->data;
  note->primaryLoc = def ? def->nameRange.start : tag->nameRange.start;
  return true;
}

void Sema_noteIncompleteType(Sema *s, QualType t) {
  StringBuffer text;
  StringBuffer_init(&text);
  DiagnosticInfo note;
  if (Sema_makeIncompleteTypeNote(s, t, &text, &note))
    SourceMgr_reportDiagnostic(s->sm, &note);
  StringBuffer_done(&text);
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
    Sema_error(
        s,
        head->nameRange.start,
        "enumeration redeclared with different underlying type %T (was %T)",
        fixedType,
        old);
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
/// \return the type without its qualifiers, or `int` after the error.
static QualType checkUnderlyingType(Sema *s, const TagHead *head) {
  TypeKind k = QualType_kind(head->fixedType);
  if (k >= TY_BOOL && k <= TY_UINT128)
    return QualType_unqualified(head->fixedType);
  Sema_error(
      s, head->fixedLoc, "non-integral type %T is an invalid underlying type", head->fixedType);
  return TypeTable_builtin(s->types, TY_INT);
}

/// Append a tag's type for a diagnostic as Clang quotes the canonical type of a tag declared in
/// a prototype: an anonymous one is `'enum (unnamed at t.c:1:8)'`.
///
/// \param s The state.
/// \param type The tag's type.
/// \param loc Where the tag is declared.
/// \param word What Clang calls one without a tag: `unnamed`, or `anonymous`.
/// \param out Receives the text.
static void
appendTagTypeQuoted(Sema *s, QualType type, SMLoc loc, const char *word, StringBuffer *out) {
  const char *where = TagType_tag(type) ? NULL : tagWhere(s, loc);
  if (!where) {
    QualType_printQuoted(type, out);
    return;
  }
  TypeKind k = QualType_kind(type);
  StringBuffer_pushBack(out, '\'');
  StringBuffer_append(out, TypeKind_tagKeyword(k));
  StringBuffer_appendSprintf(out, " (%s at %s)'", word, where);
}

void Sema_appendTagName(Sema *s, const Decl *tag, bool isAnonymousMember, StringBuffer *out) {
  const UniqString *name = tag->ident ? tag->ident->name : TagType_typedefName(tag->type);
  if (name) {
    StringBuffer_appendSprintf(out, "'%s'", name->str.data);
    return;
  }
  const char *word = isAnonymousMember ? "anonymous" : "unnamed";
  appendTagTypeQuoted(s, tag->type, tag->nameRange.start, word, out);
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
  if (prev && head->use == TAG_REFERENCE) {
    // A structure or union takes the attributes as a declaration does (an enumeration returned
    // above, ignoring them, as in Clang).
    // Clang makes a declaration of the scope of such a reference, which alone has them; there is
    // none here: issue 01a2ca68-dd69.
    DeclAttrs attrs;
    if (head->attrs.first)
      Sema_processTagDeclarationAttrs(
          s, &head->attrs, prev->type, !QualType_isComplete(prev->type), &attrs);
    return prev;
  }
  if (prev && head->use == TAG_DEFINITION) {
    bool nested = beingDefined(s, prev->type) != NULL;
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
  ScopeKind scope = Scope_currentKind(&s->scopes);
  bool isParameterScope =
      scope == SCOPE_PROTOTYPE || scope == SCOPE_TYPE_PROTOTYPE || scope == SCOPE_DECLARATION_LIST;
  if ((name || kind == TY_ENUM) && !prev && isParameterScope) {
    StringBuffer sb;
    StringBuffer_init(&sb);
    appendTagTypeQuoted(s, type, nameRange.start, "unnamed", &sb);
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
  // C has no scope for members: a tag declared in a member's type is declared where the record
  // is, and is one of the record's children (but not in the parameters of a declared function,
  // where Clang has only the structures and unions without a name in its tree).
  bool isMoved = scope == SCOPE_PROTOTYPE && (name || kind == TY_ENUM);
  if (!isMoved && !Sema_addTagChild(s, d))
    Scope_listTag(&s->scopes, d);
  // Those of a definition are taken when its body starts.
  if (head->use == TAG_DEFINITION)
    return d;
  if (head->attrs.first) {
    Decl *first = TagType_decl(type);
    DeclAttrs attrs;
    if (kind == TY_ENUM && EnumType_isFixed(type) && !(first && first->u.tag.definition)) {
      Sema_processTagAttrs(s, &head->attrs, type, &attrs);
      if (attrs.alignedAttr)
        TypeTable_alignFixedEnum(s->types, type, attrs.alignedAttr);
      // What the definition then has, which a declaration after it does not report.
      if (first)
        Sema_recordTagAttrs(first, &attrs);
    } else {
      Sema_processTagDeclarationAttrs(
          s, &head->attrs, type, !QualType_isComplete(type) && !invalid, &attrs);
    }
    Sema_applyTagAttrs(s, d, &attrs);
  }
  if (prev)
    Sema_inheritAvailability(s, d, prev);
  return d;
}
