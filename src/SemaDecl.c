/// \file SemaDecl.c
/// The declarations that declarators make at file scope, in blocks and in prototypes (Clang's
/// HandleDeclarator() and ActOnParamDeclarator()): the constraints C11 puts on the specifiers of
/// each kind of declaration, checked and repaired as Clang 18 does and in its order, an
/// initializer's errors (the initializers themselves are SemaInit.c's), declarations without a
/// declarator, and the tentative definitions left at the end of the translation unit. The checks of
/// `main` and of a function definition's parameters are SemaFunction.c's.

#include "SemaBuiltinInternal.h"
#include "SemaExprInternal.h"
#include "SemaFunction.h"
#include "SemaStmt.h"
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
/// `_Thread_local`, `_Alignas`. In a block, `static` is `function declared in block scope cannot
/// have 'static' storage class` at it, dropped (C11 6.7.1p7).
///
/// \param s The state.
/// \param ds The specifiers.
/// \param d The declarator.
static void checkFunctionSpecifiers(Sema *s, DeclSpec *ds, Declarator *d) {
  if (ds->storageClass == SC_STATIC && !Sema_atFileScope(s)) {
    SourceMgr_reportError(
        s->sm,
        ds->storageLoc,
        "function declared in block scope cannot have 'static' storage class");
    ds->storageClass = SC_NONE;
  }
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

/// The checks of Clang's ActOnVariableDeclarator() on the specifiers of an object: `_Noreturn`; at
/// file scope `auto` or `register` (C11 6.9p2: `illegal storage class on file-scoped variable` at
/// the name, the declaration invalid); the type of one with an initializer, an array of variable
/// length, is folded if it can be, also if the declaration is invalid; `inline`; in a block
/// `_Thread_local` without `static` or `extern` (C11 6.7.1p3: `'_Thread_local' variables must have
/// global storage` at it, dropped) and an object with static storage duration in an inline function
/// (see Sema_warnStaticInInline()); `_Alignas` with `register`.
///
/// \param s The state.
/// \param ds The specifiers.
/// \param d The declarator.
/// \param type Its type, replaced if it is folded.
static void checkVarSpecifiers(Sema *s, DeclSpec *ds, Declarator *d, QualType *type) {
  bool fileScope = Sema_atFileScope(s);
  noreturnNonFunction(s, ds);
  if (fileScope && (ds->storageClass == SC_AUTO || ds->storageClass == SC_REGISTER)) {
    SourceMgr_reportError(
        s->sm, d->nameRange.start, "illegal storage class on file-scoped variable");
    d->invalid = true;
  }
  if (d->hasInitializer && QualType_isVariableArray(*type))
    Sema_foldOrReport(s, d->nameRange.start, type, NULL);
  inlineNonFunction(s, ds);
  bool global = fileScope || ds->storageClass == SC_STATIC || ds->storageClass == SC_EXTERN;
  if (ds->gnuThread && global)
    ds->threadLocal = true;
  if (ds->threadLocal && !global) {
    SourceMgr_reportError(
        s->sm, ds->threadLoc, "'_Thread_local' variables must have global storage");
    ds->threadLocal = false;
  }
  if (!fileScope && ds->storageClass == SC_STATIC && !QualType_hasElementQual(*type, QUAL_CONST))
    Sema_warnStaticInInline(s, ds->storageLoc);
  if (ds->storageClass == SC_REGISTER) {
    alignAsNotAllowed(
        s,
        ds,
        "'_Alignas' attribute cannot be applied to a variable with 'register' storage class");
  }
}

// ---------------------------------------------------------------------------------------------
// Declarators

/// \param s The state.
/// \param ds The specifiers of an object declared in the current scope, as the checks left them.
/// \return how long it lives (C11 6.2.4).
static StorageDuration durationOf(const Sema *s, const DeclSpec *ds) {
  if (ds->threadLocal)
    return STORAGE_THREAD;
  if (Sema_atFileScope(s) || ds->storageClass == SC_STATIC || ds->storageClass == SC_EXTERN)
    return STORAGE_STATIC;
  return STORAGE_AUTOMATIC;
}

/// Decide what a declaration makes of a variably modified type (C11 6.7.6.2p2, 6.7.8p2), as Clang
/// does:
/// - a function that returns one is an error;
/// - an automatic object, a typedef name of a block and a `static` pointer of a block have it as it
///   is, also if every bound could be folded;
/// - an object with linkage, an array of variable length that lives as long as the program or a
///   thread, and a typedef name of the file scope are folded (see Sema_foldVariablyModified()),
///   which is reported at the name, or are an error there, by whether the type is such an array
///   itself.
///
/// (Clang folds that of an object with an initializer earlier, see checkVarSpecifiers().)
///
/// \param s The state.
/// \param kind The kind of the declaration.
/// \param ds Its specifiers, as the checks of its kind left them.
/// \param d Its declarator, named.
/// \param type Its type, replaced by the folded one.
/// \return false if the declaration is invalid.
static bool checkVariablyModified(
    Sema *s,
    DeclKind kind,
    const DeclSpec *ds,
    const Declarator *d,
    QualType *type) {
  SMLoc loc = d->nameRange.start;
  if (kind == DECL_FUNCTION) {
    if (!QualType_isVariablyModified(FunctionType_return(*type)))
      return true;
    SourceMgr_reportError(s->sm, loc, "function declaration cannot have variably modified type");
    return false;
  }
  if (!QualType_isVariablyModified(*type))
    return true;
  bool fileScope = Sema_atFileScope(s);
  bool vla = QualType_isVariableArray(*type);
  bool linkage = fileScope || (kind == DECL_VAR && ds->storageClass == SC_EXTERN);
  if (!linkage && (kind == DECL_TYPEDEF || !vla || durationOf(s, ds) == STORAGE_AUTOMATIC))
    return true;
  QualType fixed;
  ConstValue bound;
  VMFold fold = Sema_foldVariablyModified(s, *type, &fixed, &bound);
  if (fold == VM_FOLD_FOLDED) {
    Sema_reportFold(s, loc, fold, &bound);
    *type = fixed;
    return true;
  }
  if (kind == DECL_TYPEDEF && (fold == VM_FOLD_NEGATIVE || (!vla && fold == VM_FOLD_TOO_LARGE))) {
    Sema_reportFold(s, loc, fold, &bound);
    return false;
  }
  const char *what = vla ? "variable length array" : "variably modified type";
  const char *why = fileScope         ? "not allowed at file scope"
      : ds->storageClass == SC_EXTERN ? "cannot have 'extern' linkage"
                                      : "cannot have 'static' storage duration";
  SourceMgr_reportError(s->sm, loc, "%s declaration %s", what, why);
  return false;
}

/// \param fn A function derivation.
/// \return whether one of its parameters is invalid.
static bool hasInvalidParam(const DeclChunk *fn) {
  for (size_t i = 0; i < fn->u.function.paramCount; ++i) {
    if (fn->u.function.params[i]->invalid)
      return true;
  }
  return false;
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

/// The asm label of an object with automatic storage duration: the register of one with `register`,
/// else Clang's warning `ignored asm label 'x' on automatic variable` at it, after which it stays,
/// as in Clang.
///
/// \param s The state.
/// \param decl The object, with an asm label.
/// \param isRegister Whether it has `register`.
static void warnAutomaticAsmLabel(Sema *s, const Decl *decl, bool isRegister) {
  const DeclExtra *extra = Decl_extra(decl);
  if (isRegister)
    return;
  SourceMgr_reportWarning(
      s->sm,
      extra->asmLabelLoc,
      WARN_ASM_LABEL_ON_AUTOMATIC,
      "ignored asm label '%.*s' on automatic variable",
      (int)extra->asmLabel.length,
      extra->asmLabel.data);
}

/// Name the anonymous structure, union or enumeration that a typedef's specifiers define after the
/// typedef, if it is the first to name it and its type is exactly the tag's (Clang's
/// setTagNameForLinkagePurposes()): `typedef struct { int a; } J;` spells it `struct J`. One with
/// an invalid member stays without a name.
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
  if (ds->type != TST_ENUM && RecordType_isInvalid(tagType))
    return;
  TagType_setTypedefName(tagType, d->ident->name);
}

/// \param duration The storage duration of an object.
/// \return what it is for its attributes (see Sema_attrOn()).
static unsigned attrOnDuration(StorageDuration duration) {
  return duration == STORAGE_AUTOMATIC ? ATTR_ON_AUTOMATIC
      : duration == STORAGE_THREAD     ? ATTR_ON_THREAD
                                       : ATTR_ON_STATIC;
}

Decl *Sema_actOnDeclarator(Sema *s, const DeclSpec *spec, Declarator *d, DefKind def) {
  assert(d->ident && "a named declarator");
  // The checks below drop the specifiers C11 does not allow, as Clang does.
  DeclSpec ds = *spec;
  d->isDefinition = def == DEF_FULL;
  // The parser has reported it.
  if (ds.storageClass == SC_TYPEDEF && def == DEF_FULL)
    ds.storageClass = SC_NONE;
  d->overloadable =
      AttrList_has(&ds.attrs, ATTR_OVERLOADABLE) || AttrList_has(&d->attrs, ATTR_OVERLOADABLE);
  QualType base = Sema_declSpecToType(s, &ds, d->nameRange.start, &d->invalid);
  QualType type = Sema_typeForDeclarator(s, &ds, base, d);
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
    checkVarSpecifiers(s, &ds, d, &type);
    break;
  }
  DeclAttrs attrs;
  unsigned on = Sema_attrOn(kind, type) | (ds.isInline ? ATTR_ON_INLINE : 0);
  if (kind == DECL_VAR)
    on |= attrOnDuration(durationOf(s, &ds));
  Sema_processDeclAttrs(s, kind, &ds, d, on, &type, &attrs);
  // An invalid parameter makes the function declared invalid, as in Clang's
  // ActOnFunctionDeclarator(): not what only has such a function in its type, and not the
  // declarator, as the declarators after it are declared.
  if (kind == DECL_FUNCTION && fn && hasInvalidParam(fn))
    d->declInvalid = true;
  // These errors make the declaration invalid, not the declarator (see Declarator::declInvalid).
  bool valid = !d->invalid && !d->declInvalid && !ds.invalid && !attrs.invalid;
  if (valid && kind == DECL_VAR)
    Sema_checkAlignasUnderalignment(s, &attrs, type);
  // Clang checks the type of a typedef even if the declarator is invalid. That of an object that is
  // invalid already is not checked, nor are the jumps because of it.
  bool typeChecked = valid || kind == DECL_TYPEDEF;
  if (typeChecked && !checkVariablyModified(s, kind, &ds, d, &type))
    valid = false;
  if (valid && kind == DECL_VAR && ds.storageClass != SC_EXTERN && Sema_isVoidObject(type)) {
    reportIncompleteVar(s, d, type);
    valid = false;
  }
  if (valid && kind == DECL_FUNCTION && Sema_isMain(d->ident) && !Sema_checkMain(s, &ds, d, type))
    valid = false;
  if (!valid && !d->invalid)
    d->declInvalid = true;
  if (kind == DECL_TYPEDEF) {
    nameAnonymousTag(&ds, d, type);
    type = attrs.warnUnusedResult
        ? TypeTable_warnedTypedef(s->types, d->ident->name, type, attrs.alignedAttr)
        : TypeTable_typedef(s->types, d->ident->name, type, attrs.alignedAttr);
  }
  Decl *decl = Decl_create(s->alloc, kind, d->ident, d->nameRange, declRange(&ds, d), type);
  applySpecifiers(decl, &ds);
  if (kind == DECL_VAR)
    decl->duration = durationOf(s, &ds);
  Sema_applyDeclAttrs(s, decl, &attrs, d);
  decl->storage = (decl->storage & ~(unsigned)SC_TYPEDEF) | (kind == DECL_TYPEDEF ? SC_TYPEDEF : 0);
  if (d->invalid || d->declInvalid)
    decl->invalid = true;
  if (kind == DECL_FUNCTION) {
    if (fn) {
      Decl_setParams(
          decl,
          s->alloc,
          fn->u.function.params,
          DeclChunk_paramCount(fn),
          fn->u.function.prototyped);
    } else {
      Decl_setParams(decl, s->alloc, NULL, 0, FunctionType_isPrototyped(type));
    }
    Sema_takeParamAttrs(s, decl);
  }
  if (decl->duration == STORAGE_AUTOMATIC && Decl_extra(decl)->asmLabel.data)
    warnAutomaticAsmLabel(s, decl, ds.storageClass == SC_REGISTER);
  decl->definition = def;
  // The name of another entity is a definition too, as for Clang.
  if (attrs.alias && (kind == DECL_VAR || kind == DECL_FUNCTION) && def != DEF_FULL) {
    decl->definition = DEF_FULL;
    decl->isAlias = true;
  }
  if (kind == DECL_FUNCTION && !decl->invalid)
    Sema_checkPureUsage(s, decl);
  // Before the merge with an earlier declaration may drop its `cleanup`, as in Clang.
  if (s->function && typeChecked && Sema_makesJumpScope(decl))
    s->function->hasJumpScope = true;
  Sema_declare(s, decl);
  if (kind == DECL_FUNCTION) {
    Sema_checkMergedAttrs(s, decl, def == DEF_FULL);
    Sema_addBuiltinMarks(s, decl);
  }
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
    if (!decl->invalid && Sema_isBuiltinAlone(s, decl)) {
      SourceMgr_reportError(
          s->sm, decl->nameRange.start, "definition of builtin function '%s'", Decl_name(decl));
      Sema_invalidateDefinition(decl);
    }
    // C11 6.9.1p3: not for a declaration invalid already, as in Clang.
    QualType ret = FunctionType_returnAsWritten(type);
    if (!decl->invalid && !Sema_isVoidObject(ret) && !QualType_isComplete(ret)) {
      Sema_errorIncomplete(
          s, decl->nameRange.start, ret, "incomplete result type %T in function definition", ret);
      // Declared already: its entity's state learns it too.
      Sema_invalidateDefinition(decl);
    }
    if (attrs.aliasOnDefinition && !decl->invalid)
      Sema_invalidateDefinition(decl);
    if (fn)
      Sema_checkDefinitionParams(s, fn);
  }
  if (kind == DECL_VAR && Sema_isMain(d->ident) && decl->linkage == LINKAGE_EXTERNAL) {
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
  QualType base = Sema_declSpecToType(s, &ds, d->nameRange.start, &d->invalid);
  QualType type = Sema_typeForDeclarator(s, &ds, base, d);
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
  Sema_processDeclAttrs(s, DECL_PARAM, &ds, d, Sema_attrOn(DECL_PARAM, type), &type, &attrs);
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
      array && array->u.array.atomic,
      array && array->u.array.isStatic,
      array ? array->u.array.size : NULL);
  decl->u.param.isGrouped = array && array->u.array.isGrouped;
  // The pointer that an array becomes does not show an error in the array's bound, and still its
  // uses depend on it. As in Clang, the value read from one that is qualified in the brackets does
  // not: QualType_unqualified() leaves the mark out with the qualifiers under it.
  TypeError error = QualType_error(type);
  if (error > QualType_error(decl->type))
    decl->type = TypeTable_withError(s->types, decl->type, error);
  return decl;
}

