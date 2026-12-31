/// \file SemaExprRef.c
/// The expressions that designate objects and functions: identifiers (references to objects,
/// functions, parameters and overload sets; implicit declarations of called undeclared
/// functions; the typo corrections of undeclared ones, deferred in the indexes of
/// `__builtin_offsetof`), string literals, subscripts, member access through anonymous members,
/// `&`, `*`, `++` and `--`, with their value categories and Clang 18's diagnostics. Calls are
/// SemaExprCall.c's, assignments SemaExprAssign.c's.

#include "SemaBuiltinInternal.h"
#include "SemaExprInternal.h"
#include "SemaTag.h"
#include "SemaTagInternal.h"

#include "StringBuffer.h"

#include <assert.h>
#include <string.h>

// ---------------------------------------------------------------------------------------------
// Overload sets

const Expr *Sema_overloadPlaceholder(const Expr *e) {
  e = Expr_ignoreParens(e);
  if (e->kind == EXPR_UNARY && e->u.unary.op == EXPR_OP_ADDR)
    e = Expr_ignoreParens(e->u.unary.operand);
  return e->kind == EXPR_OVERLOAD_REF ? e : NULL;
}

bool Sema_isUncalledBuiltin(const Expr *e) {
  const Expr *ref = Expr_ignoreParensAndSelections(e);
  return ref->kind == EXPR_DECL_REF && Sema_builtinMustBeCalled(ref->u.declRef.decl);
}

bool Sema_checkNotBuiltinName(Sema *s, const Expr *e) {
  if (!Sema_isUncalledBuiltin(e))
    return true;
  SourceMgr_reportError(s->sm, e->range.start, "builtin functions must be directly called");
  return false;
}

bool Sema_checkUnevaluatedOperand(Sema *s, const Expr *e) {
  const Expr *ovl = Sema_overloadPlaceholder(e);
  if (ovl) {
    Sema_reportUnresolvedOverload(s, ovl, e->range.start);
    return false;
  }
  return Sema_checkNotBuiltinName(s, e);
}

// ---------------------------------------------------------------------------------------------
// Identifiers

/// Declare implicitly a function called without a declaration, as Clang does: `int ()`, external,
/// in the innermost block, or at file scope outside of a body.
///
/// \param s The state.
/// \param id Its name.
/// \param range Where it is called.
/// \return the declaration.
static Decl *declareImplicitFunction(Sema *s, Ident *id, SMRange range) {
  QualType t = TypeTable_function(s->types, Sema_builtinType(s, TY_INT), NULL, 0, false, false);
  Decl *d = Decl_create(s->alloc, DECL_FUNCTION, id, range, range, t);
  d->storage = SC_EXTERN;
  d->linkage = LINKAGE_EXTERNAL;
  d->implicit = true;
  d->inBlock = s->function != NULL;
  Scope_declareAround(&s->scopes, d, NS_ORDINARY, SCOPE_BLOCK);
  if (s->function)
    id->linked = d;
  else
    Decl_defs(d)->latest = d;
  return d;
}

Expr *Sema_createDeclRef(Sema *s, Decl *d, SMRange range) {
  bool fn = d->kind == DECL_FUNCTION;
  ExprKind kind = fn && Sema_isOverloadSet(d) ? EXPR_OVERLOAD_REF : EXPR_DECL_REF;
  QualType type = d->type;
  // What a definition with an identifier list says of its parameters is no part of the type of
  // the function, but as in Clang calls look at it: see checkedCall().
  if (Decl_isUnprototyped(d))
    type = TypeTable_function(s->types, FunctionType_returnAsWritten(type), NULL, 0, false, false);
  Expr *e = Expr_create(s->cur, kind, type, range, range.start);
  e->category = fn ? VALUE_FUNCTION : VALUE_LVALUE;
  e->u.declRef.decl = d;
  return Sema_finishExpr(e);
}

Expr *Sema_makeDeclRef(Sema *s, Decl *d, SMRange range) {
  Expr *e = Sema_createDeclRef(s, d, range);
  // One of an overload set is used once it is chosen.
  if (e->kind == EXPR_DECL_REF)
    Sema_useDecl(s, d, range.start);
  return e;
}

/// \param s The state.
/// \param d A visible declaration of an object, a function, a parameter or an enumeration
///   constant.
/// \param range Where it is named.
/// \param use Called for the use of it: Sema_useDecl(), or Sema_useCorrected().
/// \return the reference to it.
static Expr *referToAs(Sema *s, Decl *d, SMRange range, void (*use)(Sema *s, Decl *d, SMLoc loc)) {
  if (d->kind == DECL_ENUM_CONST) {
    QualType type = d->u.enumConst.hasError ? TypeTable_unknown(s->types) : d->type;
    Expr *e = Expr_create(s->cur, EXPR_ENUM_CONST, type, range, range.start);
    e->u.enumConst.decl = d;
    e->u.enumConst.value = d->u.enumConst.value;
    use(s, d, range.start);
    return Sema_finishExpr(e);
  }
  assert(
      (d->kind == DECL_VAR || d->kind == DECL_FUNCTION || d->kind == DECL_PARAM) &&
      "an object, a function or a parameter");
  Expr *e = Sema_createDeclRef(s, d, range);
  if (e->kind == EXPR_DECL_REF)
    use(s, d, range.start);
  return e;
}

/// referToAs() for a declaration named as it is.
static Expr *referTo(Sema *s, Decl *d, SMRange range) {
  return referToAs(s, d, range, Sema_useDecl);
}

