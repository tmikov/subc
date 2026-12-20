/// \file SemaDecl.c
/// The declarations that declarators make at file scope and in prototypes (Clang's
/// HandleDeclarator() and ActOnParamDeclarator()): the constraints C11 puts on the specifiers of
/// each kind of declaration, checked and repaired as Clang 18 does and in its order; the checks
/// of a function definition's parameters, initializers (whose expressions are not supported
/// yet), and declarations without a declarator.

#include "SemaTagInternal.h"

#include "StringBuffer.h"

#include <assert.h>
#include <string.h>

// ---------------------------------------------------------------------------------------------
// Specifiers

/// \param ds The specifiers.
/// \param d The declarator.
/// \return the range of the declaration: from its first specifier (or its declarator, without
///   specifiers) to the end of the declarator.
static SMRange declRange(const DeclSpec *ds, const Declarator *d) {
  SMRange r = {ds->any ? ds->range.start : d->range.start, d->range.end};
  return r;
}

/// \param ds The specifiers.
/// \param d The declarator.
/// \return where the type of the declarator is reported missing: its name, or the start of the
///   specifiers for an abstract one.
static SMLoc declLoc(const DeclSpec *ds, const Declarator *d) {
  return d->ident ? d->nameRange.start : ds->range.start;
}

/// Record on \p decl what the specifiers say beside the type.
///
/// \param decl The declaration.
/// \param ds The specifiers, as the checks of its kind left them.
static void applySpecifiers(Decl *decl, const DeclSpec *ds) {
  decl->storage |= ds->storageClass | (ds->threadLocal ? SC_THREAD_LOCAL : 0);
  decl->isInline = ds->isInline;
  decl->noreturn = ds->isNoreturn;
  if (ds->invalid)
    decl->invalid = true;
}

/// `inline` on a declaration that is not of a function: Clang's error at the specifier, which
/// is dropped.
///
/// \param s The state.
/// \param ds The specifiers.
static void inlineNonFunction(Sema *s, DeclSpec *ds) {
  if (!ds->isInline)
    return;
  SourceMgr_reportError(s->sm, ds->inlineLoc, "'inline' can only appear on functions");
  ds->isInline = false;
}

/// `_Noreturn` on a declaration that is not of a function (Clang's DiagnoseFunctionSpecifiers()):
/// its error at the specifier, which is dropped.
///
/// \param s The state.
/// \param ds The specifiers.
static void noreturnNonFunction(Sema *s, DeclSpec *ds) {
  if (!ds->isNoreturn)
    return;
  SourceMgr_reportError(s->sm, ds->noreturnLoc, "'_Noreturn' can only appear on functions");
  ds->isNoreturn = false;
}

/// `_Alignas` on a declaration that cannot have it: \p message at each, which are dropped
/// (DeclSpec::alignAsDropped).
///
/// \param s The state.
/// \param ds The specifiers.
/// \param message Clang's error.
static void alignAsNotAllowed(Sema *s, DeclSpec *ds, const char *message) {
  if (ds->alignAsDropped)
    return;
  for (const Attr *a = ds->attrs.first; a; a = a->next) {
    if (a->kind == ATTR_ALIGNAS)
      SourceMgr_reportError(s->sm, a->loc, "%s", message);
  }
  ds->alignAsDropped = true;
}

/// The checks of Clang's ActOnTypedefDeclarator(): `_Noreturn`, `inline`, `_Alignas`.
///
/// \param s The state.
/// \param ds The specifiers.
static void checkTypedefSpecifiers(Sema *s, DeclSpec *ds) {
  noreturnNonFunction(s, ds);
  inlineNonFunction(s, ds);
  alignAsNotAllowed(s, ds, "'_Alignas' attribute only applies to variables and fields");
}