void Sema_startListedParams(Sema *s, DeclChunk *c) {
  size_t count = c->u.function.nameCount;
  c->u.function.params = BumpAlloc_alloc(s->alloc, count * sizeof(Decl *));
  c->u.function.paramCount = count;
  for (size_t i = 0; i < count; ++i)
    c->u.function.params[i] = NULL;
}

void Sema_actOnListedParam(Sema *s, const DeclSpec *ds, Declarator *d, DeclChunk *c, size_t *next) {
  Decl *param = Sema_actOnParam(s, ds, d);
  if (!param->ident)
    return;
  size_t count = c->u.function.nameCount;
  for (size_t n = 0; n < count; ++n) {
    size_t i = *next + n < count ? *next + n : *next + n - count;
    if (c->u.function.names[i].ident == param->ident) {
      c->u.function.params[i] = param;
      *next = i + 1 < count ? i + 1 : 0;
      return;
    }
  }
  SourceMgr_reportError(
      s->sm, param->nameRange.start, "parameter named '%s' is missing", Decl_name(param));
}

void Sema_finishListedParams(Sema *s, DeclChunk *c) {
  for (size_t i = c->u.function.nameCount; i-- > 0;) {
    if (c->u.function.params[i])
      continue;
    const IdentListName *name = &c->u.function.names[i];
    SourceMgr_reportWarning(
        s->sm,
        name->range.start,
        WARN_IMPLICIT_INT,
        "parameter '%s' was not declared, defaults to 'int'; ISO C99 and later do not support "
        "implicit int",
        name->ident->name->str.data);
    DeclSpec ds;
    DeclSpec_init(&ds, name->range.start);
    Sema_declSpecKeyword(s, &ds, KW_int, name->range);
    Sema_finishDeclSpec(s, &ds);
    Declarator d;
    memset(&d, 0, sizeof(d));
    d.context = DECLARATOR_LISTED_PARAM;
    d.ident = name->ident;
    d.nameRange = d.range = name->range;
    c->u.function.params[i] = Sema_actOnParam(s, &ds, &d);
  }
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
  if (ds->isAtomic)
    SourceMgr_reportWarning(s->sm, ds->atomicLoc, WARN_STANDALONE_SPECIFIER, kText, "_Atomic");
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

Decl *Sema_actOnNoDeclarators(Sema *s, const DeclSpec *ds) {
  bool isTag = ds->type == TST_STRUCT || ds->type == TST_UNION || ds->type == TST_ENUM;
  // As Clang's ParsedFreeStandingDeclSpec(), in its order: an invalid tag says nothing more.
  if (isTag && ds->tagDecl->invalid)
    return NULL;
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
  if (ds->type == TST_ERROR && !ds->typeHasError)
    return NULL;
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
    return NULL;
  }
  Sema_warnTagDeclSpecifiers(s, ds);
  return isTag ? ds->tagDecl : NULL;
}

