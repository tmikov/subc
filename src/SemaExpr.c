/// \file SemaExpr.c
/// The typed expression trees: the flags of nodes, literals and their types, the unary operators
/// with C's conversions as nodes of their own, with Clang 18's diagnostics. `sizeof` and `_Alignof`
/// are SemaExprTrait.c's, the binary operators SemaExprBinary.c's, the conditional operator
/// SemaExprCond.c's, references and postfix operators SemaExprRef.c's, calls SemaExprCall.c's,
/// assignments SemaExprAssign.c's, casts and conversions SemaConvert.c's, builtins
/// SemaBuiltin.c's; their evaluation is SemaConst.c's.

#include "SemaTag.h"

#include "HostTypes.h"
#include "SemaBuiltinInternal.h"
#include "SemaExprInternal.h"
#include "StringBuffer.h"

#include <assert.h>

/// \param s The state.
/// \param kind A kind from TY_VOID to TY_LDOUBLE.
/// \return that built-in type.
static QualType builtin(Sema *s, TypeKind kind) {
  return TypeTable_builtin(s->types, kind);
}

/// \param t An integer type of the target's table.
/// \return its kind.
static TypeKind targetIntKind(TargetIntType t) {
  switch (t) {
  case TARGET_INT_SCHAR:
    return TY_SCHAR;
  case TARGET_INT_UCHAR:
    return TY_UCHAR;
  case TARGET_INT_SHORT:
    return TY_SHORT;
  case TARGET_INT_USHORT:
    return TY_USHORT;
  case TARGET_INT_INT:
    return TY_INT;
  case TARGET_INT_UINT:
    return TY_UINT;
  case TARGET_INT_LONG:
    return TY_LONG;
  case TARGET_INT_ULONG:
    return TY_ULONG;
  case TARGET_INT_LLONG:
    return TY_LLONG;
  case TARGET_INT_ULLONG:
    return TY_ULLONG;
  }
  assert(false && "unknown integer type");
  return TY_INT;
}

// ---------------------------------------------------------------------------------------------
// Evaluation contexts

// ---------------------------------------------------------------------------------------------
// Flags of nodes

/// The marks that an operand without a known type leaves an expression of a written type.
#define CHECKED_ERROR_MARKS (EXPR_FLAG_VALUE_UNKNOWN | EXPR_FLAG_HAS_ERROR)

/// \param e A node whose children are complete.
/// \return whether its value is known to be 0 or 1 (see EXPR_FLAG_BOOLEAN).
static bool isBooleanValued(const Expr *e) {
  if (QualType_kind(e->type) == TY_BOOL)
    return true;
  if (!QualType_isIntegerType(e->type))
    return false;
  switch (e->kind) {
  case EXPR_PAREN:
    return Expr_hasFlag(e->u.paren.sub, EXPR_FLAG_BOOLEAN);
  case EXPR_IMPLICIT_CAST:
    return Expr_hasFlag(e->u.cast.operand, EXPR_FLAG_BOOLEAN);
  case EXPR_UNARY:
    return e->u.unary.op == EXPR_OP_LNOT ||
        (e->u.unary.op == EXPR_OP_PLUS && Expr_hasFlag(e->u.unary.operand, EXPR_FLAG_BOOLEAN));
  case EXPR_BINARY:
    switch (e->u.binary.op) {
    case EXPR_OP_LAND:
    case EXPR_OP_LOR:
      return true;
    case EXPR_OP_AND:
    case EXPR_OP_XOR:
    case EXPR_OP_OR:
      return Expr_hasFlag(e->u.binary.lhs, EXPR_FLAG_BOOLEAN) &&
          Expr_hasFlag(e->u.binary.rhs, EXPR_FLAG_BOOLEAN);
    case EXPR_OP_COMMA:
      return Expr_hasFlag(e->u.binary.rhs, EXPR_FLAG_BOOLEAN);
    default:
      return ExprOp_isComparison(e->u.binary.op);
    }
  case EXPR_ASSIGN:
    return e->u.assign.op == EXPR_OP_ASSIGN && Expr_hasFlag(e->u.assign.rhs, EXPR_FLAG_BOOLEAN);
  case EXPR_CONDITIONAL:
    // Clang does not look into GNU `a ?: b`.
    return !e->u.conditional.omitted && Expr_hasFlag(e->u.conditional.lhs, EXPR_FLAG_BOOLEAN) &&
        Expr_hasFlag(e->u.conditional.rhs, EXPR_FLAG_BOOLEAN);
  case EXPR_OPAQUE_VALUE:
    return Expr_hasFlag(e->u.opaque.source, EXPR_FLAG_BOOLEAN);
  case EXPR_GENERIC:
    return Expr_hasFlag(e->u.generic.assocs[e->u.generic.selected].expr, EXPR_FLAG_BOOLEAN);
  case EXPR_CHOOSE:
    return Expr_hasFlag(
        e->u.choose.chooseLhs ? e->u.choose.lhs : e->u.choose.rhs, EXPR_FLAG_BOOLEAN);
  default:
    return false;
  }
}

