/// \file SemaExprCall.c
/// Calls (C11 6.5.2.2) with Clang 18's diagnostics: the called expression, its return type
/// complete, the number of the arguments against the prototype, each argument converted to its
/// parameter by the assignment conversion (see Sema_checkAssignment()) with the note at the
/// parameter, the default argument promotions of the others, calls to functions without a
/// prototype. The member of an overload set a call calls is SemaOverload.c's to choose.

#include "SemaAvailability.h"
#include "SemaBuiltinInternal.h"
#include "SemaExprInternal.h"
#include "SemaTag.h"

#include "xmalloc.h"

#include <stdlib.h>
#include <string.h>

// ---------------------------------------------------------------------------------------------
// Calls

/// The default argument promotions (C11 6.5.2.2p6) of an argument without a parameter: its
/// default conversions, the integer promotions, `float` to `double`, or as much of that as the
/// function takes; an argument of an incomplete type is Clang's `argument type 'T' is incomplete`,
/// whatever the function takes.
///
/// \param s The state.
/// \param arg The argument (must not be NULL).
/// \param passing What the function takes.
/// \return its conversion, or NULL after an error.
static Expr *promoteArgument(Sema *s, Expr *arg, VariadicPassing passing) {
  Expr *e =
      passing == PASS_PROMOTED ? Sema_usualUnaryConversion(s, arg) : Sema_defaultConversion(s, arg);
  if (!e)
    return NULL;
  if (QualType_kind(e->type) == TY_VOID || !QualType_isComplete(e->type)) {
    Sema_errorIncomplete(s, e->range.start, e->type, "argument type %T is incomplete", e->type);
    return NULL;
  }
  if (passing == PASS_PROMOTED && QualType_kind(e->type) == TY_FLOAT)
    e = Sema_implicitCast(s, e, Sema_builtinType(s, TY_DOUBLE), CAST_FLOATING);
  return e;
}

/// \param fn The function a call names, or NULL.
/// \return whether Clang's notes name its declaration: it is not a builtin, nor a library
///   function Clang knows.
static bool notesCallee(const Decl *fn) {
  return fn && !fn->implicit && !Sema_isTableBuiltin(fn) && Sema_findBuiltin(Decl_name(fn)) < 0;
}

/// Check the number of the arguments of a call to a function with a prototype, as Clang's
/// ConvertArgumentsForCall() does: too few, `too few arguments to function call, expected 2, have
/// 1` at the `)` (`expected at least 1` for a variadic function, `single argument 'x' was not
/// specified` for one named parameter); too many, `too many arguments to function call, expected
/// 0, have 1` at the first one too many (`expected single argument 'x', have 2 arguments`); with
/// the note `'f' declared here` at the function the call names, unless it is a builtin.
///
/// \param s The state.
/// \param fnType The function type.
/// \param fn The function the call names, or NULL.
/// \param block Whether the call is to a block pointer (`... to block call ...`).
/// \param args The arguments.
/// \param count Their number.
/// \param rparenLoc The `)`.
/// \return false after the error.
static bool checkArgumentCount(
    Sema *s,
    QualType fnType,
    const Decl *fn,
    bool block,
    Expr *const *args,
    unsigned count,
    SMLoc rparenLoc) {
  const char *what = block ? "block" : "function";
  size_t params = FunctionType_paramCount(fnType);
  bool variadic = FunctionType_isVariadic(fnType);
  const Decl *p0 = fn && fn->kind == DECL_FUNCTION && fn->u.function.paramCount
      ? fn->u.function.params[0]
      : NULL;
  const char *p0Name = p0 && p0->ident ? Decl_name(p0) : NULL;
  if (count < params) {
    if (params == 1 && p0Name) {
      SourceMgr_reportError(
          s->sm,
          rparenLoc,
          variadic ? "too few arguments to %s call, at least argument '%s' must be specified"
                   : "too few arguments to %s call, single argument '%s' was not specified",
          what,
          p0Name);
    } else {
      SourceMgr_reportError(
          s->sm,
          rparenLoc,
          "too few arguments to %s call, expected %s%zu, have %u",
          what,
          variadic ? "at least " : "",
          params,
          count);
    }
  } else if (count > params && !variadic) {
    if (params == 1 && p0Name) {
      SourceMgr_reportError(
          s->sm,
          args[params]->range.start,
          "too many arguments to %s call, expected single argument '%s', have %u arguments",
          what,
          p0Name,
          count);
    } else {
      SourceMgr_reportError(
          s->sm,
          args[params]->range.start,
          "too many arguments to %s call, expected %zu, have %u",
          what,
          params,
          count);
    }
  } else {
    return true;
  }
  if (notesCallee(fn))
    SourceMgr_reportNote(s->sm, fn->nameRange.start, "'%s' declared here", Decl_name(fn));
  return false;
}