/// An undeclared identifier's diagnostics, waiting (see Sema::deferTypos_).
typedef struct DeferredTypo {
  /// Where the error goes.
  SMLoc loc;
  /// Its text, in the compilation's arena.
  const char *message;
  /// Where the note of a correction goes, or NULL for none.
  SMLoc noteLoc;
  /// The note's text, in the compilation's arena, or NULL.
  const char *note;
  /// The length of the text without the correction.
  int plainLength;
} DeferredTypo;

/// \param s The state.
/// \param text A text.
/// \return a copy of \p text in the compilation's arena.
static const char *arenaCopy(Sema *s, const char *text) {
  size_t n = strlen(text) + 1;
  char *copy = BumpAlloc_alloc(s->alloc, n);
  memcpy(copy, text, n);
  return copy;
}

UndeclaredMark Sema_beginDeferTypos(Sema *s) {
  ++s->deferTypos_;
  return Sema_openUndeclared(s);
}

void Sema_endDeferTypos(Sema *s, UndeclaredMark open, bool valid) {
  --s->deferTypos_;
  s->openCorrected_ = open.corrected;
  if (!valid)
    Sema_loseWaitingTypos(s, open);
  else if (!s->deferTypos_)
    Sema_reportWaitingTypos(s, open);
}

void Sema_loseWaitingTypos(Sema *s, UndeclaredMark open) {
  assert(s->deferredTypos_.used >= open.waiting && "the places nest");
  size_t size = s->deferredTypos_.used - open.waiting;
  if (!size)
    return;
  GrowableBuffer_append(&s->lateTypos_, s->deferredTypos_.data + open.waiting, size);
  s->deferredTypos_.used = open.waiting;
}

void Sema_reportWaitingTypos(Sema *s, UndeclaredMark open) {
  if (s->deferredTypos_.used <= open.waiting)
    return;
  for (size_t at = open.waiting; at < s->deferredTypos_.used; at += sizeof(DeferredTypo)) {
    const DeferredTypo *typo = (const DeferredTypo *)(s->deferredTypos_.data + at);
    SourceMgr_reportError(s->sm, typo->loc, "%s", typo->message);
    if (typo->note)
      SourceMgr_reportNote(s->sm, typo->noteLoc, "%s", typo->note);
  }
  s->deferredTypos_.used = open.waiting;
}

void Sema_reportLateTypos(Sema *s) {
  // As in Clang, without the corrections, which were to be tried in the expression.
  const DeferredTypo *typos = (const DeferredTypo *)s->lateTypos_.data;
  for (size_t i = 0; i < s->lateTypos_.used / sizeof(DeferredTypo); ++i)
    SourceMgr_reportError(s->sm, typos[i].loc, "%.*s", typos[i].plainLength, typos[i].message);
  s->lateTypos_.used = 0;
}

bool Sema_hasUndeclared(const Sema *s, UndeclaredMark open) {
  assert(s->openUndeclared_ >= open.count && "the places nest");
  return s->openUndeclared_ > open.count;
}

bool Sema_hasCorrected(const Sema *s, UndeclaredMark open) {
  assert(s->openCorrected_ >= open.corrected && "the places nest");
  return s->openCorrected_ > open.corrected;
}

void Sema_forgetCorrected(Sema *s, UndeclaredMark start, UndeclaredMark end) {
  size_t count = end.corrected - start.corrected;
  assert(end.corrected >= start.corrected && s->openCorrected_ >= count && "an operand");
  s->openCorrected_ -= count;
}

Expr *Sema_closeUndeclared(Sema *s, UndeclaredMark open, Expr *e) {
  bool undeclared = Sema_hasUndeclared(s, open);
  s->openUndeclared_ = open.count;
  s->openCorrected_ = open.corrected;
  if (e || undeclared)
    Sema_reportWaitingTypos(s, open);
  return undeclared ? NULL : e;
}

/// \param s The state.
/// \param range Where an undeclared identifier without a correction is written, or the name of a
///   member there is not, with candidates for a correction; it was reported.
/// \return what stands for it.
static Expr *undeclaredNode(Sema *s, SMRange range) {
  ++s->openUndeclared_;
  return Sema_recoveryExpr(s, range, range.start, NULL, 0);
}

