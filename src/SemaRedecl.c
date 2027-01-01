/// \file SemaRedecl.c
/// The declarations of ordinary identifiers in their scopes, and the rules for the ones that
/// redeclare another: linkage (C11 6.2.2), composite types (6.2.7), definitions (6.9), the merging
/// of attributes and alignments, and the diagnostics Clang 18 gives for them. The rules of
/// functions and overload sets are SemaRedeclFunction.c's.

#include "SemaBuiltinInternal.h"
#include "SemaExprInternal.h"
#include "SemaRedeclInternal.h"
#include "SemaTagInternal.h"

#include <assert.h>

// ---------------------------------------------------------------------------------------------
// Diagnostics

void Sema_noteEarlierDecl(Sema *s, const Decl *old, bool asDefinition) {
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

void Sema_notePreviousDecl(Sema *s, const Decl *old) {
  bool object = old->kind == DECL_PARAM || (old->kind == DECL_VAR && !(old->storage & SC_EXTERN));
  Sema_noteEarlierDecl(s, old, object || old->definition != DEF_NONE);
}

void Sema_errorNamed(Sema *s, const Decl *d, const char *format) {
  SourceMgr_reportError(s->sm, d->nameRange.start, format, Decl_name(d));
}

// ---------------------------------------------------------------------------------------------
// Declaring

/// \param s The state.
/// \param d A declaration of an ordinary identifier, alone.
/// \return its linkage (C11 6.2.2p3-6) in the current scope: none for an object of a block without
///   `extern`; internal for `static` at file scope; else external.
static Linkage ownLinkage(const Sema *s, const Decl *d) {
  if (d->kind != DECL_VAR && d->kind != DECL_FUNCTION)
    return LINKAGE_NONE;
  if (!Sema_atFileScope(s))
    return d->kind == DECL_FUNCTION || (d->storage & SC_EXTERN) ? LINKAGE_EXTERNAL : LINKAGE_NONE;
  return d->storage & SC_STATIC ? LINKAGE_INTERNAL : LINKAGE_EXTERNAL;
}

void Sema_keepConflicting(Sema *s, Decl *d) {
  d->invalid = true;
  // What it conflicts with may be out of sight or in a scope around: its name is then this one's.
  Decl *kept = Scope_lookupCurrent(&s->scopes, d->ident, NS_ORDINARY);
  if (!kept) {
    Sema_makeVisible(s, d);
    return;
  }
  Scope_recordHidden(&s->scopes, d);
  kept->hidesLinked = kept->hidesLinked || d->linkage != LINKAGE_NONE;
}

bool Sema_isGnuInlineDefinition(const Decl *fn) {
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
  Sema_inheritAvailability(s, d, old);
  // The larger alignment wins, as in Clang's mergeAlignedAttrs(), which merges none if one is not
  // known because of an error.
  if (!old->alignUnknown && !d->alignUnknown && old->alignedAttr > d->alignedAttr)
    d->alignedAttr = old->alignedAttr;
  d->noreturn = d->noreturn || old->noreturn;
  d->unused = d->unused || old->unused;
  d->mayAlias = d->mayAlias || old->mayAlias;
  d->gnuInline = d->gnuInline || old->gnuInline;
  d->transparentUnion = d->transparentUnion || old->transparentUnion;
  d->isConst = d->isConst || old->isConst;
  d->isPure = d->isPure || old->isPure;
  d->warnUnusedResult = d->warnUnusedResult || old->warnUnusedResult;
  d->allocSize = d->allocSize || old->allocSize;
  Sema_inheritArgumentAttrs(s, d, old);
}

void Sema_makeVisible(Sema *s, Decl *d) {
  Scope_declare(&s->scopes, d, NS_ORDINARY);
  if (Sema_atFileScope(s) && (d->kind == DECL_VAR || d->kind == DECL_FUNCTION))
    Decl_defs(d)->latest = d;
  if (d->kind == DECL_FUNCTION)
    Sema_updateOverloadSet(d);
}

void Sema_updateOverloadSet(Decl *d) {
  // An entity whose first declaration is invalid does not count, as Clang's lookup ignores it.
  const Decl *under = Scope_shadowedInScope(d);
  d->overloadSet = (d->overloadable && !d->first->invalid) || (under && under->overloadSet);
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
  if (d->kind == DECL_FUNCTION && Scope_lookup(d->ident, NS_ORDINARY) == d)
    Sema_updateOverloadSet(d);
}

/// \param head A visible declaration of a name, the latest of its scope, or NULL.
/// \return the declaration a new one is checked against, as Clang's lookup finds it (its
///   LookupResult::resolveKind()): an entity whose first declaration is invalid is ignored,
///   unless there is no other; so the visible declaration of the first valid entity under
///   \p head, else \p head.
static Decl *previousDecl(Decl *head) {
  Decl *p = head;
  // The visible declarations of an invalid entity are on top of each other, down to its first:
  // nothing else of the name can be declared visibly after it (a later declaration redeclares it
  // or is hidden). So one step past its first per invalid entity, not one per declaration.
  // One whose first declaration is in another scope is alone in this one: nothing was found here
  // before it.
  while (p && p->first->invalid)
    p = p->first->scopeDepth_ == p->scopeDepth_ ? Scope_shadowedInScope(p->first) : NULL;
  // The first one found is the latest declaration of its entity.
  return p ? p : head;
}

static void inheritKeptAttrs(Sema *s, Decl *d, const Decl *old);

void Sema_linkRedeclaration(Sema *s, Decl *d, Decl *old, QualType type) {
  d->first = old->first;
  d->prev = old;
  if (d->kind != DECL_TYPEDEF) {
    DeclDefs *defs = Decl_defs(old);
    if (defs->newest)
      d->prev = defs->newest;
    defs->newest = d;
    defs->newestBody = Sema_bodyNumber(s);
  }
  d->type = type;
  // A static function may follow a GNU89 inline definition.
  if (d->kind != DECL_FUNCTION || !(d->storage & SC_STATIC))
    d->linkage = old->linkage;
  inheritAttrs(s, d, old);
  inheritKeptAttrs(s, d, old);
  if (d->definition == DEF_FULL && d->kind != DECL_TYPEDEF) {
    // The latest valid one: an invalid definition (an earlier redefinition) does not count, as
    // in Clang.
    const Decl *p = Decl_defs(old)->lastValid;
    if (p && !Sema_isGnuInlineDefinition(p)) {
      // Clang links a redefinition but marks it invalid.
      Sema_errorNamed(s, d, "redefinition of '%s'");
      Sema_noteEarlierDecl(s, p, true);
      d->invalid = true;
    }
  }
  Sema_makeVisible(s, d);
  if (old->scopeDepth_ == d->scopeDepth_)
    old->replaced = true;
}

// ---------------------------------------------------------------------------------------------
// Attributes of redeclarations

/// \param a An attribute.
/// \return whether it is `aligned` or `_Alignas`.
static bool isAlignAttr(const Attr *a) {
  return a->kind == ATTR_ALIGNED || a->kind == ATTR_ALIGNAS;
}

/// \param a An attribute.
/// \return whether it is `alias` or `ifunc`, which no later declaration inherits.
static bool isAliasAttr(const Attr *a) {
  return a->kind == ATTR_ALIAS || a->kind == ATTR_IFUNC;
}

/// \param a An attribute.
/// \param b Another.
/// \return whether they are the same attribute for Clang: of the same kind, or of the same name
///   among those of a kind (`always_inline` and `noinline`); `aligned` and `_Alignas` are one, as
///   in Clang.
static bool sameAttr(const Attr *a, const Attr *b) {
  bool alignA = isAlignAttr(a);
  bool alignB = isAlignAttr(b);
  if (alignA || alignB)
    return alignA == alignB;
  return a->kind == b->kind && (a->kind == ATTR_CONST || a->info == b->info);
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
/// (DeclExtra::inherited): those of \p old, then those it inherits, each kind once; no alignment
/// if one of the two is not known because of an error, as in Clang.
///
/// \param s The state.
/// \param d The new declaration.
/// \param old The earlier one.
static void inheritKeptAttrs(Sema *s, Decl *d, const Decl *old) {
  const DeclExtra *o = Decl_extra(old);
  if (!o->attrCount && !o->inheritedCount)
    return;
  bool alignUnknown = old->alignUnknown || d->alignUnknown;
  DeclExtra *e = Decl_extraForWrite(d, s->alloc);
  if (!o->attrCount && !alignUnknown) {
    e->inherited = o->inherited;
    e->inheritedCount = o->inheritedCount;
    return;
  }
  // Its own first: what it inherits of the same kind does not count.
  const Attr **list = BumpAlloc_alloc(s->alloc, (o->inheritedCount + o->attrCount) * sizeof(*list));
  size_t n = 0;
  for (size_t i = 0; i < o->attrCount + o->inheritedCount; ++i) {
    const Attr *a = i < o->attrCount ? o->attrs[i] : o->inherited[i - o->attrCount];
    if (!isAliasAttr(a) && !listHasAttr(list, n, a) && !(alignUnknown && isAlignAttr(a)))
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
    d->extra->deprecated = NULL;
    break;
  case ATTR_UNAVAILABLE:
    d->unavailable = false;
    d->extra->unavailable = NULL;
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
  case ATTR_PURE:
    d->isPure = false;
    break;
  case ATTR_CONST:
    d->isConst = false;
    break;
  case ATTR_WARN_UNUSED_RESULT:
    d->warnUnusedResult = false;
    break;
  case ATTR_CLEANUP:
    d->extra->cleanup = NULL;
    break;
  case ATTR_NONNULL:
    d->extra->nonNull = NULL;
    break;
  case ATTR_RETURNS_NONNULL:
    d->extra->returnsNonNullLoc = NULL;
    break;
  case ATTR_SENTINEL:
    d->extra->sentinel = NULL;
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
  const Decl *def = old->kind == DECL_PARAM ? old : Decl_defs(old)->last;
  if (!def) {
    const Decl *tentative = old->kind == DECL_VAR ? Decl_defs(old)->lastTentative : NULL;
    if (tentative && Decl_findAttr(d, ATTR_ALIAS)) {
      Sema_errorNamed(s, d, "alias definition of '%s' after tentative definition");
      Sema_noteEarlierDecl(s, tentative, true);
      d->invalid = true;
    }
    return;
  }
  if (d->ownAsmLabel && !Decl_extra(def)->asmLabel.data) {
    SourceMgr_reportWarning(
        s->sm,
        d->extra->asmLabelLoc,
        WARN_ATTRIBUTE_AFTER_DEFINITION,
        "attribute declaration must precede definition");
    Sema_noteEarlierDecl(s, def, true);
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
    if (a->kind == ATTR_ALIAS && d->kind == DECL_VAR) {
      Sema_errorNamed(s, d, "redefinition of '%s'");
      Sema_noteEarlierDecl(s, def, true);
      d->invalid = true;
    }
    // A second definition of a function is reported as such.
    if (isAliasAttr(a) || chainHasAttr(def, a)) {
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
      Sema_noteEarlierDecl(s, def, true);
    }
    dropAttrEffect(d, a->kind);
  }
  d->extra->attrs = kept ? attrs : NULL;
  d->extra->attrCount = kept;
}

void Sema_mergeAttrs(Sema *s, Decl *d, const Decl *old) {
  checkAttrsAfterDefinition(s, d, old);
  const DeclExtra *oldExtra = Decl_extra(old);
  if (d->ownAsmLabel && oldExtra->asmLabel.data &&
      !StringRef_equals(d->extra->asmLabel, oldExtra->asmLabel)) {
    SourceMgr_reportError(s->sm, d->nameRange.start, "conflicting asm label");
    SourceMgr_reportNote(s->sm, oldExtra->asmLabelLoc, "previous declaration is here");
  }
  Sema_checkMergedSection(s, d, old);
}

/// Redeclare a typedef name (Clang's MergeTypedefNameDecl): C11 allows it with the same type, not
/// variably modified. The new one keeps the earlier one's `aligned` if it is larger than its own,
/// and its `warn_unused_result`.
///
/// \param s The state.
/// \param d The new typedef.
/// \param old The visible typedef of the same name.
static void redeclareTypedef(Sema *s, Decl *d, Decl *old) {
  if (old->invalid) {
    Sema_keepConflicting(s, d);
    return;
  }
  QualType oldType = TypedefType_underlying(old->type);
  QualType newType = TypedefType_underlying(d->type);
  // Types with an error in it are not compared: the latest one counts.
  bool typeHasError = QualType_hasError(oldType) || QualType_hasError(newType);
  if (!typeHasError && QualType_isVariablyModified(newType)) {
    // C11 6.7p3.
    Sema_error(
        s, d->nameRange.start, "redefinition of typedef for variably-modified type %T", newType);
    Sema_noteEarlierDecl(s, old, true);
    Sema_keepConflicting(s, d);
    return;
  }
  if (!typeHasError && !QualType_isSame(oldType, newType)) {
    Sema_error(
        s,
        d->nameRange.start,
        "typedef redefinition with different types (%T vs %T)",
        newType,
        oldType);
    Sema_noteEarlierDecl(s, old, true);
    Sema_keepConflicting(s, d);
    return;
  }
  // The larger `aligned` of the two stays, as in Clang (mergeAlignedAttrs()) and GCC; and
  // `warn_unused_result`.
  QualType type = d->type;
  unsigned align = old->alignedAttr > d->alignedAttr ? old->alignedAttr : d->alignedAttr;
  if (old->warnUnusedResult || d->warnUnusedResult)
    type = TypeTable_warnedTypedef(s->types, d->ident->name, newType, align);
  else if (align != d->alignedAttr)
    type = TypeTable_typedef(s->types, d->ident->name, newType, align);
  Sema_linkRedeclaration(s, d, old, type);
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
/// \return whether an error is in what it is written with (see QualType_error()): not of an array
///   whose bound its initializer leaves unknown (`int a[] = {f(1, 2)};`), whose type is like no
///   other.
static bool hasWrittenError(QualType t) {
  bool unknownBound = QualType_kind(t) == TY_ARRAY && ArrayType_bound(t) == ARRAY_BOUND_ERROR &&
      !ArrayType_sizeExpr(t);
  return QualType_error(unknownBound ? ArrayType_elementAsWritten(t) : t) != TYPE_ERROR_NONE;
}

/// Compare the type of a new declaration of an object with that of an earlier one, and take over
/// what it adds (Clang's MergeVarDeclTypes()). Nothing is compared with an invalid declaration's
/// type, nor two of which one has an error in it: the new one's stays.
///
/// \param s The state.
/// \param d The new declaration.
/// \param old The earlier one.
/// \param merge Whether the composite type is taken over (C11 6.2.7p4).
/// \param type The type of \p d so far; receives the composite type.
/// \return false after `redeclaration of 'x' with a different type`: \p d is then dealt with.
static bool mergeVarType(Sema *s, Decl *d, const Decl *old, bool merge, QualType *type) {
  if (old->invalid || hasWrittenError(old->type) || hasWrittenError(*type))
    return true;
  if (!QualType_compatible(old->type, *type)) {
    Sema_error(
        s,
        d->nameRange.start,
        d->definition != DEF_NONE ? "redefinition of '%s' with a different type: %T vs %T"
                                  : "redeclaration of '%s' with a different type: %T vs %T",
        Decl_name(d),
        *type,
        old->type);
    Sema_notePreviousDecl(s, old);
    Sema_keepConflicting(s, d);
    return false;
  }
  // Objects: the later declaration's type is preferred.
  if (merge)
    *type = TypeTable_composite(s->types, old->type, *type);
  return true;
}

/// \param s The state.
/// \param d A new declaration of an object.
/// \param old The declaration found for it.
/// \return the format of Clang's error if the storage classes of the two make the new one invalid,
///   which receives the name; NULL if they do not.
static const char *storageConflict(const Sema *s, const Decl *d, const Decl *old) {
  bool isExtern = (d->storage & SC_EXTERN) != 0;
  bool isStatic = (d->storage & SC_STATIC) != 0;
  bool oldLinked = old->linkage != LINKAGE_NONE;
  if (isStatic && old->linkage == LINKAGE_EXTERNAL)
    return "static declaration of '%s' follows non-static declaration";
  // `extern` takes the linkage of the earlier declaration (C11 6.2.2p4); without `extern` or
  // `static` an object has external linkage (6.2.2p5), which conflicts with a first `static`.
  if (!(isExtern && oldLinked) && !isStatic && (old->first->storage & SC_STATIC))
    return "non-static declaration of '%s' follows static declaration";
  if (isExtern)
    return oldLinked ? NULL : "extern declaration of '%s' follows non-extern declaration";
  if (Sema_atFileScope(s))
    return NULL;
  return oldLinked ? "non-extern declaration of '%s' follows extern declaration"
                   : "redefinition of '%s'";
}

/// Redeclare an object (Clang's MergeVarDecl). Its type is compared with that of the latest
/// declaration of the object, in whatever scope it was, then with that of the one found.
///
/// \param s The state.
/// \param d The new declaration.
/// \param old The declaration found for it, an object or a parameter.
/// \param merge Whether \p old was visible, so that its type is taken over (C11 6.2.7p4).
static void redeclareVar(Sema *s, Decl *d, Decl *old, bool merge) {
  Sema_mergeAttrs(s, d, old);
  if (d->invalid) {
    // An `alias` after a definition: nothing more is said of it.
    Sema_keepConflicting(s, d);
    return;
  }
  mergeAlignAs(s, d, old);
  QualType type = d->type;
  const DeclDefs *defs = old->kind == DECL_VAR ? Decl_defs(old) : NULL;
  if (defs && defs->newest && defs->newest != old) {
    // The type of one in another function is not taken over; Clang does not look whether one in the
    // same function is visible.
    bool near = !defs->newestBody || defs->newestBody == Sema_bodyNumber(s);
    if (!mergeVarType(s, d, defs->newest, merge && near, &type))
      return;
  }
  if (!mergeVarType(s, d, old, merge, &type))
    return;
  const char *conflict = storageConflict(s, d, old);
  if (conflict) {
    // An array of unknown bound has that of the earlier one, and nothing more is said of it.
    d->type = type;
    Sema_errorNamed(s, d, conflict);
    Sema_notePreviousDecl(s, old);
    Sema_keepConflicting(s, d);
    return;
  }
  bool newTls = (d->storage & SC_THREAD_LOCAL) != 0;
  if (newTls != ((old->storage & SC_THREAD_LOCAL) != 0)) {
    // An error, but Clang links the two all the same.
    Sema_errorNamed(
        s,
        d,
        newTls ? "thread-local declaration of '%s' follows non-thread-local declaration"
               : "non-thread-local declaration of '%s' follows thread-local declaration");
    Sema_notePreviousDecl(s, old);
  }
  Sema_linkRedeclaration(s, d, old, type);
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
  Sema_errorNamed(
      s,
      d,
      old->kind == DECL_ENUM_CONST ? "redefinition of enumerator '%s'" : "redefinition of '%s'");
  Sema_noteEarlierDecl(s, old, true);
  d->invalid = true;
  return false;
}

void Sema_errorOtherKind(Sema *s, const Decl *d, const Decl *old) {
  Sema_errorNamed(s, d, "redefinition of '%s' as different kind of symbol");
  if (old->nameRange.start && old->nameRange.start == d->nameRange.start) {
    SourceMgr_reportNote(
        s->sm,
        d->nameRange.start,
        "unguarded header; consider using #ifdef guards or #pragma once");
  }
  Sema_noteEarlierDecl(s, old, true);
}

/// Find what a new declaration is checked against, as Clang's HandleDeclarator() and
/// checkForConflictWithNonVisibleExternC() do: what the current scope has of its name; for one with
/// linkage in a block also what the scopes around have, but for names without linkage; the builtin
/// of the name, for an object with external linkage or a function of a block; else, for one with
/// linkage, the first declaration of a closed block (Ident::linked). The scopes around one that has
/// an invalid declaration with linkage (Decl::hidesLinked) are not looked into.
///
/// \param s The state.
/// \param d The new declaration, its own linkage known.
/// \param merge Receives whether what is found is visible, so that its type is taken over (C11
///   6.2.7p4): not one that a name without linkage hides.
/// \return the declaration, or NULL.
static Decl *findPrevious(Sema *s, const Decl *d, bool *merge) {
  *merge = true;
  Decl *old = previousDecl(Scope_lookupCurrent(&s->scopes, d->ident, NS_ORDINARY));
  if (old || d->linkage == LINKAGE_NONE)
    return old;
  bool fileScope = Sema_atFileScope(s);
  if (!fileScope) {
    old = Scope_lookup(d->ident, NS_ORDINARY);
    while (old && old->linkage == LINKAGE_NONE) {
      *merge = false;
      if (old->hidesLinked)
        return d->ident->linked;
      old = old->shadowed;
    }
    old = previousDecl(old);
    if (old)
      return old;
  }
  // A function of the file scope takes the place of the builtin, and is checked against its type
  // alone: Sema_checkBuiltinRedeclaration().
  if (d->linkage == LINKAGE_EXTERNAL && (d->kind == DECL_VAR || !fileScope)) {
    old = Sema_declareBuiltin(s, d->ident, d->nameRange);
    if (old)
      return old;
  }
  *merge = false;
  return d->ident->linked;
}

/// Declare an object, a function or a typedef name in the file scope or a block (see
/// Sema_declare()).
///
/// \param s The state.
/// \param d The declaration.
static void declareOrdinary(Sema *s, Decl *d) {
  assert(
      (d->kind == DECL_VAR || d->kind == DECL_FUNCTION || d->kind == DECL_TYPEDEF) &&
      "not a parameter nor an enumeration constant");
  assert(
      (d->kind != DECL_FUNCTION || d->invalid ||
       (d->u.function.hasPrototype || Decl_hasIdentifierList(d)) ==
           FunctionType_isPrototyped(d->type)) &&
      "a function's type has a prototype iff it has a parameter type list, or an identifier list "
      "in a definition");
  bool fileScope = Sema_atFileScope(s);
  if (d->kind == DECL_VAR && d->definition == DEF_NONE && !(d->storage & SC_EXTERN))
    d->definition = fileScope ? DEF_TENTATIVE : DEF_FULL;
  d->linkage = ownLinkage(s, d);
  d->inBlock = !fileScope;

  if (d->invalid) {
    // Not checked; an earlier declaration of the same scope stays in force.
    Sema_keepConflicting(s, d);
  } else {
    bool merge;
    Decl *old = findPrevious(s, d, &merge);
    if (d->kind == DECL_FUNCTION && (!old || old == d->ident->linked) &&
        !Sema_checkBuiltinRedeclaration(s, d)) {
      Sema_keepConflicting(s, d);
    } else if (!old) {
      Sema_makeVisible(s, d);
    } else if (old->kind != d->kind && !(d->kind == DECL_VAR && old->kind == DECL_PARAM)) {
      Sema_errorOtherKind(s, d, old);
      Sema_keepConflicting(s, d);
    } else if (d->kind == DECL_TYPEDEF) {
      redeclareTypedef(s, d, old);
    } else if (d->kind == DECL_VAR) {
      redeclareVar(s, d, old, merge);
    } else if (d->overloadable || (old->first->invalid ? old->overloadable : old->overloadSet)) {
      // An invalid entity found alone makes an overload set if it has the attribute.
      Sema_declareOverload(s, d, old, merge);
    } else {
      Sema_redeclareFunction(s, d, old, merge);
    }
  }
  if (d->kind == DECL_TYPEDEF)
    return;
  if (d->isAlias && d->linkage == LINKAGE_EXTERNAL && Decl_findAttr(d, ATTR_WEAKREF)) {
    // An error, which Sema_checkMergedAttrs() reports.
    d->isAlias = false;
    d->definition = DEF_NONE;
  }
  Decl_recordDefinition(d);
  if (!fileScope && d->first == d && !d->invalid && d->linkage == LINKAGE_EXTERNAL &&
      !d->ident->linked && !Sema_isBuiltinName(d->ident))
    d->ident->linked = d;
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
  Sema_noteEarlierDecl(s, old, false);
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
  case SCOPE_BLOCK:
  case SCOPE_CONTROL:
    declareOrdinary(s, d);
    return true;
  case SCOPE_PROTOTYPE:
  case SCOPE_TYPE_PROTOTYPE:
  case SCOPE_DECLARATION_LIST:
    assert(d->kind == DECL_PARAM && "only parameters are declared in a prototype");
    declareParam(s, d);
    return true;
  }
  assert(false && "unknown kind of scope");
  return true;
}