/// Convert the arguments of a call to a function with a prototype: each one with a parameter by
/// the assignment conversion (its parameter's type complete, else Clang's `argument type 'T' is
/// incomplete`; none if an error leaves something of it unknown), with the note at the parameter
/// of the function the call names; the others by the default argument promotions, or as the builtin
/// function takes them (see Sema_variadicPassing()).
///
/// \param s The state.
/// \param fnType The function type.
/// \param fn The function the call names, or NULL.
/// \param args The arguments, converted in place.
/// \param count Their number.
/// \param calleeLoc The start of the called expression.
/// \return false after an error.
static bool convertArguments(
    Sema *s,
    QualType fnType,
    const Decl *fn,
    Expr **args,
    unsigned count,
    SMLoc calleeLoc) {
  size_t params = FunctionType_paramCount(fnType);
  VariadicPassing passing = Sema_variadicPassing(fn);
  bool ok = true;
  for (unsigned i = 0; i < count; ++i) {
    if (i >= params) {
      Expr *promoted = promoteArgument(s, args[i], passing);
      Sema_checkArrayAccess(s, promoted);
      if (!promoted || passing != PASS_AS_WRITTEN)
        args[i] = promoted;
      ok = ok && promoted;
      continue;
    }
    QualType pt = QualType_unqualified(FunctionType_paramAsWritten(fnType, i));
    if (QualType_kind(pt) != TY_VOID && !QualType_isComplete(pt)) {
      Sema_errorIncomplete(s, args[i]->range.start, pt, "argument type %T is incomplete", pt);
      return false;
    }
    // Clang does not convert an argument to a type that depends on an error.
    if (QualType_hasError(pt)) {
      Sema_checkArrayAccess(s, args[i]);
      continue;
    }
    AssignSite site = {ASSIGN_PASSING, args[i]->range.start, NULL, NULL};
    const Decl *p = fn && i < fn->u.function.paramCount ? fn->u.function.params[i] : NULL;
    if (p) {
      site.paramLoc = p->nameRange.start;
      site.paramName = p->ident ? Decl_name(p) : NULL;
    } else if (notesCallee(fn) && fn->u.function.hasPrototype) {
      // A function declared by a typedef of its type: its parameters are at its name. Those of a
      // prototype that `()` has from an earlier declaration are nowhere, as for Clang.
      site.paramLoc = fn->nameRange.start;
    }
    // As in Clang the diagnostics have the qualifiers of the parameter where they know only the
    // type of the function.
    if (!fn)
      pt = FunctionType_paramAsWritten(fnType, i);
    args[i] = Sema_checkAssignment(s, TypeTable_passedParam(s->types, pt), args[i], &site);
    if (!args[i])
      return false;
    Sema_checkArrayAccess(s, args[i]);
    // Clang does not find the brackets in the declaration list of a definition.
    if (p && fn->u.function.hasPrototype)
      Sema_checkStaticArrayArgument(s, p, args[i], calleeLoc);
  }
  return ok;
}