/// Report an undeclared identifier that is not called, with Clang's typo correction: `use of
/// undeclared identifier 'x'`, or `...; did you mean 'y'?` with the note `'y' declared here`, the
/// reference then made to `y`; a keyword suggested followed by `)` makes a reference to an empty
/// overload set (Clang's recovery), one followed by anything else is the keyword the parser
/// takes in its place.
///
/// \param s The state.
/// \param id The identifier.
/// \param range Where it is written.
/// \param ctx How it is used.
/// \param replacement Receives the keyword the parser takes in place of the identifier, or NULL.
/// \return the reference after a correction to a declaration or the empty set, NULL with
///   \p replacement, else a recovery expression (see Sema_openUndeclared()).
static Expr *undeclared(
    Sema *s,
    Ident *id,
    SMRange range,
    const IdentifierContext *ctx,
    const char **replacement) {
  const char *name = id->name->str.data;
  TypoCorrection tc;
  bool corrected = range.start != s->failedTypo_ && Sema_correctIdentifier(s, id, ctx, &tc);
  if (s->deferTypos_ && !(corrected && !tc.decl)) {
    // Clang's delayed typo: its diagnostics wait, but for a keyword. A correction that is no
    // integer is not made, so that nothing is said of it before.
    Expr *e = NULL;
    StringBuffer msg, note;
    StringBuffer_init(&msg);
    StringBuffer_init(&note);
    DeferredTypo t = {range.start, NULL, NULL, NULL, 0};
    StringBuffer_appendSprintf(&msg, "use of undeclared identifier '%s'", name);
    t.plainLength = (int)strlen(msg.data);
    if (corrected) {
      StringBuffer_appendSprintf(&msg, "; did you mean '%s'?", tc.name);
      StringBuffer_appendSprintf(&note, "'%s' declared here", tc.name);
      t.noteLoc = tc.decl->nameRange.start;
      t.note = arenaCopy(s, note.data);
      ++s->openCorrected_;
      if (QualType_isIntegerType(tc.decl->type))
        e = referToAs(s, (Decl *)tc.decl, range, Sema_useCorrected);
    }
    t.message = arenaCopy(s, msg.data);
    GrowableBuffer_append(&s->deferredTypos_, &t, sizeof(t));
    StringBuffer_done(&note);
    StringBuffer_done(&msg);
    return e ? e : undeclaredNode(s, range);
  }
  if (!corrected) {
    SourceMgr_reportError(s->sm, range.start, "use of undeclared identifier '%s'", name);
    return undeclaredNode(s, range);
  }
  SourceMgr_reportError(
      s->sm, range.start, "use of undeclared identifier '%s'; did you mean '%s'?", name, tc.name);
  if (tc.decl) {
    SourceMgr_reportNote(s->sm, tc.decl->nameRange.start, "'%s' declared here", tc.name);
    ++s->openCorrected_;
    return referToAs(s, (Decl *)tc.decl, range, Sema_useCorrected);
  }
  if (!ctx->beforeRParen) {
    *replacement = tc.name;
    return NULL;
  }
  Expr *e =
      Expr_create(s->cur, EXPR_OVERLOAD_REF, Sema_builtinType(s, TY_VOID), range, range.start);
  e->category = VALUE_FUNCTION;
  e->u.declRef.decl = NULL;
  return Sema_finishExpr(e);
}

Expr *Sema_actOnIdentifier(
    Sema *s,
    Ident *id,
    SMRange range,
    const IdentifierContext *ctx,
    const char **replacement) {
  *replacement = NULL;
  Decl *d = Scope_lookup(id, NS_ORDINARY);
  const char *name = id->name->str.data;
  // As Clang: the declaration was reported, and what names it reports nothing more.
  if (d && d->invalid)
    return Sema_recoveryExpr(s, range, range.start, NULL, 0);
  if (d)
    return referTo(s, d, range);
  d = Sema_lookupBuiltin(s, id, range);
  if (d)
    return Sema_makeDeclRef(s, d, range);
  if (!ctx->called)
    return undeclared(s, id, range, ctx, replacement);
  // As Clang's ImplicitlyDefineFunction(): one that a closed block declared is visible again.
  Decl *linked = id->linked;
  if (linked) {
    linked->replaced = false;
    Scope_declareAround(&s->scopes, linked, NS_ORDINARY, SCOPE_BLOCK);
    if (linked->kind == DECL_FUNCTION)
      Sema_updateOverloadSet(linked);
    QualType implicit =
        TypeTable_function(s->types, Sema_builtinType(s, TY_INT), NULL, 0, false, false);
    if (linked->kind != DECL_FUNCTION || !QualType_compatible(linked->type, implicit)) {
      SourceMgr_reportWarning(
          s->sm,
          range.start,
          WARN_OUT_OF_SCOPE_DECLARATION,
          "use of out-of-scope declaration of '%s'",
          name);
      SourceMgr_reportNote(s->sm, linked->nameRange.start, "previous declaration is here");
      if (linked->invalid)
        return Sema_recoveryExpr(s, range, range.start, NULL, 0);
      return referTo(s, linked, range);
    }
  }
  if (strncmp(name, "__builtin_", 10) == 0) {
    SourceMgr_reportWarning(
        s->sm, range.start, WARN_UNKNOWN_BUILTIN, "use of unknown builtin '%s'", name);
  } else {
    // Clang looks for a function the call may have meant only where the warning is not
    // dropped (an error by default).
    TypoCorrection tc;
    bool corrected = !linked && !SourceMgr_isInSystemHeader(s->sm, range.start) &&
        Sema_correctFunction(s, id, &tc);
    StringBuffer msg, n1, n2;
    StringBuffer_init(&msg);
    StringBuffer_init(&n1);
    StringBuffer_init(&n2);
    StringBuffer_appendSprintf(
        &msg,
        "call to undeclared function '%s'; ISO C99 and later do not support implicit function "
        "declarations",
        name);
    DiagnosticInfo notes[2];
    if (corrected) {
      StringBuffer_appendSprintf(&n1, "did you mean '%s'?", tc.name);
      StringBuffer_appendSprintf(&n2, "'%s' declared here", tc.name);
      notes[0] =
          (DiagnosticInfo){.kind = DIAG_KIND_NOTE, .message = n1.data, .primaryLoc = range.start};
      notes[1] = (DiagnosticInfo){
          .kind = DIAG_KIND_NOTE, .message = n2.data, .primaryLoc = tc.decl->nameRange.start};
    }
    Sema_reportWithNotes(
        s, WARN_IMPLICIT_FUNCTION_DECL, range.start, msg.data, notes, corrected ? 2 : 0);
    StringBuffer_done(&n2);
    StringBuffer_done(&n1);
    StringBuffer_done(&msg);
    const char *header = Sema_builtinRequiredHeader(name);
    if (header) {
      SourceMgr_reportWarning(
          s->sm,
          range.start,
          WARN_BUILTIN_REQUIRES_HEADER,
          "declaration of built-in function '%s' requires inclusion of the header <%s>",
          name,
          header);
    }
  }
  return Sema_makeDeclRef(s, linked ? linked : declareImplicitFunction(s, id, range), range);
}

// ---------------------------------------------------------------------------------------------
// String literals

