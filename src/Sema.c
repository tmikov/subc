/// \file Sema.c
/// Sema's state, the built-in typedefs, and the declarations of ordinary identifiers at file
/// scope: linkage (C11 6.2.2), composite types (6.2.7), definitions (6.9) and the diagnostics
/// Clang 18 gives for redeclarations.

#include "SemaExprInternal.h"
#include "SemaTagInternal.h"

#include "StringBuffer.h"
#include "xmalloc.h"

#include <assert.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

/// Declare an implicit typedef at file scope.
///
/// \param s The state.
/// \param name Its name.
/// \param type Its typedef type.
static void declareBuiltinTypedef(Sema *s, const char *name, QualType type) {
  const UniqString *str = StringTable_getString(s->strings, StringRef_fromCString(name));
  SMRange none = {NULL, NULL};
  Decl *d = Decl_create(s->alloc, DECL_TYPEDEF, IdentTable_get(s->idents, str), none, none, type);
  d->implicit = true;
  Scope_declare(&s->scopes, d, NS_ORDINARY);
}

void Sema_init(
    Sema *s,
    SourceMgr *sm,
    TypeTable *types,
    IdentTable *idents,
    StringTable *strings,
    BumpAlloc *alloc) {
  s->sm = sm;
  s->types = types;
  s->idents = idents;
  s->strings = strings;
  s->alloc = alloc;
  Scopes_init(&s->scopes);
  Scope_push(&s->scopes, SCOPE_FILE);
  PragmaPack_init(&s->pack, TypeTable_target(types));
  s->unevaluated = 0;
  s->evaluated = false;
  s->deferTypos_ = 0;
  s->openUndeclared_ = 0;
  s->typosCorrected_ = 0;
  GrowableBuffer_init(&s->deferredTypos_, 4 * sizeof(void *));
  GrowableBuffer_init(&s->lateTypos_, 4 * sizeof(void *));
  GrowableBuffer_init(&s->evalFrames_, 64 * sizeof(void *));
  GrowableBuffer_init(&s->evalResults_, 4096);
  GrowableBuffer_init(&s->evalOverflows_, 4 * sizeof(void *));
  DiagRecorder_init(&s->recorder, sm, alloc);
  s->evaluatedNodes = 0;
  s->genericPairsCompared = 0;
  s->initItemsChecked = 0;
  s->compareSteps = 0;
  Sema_initTags(s);
  s->builtinDecls_ = NULL;
  TypeTable_setSizeExprPrinter(types, Expr_printArrayBound, types);
  // Clang declares these first, in this order (`-ast-dump`).
  declareBuiltinTypedef(s, "__int128_t", TypeTable_int128Typedef(types, false));
  declareBuiltinTypedef(s, "__uint128_t", TypeTable_int128Typedef(types, true));
  declareBuiltinTypedef(s, "__builtin_va_list", TypeTable_vaList(types));
}

void Sema_done(Sema *s) {
  Sema_doneTags(s);
  GrowableBuffer_done(&s->evalFrames_);
  GrowableBuffer_done(&s->evalResults_);
  GrowableBuffer_done(&s->evalOverflows_);
  DiagRecorder_done(&s->recorder);
  GrowableBuffer_done(&s->deferredTypos_);
  GrowableBuffer_done(&s->lateTypos_);
  PragmaPack_done(&s->pack);
  Scopes_done(&s->scopes);
  free(s->builtinDecls_);
}

// ---------------------------------------------------------------------------------------------
// Diagnostics

/// Report the note Clang attaches to an error about a redeclaration, at the earlier
/// declaration's name: `previous definition is here` or `previous declaration is here`; for a
/// function sema declared where it was called, `previous implicit declaration is here`, or for a
/// builtin `'f' is a builtin with type 'T'` (unless \p asDefinition). A built-in typedef has no
/// location and gets none, as in Clang.
///
/// \param s The state.
/// \param old The earlier declaration.
/// \param asDefinition Whether to say `definition`.
static void notePrevious(Sema *s, const Decl *old, bool asDefinition) {
  if (old->implicit && !old->nameRange.start)
    return;
  if (old->implicit && !asDefinition) {
    if (Sema_isTableBuiltin(old))
      Sema_noteBuiltinType(s, Decl_name(old), old->nameRange.start, old->type);
    else
      SourceMgr_reportNote(s->sm, old->nameRange.start, "previous implicit declaration is here");
    return;
  }
  SourceMgr_reportNote(
      s->sm,
      old->nameRange.start,
      asDefinition ? "previous definition is here" : "previous declaration is here");
}

/// Report the usual note at an earlier declaration (Clang's getNoteDiagForInvalidRedeclaration):
/// `definition` if it is a definition or a tentative definition.
///
/// \param s The state.
/// \param old The earlier declaration.
static void notePreviousDecl(Sema *s, const Decl *old) {
  notePrevious(s, old, old->definition != DEF_NONE);
}

/// Report an error at \p d's name, naming \p d.
///
/// \param s The state.
/// \param d The declaration.
/// \param format A format with one `%s`, which receives the name.
static void errorNamed(Sema *s, const Decl *d, const char *format) {
  SourceMgr_reportError(s->sm, d->nameRange.start, format, Decl_name(d));
}

