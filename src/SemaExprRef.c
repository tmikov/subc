/// \file SemaExprRef.c
/// The expressions that designate objects and functions: identifiers (references to objects,
/// functions, parameters and overload sets; implicit declarations of called undeclared
/// functions), string literals, subscripts, calls, member access through anonymous members,
/// `&`, `*`, `++`, `--` and the assignments, with their value categories and Clang 18's
/// diagnostics.

#include "SemaExprInternal.h"
#include "SemaTag.h"

#include <assert.h>
#include <string.h>

// ---------------------------------------------------------------------------------------------
// Overload sets

/// \param d The declaration visible for a name, a function.
/// \param i The index of an entity of its overload set.
/// \return the latest declaration of the \p i-th entity, in the order of the name's chain, or
///   NULL past the last one. Quadratic in the size of the set, which is small.
static Decl *overloadCandidate(Decl *d, unsigned i) {
  unsigned n = 0;
  for (Decl *c = d; c && c->kind == DECL_FUNCTION; c = c->shadowed) {
    bool seen = false;
    for (Decl *e = d; e != c && !seen; e = e->shadowed)
      seen = e->first == c->first;
    if (seen)
      continue;
    if (n++ == i)
      return c;
  }
  return NULL;
}

void Sema_reportUnresolvedOverload(Sema *s, const Expr *e, SMLoc loc) {
  SourceMgr_reportError(
      s->sm,
      loc,
      "reference to overloaded function could not be resolved; did you mean to call it?");
  Decl *c;
  for (unsigned i = 0; (c = overloadCandidate(e->u.declRef.decl, i)) != NULL; ++i)
    SourceMgr_reportNote(s->sm, c->nameRange.start, "possible target for call");
}

const Expr *Sema_overloadPlaceholder(const Expr *e) {
  e = Expr_ignoreParens(e);
  if (e->kind == EXPR_UNARY && e->u.unary.op == EXPR_OP_ADDR)
    e = Expr_ignoreParens(e->u.unary.operand);
  return e->kind == EXPR_OVERLOAD_REF ? e : NULL;
}

bool Sema_checkUnevaluatedOperand(Sema *s, const Expr *e) {
  const Expr *ovl = Sema_overloadPlaceholder(e);
  if (ovl) {
    Sema_reportUnresolvedOverload(s, ovl, e->range.start);
    return false;
  }
  const Expr *ref = Expr_ignoreParens(e);
  if (ref->kind == EXPR_DECL_REF && Sema_builtinMustBeCalled(ref->u.declRef.decl)) {
    SourceMgr_reportError(s->sm, e->range.start, "builtin functions must be directly called");
    return false;
  }
  return true;
}

/// \param e An argument, converted.
/// \param param The type of a parameter.
/// \return whether the argument's type is the parameter's, qualifiers aside.
static bool exactMatch(const Expr *e, QualType param) {
  return QualType_isSame(QualType_unqualified(e->type), QualType_unqualified(param));
}

/// Choose the member of an overload set a call calls: the only one that takes that many
/// arguments, or the only one whose parameters all have the arguments' types. Otherwise Clang's
/// `call to 'f' is ambiguous` or `no matching function for call to 'f'`, at the callee.
///
/// \param s The state.
/// \param ref The reference to the set.
/// \param args The arguments, converted.
/// \param count Their number.
/// \return the declaration called, or NULL after the error.
static Decl *resolveOverload(Sema *s, const Expr *ref, Expr *const *args, unsigned count) {
  Decl *byArity = NULL, *exact = NULL;
  unsigned arity = 0, exacts = 0;
  Decl *c;
  for (unsigned i = 0; (c = overloadCandidate(ref->u.declRef.decl, i)) != NULL; ++i) {
    QualType t = c->type;
    size_t n = FunctionType_paramCount(t);
    if (FunctionType_isPrototyped(t) && !(n == count || (FunctionType_isVariadic(t) && count >= n)))
      continue;
    byArity = c;
    ++arity;
    bool same = true;
    for (size_t j = 0; j < n && j < count && same; ++j)
      same = args[j] && exactMatch(args[j], FunctionType_param(t, j));
    if (same) {
      exact = c;
      ++exacts;
    }
  }
  if (arity == 1)
    return byArity;
  if (exacts == 1)
    return exact;
  SourceMgr_reportError(
      s->sm,
      ref->range.start,
      arity ? "call to '%s' is ambiguous" : "no matching function for call to '%s'",
      Decl_name(ref->u.declRef.decl));
  return NULL;
}