/// \param e A node whose children are complete.
/// \return whether an unused value of it draws no warning (see EXPR_FLAG_UNUSED_QUIET).
static bool isUnusedQuiet(const Expr *e) {
  // Clang says nothing of a recovery expression, also of one whose type is known.
  if (e->kind == EXPR_RECOVERY)
    return true;
  // A volatile object is read; a `volatile void` lvalue is not converted to a value, and Clang
  // says so (see Sema_warnUnusedLeft()).
  if (e->category == VALUE_LVALUE && (QualType_quals(e->type) & QUAL_VOLATILE) &&
      !Sema_isVoidObject(e->type))
    return true;
  switch (e->kind) {
  case EXPR_PAREN:
    return Expr_hasFlag(e->u.paren.sub, EXPR_FLAG_UNUSED_QUIET);
  case EXPR_IMPLICIT_CAST:
    return Expr_hasFlag(e->u.cast.operand, EXPR_FLAG_UNUSED_QUIET);
  case EXPR_CAST:
    // A cast to void says that the value is discarded; nothing is said of one that is not checked.
    return e->u.cast.castKind == CAST_TO_VOID ||
        Expr_hasFlag(e->u.cast.operand, EXPR_FLAG_VALUE_UNKNOWN);
  case EXPR_UNARY:
    switch (e->u.unary.op) {
    case EXPR_OP_PRE_INC:
    case EXPR_OP_PRE_DEC:
    case EXPR_OP_POST_INC:
    case EXPR_OP_POST_DEC:
      return true;
    case EXPR_OP_EXTENSION:
      return Expr_hasFlag(e->u.unary.operand, EXPR_FLAG_UNUSED_QUIET);
    default:
      return false;
    }
  case EXPR_ASSIGN:
  case EXPR_CALL:
  case EXPR_VA_ARG:
    return true;
  case EXPR_BINARY:
    if (e->u.binary.op == EXPR_OP_COMMA) {
      // `(e, 0)` hides the value of e.
      const Expr *r = Expr_ignoreParens(e->u.binary.rhs);
      uint64_t value = 0;
      if (Sema_literalValue(r, &value) && value == 0)
        return true;
      return Expr_hasFlag(e->u.binary.rhs, EXPR_FLAG_UNUSED_QUIET);
    }
    if (e->u.binary.op == EXPR_OP_LAND || e->u.binary.op == EXPR_OP_LOR)
      return Expr_hasFlag(e->u.binary.lhs, EXPR_FLAG_UNUSED_QUIET) ||
          Expr_hasFlag(e->u.binary.rhs, EXPR_FLAG_UNUSED_QUIET);
    return false;
  case EXPR_CONDITIONAL:
    return Expr_hasFlag(e->u.conditional.lhs, EXPR_FLAG_UNUSED_QUIET) ||
        Expr_hasFlag(e->u.conditional.rhs, EXPR_FLAG_UNUSED_QUIET);
  case EXPR_GENERIC:
    return Expr_hasFlag(e->u.generic.assocs[e->u.generic.selected].expr, EXPR_FLAG_UNUSED_QUIET);
  case EXPR_CHOOSE:
    return Expr_hasFlag(
        e->u.choose.chooseLhs ? e->u.choose.lhs : e->u.choose.rhs, EXPR_FLAG_UNUSED_QUIET);
  default:
    return false;
  }
}