/// Append to \p out the text of \p format with its arguments (see Sema_error()).
///
/// \param out Receives the text.
/// \param format The format.
/// \param ap The arguments.
static void formatWithTypes(StringBuffer *out, const char *format, va_list ap) {
  // A type already given in the text gets no `aka` again, as in Clang.
  QualType seen[4];
  unsigned seenCount = 0;
  for (const char *p = format; *p; ++p) {
    if (*p != '%') {
      StringBuffer_pushBack(out, *p);
      continue;
    }
    switch (*++p) {
    case 'T': {
      QualType t = va_arg(ap, QualType);
      bool repeated = false;
      for (unsigned i = 0; i < seenCount && !repeated; ++i)
        repeated = QualType_equals(seen[i], t);
      if (repeated) {
        StringBuffer_pushBack(out, '\'');
        QualType_print(t, out);
        StringBuffer_pushBack(out, '\'');
      } else {
        QualType_printQuoted(t, out);
        if (seenCount < sizeof seen / sizeof seen[0])
          seen[seenCount++] = t;
      }
      break;
    }
    case 's':
      StringBuffer_append(out, va_arg(ap, const char *));
      break;
    case 'd':
      StringBuffer_appendSprintf(out, "%d", va_arg(ap, int));
      break;
    case 'u':
      StringBuffer_appendSprintf(out, "%u", va_arg(ap, unsigned));
      break;
    case 'z':
      assert(p[1] == 'u' && "only %zu");
      ++p;
      StringBuffer_appendSprintf(out, "%zu", va_arg(ap, size_t));
      break;
    case 'l':
      assert(p[1] == 'l' && p[2] == 'u' && "only %llu");
      p += 2;
      StringBuffer_appendSprintf(out, "%llu", va_arg(ap, unsigned long long));
      break;
    case '%':
      StringBuffer_pushBack(out, '%');
      break;
    default:
      assert(false && "an unsupported conversion");
      return;
    }
  }
}

void Sema_error(Sema *s, SMLoc loc, const char *format, ...) {
  if (SourceMgr_isSilenced(s->sm))
    return;
  StringBuffer msg;
  StringBuffer_init(&msg);
  va_list ap;
  va_start(ap, format);
  formatWithTypes(&msg, format, ap);
  va_end(ap);
  SourceMgr_reportError(s->sm, loc, "%s", msg.data);
  StringBuffer_done(&msg);
}

void Sema_note(Sema *s, SMLoc loc, const char *format, ...) {
  if (SourceMgr_isSilenced(s->sm))
    return;
  StringBuffer msg;
  StringBuffer_init(&msg);
  va_list ap;
  va_start(ap, format);
  formatWithTypes(&msg, format, ap);
  va_end(ap);
  SourceMgr_reportNote(s->sm, loc, "%s", msg.data);
  StringBuffer_done(&msg);
}

void Sema_warning(Sema *s, SMLoc loc, WarningID id, const char *format, ...) {
  if (SourceMgr_isSilenced(s->sm))
    return;
  StringBuffer msg;
  StringBuffer_init(&msg);
  va_list ap;
  va_start(ap, format);
  formatWithTypes(&msg, format, ap);
  va_end(ap);
  SourceMgr_reportWarning(s->sm, loc, id, "%s", msg.data);
  StringBuffer_done(&msg);
}

bool Sema_checkBlocks(Sema *s, SMLoc caret) {
  if (TypeTable_target(s->types)->blocks)
    return true;
  SourceMgr_reportError(
      s->sm,
      caret,
      "blocks support disabled - compile with -fblocks or pick a deployment target that "
      "supports them");
  return false;
}

// ---------------------------------------------------------------------------------------------
// Declaring

/// \param d An object or function declaration at file scope, alone.
/// \return its linkage (C11 6.2.2p3-5): internal with `static`, external otherwise.
static Linkage ownLinkage(const Decl *d) {
  if (d->kind != DECL_VAR && d->kind != DECL_FUNCTION)
    return LINKAGE_NONE;
  return d->storage & SC_STATIC ? LINKAGE_INTERNAL : LINKAGE_EXTERNAL;
}

/// Keep \p d, which conflicts with an earlier declaration, invalid and out of sight.
///
/// \param s The state.
/// \param d The declaration.
static void keepConflicting(Sema *s, Decl *d) {
  d->invalid = true;
  Scope_recordHidden(&s->scopes, d);
}

/// \param fn A function declaration.
/// \return whether its body is a GNU89 inline definition (Clang's canRedefineFunction()):
///   `extern` and `inline` written on it, and the `gnu_inline` attribute; such a body is not an
///   external definition, and another definition may follow it.
static bool isGnuInlineDefinition(const Decl *fn) {
  return fn->kind == DECL_FUNCTION && fn->gnuInline && fn->isInline && (fn->storage & SC_EXTERN);
}

/// Give \p d the attributes of \p old, the earlier declaration of its entity, that it does not
/// have (Clang's inherited attributes).
///
/// \param s The state.
/// \param d The new declaration.
/// \param old The earlier one.
static void inheritAttrs(Sema *s, Decl *d, const Decl *old) {
  const DeclExtra *oldExtra = Decl_extra(old);
  if (!Decl_extra(d)->asmLabel.data && oldExtra->asmLabel.data) {
    DeclExtra *extra = Decl_extraForWrite(d, s->alloc);
    extra->asmLabel = oldExtra->asmLabel;
    extra->asmLabelLoc = oldExtra->asmLabelLoc;
  }
  if (!d->deprecated && old->deprecated) {
    d->deprecated = true;
    Decl_extraForWrite(d, s->alloc)->deprecatedMessage = oldExtra->deprecatedMessage;
  }
  // The larger alignment wins, as in Clang's mergeAlignedAttrs(), which merges none if one is not
  // known because of an error.
  if (!old->alignUnknown && !d->alignUnknown && old->alignedAttr > d->alignedAttr)
    d->alignedAttr = old->alignedAttr;
  d->noreturn = d->noreturn || old->noreturn;
  d->unused = d->unused || old->unused;
  d->mayAlias = d->mayAlias || old->mayAlias;
  d->gnuInline = d->gnuInline || old->gnuInline;
  d->transparentUnion = d->transparentUnion || old->transparentUnion;
}