/// The checks of Clang's ActOnFunctionDeclarator() on the specifiers: `auto` or `register`
/// (`illegal storage class on function` at it, dropped, the declaration invalid),
/// `_Thread_local`, `_Alignas`.
///
/// \param s The state.
/// \param ds The specifiers.
/// \param d The declarator.
static void checkFunctionSpecifiers(Sema *s, DeclSpec *ds, Declarator *d) {
  if (ds->storageClass == SC_AUTO || ds->storageClass == SC_REGISTER) {
    SourceMgr_reportError(s->sm, ds->storageLoc, "illegal storage class on function");
    ds->storageClass = SC_NONE;
    ds->threadLocal = false;
    d->invalid = true;
  }
  if (ds->threadLocal) {
    SourceMgr_reportError(
        s->sm, ds->threadLoc, "'_Thread_local' is only allowed on variable declarations");
    ds->threadLocal = false;
  }
  alignAsNotAllowed(s, ds, "'_Alignas' attribute only applies to variables and fields");
}

/// The checks of Clang's ActOnVariableDeclarator() on the specifiers of an object at file
/// scope: `_Noreturn`, `auto` or `register` (C11 6.9p2: `illegal storage class on file-scoped
/// variable` at the name, the declaration invalid), `inline`, `_Alignas` with `register`.
///
/// \param s The state.
/// \param ds The specifiers.
/// \param d The declarator.
static void checkVarSpecifiers(Sema *s, DeclSpec *ds, Declarator *d) {
  noreturnNonFunction(s, ds);
  if (ds->storageClass == SC_AUTO || ds->storageClass == SC_REGISTER) {
    SourceMgr_reportError(
        s->sm, d->nameRange.start, "illegal storage class on file-scoped variable");
    d->invalid = true;
  }
  inlineNonFunction(s, ds);
  if (ds->storageClass == SC_REGISTER) {
    alignAsNotAllowed(
        s,
        ds,
        "'_Alignas' attribute cannot be applied to a variable with 'register' storage class");
  }
}

/// The checks of Clang's CheckMain() on the specifiers of `main`: `static` (a warning), `inline`
/// (an error), `_Noreturn` (an extension warning on by default, with a note).
///
/// \param s The state.
/// \param ds The specifiers.
static void checkMain(Sema *s, const DeclSpec *ds) {
  if (ds->storageClass == SC_STATIC) {
    SourceMgr_reportWarning(
        s->sm, ds->storageLoc, WARN_STATIC_MAIN, "'main' should not be declared static");
  }
  if (ds->isInline)
    SourceMgr_reportError(s->sm, ds->inlineLoc, "'main' is not allowed to be declared inline");
  if (ds->isNoreturn) {
    DiagnosticInfo note = {
        .kind = DIAG_KIND_NOTE, .message = "remove '_Noreturn'", .primaryLoc = ds->noreturnLoc};
    DiagnosticInfo info = {
        .kind = DIAG_KIND_WARNING,
        .warningId = WARN_NORETURN_MAIN,
        .message = "'main' is not allowed to be declared _Noreturn",
        .primaryLoc = ds->noreturnLoc};
    DiagnosticInfo_addNote(&info, &note);
    SourceMgr_reportDiagnostic(s->sm, &info);
  }
}

// ---------------------------------------------------------------------------------------------
// Declarators

/// Fold the variably modified type of a declaration at file scope, which cannot have one, as
/// Clang does (see Sema_actOnDeclarator()), and report it at the declaration's name.
///
/// \param s The state.
/// \param kind The kind of the declaration.
/// \param d Its declarator, named and valid.
/// \param type Its type, replaced by the folded one.
/// \return false if the declaration is invalid.
static bool foldFileScopeType(Sema *s, DeclKind kind, const Declarator *d, QualType *type) {
  SMLoc loc = d->nameRange.start;
  if (kind == DECL_FUNCTION) {
    if (!Sema_isVariablyModified(FunctionType_return(*type)))
      return true;
    SourceMgr_reportError(s->sm, loc, "function declaration cannot have variably modified type");
    return false;
  }
  QualType fixed;
  ConstValue bound;
  VMFold fold = Sema_foldVariablyModified(s, *type, &fixed, &bound);
  if (fold == VM_FOLD_NONE)
    return true;
  if (fold == VM_FOLD_FOLDED) {
    SourceMgr_reportWarning(
        s->sm,
        loc,
        WARN_VLA_FOLDED,
        "variable length array folded to constant array as an extension");
    *type = fixed;
    return true;
  }
  bool vla = Sema_isVariableLengthArray(*type);
  if (kind == DECL_TYPEDEF && fold == VM_FOLD_NEGATIVE) {
    SourceMgr_reportError(s->sm, loc, "array size is negative");
  } else if (vla) {
    SourceMgr_reportError(
        s->sm, loc, "variable length array declaration not allowed at file scope");
  } else if (kind == DECL_TYPEDEF && fold == VM_FOLD_TOO_LARGE) {
    StringBuffer sb;
    StringBuffer_init(&sb);
    ConstValue_format(s->types, &bound, &sb);
    SourceMgr_reportError(s->sm, loc, "array is too large (%s elements)", sb.data);
    StringBuffer_done(&sb);
  } else {
    SourceMgr_reportError(
        s->sm, loc, "variably modified type declaration not allowed at file scope");
  }
  return false;
}

