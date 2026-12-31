/// \file SemaExprConv.c
/// Clang 18's warnings on by default about the values evaluated expressions convert and index,
/// given once the expression is complete (its CheckCompletedExpr()): the implicit conversions
/// that change a constant's value (a floating literal to an integer, an integer constant to a
/// narrower type or to a floating type that cannot hold it, a constant to a bit-field), between
/// enumeration types, and of an address or a function to a truth value (its
/// CheckImplicitConversion() and AnalyzeImplicitConversions()); constant indexes out of an array's
/// bounds (its CheckArrayAccess()). None in an operand that is not evaluated. The walk also gives
/// each comparison it comes to to Sema_checkConstantCompare() (SemaCompareWarn.c).

#include "SemaBuiltinInternal.h"
#include "SemaExprInternal.h"
#include "SemaTag.h"

#include "StringBuffer.h"
#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

const Expr *Sema_selectedExpr(const Expr *e) {
  if (e->kind == EXPR_GENERIC)
    return e->u.generic.assocs[e->u.generic.selected].expr;
  if (e->kind == EXPR_CHOOSE)
    return e->u.choose.chooseLhs ? e->u.choose.lhs : e->u.choose.rhs;
  return NULL;
}

/// \param e An expression.
/// \return the operand of \p e if Clang takes \p e for a parenthesized expression, else NULL: that
///   of parentheses and of `__extension__`, and what `_Generic` and `__builtin_choose_expr` select.
static const Expr *parenOperand(const Expr *e) {
  if (e->kind == EXPR_PAREN)
    return e->u.paren.sub;
  if (e->kind == EXPR_UNARY && e->u.unary.op == EXPR_OP_EXTENSION)
    return e->u.unary.operand;
  return Sema_selectedExpr(e);
}

const Expr *Sema_ignoreParenImpCasts(const Expr *e) {
  for (;;) {
    const Expr *sub = e->kind == EXPR_IMPLICIT_CAST ? e->u.cast.operand : parenOperand(e);
    if (!sub)
      return e;
    e = sub;
  }
}

const Expr *Sema_ignoreParenCasts(const Expr *e) {
  for (;;) {
    const Expr *sub =
        e->kind == EXPR_IMPLICIT_CAST || e->kind == EXPR_CAST ? e->u.cast.operand : parenOperand(e);
    if (!sub)
      return e;
    e = sub;
  }
}

/// \param t A type.
/// \return its canonical form, unqualified.
static QualType canonicalUnqualified(QualType t) {
  return QualType_unqualified(QualType_canonical(t));
}

/// \param t A type.
/// \return what the typedef names and typeofs at its top stand for, with the qualifiers of \p t;
///   the names under it are kept.
static QualType withoutNames(QualType t) {
  while (QualType_isNamed(t)) {
    QualType u =
        QualType_typeKind(t) == TY_TYPEDEF ? TypedefType_underlying(t) : TypeofType_underlying(t);
    t = QualType_withQuals(u, t.quals);
  }
  return t;
}

// ---------------------------------------------------------------------------------------------
// Indexes out of bounds

/// \param e The base of a subscript, its parentheses and casts looked through.
/// \return whether it is a member that is the last of its structure, which Clang takes as a
///   flexible array whatever its bound (its isFlexibleArrayMemberLike() at the default level).
static bool isTrailingMember(const Expr *e) {
  if (e->kind != EXPR_MEMBER || QualType_kind(e->u.member.record) != TY_STRUCT)
    return false;
  return e->u.member.memberIndex + 1 == RecordType_memberCount(e->u.member.record);
}

/// \param e The base of a subscript, its parentheses and casts looked through.
/// \return the declaration Clang's note names: of an object, or of a member; NULL for none.
static const Decl *arrayDecl(const Expr *e) {
  while (e->kind == EXPR_SUBSCRIPT)
    e = Sema_ignoreParenCasts(e->u.subscript.swapped ? e->u.subscript.rhs : e->u.subscript.lhs);
  if (e->kind == EXPR_DECL_REF)
    return e->u.declRef.decl;
  if (e->kind == EXPR_MEMBER && e->u.member.record.type)
    return RecordType_member(e->u.member.record, e->u.member.memberIndex)->decl;
  return NULL;
}

/// \param s The state.
/// \param sub A subscript.
/// \param index Its index, without parentheses and conversions.
/// \return whether its `]` was written in a system header and the index in the same file, where
///   Clang says nothing of an index past the end: also where a macro of the header is used, but not
///   if the index is an argument of it.
static bool isSystemSubscript(const Sema *s, const Expr *sub, const Expr *index) {
  SMLoc bracket = SourceMgr_getSpellingLoc(s->sm, sub->range.end - 1);
  return SourceMgr_isInSystemHeader(s->sm, bracket) &&
      SourceMgr_findBufferContainingLoc(s->sm, bracket) ==
      SourceMgr_findBufferContainingLoc(s->sm, SourceMgr_getSpellingLoc(s->sm, index->range.start));
}