/// Make \p d the visible declaration of its name at file scope, and record whether the name is
/// an overload set there (Decl::overloadSet).
///
/// \param s The state.
/// \param d The declaration.
static void makeVisible(Sema *s, Decl *d) {
  Scope_declare(&s->scopes, d, NS_ORDINARY);
  if (d->kind == DECL_VAR || d->kind == DECL_FUNCTION)
    Decl_defs(d)->latest = d;
  if (d->kind == DECL_FUNCTION)
    Sema_updateOverloadSet(d);
}

void Sema_updateOverloadSet(Decl *d) {
  // An entity whose first declaration is invalid does not count, as Clang's lookup ignores it.
  d->overloadSet =
      (d->overloadable && !d->first->invalid) || (d->shadowed && d->shadowed->overloadSet);
}

void Sema_invalidateDefinition(Decl *d) {
  d->invalid = true;
  DeclDefs *defs = Decl_defs(d);
  if (defs->lastValid == d) {
    // Once, on an error: the latest valid one before it.
    const Decl *p = d->prev;
    while (p && (p->definition != DEF_FULL || p->invalid))
      p = p->prev;
    defs->lastValid = (Decl *)p;
  }
  if (d->kind == DECL_FUNCTION && defs->latest == d)
    Sema_updateOverloadSet(d);
}

/// \param head The visible declaration of a name at file scope.
/// \return the declaration a new one is checked against, as Clang's lookup finds it (its
///   LookupResult::resolveKind()): an entity whose first declaration is invalid is ignored,
///   unless there is no other; so the visible declaration of the first valid entity under
///   \p head, else \p head.
static Decl *previousDecl(Decl *head) {
  Decl *p = head;
  // The visible declarations of an invalid entity are on top of each other, down to its first:
  // nothing else of the name can be declared visibly after it (a later declaration redeclares it
  // or is hidden). So one step past its first per invalid entity, not one per declaration.
  while (p && p->first->invalid)
    p = p->first->shadowed;
  // The first one found is the latest declaration of its entity.
  return p ? p : head;
}

/// Link \p d to \p old, whose redeclaration it is, give it the composite type \p type,
/// \p old's linkage and the attributes it inherits, make it the visible declaration, and
/// report a second definition, unless the earlier one is a GNU89 inline definition.
///
/// \param s The state.
/// \param d The new declaration.
/// \param old The visible declaration of the same entity.
/// \param type The type to give \p d.
static void inheritKeptAttrs(Sema *s, Decl *d, const Decl *old);

static void linkRedeclaration(Sema *s, Decl *d, Decl *old, QualType type) {
  d->prev = old;
  d->first = old->first;
  d->type = type;
  d->linkage = old->linkage;
  inheritAttrs(s, d, old);
  inheritKeptAttrs(s, d, old);
  if (d->definition == DEF_FULL && d->kind != DECL_TYPEDEF) {
    // The latest valid one: an invalid definition (an earlier redefinition) does not count, as
    // in Clang.
    const Decl *p = Decl_defs(old)->lastValid;
    if (p && !isGnuInlineDefinition(p)) {
      // Clang links a redefinition but marks it invalid.
      errorNamed(s, d, "redefinition of '%s'");
      notePrevious(s, p, true);
      d->invalid = true;
    }
  }
  makeVisible(s, d);
}

// ---------------------------------------------------------------------------------------------
// Attributes of redeclarations

/// \param a An attribute.
/// \return whether it is `aligned` or `_Alignas`.
static bool isAlignAttr(const Attr *a) {
  return a->kind == ATTR_ALIGNED || a->kind == ATTR_ALIGNAS;
}

/// \param a An attribute.
/// \param b Another.
/// \return whether they are the same attribute for Clang: of the same kind, or of the same name
///   among those subc does not act on; `aligned` and `_Alignas` are one, as in Clang.
static bool sameAttr(const Attr *a, const Attr *b) {
  bool alignA = isAlignAttr(a);
  bool alignB = isAlignAttr(b);
  if (alignA || alignB)
    return alignA == alignB;
  return a->kind == b->kind && (a->kind != ATTR_OTHER || a->info == b->info);
}

/// \param d A declaration.
/// \param a An attribute.
/// \return whether \p d or an earlier declaration of its entity keeps the attribute \p a is
///   (DeclExtra::attrs, DeclExtra::inherited, see sameAttr()), as Clang's hasAttr() finds one on a
///   declaration or inherited by it.
static bool chainHasAttr(const Decl *d, const Attr *a) {
  const DeclExtra *extra = Decl_extra(d);
  for (size_t i = 0; i < extra->attrCount; ++i) {
    if (sameAttr(extra->attrs[i], a))
      return true;
  }
  for (size_t i = 0; i < extra->inheritedCount; ++i) {
    if (sameAttr(extra->inherited[i], a))
      return true;
  }
  return false;
}