/// \param lvalue The operand of an lvalue-to-rvalue conversion.
/// \return whether its read is never a constant: it is volatile, or the object it designates,
///   reached through members, subscripts and `*` of `&` or of an array, is a parameter or a
///   variable that is not of a constant type or is volatile. A read through a pointer of another
///   origin is left to the evaluation.
static bool isNeverReadable(const Expr *lvalue) {
  if (QualType_hasElementQual(lvalue->type, QUAL_VOLATILE))
    return true;
  const Expr *e = lvalue;
  for (;;) {
    const Expr *ptr = NULL;
    switch (e->kind) {
    case EXPR_PAREN:
      e = e->u.paren.sub;
      continue;
    case EXPR_GENERIC:
      e = e->u.generic.assocs[e->u.generic.selected].expr;
      continue;
    case EXPR_CHOOSE:
      e = e->u.choose.chooseLhs ? e->u.choose.lhs : e->u.choose.rhs;
      continue;
    case EXPR_MEMBER:
      if (!e->u.member.arrow) {
        e = e->u.member.base;
        continue;
      }
      ptr = e->u.member.base;
      break;
    case EXPR_SUBSCRIPT:
      ptr = e->u.subscript.swapped ? e->u.subscript.rhs : e->u.subscript.lhs;
      break;
    case EXPR_UNARY:
      if (e->u.unary.op != EXPR_OP_DEREF)
        return false;
      ptr = e->u.unary.operand;
      break;
    case EXPR_DECL_REF: {
      const Decl *d = e->u.declRef.decl;
      if (d->kind == DECL_PARAM)
        return true;
      return d->kind == DECL_VAR &&
          (!QualType_hasElementQual(e->type, QUAL_CONST) ||
           QualType_hasElementQual(e->type, QUAL_VOLATILE));
    }
    default:
      return false;
    }
    ptr = Expr_ignoreParens(ptr);
    if (ptr->kind == EXPR_IMPLICIT_CAST && ptr->u.cast.castKind == CAST_ARRAY_TO_POINTER_DECAY)
      e = ptr->u.cast.operand;
    else if (ptr->kind == EXPR_UNARY && ptr->u.unary.op == EXPR_OP_ADDR)
      e = ptr->u.unary.operand;
    else
      return false;
  }
}

/// \param e A node whose children are complete.
/// \return whether it is never a constant (see EXPR_FLAG_NEVER_CONSTANT).
static bool isNeverConstant(const Expr *e) {
  const unsigned never = EXPR_FLAG_NEVER_CONSTANT;
  switch (e->kind) {
  case EXPR_PAREN:
    return Expr_hasFlag(e->u.paren.sub, never);
  case EXPR_CAST:
  case EXPR_IMPLICIT_CAST:
    if (Expr_hasFlag(e->u.cast.operand, never))
      return true;
    return e->u.cast.castKind == CAST_LVALUE_TO_RVALUE && isNeverReadable(e->u.cast.operand);
  case EXPR_UNARY:
    switch (e->u.unary.op) {
    case EXPR_OP_PRE_INC:
    case EXPR_OP_PRE_DEC:
    case EXPR_OP_POST_INC:
    case EXPR_OP_POST_DEC:
      return true;
    default:
      return Expr_hasFlag(e->u.unary.operand, never);
    }
  case EXPR_BINARY:
    if (e->u.binary.op == EXPR_OP_LAND || e->u.binary.op == EXPR_OP_LOR)
      return Expr_hasFlag(e->u.binary.lhs, never);
    return Expr_hasFlag(e->u.binary.lhs, never) || Expr_hasFlag(e->u.binary.rhs, never);
  case EXPR_CONDITIONAL:
    return Expr_hasFlag(e->u.conditional.cond, never);
  case EXPR_OPAQUE_VALUE:
    return Expr_hasFlag(e->u.opaque.source, never);
  case EXPR_SUBSCRIPT:
    return Expr_hasFlag(e->u.subscript.lhs, never) || Expr_hasFlag(e->u.subscript.rhs, never);
  case EXPR_MEMBER:
    return Expr_hasFlag(e->u.member.base, never);
  case EXPR_OVERLOAD_REF:
  case EXPR_ASSIGN:
  case EXPR_VA_ARG:
  case EXPR_TRANSPARENT_UNION:
    return true;
  case EXPR_CALL:
    return !Expr_builtinCallee(e);
  case EXPR_GENERIC:
    return Expr_hasFlag(e->u.generic.assocs[e->u.generic.selected].expr, never);
  case EXPR_CHOOSE:
    return Expr_hasFlag(e->u.choose.chooseLhs ? e->u.choose.lhs : e->u.choose.rhs, never);
  case EXPR_OFFSETOF:
    for (unsigned i = 0; i < e->u.offsetOf.count; ++i) {
      if (e->u.offsetOf.comps[i].kind == OFFSETOF_ARRAY &&
          Expr_hasFlag(e->u.offsetOf.comps[i].index, never))
        return true;
    }
    return false;
  default:
    return false;
  }
}