// ---------------------------------------------------------------------------------------------
// Identifiers

/// Declare implicitly a function called without a declaration, as Clang does: `int ()`,
/// external, made visible at file scope (from inside a prototype scope it is not made
/// visible).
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
  if (Scope_currentKind(&s->scopes) == SCOPE_FILE) {
    Scope_declare(&s->scopes, d, NS_ORDINARY);
    Decl_defs(d)->latest = d;
  }
  return d;
}

/// \param d A function visible for its name.
/// \return whether its name is an overload set of more than one function.
static bool isOverloadSet(Decl *d) {
  return d->overloadSet && overloadCandidate(d, 1);
}

/// \param s The state.
/// \param d A declaration of an object, a function or a parameter.
/// \param range Where it is named.
/// \return the reference.
static Expr *makeDeclRef(Sema *s, Decl *d, SMRange range) {
  bool fn = d->kind == DECL_FUNCTION;
  ExprKind kind = fn && isOverloadSet(d) ? EXPR_OVERLOAD_REF : EXPR_DECL_REF;
  Expr *e = Expr_create(s->alloc, kind, d->type, range, range.start);
  e->category = fn ? VALUE_FUNCTION : VALUE_LVALUE;
  e->u.declRef.decl = d;
  return Sema_finishExpr(e);
}

