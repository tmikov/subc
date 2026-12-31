/// \file SemaFlowCond.c
/// What a condition is known to be before it runs, as Clang's graph of a function has it
/// (CFGBuilder::tryEvaluateBool()): the ways out of a condition that control never takes.
///
/// Clang goes by the operator at the top first, not looking through parentheses to it: `*` and `&`
/// with an operand that is 0; `&&` and `||`, from what their operands are, or from two comparisons
/// of one object with constants; comparisons with a constant that no value of the other side is
/// equal to; `|` with a constant that is not 0. The rest is the constant evaluator's. An operator
/// `&&` or `||` that these rules do not decide is unknown: the evaluator is not asked, though it
/// might know.
///
/// A constant for Clang whose value subc does not know, as the condition or as an operand, leaves
/// open what the condition is, unless the other operand decides (FLOW_NOT_COMPUTED).

#include "SemaExprInternal.h"
#include "SemaFlow.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

/// \param value Whether a condition is true.
/// \return that as what it is known to be.
static FlowTruth truthOf(bool value) {
  return value ? FLOW_TRUE : FLOW_FALSE;
}

/// \param e An expression.
/// \return whether it is `&&` or `||`, not in parentheses.
static bool isLogical(const Expr *e) {
  return e->kind == EXPR_BINARY &&
      (e->u.binary.op == EXPR_OP_LAND || e->u.binary.op == EXPR_OP_LOR);
}

// ---------------------------------------------------------------------------------------------
// Constants as they are written

/// \param s The state.
/// \param type An integer type.
/// \return its width in bits, of an enumeration that of its integer type.
static unsigned widthOf(Sema *s, QualType type) {
  if (QualType_kind(type) == TY_ENUM)
    type = EnumType_compatibleType(type);
  return TypeTable_intWidth(s->types, QualType_kind(type));
}

/// \param s The state.
/// \param e An integer literal.
/// \param out Receives its bits, as those of an unsigned value.
/// \return the width of its type.
static unsigned literalBits(Sema *s, const Expr *e, Int128 *out) {
  unsigned width = widthOf(s, e->type);
  *out = Int128_truncate(e->u.intLiteral.value, width, false);
  return width;
}

/// Find the value of an integer literal, perhaps under one `+`, `-`, `~` or `!` (Clang's
/// getIntegerLiteralSubexpressionValue()). A character constant is none.
///
/// \param s The state.
/// \param e An expression.
/// \param out Receives the bits of the value, as those of an unsigned one.
/// \return whether it is such a literal.
static bool writtenLiteral(Sema *s, const Expr *e, Int128 *out) {
  e = Expr_ignoreParensAndSelections(e);
  if (e->kind == EXPR_INT_LITERAL) {
    literalBits(s, e, out);
    return true;
  }
  if (e->kind != EXPR_UNARY)
    return false;
  const Expr *operand = Expr_ignoreParensAndSelections(e->u.unary.operand);
  if (operand->kind != EXPR_INT_LITERAL)
    return false;
  Int128 v;
  unsigned width = literalBits(s, operand, &v);
  if (e->u.unary.op == EXPR_OP_MINUS)
    v = Int128_neg(v);
  else if (e->u.unary.op == EXPR_OP_NOT)
    v = Int128_not(v);
  else if (e->u.unary.op == EXPR_OP_LNOT)
    v = Int128_fromU64(Int128_isZero(v));
  else if (e->u.unary.op != EXPR_OP_PLUS)
    return false;
  *out = Int128_truncate(v, width, false);
  return true;
}

/// \param v The bits of an integer.
/// \return whether it is 0 or 1.
static bool isZeroOrOne(Int128 v) {
  return Int128_ucmp(v, Int128_fromU64(1)) <= 0;
}