/// \param list Attributes.
/// \param count Their number.
/// \param a An attribute.
/// \return whether one of \p list is the same attribute as \p a (see sameAttr()).
static bool listHasAttr(const Attr *const *list, size_t count, const Attr *a) {
  for (size_t i = 0; i < count; ++i) {
    if (sameAttr(list[i], a))
      return true;
  }
  return false;
}

/// Give \p d, which redeclares \p old, the kept attributes of the earlier declarations
/// (DeclExtra::inherited): those \p old inherits and its own, each kind once; no alignment if one
/// of the two is not known because of an error, as in Clang.
///
/// \param s The state.
/// \param d The new declaration.
/// \param old The earlier one.
static void inheritKeptAttrs(Sema *s, Decl *d, const Decl *old) {
  const DeclExtra *o = Decl_extra(old);
  bool alignUnknown = old->alignUnknown || d->alignUnknown;
  size_t added = 0;
  for (size_t i = 0; i < o->attrCount; ++i) {
    if (!listHasAttr(o->inherited, o->inheritedCount, o->attrs[i]))
      ++added;
  }
  if (!o->inheritedCount && !added)
    return;
  DeclExtra *e = Decl_extraForWrite(d, s->alloc);
  if (!added && !alignUnknown) {
    e->inherited = o->inherited;
    e->inheritedCount = o->inheritedCount;
    return;
  }
  const Attr **list = BumpAlloc_alloc(s->alloc, (o->inheritedCount + added) * sizeof(*list));
  size_t n = 0;
  for (size_t i = 0; i < o->inheritedCount; ++i) {
    if (!alignUnknown || !isAlignAttr(o->inherited[i]))
      list[n++] = o->inherited[i];
  }
  for (size_t i = 0; i < o->attrCount; ++i) {
    const Attr *a = o->attrs[i];
    if (!listHasAttr(list, n, a) && !(alignUnknown && isAlignAttr(a)))
      list[n++] = a;
  }
  e->inherited = list;
  e->inheritedCount = n;
}

/// Undo what an attribute dropped from \p d gave it.
///
/// \param d The declaration.
/// \param kind The kind of the attribute.
static void dropAttrEffect(Decl *d, AttrKind kind) {
  switch (kind) {
  case ATTR_ALIGNAS:
    d->alignAs = 0;
    d->hasAlignAs = d->ownAlignAs = false;
    d->alignHasError = d->alignUnknown = false;
    break;
  case ATTR_ALIGNED:
    d->alignedAttr = 0;
    d->alignHasError = d->alignUnknown = false;
    break;
  case ATTR_DEPRECATED:
    d->deprecated = false;
    if (d->extra)
      d->extra->deprecatedMessage = StringRef_empty();
    break;
  case ATTR_UNUSED:
    d->unused = false;
    break;
  case ATTR_MAY_ALIAS:
    d->mayAlias = false;
    break;
  case ATTR_GNU_INLINE:
    d->gnuInline = false;
    break;
  default:
    // `mode` has changed the type, which stays.
    break;
  }
}

/// The attributes \p d adds after the definition of its entity, which Clang drops (its
/// checkNewAttributesAfterDef()): the asm label first, then each attribute \p d keeps that the
/// definition (an object's with an initializer, a function's with a body) does not have, in
/// order, is the warning `attribute declaration must precede definition` at it with the note
/// `previous definition is here`; `_Alignas` is the error `'_Alignas' must be specified on
/// definition if it is specified on any declaration` at the definition, with the note
/// `declared with '_Alignas' attribute here`.
///
/// \param s The state.
/// \param d The new declaration.
/// \param old The visible declaration of its entity.
static void checkAttrsAfterDefinition(Sema *s, Decl *d, const Decl *old) {
  const Decl *def = Decl_defs(old)->last;
  if (!def)
    return;
  if (d->ownAsmLabel && !Decl_extra(def)->asmLabel.data) {
    SourceMgr_reportWarning(
        s->sm,
        d->extra->asmLabelLoc,
        WARN_ATTRIBUTE_AFTER_DEFINITION,
        "attribute declaration must precede definition");
    notePrevious(s, def, true);
    d->extra->asmLabel = StringRef_empty();
    d->ownAsmLabel = false;
  }
  if (!d->extra)
    return;
  size_t count = d->extra->attrCount;
  size_t kept = 0;
  const Attr **attrs = NULL;
  for (size_t i = 0; i < count; ++i) {
    const Attr *a = d->extra->attrs[i];
    if (chainHasAttr(def, a)) {
      if (!attrs)
        attrs = BumpAlloc_alloc(s->alloc, count * sizeof(*attrs));
      attrs[kept++] = a;
      continue;
    }
    if (a->kind == ATTR_ALIGNAS) {
      SourceMgr_reportError(
          s->sm,
          def->nameRange.start,
          "'_Alignas' must be specified on definition if it is specified on any declaration");
      SourceMgr_reportNote(s->sm, a->loc, "declared with '_Alignas' attribute here");
    } else {
      SourceMgr_reportWarning(
          s->sm,
          a->loc,
          WARN_ATTRIBUTE_AFTER_DEFINITION,
          "attribute declaration must precede definition");
      notePrevious(s, def, true);
    }
    dropAttrEffect(d, a->kind);
  }
  d->extra->attrs = kept ? attrs : NULL;
  d->extra->attrCount = kept;
}