Expr *Sema_actOnIdentifier(Sema *s, Ident *id, SMRange range, bool called) {
  Decl *d = Scope_lookup(id, NS_ORDINARY);
  const char *name = id->name->str.data;
  if (!d) {
    d = Sema_lookupBuiltin(s, id, range);
    if (d)
      return makeDeclRef(s, d, range);
    if (!called) {
      SourceMgr_reportError(s->sm, range.start, "use of undeclared identifier '%s'", name);
      return NULL;
    }
    if (strncmp(name, "__builtin_", 10) == 0) {
      SourceMgr_reportWarning(
          s->sm, range.start, WARN_UNKNOWN_BUILTIN, "use of unknown builtin '%s'", name);
    } else {
      SourceMgr_reportWarning(
          s->sm,
          range.start,
          WARN_IMPLICIT_FUNCTION_DECL,
          "call to undeclared function '%s'; ISO C99 and later do not support implicit "
          "function declarations",
          name);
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
    return makeDeclRef(s, declareImplicitFunction(s, id, range), range);
  }
  if (d->kind == DECL_ENUM_CONST) {
    Expr *e = Expr_create(s->alloc, EXPR_ENUM_CONST, d->type, range, range.start);
    e->u.enumConst.decl = d;
    e->u.enumConst.value = d->u.enumConst.value;
    return Sema_finishExpr(e);
  }
  assert(
      (d->kind == DECL_VAR || d->kind == DECL_FUNCTION || d->kind == DECL_PARAM) &&
      "an object, a function or a parameter");
  return makeDeclRef(s, d, range);
}

// ---------------------------------------------------------------------------------------------
// String literals

Expr *Sema_actOnStringLiteral(Sema *s, const CToken *tok) {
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
  Expr *e = Expr_create(s->alloc, EXPR_STRING_LITERAL, t, range, range.start);
  e->category = VALUE_LVALUE;
  size_t bytes = enc == LITERAL_ENCODING_ORDINARY || enc == LITERAL_ENCODING_UTF8
      ? length
      : length * sizeof(uint32_t);
  char *data = BumpAlloc_alloc(s->alloc, bytes ? bytes : 1);
  if (bytes)
    memcpy(data, tok->u.string.data, bytes);
  e->u.string.data = data;
  e->u.string.length = length;
  e->u.string.encoding = enc;
  return Sema_finishExpr(e);
}

Expr *Sema_actOnPredefined(Sema *s, PredefinedKind kind, SMRange range) {
  // Outside a function, Clang's strings.
  const char *text = kind == PREDEFINED_PRETTY_FUNCTION ? "top level" : "";
  size_t length = strlen(text);
  SourceMgr_reportWarning(
      s->sm,
      range.start,
      WARN_PREDEFINED_IDENTIFIER_OUTSIDE_FUNCTION,
      "predefined identifier is only valid inside function");
  QualType elem = QualType_withQuals(Sema_builtinType(s, TY_CHAR), QUAL_CONST);
  QualType t = TypeTable_array(s->types, elem, ARRAY_BOUND_CONSTANT, length + 1, NULL);
  Expr *str = Expr_create(s->alloc, EXPR_STRING_LITERAL, t, range, range.start);
  str->category = VALUE_LVALUE;
  char *data = BumpAlloc_alloc(s->alloc, length + 1);
  memcpy(data, text, length + 1);
  str->u.string.data = data;
  str->u.string.length = length;
  str->u.string.encoding = LITERAL_ENCODING_ORDINARY;
  Sema_finishExpr(str);
  Expr *e = Expr_create(s->alloc, EXPR_PREDEFINED, t, range, range.start);
  e->category = VALUE_LVALUE;
  e->u.predefined.kind = kind;
  e->u.predefined.string = str;
  return Sema_finishExpr(e);
}

// ---------------------------------------------------------------------------------------------
// Subscripts and calls

Expr *Sema_actOnSubscript(Sema *s, Expr *lhs, SMLoc lbracketLoc, Expr *rhs, SMRange rbracket) {
  lhs = Sema_defaultConversion(s, lhs);
  rhs = Sema_defaultConversion(s, rhs);
  if (!lhs || !rhs)
    return NULL;
  bool swapped = false;
  Expr *base = lhs, *index = rhs;
  if (QualType_kind(lhs->type) != TY_POINTER && QualType_kind(rhs->type) == TY_POINTER) {
    swapped = true;
    base = rhs;
    index = lhs;
  }
  if (QualType_kind(base->type) != TY_POINTER) {
    SourceMgr_reportError(
        s->sm, lbracketLoc, "subscripted value is not an array, pointer, or vector");
    return NULL;
  }
  if (!QualType_isIntegerType(index->type)) {
    SourceMgr_reportError(s->sm, lbracketLoc, "array subscript is not an integer");
    return NULL;
  }
  QualType elem = Sema_pointee(s, base->type);
  if (QualType_kind(elem) == TY_FUNCTION) {
    Sema_error(s, base->range.start, "subscript of pointer to function type %T", elem);
    return NULL;
  }
  if (QualType_kind(elem) != TY_VOID && !QualType_isComplete(elem)) {
    Sema_error(s, lbracketLoc, "subscript of pointer to incomplete type %T", elem);
    Sema_noteIncompleteType(s, elem);
    return NULL;
  }
  SMRange range = {lhs->range.start, rbracket.end};
  Expr *e = Expr_create(s->alloc, EXPR_SUBSCRIPT, elem, range, lhs->range.start);
  e->category = VALUE_LVALUE;
  e->u.subscript.lhs = lhs;
  e->u.subscript.rhs = rhs;
  e->u.subscript.swapped = swapped;
  e->u.subscript.rbracketLoc = rbracket.start;
  return Sema_finishExpr(e);
}

/// The default argument promotions (C11 6.5.2.2p6) of an argument without a parameter: its
/// default conversions, the integer promotions, `float` to `double`.
///
/// \param s The state.
/// \param e The argument (must not be NULL).
/// \return its conversion, or NULL after an error.
static Expr *promoteArgument(Sema *s, Expr *e) {
  e = Sema_usualUnaryConversion(s, e);
  if (e && QualType_kind(e->type) == TY_FLOAT)
    e = Sema_implicitCast(s, e, Sema_builtinType(s, TY_DOUBLE), CAST_FLOATING);
  return e;
}

Expr *Sema_actOnCall(
    Sema *s,
    Expr *callee,
    SMLoc lparenLoc,
    Expr **args,
    unsigned count,
    SMRange rparen) {
  if (!callee)
    return NULL;
  for (unsigned i = 0; i < count; ++i) {
    if (!args[i])
      return NULL;
  }
  const Expr *named = Expr_ignoreParens(callee);
  if (named->kind == EXPR_OVERLOAD_REF) {
    Decl *chosen = resolveOverload(s, named, args, count);
    if (!chosen)
      return NULL;
    callee = makeDeclRef(s, chosen, named->range);
    callee->kind = EXPR_DECL_REF;
  }
  named = Expr_ignoreParens(callee);
  BuiltinId builtin =
      named->kind == EXPR_DECL_REF ? Sema_builtinId(named->u.declRef.decl) : BUILTIN_NONE;
  if (named->kind == EXPR_DECL_REF && Sema_builtinMustBeCalled(named->u.declRef.decl)) {
    callee =
        Sema_implicitCast(s, callee, Sema_pointerTo(s, callee->type), CAST_BUILTIN_FN_TO_FN_PTR);
  } else {
    callee = Sema_defaultConversion(s, callee);
    if (!callee)
      return NULL;
  }
  QualType ct = callee->type;
  if (QualType_kind(ct) != TY_POINTER || QualType_kind(PointerType_pointee(ct)) != TY_FUNCTION) {
    Sema_error(s, lparenLoc, "called object type %T is not a function or function pointer", ct);
    return NULL;
  }
  QualType fn = Sema_pointee(s, ct);
  QualType ret = QualType_unqualified(FunctionType_returnAsWritten(fn));
  if (Sema_isCustomBuiltin(builtin)) {
    if (!Sema_checkCustomBuiltinCall(s, builtin, callee, args, count, rparen.start))
      return NULL;
  } else if (named->kind == EXPR_DECL_REF && Sema_isTypecheckedBuiltin(named->u.declRef.decl)) {
    TypecheckedCall call = {named->range, args, count, rparen.start, {0}, NULL};
    if (!Sema_checkTypecheckedBuiltinCall(s, named->u.declRef.decl, &call))
      return NULL;
    ret = call.result;
    if (call.callTo) {
      Expr *to = makeDeclRef(s, call.callTo, named->range);
      callee = Sema_implicitCast(s, to, Sema_pointerTo(s, to->type), CAST_BUILTIN_FN_TO_FN_PTR);
    }
  } else {
    bool prototyped = FunctionType_isPrototyped(fn);
    size_t params = FunctionType_paramCount(fn);
    for (unsigned i = 0; i < count; ++i) {
      if (prototyped && i < params) {
        args[i] = Sema_defaultConversion(s, args[i]);
        if (args[i])
          args[i] = Sema_convertImplicitly(s, args[i], FunctionType_param(fn, i));
      } else {
        args[i] = promoteArgument(s, args[i]);
      }
      if (!args[i])
        return NULL;
    }
  }
  SMRange range = {callee->range.start, rparen.end};
  Expr *e = Expr_create(s->alloc, EXPR_CALL, ret, range, callee->range.start);
  e->u.call.callee = callee;
  e->u.call.argCount = count;
  if (count) {
    e->u.call.args = BumpAlloc_alloc(s->alloc, count * sizeof(Expr *));
    memcpy(e->u.call.args, args, count * sizeof(Expr *));
  }
  return Sema_finishExpr(e);
}

// ---------------------------------------------------------------------------------------------
// Member access

/// The most members a name may be found through: the member and the anonymous members around it,
/// each in braces of its own (the parser's bracket limit).
#define MEMBER_PATH_MAX 260

Expr *Sema_actOnMember(
    Sema *s,
    Expr *base,
    bool arrow,
    SMLoc opLoc,
    const Ident *name,
    SMRange nameRange) {
  if (!base)
    return NULL;
  QualType recordType;
  if (arrow) {
    base = Sema_defaultConversion(s, base);
    if (!base)
      return NULL;
    TypeKind k = QualType_kind(base->type);
    if (k == TY_STRUCT || k == TY_UNION) {
      Sema_error(
          s,
          opLoc,
          "member reference type %T is not a pointer; did you mean to use '.'?",
          base->type);
      return NULL;
    }
    if (k != TY_POINTER) {
      Sema_error(s, nameRange.start, "member reference type %T is not a pointer", base->type);
      return NULL;
    }
    recordType = Sema_pointee(s, base->type);
  } else {
    if (!Sema_checkUnevaluatedOperand(s, base))
      return NULL;
    recordType = base->type;
    if (QualType_kind(recordType) == TY_POINTER) {
      QualType pk = PointerType_pointee(recordType);
      if (QualType_kind(pk) == TY_STRUCT || QualType_kind(pk) == TY_UNION) {
        Sema_error(
            s,
            opLoc,
            "member reference type %T is a pointer; did you mean to use '->'?",
            recordType);
        return NULL;
      }
    }
  }
  TypeKind rk = QualType_kind(recordType);
  if (rk != TY_STRUCT && rk != TY_UNION) {
    Sema_error(s, opLoc, "member reference base type %T is not a structure or union", recordType);
    return NULL;
  }
  if (!QualType_isComplete(recordType)) {
    Sema_error(s, opLoc, "incomplete definition of type %T", QualType_unqualified(recordType));
    Sema_noteIncompleteType(s, recordType);
    return NULL;
  }
  size_t path[MEMBER_PATH_MAX];
  size_t depth = 0;
  uint64_t bitOffset = 0;
  if (!RecordType_findMember(recordType, name->name, path, MEMBER_PATH_MAX, &depth, &bitOffset)) {
    Sema_error(
        s,
        nameRange.start,
        "no member named '%s' in %T",
        name->name->str.data,
        QualType_unqualified(QualType_canonical(recordType)));
    return NULL;
  }
  unsigned quals = QualType_quals(recordType);
  bool lvalue = arrow || base->category == VALUE_LVALUE;
  QualType record = recordType;
  Expr *e = base;
  for (size_t i = 0; i < depth; ++i) {
    const RecordMember *m = RecordType_member(record, path[i]);
    QualType t = QualType_withQuals(m->type, quals);
    SMRange range = {base->range.start, nameRange.end};
    Expr *access = Expr_create(s->alloc, EXPR_MEMBER, t, range, nameRange.start);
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

// ---------------------------------------------------------------------------------------------
// &, *, ++ and --

Expr *Sema_actOnAddressOf(Sema *s, SMLoc opLoc, Expr *operand) {
  SMRange range = {opLoc, operand->range.end};
  if (Sema_overloadPlaceholder(operand)) {
    // Its target type may select a member of the set: it stays unresolved until then.
    Expr *e = Expr_create(s->alloc, EXPR_UNARY, operand->type, range, opLoc);
    e->u.unary.op = EXPR_OP_ADDR;
    e->u.unary.operand = operand;
    return Sema_finishExpr(e);
  }
  if (operand->category == VALUE_FUNCTION) {
    if (!Sema_checkUnevaluatedOperand(s, operand))
      return NULL;
  } else if (operand->category != VALUE_LVALUE) {
    Sema_error(s, opLoc, "cannot take the address of an rvalue of type %T", operand->type);
    return NULL;
  } else if (Expr_bitField(operand)) {
    SourceMgr_reportError(s->sm, opLoc, "address of bit-field requested");
    return NULL;
  } else {
    const Expr *ref = Expr_ignoreParens(operand);
    if (ref->kind == EXPR_DECL_REF && (ref->u.declRef.decl->storage & SC_REGISTER)) {
      SourceMgr_reportError(s->sm, opLoc, "address of register variable requested");
      return NULL;
    }
  }
  Expr *e = Expr_create(s->alloc, EXPR_UNARY, Sema_pointerTo(s, operand->type), range, opLoc);
  e->u.unary.op = EXPR_OP_ADDR;
  e->u.unary.operand = operand;
  return Sema_finishExpr(e);
}

Expr *Sema_actOnDeref(Sema *s, SMLoc opLoc, Expr *operand) {
  operand = Sema_usualUnaryConversion(s, operand);
  if (!operand)
    return NULL;
  if (QualType_kind(operand->type) != TY_POINTER) {
    Sema_error(s, opLoc, "indirection requires pointer operand (%T invalid)", operand->type);
    return NULL;
  }
  QualType t = Sema_pointee(s, operand->type);
  SMRange range = {opLoc, operand->range.end};
  Expr *e = Expr_create(s->alloc, EXPR_UNARY, t, range, opLoc);
  e->category = QualType_kind(t) == TY_FUNCTION ? VALUE_FUNCTION : VALUE_LVALUE;
  e->u.unary.op = EXPR_OP_DEREF;
  e->u.unary.operand = operand;
  return Sema_finishExpr(e);
}

/// Check that the operand of an assignment, `++` or `--` is an lvalue that is not an array:
/// Clang's `assignment to cast is illegal, lvalue casts are not supported` at the cast for a
/// cast, `array type 'T' is not assignable` and `non-object type 'T' is not assignable` at
/// \p opLoc for an array and a function, `expression is not assignable` at \p opLoc for any
/// other value.
///
/// \param s The state.
/// \param e The operand, not converted.
/// \param opLoc The operator.
/// \return false after the error.
static bool checkLvalue(Sema *s, const Expr *e, SMLoc opLoc) {
  if (e->category == VALUE_FUNCTION) {
    Sema_error(s, opLoc, "non-object type %T is not assignable", e->type);
    return false;
  }
  if (e->category == VALUE_LVALUE && QualType_kind(e->type) == TY_ARRAY) {
    Sema_error(s, opLoc, "array type %T is not assignable", e->type);
    return false;
  }
  if (e->category == VALUE_LVALUE)
    return true;
  const Expr *inner = Expr_ignoreParens(e);
  if (inner->kind == EXPR_CAST) {
    SourceMgr_reportError(
        s->sm, inner->loc, "assignment to cast is illegal, lvalue casts are not supported");
    return false;
  }
  SourceMgr_reportError(s->sm, opLoc, "expression is not assignable");
  return false;
}

Expr *Sema_actOnIncDec(Sema *s, ExprOp op, SMRange opRange, Expr *operand) {
  if (!operand)
    return NULL;
  SMLoc opLoc = opRange.start;
  bool postfix = op == EXPR_OP_POST_INC || op == EXPR_OP_POST_DEC;
  if (!Sema_checkUnevaluatedOperand(s, operand))
    return NULL;
  QualType t = operand->type;
  TypeKind k = QualType_kind(t);
  if (!(QualType_isArithmeticType(t) || k == TY_POINTER)) {
    bool inc = op == EXPR_OP_PRE_INC || op == EXPR_OP_POST_INC;
    Sema_error(s, opLoc, "cannot %s value of type %T", inc ? "increment" : "decrement", t);
    return NULL;
  }
  if (!checkLvalue(s, operand, opLoc))
    return NULL;
  SMRange range =
      postfix ? (SMRange){operand->range.start, opRange.end} : (SMRange){opLoc, operand->range.end};
  Expr *e = Expr_create(s->alloc, EXPR_UNARY, QualType_unqualified(t), range, opLoc);
  e->u.unary.op = op;
  e->u.unary.operand = operand;
  return Sema_finishExpr(e);
}

// ---------------------------------------------------------------------------------------------
// Assignments

Expr *Sema_actOnAssign(Sema *s, ExprOp op, SMLoc opLoc, Expr *lhs, Expr *rhs) {
  if (!lhs || !rhs)
    return NULL;
  if (!Sema_checkUnevaluatedOperand(s, lhs))
    return NULL;
  if (!checkLvalue(s, lhs, opLoc))
    return NULL;
  QualType type = QualType_unqualified(lhs->type);
  QualType computeType = {NULL, 0};
  if (op == EXPR_OP_ASSIGN) {
    rhs = Sema_defaultConversion(s, rhs);
    if (!rhs)
      return NULL;
    rhs = Sema_convertImplicitly(s, rhs, type);
  } else {
    // The value of the left operand, converted as the binary operator converts it, gives the
    // type of the operation; the node keeps the left operand itself.
    Expr *value = Sema_usualUnaryConversion(s, lhs);
    rhs = Sema_usualUnaryConversion(s, rhs);
    if (!value || !rhs)
      return NULL;
    computeType = Sema_checkCompoundOperands(s, ExprOp_compoundBinary(op), opLoc, &value, &rhs);
    if (!computeType.type)
      return NULL;
  }
  Expr *e = Expr_create(s->alloc, EXPR_ASSIGN, type, Sema_spanning(lhs, rhs), opLoc);
  e->u.assign.op = op;
  e->u.assign.lhs = lhs;
  e->u.assign.rhs = rhs;
  e->u.assign.computeType = computeType;
  return Sema_finishExpr(e);
}
