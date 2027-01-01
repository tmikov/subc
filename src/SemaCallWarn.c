/// \file SemaCallWarn.c
/// Clang 18's warnings by what a function says of its arguments and its value: the null pointers
/// that `nonnull` and `[static N]` forbid, arrays too small for `[static N]`, the null pointer that
/// `sentinel` asks for, a null pointer returned in spite of `returns_nonnull` (SemaAttrCall.c has
/// the attributes); and those about comparing what is never null because of an attribute, or
/// because it is an address (its DiagnoseAlwaysNonNullPointer()).

#include "SemaAttrInternal.h"
#include "SemaExprInternal.h"
#include "SemaTag.h"

#include "StringBuffer.h"
#include "xmalloc.h"

#include <stdlib.h>
#include <string.h>

/// \param a A type with a constant size.
/// \param b Another one.
/// \return whether they are the same type but for the qualifiers, for an array those of the
///   elements of the innermost ones (Clang's hasSameUnqualifiedType()).
static bool isSameUnqualified(QualType a, QualType b) {
  while (QualType_kind(a) == TY_ARRAY && QualType_kind(b) == TY_ARRAY) {
    if (ArrayType_size(a) != ArrayType_size(b))
      return false;
    a = ArrayType_element(a);
    b = ArrayType_element(b);
  }
  return QualType_isSame(
      QualType_unqualified(QualType_canonical(a)), QualType_unqualified(QualType_canonical(b)));
}

// ---------------------------------------------------------------------------------------------
// The arguments of a call

/// \param s The state.
/// \param e A value.
/// \return whether it is a null pointer, or 0 (Clang's CheckNonNullExpr()); of a transparent union
///   its member.
static bool isNull(Sema *s, const Expr *e) {
  if (e->kind == EXPR_TRANSPARENT_UNION)
    e = e->u.unionArg.operand;
  bool truth;
  return Sema_isScalarType(e->type) && Sema_truthForWarning(s, e, &truth) && !truth;
}

/// Report a null pointer that `nonnull` forbids, if it is one and control comes to it.
///
/// \param s The state.
/// \param arg The argument.
/// \param loc Where the warning is.
static void checkNonNullArgument(Sema *s, const Expr *arg, SMLoc loc) {
  // Clang does not find the member of a transparent union in an operand it builds again.
  if (arg->kind == EXPR_TRANSPARENT_UNION && s->context.kind != EVAL_EVALUATED)
    return;
  if (isNull(s, arg))
    Sema_warnWhenRun(
        s, arg, loc, WARN_NONNULL, "null passed to a callee that requires a non-null argument");
}

void Sema_checkNonNullArguments(
    Sema *s,
    const Decl *callee,
    Expr *const *args,
    unsigned count,
    SMLoc rparenLoc) {
  const DeclExtra *extra = Decl_extra(callee);
  const NonNullParams *params = callee->kind == DECL_FUNCTION ? extra->nonNullParams : NULL;
  if ((!extra->nonNull && !params) || !count || !Sema_mayRun(s))
    return;
  for (const NonNullAttr *a = extra->nonNull; a; a = a->before) {
    if (a->count)
      continue;
    // For every pointer; nothing else says more.
    for (unsigned i = 0; i < count; ++i) {
      if (Sema_isNonNullType(args[i]->type))
        checkNonNullArgument(s, args[i], rparenLoc);
    }
    return;
  }
  bool *isChecked = xcalloc(count, sizeof(bool));
  for (const NonNullAttr *a = extra->nonNull; a; a = a->before) {
    for (size_t i = 0; i < a->count; ++i) {
      if (a->params[i] < count)
        isChecked[a->params[i]] = true;
    }
  }
  for (size_t i = 0; params && i < params->count && i < count; ++i) {
    if (params->locs[i])
      isChecked[i] = true;
  }
  for (unsigned i = 0; i < count; ++i) {
    if (isChecked[i])
      checkNonNullArgument(s, args[i], Sema_exprLoc(args[i]));
  }
  free(isChecked);
}

