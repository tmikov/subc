/// \file SemaDecl.c
/// The declarations that declarators make at file scope and in prototypes (Clang's
/// HandleDeclarator() and ActOnParamDeclarator()): the constraints C11 puts on the specifiers of
/// each kind of declaration, checked and repaired as Clang 18 does and in its order; the checks
/// of a function definition's parameters, initializers (whose expressions are not supported
/// yet), declarations without a declarator, and the tentative definitions left at the end of the
/// translation unit.

#include "SemaExprInternal.h"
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

/// A function specifier on a declaration that is not of a function: Clang's error.
///
/// \param s The state.
/// \param loc The specifier.
/// \param name Its name: `inline` or `_Noreturn`.
static void errorFunctionSpecifier(Sema *s, SMLoc loc, const char *name) {
  SourceMgr_reportError(s->sm, loc, "'%s' can only appear on functions", name);
}

/// `inline` on a declaration that is not of a function: Clang's error at the specifier, which
/// is dropped.
///
/// \param s The state.
/// \param ds The specifiers.
static void inlineNonFunction(Sema *s, DeclSpec *ds) {
  if (!ds->isInline)
    return;
  errorFunctionSpecifier(s, ds->inlineLoc, "inline");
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
  errorFunctionSpecifier(s, ds->noreturnLoc, "_Noreturn");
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

/// \param ds The specifiers.
/// \return where the type specifiers start (Clang's DeclSpec::getTypeSpecStartLoc()): the first
///   of the type keyword or name, `short` or `long`, `signed` or `unsigned`, `_Complex`; NULL if
///   none is written.
static SMLoc typeSpecStart(const DeclSpec *ds) {
  const SMLoc locs[] = {ds->typeLoc, ds->widthLoc, ds->signLoc, ds->complexLoc};
  SMLoc first = NULL;
  for (size_t i = 0; i < sizeof(locs) / sizeof(locs[0]); ++i) {
    if (locs[i] && (!first || locs[i] < first))
      first = locs[i];
  }
  return first;
}

/// \param t The type of a parameter of `main` after the first.
/// \return whether it is what Clang's CheckMain() takes there: `char **` with any qualifiers at
///   the top, or with `const` alone at any of the three levels.
static bool isMainArrayType(QualType t) {
  QualType outer = QualType_canonical(t);
  if (QualType_kind(outer) != TY_POINTER)
    return false;
  QualType middle = QualType_canonical(PointerType_pointee(outer));
  if (QualType_kind(middle) != TY_POINTER)
    return false;
  QualType inner = QualType_canonical(PointerType_pointee(middle));
  if (QualType_kind(inner) != TY_CHAR)
    return false;
  unsigned innerQuals = QualType_quals(middle) | QualType_quals(inner);
  if (!innerQuals)
    return true;
  return ((innerQuals | QualType_quals(outer)) & ~(unsigned)QUAL_CONST) == 0;
}

/// The checks of Clang's CheckMain() in C, in its order: on the specifiers, `static` (a warning),
/// `inline` (an error), `_Noreturn` (an extension warning on by default, with a note); a return
/// type other than `int` (`'main' must return 'int'` where the type specifiers start); for a
/// prototype, `...` (the extension `'main' is not allowed to be declared variadic`), more than 3
/// parameters (4 on the macOS targets: `too many parameters (N) for 'main': must be 0, 2, or 3`),
/// each of the first 3 (or 4) of another type than `int`, `char **`, `char **`, `char **` (`first
/// parameter of 'main' (argument count) must be of type 'int'`, ...), and one parameter alone
/// (the warning `only one parameter on 'main' declaration`, unless an error came before), all at
/// the name. Each error makes the declaration invalid.
///
/// \param s The state.
/// \param ds The specifiers.
/// \param d The declarator.
/// \param type The type of the function.
/// \return false after an error.
static bool checkMain(Sema *s, const DeclSpec *ds, const Declarator *d, QualType type) {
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
  bool valid = true;
  QualType ret = QualType_canonical(FunctionType_return(type));
  if (QualType_kind(ret) != TY_INT || QualType_quals(ret)) {
    SMLoc loc = typeSpecStart(ds);
    SourceMgr_reportError(s->sm, loc ? loc : d->nameRange.start, "'main' must return 'int'");
    valid = false;
  }
  // A function without a prototype counts as one without parameters.
  if (!FunctionType_isPrototyped(type))
    return valid;
  SMLoc loc = d->nameRange.start;
  size_t count = FunctionType_paramCount(type);
  if (FunctionType_isVariadic(type)) {
    SourceMgr_reportWarning(
        s->sm, loc, WARN_VARIADIC_MAIN, "'main' is not allowed to be declared variadic");
  }
  // Darwin passes a fourth argument, `char **`.
  size_t max = TypeTable_target(s->types)->os == TARGET_SYS_MACOS ? 4 : 3;
  if (count > max) {
    SourceMgr_reportError(
        s->sm, loc, "too many parameters (%zu) for 'main': must be 0, 2, or 3", count);
    valid = false;
    count = 3;
  }
  static const char *const kOrdinal[] = {"first", "second", "third", "fourth"};
  static const char *const kRole[] = {
      "argument count", "argument array", "environment", "platform-specific data"};
  for (size_t i = 0; i < count; ++i) {
    QualType t = FunctionType_param(type, i);
    bool ok = i == 0 ? QualType_kind(QualType_canonical(t)) == TY_INT : isMainArrayType(t);
    if (!ok) {
      SourceMgr_reportError(
          s->sm,
          loc,
          "%s parameter of 'main' (%s) must be of type '%s'",
          kOrdinal[i],
          kRole[i],
          i == 0 ? "int" : "char **");
      valid = false;
    }
  }
  if (count == 1 && valid)
    SourceMgr_reportWarning(
        s->sm, loc, WARN_MAIN_ONE_ARG, "only one parameter on 'main' declaration");
  return valid;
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
/// each in turn: a valid one of incomplete type is `variable has incomplete type 'T'` with the
/// note of Sema_noteIncompleteType(), and becomes invalid (C11 6.9.1p7); one without a name is
/// the C23 extension `omitting the parameter name in a function definition is a C23 extension`
/// (C11 6.9.1p5); one whose type has a `[*]` bound the error `variable length array must be bound
/// in function definition`; all where its name is or would be.
///
/// \param s The state.
/// \param fn The function derivation of the definition's declarator.
static void checkDefinitionParams(Sema *s, const DeclChunk *fn) {
  size_t count = DeclChunk_paramCount(fn);
  for (size_t i = 0; i < count; ++i) {
    Decl *p = fn->u.function.params[i];
    if (!p->invalid && !QualType_isComplete(p->type)) {
      Sema_error(s, p->nameRange.start, "variable has incomplete type %T", p->type);
      Sema_noteIncompleteType(s, p->type);
      p->invalid = true;
    }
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
  Sema_error(s, d->nameRange.start, "variable has incomplete type %T", type);
}

/// Name the anonymous structure, union or enumeration that a typedef's specifiers define after the
/// typedef, if it is the first to name it and its type is exactly the tag's (Clang's
/// setTagNameForLinkagePurposes()): `typedef struct { int a; } J;` spells it `struct J`.
///
/// \param ds The specifiers.
/// \param d The declarator of the typedef.
/// \param type The type it stands for.
static void nameAnonymousTag(const DeclSpec *ds, const Declarator *d, QualType type) {
  bool tag = ds->type == TST_STRUCT || ds->type == TST_UNION || ds->type == TST_ENUM;
  if (!tag || !ds->tagDefinition || !ds->tagDecl || ds->tagDecl->ident)
    return;
  QualType tagType = ds->tagDecl->type;
  if (!QualType_equals(type, tagType) || TagType_typedefName(tagType))
    return;
  TagType_setTypedefName(tagType, d->ident->name);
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
  if (valid && kind == DECL_FUNCTION && isMain(d->ident) && !checkMain(s, &ds, d, type))
    valid = false;
  if (!valid && !d->invalid)
    d->declInvalid = true;
  if (kind == DECL_TYPEDEF) {
    nameAnonymousTag(&ds, d, type);
    type = TypeTable_typedef(s->types, d->ident->name, type, attrs.alignedAttr);
  }
  Decl *decl = Decl_create(s->alloc, kind, d->ident, d->nameRange, declRange(&ds, d), type);
  applySpecifiers(decl, &ds);
  Sema_applyDeclAttrs(s, decl, &attrs, d);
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
    // The name stays an overload set only through the functions it hides.
    Sema_updateOverloadSet(decl);
  }
  if (def == DEF_FULL && kind == DECL_FUNCTION) {
    // C11 6.9.1p3: not for a declaration invalid already, as in Clang.
    QualType ret = FunctionType_returnAsWritten(type);
    if (!decl->invalid && QualType_kind(ret) != TY_VOID && !QualType_isComplete(ret)) {
      Sema_error(s, decl->nameRange.start, "incomplete result type %T in function definition", ret);
      Sema_noteIncompleteType(s, ret);
      // Declared already: its entity's state learns it too.
      Sema_invalidateDefinition(decl);
    }
    if (fn && fn->u.function.prototyped)
      checkDefinitionParams(s, fn);
  }
  if (kind == DECL_VAR && isMain(d->ident) && decl->linkage == LINKAGE_EXTERNAL) {
    SourceMgr_reportWarning(
        s->sm,
        declRange(&ds, d).start,
        WARN_MAIN_VARIABLE,
        "variable named 'main' with external linkage has undefined behavior");
  }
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
  // Declared before its attributes are taken, as in Clang; its type is given below.
  Decl *decl = Decl_create(s->alloc, DECL_PARAM, d->ident, d->nameRange, declRange(&ds, d), type);
  if (d->ident) {
    Sema_declare(s, decl);
    // After a redefinition Clang leaves the parameter unnamed.
    if (!decl->ident) {
      d->ident = NULL;
      d->invalid = true;
    }
  }
  alignAsNotAllowed(s, &ds, "'_Alignas' attribute cannot be applied to a function parameter");
  DeclAttrs attrs;
  Sema_processDeclAttrs(s, DECL_PARAM, &ds, d, false, &type, &attrs);
  if (attrs.invalid)
    d->declInvalid = true;
  applySpecifiers(decl, &ds);
  Sema_applyDeclAttrs(s, decl, &attrs, d);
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
  const char *kind = TypeSpecType_name(ds->type);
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
    errorFunctionSpecifier(s, ds->inlineLoc, "inline");
  if (ds->quals & QUAL_RESTRICT)
    SourceMgr_reportError(s->sm, ds->restrictLoc, "restrict requires a pointer or reference");
  if (ds->isNoreturn)
    errorFunctionSpecifier(s, ds->noreturnLoc, "_Noreturn");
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

void Sema_actOnUninitializedDecl(Sema *s, Decl *decl) {
  if (decl->kind != DECL_VAR || decl->invalid || decl->definition != DEF_TENTATIVE ||
      !(decl->storage & SC_STATIC) || decl->first != decl)
    return;
  QualType t = decl->type;
  if (QualType_kind(t) == TY_ARRAY || QualType_isComplete(t))
    return;
  StringBuffer text, noteText;
  StringBuffer_init(&text);
  StringBuffer_init(&noteText);
  StringBuffer_append(
      &text,
      "tentative definition of variable with internal linkage has incomplete non-array type ");
  QualType_printQuoted(t, &text);
  DiagnosticInfo info = {
      .kind = DIAG_KIND_WARNING,
      .warningId = WARN_TENTATIVE_INCOMPLETE_TYPE,
      .message = text.data,
      .primaryLoc = decl->nameRange.start};
  // Attached, so that it goes with the warning when the warning is dropped.
  DiagnosticInfo note;
  if (Sema_makeIncompleteTypeNote(s, t, &noteText, &note))
    DiagnosticInfo_addNote(&info, &note);
  SourceMgr_reportDiagnostic(s->sm, &info);
  StringBuffer_done(&text);
  StringBuffer_done(&noteText);
}

void Sema_actOnInitializerError(Sema *s, Decl *decl) {
  // As Clang's ActOnInitializerError(): the object stays as declared, but its type must be
  // complete.
  if (decl->invalid || decl->kind != DECL_VAR)
    return;
  QualType base = decl->type;
  while (QualType_kind(base) == TY_ARRAY)
    base = ArrayType_element(base);
  if (!QualType_isComplete(base)) {
    Sema_error(s, decl->nameRange.start, "variable has incomplete type %T", base);
    Sema_noteIncompleteType(s, base);
    decl->invalid = true;
  }
}

/// \param t A type.
/// \return whether it is a character type: `char`, `signed char`, `unsigned char`.
static bool isCharType(QualType t) {
  TypeKind k = QualType_kind(t);
  return k == TY_CHAR || k == TY_SCHAR || k == TY_UCHAR;
}

/// \param s The state.
/// \param t A type.
/// \param which A character type of the target (its wchar_t, char16_t or char32_t).
/// \return whether \p t is compatible with it, qualifiers aside.
static bool isCompatibleWith(Sema *s, QualType t, TargetIntType which) {
  return QualType_compatible(QualType_unqualified(t), Sema_targetIntType(s, which));
}

/// \param s The state.
/// \param t A type.
/// \return whether it is compatible with the target's wchar_t, char16_t or char32_t (Clang's
///   IsWideCharCompatible() in C11).
static bool isWideCharCompatible(Sema *s, QualType t) {
  const Target *target = TypeTable_target(s->types);
  return isCompatibleWith(s, t, target->wcharType) || isCompatibleWith(s, t, target->char16Type) ||
      isCompatibleWith(s, t, target->char32Type);
}

/// Check the initializer of an array that is not brace-enclosed, as Clang's InitializationSequence
/// does (its IsStringInit()): a string literal, under parentheses, of the encoding of the element
/// type (a narrow one into a character type, `L` into a type compatible with wchar_t, `u` and
/// `U` with char16_t and char32_t) completes an array of unknown bound with its length and the
/// NUL, and is Clang's `initializer-string for char array is too long` at the string if it is
/// longer than a known bound (an exact fit without the NUL is silent). Otherwise Clang's errors
/// at the name: `initializing char array with wide string literal`, `initializing wide char array
/// with non-wide string literal`, `initializing wide char array with incompatible wide string
/// literal`, or for anything else `array initializer must be an initializer list` (`... or string
/// literal` for a character element, `... or wide string literal` for one compatible with a wide
/// character type).
///
/// \param s The state.
/// \param decl The object, of array type.
/// \param init The initializer.
/// \return false after an error.
static bool checkArrayInitializer(Sema *s, Decl *decl, const Expr *init) {
  const Target *target = TypeTable_target(s->types);
  QualType elem = ArrayType_element(decl->type);
  const Expr *str = Expr_ignoreParens(init);
  const char *error = NULL;
  bool matches = false;
  if (str->kind == EXPR_STRING_LITERAL) {
    TargetIntType wide = target->wcharType;
    switch (str->u.string.encoding) {
    case LITERAL_ENCODING_ORDINARY:
    case LITERAL_ENCODING_UTF8:
      matches = isCharType(elem);
      if (!matches && isWideCharCompatible(s, elem))
        error = "initializing wide char array with non-wide string literal";
      break;
    case LITERAL_ENCODING_UTF16:
    case LITERAL_ENCODING_UTF32:
    case LITERAL_ENCODING_WIDE:
      if (str->u.string.encoding == LITERAL_ENCODING_UTF16)
        wide = target->char16Type;
      else if (str->u.string.encoding == LITERAL_ENCODING_UTF32)
        wide = target->char32Type;
      matches = isCompatibleWith(s, elem, wide);
      if (!matches && isCharType(elem))
        error = "initializing char array with wide string literal";
      else if (!matches && isWideCharCompatible(s, elem))
        error = "initializing wide char array with incompatible wide string literal";
      break;
    }
  }
  if (!matches && !error) {
    error = isCharType(elem) ? "array initializer must be an initializer list or string literal"
        : isWideCharCompatible(s, elem)
        ? "array initializer must be an initializer list or wide string literal"
        : "array initializer must be an initializer list";
  }
  if (error) {
    SourceMgr_reportError(s->sm, decl->nameRange.start, "%s", error);
    decl->invalid = true;
    return false;
  }
  uint64_t length = str->u.string.length;
  if (ArrayType_bound(decl->type) == ARRAY_BOUND_UNKNOWN) {
    decl->type = TypeTable_array(s->types, elem, ARRAY_BOUND_CONSTANT, length + 1, NULL);
  } else if (
      ArrayType_bound(decl->type) == ARRAY_BOUND_CONSTANT && length > ArrayType_size(decl->type)) {
    SourceMgr_reportWarning(
        s->sm,
        str->range.start,
        WARN_EXCESS_INITIALIZERS,
        "initializer-string for char array is too long");
  }
  return true;
}

void Sema_actOnInitializer(Sema *s, Decl *decl, Expr *init) {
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
    Sema_error(s, decl->nameRange.start, "variable has incomplete type %T", base);
    Sema_noteIncompleteType(s, base);
    decl->invalid = true;
    return;
  }
  // The latest earlier definition of the object, an invalid one included.
  const Decl *p = Decl_defs(decl)->last;
  if (p) {
    SourceMgr_reportError(s->sm, decl->nameRange.start, "redefinition of '%s'", Decl_name(decl));
    SourceMgr_reportNote(s->sm, p->nameRange.start, "previous definition is here");
    decl->invalid = true;
    return;
  }
  if (decl->storage & SC_EXTERN) {
    SourceMgr_reportWarning(
        s->sm,
        decl->nameRange.start,
        WARN_EXTERN_INITIALIZER,
        "'extern' variable has an initializer");
  }
  if (init && QualType_kind(decl->type) == TY_ARRAY && !checkArrayInitializer(s, decl, init))
    return;
  if (init && QualType_kind(decl->type) != TY_ARRAY) {
    // The assignment conversion, its diagnostics at the name; after an error the object stays a
    // definition, but invalid, as in Clang.
    AssignSite site = {ASSIGN_INITIALIZING, decl->nameRange.start, NULL, NULL};
    init = Sema_checkInitializer(s, decl->type, init, &site);
    if (!init)
      decl->invalid = true;
  }
  // Every object declared outside a function body has static storage duration: its initializer
  // must be a constant (C11 6.7.9p4).
  if (init && !decl->invalid)
    Sema_checkStaticInitializer(s, init);
  decl->definition = DEF_FULL;
  decl->u.var.init = init;
  Decl_recordDefinition(decl);
  Sema_cacheConstantObject(s, decl);
}

// ---------------------------------------------------------------------------------------------
// The end of the translation unit

void Sema_actOnEndOfTranslationUnit(Sema *s) {
  // Clang's delayed typos first.
  Sema_reportLateTypos(s);
  // The last tentative definition of each object without a definition acts as one; the objects
  // in the order of their first tentative definitions, as in Clang.
  size_t count = Scope_fileDeclCount(&s->scopes);
  for (size_t i = 0; i < count; ++i) {
    Decl *t0 = Scope_fileDecl(&s->scopes, i);
    if (t0->kind != DECL_VAR || t0->definition != DEF_TENTATIVE || t0->first->tentativeChecked_)
      continue;
    t0->first->tentativeChecked_ = true;
    const DeclDefs *defs = Decl_defs(t0);
    Decl *d = defs->lastTentative;
    if (defs->last || !d || d->invalid)
      continue;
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
    Sema_error(
        s, d->nameRange.start, "tentative definition has type %T that is never completed", t);
    Sema_noteIncompleteType(s, t);
  }
}