/// \param cast A cast.
/// \return whether its operand is a floating literal, through parentheses, implicit conversions
///   and `__extension__` (C11 6.6p6's exception, which the evaluation decides).
static bool castsFloatLiteral(const Expr *cast) {
  const Expr *e = cast->u.cast.operand;
  for (;;) {
    if (e->kind == EXPR_PAREN)
      e = e->u.paren.sub;
    else if (e->kind == EXPR_IMPLICIT_CAST)
      e = e->u.cast.operand;
    else if (e->kind == EXPR_UNARY && e->u.unary.op == EXPR_OP_EXTENSION)
      e = e->u.unary.operand;
    else
      return e->kind == EXPR_FLOAT_LITERAL;
  }
}

/// \param e A node whose children are complete.
/// \return whether it is known not to be an integer constant expression (see
///   EXPR_FLAG_NOT_ICE).
static bool isNotIce(const Expr *e) {
  const unsigned flag = EXPR_FLAG_NOT_ICE;
  bool result = false;
  switch (e->kind) {
  case EXPR_PAREN:
    result = Expr_hasFlag(e->u.paren.sub, flag);
    break;
  case EXPR_GENERIC:
    result = Expr_hasFlag(e->u.generic.assocs[e->u.generic.selected].expr, flag);
    break;
  case EXPR_CHOOSE:
    result = Expr_hasFlag(e->u.choose.chooseLhs ? e->u.choose.lhs : e->u.choose.rhs, flag);
    break;
  case EXPR_UNARY:
    switch (e->u.unary.op) {
    case EXPR_OP_ADDR:
    case EXPR_OP_DEREF:
    case EXPR_OP_PRE_INC:
    case EXPR_OP_PRE_DEC:
    case EXPR_OP_POST_INC:
    case EXPR_OP_POST_DEC:
      return true;
    default:
      result = Expr_hasFlag(e->u.unary.operand, flag);
      break;
    }
    break;
  case EXPR_BINARY:
    result = Expr_hasFlag(e->u.binary.lhs, flag) || Expr_hasFlag(e->u.binary.rhs, flag);
    break;
  case EXPR_CONDITIONAL:
    // The operands of a choice by `__builtin_constant_p` need not be one.
    result = !Sema_isConstantPChoice(e) &&
        (Expr_hasFlag(e->u.conditional.cond, flag) || Expr_hasFlag(e->u.conditional.lhs, flag) ||
         Expr_hasFlag(e->u.conditional.rhs, flag));
    break;
  case EXPR_OPAQUE_VALUE:
    result = Expr_hasFlag(e->u.opaque.source, flag);
    break;
  case EXPR_CAST:
  case EXPR_IMPLICIT_CAST:
    if (e->kind == EXPR_CAST && QualType_isIntegerType(e->type) && castsFloatLiteral(e))
      return false;
    switch (e->u.cast.castKind) {
    case CAST_NOOP:
    case CAST_INTEGRAL:
    case CAST_INTEGRAL_TO_BOOLEAN:
      result = Expr_hasFlag(e->u.cast.operand, flag);
      break;
    default:
      return true;
    }
    break;
  case EXPR_CALL:
    return !Expr_builtinCallee(e);
  case EXPR_OFFSETOF:
    // As in Clang, it is one whenever the evaluator has its value, whatever its indexes are.
    break;
  case EXPR_DECL_REF:
  case EXPR_OVERLOAD_REF:
  case EXPR_STRING_LITERAL:
  case EXPR_SUBSCRIPT:
  case EXPR_MEMBER:
  case EXPR_ASSIGN:
  case EXPR_VA_ARG:
  case EXPR_PREDEFINED:
  case EXPR_TRANSPARENT_UNION:
  case EXPR_COMPOUND_LITERAL:
    return true;
  default:
    break;
  }
  return result || !QualType_isIntegerType(e->type);
}

/// \param d An object, a function or a parameter.
/// \return the marks of a reference to it whose type has no error: an object whose initializer
///   has one contains it.
static unsigned declMarks(const Decl *d) {
  if (d->kind != DECL_VAR)
    return 0;
  const Decl *def = Decl_defs(d)->lastValid;
  return def && def->initHasError ? EXPR_FLAG_HAS_ERROR : 0;
}

/// \param e The operand of `_Alignof`, looked at with Expr_ignoreParensAndSelections().
/// \return the marks the alignment written on what it names gives the operator, if it names a
///   declaration or a member.
static unsigned alignMarks(const Expr *e) {
  const Decl *d = NULL;
  if (e->kind == EXPR_DECL_REF)
    d = e->u.declRef.decl;
  else if (e->kind == EXPR_MEMBER)
    d = RecordType_member(e->u.member.record, e->u.member.memberIndex)->decl;
  if (!d || !d->alignHasError)
    return 0;
  return d->alignUnknown ? CHECKED_ERROR_MARKS : EXPR_FLAG_HAS_ERROR;
}