/// Find the constant an operand of a comparison or of `|` is, as it is written (Clang's
/// tryTransformToIntOrEnumConstant()): an integer literal, perhaps under one conversion between
/// integers, a cast or an implicit one, and a `-` in that; or a reference to an enumeration
/// constant, under any implicit conversions.
///
/// \param e The operand.
/// \return the constant, an EXPR_ENUM_CONST or what the literal is in; NULL if it is none.
static const Expr *writtenConstant(const Expr *e) {
  e = Expr_ignoreParensAndSelections(e);
  const Expr *in = e;
  // Clang looks through no parentheses in the conversion and the `-`.
  if ((in->kind == EXPR_CAST || in->kind == EXPR_IMPLICIT_CAST) &&
      in->u.cast.castKind == CAST_INTEGRAL)
    in = in->u.cast.operand;
  if (in->kind == EXPR_UNARY && in->u.unary.op == EXPR_OP_MINUS)
    in = in->u.unary.operand;
  if (in->kind == EXPR_INT_LITERAL)
    return e;
  while (e->kind == EXPR_IMPLICIT_CAST)
    e = Expr_ignoreParensAndSelections(e->u.cast.operand);
  return e->kind == EXPR_ENUM_CONST ? e : NULL;
}

// ---------------------------------------------------------------------------------------------
// Whether two operands are the same

/// \param e An expression.
/// \return the first node in it that is neither a parenthesized expression, as
///   Expr_ignoreParensAndSelections() has them, nor an implicit conversion.
static const Expr *ignoreImplicit(const Expr *e) {
  e = Expr_ignoreParensAndSelections(e);
  while (e->kind == EXPR_IMPLICIT_CAST)
    e = Expr_ignoreParensAndSelections(e->u.cast.operand);
  return e;
}

/// Compare the objects two values are read from: names, members of members of a name or of the same
/// name's object, or elements.
///
/// \param a An lvalue.
/// \param b Another one.
/// \param work Receives two pairs of expressions that must be the same too, for elements.
/// \return whether they are the same as far as this goes.
static bool isSameObject(const Expr *a, const Expr *b, GrowableBuffer *work) {
  if (a->kind == EXPR_SUBSCRIPT && b->kind == EXPR_SUBSCRIPT) {
    const Expr *more[4] = {
        a->u.subscript.swapped ? a->u.subscript.rhs : a->u.subscript.lhs,
        b->u.subscript.swapped ? b->u.subscript.rhs : b->u.subscript.lhs,
        a->u.subscript.swapped ? a->u.subscript.lhs : a->u.subscript.rhs,
        b->u.subscript.swapped ? b->u.subscript.lhs : b->u.subscript.rhs,
    };
    bool literals = more[2]->kind == EXPR_INT_LITERAL && more[3]->kind == EXPR_INT_LITERAL;
    if (literals && Int128_ucmp(more[2]->u.intLiteral.value, more[3]->u.intLiteral.value))
      return false;
    GrowableBuffer_append(work, more, (literals ? 2 : 4) * sizeof(more[0]));
    return true;
  }
  while (a->kind == EXPR_MEMBER && b->kind == EXPR_MEMBER) {
    if (a->u.member.memberIndex != b->u.member.memberIndex ||
        !QualType_isSameUnqualified(a->u.member.record, b->u.member.record))
      return false;
    a = ignoreImplicit(a->u.member.base);
    b = ignoreImplicit(b->u.member.base);
  }
  return a->kind == EXPR_DECL_REF && b->kind == EXPR_DECL_REF &&
      a->u.declRef.decl->first == b->u.declRef.decl->first;
}