void Sema_warnTagDeclSpecifiers(Sema *s, const DeclSpec *ds) {
  warnStandaloneSpecifiers(s, ds);
  if (ds->type == TST_STRUCT || ds->type == TST_UNION || ds->type == TST_ENUM)
    warnTagDeclAttrs(s, ds);
}

/// Check the type of an object defined in a block without an initializer, as Clang's
/// ActOnUninitializedDecl() does (C11 6.7p7): an array of unknown bound is `definition of variable
/// with array type needs an explicit size or an initializer`, also of an invalid declaration,
/// another incomplete type `variable has incomplete type 'T'` with its note; both make it invalid.
///
/// \param s The state.
/// \param decl The object, without `extern`.
static void checkUninitializedLocal(Sema *s, Decl *decl) {
  QualType t = decl->type;
  if (QualType_kind(t) == TY_ARRAY && ArrayType_bound(t) == ARRAY_BOUND_UNKNOWN) {
    SourceMgr_reportError(
        s->sm,
        decl->nameRange.start,
        "definition of variable with array type needs an explicit size or an initializer");
    decl->invalid = true;
    return;
  }
  if (decl->invalid)
    return;
  while (QualType_kind(t) == TY_ARRAY)
    t = ArrayType_element(t);
  if (QualType_isComplete(t))
    return;
  Sema_errorIncomplete(s, decl->nameRange.start, t, "variable has incomplete type %T", t);
  decl->invalid = true;
}