/// The three marks of an expression with an error, as Clang's computeDependence() functions
/// have them: an operator takes the marks of its operands, but that
/// - a construct whose type is written (a cast, `__builtin_va_arg`, `__builtin_offsetof`, a
///   compound literal) is checked by that type, and so is an implicit conversion, made only of an
///   operand that shows a type;
/// - `sizeof` and `_Alignof` have a value unless the type of their operand is not known;
/// - `_Generic` and `__builtin_choose_expr` have the type and the value of the expression they
///   select, unless what selects it is not known.
///
/// \param e A node whose children are complete.
/// \return its EXPR_FLAG_UNCHECKED, EXPR_FLAG_VALUE_UNKNOWN and EXPR_FLAG_HAS_ERROR.
static unsigned errorMarks(const Expr *e) {
  // Whatever made it, an expression of a type with an error in it depends on the error.
  // An unresolved reference shows the type of one of its set.
  if (QualType_hasError(e->type) && !Sema_overloadPlaceholder(e))
    return EXPR_ERROR_MARKS;
  switch (e->kind) {
  case EXPR_INT_LITERAL:
  case EXPR_FLOAT_LITERAL:
  case EXPR_CHAR_LITERAL:
  case EXPR_OVERLOAD_REF:
  case EXPR_STRING_LITERAL:
  case EXPR_PREDEFINED:
    return 0;
  case EXPR_ENUM_CONST:
    // Without a type, a constant with an error in the enumeration being defined.
    return QualType_kind(e->type) == TY_UNKNOWN ? EXPR_ERROR_MARKS : 0;
  case EXPR_DECL_REF:
    return declMarks(e->u.declRef.decl);
  case EXPR_TYPES_COMPATIBLE:
    return QualType_hasError(e->u.typesCompatible.a) || QualType_hasError(e->u.typesCompatible.b)
        ? CHECKED_ERROR_MARKS
        : 0;
  case EXPR_PAREN:
    return e->u.paren.sub->flags & EXPR_ERROR_MARKS;
  case EXPR_UNARY:
    return e->u.unary.operand->flags & EXPR_ERROR_MARKS;
  case EXPR_BINARY:
    return (e->u.binary.lhs->flags | e->u.binary.rhs->flags) & EXPR_ERROR_MARKS;
  case EXPR_ASSIGN:
    return (e->u.assign.lhs->flags | e->u.assign.rhs->flags) & EXPR_ERROR_MARKS;
  case EXPR_SUBSCRIPT:
    return (e->u.subscript.lhs->flags | e->u.subscript.rhs->flags) & EXPR_ERROR_MARKS;
  case EXPR_MEMBER:
    return e->u.member.base->flags & EXPR_ERROR_MARKS;
  case EXPR_TRANSPARENT_UNION:
    return e->u.unionArg.operand->flags & EXPR_ERROR_MARKS;
  case EXPR_CONDITIONAL:
    return (e->u.conditional.cond->flags | e->u.conditional.lhs->flags |
            e->u.conditional.rhs->flags) &
        EXPR_ERROR_MARKS;
  case EXPR_OPAQUE_VALUE:
    return e->u.opaque.source->flags & EXPR_ERROR_MARKS;
  case EXPR_CALL: {
    unsigned flags = e->u.call.callee->flags;
    for (unsigned i = 0; i < e->u.call.argCount; ++i)
      flags |= e->u.call.args[i]->flags;
    return flags & EXPR_ERROR_MARKS;
  }
  case EXPR_IMPLICIT_CAST:
  case EXPR_CAST:
    return e->u.cast.operand->flags & CHECKED_ERROR_MARKS;
  case EXPR_VA_ARG:
    return e->u.vaArg.list->flags & CHECKED_ERROR_MARKS;
  case EXPR_OFFSETOF: {
    unsigned flags = QualType_hasError(e->u.offsetOf.type) ? CHECKED_ERROR_MARKS : 0;
    for (unsigned i = 0; i < e->u.offsetOf.count; ++i) {
      if (e->u.offsetOf.comps[i].kind == OFFSETOF_ARRAY)
        flags |= e->u.offsetOf.comps[i].index->flags;
    }
    return flags & CHECKED_ERROR_MARKS;
  }
  case EXPR_SIZEOF:
  case EXPR_ALIGNOF: {
    const Expr *arg = e->u.trait.argExpr;
    if (!arg)
      return QualType_hasError(e->u.trait.argType) ? CHECKED_ERROR_MARKS : 0;
    if (Expr_isUnchecked(arg))
      return CHECKED_ERROR_MARKS;
    unsigned flags = arg->flags & EXPR_FLAG_HAS_ERROR;
    return e->kind == EXPR_ALIGNOF ? flags | alignMarks(Expr_ignoreParensAndSelections(arg))
                                   : flags;
  }
  case EXPR_GENERIC: {
    // The node over a control that is not checked shows no type.
    if (QualType_kind(e->type) == TY_UNKNOWN)
      return EXPR_ERROR_MARKS;
    const Expr *control = e->u.generic.control;
    unsigned flags = control ? control->flags : 0;
    for (unsigned i = 0; i < e->u.generic.assocCount; ++i)
      flags |= e->u.generic.assocs[i].expr->flags;
    return (flags & EXPR_FLAG_HAS_ERROR) |
        (e->u.generic.assocs[e->u.generic.selected].expr->flags & EXPR_ERROR_MARKS);
  }
  case EXPR_CHOOSE: {
    const Expr *cond = e->u.choose.cond;
    if (Expr_hasFlag(cond, EXPR_FLAG_VALUE_UNKNOWN))
      return EXPR_ERROR_MARKS;
    unsigned flags = cond->flags | e->u.choose.lhs->flags | e->u.choose.rhs->flags;
    const Expr *chosen = e->u.choose.chooseLhs ? e->u.choose.lhs : e->u.choose.rhs;
    return (flags & EXPR_FLAG_HAS_ERROR) | (chosen->flags & EXPR_ERROR_MARKS);
  }
  case EXPR_COMPOUND_LITERAL: {
    // A list that is not checked does not complete an array of unknown bound.
    unsigned marks = e->u.compound.syntax->errorMarks;
    bool unknownBound =
        QualType_kind(e->type) == TY_ARRAY && ArrayType_bound(e->type) == ARRAY_BOUND_UNKNOWN;
    return unknownBound ? marks : marks & CHECKED_ERROR_MARKS;
  }
  case EXPR_RECOVERY: {
    // Also one of a known type depends on an operand that is not checked.
    if (QualType_kind(e->type) == TY_UNKNOWN)
      return EXPR_ERROR_MARKS;
    unsigned flags = CHECKED_ERROR_MARKS;
    for (size_t i = 0; i < e->u.recovery.count; ++i)
      flags |= e->u.recovery.subs[i]->flags;
    return flags & EXPR_ERROR_MARKS;
  }
  }
  assert(false && "unknown expression kind");
  return 0;
}