/// \param id An identifier.
/// \return whether it is `main`.
static bool isMain(const Ident *id) {
  return StringRef_equals(id->name->str, StringRef_fromCString("main"));
}

/// \param t A type.
/// \return whether it is, or has among the types it is derived from through pointers and
///   arrays, an array of `[*]` bound.
static bool hasStarArray(QualType t) {
  for (;;) {
    switch (QualType_kind(t)) {
    case TY_POINTER:
      t = PointerType_pointee(t);
      continue;
    case TY_ARRAY:
      if (ArrayType_bound(t) == ARRAY_BOUND_STAR)
        return true;
      t = ArrayType_element(t);
      continue;
    default:
      return false;
    }
  }
}

/// Check the parameters of a function definition as Clang's CheckParmsForFunctionDef() does,
/// each in turn: one without a name is the C23 extension `omitting the parameter name in a
/// function definition is a C23 extension` (C11 6.9.1p5), one whose type has a `[*]` bound the
/// error `variable length array must be bound in function definition`, both where its name is
/// or would be.
///
/// \param s The state.
/// \param fn The function derivation of the definition's declarator.
static void checkDefinitionParams(Sema *s, const DeclChunk *fn) {
  size_t count = DeclChunk_paramCount(fn);
  for (size_t i = 0; i < count; ++i) {
    const Decl *p = fn->u.function.params[i];
    if (!p->ident) {
      SourceMgr_reportWarning(
          s->sm,
          p->nameRange.start,
          WARN_PARAM_NAME_OMITTED,
          "omitting the parameter name in a function definition is a C23 extension");
    }
    if (hasStarArray(p->u.param.writtenType)) {
      SourceMgr_reportError(
          s->sm, p->nameRange.start, "variable length array must be bound in function definition");
    }
  }
}

/// Report an object of type `void` that is a definition or a tentative definition (Clang's
/// CheckVariableDeclarationType(); `extern void x;` is allowed, as in GCC).
///
/// \param s The state.
/// \param d The declarator.
/// \param type Its type.
static void reportIncompleteVar(Sema *s, const Declarator *d, QualType type) {
  StringBuffer sb;
  StringBuffer_init(&sb);
  QualType_printQuoted(type, &sb);
  SourceMgr_reportError(s->sm, d->nameRange.start, "variable has incomplete type %s", sb.data);
  StringBuffer_done(&sb);
}