Expr *Sema_actOnStringLiteral(Sema *s, const CToken *tok) {
  if (tok->flags & CTOKEN_FLAG_UNUSABLE)
    return NULL;
  const Target *target = TypeTable_target(s->types);
  LiteralEncoding enc = tok->u.string.encoding;
  QualType elem;
  switch (enc) {
  case LITERAL_ENCODING_WIDE:
    elem = Sema_targetIntType(s, target->wcharType);
    break;
  case LITERAL_ENCODING_UTF16:
    elem = Sema_targetIntType(s, target->char16Type);
    break;
  case LITERAL_ENCODING_UTF32:
    elem = Sema_targetIntType(s, target->char32Type);
    break;
  default:
    elem = Sema_builtinType(s, TY_CHAR);
    break;
  }
  size_t length = tok->u.string.length;
  QualType t = TypeTable_array(s->types, elem, ARRAY_BOUND_CONSTANT, length + 1, NULL);
  // From the first piece to the last, as the range of any other expression spans its tokens.
  SMRange range = tok->range;
  if (tok->u.string.pieceCount > 1)
    range.end = tok->u.string.pieces[tok->u.string.pieceCount - 1].end;
  Expr *e = Expr_create(s->cur, EXPR_STRING_LITERAL, t, range, range.start);
  e->category = VALUE_LVALUE;
  size_t bytes = enc == LITERAL_ENCODING_ORDINARY || enc == LITERAL_ENCODING_UTF8
      ? length
      : length * sizeof(uint32_t);
  char *data = BumpAlloc_alloc(s->cur, bytes ? bytes : 1);
  if (bytes)
    memcpy(data, tok->u.string.data, bytes);
  e->u.string.data = data;
  e->u.string.length = length;
  e->u.string.encoding = enc;
  return Sema_finishExpr(e);
}

/// Append the declaration of a function as `__PRETTY_FUNCTION__` has it, `int *f(char *, ...)`: the
/// types as written, the parameters adjusted; without a parameter type list `int f()`.
///
/// \param fn The declaration of the function.
/// \param out Receives the text.
static void appendSignature(const Decl *fn, StringBuffer *out) {
  StringBuffer declarator;
  StringBuffer_initFromCString(&declarator, Decl_name(fn));
  StringBuffer_pushBack(&declarator, '(');
  if (fn->u.function.hasPrototype) {
    unsigned count = fn->u.function.paramCount;
    for (unsigned i = 0; i < count; ++i) {
      if (i)
        StringBuffer_append(&declarator, ", ");
      QualType_print(fn->u.function.params[i]->type, &declarator);
    }
    if (FunctionType_isVariadic(fn->type))
      StringBuffer_append(&declarator, count ? ", ..." : "...");
    else if (!count)
      StringBuffer_append(&declarator, "void");
  }
  StringBuffer_pushBack(&declarator, ')');
  QualType_printDeclaration(FunctionType_returnAsWritten(fn->type), declarator.data, out);
  StringBuffer_done(&declarator);
}

Expr *Sema_actOnPredefined(Sema *s, PredefinedKind kind, SMRange range) {
  StringBuffer text;
  StringBuffer_init(&text);
  if (!s->function) {
    // Clang's strings.
    if (kind == PREDEFINED_PRETTY_FUNCTION)
      StringBuffer_append(&text, "top level");
    SourceMgr_reportWarning(
        s->sm,
        range.start,
        WARN_PREDEFINED_IDENTIFIER_OUTSIDE_FUNCTION,
        "predefined identifier is only valid inside function");
  } else if (
      kind == PREDEFINED_PRETTY_FUNCTION && QualType_kind(s->function->fn->type) == TY_FUNCTION) {
    appendSignature(s->function->fn, &text);
  } else {
    StringBuffer_append(&text, Decl_name(s->function->fn));
  }
  size_t length = text.length;
  QualType elem = QualType_withQuals(Sema_builtinType(s, TY_CHAR), QUAL_CONST);
  QualType t = TypeTable_array(s->types, elem, ARRAY_BOUND_CONSTANT, length + 1, NULL);
  Expr *str = Expr_create(s->cur, EXPR_STRING_LITERAL, t, range, range.start);
  str->category = VALUE_LVALUE;
  char *data = BumpAlloc_alloc(s->cur, length + 1);
  memcpy(data, text.data, length + 1);
  StringBuffer_done(&text);
  str->u.string.data = data;
  str->u.string.length = length;
  str->u.string.encoding = LITERAL_ENCODING_ORDINARY;
  Sema_finishExpr(str);
  Expr *e = Expr_create(s->cur, EXPR_PREDEFINED, t, range, range.start);
  e->category = VALUE_LVALUE;
  e->u.predefined.kind = kind;
  e->u.predefined.string = str;
  return Sema_finishExpr(e);
}

// ---------------------------------------------------------------------------------------------
// Subscripts

/// \param t The type that a pointer that is dereferenced or subscripted points to, not a function
///   type.
/// \return the value category of the result: C has no lvalue of unqualified `void`, which Clang
///   makes a value.
static ValueCategory objectCategory(QualType t) {
  return QualType_kind(t) == TY_VOID && !QualType_quals(t) ? VALUE_RVALUE : VALUE_LVALUE;
}

/// \param s The state.
/// \param lhs An operand of a subscript, converted.
/// \param rhs The other one; the type of one of the two depends on an error.
/// \return the type of the element: of a pointer whose element type has the error in it, with
///   an integer, that type, else one that is not known.
static QualType unknownElement(Sema *s, const Expr *lhs, const Expr *rhs) {
  const Expr *base = QualType_isIntegerType(rhs->type) ? lhs
      : QualType_isIntegerType(lhs->type)              ? rhs
                                                       : NULL;
  if (base && QualType_kind(base->type) == TY_POINTER) {
    QualType elem = Sema_pointee(s, base->type);
    if (QualType_hasError(elem))
      return elem;
  }
  return TypeTable_unknown(s->types);
}