Expr *Sema_finishExpr(Expr *e) {
  unsigned marks = errorMarks(e);
  bool never = (marks & EXPR_FLAG_VALUE_UNKNOWN) || isNeverConstant(e);
  e->flags = (unsigned short)(marks | (isBooleanValued(e) ? EXPR_FLAG_BOOLEAN : 0) |
                              (isUnusedQuiet(e) ? EXPR_FLAG_UNUSED_QUIET : 0) |
                              (never ? EXPR_FLAG_NEVER_CONSTANT : 0) |
                              (isNotIce(e) ? EXPR_FLAG_NOT_ICE : 0));
  return e;
}

/// Set the flags of a node whose children are complete (see Sema_finishExpr()).
///
/// \param e The node.
/// \return \p e.
static Expr *finish(Expr *e) {
  return Sema_finishExpr(e);
}

// ---------------------------------------------------------------------------------------------
// Literals

/// \param s The state.
/// \param kind An integer kind no wider than 64 bits.
/// \param value A value.
/// \return whether the type of \p kind can represent \p value.
static bool fitsKind(Sema *s, TypeKind kind, uint64_t value) {
  unsigned width = TypeTable_intWidth(s->types, kind);
  if (!TypeTable_isUnsignedKind(s->types, kind))
    --width;
  return width >= 64 || value <= (UINT64_C(1) << width) - 1;
}