void Sema_actOnUninitializedDecl(Sema *s, Decl *decl) {
  if (decl->kind == DECL_VAR && decl->inBlock) {
    if (!(decl->storage & SC_EXTERN))
      checkUninitializedLocal(s, decl);
    return;
  }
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
    Sema_errorIncomplete(s, decl->nameRange.start, base, "variable has incomplete type %T", base);
    decl->invalid = true;
    return;
  }
  // Neither a definition nor, as Clang has it, a tentative one (it is not among the tentative
  // definitions it completes at the end).
  if (decl->definition == DEF_TENTATIVE)
    decl->definition = DEF_NONE;
}

void Sema_finishObject(Sema *s, Decl *decl) {
  if (decl->kind != DECL_VAR)
    return;
  if (decl->definition == DEF_FULL)
    Sema_enterObjectSection(s, decl);
  Sema_checkMergedAttrs(s, decl, false);
}

// ---------------------------------------------------------------------------------------------
// The end of the translation unit

void Sema_actOnEndOfTranslationUnit(Sema *s) {
  // Clang's delayed typos first.
  Sema_reportLateTypos(s);
  PragmaPack_reportUnterminated(&s->pack, s->sm);
  Sema_reportUndefined(s);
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
    Sema_enterObjectSection(s, d);
    QualType t = d->type;
    if (QualType_kind(t) == TY_ARRAY && ArrayType_bound(t) == ARRAY_BOUND_UNKNOWN) {
      SourceMgr_reportWarning(
          s->sm,
          d->nameRange.start,
          WARN_TENTATIVE_INCOMPLETE_ARRAY,
          "tentative array definition assumed to have one element");
      d->type =
          TypeTable_array(s->types, ArrayType_elementAsWritten(t), ARRAY_BOUND_CONSTANT, 1, NULL);
      continue;
    }
    if (QualType_isComplete(t))
      continue;
    d->invalid = true;
    Sema_errorIncomplete(
        s, d->nameRange.start, t, "tentative definition has type %T that is never completed", t);
  }
}
