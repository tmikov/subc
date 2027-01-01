/// \file SemaAttrEntity.c
/// The attributes of objects and functions that say how they are linked, called or generated, as
/// Clang 18 takes them: first each where it is written, on a declaration not made yet (its
/// ProcessDeclAttribute()), then what depends on the earlier declarations of the entity and on the
/// initializer (its checkAttributesAfterMerging(), CheckConstPureAttributesUsage(),
/// FinalizeDeclaration() and UnifySection()).

#include "SemaAttrInternal.h"
#include "SemaExprInternal.h"
#include "SemaRedeclInternal.h"
#include "SemaTagInternal.h"

#include <stdlib.h>
#include <string.h>

/// \param a An attribute with a name.
/// \return its name as written.
static const char *nameOf(const Attr *a) {
  return a->name->name->str.data;
}

/// \param owner A declaration with a declarator.
/// \return its name for a diagnostic: empty for one without a name (a parameter), as in Clang.
static const char *nameOfOwner(const AttrOwner *owner) {
  const Ident *ident = owner->d->ident;
  return ident ? ident->name->str.data : "";
}

QualType Sema_functionTypeOf(QualType type) {
  if (QualType_kind(type) == TY_POINTER)
    type = PointerType_pointee(type);
  else if (QualType_kind(type) == TY_BLOCK_POINTER)
    type = BlockPointerType_pointee(type);
  return QualType_kind(type) == TY_FUNCTION ? type : (QualType){NULL, 0};
}

// ---------------------------------------------------------------------------------------------
// Where they are written

/// `cleanup(f)` on an automatic object (see Sema_actOnEntityAttr()).
///
/// \param s The state.
/// \param a The attribute, with one argument.
/// \param type The type of the object, before its initializer completes it.
/// \return the function, or NULL after an error.
static Decl *cleanupFunction(Sema *s, const Attr *a, QualType type) {
  const Expr *e = Attr_firstArg(a)->expr;
  // The parser has reported it.
  if (!e)
    return NULL;
  SMLoc loc = e->loc;
  Decl *fn = NULL;
  const char *name = NULL;
  if (e->kind == EXPR_DECL_REF) {
    fn = e->u.declRef.decl;
    name = Decl_name(fn);
  } else if (e->kind == EXPR_ENUM_CONST) {
    name = Decl_name(e->u.enumConst.decl);
  } else if (e->kind == EXPR_OVERLOAD_REF) {
    SourceMgr_reportError(
        s->sm,
        loc,
        "'cleanup' argument '%s' is not a single function",
        Decl_name(e->u.declRef.decl));
    Decl **candidates;
    size_t count = Sema_overloadCandidates(e->u.declRef.decl, &candidates);
    for (size_t i = 0; i < count; ++i)
      SourceMgr_reportNote(s->sm, candidates[i]->nameRange.start, "candidate function");
    free(candidates);
    return NULL;
  }
  if (!name) {
    SourceMgr_reportError(s->sm, loc, "'cleanup' argument is not a function");
    return NULL;
  }
  if (!fn || fn->kind != DECL_FUNCTION) {
    SourceMgr_reportError(s->sm, loc, "'cleanup' argument '%s' is not a function", name);
    return NULL;
  }
  if (!FunctionType_isPrototyped(fn->type) || FunctionType_paramCount(fn->type) != 1) {
    SourceMgr_reportError(s->sm, loc, "'cleanup' function '%s' must take 1 parameter", name);
    return NULL;
  }
  QualType param = FunctionType_paramAsWritten(fn->type, 0);
  QualType address = TypeTable_pointer(s->types, type);
  CastKind cast;
  if (Sema_assignmentConstraints(s, param, address, &cast) != ASSIGN_COMPATIBLE) {
    Sema_error(
        s,
        loc,
        "'cleanup' function '%s' parameter has type %T which is incompatible with type %T",
        name,
        param,
        address);
    return NULL;
  }
  return fn;
}