/// Clang's Expr::isSameComparisonOperand(): whether two operands read one object. They are a name,
/// members of one or elements, under the same implicit conversions, or an enumeration constant.
/// Without recursion.
///
/// \param a An expression.
/// \param b Another one.
/// \return whether they are the same.
static bool isSameOperand(const Expr *a, const Expr *b) {
  // The pairs still to compare, but for the one in a and b.
  GrowableBuffer work = {NULL, 0, 0};
  bool same = true;
  for (;;) {
    a = Expr_ignoreParensAndSelections(a);
    b = Expr_ignoreParensAndSelections(b);
    if (a->kind == EXPR_ENUM_CONST && b->kind == EXPR_ENUM_CONST) {
      same = a->u.enumConst.decl == b->u.enumConst.decl;
    } else {
      bool read = false;
      while (!read && same) {
        same = a->kind == EXPR_IMPLICIT_CAST && b->kind == EXPR_IMPLICIT_CAST &&
            a->u.cast.castKind == b->u.cast.castKind;
        if (!same)
          break;
        CastKind kind = a->u.cast.castKind;
        read = kind == CAST_LVALUE_TO_RVALUE || kind == CAST_ARRAY_TO_POINTER_DECAY ||
            kind == CAST_FUNCTION_TO_POINTER_DECAY;
        a = Expr_ignoreParensAndSelections(a->u.cast.operand);
        b = Expr_ignoreParensAndSelections(b->u.cast.operand);
      }
      same = same && isSameObject(a, b, &work);
    }
    if (!same || !work.used)
      break;
    const Expr *pair[2];
    work.used -= sizeof(pair);
    memcpy(pair, work.data + work.used, sizeof(pair));
    a = pair[0];
    b = pair[1];
  }
  GrowableBuffer_done(&work);
  return same;
}

// ---------------------------------------------------------------------------------------------
// The rules of single operators

/// \param s The state.
/// \param e An operand of `*` or `&`.
/// \return whether it is the constant 0; not a `__builtin_constant_p` of what is not known yet,
///   which Sema_foldConstant() takes for 0.
static bool isZero(Sema *s, const Expr *e) {
  ConstValue v;
  return Sema_foldConstant(s, e, &v) && Int128_isZero(ConstValue_int(&v)) &&
      Sema_foldsToFalse(s, e);
}

/// \param s The state.
/// \param e An operand of `*` or `&`.
/// \return whether it may be a constant whose value is not known, and that be 0.
static bool mayBeUnknownZero(Sema *s, const Expr *e) {
  return QualType_isIntegerType(QualType_valueType(e->type)) &&
      Sema_hasUnknownValue(s, e, FOLD_SIDE_EFFECTS);
}

/// A comparison of something with a constant, the constant on the right.
typedef struct Comparison {
  /// What is compared.
  const Expr *what;
  /// The operator, turned round if the constant is written on the left.
  ExprOp op;
  /// The constant, as writtenConstant() finds it.
  const Expr *constant;
} Comparison;

/// \param e An expression.
/// \param out Receives the comparison it is.
/// \return whether it is one with a constant.
static bool asComparison(const Expr *e, Comparison *out) {
  if (e->kind != EXPR_BINARY || !ExprOp_isComparison(e->u.binary.op))
    return false;
  ExprOp op = e->u.binary.op;
  *out = (Comparison){e->u.binary.lhs, op, writtenConstant(e->u.binary.rhs)};
  if (!out->constant) {
    op = op == EXPR_OP_LT  ? EXPR_OP_GT
        : op == EXPR_OP_GT ? EXPR_OP_LT
        : op == EXPR_OP_LE ? EXPR_OP_GE
        : op == EXPR_OP_GE ? EXPR_OP_LE
                           : op;
    *out = (Comparison){e->u.binary.rhs, op, writtenConstant(e->u.binary.lhs)};
  }
  return out->constant != NULL;
}

/// \param op A comparison operator.
/// \param order How its left operand compares to the right one: below 0, 0 or above 0.
/// \return its value.
static bool compares(ExprOp op, int order) {
  switch (op) {
  case EXPR_OP_LT:
    return order < 0;
  case EXPR_OP_GT:
    return order > 0;
  case EXPR_OP_LE:
    return order <= 0;
  case EXPR_OP_GE:
    return order >= 0;
  case EXPR_OP_EQ:
    return order == 0;
  default:
    return order != 0;
  }
}