/// The type of an integer constant (C11 6.4.4.1p5): the first of the list for its suffix and
/// radix that can represent its value; for a decimal constant without `u` too large for each,
/// and for one too large for every type, `unsigned long long`, as Clang takes it.
///
/// \param s The state.
/// \param tok The constant.
/// \return its type.
static QualType intLiteralType(Sema *s, const CToken *tok) {
  // Clang's type after its error for a constant too large for every type.
  if (tok->u.intConst.tooLarge)
    return builtin(s, TY_ULLONG);
  static const TypeKind decimal[] = {TY_INT, TY_LONG, TY_LLONG};
  static const TypeKind other[] = {TY_INT, TY_UINT, TY_LONG, TY_ULONG, TY_LLONG, TY_ULLONG};
  uint64_t value = hostmax_to_uintmax_t(tok->u.intConst.value);
  bool isDecimal = tok->u.intConst.radix == 10;
  const TypeKind *list = isDecimal ? decimal : other;
  size_t count = isDecimal ? 3 : 6;
  // `l` and `ll` skip the types of lower rank; each type takes its place in the list.
  unsigned minRank = tok->u.intConst.lc;
  for (size_t i = 0; i < count; ++i) {
    TypeKind k = list[i];
    unsigned rank = k == TY_INT || k == TY_UINT ? 0 : k == TY_LONG || k == TY_ULONG ? 1 : 2;
    if (rank < minRank)
      continue;
    if (tok->u.intConst.u && !TypeTable_isUnsignedKind(s->types, k))
      k = (TypeKind)(k + 1);
    if (fitsKind(s, k, value))
      return builtin(s, k);
  }
  return builtin(s, TY_ULLONG);
}

/// \param s The state.
/// \param encoding The encoding of a character constant's prefix.
/// \return the type of a character constant with that prefix: `int` for none, else the
///   target's wchar_t, char16_t or char32_t, and for `u8` (C23) `unsigned char`.
static QualType charLiteralType(Sema *s, LiteralEncoding encoding) {
  const Target *target = TypeTable_target(s->types);
  switch (encoding) {
  case LITERAL_ENCODING_ORDINARY:
    return builtin(s, TY_INT);
  case LITERAL_ENCODING_UTF8:
    return builtin(s, TY_UCHAR);
  case LITERAL_ENCODING_WIDE:
    return builtin(s, targetIntKind(target->wcharType));
  case LITERAL_ENCODING_UTF16:
    return builtin(s, targetIntKind(target->char16Type));
  case LITERAL_ENCODING_UTF32:
    return builtin(s, targetIntKind(target->char32Type));
  }
  return builtin(s, TY_INT);
}

Expr *Sema_actOnLiteral(Sema *s, const CToken *tok) {
  if (tok->flags & CTOKEN_FLAG_UNUSABLE)
    return NULL;
  TypeTable *tt = s->types;
  Expr *e;
  switch (tok->kind) {
  case CTOK_INT_CONST: {
    QualType t = intLiteralType(s, tok);
    e = Expr_create(s->cur, EXPR_INT_LITERAL, t, tok->range, tok->range.start);
    ConstValue v;
    ConstValue_initInt(&v, tt, t, Int128_fromU64(hostmax_to_uintmax_t(tok->u.intConst.value)));
    e->u.intLiteral.value = ConstValue_int(&v);
    return finish(e);
  }
  case CTOK_FLOAT_CONST: {
    char suffix = tok->u.floatConst.suffix;
    QualType t = builtin(
        s,
        suffix == 'f'       ? TY_FLOAT
            : suffix == 'L' ? TY_LDOUBLE
            : suffix == 'h' ? TY_FLOAT16
                            : TY_DOUBLE);
    e = Expr_create(s->cur, EXPR_FLOAT_LITERAL, t, tok->range, tok->range.start);
    ConstValue *v = BumpAlloc_alloc(s->cur, sizeof(ConstValue));
    ConstValue_fromFloatLiteral(tt, tok->range, t, v);
    e->u.floatLiteral.value = v;
    return finish(e);
  }
  case TOK_CHAR_CONST: {
    LiteralEncoding encoding = tok->u.charConst.encoding;
    QualType t = charLiteralType(s, encoding);
    uint32_t v = tok->u.charConst.value;
    // An ordinary constant holds the 32 bits of an int; a prefixed one its code unit.
    Int128 value =
        encoding == LITERAL_ENCODING_ORDINARY ? Int128_fromS64((int32_t)v) : Int128_fromU64(v);
    e = Expr_create(s->cur, EXPR_CHAR_LITERAL, t, tok->range, tok->range.start);
    e->u.intLiteral.encoding = (unsigned char)encoding;
    ConstValue cv;
    ConstValue_initInt(&cv, tt, t, value);
    e->u.intLiteral.value = ConstValue_int(&cv);
    return finish(e);
  }
  default:
    assert(false && "not a literal");
    return NULL;
  }
}

bool Sema_literalValue(const Expr *e, uint64_t *value) {
  e = Expr_ignoreParens(e);
  if (e->kind != EXPR_INT_LITERAL)
    return false;
  *value = e->u.intLiteral.value.lo;
  return true;
}

// ---------------------------------------------------------------------------------------------
// Parentheses

void Sema_reportUnsupportedExpr(Sema *s, SMLoc loc) {
  SourceMgr_reportError(s->sm, loc, "expressions of this kind are not supported yet");
}