/// Check the name of a section as LLVM's MCSectionMachO::ParseSectionSpecifier() does for the macOS
/// targets, but for the type and the attributes of the section that may follow its name.
///
/// \param s The state.
/// \param a The `section` attribute.
/// \return whether it is right.
static bool checkMachOSection(Sema *s, const Attr *a) {
  StringRef text = Attr_firstArg(a)->string;
  const char *comma = memchr(text.data, ',', text.length);
  size_t length = 0;
  if (comma) {
    const char *p = comma + 1, *end = text.data + text.length;
    const char *next = memchr(p, ',', (size_t)(end - p));
    if (next)
      end = next;
    while (p < end && (*p == ' ' || (*p >= '\t' && *p <= '\r')))
      ++p;
    while (p < end && (end[-1] == ' ' || (end[-1] >= '\t' && end[-1] <= '\r')))
      --end;
    length = (size_t)(end - p);
  }
  if (length && length <= 16)
    return true;
  SourceMgr_reportError(
      s->sm,
      Attr_firstArg(a)->range.start,
      "argument to 'section' attribute is not valid for this target: mach-o section specifier "
      "requires a %s",
      length ? "section whose length is between 1 and 16 characters"
             : "segment and section separated by a comma");
  return false;
}

/// Report two `section` attributes of an entity with different names.
///
/// \param s The state.
/// \param kept The one that stays.
/// \param other The other one, earlier or later.
static void warnSectionMismatch(Sema *s, const Attr *kept, const Attr *other) {
  SourceMgr_reportWarning(
      s->sm, kept->loc, WARN_SECTION, "section does not match previous declaration");
  SourceMgr_reportNote(s->sm, other->loc, "previous attribute is here");
}

/// How the contents of a section are used, which must be the same for all that is in it.
enum {
  /// It holds functions.
  SECTION_EXECUTED = 1,
  /// It holds objects that may be written to.
  SECTION_WRITTEN = 2,
};

/// What is known of a named section (see Sema::sections_).
typedef struct SectionUse {
  /// The first declaration that is in it.
  SMLoc loc;
  /// Its name.
  const char *name;
  /// How its contents are used: SECTION_* bits.
  unsigned flags;
} SectionUse;

/// Put an object or a function in the section of its attribute: all that is in a section must be
/// used in the same way, else it is `'x' causes a section type conflict with 'y'` with the note
/// `declared here`.
///
/// \param s The state.
/// \param a The attribute.
/// \param ident The name of the declaration.
/// \param loc Where that name is.
/// \param flags How it is used: SECTION_* bits.
static void enterSection(Sema *s, const Attr *a, const Ident *ident, SMLoc loc, unsigned flags) {
  bool isNew;
  StringRefVoidTableEntry *entry =
      StringRefVoidTable_insertKey(&s->sections_, Attr_firstArg(a)->string, &isNew);
  if (isNew) {
    SectionUse *made = BumpAlloc_alloc(s->alloc, sizeof(*made));
    *made = (SectionUse){loc, ident->name->str.data, flags};
    entry->value = made;
    return;
  }
  const SectionUse *use = entry->value;
  if (use->flags == flags)
    return;
  SourceMgr_reportError(
      s->sm,
      loc,
      "'%s' causes a section type conflict with '%s'",
      ident->name->str.data,
      use->name);
  SourceMgr_reportNote(s->sm, use->loc, "declared here");
}

/// `section("name")` (see Sema_actOnEntityAttr()).
///
/// \param s The state.
/// \param owner The declaration.
/// \param a The attribute.
/// \param out What the attributes give.
/// \return whether it stays.
static bool actOnSection(Sema *s, const AttrOwner *owner, const Attr *a, DeclAttrs *out) {
  if (TypeTable_target(s->types)->os != TARGET_SYS_LINUX && !checkMachOSection(s, a))
    return false;
  if (out->section) {
    if (!StringRef_equals(Attr_firstArg(out->section)->string, Attr_firstArg(a)->string))
      warnSectionMismatch(s, out->section, a);
    return false;
  }
  out->section = a;
  if (owner->kind == DECL_FUNCTION)
    enterSection(s, a, owner->d->ident, owner->d->nameRange.start, SECTION_EXECUTED);
  return true;
}

/// Mark the target of an `alias` as used, if it is declared at file scope.
///
/// \param s The state.
/// \param name Its name.
static void markAliasTarget(Sema *s, StringRef name) {
  const Ident *id = IdentTable_get(s->idents, StringTable_getString(s->strings, name));
  Decl *d = Scope_lookupFile(id, NS_ORDINARY);
  if (d && (d->kind == DECL_VAR || d->kind == DECL_FUNCTION))
    d->first->used = true;
}