void Sema_checkSentinel(
    Sema *s,
    const Decl *callee,
    SMLoc calleeLoc,
    SMLoc lparenLoc,
    Expr *const *args,
    unsigned count) {
  const SentinelAttr *a = Decl_extra(callee)->sentinel;
  QualType fn = a ? Sema_functionTypeOf(callee->type) : (QualType){NULL, 0};
  if (!fn.type)
    return;
  bool isBlock = QualType_kind(callee->type) == TY_BLOCK_POINTER;
  DiagnosticInfo note = {
      .kind = DIAG_KIND_NOTE,
      .message = isBlock ? "block has been explicitly marked sentinel here"
                         : "function has been explicitly marked sentinel here",
      .primaryLoc = callee->nameRange.start};
  uint64_t before = FunctionType_paramCount(fn);
  if (a->mayBeParam && before)
    --before;
  if (count < before + a->after + 1) {
    StringBuffer text;
    StringBuffer_init(&text);
    StringBuffer_sprintf(
        &text,
        "not enough variable arguments in '%s' declaration to fit a sentinel",
        Decl_name(callee));
    Sema_reportRepeated(s, WARN_SENTINEL, lparenLoc, calleeLoc, text.data, &note, 1);
    StringBuffer_done(&text);
    return;
  }
  const Expr *e = args[count - a->after - 1];
  if (Expr_hasFlag(e, EXPR_FLAG_VALUE_UNKNOWN))
    return;
  if (QualType_kind(e->type) == TY_POINTER) {
    const Expr *value = Sema_ignoreParenCasts(e);
    if (Sema_isNullPointerConstant(s, value) || Sema_hasUnknownValue(s, value, FOLD_STRICT))
      return;
  }
  SMLoc after = SourceMgr_getLocAfterToken(s->sm, e->range.end);
  Sema_reportRepeated(
      s,
      WARN_SENTINEL,
      after ? after : lparenLoc,
      after ? after : calleeLoc,
      isBlock ? "missing sentinel in block call" : "missing sentinel in function call",
      &note,
      1);
}

/// \param t A type.
/// \return whether it is an array of constant bound with a size: not one of arrays of variable
///   length, which is of variable length as a whole for Clang.
static bool isConstantArray(QualType t) {
  return QualType_kind(t) == TY_ARRAY && ArrayType_bound(t) == ARRAY_BOUND_CONSTANT &&
      QualType_hasConstantSize(t) && !QualType_isTooLarge(t);
}

void Sema_checkStaticArrayArgument(Sema *s, const Decl *param, const Expr *arg, SMLoc loc) {
  if (!param->u.param.bracketStatic)
    return;
  QualType array = param->u.param.writtenType;
  const char *null = "null passed to a callee that requires a non-null argument";
  WarningID id = WARN_ARRAY_BOUNDS;
  StringBuffer text;
  StringBuffer_init(&text);
  if (Sema_isNullPointerConstant(s, arg)) {
    id = WARN_NONNULL;
    StringBuffer_append(&text, null);
  } else {
    QualType given = Sema_ignoreParenCasts(arg)->type;
    if (!isConstantArray(array) || !isConstantArray(given))
      goto done;
    QualType wanted = ArrayType_element(array), element = ArrayType_element(given);
    // As in Clang the numbers are cut off to 32 bits.
    if (isSameUnqualified(wanted, element)) {
      uint64_t has = ArrayType_size(given), needs = ArrayType_size(array);
      if (has >= needs)
        goto done;
      StringBuffer_sprintf(
          &text,
          "array argument is too small; contains %u elements, callee requires at least %u",
          (unsigned)has,
          (unsigned)needs);
    } else {
      uint64_t has = QualType_sizeOf(given), needs = QualType_sizeOf(array);
      if (has >= needs)
        goto done;
      StringBuffer_sprintf(
          &text,
          "array argument is too small; is of size %u, callee requires at least %u",
          (unsigned)has,
          (unsigned)needs);
    }
  }
  DiagnosticInfo note = {
      .kind = DIAG_KIND_NOTE,
      .message = "callee declares array parameter as static here",
      .primaryLoc = param->nameRange.start};
  // Clang does not find the brackets after a name in parentheses.
  unsigned notes = param->u.param.isGrouped ? 0 : 1;
  Sema_reportRepeated(s, id, loc, loc, text.data, &note, notes);
done:
  StringBuffer_done(&text);
}

void Sema_checkReturnedNull(Sema *s, SMLoc loc, const Expr *value) {
  if (Decl_extra(s->function->fn)->returnsNonNullLoc && isNull(s, value))
    Sema_warning(
        s, loc, WARN_NONNULL, "null returned from function that requires a non-null return value");
}

// ---------------------------------------------------------------------------------------------
// What is never null

void Sema_noteModifiedParam(const Expr *e) {
  if (e->kind == EXPR_DECL_REF && e->u.declRef.decl->kind == DECL_PARAM)
    e->u.declRef.decl->u.param.isModified = true;
}