/// Clang's CheckArrayAccess() of a subscript: an index that folds (see Sema_foldForWarning()) out
/// of the bounds of an array of constant size, not a structure's last member: `array index 5 is
/// past the end of the array (that has type 'int[4]')` (the index one past the end allowed under
/// `&`) or `array index -1 is before the beginning of the array`, at the array, with the note
/// `array 'a' declared here` at its declaration.
/// If the array is cast to a pointer to another type, the bound is in elements of that one, and the
/// first text ends in `'int[4]', cast to 'char *')`. The index of an array of no elements is not
/// checked, nor that past the end in a system header (isSystemSubscript()), nor an atomic object.
///
/// \param s The state.
/// \param sub The subscript.
/// \param allowOnePastEnd Whether the index one past the end is allowed.
static void checkSubscript(Sema *s, const Expr *sub, bool allowOnePastEnd) {
  const Expr *base = sub->u.subscript.swapped ? sub->u.subscript.rhs : sub->u.subscript.lhs;
  const Expr *index = sub->u.subscript.swapped ? sub->u.subscript.lhs : sub->u.subscript.rhs;
  // Because of an error, the base may show no type, or be an index that is not an integer.
  QualType ptr = base->type;
  if (QualType_kind(ptr) != TY_POINTER)
    return;
  QualType effective = PointerType_pointee(ptr);
  // Elements with an error in it have no size.
  if (QualType_hasError(effective))
    return;
  base = Sema_ignoreParenCasts(base);
  QualType at = base->type;
  if (QualType_kind(at) != TY_ARRAY || ArrayType_bound(at) != ARRAY_BOUND_CONSTANT ||
      QualType_isVariableArray(at) || !ArrayType_size(at) || isTrailingMember(base))
    return;
  // Clang evaluates it without its implicit conversions, so that an atomic object has no value.
  const Expr *written = Sema_ignoreParenImpCasts(index);
  ConstValue v;
  if (QualType_kind(written->type) == TY_ATOMIC ||
      !Sema_foldForWarning(s, index, FOLD_SIDE_EFFECTS, &v))
    return;
  Int128 i = ConstValue_int(&v);
  bool isSigned = TypeTable_isSignedInteger(s->types, v.type);
  char buf[INT128_DECIMAL_SIZE];
  // Clang prints an index as a signed number of at least the width of a size.
  unsigned width = QualType_sizeOf(v.type) > 8 ? 128 : 64;
  Int128_toDecimal(isSigned ? i : Int128_truncate(i, width, true), true, buf);
  if (!isSigned || !Int128_isNegative(i)) {
    QualType elem = ArrayType_element(at);
    if (!QualType_isComplete(elem))
      return;
    uint64_t size = ArrayType_size(at);
    StringBuffer cast;
    StringBuffer_init(&cast);
    // For Clang a type of another name is another one.
    if (PointerType_pointeeAsWritten(ptr).type != ArrayType_elementAsWritten(at).type) {
      // Clang names the type of the operand on the left, also if that is the index.
      StringBuffer_append(&cast, ", cast to ");
      QualType_printQuoted(sub->u.subscript.lhs->type, &cast);
      // The bound in elements of that type, for Clang of one byte if it has no size or one that is
      // not constant.
      bool hasSize = !Sema_isVoidObject(effective) && QualType_kind(effective) != TY_FUNCTION &&
          QualType_hasConstantSize(effective);
      uint64_t es = hasSize ? QualType_sizeOf(effective) : 0, as = QualType_sizeOf(elem);
      if (!es)
        es = 1;
      if (as % es == 0)
        size *= as / es;
    }
    Int128 bound = Int128_fromU64(size);
    int c = Int128_ucmp(i, bound);
    bool inBounds = c < 0 || (c == 0 && allowOnePastEnd);
    bool warns = !inBounds && !isSystemSubscript(s, sub, written);
    if (warns)
      Sema_warnWhenRun(
          s,
          base,
          base->range.start,
          WARN_ARRAY_BOUNDS,
          "array index %s is past the end of the array (that has type %T%s)",
          buf,
          withoutNames(at),
          cast.data);
    StringBuffer_done(&cast);
    if (!warns)
      return;
  } else {
    Sema_warnWhenRun(
        s,
        base,
        base->range.start,
        WARN_ARRAY_BOUNDS,
        "array index %s is before the beginning of the array",
        buf);
  }
  const Decl *d = arrayDecl(base);
  if (d)
    Sema_noteWaiting(s, d->range.start, "array '%s' declared here", Decl_name(d));
}

void Sema_checkArrayAccess(Sema *s, const Expr *e) {
  if (!Sema_mayRun(s) || !e)
    return;
  // The branches of conditionals still to walk, each from no `&` or `*`; a chain of
  // conditionals may be long, so it is kept off the machine stack.
  const Expr *local[16];
  const Expr **pending = local;
  size_t count = 0, capacity = sizeof local / sizeof local[0];
  for (;;) {
    int allowOnePastEnd = 0;
    bool more = true;
    while (more) {
      e = Sema_ignoreParenImpCasts(e);
      switch (e->kind) {
      case EXPR_SUBSCRIPT:
        checkSubscript(s, e, allowOnePastEnd > 0);
        e = e->u.subscript.swapped ? e->u.subscript.rhs : e->u.subscript.lhs;
        break;
      case EXPR_MEMBER:
        e = e->u.member.base;
        break;
      case EXPR_UNARY:
        if (e->u.unary.op == EXPR_OP_ADDR)
          ++allowOnePastEnd;
        else if (e->u.unary.op == EXPR_OP_DEREF)
          --allowOnePastEnd;
        else
          more = false;
        e = e->u.unary.operand;
        break;
      case EXPR_CONDITIONAL:
        more = false;
        // Clang looks in no operand of GNU `a ?: b`, whose first one is shared.
        if (e->u.conditional.omitted)
          break;
        // Each branch on its own, the second first, as Clang does.
        if (count + 2 > capacity) {
          size_t grown = capacity * 2;
          const Expr **heap = xmalloc(grown * sizeof(const Expr *));
          memcpy(heap, pending, count * sizeof(const Expr *));
          if (pending != local)
            free(pending);
          pending = heap;
          capacity = grown;
        }
        pending[count++] = e->u.conditional.rhs;
        pending[count++] = e->u.conditional.lhs;
        break;
      default:
        more = false;
        break;
      }
    }
    if (!count)
      break;
    e = pending[--count];
  }
  if (pending != local)
    free(pending);
}