/// Clang's rule for `&&` and `||` of two operands of which nothing is known
/// (checkIncorrectLogicOperator()): `x && !x`, `x || !x`, and two comparisons of one thing with
/// constants, `x > 5 && x < 3`, `x != 3 || x != 4`. They are judged by the values at and around the
/// constants.
///
/// \param s The state.
/// \param e The `&&` or `||`.
/// \return what it is.
static FlowTruth pairTruth(Sema *s, const Expr *e) {
  bool isOr = e->u.binary.op == EXPR_OP_LOR;
  const Expr *sides[2] = {
      Expr_ignoreParensAndSelections(e->u.binary.lhs),
      Expr_ignoreParensAndSelections(e->u.binary.rhs)};
  for (int i = 0; i < 2; ++i) {
    if (sides[i]->kind == EXPR_UNARY && sides[i]->u.unary.op == EXPR_OP_LNOT &&
        isSameOperand(sides[i]->u.unary.operand, sides[1 - i]))
      return truthOf(isOr);
  }
  Comparison c[2];
  if (!asComparison(sides[0], &c[0]) || !asComparison(sides[1], &c[1]) ||
      !isSameOperand(c[0].what, c[1].what))
    return FLOW_UNKNOWN;
  // Two literals, or two constants of one enumeration.
  bool isEnum = c[0].constant->kind == EXPR_ENUM_CONST;
  if (isEnum != (c[1].constant->kind == EXPR_ENUM_CONST) ||
      (isEnum &&
       !QualType_isSameUnqualified(
           c[0].constant->u.enumConst.decl->u.enumConst.enumType,
           c[1].constant->u.enumConst.decl->u.enumConst.enumType)))
    return FLOW_UNKNOWN;
  ConstValue v[2];
  if (!Sema_foldConstant(s, c[0].constant, &v[0]) || !Sema_foldConstant(s, c[1].constant, &v[1]))
    return FLOW_UNKNOWN;
  bool isSigned = TypeTable_isSignedInteger(s->types, v[0].type);
  unsigned width = widthOf(s, v[0].type);
  if (isSigned != TypeTable_isSignedInteger(s->types, v[1].type) || width != widthOf(s, v[1].type))
    return FLOW_UNKNOWN;
  int (*compare)(Int128, Int128) = isSigned ? Int128_scmp : Int128_ucmp;
  Int128 first = ConstValue_int(&v[0]), second = ConstValue_int(&v[1]);
  Int128 one = Int128_fromU64(1);
  Int128 lowest = isSigned ? Int128_shl(one, width - 1) : Int128_fromU64(0);
  Int128 low = compare(first, second) < 0 ? first : second;
  Int128 values[5] = {
      Int128_truncate(lowest, width, isSigned),
      first,
      Int128_truncate(Int128_add(low, one), width, isSigned),
      second,
      Int128_truncate(Int128_sub(lowest, one), width, isSigned)};
  bool always = true, never = true;
  for (int i = 0; i < 5; ++i) {
    bool a = compares(c[0].op, compare(values[i], first));
    bool b = compares(c[1].op, compare(values[i], second));
    bool whole = isOr ? a || b : a && b;
    always = always && whole;
    never = never && !whole;
  }
  return always ? FLOW_TRUE : never ? FLOW_FALSE : FLOW_UNKNOWN;
}

/// Clang's rule for `==` and `!=` (checkIncorrectEqualityOperator()): `(x & 8) == 4`, `(x | 8) ==
/// 4`, or a truth value and a literal other than 0 and 1 are never equal.
///
/// \param s The state.
/// \param e The comparison.
/// \return what it is.
static FlowTruth equalityTruth(Sema *s, const Expr *e) {
  FlowTruth unequal = truthOf(e->u.binary.op == EXPR_OP_NE);
  Int128 literal;
  const Expr *other = e->u.binary.rhs;
  if (!writtenLiteral(s, e->u.binary.lhs, &literal)) {
    if (!writtenLiteral(s, other, &literal))
      return FLOW_UNKNOWN;
    other = e->u.binary.lhs;
  }
  other = Expr_ignoreParensAndSelections(other);
  if (other->kind == EXPR_BINARY &&
      (other->u.binary.op == EXPR_OP_AND || other->u.binary.op == EXPR_OP_OR)) {
    Int128 bits;
    if (!writtenLiteral(s, other->u.binary.lhs, &bits) &&
        !writtenLiteral(s, other->u.binary.rhs, &bits))
      return FLOW_UNKNOWN;
    Int128 both =
        other->u.binary.op == EXPR_OP_AND ? Int128_and(bits, literal) : Int128_or(bits, literal);
    return Int128_ucmp(both, literal) ? unequal : FLOW_UNKNOWN;
  }
  return Expr_hasFlag(other, EXPR_FLAG_BOOLEAN) && !isZeroOrOne(literal) ? unequal : FLOW_UNKNOWN;
}