/// \param s The state.
/// \param d A parameter.
/// \return the attribute `nonnull` that says that it is not null in the body of its function: its
///   own, or the first one of the function for it; NULL if there is none, or if the parameter was
///   changed.
static SMLoc nonNullOfParam(Sema *s, const Decl *d) {
  if (!s->function || d->u.param.isModified)
    return NULL;
  SMLoc loc = NULL;
  for (const NonNullAttr *a = Decl_extra(d)->nonNull; a; a = a->before)
    loc = a->loc;
  const Decl *fn = s->function->fn;
  const NonNullAttr *ofFunction = Decl_extra(fn)->nonNull;
  if (loc || !ofFunction)
    return loc;
  unsigned index = 0;
  while (index < fn->u.function.paramCount && fn->u.function.params[index] != d)
    ++index;
  if (index == fn->u.function.paramCount)
    return NULL;
  for (const NonNullAttr *a = ofFunction; a; a = a->before) {
    bool isFor = !a->count;
    for (size_t i = 0; !isFor && i < a->count; ++i)
      isFor = a->params[i] == index;
    if (isFor)
      loc = a->loc;
  }
  return loc;
}

/// Report a pointer that is never null.
///
/// \param s The state.
/// \param again Whether to give it again if the operand it is in is built again.
/// \param id The warning.
/// \param loc Where it is.
/// \param message Its text.
/// \param notes Its notes.
/// \param count Their number.
static void report(
    Sema *s,
    bool again,
    WarningID id,
    SMLoc loc,
    const char *message,
    const DiagnosticInfo *notes,
    unsigned count) {
  if (again)
    Sema_reportRepeated(s, id, loc, loc, message, notes, count);
  else
    Sema_reportWithNotes(s, id, loc, message, notes, count);
}

/// Report a pointer that an attribute says is not null (see Sema_warnAlwaysNonNull()).
///
/// \param s The state.
/// \param e The pointer.
/// \param attr The attribute.
/// \param isParam Whether it is `nonnull` of a parameter, not `returns_nonnull`.
/// \param null What it is compared with; NULL_POINTER_NONE for a truth value.
/// \param isEqual Whether the comparison is `==`.
/// \param again As for report().
static void warnNonNullByAttr(
    Sema *s,
    const Expr *e,
    SMLoc attr,
    bool isParam,
    NullPointerKind null,
    bool isEqual,
    bool again) {
  StringBuffer text, msg;
  StringBuffer_init(&text);
  StringBuffer_init(&msg);
  Expr_print(e, s->types, false, &text);
  const char *what = isParam ? "parameter" : "function call";
  if (null == NULL_POINTER_NONE) {
    StringBuffer_sprintf(
        &msg, "nonnull %s '%s' will evaluate to 'true' on first encounter", what, text.data);
  } else {
    StringBuffer_sprintf(
        &msg,
        "comparison of nonnull %s '%s' %sequal to a null pointer is '%s' on first encounter",
        what,
        text.data,
        isEqual ? "" : "not ",
        isEqual ? "false" : "true");
  }
  DiagnosticInfo note = {
      .kind = DIAG_KIND_NOTE,
      .message = isParam ? "declared 'nonnull' here" : "declared 'returns_nonnull' here",
      .primaryLoc = attr};
  WarningID id =
      null == NULL_POINTER_NONE ? WARN_POINTER_BOOL_CONVERSION : WARN_TAUTOLOGICAL_POINTER_COMPARE;
  report(s, again, id, e->loc, msg.data, &note, 1);
  StringBuffer_done(&msg);
  StringBuffer_done(&text);
}

/// \param e A function, used as a pointer that is never null.
/// \param null What it is compared with; NULL_POINTER_NONE for a truth value.
/// \return whether the value of a call of it could have been meant: it needs no arguments and
///   returns what goes there.
static bool isCallMeant(const Expr *e, NullPointerKind null) {
  if (e->kind != EXPR_DECL_REF)
    return false;
  QualType fn = e->u.declRef.decl->type;
  if (FunctionType_paramCount(fn))
    return false;
  QualType result = QualType_canonical(FunctionType_returnAsWritten(fn));
  if (null == NULL_POINTER_NONE)
    return QualType_kind(result) == TY_BOOL;
  return QualType_kind(result) == TY_POINTER || QualType_isIntegerType(result);
}