// ---------------------------------------------------------------------------------------------
// Addresses as truth values

void Sema_warnAlwaysNonNull(Sema *s, const Expr *e, int compared, SMLoc ctx) {
  // Clang compares an array without a value for an error, but does not convert it to `_Bool`.
  if (compared < 0 && Expr_hasFlag(e, EXPR_FLAG_VALUE_UNKNOWN))
    return;
  // What is converted to `_Bool` is what the parentheses hold.
  if (compared < 0)
    e = Sema_ignoreParenImpCasts(e);
  // The context counts only for what is in a macro itself, an argument of it.
  SourceExpansionInfo info;
  if (SourceMgr_getExpansionInfo(s->sm, e->loc, &info) &&
      (!info.isArgument || (ctx && Sema_isInMacroBody(s, ctx))))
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
  QualType t;
  if (e->kind == EXPR_DECL_REF) {
    const Decl *d = e->u.declRef.decl;
    // The address of a weak one may be null.
    if (Decl_isWeak(d))
      return;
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
  if (compared < 0) {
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
        compared ? "" : "not ",
        compared ? "false" : "true");
    id = WARN_TAUTOLOGICAL_POINTER_COMPARE;
  }
  DiagnosticInfo note = {
      .kind = DIAG_KIND_NOTE,
      .message = "prefix with the address-of operator to silence this warning",
      .primaryLoc = e->loc};
  Sema_reportWithNotes(s, id, e->loc, msg.data, &note, isFunction ? 1 : 0);
  StringBuffer_done(&msg);
  StringBuffer_done(&text);
}

// ---------------------------------------------------------------------------------------------
// Conversions of constants

IntRange Sema_typeRange(Sema *s, QualType t) {
  if (QualType_kind(t) == TY_ENUM && QualType_isComplete(t))
    t = canonicalUnqualified(EnumType_compatibleType(t));
  IntRange r = {
      TypeTable_intWidth(s->types, QualType_kind(t)), !TypeTable_isSignedInteger(s->types, t)};
  return r;
}

IntRange Sema_valueRange(Int128 v, bool isSigned) {
  IntRange r;
  if (isSigned && Int128_isNegative(v)) {
    r.width = Int128_bitLength(Int128_not(v)) + 1;
    r.nonNegative = false;
  } else {
    r.width = Int128_bitLength(v);
    r.nonNegative = true;
  }
  return r;
}

/// Report Clang's warning at an implicit conversion of a constant: `implicit conversion from 'T'
/// to 'U' changes value from A to B`.
///
/// \param s The state.
/// \param id The warning.
/// \param e The constant, if the warning is about what the program does when it runs (see
///   Sema_warnWhenRun()); NULL if it is not.
/// \param loc Where it goes.
/// \param from The constant's type.
/// \param to The type converted to.
/// \param a The value.
/// \param b The value converted.
static void warnChangesValue(
    Sema *s,
    WarningID id,
    const Expr *e,
    SMLoc loc,
    QualType from,
    QualType to,
    const char *a,
    const char *b) {
  Sema_warnWhenRun(
      s,
      e,
      loc,
      id,
      "implicit conversion from %T to %T changes value from %s to %s",
      from,
      to,
      a,
      b);
}

/// Clang's DiagnoseFloatingImpCast() for its warnings on by default: a floating literal (or its
/// negation) converted to an integer type changes value (`changes value from 1.5 to 1`, `to
/// true` for `_Bool`) or is out of its range (`implicit conversion of out of range value from
/// 'double' to 'int' is undefined`).
///
/// \param s The state.
/// \param e The value converted, its parentheses and implicit conversions looked through.
/// \param t The integer type.
static void checkFloatToInteger(Sema *s, const Expr *e, QualType t) {
  const Expr *inner = e;
  if (inner->kind == EXPR_UNARY &&
      (inner->u.unary.op == EXPR_OP_MINUS || inner->u.unary.op == EXPR_OP_PLUS))
    inner = Sema_ignoreParenImpCasts(inner->u.unary.operand);
  if (e->kind != EXPR_FLOAT_LITERAL && inner->kind != EXPR_FLOAT_LITERAL)
    return;
  ConstValue v;
  if (!Sema_evaluateForWarning(s, e, FOLD_SIDE_EFFECTS, &v) || v.kind != CONST_VALUE_FLOAT)
    return;
  const ConstFloat *f = ConstValue_float(&v);
  unsigned precision = ConstFloat_precision(ConstValue_floatFormat(s->types, e->type));
  StringBuffer value;
  StringBuffer_init(&value);
  ConstFloat_format(f, (precision * 59 + 195) / 196, &value);
  QualType to = QualType_unqualified(t);
  if (QualType_kind(t) == TY_BOOL) {
    ConstValue one, oneF;
    ConstDetail detail;
    ConstValue_initInt(&one, s->types, Sema_builtinType(s, TY_INT), Int128_fromS64(1));
    ConstValue_convert(s->types, &one, e->type, &oneF, &detail);
    if (!ConstFloat_isZero(f) &&
        ConstFloat_compare(f, ConstValue_float(&oneF)) != CONST_FLOAT_EQUAL)
      warnChangesValue(
          s, WARN_LITERAL_CONVERSION, NULL, Sema_exprLoc(e), e->type, to, value.data, "true");
    StringBuffer_done(&value);
    return;
  }
  ConstValue i, back;
  ConstDetail detail;
  if (ConstValue_convert(s->types, &v, to, &i, &detail) == CONST_PROBLEM_FLOAT_RANGE) {
    StringBuffer msg;
    StringBuffer_init(&msg);
    StringBuffer_append(&msg, "implicit conversion of out of range value from ");
    QualType_printQuoted(e->type, &msg);
    StringBuffer_append(&msg, " to ");
    QualType_printQuoted(to, &msg);
    StringBuffer_append(&msg, " is undefined");
    SourceMgr_reportWarning(s->sm, Sema_exprLoc(e), WARN_LITERAL_CONVERSION, "%s", msg.data);
    StringBuffer_done(&msg);
    StringBuffer_done(&value);
    return;
  }
  ConstValue_convert(s->types, &i, e->type, &back, &detail);
  if (ConstFloat_compare(ConstValue_float(&back), f) != CONST_FLOAT_EQUAL) {
    char buf[INT128_DECIMAL_SIZE];
    Int128_toDecimal(ConstValue_int(&i), TypeTable_isSignedInteger(s->types, to), buf);
    warnChangesValue(
        s, WARN_LITERAL_CONVERSION, NULL, Sema_exprLoc(e), e->type, to, value.data, buf);
  }
  StringBuffer_done(&value);
}