Decl *
Sema_actOnDeclarator(Sema *s, const DeclSpec *spec, Declarator *d, DefKind def, SMLoc bodyLoc) {
  assert(d->ident && "a named declarator");
  // The checks below drop the specifiers C11 does not allow, as Clang does.
  DeclSpec ds = *spec;
  d->isDefinition = def == DEF_FULL;
  // The parser reports it before the type of the declarator is made.
  if (ds.storageClass == SC_TYPEDEF && def == DEF_FULL) {
    SourceMgr_reportError(s->sm, bodyLoc, "function definition declared 'typedef'");
    ds.storageClass = SC_NONE;
  }
  d->overloadable =
      AttrList_has(&ds.attrs, ATTR_OVERLOADABLE) || AttrList_has(&d->attrs, ATTR_OVERLOADABLE);
  QualType type = Sema_typeForDeclarator(s, Sema_declSpecToType(s, &ds, declLoc(&ds, d)), d);
  const DeclChunk *fn = d->chunkCount && d->chunks[0].kind == CHUNK_FUNCTION ? &d->chunks[0] : NULL;
  DeclKind kind = ds.storageClass == SC_TYPEDEF ? DECL_TYPEDEF
      : QualType_kind(type) == TY_FUNCTION      ? DECL_FUNCTION
                                                : DECL_VAR;
  switch (kind) {
  case DECL_TYPEDEF:
    checkTypedefSpecifiers(s, &ds);
    break;
  case DECL_FUNCTION:
    checkFunctionSpecifiers(s, &ds, d);
    break;
  default:
    checkVarSpecifiers(s, &ds, d);
    break;
  }
  DeclAttrs attrs;
  Sema_processDeclAttrs(s, kind, &ds, d, ds.isInline, &type, &attrs);
  // These errors make the declaration invalid, not the declarator (see Declarator::declInvalid).
  bool valid = !d->invalid && !d->declInvalid && !ds.invalid && !attrs.invalid;
  if (valid && kind == DECL_VAR)
    Sema_checkAlignasUnderalignment(s, &attrs, type);
  if (valid && !foldFileScopeType(s, kind, d, &type))
    valid = false;
  if (valid && kind == DECL_VAR && QualType_kind(type) == TY_VOID && ds.storageClass != SC_EXTERN) {
    reportIncompleteVar(s, d, type);
    valid = false;
  }
  if (valid && kind == DECL_FUNCTION && isMain(d->ident))
    checkMain(s, &ds);
  if (!valid && !d->invalid)
    d->declInvalid = true;
  if (kind == DECL_TYPEDEF)
    type = TypeTable_typedef(s->types, d->ident->name, type, attrs.alignedAttr);
  Decl *decl = Decl_create(s->alloc, kind, d->ident, d->nameRange, declRange(&ds, d), type);
  applySpecifiers(decl, &ds);
  Sema_applyDeclAttrs(decl, &attrs, d);
  decl->storage = (decl->storage & ~(unsigned)SC_TYPEDEF) | (kind == DECL_TYPEDEF ? SC_TYPEDEF : 0);
  if (d->invalid || d->declInvalid)
    decl->invalid = true;
  if (kind == DECL_FUNCTION) {
    if (fn && !fn->u.function.identList) {
      Decl_setParams(
          decl,
          s->alloc,
          fn->u.function.params,
          DeclChunk_paramCount(fn),
          fn->u.function.prototyped);
    } else {
      Decl_setParams(decl, s->alloc, NULL, 0, FunctionType_isPrototyped(type));
    }
  }
  decl->definition = def;
  Sema_declare(s, decl);
  // Once merged with the earlier declarations, which may give it a prototype.
  if (kind == DECL_FUNCTION && decl->overloadable && !FunctionType_isPrototyped(decl->type)) {
    SourceMgr_reportError(
        s->sm,
        decl->nameRange.start,
        "'overloadable' function '%s' must have a prototype",
        Decl_name(decl));
    decl->overloadable = decl->implicitOverloadable = false;
  }
  if (def == DEF_FULL && fn && fn->u.function.prototyped)
    checkDefinitionParams(s, fn);
  return decl;
}