/// \param s The state.
/// \param loc A location.
/// \return whether it is in the replacement list of a macro, also of one in an argument of
///   another; or perhaps, in the arguments of too many.
static bool isInAnyMacroBody(const Sema *s, SMLoc loc) {
  SourceExpansionInfo info;
  for (unsigned depth = 0; SourceMgr_getExpansionInfo(s->sm, loc, &info); ++depth) {
    if (!info.isArgument || depth == SEMA_MAX_EXPANSION_DEPTH)
      return true;
    loc = info.originLoc;
  }
  return false;
}

void Sema_warnAlwaysNonNull(
    Sema *s,
    const Expr *e,
    NullPointerKind null,
    bool isEqual,
    SMLoc ctx,
    bool again) {
  bool isTruth = null == NULL_POINTER_NONE;
  // Clang compares an array without a value for an error, but does not convert it to `_Bool`.
  if (isTruth && Expr_hasFlag(e, EXPR_FLAG_VALUE_UNKNOWN))
    return;
  // What is converted to `_Bool` is what the parentheses hold.
  if (isTruth)
    e = Sema_ignoreParenImpCasts(e);
  // The context counts only for what is in a macro itself, an argument of it.
  if (Sema_isInMacro(s, e->loc) && (isInAnyMacroBody(s, e->loc) || isInAnyMacroBody(s, ctx)))
    return;
  while (e->kind == EXPR_IMPLICIT_CAST)
    e = e->u.cast.operand;
  bool addressOf = false;
  const Expr *inner = Expr_ignoreParens(e);
  if (inner->kind == EXPR_UNARY) {
    if (inner->u.unary.op != EXPR_OP_ADDR)
      return;
    addressOf = true;
    e = inner->u.unary.operand;
  }
  const Expr *call = Sema_ignoreParenImpCasts(e);
  if (call->kind == EXPR_CALL) {
    const Decl *fn = Expr_calleeDecl(call);
    SMLoc attr = fn && fn->kind == DECL_FUNCTION ? Decl_extra(fn)->returnsNonNullLoc : NULL;
    if (attr)
      warnNonNullByAttr(s, e, attr, false, null, isEqual, again);
    return;
  }
  QualType t;
  if (e->kind == EXPR_DECL_REF) {
    const Decl *d = e->u.declRef.decl;
    // The address of a weak one may be null.
    if (Decl_isWeak(d))
      return;
    SMLoc attr = d->kind == DECL_PARAM ? nonNullOfParam(s, d) : NULL;
    if (attr) {
      warnNonNullByAttr(s, e, attr, true, null, isEqual, again);
      return;
    }
    t = d->type;
  } else if (e->kind == EXPR_MEMBER) {
    const RecordMember *m = RecordType_member(e->u.member.record, e->u.member.memberIndex);
    t = m->type;
  } else {
    return;
  }
  TypeKind k = QualType_kind(t);
  bool isFunction = k == TY_FUNCTION, isArray = k == TY_ARRAY;
  if ((addressOf && isFunction) || (!addressOf && !isFunction && !isArray))
    return;
  StringBuffer text, msg;
  StringBuffer_init(&text);
  StringBuffer_init(&msg);
  Expr_print(e, s->types, false, &text);
  const char *what = addressOf ? "address of" : isFunction ? "function" : "array";
  WarningID id;
  if (isTruth) {
    StringBuffer_appendSprintf(
        &msg,
        "address of%s '%s' will always evaluate to 'true'",
        addressOf        ? ""
            : isFunction ? " function"
                         : " array",
        text.data);
    id = WARN_POINTER_BOOL_CONVERSION;
  } else {
    StringBuffer_appendSprintf(
        &msg,
        "comparison of %s '%s' %sequal to a null pointer is always %s",
        what,
        text.data,
        isEqual ? "" : "not ",
        isEqual ? "false" : "true");
    id = WARN_TAUTOLOGICAL_POINTER_COMPARE;
  }
  DiagnosticInfo notes[] = {
      {.kind = DIAG_KIND_NOTE,
       .message = "prefix with the address-of operator to silence this warning",
       .primaryLoc = e->loc},
      {.kind = DIAG_KIND_NOTE,
       .message = "suffix with parentheses to turn this into a function call",
       .primaryLoc = e->loc}};
  unsigned count = !isFunction ? 0 : isCallMeant(e, null) ? 2 : 1;
  report(s, again, id, e->loc, msg.data, notes, count);
  StringBuffer_done(&msg);
  StringBuffer_done(&text);
}