/// Clang's warning for an integer constant expression converted to a floating type that cannot
/// represent its value: `implicit conversion from 'int' to 'float' changes value from 16777217
/// to 16777216`.
///
/// \param s The state.
/// \param e The value converted, its parentheses and implicit conversions looked through.
/// \param t The floating type.
static void checkIntegerToFloat(Sema *s, const Expr *e, QualType t) {
  TargetFloatFormat format = ConstValue_floatFormat(s->types, t);
  unsigned precision = ConstFloat_precision(format);
  ConstValue v;
  // A warning about what the conversion does when it runs.
  if (!Sema_mayRun(s) || !Sema_isIntegerConstantExpr(s, e, &v) || !ConstValue_isKnown(&v))
    return;
  bool isSigned = TypeTable_isSignedInteger(s->types, e->type);
  if (Sema_valueRange(ConstValue_int(&v), isSigned).width <= precision)
    return;
  ConstValue f, back;
  ConstDetail detail;
  QualType to = QualType_unqualified(t);
  ConstValue_convert(s->types, &v, to, &f, &detail);
  if (!ConstValue_isKnown(&f))
    return;
  if (ConstValue_convert(s->types, &f, e->type, &back, &detail) == CONST_PROBLEM_NONE &&
      Int128_ucmp(ConstValue_int(&back), ConstValue_int(&v)) == 0)
    return;
  char buf[INT128_DECIMAL_SIZE];
  Int128_toDecimal(ConstValue_int(&v), isSigned, buf);
  StringBuffer value;
  StringBuffer_init(&value);
  ConstFloat_format(ConstValue_float(&f), precision, &value);
  warnChangesValue(
      s,
      WARN_IMPLICIT_CONST_INT_FLOAT_CONVERSION,
      e,
      Sema_exprLoc(e),
      e->type,
      to,
      buf,
      value.data);
  StringBuffer_done(&value);
}

/// \param e A value converted, its parentheses and implicit conversions looked through.
/// \return the type Clang's warnings take for it: an enumeration constant's enumeration type, as
///   Clang pretends in C, else its own.
static QualType enumCoercedType(const Expr *e) {
  if (e->kind == EXPR_ENUM_CONST && e->u.enumConst.decl->u.enumConst.enumType.type)
    return e->u.enumConst.decl->u.enumConst.enumType;
  return e->type;
}

bool Sema_enumHasName(QualType t) {
  return TagType_tag(t) || TagType_typedefName(t);
}

/// \param t A canonical type.
/// \return whether it is `char`, `signed char` or `unsigned char`.
static bool isCharType(QualType t) {
  TypeKind k = QualType_kind(t);
  return k == TY_CHAR || k == TY_SCHAR || k == TY_UCHAR;
}

/// Whether an integer value converted to another integer type is worth one of Clang's warnings that
/// are off by default (`implicit conversion loses integer precision`, `implicit conversion changes
/// signedness`): Clang says nothing else of it then.
///
/// \param s The state.
/// \param e The value converted, its parentheses and implicit conversions looked through.
/// \param tr The range of the type it is converted to, an enumeration type.
/// \return whether it is.
static bool hasOtherWarning(Sema *s, const Expr *e, IntRange tr) {
  IntRange r = Sema_typeRange(s, canonicalUnqualified(e->type));
  bool isEnum = QualType_kind(QualType_canonical(e->type)) == TY_ENUM;
  if (r.width <= tr.width && isEnum)
    return false;
  r = Sema_exprRange(s, e, true, tr.width);
  // The sign counts for an enumeration constant, which has an integer type.
  return r.width > tr.width ||
      (!isEnum && (tr.nonNegative ? !r.nonNegative : r.nonNegative && r.width == tr.width));
}