/// Merge the attributes of a redeclaration as Clang's mergeDeclAttributes() does: those added
/// after the definition (see checkAttrsAfterDefinition()), then an asm label that differs from
/// the earlier one's, `conflicting asm label` at the name, with the note `previous declaration
/// is here` at the earlier label; the new one keeps its own.
///
/// \param s The state.
/// \param d The new declaration.
/// \param old The visible declaration of its entity.
static void mergeAttrs(Sema *s, Decl *d, const Decl *old) {
  checkAttrsAfterDefinition(s, d, old);
  const DeclExtra *oldExtra = Decl_extra(old);
  if (d->ownAsmLabel && oldExtra->asmLabel.data &&
      !StringRef_equals(d->extra->asmLabel, oldExtra->asmLabel)) {
    SourceMgr_reportError(s->sm, d->nameRange.start, "conflicting asm label");
    SourceMgr_reportNote(s->sm, oldExtra->asmLabelLoc, "previous declaration is here");
  }
}

/// Redeclare a typedef name (Clang's MergeTypedefNameDecl): C11 allows it with the same type. The
/// new one keeps the earlier one's `aligned` if it is larger than its own.
///
/// \param s The state.
/// \param d The new typedef.
/// \param old The visible typedef of the same name.
static void redeclareTypedef(Sema *s, Decl *d, Decl *old) {
  if (old->invalid) {
    keepConflicting(s, d);
    return;
  }
  QualType oldType = TypedefType_underlying(old->type);
  QualType newType = TypedefType_underlying(d->type);
  // Types with an error in a bound are not compared: the latest one counts.
  bool boundError = QualType_hasBoundError(oldType) || QualType_hasBoundError(newType);
  if (!boundError && !QualType_isSame(oldType, newType)) {
    Sema_error(
        s,
        d->nameRange.start,
        "typedef redefinition with different types (%T vs %T)",
        newType,
        oldType);
    notePrevious(s, old, true);
    keepConflicting(s, d);
    return;
  }
  // The larger `aligned` of the two stays, as in Clang (mergeAlignedAttrs()) and GCC.
  QualType type = d->type;
  if (old->alignedAttr > d->alignedAttr)
    type = TypeTable_typedef(s->types, d->ident->name, newType, old->alignedAttr);
  linkRedeclaration(s, d, old, type);
}

/// \param d An object declaration with `_Alignas`.
/// \return the largest value written in its `_Alignas`, also of one with an error in it; 0 for
///   `_Alignas(0)`.
static unsigned writtenAlignment(const Decl *d) {
  unsigned withError = Decl_extra(d)->errorAlign;
  return d->alignAs > withError ? d->alignAs : withError;
}

/// \param d An object declaration with `_Alignas`.
/// \return the alignment its `_Alignas` requires: the value, or for `_Alignas(0)` that of its
///   type, as Clang reads it.
static unsigned requiredAlignment(const Decl *d) {
  unsigned align = writtenAlignment(d);
  if (align || !QualType_isComplete(d->type))
    return align;
  return QualType_alignOf(d->type);
}

/// Merge the `_Alignas` of an object's redeclaration with the earlier declaration's, as Clang's
/// mergeAlignedAttrs() does (C11 6.7.5p7): when both have one, the alignments must be the same,
/// else `redeclaration has different alignment requirement (N vs M)` at the new one's last
/// `_Alignas`, with the note `previous declaration is here` at the earlier one's; a definition
/// (a tentative one included) without one after a declaration with one is `'_Alignas' must be
/// specified on definition if it is specified on any declaration` at its name, with the note
/// `declared with '_Alignas' attribute here`. The new declaration then inherits the earlier
/// one's `_Alignas` if it has none or a weaker one. Nothing is merged if one of the two has an
/// alignment that is not known because of an error.
///
/// \param s The state.
/// \param d The new declaration.
/// \param old The earlier declaration of the same object.
static void mergeAlignAs(Sema *s, Decl *d, const Decl *old) {
  if (!old->hasAlignAs || old->alignUnknown || d->alignUnknown)
    return;
  unsigned oldWritten = writtenAlignment(old);
  if (d->ownAlignAs) {
    unsigned oldAlign = oldWritten ? oldWritten : requiredAlignment(d);
    unsigned newAlign = requiredAlignment(d);
    if (oldAlign != newAlign) {
      SourceMgr_reportError(
          s->sm,
          Decl_extra(d)->alignAsLoc,
          "redeclaration has different alignment requirement (%u vs %u)",
          newAlign,
          oldAlign);
      SourceMgr_reportNote(s->sm, Decl_extra(old)->alignAsLoc, "previous declaration is here");
    }
  } else if (d->definition != DEF_NONE) {
    SourceMgr_reportError(
        s->sm,
        d->nameRange.start,
        "'_Alignas' must be specified on definition if it is specified on any declaration");
    SourceMgr_reportNote(
        s->sm, Decl_extra(old)->alignAsLoc, "declared with '_Alignas' attribute here");
  }
  if (!d->hasAlignAs)
    Decl_extraForWrite(d, s->alloc)->alignAsLoc = Decl_extra(old)->alignAsLoc;
  if (oldWritten > writtenAlignment(d)) {
    if (oldWritten == old->alignAs) {
      d->alignAs = oldWritten;
    } else {
      // One with an error in it is inherited as it is, not applied.
      Decl_extraForWrite(d, s->alloc)->errorAlign = oldWritten;
      d->alignHasError = true;
    }
  }
  d->hasAlignAs = true;
}