Decl *Sema_actOnParam(Sema *s, const DeclSpec *spec, Declarator *d) {
  DeclSpec ds = *spec;
  // C11 6.7.6.3p2: only `register`. The other specifiers Clang drops after its error.
  if (ds.storageClass != SC_NONE && ds.storageClass != SC_REGISTER) {
    SourceMgr_reportError(
        s->sm, ds.storageLoc, "invalid storage class specifier in function declarator");
    ds.storageClass = SC_NONE;
    ds.threadLocal = false;
  }
  if (ds.threadLocal) {
    SourceMgr_reportError(
        s->sm, ds.threadLoc, "'_Thread_local' is only allowed on variable declarations");
    ds.threadLocal = false;
  }
  inlineNonFunction(s, &ds);
  noreturnNonFunction(s, &ds);
  d->overloadable =
      AttrList_has(&ds.attrs, ATTR_OVERLOADABLE) || AttrList_has(&d->attrs, ATTR_OVERLOADABLE);
  QualType type = Sema_typeForDeclarator(s, Sema_declSpecToType(s, &ds, declLoc(&ds, d)), d);
  if (d->ident) {
    // Clang recovers by leaving the parameter unnamed.
    const Decl *prev = Scope_lookupCurrent(&s->scopes, d->ident, NS_ORDINARY);
    if (prev) {
      SourceMgr_reportError(
          s->sm, d->nameRange.start, "redefinition of parameter '%s'", Decl_name(prev));
      SourceMgr_reportNote(s->sm, prev->nameRange.start, "previous declaration is here");
      d->ident = NULL;
      d->invalid = true;
    }
  }
  alignAsNotAllowed(s, &ds, "'_Alignas' attribute cannot be applied to a function parameter");
  DeclAttrs attrs;
  Sema_processDeclAttrs(s, DECL_PARAM, &ds, d, false, &type, &attrs);
  if (attrs.invalid)
    d->declInvalid = true;
  Decl *decl = Decl_create(s->alloc, DECL_PARAM, d->ident, d->nameRange, declRange(&ds, d), type);
  applySpecifiers(decl, &ds);
  Sema_applyDeclAttrs(decl, &attrs, d);
  if (d->invalid || d->declInvalid)
    decl->invalid = true;
  const DeclChunk *array =
      d->chunkCount && d->chunks[0].kind == CHUNK_ARRAY && QualType_kind(type) == TY_ARRAY
      ? &d->chunks[0]
      : NULL;
  Decl_setParamType(
      decl,
      s->types,
      type,
      array ? array->u.array.quals : 0,
      array && array->u.array.isStatic,
      array ? array->u.array.size : NULL);
  if (d->ident)
    Scope_declare(&s->scopes, decl, NS_ORDINARY);
  return decl;
}

/// The storage class, `_Thread_local` and qualifiers of a declaration of a tag alone: Clang's
/// `'static' ignored on this declaration` at each. As in Clang, `volatile` is reported where
/// `const` is, so without a location when there is no `const`.
///
/// \param s The state.
/// \param ds The specifiers.
static void warnStandaloneSpecifiers(Sema *s, const DeclSpec *ds) {
  static const char kText[] = "'%s' ignored on this declaration";
  if (ds->storageClass != SC_NONE && ds->storageClass != SC_TYPEDEF) {
    const char *name = ds->storageClass == SC_EXTERN ? "extern"
        : ds->storageClass == SC_STATIC              ? "static"
        : ds->storageClass == SC_AUTO                ? "auto"
                                                     : "register";
    SourceMgr_reportWarning(s->sm, ds->storageLoc, WARN_STANDALONE_SPECIFIER, kText, name);
  }
  if (ds->threadLocal) {
    SourceMgr_reportWarning(
        s->sm, ds->threadLoc, WARN_STANDALONE_SPECIFIER, kText, "_Thread_local");
  }
  if (ds->quals & QUAL_CONST)
    SourceMgr_reportWarning(s->sm, ds->constLoc, WARN_STANDALONE_SPECIFIER, kText, "const");
  if (ds->quals & QUAL_VOLATILE) {
    DiagnosticInfo info = {
        .kind = DIAG_KIND_WARNING,
        .warningId = WARN_STANDALONE_SPECIFIER,
        .message = "'volatile' ignored on this declaration",
        .primaryLoc = ds->quals & QUAL_CONST ? ds->constLoc : NULL,
        .noLocationPrefix = true};
    SourceMgr_reportDiagnostic(s->sm, &info);
  }
}

/// The GNU attributes and `_Alignas` among the specifiers of a declaration of a tag alone, which
/// apply to nothing: Clang's `attribute 'x' is ignored, place it after "struct" to apply
/// attribute to type declaration` at each (`'_Alignas' attribute ignored` for `_Alignas`).
///
/// \param s The state.
/// \param ds The specifiers, of TST_STRUCT, TST_UNION or TST_ENUM.
static void warnTagDeclAttrs(Sema *s, const DeclSpec *ds) {
  const char *kind = ds->type == TST_STRUCT ? "struct" : ds->type == TST_UNION ? "union" : "enum";
  for (const Attr *a = ds->attrs.first; a; a = a->next) {
    if (a->kind == ATTR_ALIGNAS) {
      SourceMgr_reportWarning(
          s->sm, a->loc, WARN_IGNORED_ATTRIBUTE, "'_Alignas' attribute ignored");
      continue;
    }
    SourceMgr_reportWarning(
        s->sm,
        a->loc,
        WARN_IGNORED_ATTRIBUTE,
        "attribute '%s' is ignored, place it after \"%s\" to apply attribute to type declaration",
        a->name->name->str.data,
        kind);
  }
}