/// Clang's checks of an integer value converted to another integer type: a constant whose value
/// changes (`implicit conversion from 'int' to 'char' changes value from 300 to 44`, also to a
/// signed type of the same width from a non-negative value, unless it is written with a leading
/// 0, nor to a character type directly in the braces of an initializer), and a value of
/// an enumeration type converted to another (`implicit conversion from enumeration type 'enum E' to
/// different enumeration type 'enum F'`), unless hasOtherWarning().
///
/// \param s The state.
/// \param e The value converted, its parentheses and implicit conversions looked through.
/// \param t The integer type.
/// \param ctx Where the conversion's context is.
static void checkIntegerToInteger(Sema *s, const Expr *e, QualType t, SMLoc ctx) {
  QualType source = canonicalUnqualified(e->type), target = canonicalUnqualified(t);
  IntRange tr = Sema_typeRange(s, target);
  ConstValue v;
  // A warning about what the conversion does when it runs.
  if (Sema_mayRun(s) && Sema_foldForWarning(s, e, FOLD_SIDE_EFFECTS, &v)) {
    Int128 value = ConstValue_int(&v);
    bool sourceSigned = TypeTable_isSignedInteger(s->types, source);
    IntRange vr = Sema_valueRange(value, sourceSigned);
    bool warn = vr.width > tr.width;
    if (!warn && vr.width == tr.width && !tr.nonNegative && vr.nonNegative && sourceSigned) {
      // Not for a constant written with a leading 0: hexadecimal, octal or binary.
      warn = !(e->kind == EXPR_INT_LITERAL && e->range.start[0] == '0') &&
          !(ctx && *ctx == '{' && isCharType(target));
    }
    if (warn) {
      if (Sema_isInSystemMacro(s, ctx))
        return;
      char a[INT128_DECIMAL_SIZE], b[INT128_DECIMAL_SIZE];
      Int128_toDecimal(value, sourceSigned, a);
      Int128_toDecimal(Int128_truncate(value, tr.width, !tr.nonNegative), !tr.nonNegative, b);
      warnChangesValue(
          s, WARN_CONSTANT_CONVERSION, e, Sema_exprLoc(e), e->type, QualType_unqualified(t), a, b);
      return;
    }
  }
  QualType st = enumCoercedType(e);
  if (QualType_kind(st) == TY_ENUM && QualType_kind(target) == TY_ENUM &&
      !QualType_isSame(canonicalUnqualified(st), target) && Sema_enumHasName(st) &&
      Sema_enumHasName(target) && !Sema_isInSystemMacro(s, ctx) && !hasOtherWarning(s, e, tr)) {
    StringBuffer msg;
    StringBuffer_init(&msg);
    StringBuffer_append(&msg, "implicit conversion from enumeration type ");
    if (e->kind == EXPR_ENUM_CONST) {
      // Not as a type that is written: the name of a typedef has no `enum` before it.
      StringBuffer_pushBack(&msg, '\'');
      QualType_printDesugared(st, &msg);
      StringBuffer_pushBack(&msg, '\'');
    } else {
      QualType_printQuoted(st, &msg);
    }
    StringBuffer_append(&msg, " to different enumeration type ");
    QualType_printQuoted(QualType_unqualified(t), &msg);
    SourceMgr_reportWarning(s->sm, Sema_exprLoc(e), WARN_ENUM_CONVERSION, "%s", msg.data);
    StringBuffer_done(&msg);
  }
}

/// Clang's CheckImplicitConversion() for its warnings on by default.
///
/// \param s The state.
/// \param e The value converted, its parentheses and implicit conversions looked through.
/// \param t The type it is converted to.
/// \param ctx Where the conversion's context is.
static void checkImplicitConversion(Sema *s, const Expr *e, QualType t, SMLoc ctx) {
  QualType source = canonicalUnqualified(e->type), target = canonicalUnqualified(t);
  if (QualType_isSame(source, target))
    return;
  TypeKind sk = QualType_kind(source), tk = QualType_kind(target);
  if (tk == TY_BOOL && (sk == TY_POINTER || sk == TY_ARRAY || sk == TY_FUNCTION))
    Sema_warnAlwaysNonNull(s, e, -1, ctx);
  // Clang's warnings on by default about a constant's value have none of a complex expression.
  if (sk == TY_COMPLEX)
    return;
  if (QualType_isRealFloatingType(source)) {
    // Clang says nothing for an enumeration.
    if (QualType_isIntegerType(target) && tk != TY_ENUM && !Sema_isInSystemMacro(s, ctx))
      checkFloatToInteger(s, e, t);
    return;
  }
  if (QualType_isIntegerType(source) && QualType_isRealFloatingType(target))
    checkIntegerToFloat(s, e, t);
  if (tk == TY_BOOL)
    Sema_warnCondition(s, e);
  if (!QualType_isIntegerType(source) || !QualType_isIntegerType(target) || tk == TY_BOOL)
    return;
  checkIntegerToInteger(s, e, t, ctx);
}