/// \param callee The called expression, before its conversions.
/// \return what a call names (Clang's NDecl in BuildCallExpr()), for its diagnostics: the function,
///   the object or the parameter of a reference, through parentheses, `__extension__`, `_Generic`
///   and `__builtin_choose_expr`, and a `&` before it; NULL otherwise.
static const Decl *calleeDecl(const Expr *callee) {
  bool addressOf = false;
  for (;;) {
    if (callee->kind == EXPR_PAREN)
      callee = callee->u.paren.sub;
    else if (callee->kind == EXPR_UNARY && callee->u.unary.op == EXPR_OP_EXTENSION)
      callee = callee->u.unary.operand;
    else if (callee->kind == EXPR_GENERIC)
      callee = callee->u.generic.assocs[callee->u.generic.selected].expr;
    else if (callee->kind == EXPR_CHOOSE)
      callee = callee->u.choose.chooseLhs ? callee->u.choose.lhs : callee->u.choose.rhs;
    else if (!addressOf && callee->kind == EXPR_UNARY && callee->u.unary.op == EXPR_OP_ADDR) {
      // Then parentheses alone.
      addressOf = true;
      callee = callee->u.unary.operand;
      while (callee->kind == EXPR_PAREN)
        callee = callee->u.paren.sub;
      break;
    } else
      break;
  }
  return callee->kind == EXPR_DECL_REF ? callee->u.declRef.decl : NULL;
}

/// \param fn A function a call names.
/// \return its valid definition, if its body was parsed: a function that is being defined has none
///   yet; NULL if there is none.
static const Decl *parsedDefinition(const Decl *fn) {
  const Decl *def = Decl_defs(fn)->lastValid;
  return def && def->u.function.bodyParsed ? def : NULL;
}

/// Convert the arguments of a call to a function whose type has no prototype. If the function has a
/// definition, with `()` or an identifier list, another number of arguments than that of its
/// parameters is the warning `too few arguments in call to 'f'` or `too many ...` at the `)`. If
/// the call sees the parameters of an identifier list (see Decl_isUnprototyped()), each argument
/// with a parameter is converted to the parameter's promoted type, as to that of a prototype, with
/// the errors of that: they are Clang's, though C11 has no constraint on such an argument. The
/// behaviour of the call is undefined if the promoted types are not compatible (6.5.2.2p6), and GCC
/// accepts it. After a declaration with `()` that follows the definition the same holds, while
/// Clang, for which that declaration has a prototype, then has errors about the number too. Without
/// such parameters arguments are `passing arguments to 'f' without a prototype is deprecated in all
/// versions of C and is not supported in C23` at the `(`. The other arguments get the default
/// argument promotions, or what the builtin function takes (see Sema_variadicPassing()).
///
/// \param s The state.
/// \param fn The function the call names (see calleeDecl()), or NULL.
/// \param chosen Whether the function was chosen from an overload set: then a note after the
///   diagnostic of an argument says where the parameter is.
/// \param lparenLoc The `(`.
/// \param args The arguments, converted in place.
/// \param count Their number.
/// \param rparenLoc The `)`.
/// \return false after an error.
static bool convertUnprototyped(
    Sema *s,
    const Decl *fn,
    bool chosen,
    SMLoc lparenLoc,
    Expr **args,
    unsigned count,
    SMLoc rparenLoc) {
  const Decl *def = fn ? parsedDefinition(fn) : NULL;
  if (def && count != def->u.function.paramCount &&
      !(count > def->u.function.paramCount && FunctionType_isVariadic(def->type))) {
    Sema_warning(
        s,
        rparenLoc,
        WARN_CALL_ARGUMENT_COUNT,
        "too %s arguments in call to '%s'",
        count > def->u.function.paramCount ? "many" : "few",
        Decl_name(fn));
  }
  bool listed = fn && Decl_isUnprototyped(fn);
  // Not for a function sema declared (undeclared, a builtin), nor one declared in a system
  // header, where the warning is off.
  bool quiet = fn &&
      (fn->implicit || Sema_isTableBuiltin(fn) ||
       SourceMgr_isInSystemHeader(s->sm, fn->nameRange.start));
  if (count > 0 && !quiet && !listed) {
    if (fn) {
      Sema_warning(
          s,
          lparenLoc,
          WARN_DEPRECATED_NON_PROTOTYPE,
          "passing arguments to '%s' without a prototype is deprecated in all versions of C and "
          "is not supported in C23",
          Decl_name(fn));
    } else {
      Sema_warning(
          s,
          lparenLoc,
          WARN_DEPRECATED_NON_PROTOTYPE,
          "passing arguments to a function without a prototype is deprecated in all versions of "
          "C and is not supported in C23");
    }
  }
  size_t params = listed ? FunctionType_paramCount(fn->type) : 0;
  VariadicPassing passing = Sema_variadicPassing(fn);
  for (unsigned i = 0; i < count; ++i) {
    QualType type = {NULL, 0};
    if (i < params)
      type = FunctionType_paramAsWritten(fn->type, i);
    if (i >= params) {
      args[i] = promoteArgument(s, args[i], passing);
    } else {
      AssignSite site = {ASSIGN_PASSING, args[i]->range.start, NULL, NULL};
      const Decl *p = chosen && i < fn->u.function.paramCount ? fn->u.function.params[i] : NULL;
      if (p) {
        site.paramLoc = p->nameRange.start;
        site.paramName = p->ident ? Decl_name(p) : NULL;
      }
      args[i] = Sema_checkAssignment(s, TypeTable_passedParam(s->types, type), args[i], &site);
    }
    if (!args[i])
      return false;
  }
  return true;
}

