/// \file Sema.c
/// Sema's state, the built-in typedefs, and the declarations of ordinary identifiers at file
/// scope: linkage (C11 6.2.2), composite types (6.2.7), definitions (6.9) and the diagnostics
/// Clang 18 gives for redeclarations.

#include "SemaTag.h"

#include "StringBuffer.h"

#include <assert.h>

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
  GrowableBuffer_init(&s->evalFrames_, 64 * sizeof(void *));
  GrowableBuffer_init(&s->evalResults_, 4096);
  GrowableBuffer_init(&s->evalOverflows_, 4 * sizeof(void *));
  Sema_initTags(s);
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
  PragmaPack_done(&s->pack);
  Scopes_done(&s->scopes);
}

// ---------------------------------------------------------------------------------------------
// Diagnostics

/// Report the note Clang attaches to an error about a redeclaration, at the earlier
/// declaration's name: `previous definition is here` or `previous declaration is here`. An
/// implicit declaration has no location and gets none, as in Clang.
///
/// \param s The state.
/// \param old The earlier declaration.
/// \param asDefinition Whether to say `definition`.
static void notePrevious(Sema *s, const Decl *old, bool asDefinition) {
  if (old->implicit)
    return;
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

/// Report an error at \p d's name whose text names it and two types, each quoted as Clang
/// quotes types (see QualType_printQuoted()).
///
/// \param s The state.
/// \param d The declaration.
/// \param prefix The text before the types, a format with at most one `%s`, which receives the
///   name; without one the name is not printed.
/// \param a The first type.
/// \param between The text between the types.
/// \param b The second type.
/// \param suffix The text after them.
static void errorWithTypes(
    Sema *s,
    const Decl *d,
    const char *prefix,
    QualType a,
    const char *between,
    QualType b,
    const char *suffix) {
  StringBuffer msg;
  StringBuffer_init(&msg);
  StringBuffer_appendSprintf(&msg, prefix, Decl_name(d));
  QualType_printQuoted(a, &msg);
  StringBuffer_append(&msg, between);
  QualType_printQuoted(b, &msg);
  StringBuffer_append(&msg, suffix);
  SourceMgr_reportError(s->sm, d->nameRange.start, "%s", msg.data);
  StringBuffer_done(&msg);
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
/// \param d The new declaration.
/// \param old The earlier one.
static void inheritAttrs(Decl *d, const Decl *old) {
  if (!d->asmLabel.data) {
    d->asmLabel = old->asmLabel;
    d->asmLabelLoc = old->asmLabelLoc;
  }
  if (!d->deprecated) {
    d->deprecated = old->deprecated;
    d->deprecatedMessage = old->deprecatedMessage;
  }
  // The larger alignment wins, as in Clang's mergeAlignedAttrs().
  if (old->alignedAttr > d->alignedAttr)
    d->alignedAttr = old->alignedAttr;
  d->noreturn = d->noreturn || old->noreturn;
  d->unused = d->unused || old->unused;
  d->mayAlias = d->mayAlias || old->mayAlias;
  d->gnuInline = d->gnuInline || old->gnuInline;
  d->transparentUnion = d->transparentUnion || old->transparentUnion;
}

/// Link \p d to \p old, whose redeclaration it is, give it the composite type \p type,
/// \p old's linkage and the attributes it inherits, make it the visible declaration, and
/// report a second definition, unless the earlier one is a GNU89 inline definition.
///
/// \param s The state.
/// \param d The new declaration.
/// \param old The visible declaration of the same entity.
/// \param type The type to give \p d.
static void linkRedeclaration(Sema *s, Decl *d, Decl *old, QualType type) {
  d->prev = old;
  d->first = old->first;
  d->type = type;
  d->linkage = old->linkage;
  inheritAttrs(d, old);
  if (d->definition == DEF_FULL) {
    for (const Decl *p = old; p; p = p->prev) {
      // An invalid definition (an earlier redefinition) does not count, as in Clang.
      if (p->definition != DEF_FULL || p->invalid)
        continue;
      if (isGnuInlineDefinition(p))
        break;
      // Clang links a redefinition but marks it invalid.
      errorNamed(s, d, "redefinition of '%s'");
      notePrevious(s, p, true);
      d->invalid = true;
      break;
    }
  }
  Scope_declare(&s->scopes, d, NS_ORDINARY);
}

// ---------------------------------------------------------------------------------------------
// Attributes of redeclarations

/// \param a An attribute.
/// \param b Another.
/// \return whether they are the same attribute for Clang: of the same kind, or of the same name
///   among those subc does not act on; `aligned` and `_Alignas` are one, as in Clang.
static bool sameAttr(const Attr *a, const Attr *b) {
  bool alignA = a->kind == ATTR_ALIGNED || a->kind == ATTR_ALIGNAS;
  bool alignB = b->kind == ATTR_ALIGNED || b->kind == ATTR_ALIGNAS;
  if (alignA || alignB)
    return alignA == alignB;
  return a->kind == b->kind && (a->kind != ATTR_OTHER || a->info == b->info);
}

/// \param d A declaration.
/// \param a An attribute.
/// \return whether \p d or an earlier declaration of its entity keeps the attribute \p a is
///   (Decl::attrs, see sameAttr()), as Clang's hasAttr() finds one on a declaration or inherited
///   by it.
static bool chainHasAttr(const Decl *d, const Attr *a) {
  for (const Decl *p = d; p; p = p->prev) {
    for (size_t i = 0; i < p->attrCount; ++i) {
      if (sameAttr(p->attrs[i], a))
        return true;
    }
  }
  return false;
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
    break;
  case ATTR_ALIGNED:
    d->alignedAttr = 0;
    break;
  case ATTR_DEPRECATED:
    d->deprecated = false;
    d->deprecatedMessage = StringRef_empty();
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
  const Decl *def = old;
  while (def && def->definition != DEF_FULL)
    def = def->prev;
  if (!def)
    return;
  if (d->ownAsmLabel && !def->asmLabel.data) {
    SourceMgr_reportWarning(
        s->sm,
        d->asmLabelLoc,
        WARN_ATTRIBUTE_AFTER_DEFINITION,
        "attribute declaration must precede definition");
    notePrevious(s, def, true);
    d->asmLabel = StringRef_empty();
    d->ownAsmLabel = false;
  }
  size_t kept = 0;
  const Attr **attrs = NULL;
  for (size_t i = 0; i < d->attrCount; ++i) {
    const Attr *a = d->attrs[i];
    if (chainHasAttr(def, a)) {
      if (!attrs)
        attrs = BumpAlloc_alloc(s->alloc, d->attrCount * sizeof(*attrs));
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
  d->attrs = kept ? attrs : NULL;
  d->attrCount = kept;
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
  if (d->ownAsmLabel && old->asmLabel.data && !StringRef_equals(d->asmLabel, old->asmLabel)) {
    SourceMgr_reportError(s->sm, d->nameRange.start, "conflicting asm label");
    SourceMgr_reportNote(s->sm, old->asmLabelLoc, "previous declaration is here");
  }
}

/// Redeclare a typedef name (Clang's MergeTypedefNameDecl): C11 allows it with the same type.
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
  if (!QualType_isSameIgnoringAlignment(oldType, newType)) {
    errorWithTypes(
        s, d, "typedef redefinition with different types (", newType, " vs ", oldType, ")");
    notePrevious(s, old, true);
    keepConflicting(s, d);
    return;
  }
  linkRedeclaration(s, d, old, d->type);
}

/// \param d An object declaration with `_Alignas`.
/// \return the alignment its `_Alignas` requires: the value, or for `_Alignas(0)` that of its
///   type, as Clang reads it.
static unsigned requiredAlignment(const Decl *d) {
  if (d->alignAs || !QualType_isComplete(d->type))
    return d->alignAs;
  return QualType_alignOf(d->type);
}

/// Merge the `_Alignas` of an object's redeclaration with the earlier declaration's, as Clang's
/// mergeAlignedAttrs() does (C11 6.7.5p7): when both have one, the alignments must be the same,
/// else `redeclaration has different alignment requirement (N vs M)` at the new one's last
/// `_Alignas`, with the note `previous declaration is here` at the earlier one's; a definition
/// (a tentative one included) without one after a declaration with one is `'_Alignas' must be
/// specified on definition if it is specified on any declaration` at its name, with the note
/// `declared with '_Alignas' attribute here`. The new declaration then inherits the earlier
/// one's `_Alignas` if it has none or a weaker one.
///
/// \param s The state.
/// \param d The new declaration.
/// \param old The earlier declaration of the same object.
static void mergeAlignAs(Sema *s, Decl *d, const Decl *old) {
  if (!old->hasAlignAs)
    return;
  if (d->ownAlignAs) {
    unsigned oldAlign = old->alignAs ? old->alignAs : requiredAlignment(d);
    unsigned newAlign = requiredAlignment(d);
    if (oldAlign != newAlign) {
      SourceMgr_reportError(
          s->sm,
          d->alignAsLoc,
          "redeclaration has different alignment requirement (%u vs %u)",
          newAlign,
          oldAlign);
      SourceMgr_reportNote(s->sm, old->alignAsLoc, "previous declaration is here");
    }
  } else if (d->definition != DEF_NONE) {
    SourceMgr_reportError(
        s->sm,
        d->nameRange.start,
        "'_Alignas' must be specified on definition if it is specified on any declaration");
    SourceMgr_reportNote(s->sm, old->alignAsLoc, "declared with '_Alignas' attribute here");
  }
  if (!d->hasAlignAs || old->alignAs > d->alignAs)
    d->alignAsLoc = old->alignAsLoc;
  if (old->alignAs > d->alignAs)
    d->alignAs = old->alignAs;
  d->hasAlignAs = true;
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
  // Clang compares no type with an invalid declaration's, and keeps the new one's.
  if (!old->invalid) {
    if (!QualType_compatible(old->type, d->type)) {
      errorWithTypes(
          s,
          d,
          d->definition != DEF_NONE ? "redefinition of '%s' with a different type: "
                                    : "redeclaration of '%s' with a different type: ",
          d->type,
          " vs ",
          old->type,
          "");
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
  if (newProto != oldProto) {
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
  return QualType_isSameIgnoringAlignment(QualType_unqualified(a), QualType_unqualified(b));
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

/// \param head The visible declaration of a name at file scope, a function.
/// \return whether a function of the name has the `overloadable` attribute: the name is then
///   an overload set (Clang's AllowOverloadingOfFunction()).
static bool isOverloadSet(const Decl *head) {
  for (const Decl *p = head; p; p = p->shadowed) {
    if (p->kind == DECL_FUNCTION && p->overloadable)
      return true;
  }
  return false;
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
  // Only the file scope is open: every declaration of the chain is at file scope.
  for (Decl *p = head; p; p = p->shadowed) {
    if (p->kind != DECL_FUNCTION)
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
  Scope_declare(&s->scopes, d, NS_ORDINARY);
}

bool Sema_declare(Sema *s, Decl *d) {
  assert(Scope_currentKind(&s->scopes) == SCOPE_FILE && "only the file scope is open");
  assert(d->ident && "an unnamed declaration");
  assert(
      (d->kind == DECL_VAR || d->kind == DECL_FUNCTION || d->kind == DECL_TYPEDEF ||
       d->kind == DECL_ENUM_CONST) &&
      "not an ordinary identifier");
  assert(
      (d->kind != DECL_FUNCTION || d->invalid ||
       d->u.function.hasPrototype == FunctionType_isPrototyped(d->type)) &&
      "a function's type has a prototype iff it has a parameter type list");
  if (d->kind == DECL_VAR && d->definition == DEF_NONE && !(d->storage & SC_EXTERN))
    d->definition = DEF_TENTATIVE;
  d->linkage = ownLinkage(d);

  Decl *old = Scope_lookupCurrent(&s->scopes, d->ident, NS_ORDINARY);
  if (!old) {
    Scope_declare(&s->scopes, d, NS_ORDINARY);
    return true;
  }
  if (d->kind == DECL_ENUM_CONST) {
    // Clang reports it and leaves the constant out (ActOnEnumConstant).
    errorNamed(
        s,
        d,
        old->kind == DECL_ENUM_CONST ? "redefinition of enumerator '%s'" : "redefinition of '%s'");
    notePrevious(s, old, true);
    d->invalid = true;
    return false;
  }
  if (d->invalid) {
    // Not checked; the earlier declaration stays in force.
    Scope_recordHidden(&s->scopes, d);
    return true;
  }
  if (old->kind != d->kind) {
    errorNamed(s, d, "redefinition of '%s' as different kind of symbol");
    notePrevious(s, old, true);
    keepConflicting(s, d);
    return true;
  }
  switch (d->kind) {
  case DECL_TYPEDEF:
    redeclareTypedef(s, d, old);
    break;
  case DECL_VAR:
    redeclareVar(s, d, old);
    break;
  case DECL_FUNCTION:
    if (d->overloadable || isOverloadSet(old))
      declareOverload(s, d, old);
    else
      redeclareFunction(s, d, old);
    break;
  default:
    assert(false && "not reached");
    break;
  }
  return true;
}

unsigned Sema_setUnevaluated(Sema *s, unsigned depth) {
  unsigned before = s->unevaluated;
  s->unevaluated = depth;
  return before;
}

void Sema_pushScope(Sema *s, ScopeKind kind) {
  assert(kind != SCOPE_FILE && "the file scope is opened by Sema_init()");
  Scope_push(&s->scopes, kind);
}

void Sema_popScope(Sema *s) {
  assert(Scope_currentKind(&s->scopes) != SCOPE_FILE && "the file scope stays open");
  Scope_pop(&s->scopes);
}