/// Clang's AnalyzeBitFieldAssignment() for its warnings on by default: a constant whose value a
/// bit-field cannot hold, `implicit truncation from 'int' to bit-field changes value from 4 to
/// -4` (`... to a one-bit wide bit-field changes value from 1 to -1` for 1 in a signed one-bit
/// field), at the assignment's operator.
///
/// \param s The state.
/// \param bf The bit-field.
/// \param value The value assigned, converted.
/// \param loc Where the warning goes.
/// \return whether it warned.
static bool checkBitFieldAssignment(Sema *s, const RecordMember *bf, const Expr *value, SMLoc loc) {
  if (QualType_kind(bf->type) == TY_BOOL || bf->bitWidth <= 0)
    return false;
  // Of an atomic object, whose value is read by a conversion, Clang says nothing.
  const Expr *original = Sema_ignoreParenImpCasts(value);
  ConstValue v;
  if (!QualType_isIntegerType(original->type) ||
      !Sema_foldForWarning(s, original, FOLD_SIDE_EFFECTS, &v))
    return false;
  Int128 val = ConstValue_int(&v);
  bool valSigned = TypeTable_isSignedInteger(s->types, original->type);
  unsigned fieldWidth = (unsigned)bf->bitWidth;
  unsigned originalWidth = Sema_typeRange(s, canonicalUnqualified(original->type)).width;
  if ((!valSigned || Int128_isNegative(val)) && original->kind == EXPR_UNARY &&
      (original->u.unary.op == EXPR_OP_MINUS || original->u.unary.op == EXPR_OP_NOT)) {
    // Clang's getSignificantBits(), which counts the sign bit and takes an unsigned value as if it
    // were signed: `~0u` has one bit, 7 has four.
    Int128 bits = Int128_truncate(val, originalWidth, true);
    originalWidth = Int128_bitLength(Int128_isNegative(bits) ? Int128_not(bits) : bits) + 1;
  }
  if (originalWidth <= fieldWidth)
    return false;
  bool fieldSigned = TypeTable_isSignedInteger(s->types, canonicalUnqualified(bf->type));
  // The same value once truncated to the field and extended back.
  Int128 truncated = Int128_truncate(val, fieldWidth, fieldSigned);
  if (Int128_ucmp(truncated, val) == 0)
    return false;
  char a[INT128_DECIMAL_SIZE], b[INT128_DECIMAL_SIZE];
  Int128_toDecimal(val, valSigned, a);
  Int128_toDecimal(truncated, fieldSigned, b);
  bool oneBit = fieldWidth == 1 && !Int128_isZero(val) && Int128_ucmp(val, Int128_fromU64(1)) == 0;
  StringBuffer type;
  StringBuffer_init(&type);
  QualType_printQuoted(original->type, &type);
  SourceMgr_reportWarning(
      s->sm,
      loc,
      oneBit ? WARN_SINGLE_BIT_BITFIELD_CONSTANT_CONVERSION : WARN_BITFIELD_CONSTANT_CONVERSION,
      oneBit ? "implicit truncation from %s to a one-bit wide bit-field changes value from %s to %s"
             : "implicit truncation from %s to bit-field changes value from %s to %s",
      type.data,
      a,
      b);
  StringBuffer_done(&type);
  return true;
}

// ---------------------------------------------------------------------------------------------
// The walk of a complete expression
//
// All the children of a node are those of Tree_childAt() (Tree.h). This walk has a list of its own:
// each child is checked in a context of its own, in the order in which Clang takes them off its
// stack, and those that Clang does not check are left out.

/// An expression whose implicit conversions are still to be checked, and its context.
typedef struct ConvItem {
  /// The expression; NULL for a node of an initializer tree.
  const Expr *e;
  /// Where the context of its conversion is.
  SMLoc ctx;
  /// For the operand of a conditional operator, the type it is converted to; a NULL type for
  /// any other expression.
  QualType to;
  /// When \c e is NULL, the node of an initializer tree whose expressions are to be checked.
  const Init *init;
  /// Whether the node is held by several places (Init_isShared()), this item standing for
  /// 1 + \c repeat of them: the node is checked once (in the same context), what that reports
  /// recorded, then reported again for each other place (as Clang's walk reports it, place by
  /// place; see SEMA_REPEAT_MAX).
  bool shared;
  /// For a shared node, whether it was not checked yet: the item comes back after its check.
  bool fresh;
  /// For a shared node, the number of places after the first.
  uint64_t repeat;
  /// For an assignment, whether its left operand was checked: its right one follows.
  bool lhsDone;
} ConvItem;

/// What the check of a shared node of an initializer tree reported.
typedef struct ConvSeen {
  /// The context it was checked in.
  SMLoc ctx;
  /// The record, or NULL.
  const DiagRecord *diags;
} ConvSeen;

/// A stack of ConvItem.
typedef struct ConvStack {
  /// The items, xmalloc'ed.
  ConvItem *items;
  /// Their number.
  size_t count;
  /// The room.
  size_t capacity;
  /// The shared nodes checked (Init * to ConvSeen *, in the arena set, Sema::cur), once \c hasSeen.
  UintptrVoidTable seen;
  /// Whether \c seen is initialized.
  bool hasSeen;
} ConvStack;

/// Push an item, room made.
///
/// \param st The stack.
/// \param item The item.
static void pushItem(ConvStack *st, ConvItem item) {
  if (st->count == st->capacity) {
    st->capacity = st->capacity ? st->capacity * 2 : 16;
    st->items = xrealloc(st->items, st->capacity * sizeof(ConvItem));
  }
  st->items[st->count++] = item;
}

/// Push an item.
///
/// \param st The stack.
/// \param e The expression, or NULL (not pushed).
/// \param ctx Its context.
/// \param to For a conditional operand, the type it is converted to.
static void push(ConvStack *st, const Expr *e, SMLoc ctx, QualType to) {
  if (e)
    pushItem(st, (ConvItem){e, ctx, to, NULL, false, false, 0, false});
}

/// Push a node of an initializer tree for \p places places that hold it (the elements of a run
/// of a sparse list, or one).
///
/// \param st The stack.
/// \param init The node, or NULL (not pushed).
/// \param ctx Its context.
/// \param places The number of places.
static void pushInit(ConvStack *st, const Init *init, SMLoc ctx, uint64_t places) {
  if (!init)
    return;
  bool shared = Init_isShared(init);
  pushItem(st, (ConvItem){NULL, ctx, {NULL, 0}, init, shared, shared, places - 1, false});
}

/// \param st The stack.
/// \return the table of the shared nodes checked.
static UintptrVoidTable *seenNodes(ConvStack *st) {
  if (!st->hasSeen) {
    UintptrVoidTable_initWithCapacity(&st->seen, 16);
    st->hasSeen = true;
  }
  return &st->seen;
}