/// \param t The type of an object.
/// \return whether an error is in one of the bounds written in it: not of an array whose bound its
///   initializer leaves unknown (`int a[] = {f(1, 2)};`), whose type is like no other.
static bool hasWrittenBoundError(QualType t) {
  bool unknownBound = QualType_kind(t) == TY_ARRAY && ArrayType_bound(t) == ARRAY_BOUND_ERROR &&
      !ArrayType_sizeExpr(t);
  return QualType_hasBoundError(unknownBound ? ArrayType_element(t) : t);
}

/// Redeclare an object (Clang's MergeVarDecl).
///
/// \param s The state.
/// \param d The new declaration.
/// \param old The visible declaration of the same object.
static void redeclareVar(Sema *s, Decl *d, Decl *old) {
  mergeAttrs(s, d, old);
  mergeAlignAs(s, d, old);
  QualType type = d->type;
  // Clang compares no type with an invalid declaration's, nor two of which one has an error in a
  // bound, and keeps the new one's.
  if (!old->invalid && !hasWrittenBoundError(old->type) && !hasWrittenBoundError(type)) {
    if (!QualType_compatible(old->type, d->type)) {
      Sema_error(
          s,
          d->nameRange.start,
          d->definition != DEF_NONE ? "redefinition of '%s' with a different type: %T vs %T"
                                    : "redeclaration of '%s' with a different type: %T vs %T",
          Decl_name(d),
          d->type,
          old->type);
      notePreviousDecl(s, old);
      keepConflicting(s, d);
      return;
    }
    // Objects: the later declaration's type is preferred.
    type = TypeTable_composite(s->types, old->type, d->type);
  }
  if ((d->storage & SC_STATIC) && old->linkage == LINKAGE_EXTERNAL) {
    errorNamed(s, d, "static declaration of '%s' follows non-static declaration");
    notePreviousDecl(s, old);
    keepConflicting(s, d);
    return;
  }
  // `extern` takes the linkage of the earlier declaration (C11 6.2.2p4); without `extern` or
  // `static` an object has external linkage (6.2.2p5), which conflicts with a first `static`.
  if (!(d->storage & (SC_EXTERN | SC_STATIC)) && (old->first->storage & SC_STATIC)) {
    errorNamed(s, d, "non-static declaration of '%s' follows static declaration");
    notePreviousDecl(s, old);
    keepConflicting(s, d);
    return;
  }
  bool newTls = (d->storage & SC_THREAD_LOCAL) != 0;
  if (newTls != ((old->storage & SC_THREAD_LOCAL) != 0)) {
    // An error, but Clang links the two all the same.
    errorNamed(
        s,
        d,
        newTls ? "thread-local declaration of '%s' follows non-thread-local declaration"
               : "non-thread-local declaration of '%s' follows thread-local declaration");
    notePreviousDecl(s, old);
  }
  linkRedeclaration(s, d, old, type);
}

/// \param fn A function declaration.
/// \return whether its type has a prototype, written or taken from an earlier declaration.
static bool typeHasPrototype(const Decl *fn) {
  return FunctionType_isPrototyped(fn->type);
}