Expr *Sema_actOnSubscript(Sema *s, Expr *lhs, SMLoc lbracketLoc, Expr *rhs, SMRange rbracket) {
  lhs = Sema_defaultConversion(s, lhs);
  rhs = lhs ? Sema_defaultConversion(s, rhs) : NULL;
  if (!rhs)
    return NULL;
  // Without a type for one of them, the left one is taken for the pointer.
  bool unknown = Sema_typeHasError(lhs->type) || Sema_typeHasError(rhs->type);
  Expr *base = lhs, *index = rhs;
  if (!unknown && QualType_kind(lhs->type) != TY_POINTER &&
      QualType_kind(rhs->type) == TY_POINTER) {
    base = rhs;
    index = lhs;
  }
  if (!unknown && QualType_kind(base->type) != TY_POINTER) {
    SourceMgr_reportError(
        s->sm, lbracketLoc, "subscripted value is not an array, pointer, or vector");
    return NULL;
  }
  if (!Expr_isUnchecked(index) && !QualType_isIntegerType(index->type)) {
    SourceMgr_reportError(s->sm, lbracketLoc, "array subscript is not an integer");
    return NULL;
  }
  QualType elem = unknown ? unknownElement(s, lhs, rhs) : Sema_pointee(s, base->type);
  if (QualType_kind(elem) == TY_FUNCTION) {
    Sema_error(s, base->range.start, "subscript of pointer to function type %T", elem);
    return NULL;
  }
  if (!unknown && !Sema_isVoidObject(elem) && !QualType_isComplete(elem)) {
    Sema_errorIncomplete(s, lbracketLoc, elem, "subscript of pointer to incomplete type %T", elem);
    return NULL;
  }
  if (Sema_isVoidObject(elem)) {
    SourceMgr_reportWarning(
        s->sm,
        lbracketLoc,
        WARN_GNU_POINTER_ARITH,
        "subscript of a pointer to void is a GNU extension");
  }
  SMRange range = {lhs->range.start, rbracket.end};
  Expr *e = Expr_create(s->cur, EXPR_SUBSCRIPT, elem, range, lhs->range.start);
  // Clang classifies the subscript as an lvalue for `&` and the assignments all the same.
  e->category = objectCategory(elem);
  e->u.subscript.lhs = lhs;
  e->u.subscript.rhs = rhs;
  e->u.subscript.swapped = !QualType_isIntegerType(rhs->type);
  e->u.subscript.rbracketLoc = rbracket.start;
  return Sema_finishExpr(e);
}

// ---------------------------------------------------------------------------------------------
// Member access

/// The most members a name may be found through: the member and the anonymous members around it,
/// each in braces of its own (the parser's bracket limit).
#define MEMBER_PATH_MAX 260

/// Report the access to a member of an atomic structure or union, undefined behavior (C11
/// 6.5.2.3p5): Clang's error by default, in an evaluated expression. As in Clang, it is reported
/// for any atomic type, whether the type it holds has members or not.
///
/// \param s The state.
/// \param opLoc The `.` or `->`.
/// \param type An atomic type, the type of what the access is to a member of.
/// \return the type that \p type holds, without the qualifiers of \p type, which the member then
///   does not have either, as in Clang.
static QualType accessThroughAtomic(Sema *s, SMLoc opLoc, QualType type) {
  if (s->context.kind == EVAL_EVALUATED) {
    SourceMgr_reportWarning(
        s->sm,
        opLoc,
        WARN_ATOMIC_ACCESS,
        "accessing a member of an atomic structure or union is undefined behavior");
  }
  return QualType_valueType(type);
}

/// \param base The operand of a member access.
/// \param arrow Whether the operator is `->`: the `.` of a pointer, atomic or not, is an error
///   whatever it points to.
/// \return whether nothing is known of it: it shows no type because of an error, or its type is
///   that of a compound literal of an array type that its list, not checked, does not complete
///   (Clang takes that type for one that is not known here alone).
static bool isUnknownBase(const Expr *base, bool arrow) {
  TypeKind k = QualType_kind(base->type);
  if (Sema_typeHasError(base->type))
    return arrow || QualType_kind(QualType_valueType(base->type)) != TY_POINTER;
  if (!Expr_isUnchecked(base) || k != TY_ARRAY ||
      ArrayType_bound(base->type) != ARRAY_BOUND_UNKNOWN)
    return false;
  // The operand its type is of.
  for (const Expr *e = base;;) {
    if (e->kind == EXPR_PAREN)
      e = e->u.paren.sub;
    else if (e->kind == EXPR_UNARY && e->u.unary.op == EXPR_OP_EXTENSION)
      e = e->u.unary.operand;
    else if (e->kind == EXPR_BINARY && e->u.binary.op == EXPR_OP_COMMA)
      e = e->u.binary.rhs;
    else if (e->kind == EXPR_ASSIGN)
      e = e->u.assign.lhs;
    else if (e->kind == EXPR_GENERIC)
      e = e->u.generic.assocs[e->u.generic.selected].expr;
    else if (e->kind == EXPR_CHOOSE)
      e = e->u.choose.chooseLhs ? e->u.choose.lhs : e->u.choose.rhs;
    else
      return e->kind == EXPR_COMPOUND_LITERAL;
  }
}

/// \param t A type.
/// \return whether it is a structure or union type.
static bool isRecord(QualType t) {
  TypeKind k = QualType_kind(t);
  return k == TY_STRUCT || k == TY_UNION;
}