void Sema_actOnNoDeclarators(Sema *s, const DeclSpec *ds) {
  bool isTag = ds->type == TST_STRUCT || ds->type == TST_UNION || ds->type == TST_ENUM;
  // As Clang's ParsedFreeStandingDeclSpec(), in its order: an invalid tag says nothing more.
  if (isTag && ds->tagDecl->invalid)
    return;
  if (ds->isInline)
    SourceMgr_reportError(s->sm, ds->inlineLoc, "'inline' can only appear on functions");
  if (ds->quals & QUAL_RESTRICT)
    SourceMgr_reportError(s->sm, ds->restrictLoc, "restrict requires a pointer or reference");
  if (ds->isNoreturn)
    SourceMgr_reportError(s->sm, ds->noreturnLoc, "'_Noreturn' can only appear on functions");
  // The definition of an anonymous structure or union declares nothing outside a record.
  bool declaresAnything =
      !((ds->type == TST_STRUCT || ds->type == TST_UNION) && !ds->tagDecl->ident &&
        ds->tagDefinition && ds->storageClass != SC_TYPEDEF);
  // After a type specifier reported as an error, Clang says nothing more.
  if (ds->type == TST_ERROR)
    return;
  if (!isTag || ds->storageClass == SC_TYPEDEF) {
    if (ds->storageClass == SC_TYPEDEF) {
      SourceMgr_reportWarningWithRange(
          s->sm, ds->range, WARN_TYPEDEF_WITHOUT_NAME, "typedef requires a name");
    } else {
      declaresAnything = false;
    }
  }
  if (!declaresAnything) {
    SourceMgr_reportWarningWithRange(
        s->sm, ds->range, WARN_NO_DECLARATORS, "declaration does not declare anything");
    return;
  }
  Sema_warnTagDeclSpecifiers(s, ds);
}

void Sema_warnTagDeclSpecifiers(Sema *s, const DeclSpec *ds) {
  warnStandaloneSpecifiers(s, ds);
  if (ds->type == TST_STRUCT || ds->type == TST_UNION || ds->type == TST_ENUM)
    warnTagDeclAttrs(s, ds);
}

void Sema_actOnInitializer(Sema *s, Decl *decl) {
  // As Clang's AddInitializerToDecl(): an invalid declaration ignores it.
  if (decl->invalid)
    return;
  if (decl->kind != DECL_VAR) {
    SourceMgr_reportError(
        s->sm, decl->nameRange.start, "illegal initializer (only variables can be initialized)");
    decl->invalid = true;
    return;
  }
  // A definition has a complete type, but an array of unknown bound its initializer completes.
  QualType base = decl->type;
  if (QualType_kind(base) == TY_ARRAY && ArrayType_bound(base) == ARRAY_BOUND_UNKNOWN)
    base = ArrayType_element(base);
  if (!QualType_isComplete(base)) {
    StringBuffer sb;
    StringBuffer_init(&sb);
    QualType_printQuoted(base, &sb);
    SourceMgr_reportError(s->sm, decl->nameRange.start, "variable has incomplete type %s", sb.data);
    StringBuffer_done(&sb);
    Sema_noteIncompleteType(s, base);
    decl->invalid = true;
    return;
  }
  for (const Decl *p = decl->prev; p; p = p->prev) {
    if (p->definition == DEF_FULL) {
      SourceMgr_reportError(s->sm, decl->nameRange.start, "redefinition of '%s'", Decl_name(decl));
      SourceMgr_reportNote(s->sm, p->nameRange.start, "previous definition is here");
      decl->invalid = true;
      return;
    }
  }
  if (decl->storage & SC_EXTERN) {
    SourceMgr_reportWarning(
        s->sm,
        decl->nameRange.start,
        WARN_EXTERN_INITIALIZER,
        "'extern' variable has an initializer");
  }
  decl->definition = DEF_FULL;
}