/// `alias("name")` or `ifunc("name")` (see Sema_actOnEntityAttr()).
///
/// \param s The state.
/// \param owner The declaration.
/// \param a The attribute.
/// \param out What the attributes give.
/// \return whether it stays.
static bool actOnAlias(Sema *s, const AttrOwner *owner, const Attr *a, DeclAttrs *out) {
  bool isAlias = a->kind == ATTR_ALIAS;
  if (isAlias && TypeTable_target(s->types)->os != TARGET_SYS_LINUX) {
    SourceMgr_reportError(s->sm, a->loc, "aliases are not supported on darwin");
    return false;
  }
  // An object with internal linkage that has an initializer is reported after it.
  bool isDefinition = owner->kind == DECL_FUNCTION
      ? owner->d->isDefinition
      : Sema_atFileScope(s) && !(owner->ds->storageClass & (SC_EXTERN | SC_STATIC));
  // A second one is on a definition too.
  if (isDefinition || out->alias) {
    SourceMgr_reportError(
        s->sm,
        a->loc,
        "definition '%s' cannot also be an %s",
        nameOfOwner(owner),
        isAlias ? "alias" : "ifunc");
    out->aliasOnDefinition = owner->kind == DECL_FUNCTION && isDefinition;
    return false;
  }
  if (isAlias)
    markAliasTarget(s, Attr_firstArg(a)->string);
  if (!out->alias)
    out->alias = a;
  return true;
}

bool Sema_actOnEntityAttr(Sema *s, const AttrOwner *owner, const Attr *a, DeclAttrs *out) {
  switch (a->kind) {
  case ATTR_CLEANUP: {
    Decl *fn = cleanupFunction(s, a, *owner->type);
    if (!out->cleanup)
      out->cleanup = fn;
    return fn != NULL;
  }
  case ATTR_SECTION:
    return actOnSection(s, owner, a, out);
  case ATTR_ALIAS:
  case ATTR_IFUNC:
    return actOnAlias(s, owner, a, out);
  case ATTR_WEAK_IMPORT:
    if (owner->kind == DECL_FUNCTION ||
        (owner->kind == DECL_VAR && (owner->ds->storageClass & SC_EXTERN)))
      return true;
    // An enumeration is let pass where a deployment target may lack it.
    if (owner->kind == DECL_VAR || owner->kind == DECL_PARAM)
      Sema_warnIgnoredAttr(s, a, "'%s' attribute cannot be specified on a definition");
    else if (!(owner->on & ATTR_ON_ENUM) || TypeTable_target(s->types)->os != TARGET_SYS_MACOS)
      Sema_warnIgnoredAttr(s, a, "'%s' attribute only applies to variables and functions");
    return false;
  case ATTR_WEAKREF:
    // Clang takes a declaration with linkage in a block for one of the file scope here.
    if (!Sema_atFileScope(s) && owner->kind == DECL_VAR && !(owner->ds->storageClass & SC_EXTERN)) {
      SourceMgr_reportError(
          s->sm,
          a->loc,
          "weakref declaration of '%s' must be in a global context",
          nameOfOwner(owner));
      return false;
    }
    out->weakref = a;
    if (a->argCount && !out->alias)
      out->alias = a;
    return true;
  case ATTR_TLS_MODEL: {
    static const char *const kModels[] = {
        "global-dynamic", "local-dynamic", "initial-exec", "local-exec"};
    for (size_t i = 0; i < sizeof(kModels) / sizeof(kModels[0]); ++i) {
      if (StringRef_equals(Attr_firstArg(a)->string, StringRef_fromCString(kModels[i])))
        return true;
    }
    SourceMgr_reportError(
        s->sm,
        Attr_firstArg(a)->range.start,
        "tls_model must be \"global-dynamic\", \"local-dynamic\", \"initial-exec\" or "
        "\"local-exec\"");
    return false;
  }
  case ATTR_PURE:
    out->isPure = true;
    return true;
  case ATTR_CONST:
    out->isConst = true;
    return true;
  case ATTR_WARN_UNUSED_RESULT: {
    QualType fn = Sema_functionTypeOf(*owner->type);
    if (fn.type && QualType_kind(FunctionType_return(fn)) == TY_VOID) {
      Sema_warnIgnoredAttr(
          s, a, "attribute '%s' cannot be applied to functions without return value");
      return false;
    }
    out->warnUnusedResult = true;
    return true;
  }
  case ATTR_POINTER_RESULT: {
    QualType fn = Sema_functionTypeOf(*owner->type);
    if (fn.type && QualType_kind(FunctionType_return(fn)) != TY_POINTER) {
      bool orReferences =
          !strcmp(a->info->name, "alloc_align") || !strcmp(a->info->name, "assume_aligned");
      Sema_warnIgnoredAttr(
          s,
          a,
          orReferences
              ? "'%s' attribute only applies to return values that are pointers or references"
              : "'%s' attribute only applies to return values that are pointers");
      return false;
    }
    if (!strcmp(a->info->name, "alloc_size"))
      out->allocSize = true;
    return true;
  }
  case ATTR_RETURNS_NONNULL: {
    QualType fn = Sema_functionTypeOf(*owner->type);
    if (fn.type && !Sema_isNonNullType(FunctionType_return(fn))) {
      Sema_warnIgnoredAttr(s, a, "'%s' attribute only applies to return values that are pointers");
      return false;
    }
    if (!out->returnsNonNullLoc)
      out->returnsNonNullLoc = a->loc;
    return true;
  }
  case ATTR_NONNULL:
  case ATTR_SENTINEL:
    return Sema_actOnCallAttr(s, owner, a, out);
  case ATTR_NOMERGE:
    if (owner->kind != DECL_FUNCTION &&
        (QualType_kind(*owner->type) != TY_POINTER || !Sema_functionTypeOf(*owner->type).type)) {
      SourceMgr_reportWarning(
          s->sm,
          a->loc,
          WARN_IGNORED_ATTRIBUTE,
          "'%s' attribute is ignored because '%s' is not a function pointer",
          nameOf(a),
          nameOfOwner(owner));
      return false;
    }
    return true;
  default:
    // `weak`, `naked`, `used`: what they need is not known yet.
    return true;
  }
}