/// Check that a call's return type is complete, or `void` (Clang's CheckCallReturnType()):
/// otherwise `calling 'f' with incomplete return type 'T'` at the callee with the note `'f'
/// declared here`, or `calling function with incomplete return type 'T'` when the call names no
/// function, then the note of the incomplete type; whether the result is used or not, evaluated
/// or not.
///
/// \param s The state.
/// \param ret The type of the value of the call.
/// \param loc The start of the callee.
/// \param fn The function the call names (see calleeDecl()), or NULL.
/// \return false after the error.
static bool checkReturnType(Sema *s, QualType ret, SMLoc loc, const Decl *fn) {
  if (QualType_kind(ret) == TY_VOID || QualType_isComplete(ret))
    return true;
  if (Sema_isIncompleteReported(s, ret))
    return false;
  if (fn) {
    Sema_error(s, loc, "calling '%s' with incomplete return type %T", Decl_name(fn), ret);
    SourceMgr_reportNote(s->sm, fn->nameRange.start, "'%s' declared here", Decl_name(fn));
  } else {
    Sema_error(s, loc, "calling function with incomplete return type %T", ret);
  }
  Sema_noteIncompleteType(s, ret);
  return false;
}

/// Count a call in the function being parsed, if it may be evaluated.
///
/// \param s The state.
static void countCall(Sema *s) {
  if (s->function && Sema_isUse(s))
    ++s->function->callCount;
}