/// Redeclare a function (Clang's MergeFunctionDecl, for C).
///
/// \param s The state.
/// \param d The new declaration.
/// \param old The visible declaration of the same function.
static void redeclareFunction(Sema *s, Decl *d, Decl *old) {
  // Clang gives up after an invalid declaration, silently: the new one is invalid too.
  if (old->invalid) {
    keepConflicting(s, d);
    return;
  }
  if (Sema_builtinChecksItsType(old)) {
    Sema_errorBuiltinRedeclared(s, d, old);
    keepConflicting(s, d);
    return;
  }
  // A library function declared with another type replaces the builtin, with Clang's warning.
  if (Sema_isLibraryBuiltin(old) && !QualType_compatible(old->type, d->type)) {
    Sema_warning(
        s,
        d->nameRange.start,
        WARN_INCOMPATIBLE_LIBRARY_REDECLARATION,
        "incompatible redeclaration of library function '%s'",
        Decl_name(d));
    Sema_noteBuiltinType(s, Decl_name(old), old->nameRange.start, old->type);
    makeVisible(s, d);
    return;
  }
  if ((d->storage & SC_STATIC) && old->linkage == LINKAGE_EXTERNAL) {
    errorNamed(s, d, "static declaration of '%s' follows non-static declaration");
    notePreviousDecl(s, old);
    keepConflicting(s, d);
    return;
  }
  if (old->overloadable != d->overloadable) {
    // Clang's note goes to a declaration that has the attribute written, if any.
    const Decl *noted = old;
    if (old->overloadable) {
      while (noted && (!noted->overloadable || noted->implicitOverloadable))
        noted = noted->prev;
    }
    errorNamed(
        s,
        d,
        old->overloadable ? "redeclaration of '%s' must have the 'overloadable' attribute"
                          : "redeclaration of '%s' must not have the 'overloadable' attribute");
    if (noted) {
      SourceMgr_reportNote(
          s->sm,
          noted->nameRange.start,
          old->overloadable ? "previous overload of function is here"
                            : "previous unmarked overload of function is here");
    }
    d->overloadable = old->overloadable;
    d->implicitOverloadable = old->overloadable;
  }
  bool newProto = d->u.function.hasPrototype;
  bool oldProto = old->u.function.hasPrototype;
  // A definition without a parameter type list must have as many parameters as an earlier
  // prototype (C11 6.7.6.3p15); the note goes to the declaration that wrote the prototype.
  if (typeHasPrototype(old) && !newProto && d->definition == DEF_FULL &&
      FunctionType_paramCount(old->type) != FunctionType_paramCount(d->type)) {
    errorNamed(s, d, "conflicting types for '%s'");
    notePreviousDecl(s, oldProto ? old : old->first);
    keepConflicting(s, d);
    return;
  }
  // A declaration sema made where a function was called is not one the user wrote.
  if (newProto != oldProto && !old->implicit) {
    const Decl *withProto = newProto ? d : old;
    const Decl *withoutProto = newProto ? old : d;
    if (FunctionType_paramCount(withProto->type) != 0) {
      // As in Clang, only the new declaration is called a definition.
      bool withoutIsDef = withoutProto == d && d->definition == DEF_FULL;
      bool withIsDef = withProto == d && d->definition == DEF_FULL;
      if (FunctionType_paramCount(withoutProto->type) != 0) {
        // Its type has parameters, which a declaration without a prototype cannot have in C23.
        SourceMgr_reportWarning(
            s->sm,
            withoutProto->nameRange.start,
            WARN_DEPRECATED_NON_PROTOTYPE,
            "a function %s without a prototype is deprecated in all versions of C and is not "
            "supported in C23",
            withoutIsDef ? "definition" : "declaration");
      } else {
        // C23 gives `()` the meaning `(void)`, which conflicts with the other declaration.
        SourceMgr_reportWarning(
            s->sm,
            withoutProto->nameRange.start,
            WARN_DEPRECATED_NON_PROTOTYPE,
            "a function %s without a prototype is deprecated in all versions of C and is "
            "treated as a zero-parameter prototype in C23, conflicting with a %s %s",
            withoutIsDef ? "definition" : "declaration",
            withoutProto == old ? "subsequent" : "previous",
            withIsDef ? "definition" : "declaration");
      }
      // A new definition without a prototype is not changed by the earlier prototype: no note.
      if (!withoutIsDef)
        SourceMgr_reportNote(s->sm, withProto->nameRange.start, "conflicting prototype is here");
    }
  }
  if (!QualType_compatible(old->type, d->type)) {
    errorNamed(s, d, "conflicting types for '%s'");
    notePreviousDecl(s, old);
    keepConflicting(s, d);
    return;
  }
  mergeAttrs(s, d, old);
  // Functions: the earlier declaration's type is preferred.
  linkRedeclaration(s, d, old, TypeTable_composite(s->types, d->type, old->type));
}

/// \param a A parameter type.
/// \param b Another.
/// \return whether they are the same for overloading: the same type without its qualifiers,
///   the alignment of `aligned` typedefs looked through (Clang's sugar).
static bool sameParamType(QualType a, QualType b) {
  return QualType_isSame(QualType_unqualified(a), QualType_unqualified(b));
}

/// \param a A function type.
/// \param b Another.
/// \return whether two functions of these types are one overload (Clang's IsOverload(), false,
///   in C): either has no prototype, or their parameters are the same in number and types and
///   both or neither are variadic. The return types do not count.
static bool sameOverload(QualType a, QualType b) {
  if (!FunctionType_isPrototyped(a) || !FunctionType_isPrototyped(b))
    return true;
  size_t count = FunctionType_paramCount(a);
  if (count != FunctionType_paramCount(b) ||
      FunctionType_isVariadic(a) != FunctionType_isVariadic(b))
    return false;
  for (size_t i = 0; i < count; ++i) {
    if (!sameParamType(FunctionType_param(a, i), FunctionType_param(b, i)))
      return false;
  }
  return true;
}

/// Declare a function of a name that is an overload set, or that has the `overloadable`
/// attribute (Clang's CheckOverload() in C): it redeclares the function of the set that it is
/// one overload with (see sameOverload(), the latest such declaration), as any function
/// redeclares another; otherwise it is a new function of the set, visible beside the others,
/// and without the attribute itself, when another function of the set lacks it too, Clang's
/// `at most one overload for a given name may lack the 'overloadable' attribute` with the note
/// `previous unmarked overload of function is here`, after which it has the attribute.
///
/// \param s The state.
/// \param d The new function.
/// \param head The visible declaration of its name, a function.
static void declareOverload(Sema *s, Decl *d, Decl *head) {
  const Decl *unmarked = NULL;
  // As Clang's lookup: the latest declaration of each entity, and those of an entity whose first
  // declaration is invalid only when that is all there is (see previousDecl()).
  bool onlyInvalid = head->first->invalid;
  // Only the file scope is open: every declaration of the chain is at file scope.
  for (Decl *p = head; p; p = p->shadowed) {
    if (p->kind != DECL_FUNCTION || Decl_defs(p)->latest != p || p->first->invalid != onlyInvalid)
      continue;
    if (sameOverload(p->type, d->type)) {
      redeclareFunction(s, d, p);
      return;
    }
    if (!p->overloadable && !unmarked)
      unmarked = p;
  }
  if (!d->overloadable && unmarked) {
    SourceMgr_reportError(
        s->sm,
        d->nameRange.start,
        "at most one overload for a given name may lack the 'overloadable' attribute");
    SourceMgr_reportNote(
        s->sm, unmarked->nameRange.start, "previous unmarked overload of function is here");
    d->overloadable = d->implicitOverloadable = true;
  }
  makeVisible(s, d);
}