void Sema_finishAttrList(Sema *s, const AttrOwner *owner, const Attr *first, DeclAttrs *out) {
  if (!out->weakref || (out->alias && out->alias->kind != ATTR_IFUNC))
    return;
  SourceMgr_reportError(
      s->sm,
      first->loc,
      "weakref declaration of '%s' must also have an alias attribute",
      nameOfOwner(owner));
  size_t n = 0;
  for (size_t i = 0; i < out->keptCount; ++i) {
    if (out->kept[i]->kind != ATTR_WEAKREF)
      out->kept[n++] = out->kept[i];
  }
  out->keptCount = n;
  out->weakref = NULL;
}

// ---------------------------------------------------------------------------------------------
// Once the declaration is merged with the earlier ones

/// \param list Attributes a declaration keeps.
/// \param count Their number.
/// \param kind A kind.
/// \return the first of that kind, or NULL.
static const Attr *findIn(const Attr *const *list, size_t count, AttrKind kind) {
  for (size_t i = 0; i < count; ++i) {
    if (list[i]->kind == kind)
      return list[i];
  }
  return NULL;
}

/// \param list Attributes a declaration keeps.
/// \param count Their number.
/// \param name A name, as in the table of attributes.
/// \return the first of that name, or NULL.
static const Attr *findNamed(const Attr *const *list, size_t count, const char *name) {
  for (size_t i = 0; i < count; ++i) {
    if (list[i]->info && strcmp(list[i]->info->name, name) == 0)
      return list[i];
  }
  return NULL;
}

const Attr *Decl_findAttr(const Decl *d, AttrKind kind) {
  const DeclExtra *extra = Decl_extra(d);
  const Attr *own = findIn(extra->attrs, extra->attrCount, kind);
  return own ? own : findIn(extra->inherited, extra->inheritedCount, kind);
}

/// Take the attributes of a kind out of those \p d keeps of its own.
///
/// \param s The state.
/// \param d The declaration.
/// \param kind The kind.
static void dropAttr(Sema *s, Decl *d, AttrKind kind) {
  if (!findIn(Decl_extra(d)->attrs, Decl_extra(d)->attrCount, kind))
    return;
  DeclExtra *extra = Decl_extraForWrite(d, s->alloc);
  // The list may be shared with other declarations.
  const Attr **list = BumpAlloc_alloc(s->alloc, extra->attrCount * sizeof(*list));
  size_t n = 0;
  for (size_t i = 0; i < extra->attrCount; ++i) {
    if (extra->attrs[i]->kind != kind)
      list[n++] = extra->attrs[i];
  }
  extra->attrs = list;
  extra->attrCount = n;
}