/// \param t A type.
/// \return whether it is a pointer to a structure or union.
static bool isPointerToRecord(QualType t) {
  return QualType_kind(t) == TY_POINTER && isRecord(PointerType_pointee(t));
}

/// The function that is the operand of a member access was meant to be called, as Clang takes it
/// (its tryToRecoverWithCall()), if it takes no arguments and returns what the operator is for:
/// `base of member reference is a function; perhaps you meant to call it with no arguments?` at
/// the operand.
///
/// \param s The state.
/// \param base The operand.
/// \param arrow Whether the operator is `->`.
/// \return the call, a recovery expression after an error in it; NULL, and nothing is reported, if
///   the operand is no such function.
static Expr *callMemberBase(Sema *s, Expr *base, bool arrow) {
  QualType fn = base->type;
  if (QualType_kind(fn) == TY_POINTER)
    fn = PointerType_pointee(fn);
  if (QualType_kind(fn) != TY_FUNCTION || FunctionType_paramCount(fn) != 0)
    return NULL;
  // As Clang: a function without a prototype only by its name.
  const Expr *named = Expr_ignoreParens(base);
  if (named->kind == EXPR_IMPLICIT_CAST && named->u.cast.castKind == CAST_FUNCTION_TO_POINTER_DECAY)
    named = Expr_ignoreParens(named->u.cast.operand);
  bool isName = named->kind == EXPR_DECL_REF && named->u.declRef.decl->kind == DECL_FUNCTION;
  if (!FunctionType_isPrototyped(fn) ? !isName : FunctionType_isVariadic(fn))
    return NULL;
  QualType result = FunctionType_return(fn);
  if (arrow ? !isPointerToRecord(result) : !isRecord(result))
    return NULL;
  SourceMgr_reportError(
      s->sm,
      base->loc,
      "base of member reference is a function; perhaps you meant to call it with no arguments?");
  SMLoc end = base->range.end;
  return Sema_actOnCall(s, base, end, NULL, 0, (SMRange){end, end});
}

/// Find the structure or union whose member an access names, as Clang's LookupMemberExpr() does. It
/// goes on after three of the errors: with the other operator after `->` on a structure or union
/// (`member reference type 'T' is not a pointer; did you mean to use '.'?`) and after `.` on a
/// pointer to one (`... is a pointer; did you mean to use '->'?`), and with the call of a function
/// (see callMemberBase()).
///
/// \param s The state.
/// \param base The operand; receives the one of the access.
/// \param arrow Whether the operator is `->`; receives the one of the access.
/// \param opLoc The operator.
/// \param nameLoc The member's name.
/// \param record Receives the type of the structure or union.
/// \return false after an error that leaves none.
static bool
findMemberBase(Sema *s, Expr **base, bool *arrow, SMLoc opLoc, SMLoc nameLoc, QualType *record) {
  for (;;) {
    if (*arrow)
      *base = Sema_defaultConversion(s, *base);
    if (!*base || (!*arrow && !Sema_checkUnevaluatedOperand(s, *base)))
      return false;
    QualType t = (*base)->type;
    if (*arrow && isRecord(t)) {
      Sema_error(
          s, opLoc, "member reference type %T is not a pointer; did you mean to use '.'?", t);
      *arrow = false;
    } else if (*arrow) {
      if (QualType_kind(t) != TY_POINTER) {
        Sema_error(s, nameLoc, "member reference type %T is not a pointer", t);
        return false;
      }
      t = Sema_pointee(s, t);
    }
    if (QualType_kind(t) == TY_ATOMIC) {
      ValueCategory category = (*base)->category;
      t = accessThroughAtomic(s, opLoc, t);
      *base =
          Sema_implicitCast(s, *base, *arrow ? Sema_pointerTo(s, t) : t, CAST_ATOMIC_TO_NON_ATOMIC);
      (*base)->category = category;
    }
    if (isRecord(t)) {
      *record = t;
      return true;
    }
    // As Clang, not if the type of the pointer has an error in it.
    if (!*arrow && isPointerToRecord(t) && !QualType_hasError((*base)->type)) {
      Sema_error(s, opLoc, "member reference type %T is a pointer; did you mean to use '->'?", t);
      *arrow = true;
      continue;
    }
    Expr *call = callMemberBase(s, *base, *arrow);
    if (!call) {
      Sema_error(s, opLoc, "member reference base type %T is not a structure or union", t);
      return false;
    }
    if (Expr_isUnchecked(call))
      return false;
    *base = call;
  }
}