/// The children of a node of an initializer tree, as Clang's walk takes those of a semantic
/// initializer list: pushed in order, so that the last is checked first; a run of a sparse list
/// as its elements. A shared node is checked once in a context, its diagnostics repeated for the
/// other places that hold it, so that a tree costs its nodes, not the places that hold them.
///
/// \param s The state.
/// \param st The stack.
/// \param item The node.
static void analyzeInit(Sema *s, ConvStack *st, ConvItem item) {
  const Init *n = item.init;
  if (item.shared) {
    UintptrVoidTable *seen = seenNodes(st);
    if (item.fresh) {
      UintptrVoidTableEntry *entry = UintptrVoidTable_find(seen, (uintptr_t)n);
      const ConvSeen *done = entry ? entry->value : NULL;
      if (done && done->ctx == item.ctx) {
        Sema_replayRepeats(s, done->diags, item.repeat + 1);
        return;
      }
      // Back once the node is checked.
      DiagRecorder_begin(&s->recorder, s->cur);
      item.fresh = false;
      pushItem(st, item);
      pushItem(st, (ConvItem){NULL, item.ctx, {NULL, 0}, n, false, false, 0, false});
    } else {
      ConvSeen *done = BumpAlloc_alloc(s->cur, sizeof(ConvSeen));
      done->ctx = item.ctx;
      done->diags = DiagRecorder_end(&s->recorder);
      UintptrVoidTable_set(seen, (uintptr_t)n, done);
      Sema_replayRepeats(s, done->diags, item.repeat);
    }
    return;
  }
  switch (n->kind) {
  case INIT_EXPR:
    push(st, n->u.expr, item.ctx, (QualType){NULL, 0});
    break;
  case INIT_STRING:
    break;
  case INIT_UPDATE:
    if (!n->u.update.elided)
      pushInit(st, n->u.update.base, item.ctx, 1);
    pushInit(st, n->u.update.updater, item.ctx, 1);
    break;
  case INIT_ATOMIC:
    pushInit(st, n->u.atomic.value, item.ctx, 1);
    break;
  case INIT_LIST:
    if (n->u.list.overridden)
      pushInit(st, n->u.list.overridden, item.ctx, 1);
    for (uint64_t i = 0; i < Init_entryCount(n); ++i) {
      uint64_t first, last;
      const Init *slot = Init_entry(n, i, &first, &last);
      pushInit(st, slot, n->range.start, last - first + 1);
    }
    break;
  }
}

/// \param e A binary operator.
/// \return whether it is `&&` or `||`.
static bool isLogical(const Expr *e) {
  return e->kind == EXPR_BINARY &&
      (e->u.binary.op == EXPR_OP_LAND || e->u.binary.op == EXPR_OP_LOR);
}

/// Check the conversion of \p e to `_Bool` as an operand of `!`, `&&` or `||` (Clang's
/// CheckBoolLikeConversion() in C).
///
/// \param s The state.
/// \param e The operand.
/// \param ctx The operator.
static void checkBoolLike(Sema *s, const Expr *e, SMLoc ctx) {
  checkImplicitConversion(s, Sema_ignoreParenImpCasts(e), Sema_builtinType(s, TY_BOOL), ctx);
}