/// Declare an enumeration constant in the current scope, in any scope (Clang's
/// ActOnEnumConstant()): a name the scope declares already is `redefinition of enumerator 'x'`, or
/// `redefinition of 'x'` after something else, with the note `previous definition is here`, and
/// the constant is dropped.
///
/// \param s The state.
/// \param d The constant.
/// \return false if it is dropped.
static bool declareEnumConstant(Sema *s, Decl *d) {
  const Decl *old = Scope_lookupCurrent(&s->scopes, d->ident, NS_ORDINARY);
  if (!old) {
    Scope_declare(&s->scopes, d, NS_ORDINARY);
    return true;
  }
  errorNamed(
      s,
      d,
      old->kind == DECL_ENUM_CONST ? "redefinition of enumerator '%s'" : "redefinition of '%s'");
  notePrevious(s, old, true);
  d->invalid = true;
  return false;
}

/// Redeclare an object, a function or a typedef name visible at file scope (see Sema_declare()).
///
/// \param s The state.
/// \param d The new declaration, valid.
/// \param old The visible declaration of its name, of the same kind.
static void redeclare(Sema *s, Decl *d, Decl *old) {
  switch (d->kind) {
  case DECL_TYPEDEF:
    redeclareTypedef(s, d, old);
    break;
  case DECL_VAR:
    redeclareVar(s, d, old);
    break;
  case DECL_FUNCTION:
    // An invalid entity found alone makes an overload set if it has the attribute.
    if (d->overloadable || (old->first->invalid ? old->overloadable : old->overloadSet))
      declareOverload(s, d, old);
    else
      redeclareFunction(s, d, old);
    break;
  default:
    assert(false && "not reached");
    break;
  }
}

/// Declare an object, a function or a typedef name at file scope (see Sema_declare()).
///
/// \param s The state.
/// \param d The declaration.
static void declareAtFileScope(Sema *s, Decl *d) {
  assert(
      (d->kind == DECL_VAR || d->kind == DECL_FUNCTION || d->kind == DECL_TYPEDEF) &&
      "not an ordinary identifier of the file scope");
  assert(
      (d->kind != DECL_FUNCTION || d->invalid ||
       d->u.function.hasPrototype == FunctionType_isPrototyped(d->type)) &&
      "a function's type has a prototype iff it has a parameter type list");
  if (d->kind == DECL_VAR && d->definition == DEF_NONE && !(d->storage & SC_EXTERN))
    d->definition = DEF_TENTATIVE;
  d->linkage = ownLinkage(d);

  Decl *old = previousDecl(Scope_lookupCurrent(&s->scopes, d->ident, NS_ORDINARY));
  if (!old && d->kind == DECL_FUNCTION && !d->invalid && !Sema_checkBuiltinRedeclaration(s, d)) {
    keepConflicting(s, d);
  } else if (!old) {
    makeVisible(s, d);
  } else if (d->invalid) {
    // Not checked; the earlier declaration stays in force.
    Scope_recordHidden(&s->scopes, d);
  } else if (old->kind != d->kind) {
    errorNamed(s, d, "redefinition of '%s' as different kind of symbol");
    notePrevious(s, old, true);
    keepConflicting(s, d);
  } else {
    redeclare(s, d, old);
  }
  if (d->kind != DECL_TYPEDEF)
    Decl_recordDefinition(d);
}

/// Declare a parameter in the scope of a function's parameters (Clang's ActOnParamDeclarator()):
/// a name already declared there is `redefinition of parameter 'a'` with the note `previous
/// declaration is here`, after which the parameter is unnamed and invalid.
///
/// \param s The state.
/// \param d The parameter.
static void declareParam(Sema *s, Decl *d) {
  const Decl *old = Scope_lookupCurrent(&s->scopes, d->ident, NS_ORDINARY);
  if (!old) {
    Scope_declare(&s->scopes, d, NS_ORDINARY);
    return;
  }
  SourceMgr_reportError(
      s->sm, d->nameRange.start, "redefinition of parameter '%s'", Decl_name(old));
  notePrevious(s, old, false);
  d->ident = NULL;
  d->invalid = true;
}

bool Sema_declare(Sema *s, Decl *d) {
  assert(d->ident && "an unnamed declaration");
  // Enumeration constants follow one rule in every scope.
  if (d->kind == DECL_ENUM_CONST)
    return declareEnumConstant(s, d);
  switch (Scope_currentKind(&s->scopes)) {
  case SCOPE_FILE:
    declareAtFileScope(s, d);
    return true;
  case SCOPE_PROTOTYPE:
    assert(d->kind == DECL_PARAM && "only parameters are declared in a prototype");
    declareParam(s, d);
    return true;
  case SCOPE_BLOCK:
  case SCOPE_FUNCTION:
    break;
  }
  // Declarations in a block take their branch here: objects (with and without `extern`), typedef
  // names and functions, with C11 6.2.2p4's linkage for a block-scope `extern`, and labels in
  // the function's scope.
  assert(false && "declarations in a block are not parsed yet");
  return true;
}

void Sema_pushScope(Sema *s, ScopeKind kind) {
  assert(kind != SCOPE_FILE && "the file scope is opened by Sema_init()");
  Scope_push(&s->scopes, kind);
}

void Sema_popScope(Sema *s) {
  assert(Scope_currentKind(&s->scopes) != SCOPE_FILE && "the file scope stays open");
  Scope_pop(&s->scopes);
}