/// Sema_actOnMember() for an operand.
///
/// \param s The state.
/// \param base The operand.
/// \param arrow Whether the operator is `->`.
/// \param opLoc The operator.
/// \param name The member's name.
/// \param nameRange Where it is written.
/// \return the node, or NULL after an error that leaves none.
static Expr *
checkedMember(Sema *s, Expr *base, bool arrow, SMLoc opLoc, const Ident *name, SMRange nameRange) {
  if (isUnknownBase(base, arrow))
    return Sema_uncheckedMember(s, base, arrow, name, nameRange);
  QualType recordType;
  if (!findMemberBase(s, &base, &arrow, opLoc, nameRange.start, &recordType))
    return NULL;
  if (!QualType_isComplete(recordType)) {
    Sema_errorIncomplete(
        s,
        opLoc,
        recordType,
        "incomplete definition of type %T",
        QualType_unqualified(QualType_canonical(recordType)));
    return NULL;
  }
  size_t path[MEMBER_PATH_MAX];
  size_t depth = 0;
  uint64_t bitOffset = 0;
  bool isCorrected = false;
  if (!RecordType_findMember(recordType, name->name, path, MEMBER_PATH_MAX, &depth, &bitOffset)) {
    QualType shown = QualType_unqualified(recordType);
    TypoCorrection tc;
    if (!Sema_correctMember(s, recordType, name->name, &tc)) {
      Sema_error(s, nameRange.start, "no member named '%s' in %C", name->name->str.data, shown);
      return tc.near ? undeclaredNode(s, nameRange) : NULL;
    }
    Sema_error(
        s,
        nameRange.start,
        "no member named '%s' in %C; did you mean '%s'?",
        name->name->str.data,
        shown,
        tc.name);
    if (tc.member->decl)
      SourceMgr_reportNote(s->sm, tc.member->decl->nameRange.start, "'%s' declared here", tc.name);
    ++s->openCorrected_;
    isCorrected = true;
    // Clang goes on with the member it suggests.
    if (!RecordType_findMember(
            recordType, tc.member->name, path, MEMBER_PATH_MAX, &depth, &bitOffset))
      return NULL;
  }
  // As Clang: a member that was reported reports nothing more.
  const RecordMember *found = NULL;
  for (size_t i = 0; i < depth; ++i)
    found = RecordType_member(i ? found->type : recordType, path[i]);
  if (found->decl && found->decl->invalid) {
    return Sema_recoveryExpr(
        s, (SMRange){base->range.start, nameRange.end}, nameRange.start, &base, 1);
  }
  if (found->decl)
    (isCorrected ? Sema_useCorrected : Sema_useDecl)(s, found->decl, nameRange.start);
  unsigned quals = QualType_quals(recordType);
  bool lvalue = arrow || base->category == VALUE_LVALUE;
  QualType record = recordType;
  Expr *e = base;
  for (size_t i = 0; i < depth; ++i) {
    const RecordMember *m = RecordType_member(record, path[i]);
    // As in Clang, a type that has the qualifiers of the structure is spelled as the member's.
    unsigned memberQuals = QualType_elementQuals(m->type);
    QualType t = m->type;
    if (quals & ~memberQuals)
      t = QualType_withQuals(t, quals | memberQuals);
    SMRange range = {base->range.start, nameRange.end};
    Expr *access = Expr_create(s->cur, EXPR_MEMBER, t, range, nameRange.start);
    access->category = lvalue ? VALUE_LVALUE : VALUE_RVALUE;
    access->u.member.base = e;
    access->u.member.record = record;
    access->u.member.memberIndex = path[i];
    access->u.member.arrow = arrow && i == 0;
    access->u.member.implicit = i + 1 < depth;
    e = Sema_finishExpr(access);
    record = m->type;
    quals = QualType_quals(t);
  }
  return e;
}

Expr *Sema_actOnMember(
    Sema *s,
    Expr *base,
    bool arrow,
    SMLoc opLoc,
    const Ident *name,
    SMRange nameRange) {
  if (!base)
    return NULL;
  Expr *e = checkedMember(s, base, arrow, opLoc, name, nameRange);
  if (e)
    return e;
  SMRange range = {base->range.start, nameRange.end};
  return Sema_recoveryExpr(s, range, range.start, &base, 1);
}

// ---------------------------------------------------------------------------------------------
// &, *, ++ and --

/// The declaration whose object an lvalue designates or is a part of, as Clang's getPrimaryDecl()
/// finds it: through parentheses, implicit conversions, `__extension__`, the structure or union
/// of a `.` (not of a `->`), and the array a subscript indexes (not a pointer).
///
/// \param e An expression.
/// \return the declaration, or NULL if there is none.
static const Decl *primaryDecl(const Expr *e) {
  for (;;) {
    switch (e->kind) {
    case EXPR_DECL_REF:
      return e->u.declRef.decl;
    case EXPR_PAREN:
      e = e->u.paren.sub;
      break;
    case EXPR_IMPLICIT_CAST:
      e = e->u.cast.operand;
      break;
    case EXPR_UNARY:
      if (e->u.unary.op != EXPR_OP_EXTENSION)
        return NULL;
      e = e->u.unary.operand;
      break;
    case EXPR_MEMBER:
      if (e->u.member.arrow)
        return NULL;
      e = e->u.member.base;
      break;
    case EXPR_SUBSCRIPT: {
      const Expr *base = e->u.subscript.swapped ? e->u.subscript.rhs : e->u.subscript.lhs;
      if (base->kind != EXPR_IMPLICIT_CAST || QualType_kind(base->u.cast.operand->type) != TY_ARRAY)
        return NULL;
      e = base->u.cast.operand;
      break;
    }
    default:
      return NULL;
    }
  }
}