/// Sema_actOnCall() for a callee and arguments that are there.
///
/// \param s The state.
/// \param callee The called expression.
/// \param lparenLoc The `(`.
/// \param written The arguments.
/// \param args The same, in the arena of the node, converted in place; the node has them.
/// \param count Their number.
/// \param rparen The `)`.
/// \param type Set to the type the call has all the same after an error, if it is known (see
///   Sema_resolveOverload()).
/// \return the node, or NULL after an error.
static Expr *checkedCall(
    Sema *s,
    Expr *callee,
    SMLoc lparenLoc,
    Expr *const *written,
    Expr **args,
    unsigned count,
    SMRange rparen,
    QualType *type) {
  // The first check of any call: a builtin's name is no argument.
  bool hasBuiltinName = false;
  for (unsigned i = 0; i < count; ++i)
    hasBuiltinName |= !Sema_checkNotBuiltinName(s, args[i]);
  if (hasBuiltinName)
    return NULL;
  if (Expr_isUnchecked(callee) || Sema_hasUnchecked(args, count)) {
    countCall(s);
    return Sema_uncheckedCall(s, callee, args, count, rparen);
  }
  SMLoc calleeLoc = callee->range.start;
  const Expr *named = Expr_ignoreParens(callee);
  if (named->kind == EXPR_OVERLOAD_REF && !named->u.declRef.decl) {
    // The empty set of a keyword's typo correction.
    Sema_reportUnresolvedOverload(s, named, callee->range.start);
    return NULL;
  }
  bool chosenFromSet = named->kind == EXPR_OVERLOAD_REF;
  if (chosenFromSet) {
    // Each argument converted, as overload resolution sees it.
    Expr **converted = xmalloc((count ? count : 1) * sizeof(Expr *));
    Decl *chosen = NULL;
    unsigned i = 0;
    for (; i < count; ++i) {
      converted[i] = Sema_defaultConversion(s, args[i]);
      if (!converted[i])
        break;
    }
    if (i == count)
      chosen = Sema_resolveOverload(s, named, converted, count, type);
    free(converted);
    if (!chosen)
      return NULL;
    Sema_checkAvailability(s, chosen, named->range.start);
    callee = Sema_referToChosen(s, callee, chosen);
  }
  const Decl *called = calleeDecl(callee);
  const Decl *noted = called && called->kind == DECL_FUNCTION ? called : NULL;
  named = Expr_ignoreParensAndSelections(callee);
  const Decl *fn = named->kind == EXPR_DECL_REF && named->u.declRef.decl->kind == DECL_FUNCTION
      ? named->u.declRef.decl
      : NULL;
  BuiltinId builtin = fn ? Sema_builtinId(fn) : BUILTIN_NONE;
  if (fn && Sema_builtinMustBeCalled(fn)) {
    callee =
        Sema_implicitCast(s, callee, Sema_pointerTo(s, callee->type), CAST_BUILTIN_FN_TO_FN_PTR);
  } else if (QualType_kind(callee->type) != TY_ARRAY) {
    // An array does not decay: it is reported with its own type.
    callee = Sema_defaultConversion(s, callee);
    if (!callee)
      return NULL;
  }
  QualType ct = callee->type;
  bool block = QualType_kind(ct) == TY_BLOCK_POINTER;
  if (!block &&
      (QualType_kind(ct) != TY_POINTER || QualType_kind(PointerType_pointee(ct)) != TY_FUNCTION)) {
    Sema_error(s, lparenLoc, "called object type %T is not a function or function pointer", ct);
    return NULL;
  }
  QualType fnType = block ? BlockPointerType_pointee(ct) : Sema_pointee(s, ct);
  // The value of the call has no atomic type (C17 6.7.6.3p5): that of a function that returns one
  // has the type it holds.
  QualType ret = QualType_valueType(FunctionType_returnAsWritten(fnType));
  if (Sema_isCustomBuiltin(builtin)) {
    if (!Sema_checkCustomBuiltinCall(s, builtin, callee, args, count, rparen.start))
      return NULL;
  } else if (fn && Sema_isTypecheckedBuiltin(fn)) {
    TypecheckedCall call = {
        named->range, callee->range.start, args, count, rparen.start, {0}, NULL};
    if (!Sema_checkTypecheckedBuiltinCall(s, fn, &call))
      return NULL;
    ret = call.result;
    if (call.callTo) {
      Expr *to = Sema_makeDeclRef(s, call.callTo, named->range);
      callee = Sema_implicitCast(s, to, Sema_pointerTo(s, to->type), CAST_BUILTIN_FN_TO_FN_PTR);
    }
  } else if (!checkReturnType(s, ret, calleeLoc, noted)) {
    return NULL;
  } else if (FunctionType_isPrototyped(fnType)) {
    if (!checkArgumentCount(s, fnType, noted, block, args, count, rparen.start) ||
        !convertArguments(s, fnType, noted, args, count, calleeLoc))
      return NULL;
  } else {
    if (!convertUnprototyped(s, noted, chosenFromSet, lparenLoc, args, count, rparen.start))
      return NULL;
  }
  if (called) {
    Sema_checkSentinel(s, called, calleeLoc, lparenLoc, written, count);
    Sema_checkNonNullArguments(s, called, args, count, rparen.start);
  }
  SMRange range = {callee->range.start, rparen.end};
  countCall(s);
  Expr *e = Expr_create(s->cur, EXPR_CALL, ret, range, callee->range.start);
  e->u.call.callee = callee;
  e->u.call.argCount = count;
  e->u.call.args = args;
  return Sema_finishExpr(e);
}

Expr *Sema_actOnCall(
    Sema *s,
    Expr *callee,
    SMLoc lparenLoc,
    Expr *const *args,
    unsigned count,
    SMRange rparen) {
  if (!callee)
    return NULL;
  Expr **converted = NULL;
  if (count) {
    converted = BumpAlloc_alloc(s->cur, count * sizeof(Expr *));
    memcpy(converted, args, count * sizeof(Expr *));
  }
  QualType type = {NULL, 0};
  Expr *e = checkedCall(s, callee, lparenLoc, args, converted, count, rparen, &type);
  return e ? e : Sema_recoveryCall(s, callee, args, count, rparen, type);
}
