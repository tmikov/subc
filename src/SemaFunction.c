/// \file SemaFunction.c
/// The checks of the declarations of functions that sema makes in SemaDecl.c: Clang 18's of `main`
/// (its CheckMain()) and of the parameters of a function definition (CheckParmsForFunctionDef());
/// and the start and the end of a function's body, with the check of a `naked` one and whether
/// control comes to its end.

#include "SemaFunction.h"

#include "SemaAttr.h"
#include "SemaBuiltinInternal.h"
#include "SemaExprInternal.h"
#include "SemaFlow.h"
#include "SemaStmt.h"
#include "SemaTag.h"

#include <assert.h>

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

bool Sema_isMain(const Ident *id) {
  return StringRef_equals(id->name->str, StringRef_fromCString("main"));
}

bool Sema_checkMain(Sema *s, const DeclSpec *ds, const Declarator *d, QualType type) {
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
    SMLoc loc = DeclSpec_typeSpecStart(ds);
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

/// \param t A type.
/// \return whether it is, or has among the types it is derived from through pointers and
///   arrays, atomic or not, an array of `[*]` bound.
static bool hasStarArray(QualType t) {
  for (;;) {
    switch (QualType_kind(t)) {
    case TY_ATOMIC:
      t = AtomicType_value(t);
      continue;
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

void Sema_checkDefinitionParams(Sema *s, const DeclChunk *fn) {
  size_t count = DeclChunk_paramCount(fn);
  for (size_t i = 0; i < count; ++i) {
    Decl *p = fn->u.function.params[i];
    if (!p->invalid && !QualType_isComplete(p->type)) {
      Sema_errorIncomplete(
          s, p->nameRange.start, p->type, "variable has incomplete type %T", p->type);
      p->invalid = true;
    }
    if (!p->ident) {
      // A parameter of a declaration list, too, after an error.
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

// ---------------------------------------------------------------------------------------------
// Bodies

/// \param fn The declaration of a function definition.
/// \return whether the definition is an inline one (C11 6.7.4p7), not seen by other translation
///   units (Clang's isInlineDefinitionExternallyVisible(), false, of an inline function with
///   external linkage): every declaration of it at file scope has `inline` and none `extern`; or,
///   with `gnu_inline`, every one with `inline` has `extern`.
static bool isInlineDefinition(const Decl *fn) {
  if (fn->linkage != LINKAGE_EXTERNAL)
    return false;
  bool anyInline = false;
  if (fn->gnuInline && !(fn->isInline && (fn->storage & SC_EXTERN)))
    return false;
  for (const Decl *d = fn; d; d = d->prev) {
    anyInline = anyInline || d->isInline;
    if (fn->gnuInline ? d->isInline && !(d->storage & SC_EXTERN)
                      : !d->inBlock && !d->implicit && (!d->isInline || (d->storage & SC_EXTERN)))
      return false;
  }
  return anyInline;
}

void Sema_warnStaticInInline(Sema *s, SMLoc loc) {
  if (!s->function || !s->function->isInlineDefinition)
    return;
  SourceMgr_reportWarning(
      s->sm,
      loc,
      WARN_STATIC_LOCAL_IN_INLINE,
      "non-constant static local variable in inline function may be different in different files");
  Sema_noteUseStatic(s);
}

void Sema_noteUseStatic(Sema *s) {
  if (s->function->hasStorageClass)
    return;
  const Decl *fn = s->function->fn;
  SourceMgr_reportNote(
      s->sm,
      fn->first->range.start,
      "use 'static' to give inline function '%s' internal linkage",
      Decl_name(fn));
}

void Sema_enterBodyScope(Sema *s, const DeclChunk *fn) {
  Sema_pushScope(s, SCOPE_BLOCK);
  // Of the parameters a declaration list declares, only those of the identifier list.
  bool listed = fn->u.function.identList;
  for (size_t i = 0; i < fn->u.function.visibleCount; ++i) {
    Decl *d = fn->u.function.visible[i];
    if (!listed || d->kind != DECL_PARAM)
      Scope_declareAgain(&s->scopes, d);
  }
  for (size_t i = 0; listed && i < fn->u.function.paramCount; ++i) {
    if (fn->u.function.params[i]->ident)
      Scope_declareAgain(&s->scopes, fn->u.function.params[i]);
  }
}

void Sema_enterAttrScope(Sema *s, const DeclChunk *fn, const Declarator *d) {
  // A tag declared there is one of the parameters only before the declaration.
  Sema_pushScope(s, d ? SCOPE_BLOCK : SCOPE_PROTOTYPE);
  for (size_t i = 0; i < fn->u.function.paramCount; ++i) {
    Decl *param = fn->u.function.params[i];
    if (param->ident)
      Scope_declareAgain(&s->scopes, param);
  }
  if (!d || !d->ident || Scope_lookup(d->ident, NS_ORDINARY))
    return;
  Decl *self = Decl_create(
      s->cur,
      DECL_FUNCTION,
      d->ident,
      d->nameRange,
      d->nameRange,
      TypeTable_builtin(s->types, TY_INT));
  self->invalid = true;
  Scope_declare(&s->scopes, self, NS_ORDINARY);
}

void Sema_startFunctionBody(Sema *s, FunctionState *f, Decl *fn) {
  assert(!s->function && "no function is defined in another");
  assert(fn->kind == DECL_FUNCTION && "a function has a body");
  // Every field: the caller's object is on its stack.
  *f = (FunctionState){
      .fn = fn,
      .resultType = {NULL, 0},
      .hasError = false,
      .isInlineDefinition = isInlineDefinition(fn),
      .isExternalInline = Decl_defs(fn)->anyInline && fn->linkage == LINKAGE_EXTERNAL,
      .hasStorageClass = false,
      .number = ++s->bodyCount_,
      .callCount = 0,
      .hasJumpScope = false,
      .hasJump = false,
      .hasFallthrough = false};
  if (QualType_kind(fn->type) == TY_FUNCTION)
    f->resultType = FunctionType_returnAsWritten(fn->type);
  for (const Decl *d = fn; f->isExternalInline && d && !f->hasStorageClass; d = d->prev)
    f->hasStorageClass = (d->storage & (SC_EXTERN | SC_STATIC)) != 0;
  // What a bound among the parameters assigned is not of the body.
  for (size_t i = 0; i < fn->u.function.paramCount; ++i)
    fn->u.function.params[i]->u.param.isModified = false;
  s->function = f;
  f->around_ = Sema_enterContext(s, EVAL_PLACE_BODY);
}

/// The end of a function definition without a parameter type list but with parameters in its type
/// (an identifier list, or `()` after such a definition): Clang's warning `a function definition
/// without a prototype is deprecated in all versions of C and is not supported in C23` at its name,
/// unless the declaration before it at file scope has a parameter type list (the definition was
/// then warned of where it was declared), is a builtin or was made by a call outside of a body; if
/// there is one without, the warning `a function declaration without a prototype is deprecated in
/// all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a
/// subsequent definition` at it.
///
/// \param s The state.
/// \param fn The declaration of the definition.
static void warnNoPrototype(Sema *s, const Decl *fn) {
  if (fn->u.function.hasPrototype || !FunctionType_isPrototyped(fn->type) ||
      !FunctionType_paramCount(fn->type))
    return;
  // As Clang's FindPossiblePrototype(): the declaration before it that is not in a block.
  const Decl *prev = fn->prev;
  while (prev && prev->inBlock)
    prev = prev->prev;
  // The definition of a builtin that has none is invalid, but declares it.
  bool builtin = !prev && !(fn->storage & SC_STATIC) &&
      (fn->invalid ? Sema_isBuiltinAlone(s, fn) : Sema_findBuiltin(Decl_name(fn)) >= 0);
  // As in Clang one that a call outside of a body made counts as a prototype.
  if (builtin || (prev && (prev->u.function.hasPrototype || prev->implicit)))
    return;
  SourceMgr_reportWarning(
      s->sm,
      fn->nameRange.start,
      WARN_DEPRECATED_NON_PROTOTYPE,
      "a function definition without a prototype is deprecated in all versions of C and is not "
      "supported in C23");
  if (!prev)
    return;
  SourceMgr_reportWarning(
      s->sm,
      prev->nameRange.start,
      WARN_DEPRECATED_NON_PROTOTYPE,
      "a function declaration without a prototype is deprecated in all versions of C and is "
      "treated as a zero-parameter prototype in C23, conflicting with a subsequent definition");
}

/// \param st A statement of the body of a `naked` function.
/// \return whether Clang accepts it there: a null statement, or the declaration of objects each
///   with an asm label and no initializer (registers). (An `asm` statement too, which subc does not
///   support.)
static bool isAllowedInNaked(const Stmt *st) {
  if (st->kind == STMT_NULL)
    return true;
  if (st->kind != STMT_DECL)
    return false;
  bool registers = false;
  for (size_t i = 0; i < st->u.decl.count; ++i) {
    const Decl *d = st->u.decl.decls[i];
    if (d->kind != DECL_VAR)
      continue;
    registers = Decl_extra(d)->asmLabel.data && !d->u.var.init;
    if (!registers)
      return false;
  }
  return registers;
}

/// Check the body of a function with the `naked` attribute: the first statement that is no
/// assembly is Clang's error `non-ASM statement in naked function is not supported`, with the note
/// `attribute is here`; a body without one is subc's `'naked' attribute is not supported yet`.
///
/// \param s The state.
/// \param fn The function.
/// \param body Its body.
static void checkNakedBody(Sema *s, Decl *fn, const Stmt *body) {
  const Attr *naked = Decl_findAttr(fn, ATTR_NAKED);
  if (!naked)
    return;
  for (size_t i = 0; i < body->u.compound.count; ++i) {
    const Stmt *st = body->u.compound.items[i];
    if (isAllowedInNaked(st))
      continue;
    SourceMgr_reportError(
        s->sm, st->range.start, "non-ASM statement in naked function is not supported");
    SourceMgr_reportNote(s->sm, naked->loc, "attribute is here");
    fn->invalid = true;
    return;
  }
  // Unless the body has an error already, such as that of `asm`.
  if (!body->hasError)
    SourceMgr_reportError(s->sm, naked->loc, "'naked' attribute is not supported yet");
  fn->invalid = true;
}

/// Decide what happens to the warnings that wait at the end of a body, as Clang's
/// AnalysisBasedWarnings::IssueWarnings() does. After an error that keeps the program from being
/// compiled no function is analysed: each is given.
///
/// \param s The state.
/// \param fn The function.
/// \param body Its body, or NULL.
/// \return the verdict.
static WaitingVerdict judgeWaiting(Sema *s, const Decl *fn, const Stmt *body) {
  if (SourceMgr_dropsWarningsAt(s->sm, fn->nameRange.start))
    return WAITING_DROP;
  return !body || SourceMgr_hasUncompilableError(s->sm) ? WAITING_GIVE : WAITING_BY_MARKS;
}

/// \param body The body of a function, without an error in it.
/// \return false if its last statement is a `return`, so that nothing comes to its end.
static bool mayReachEnd(const Stmt *body) {
  const Stmt *st = body;
  while (st) {
    if (st->kind == STMT_COMPOUND)
      st = st->u.compound.count ? st->u.compound.items[st->u.compound.count - 1] : NULL;
    else if (st->kind == STMT_LABEL)
      st = st->u.label.body;
    else
      return st->kind != STMT_RETURN;
  }
  return true;
}

/// \param f The function, without an error in it.
/// \param body Its body.
/// \return whether something is to be said if control comes to the end of the body: not of a
///   function that returns `void`, unless it is declared not to return, nor of `main`, which
///   returns 0 there (C11 5.1.2.2.3). (Of a `naked` one checkNakedBody() has said an error.)
static bool needsEndCheck(const FunctionState *f, const Stmt *body) {
  if (QualType_kind(f->resultType) == TY_VOID && !Decl_isNoReturn(f->fn))
    return false;
  return !Sema_isMain(f->fn->ident) && mayReachEnd(body);
}

/// Report that control comes to the end of a function where it must not (C11 6.9.1p12, 6.7.4p8), as
/// Clang's CheckFallThroughForBody(): at the `}` `function declared 'noreturn' should not return`;
/// or `non-void function does not return a value`, with `in all control paths` after it if a
/// `return` is reached, or a call that does not return.
///
/// \param s The state.
/// \param fn The function, one of needsEndCheck().
/// \param body Its body.
/// \param flow What the walk over the body found.
static void checkEnd(Sema *s, const Decl *fn, const Stmt *body, const FlowResult *flow) {
  if (!flow->reachesEnd)
    return;
  SMLoc loc = body->u.compound.closeLoc;
  if (Decl_isNoReturn(fn)) {
    SourceMgr_reportWarning(
        s->sm, loc, WARN_INVALID_NORETURN, "function declared 'noreturn' should not return");
    return;
  }
  SourceMgr_reportWarning(
      s->sm,
      loc,
      WARN_MISSING_RETURN,
      "non-void function does not return a value%s",
      flow->leavesElsewhere ? " in all control paths" : "");
}

void Sema_finishFunctionBody(Sema *s, Stmt *body) {
  FunctionState *f = s->function;
  assert(f && "a body was started");
  if (!Sema_finishLabels(s) && body)
    body->hasError = true;
  f->hasError = !body || body->hasError;
  f->fn->u.function.body = body;
  f->fn->u.function.bodyParsed = true;
  warnNoPrototype(s, f->fn);
  // Also in a body with errors: what is left of it says where the jumps go.
  if (body && f->hasJumpScope && f->hasJump)
    Sema_checkJumps(s, body);
  if (body)
    checkNakedBody(s, f->fn, body);
  // A label that is not there and a jump into a scope are errors of this function already.
  WaitingVerdict verdict = judgeWaiting(s, f->fn, body);
  UintptrVoidTable marks;
  bool analyzed = verdict == WAITING_BY_MARKS;
  bool endMatters = analyzed && needsEndCheck(f, body);
  FlowResult flow = {false, false};
  if (analyzed) {
    UintptrVoidTable_initWithCapacity(&marks, 8);
    // One walk for both.
    if (Sema_collectWaiting(s, &marks) || endMatters)
      Sema_analyzeFlow(s, body, false, &marks, &flow);
  }
  Sema_leaveContext(s, f->around_);
  s->function = NULL;
  Sema_flushWaiting(s, verdict, analyzed ? &marks : NULL);
  if (analyzed)
    UintptrVoidTable_done(&marks);
  if (endMatters)
    checkEnd(s, f->fn, body, &flow);
  if (analyzed && f->hasFallthrough)
    Sema_checkFallthrough(s, body);
}