Expr *Sema_actOnAddressOf(Sema *s, SMLoc opLoc, Expr *operand) {
  if (Expr_isUnchecked(operand))
    return Sema_uncheckedUnary(s, EXPR_OP_ADDR, (SMRange){opLoc, opLoc}, operand);
  SMRange range = {opLoc, operand->range.end};
  if (Sema_overloadPlaceholder(operand)) {
    // Its target type may select a member of the set: it stays unresolved until then.
    Expr *e = Expr_create(s->cur, EXPR_UNARY, operand->type, range, opLoc);
    e->u.unary.op = EXPR_OP_ADDR;
    e->u.unary.operand = operand;
    return Sema_finishExpr(e);
  }
  // As in Clang also through `__extension__` and what a `_Generic` selects.
  const Expr *inner = Expr_ignoreParensAndSelections(operand);
  if (inner->kind == EXPR_UNARY && inner->u.unary.op == EXPR_OP_DEREF) {
    // C11 6.5.3.2p3: `&*E` is E, whatever E's operand is.
    Expr *e = Expr_create(s->cur, EXPR_UNARY, inner->u.unary.operand->type, range, opLoc);
    e->u.unary.op = EXPR_OP_ADDR;
    e->u.unary.operand = operand;
    return Sema_finishExpr(e);
  }
  Sema_noteModifiedParam(operand);
  bool lvalue = operand->category == VALUE_LVALUE || inner->kind == EXPR_SUBSCRIPT;
  if (operand->category == VALUE_FUNCTION) {
    if (!Sema_checkUnevaluatedOperand(s, operand))
      return NULL;
  } else if (!lvalue) {
    Sema_error(s, opLoc, "cannot take the address of an rvalue of type %T", operand->type);
    return NULL;
  } else if (Expr_refersToBitField(operand)) {
    SourceMgr_reportError(s->sm, opLoc, "address of bit-field requested");
    return NULL;
  } else {
    const Decl *primary = primaryDecl(inner);
    if (primary && (primary->storage & SC_REGISTER)) {
      SourceMgr_reportError(s->sm, opLoc, "address of register variable requested");
      return NULL;
    }
    if (Sema_isVoidObject(operand->type) && !QualType_quals(operand->type)) {
      SourceMgr_reportWarning(
          s->sm,
          opLoc,
          WARN_ADDRESS_OF_VOID,
          "ISO C forbids taking the address of an expression of type 'void'");
    }
  }
  Expr *e = Expr_create(s->cur, EXPR_UNARY, Sema_pointerTo(s, operand->type), range, opLoc);
  e->u.unary.op = EXPR_OP_ADDR;
  e->u.unary.operand = operand;
  return Sema_finishExpr(e);
}

Expr *Sema_actOnDeref(Sema *s, SMLoc opLoc, Expr *operand, bool addressOfOperand) {
  operand = Sema_defaultConversion(s, operand);
  if (!operand)
    return NULL;
  // Not promoted before: a promotion gives an operand that is checked.
  if (Expr_isUnchecked(operand))
    return Sema_uncheckedUnary(s, EXPR_OP_DEREF, (SMRange){opLoc, opLoc}, operand);
  operand = Sema_usualUnaryConversion(s, operand);
  if (QualType_kind(operand->type) != TY_POINTER) {
    Sema_error(s, opLoc, "indirection requires pointer operand (%T invalid)", operand->type);
    return NULL;
  }
  QualType t = Sema_pointee(s, operand->type);
  if (Sema_isVoidObject(t) && !addressOfOperand && s->context.kind != EVAL_UNEVALUATED) {
    Sema_warning(
        s,
        opLoc,
        WARN_VOID_PTR_DEREFERENCE,
        "ISO C does not allow indirection on operand of type %T",
        operand->type);
  }
  SMRange range = {opLoc, operand->range.end};
  Expr *e = Expr_create(s->cur, EXPR_UNARY, t, range, opLoc);
  e->category = QualType_kind(t) == TY_FUNCTION ? VALUE_FUNCTION : objectCategory(t);
  e->u.unary.op = EXPR_OP_DEREF;
  e->u.unary.operand = operand;
  return Sema_finishExpr(e);
}

/// \param op `++` or `--`.
/// \param opRange Where it is.
/// \param operand Its operand.
/// \return the range of the expression.
static SMRange incDecRange(ExprOp op, SMRange opRange, const Expr *operand) {
  bool postfix = op == EXPR_OP_POST_INC || op == EXPR_OP_POST_DEC;
  return postfix ? (SMRange){operand->range.start, opRange.end}
                 : (SMRange){opRange.start, operand->range.end};
}

/// Sema_actOnIncDec() for an operand.
///
/// \param s The state.
/// \param op The operator.
/// \param opRange Where it is.
/// \param operand The operand.
/// \return the node, or NULL after an error.
static Expr *checkedIncDec(Sema *s, ExprOp op, SMRange opRange, Expr *operand) {
  if (Expr_isUnchecked(operand))
    return Sema_uncheckedUnary(s, op, opRange, operand);
  SMLoc opLoc = opRange.start;
  if (!Sema_checkUnevaluatedOperand(s, operand))
    return NULL;
  // The operand itself is updated, not read: its value only says what the operator does.
  QualType t =
      QualType_kind(operand->type) == TY_ATOMIC ? QualType_valueType(operand->type) : operand->type;
  TypeKind k = QualType_kind(t);
  if (!(QualType_isArithmeticType(t) || k == TY_POINTER)) {
    bool inc = op == EXPR_OP_PRE_INC || op == EXPR_OP_POST_INC;
    Sema_error(s, opLoc, "cannot %s value of type %T", inc ? "increment" : "decrement", t);
    return NULL;
  }
  if (k == TY_POINTER && !Sema_checkArithmeticPointer(s, opLoc, t))
    return NULL;
  if (k == TY_COMPLEX) {
    Sema_warning(
        s,
        opLoc,
        WARN_COMPLEX_EXTENSION,
        "ISO C does not support '++'/'--' on complex integer type %T",
        t);
  }
  if (!Sema_checkModifiableLvalue(s, operand, opLoc))
    return NULL;
  Sema_checkArrayAccess(s, operand);
  Expr *e = Expr_create(
      s->cur, EXPR_UNARY, QualType_unqualified(t), incDecRange(op, opRange, operand), opLoc);
  e->u.unary.op = op;
  e->u.unary.operand = operand;
  return Sema_finishExpr(e);
}

Expr *Sema_actOnIncDec(Sema *s, ExprOp op, SMRange opRange, Expr *operand) {
  if (!operand)
    return NULL;
  Expr *e = checkedIncDec(s, op, opRange, operand);
  if (e)
    return e;
  SMRange range = incDecRange(op, opRange, operand);
  return Sema_recoveryExpr(s, range, range.start, &operand, 1);
}