/// Clang's rule for `<`, `>`, `<=` and `>=` (checkIncorrectRelationalOperator()): a literal other
/// than 0 and 1 is greater than any truth value. (There are no negative literals.)
///
/// \param s The state.
/// \param e The comparison.
/// \return what it is.
static FlowTruth relationalTruth(Sema *s, const Expr *e) {
  const Expr *literal = Expr_ignoreParensAndSelections(e->u.binary.lhs);
  const Expr *other = Expr_ignoreParensAndSelections(e->u.binary.rhs);
  bool literalFirst = literal->kind == EXPR_INT_LITERAL;
  if (!literalFirst) {
    const Expr *swap = literal;
    literal = other;
    other = swap;
  }
  Int128 value;
  if (literal->kind != EXPR_INT_LITERAL || !Expr_hasFlag(other, EXPR_FLAG_BOOLEAN))
    return FLOW_UNKNOWN;
  literalBits(s, literal, &value);
  if (isZeroOrOne(value))
    return FLOW_UNKNOWN;
  bool greater = e->u.binary.op == EXPR_OP_GT || e->u.binary.op == EXPR_OP_GE;
  return truthOf(greater == literalFirst);
}

/// Clang's rule for `|` (checkIncorrectBitwiseOrOperator()): with one constant that is not 0 it is
/// true.
///
/// \param s The state.
/// \param e The operator.
/// \return FLOW_TRUE or FLOW_UNKNOWN.
static FlowTruth bitwiseOrTruth(Sema *s, const Expr *e) {
  const Expr *lhs = writtenConstant(ignoreImplicit(e->u.binary.lhs));
  const Expr *rhs = writtenConstant(ignoreImplicit(e->u.binary.rhs));
  if (!lhs == !rhs)
    return FLOW_UNKNOWN;
  ConstValue v;
  if (!Sema_foldConstant(s, lhs ? lhs : rhs, &v) || Int128_isZero(ConstValue_int(&v)))
    return FLOW_UNKNOWN;
  return FLOW_TRUE;
}

/// What an expression that is not `&&` or `||` is.
///
/// \param s The state.
/// \param e The expression.
/// \return what it is.
static FlowTruth plainTruth(Sema *s, const Expr *e) {
  FlowTruth truth = FLOW_UNKNOWN;
  if (e->kind == EXPR_BINARY) {
    ExprOp op = e->u.binary.op;
    if (op == EXPR_OP_MUL || op == EXPR_OP_AND) {
      if (isZero(s, e->u.binary.lhs) || isZero(s, e->u.binary.rhs))
        truth = FLOW_FALSE;
      else if (mayBeUnknownZero(s, e->u.binary.lhs) || mayBeUnknownZero(s, e->u.binary.rhs))
        truth = FLOW_NOT_COMPUTED;
    } else if (op == EXPR_OP_EQ || op == EXPR_OP_NE) {
      truth = equalityTruth(s, e);
    } else if (ExprOp_isComparison(op)) {
      truth = relationalTruth(s, e);
    } else if (op == EXPR_OP_OR) {
      truth = bitwiseOrTruth(s, e);
    }
  }
  return truth == FLOW_UNKNOWN ? Sema_constantTruth(s, e) : truth;
}