void Sema_checkPureUsage(Sema *s, Decl *fn) {
  // The attributes written on it alone, as in Clang.
  if (!fn->isPure && !fn->isConst)
    return;
  SMLoc loc = fn->nameRange.start;
  bool isConst = fn->isConst;
  if (fn->isPure && isConst) {
    SourceMgr_reportWarning(
        s->sm,
        loc,
        WARN_IGNORED_ATTRIBUTE,
        "'const' attribute imposes more restrictions; 'pure' attribute ignored");
    fn->isPure = false;
    dropAttr(s, fn, ATTR_PURE);
  }
  if (QualType_kind(fn->type) == TY_FUNCTION &&
      QualType_kind(FunctionType_return(fn->type)) == TY_VOID) {
    SourceMgr_reportWarning(
        s->sm,
        loc,
        WARN_IGNORED_ATTRIBUTE,
        "'%s' attribute on function returning 'void'; attribute ignored",
        isConst ? "const" : "pure");
    fn->isPure = fn->isConst = false;
    dropAttr(s, fn, ATTR_PURE);
    dropAttr(s, fn, ATTR_CONST);
  }
}

/// \param d An object or a function.
/// \return the attribute written on it that makes it a name of another one: `alias` or
///   `weakref("target")`; NULL for none.
static const Attr *aliasOf(const Decl *d) {
  const DeclExtra *extra = Decl_extra(d);
  const Attr *a = findIn(extra->attrs, extra->attrCount, ATTR_ALIAS);
  if (a)
    return a;
  a = findIn(extra->attrs, extra->attrCount, ATTR_WEAKREF);
  return a && a->argCount ? a : NULL;
}

void Sema_checkMergedAttrs(Sema *s, Decl *d, bool hasBody) {
  const DeclExtra *extra = Decl_extra(d);
  if (!extra->attrCount && !extra->inheritedCount)
    return;
  // Its own: a `static` function after a GNU89 inline definition that is weak is right.
  const Attr *a = findIn(extra->attrs, extra->attrCount, ATTR_WEAK);
  if (a && d->linkage != LINKAGE_EXTERNAL) {
    SourceMgr_reportError(s->sm, a->loc, "weak declaration cannot have internal linkage");
    dropAttr(s, d, ATTR_WEAK);
  }
  a = Decl_findAttr(d, ATTR_WEAKREF);
  if (a && d->linkage == LINKAGE_EXTERNAL) {
    SourceMgr_reportError(s->sm, a->loc, "weakref declaration must have internal linkage");
    dropAttr(s, d, ATTR_WEAKREF);
    dropAttr(s, d, ATTR_ALIAS);
  }
  // `weakref("name")` of a function: its `alias` was checked when it was applied.
  a = aliasOf(d);
  if (a && (hasBody || (d->kind == DECL_VAR && d->u.var.init))) {
    SourceMgr_reportError(s->sm, a->loc, "definition '%s' cannot also be an alias", Decl_name(d));
    dropAttr(s, d, ATTR_ALIAS);
    d->isAlias = false;
    if (hasBody && !d->invalid)
      Sema_invalidateDefinition(d);
  }
  if (d->kind != DECL_VAR)
    return;
  if (d->definition != DEF_NONE)
    return;
  // Not one the object has from an earlier declaration too.
  static const char *const kNames[] = {"used", "retain"};
  for (size_t i = 0; i < 2; ++i) {
    a = findNamed(extra->attrs, extra->attrCount, kNames[i]);
    if (a && !findNamed(extra->inherited, extra->inheritedCount, kNames[i]))
      Sema_warnIgnoredAttr(s, a, "'%s' attribute ignored on a non-definition declaration");
  }
}

void Sema_enterObjectSection(Sema *s, const Decl *d) {
  if (d->invalid || d->duration == STORAGE_AUTOMATIC)
    return;
  const Attr *a = Decl_findAttr(d, ATTR_SECTION);
  if (!a || (aliasOf(d) && !d->u.var.init))
    return;
  bool readOnly = QualType_hasElementQual(d->type, QUAL_CONST);
  enterSection(s, a, d->ident, d->nameRange.start, readOnly ? 0 : SECTION_WRITTEN);
}

void Sema_checkMergedSection(Sema *s, const Decl *d, const Decl *old) {
  const Attr *own = findIn(Decl_extra(d)->attrs, Decl_extra(d)->attrCount, ATTR_SECTION);
  const Attr *earlier = own ? Decl_findAttr(old, ATTR_SECTION) : NULL;
  if (own && !earlier && d->kind == DECL_VAR && d->definition == DEF_NONE) {
    SourceMgr_reportWarning(
        s->sm,
        d->nameRange.start,
        WARN_SECTION,
        "section attribute is specified on redeclared variable");
    Sema_noteEarlierDecl(s, old, false);
  }
  if (earlier && !StringRef_equals(Attr_firstArg(own)->string, Attr_firstArg(earlier)->string))
    warnSectionMismatch(s, own, earlier);
}