/// One step of Clang's AnalyzeImplicitConversions().
///
/// \param s The state.
/// \param st The stack of the expressions to check.
/// \param item The expression.
static void analyze(Sema *s, ConvStack *st, ConvItem item) {
  if (!item.e) {
    analyzeInit(s, st, item);
    return;
  }
  const Expr *orig = item.e;
  QualType t = item.to.type ? item.to : orig->type;
  const Expr *e = Sema_ignoreParenImpCasts(orig);
  SMLoc ctx = item.ctx;
  if (e->kind == EXPR_CONDITIONAL) {
    // Clang's CheckConditionalOperator(): the condition, then each operand converted to the
    // conditional's type. The condition of GNU `a ?: b` is its first operand too, checked once.
    push(st, e->u.conditional.rhs, ctx, t);
    if (e->u.conditional.omitted) {
      push(st, e->u.conditional.cond, ctx, t);
    } else {
      push(st, e->u.conditional.lhs, ctx, t);
      push(st, e->u.conditional.cond, e->loc, (QualType){NULL, 0});
    }
    if (QualType_kind(t) == TY_BOOL)
      Sema_warnCondition(s, e);
    return;
  }
  if (!item.lhsDone && !QualType_isSame(QualType_unqualified(e->type), QualType_unqualified(t)))
    checkImplicitConversion(s, e, t, ctx);
  switch (e->kind) {
  case EXPR_CAST:
    push(st, e->u.cast.operand, ctx, (QualType){NULL, 0});
    return;
  case EXPR_ASSIGN: {
    if (!item.lhsDone) {
      item.lhsDone = true;
      pushItem(st, item);
      push(st, e->u.assign.lhs, e->loc, (QualType){NULL, 0});
      return;
    }
    const RecordMember *bf =
        e->u.assign.op == EXPR_OP_ASSIGN ? Expr_sourceBitField(e->u.assign.lhs) : NULL;
    if (bf && checkBitFieldAssignment(s, bf, e->u.assign.rhs, e->loc)) {
      push(st, Sema_ignoreParenImpCasts(e->u.assign.rhs), e->loc, (QualType){NULL, 0});
      return;
    }
    push(st, e->u.assign.rhs, e->loc, (QualType){NULL, 0});
    return;
  }
  case EXPR_SIZEOF:
  case EXPR_ALIGNOF:
    return;
  default:
    break;
  }
  ctx = e->loc;
  switch (e->kind) {
  case EXPR_UNARY:
    push(st, e->u.unary.operand, ctx, (QualType){NULL, 0});
    if (e->u.unary.op == EXPR_OP_LNOT)
      checkBoolLike(s, e->u.unary.operand, ctx);
    break;
  case EXPR_BINARY: {
    bool land = e->u.binary.op == EXPR_OP_LAND;
    // A string literal operand of `&&` is the idiom `assert(x && "message")`.
    bool lhs = !(land && Sema_ignoreParenImpCasts(e->u.binary.lhs)->kind == EXPR_STRING_LITERAL);
    bool rhs = !(land && Sema_ignoreParenImpCasts(e->u.binary.rhs)->kind == EXPR_STRING_LITERAL);
    // Clang checks the operands of a comparison itself, in order; it puts those of the other
    // operators, subscripts and calls on its stack, and takes the last first.
    bool inOrder = ExprOp_isComparison(e->u.binary.op);
    if (inOrder) {
      Sema_checkConstantCompare(s, e);
      push(st, e->u.binary.rhs, ctx, (QualType){NULL, 0});
    }
    if (lhs)
      push(st, e->u.binary.lhs, ctx, (QualType){NULL, 0});
    if (rhs && !inOrder)
      push(st, e->u.binary.rhs, ctx, (QualType){NULL, 0});
    if (isLogical(e)) {
      if (lhs)
        checkBoolLike(s, e->u.binary.lhs, ctx);
      if (rhs)
        checkBoolLike(s, e->u.binary.rhs, ctx);
    }
    break;
  }
  case EXPR_SUBSCRIPT:
    push(st, e->u.subscript.lhs, ctx, (QualType){NULL, 0});
    push(st, e->u.subscript.rhs, ctx, (QualType){NULL, 0});
    break;
  case EXPR_CALL: {
    // An atomic operation has its operands in another order than its arguments.
    const Decl *builtin = Expr_builtinCallee(e);
    bool isAtomic = builtin && Sema_isAtomicOperation(builtin);
    unsigned count = e->u.call.argCount;
    push(st, e->u.call.callee, ctx, (QualType){NULL, 0});
    for (unsigned i = 0; i < count; ++i)
      push(
          st,
          e->u.call.args[isAtomic ? Sema_atomicOperandAt(count, i) : i],
          ctx,
          (QualType){NULL, 0});
    break;
  }
  case EXPR_MEMBER:
    push(st, e->u.member.base, ctx, (QualType){NULL, 0});
    break;
  case EXPR_GENERIC:
    // The selected association alone, as Clang's warnings see it.
    push(st, e->u.generic.assocs[e->u.generic.selected].expr, ctx, (QualType){NULL, 0});
    break;
  case EXPR_CHOOSE:
    push(st, e->u.choose.chooseLhs ? e->u.choose.lhs : e->u.choose.rhs, ctx, (QualType){NULL, 0});
    break;
  case EXPR_VA_ARG:
    push(st, e->u.vaArg.list, ctx, (QualType){NULL, 0});
    break;
  case EXPR_TRANSPARENT_UNION:
    push(st, e->u.unionArg.operand, ctx, (QualType){NULL, 0});
    break;
  case EXPR_COMPOUND_LITERAL:
    pushInit(st, e->u.compound.init, ctx, 1);
    break;
  case EXPR_OFFSETOF:
    for (unsigned i = 0; i < e->u.offsetOf.count; ++i) {
      if (e->u.offsetOf.comps[i].kind == OFFSETOF_ARRAY)
        push(st, e->u.offsetOf.comps[i].index, ctx, (QualType){NULL, 0});
    }
    break;
  default:
    break;
  }
}

/// Check the items of \p st to the last, and free it.
///
/// \param s The state.
/// \param st The stack.
static void runStack(Sema *s, ConvStack *st) {
  while (st->count) {
    ConvItem item = st->items[--st->count];
    analyze(s, st, item);
  }
  free(st->items);
  if (st->hasSeen)
    UintptrVoidTable_done(&st->seen);
}

void Sema_checkCompletedExpr(Sema *s, const Expr *e, SMLoc ctx) {
  if (!e || s->context.kind == EVAL_UNEVALUATED || Expr_hasFlag(e, EXPR_FLAG_VALUE_UNKNOWN))
    return;
  Sema_checkArrayAccess(s, e);
  ConvStack st = {NULL, 0, 0, {NULL, 0, 0, 0}, false};
  push(&st, e, ctx, (QualType){NULL, 0});
  runStack(s, &st);
  Sema_checkSequence(s, e);
}

void Sema_checkBitFieldInit(Sema *s, const RecordMember *bf, const Expr *value, SMLoc loc) {
  if (s->context.kind != EVAL_UNEVALUATED)
    checkBitFieldAssignment(s, bf, value, loc);
}

void Sema_checkCompletedInit(Sema *s, const Init *init, const InitList *list) {
  if (s->context.kind == EVAL_UNEVALUATED)
    return;
  ConvStack st = {NULL, 0, 0, {NULL, 0, 0, 0}, false};
  pushInit(&st, init, list->lbrace, 1);
  runStack(s, &st);
  Sema_checkSequenceInit(s, init, list);
  Sema_checkIntOverflowInit(s, init);
}

Expr *Sema_checkInitializer(Sema *s, QualType to, Expr *init, const AssignSite *site) {
  init = Sema_checkAssignment(s, to, init, site);
  if (init) {
    Sema_checkCompletedExpr(s, init, site->loc);
    if (s->context.kind != EVAL_UNEVALUATED && !Expr_hasFlag(init, EXPR_FLAG_VALUE_UNKNOWN))
      Sema_checkIntOverflow(s, init);
  }
  return init;
}