FlowTruth Sema_constantTruth(Sema *s, const Expr *cond) {
  bool value;
  if (Sema_foldTruth(s, cond, &value))
    return truthOf(value);
  return Sema_hasUnknownValue(s, cond, FOLD_SIDE_EFFECTS) ? FLOW_NOT_COMPUTED : FLOW_UNKNOWN;
}

// ---------------------------------------------------------------------------------------------
// Conditions

void FlowTruths_init(FlowTruths *t, Sema *s) {
  t->s_ = s;
  UintptrVoidTable_initWithCapacity(&t->known_, 8);
}

void FlowTruths_done(FlowTruths *t) {
  UintptrVoidTable_done(&t->known_);
}

/// \param t The answers.
/// \param e An expression.
/// \param out Receives what is known of it.
/// \return whether it was asked before.
static bool recall(FlowTruths *t, const Expr *e, FlowTruth *out) {
  const UintptrVoidTableEntry *entry = UintptrVoidTable_find(&t->known_, (uintptr_t)e);
  if (!entry)
    return false;
  *out = (FlowTruth)(uintptr_t)entry->value;
  return true;
}

/// An `&&` or `||` whose operands are asked.
typedef struct LogicalFrame {
  /// The operator.
  const Expr *e;
  /// The number of operands known.
  int known;
  /// What the left one is.
  FlowTruth left;
} LogicalFrame;

/// Go on with an `&&` or `||` once one more of its operands is known.
///
/// \param s The state.
/// \param f The operator.
/// \param operand What the operand is.
/// \param out Receives what the operator is, if that is known now.
/// \return whether it is; otherwise its right operand is to be asked.
static bool finishLogical(Sema *s, LogicalFrame *f, FlowTruth operand, FlowTruth *out) {
  // What an operand that decides it is.
  FlowTruth deciding = truthOf(f->e->u.binary.op == EXPR_OP_LOR);
  ++f->known;
  if (operand == deciding) {
    *out = deciding;
  } else if (f->known == 1) {
    f->left = operand;
    return false;
  } else if (f->left == FLOW_UNKNOWN && operand == FLOW_UNKNOWN) {
    *out = pairTruth(s, f->e);
  } else if (f->left == FLOW_NOT_COMPUTED || operand == FLOW_NOT_COMPUTED) {
    *out = FLOW_NOT_COMPUTED;
  } else {
    *out = f->left == FLOW_UNKNOWN ? FLOW_UNKNOWN : operand;
  }
  return true;
}

FlowTruth FlowTruths_ask(FlowTruths *t, const Expr *cond) {
  // The operators from cond down to the expression asked, off the machine stack.
  GrowableBuffer frames = {NULL, 0, 0};
  const Expr *e = cond;
  FlowTruth truth = FLOW_UNKNOWN;
  for (;;) {
    // Down to an expression whose truth is found alone.
    while (!recall(t, e, &truth)) {
      if (!isLogical(e)) {
        truth = plainTruth(t->s_, e);
        UintptrVoidTable_set(&t->known_, (uintptr_t)e, (void *)(uintptr_t)truth);
        break;
      }
      LogicalFrame f = {e, 0, FLOW_UNKNOWN};
      GrowableBuffer_append(&frames, &f, sizeof(f));
      e = e->u.binary.lhs;
    }
    // Up as long as that decides the operators around it.
    LogicalFrame *top = NULL;
    while (frames.used) {
      top = (LogicalFrame *)(void *)(frames.data + frames.used - sizeof(LogicalFrame));
      if (!finishLogical(t->s_, top, truth, &truth))
        break;
      UintptrVoidTable_set(&t->known_, (uintptr_t)top->e, (void *)(uintptr_t)truth);
      frames.used -= sizeof(LogicalFrame);
    }
    if (!frames.used)
      break;
    e = top->e->u.binary.rhs;
  }
  GrowableBuffer_done(&frames);
  return truth;
}

FlowTruth Sema_conditionTruth(Sema *s, const Expr *cond) {
  FlowTruths t;
  FlowTruths_init(&t, s);
  FlowTruth truth = FlowTruths_ask(&t, cond);
  FlowTruths_done(&t);
  return truth;
}