Expr *Sema_actOnParen(Sema *s, Expr *sub, SMRange range) {
  if (!sub)
    return NULL;
  Expr *e = Expr_create(s->cur, EXPR_PAREN, sub->type, range, range.start);
  e->category = sub->category;
  e->u.paren.sub = sub;
  return finish(e);
}

Expr *Sema_actOnParenList(Sema *s, Expr *const *items, size_t count, SMRange range) {
  Expr *e = items[0];
  for (size_t i = 1; i < count; ++i) {
    e = Sema_actOnBinary(s, EXPR_OP_COMMA, range.start, e, items[i]);
    if (e->kind == EXPR_RECOVERY)
      return NULL;
  }
  return Sema_actOnParen(s, e, range);
}

Expr *Sema_convertToBool(Sema *s, Expr *e) {
  QualType b = builtin(s, TY_BOOL);
  if (Expr_isUnchecked(e) || QualType_isSame(e->type, b))
    return e;
  CastKind kind = Sema_prepareScalarCast(s, &e, b);
  return Sema_implicitCast(s, e, b, kind);
}

// ---------------------------------------------------------------------------------------------
// Unary operators

/// \param e An operand.
/// \return whether it shows no type to check, because of an error.
static bool isUnknown(const Expr *e) {
  return Sema_typeHasError(e->type);
}

/// Sema_actOnUnary() but for `++` and `--`.
///
/// \param s The state.
/// \param op The operator.
/// \param opLoc Where it is.
/// \param operand The operand.
/// \param addressOfOperand See Sema_actOnUnary().
/// \return the node, or NULL after an error.
static Expr *checkedUnary(Sema *s, ExprOp op, SMLoc opLoc, Expr *operand, bool addressOfOperand) {
  ValueCategory category = VALUE_RVALUE;
  switch (op) {
  case EXPR_OP_ADDR:
    return Sema_actOnAddressOf(s, opLoc, operand);
  case EXPR_OP_DEREF:
    return Sema_actOnDeref(s, opLoc, operand, addressOfOperand);
  case EXPR_OP_PLUS:
  case EXPR_OP_MINUS:
    operand = Sema_usualUnaryConversion(s, operand);
    if (operand && !isUnknown(operand) && !QualType_isArithmeticType(operand->type)) {
      Sema_error(s, opLoc, "invalid argument type %T to unary expression", operand->type);
      return NULL;
    }
    break;
  case EXPR_OP_NOT:
    operand = Sema_usualUnaryConversion(s, operand);
    if (operand && QualType_kind(operand->type) == TY_COMPLEX) {
      // GNU complex conjugation.
      Sema_warning(
          s,
          opLoc,
          WARN_COMPLEX_EXTENSION,
          "ISO C does not support '~' for complex conjugation of %T",
          operand->type);
    } else if (operand && !isUnknown(operand) && !QualType_isIntegerType(operand->type)) {
      Sema_error(s, opLoc, "invalid argument type %T to unary expression", operand->type);
      return NULL;
    }
    break;
  case EXPR_OP_LNOT:
    operand = Sema_defaultConversion(s, operand);
    if (operand && !isUnknown(operand) && !Sema_isScalarType(operand->type)) {
      Sema_error(s, opLoc, "invalid argument type %T to unary expression", operand->type);
      return NULL;
    }
    break;
  case EXPR_OP_EXTENSION:
    category = operand->category;
    break;
  default:
    assert(false && "not a unary operator");
    return NULL;
  }
  if (!operand)
    return NULL;
  Sema_checkArrayAccess(s, operand);
  QualType type = op == EXPR_OP_LNOT && !isUnknown(operand) ? builtin(s, TY_INT) : operand->type;
  SMRange range = {opLoc, operand->range.end};
  Expr *e = Expr_create(s->cur, EXPR_UNARY, type, range, opLoc);
  e->category = category;
  e->u.unary.op = op;
  e->u.unary.operand = operand;
  return finish(e);
}

Expr *Sema_actOnUnary(Sema *s, ExprOp op, SMLoc opLoc, Expr *operand, bool addressOfOperand) {
  if (op == EXPR_OP_PRE_INC || op == EXPR_OP_PRE_DEC)
    return Sema_actOnIncDec(s, op, (SMRange){opLoc, opLoc}, operand);
  if (!operand)
    return NULL;
  Expr *e = checkedUnary(s, op, opLoc, operand, addressOfOperand);
  if (e)
    return e;
  return Sema_recoveryExpr(s, (SMRange){opLoc, operand->range.end}, opLoc, &operand, 1);
}
