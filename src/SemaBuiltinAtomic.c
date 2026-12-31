/// \file SemaBuiltinAtomic.c
/// The calls to the builtins of Clang's table whose type is checked apart (attribute `t`) that C
/// code meets: the C11 atomic builtins `__c11_atomic_*`, of atomic objects, the GNU `__atomic_*`,
/// of ordinary ones, the legacy `__sync_*` (each call made to the builtin of its operand's size, as
/// Clang makes it), `__builtin_launder`, `__builtin_align_up`, `__builtin_align_down`,
/// `__builtin_is_aligned`, `__builtin_assume_aligned`, the comparisons of floating values
/// (`__builtin_isless`) and the arithmetic with a check for overflow (`__builtin_add_overflow`):
/// their numbers of arguments, the operands Clang requires, the conversions of the others and the
/// types of their results, with Clang 18's diagnostics. The object an atomic builtin works on is
/// given by its address, which no conversion reads. Any other such builtin whose type string gives
/// no type (`v.`) is an expression subc does not support yet.

#include "SemaBuiltinInternal.h"
#include "SemaExprInternal.h"
#include "SemaTag.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

/// The family of a builtin whose type is checked apart.
typedef enum CustomFamily {
  /// Not one of those checked here.
  FAMILY_NONE,
  /// `__atomic_*`.
  FAMILY_ATOMIC,
  /// `__sync_*`.
  FAMILY_SYNC,
  /// `__c11_atomic_*`.
  FAMILY_C11,
  /// `__builtin_launder`.
  FAMILY_LAUNDER,
  /// `__builtin_align_up`, `__builtin_align_down`, `__builtin_is_aligned`.
  FAMILY_ALIGN,
  /// `__builtin_assume_aligned`.
  FAMILY_ASSUME_ALIGNED,
  /// `__builtin_isgreater`, `__builtin_isgreaterequal`, `__builtin_isless`,
  /// `__builtin_islessequal`, `__builtin_islessgreater`, `__builtin_isunordered`.
  FAMILY_COMPARE,
  /// `__builtin_add_overflow`, `__builtin_sub_overflow`, `__builtin_mul_overflow`.
  FAMILY_OVERFLOW,
} CustomFamily;

/// What the object an atomic builtin's address argument points to may be.
typedef enum AtomicOperand {
  /// Any type: for `__atomic_*` a complete object type that is not atomic (Clang's
  /// "trivially-copyable type"), for `__c11_atomic_*` any atomic type.
  OPERAND_ANY,
  /// An integer or a pointer.
  OPERAND_INT_PTR,
  /// An integer, a pointer or a floating type the target supports.
  OPERAND_INT_PTR_FLOAT,
  /// An integer or a floating type the target supports.
  OPERAND_INT_FLOAT,
  /// An integer.
  OPERAND_INT,
} AtomicOperand;

/// The result of an atomic builtin.
typedef enum AtomicResult {
  /// The value: the type pointed to, unqualified and not atomic.
  RESULT_VALUE,
  /// `void`.
  RESULT_VOID,
  /// `_Bool`.
  RESULT_BOOL,
} AtomicResult;

/// An operation of `__c11_atomic_*`, `__atomic_*` or `__sync_*`.
typedef struct AtomicOp {
  /// Its name without the family's prefix (and for `__sync_*` without the size).
  const char *name;
  /// Its arguments after the address, a character each: the types they are converted to, as
  /// arguments to parameters.
  /// - `v`, the value type.
  /// - `d`, the operand of an addition: `ptrdiff_t` for a pointer, else the value type. The
  ///   `ptrdiff_t` counts elements for `__c11_atomic_*` and bytes for `__atomic_*` (see
  ///   Expr::u.call in Expr.h).
  /// - `p`, a pointer to the value type; not null.
  /// - `a`, the type of the address; not null.
  /// - `b`, `_Bool`.
  /// - a memory order, an `int`: `l`, of a load; `s`, of a store; `o`, of an operation that does
  ///   both; `S` and `F`, of the success and of the failure of a comparison.
  ///
  /// For `__sync_*`, whose calls may have more arguments, all `v`.
  const char *params;
  /// What the address argument may point to.
  AtomicOperand operand;
  /// Whether it modifies the object pointed to, which must then not be const.
  bool modifies;
  /// Its result.
  AtomicResult result;
} AtomicOp;

/// The operations of `__c11_atomic_*`, as Clang 18 checks them (its SemaAtomicOpsOverloaded()).
static const AtomicOp kC11Ops[] = {
    {"load", "l", OPERAND_ANY, false, RESULT_VALUE},
    {"store", "vs", OPERAND_ANY, true, RESULT_VOID},
    {"init", "v", OPERAND_ANY, true, RESULT_VOID},
    {"exchange", "vo", OPERAND_ANY, true, RESULT_VALUE},
    {"compare_exchange_strong", "pvSF", OPERAND_ANY, true, RESULT_BOOL},
    {"compare_exchange_weak", "pvSF", OPERAND_ANY, true, RESULT_BOOL},
    {"fetch_add", "do", OPERAND_INT_PTR_FLOAT, true, RESULT_VALUE},
    {"fetch_sub", "do", OPERAND_INT_PTR_FLOAT, true, RESULT_VALUE},
    {"fetch_max", "vo", OPERAND_INT_FLOAT, true, RESULT_VALUE},
    {"fetch_min", "vo", OPERAND_INT_FLOAT, true, RESULT_VALUE},
    {"fetch_and", "vo", OPERAND_INT, true, RESULT_VALUE},
    {"fetch_or", "vo", OPERAND_INT, true, RESULT_VALUE},
    {"fetch_xor", "vo", OPERAND_INT, true, RESULT_VALUE},
    {"fetch_nand", "vo", OPERAND_INT, true, RESULT_VALUE},
};

/// The operations of `__atomic_*`, as Clang 18 checks them (its SemaAtomicOpsOverloaded()).
static const AtomicOp kAtomicOps[] = {
    {"load_n", "l", OPERAND_INT_PTR, false, RESULT_VALUE},
    {"load", "pl", OPERAND_ANY, false, RESULT_VOID},
    {"store_n", "vs", OPERAND_INT_PTR, true, RESULT_VOID},
    {"store", "as", OPERAND_ANY, true, RESULT_VOID},
    {"exchange_n", "vo", OPERAND_INT_PTR, true, RESULT_VALUE},
    {"exchange", "pao", OPERAND_ANY, true, RESULT_VOID},
    {"compare_exchange_n", "pvbSF", OPERAND_INT_PTR, true, RESULT_BOOL},
    {"compare_exchange", "pabSF", OPERAND_ANY, true, RESULT_BOOL},
    {"fetch_add", "do", OPERAND_INT_PTR_FLOAT, true, RESULT_VALUE},
    {"fetch_sub", "do", OPERAND_INT_PTR_FLOAT, true, RESULT_VALUE},
    {"add_fetch", "do", OPERAND_INT_PTR_FLOAT, true, RESULT_VALUE},
    {"sub_fetch", "do", OPERAND_INT_PTR_FLOAT, true, RESULT_VALUE},
    {"fetch_max", "vo", OPERAND_INT_FLOAT, true, RESULT_VALUE},
    {"fetch_min", "vo", OPERAND_INT_FLOAT, true, RESULT_VALUE},
    {"max_fetch", "vo", OPERAND_INT_FLOAT, true, RESULT_VALUE},
    {"min_fetch", "vo", OPERAND_INT_FLOAT, true, RESULT_VALUE},
    {"fetch_and", "vo", OPERAND_INT, true, RESULT_VALUE},
    {"fetch_or", "vo", OPERAND_INT, true, RESULT_VALUE},
    {"fetch_xor", "vo", OPERAND_INT, true, RESULT_VALUE},
    {"fetch_nand", "vo", OPERAND_INT, true, RESULT_VALUE},
    {"and_fetch", "vo", OPERAND_INT, true, RESULT_VALUE},
    {"or_fetch", "vo", OPERAND_INT, true, RESULT_VALUE},
    {"xor_fetch", "vo", OPERAND_INT, true, RESULT_VALUE},
    {"nand_fetch", "vo", OPERAND_INT, true, RESULT_VALUE},
};

/// The operations of `__sync_*`, as Clang 18 checks them (its SemaBuiltinAtomicOverloaded()):
/// the address argument points to an integer or a pointer, never const.
static const AtomicOp kSyncOps[] = {
    {"fetch_and_add", "v", OPERAND_INT_PTR, true, RESULT_VALUE},
    {"fetch_and_sub", "v", OPERAND_INT_PTR, true, RESULT_VALUE},
    {"fetch_and_or", "v", OPERAND_INT_PTR, true, RESULT_VALUE},
    {"fetch_and_and", "v", OPERAND_INT_PTR, true, RESULT_VALUE},
    {"fetch_and_xor", "v", OPERAND_INT_PTR, true, RESULT_VALUE},
    {"fetch_and_nand", "v", OPERAND_INT_PTR, true, RESULT_VALUE},
    {"add_and_fetch", "v", OPERAND_INT_PTR, true, RESULT_VALUE},
    {"sub_and_fetch", "v", OPERAND_INT_PTR, true, RESULT_VALUE},
    {"or_and_fetch", "v", OPERAND_INT_PTR, true, RESULT_VALUE},
    {"and_and_fetch", "v", OPERAND_INT_PTR, true, RESULT_VALUE},
    {"xor_and_fetch", "v", OPERAND_INT_PTR, true, RESULT_VALUE},
    {"nand_and_fetch", "v", OPERAND_INT_PTR, true, RESULT_VALUE},
    {"val_compare_and_swap", "vv", OPERAND_INT_PTR, true, RESULT_VALUE},
    {"bool_compare_and_swap", "vv", OPERAND_INT_PTR, true, RESULT_BOOL},
    {"lock_test_and_set", "v", OPERAND_INT_PTR, true, RESULT_VALUE},
    {"lock_release", "", OPERAND_INT_PTR, true, RESULT_VOID},
    {"swap", "v", OPERAND_INT_PTR, true, RESULT_VALUE},
};

/// \param ops A table of operations.
/// \param count Its size.
/// \param name A name.
/// \param len The length of \p name.
/// \return the operation of that name, or NULL.
static const AtomicOp *findOp(const AtomicOp *ops, size_t count, const char *name, size_t len) {
  for (size_t i = 0; i < count; ++i) {
    if (strlen(ops[i].name) == len && memcmp(ops[i].name, name, len) == 0)
      return &ops[i];
  }
  return NULL;
}

/// The comparisons of two floating values that raise no exception for a quiet NaN.
static const char *const kCompareNames[] = {
    "__builtin_isgreater",
    "__builtin_isgreaterequal",
    "__builtin_isless",
    "__builtin_islessequal",
    "__builtin_islessgreater",
    "__builtin_isunordered",
};

/// The operations on two integers of any types that store the result and give whether it was too
/// large.
static const char *const kOverflowNames[] = {
    "__builtin_add_overflow",
    "__builtin_sub_overflow",
    "__builtin_mul_overflow",
};

/// \param name A name.
/// \param names Names.
/// \param count Their number.
/// \return whether \p name is one of them.
static bool isOneOf(const char *name, const char *const *names, size_t count) {
  for (size_t i = 0; i < count; ++i) {
    if (strcmp(names[i], name) == 0)
      return true;
  }
  return false;
}

/// \param name The name of a builtin.
/// \param op Receives its operation, for the atomic families; NULL if it is none of theirs.
/// \return its family.
static CustomFamily familyOf(const char *name, const AtomicOp **op) {
  *op = NULL;
  if (strncmp(name, "__atomic_", 9) == 0) {
    *op = findOp(kAtomicOps, COUNT_OF(kAtomicOps), name + 9, strlen(name + 9));
    return FAMILY_ATOMIC;
  }
  if (strncmp(name, "__sync_", 7) == 0) {
    // `__sync_fetch_and_add` and its sized forms, `__sync_fetch_and_add_4`.
    const char *rest = name + 7;
    *op = findOp(kSyncOps, COUNT_OF(kSyncOps), rest, strlen(rest));
    const char *underscore = strrchr(rest, '_');
    if (!*op && underscore)
      *op = findOp(kSyncOps, COUNT_OF(kSyncOps), rest, (size_t)(underscore - rest));
    return FAMILY_SYNC;
  }
  if (strncmp(name, "__c11_atomic_", 13) == 0) {
    *op = findOp(kC11Ops, COUNT_OF(kC11Ops), name + 13, strlen(name + 13));
    return FAMILY_C11;
  }
  if (strcmp(name, "__builtin_launder") == 0)
    return FAMILY_LAUNDER;
  if (strcmp(name, "__builtin_align_up") == 0 || strcmp(name, "__builtin_align_down") == 0 ||
      strcmp(name, "__builtin_is_aligned") == 0)
    return FAMILY_ALIGN;
  if (strcmp(name, "__builtin_assume_aligned") == 0)
    return FAMILY_ASSUME_ALIGNED;
  if (isOneOf(name, kCompareNames, COUNT_OF(kCompareNames)))
    return FAMILY_COMPARE;
  if (isOneOf(name, kOverflowNames, COUNT_OF(kOverflowNames)))
    return FAMILY_OVERFLOW;
  return FAMILY_NONE;
}

bool Sema_isAtomicOperation(const Decl *builtin) {
  const AtomicOp *op;
  CustomFamily family = familyOf(Decl_name(builtin), &op);
  return op && (family == FAMILY_C11 || family == FAMILY_ATOMIC);
}

unsigned Sema_atomicOperandAt(unsigned count, unsigned place) {
  // The number of arguments tells the forms apart. With two of them, the second one is the memory
  // order of a load, or the value of `__c11_atomic_init`.
  static const unsigned char kOrders[][6] = {
      [3] = {0, 2, 1},
      [4] = {0, 3, 1, 2},
      [5] = {0, 3, 1, 4, 2},
      [6] = {0, 4, 1, 5, 2, 3},
  };
  assert(place < count && count < COUNT_OF(kOrders));
  return count < 3 ? place : kOrders[count][place];
}

/// Check the number of arguments as Clang does: `too few arguments to function call, expected
/// N, have M` at the `)`, `too many arguments to function call, expected N, have M` at the first
/// argument too many; with \p atLeast, `expected at least N` and no upper bound.
///
/// \param s The state.
/// \param call The call.
/// \param expected The number expected.
/// \param atLeast Whether more are allowed.
/// \return false after the error.
static bool checkArgCount(Sema *s, const TypecheckedCall *call, unsigned expected, bool atLeast) {
  if (call->count < expected) {
    Sema_error(
        s,
        call->rparenLoc,
        "too few arguments to function call, expected %s%u, have %u",
        atLeast ? "at least " : "",
        expected,
        call->count);
    return false;
  }
  if (call->count > expected && !atLeast) {
    Sema_error(
        s,
        call->args[expected]->range.start,
        "too many arguments to function call, expected %u, have %u",
        expected,
        call->count);
    return false;
  }
  return true;
}

/// \param s The state.
/// \param t A type.
/// \return whether it is a floating type an atomic operation takes, as in Clang: a real or
///   complex floating type, but `long double` in the x87's format.
static bool isAtomicFloat(Sema *s, QualType t) {
  TypeKind k = QualType_kind(t);
  if (k == TY_COMPLEX)
    return QualType_isRealFloatingType(ComplexType_element(t));
  if (k == TY_LDOUBLE)
    return TypeTable_target(s->types)->longDoubleFormat != TARGET_FLOAT_X87_EXTENDED;
  return QualType_isRealFloatingType(t);
}

/// \param t A type.
/// \return whether it is a complete object type that is not atomic, nor an array of atomic
///   elements: what Clang calls a trivially-copyable type in C. A member may be atomic.
static bool isTriviallyCopyable(QualType t) {
  if (!QualType_isComplete(t))
    return false;
  while (QualType_kind(t) == TY_ARRAY)
    t = ArrayType_element(t);
  return QualType_kind(t) != TY_ATOMIC;
}

/// \param s The state.
/// \param t A type, not atomic.
/// \param operand What it may be.
/// \return whether it is (true for OPERAND_ANY, whose conditions are the family's).
static bool operandAllowed(Sema *s, QualType t, AtomicOperand operand) {
  bool isInt = QualType_isIntegerType(t), isPtr = QualType_kind(t) == TY_POINTER;
  switch (operand) {
  case OPERAND_ANY:
    return true;
  case OPERAND_INT_PTR:
    return isInt || isPtr;
  case OPERAND_INT_PTR_FLOAT:
    return isInt || isPtr || isAtomicFloat(s, t);
  case OPERAND_INT_FLOAT:
    return isInt || isAtomicFloat(s, t);
  case OPERAND_INT:
    return isInt;
  }
  return false;
}

/// \param operand What the object an address argument points to may be.
/// \return Clang's words for it.
static const char *operandWords(AtomicOperand operand) {
  switch (operand) {
  case OPERAND_ANY:
    return "a trivially-copyable type";
  case OPERAND_INT_PTR:
    return "integer or pointer";
  case OPERAND_INT_PTR_FLOAT:
    return "integer, pointer or supported floating point type";
  case OPERAND_INT_FLOAT:
    return "integer or supported floating point type";
  case OPERAND_INT:
    break;
  }
  return "integer";
}

/// Report the address argument of an atomic operation, at the callee: `address argument to atomic
/// operation must be a pointer to W ('T' invalid)`.
///
/// \param s The state.
/// \param loc The callee.
/// \param words What it must point to.
/// \param ptr The address argument, converted.
static void errorOperand(Sema *s, SMLoc loc, const char *words, const Expr *ptr) {
  Sema_error(
      s,
      loc,
      "address argument to atomic operation must be a pointer to %s (%T invalid)",
      words,
      ptr->type);
}

/// Convert the address argument of an atomic builtin, as Clang does before it looks at any other:
/// another type than a pointer is `address argument to atomic builtin must be a pointer ('T'
/// invalid)`, at the callee.
///
/// \param s The state.
/// \param call The call; its first argument is converted.
/// \param pointee Receives the type pointed to.
/// \return false after an error.
static bool convertAddress(Sema *s, TypecheckedCall *call, QualType *pointee) {
  Expr *ptr = call->args[0] = Sema_defaultConversion(s, call->args[0]);
  if (!ptr)
    return false;
  if (QualType_kind(ptr->type) != TY_POINTER) {
    Sema_error(
        s,
        call->calleeRange.start,
        "address argument to atomic builtin must be a pointer (%T invalid)",
        ptr->type);
    return false;
  }
  *pointee = Sema_pointee(s, ptr->type);
  return true;
}

/// Report a type that must be complete, at the start of the address argument: `incomplete type 'T'
/// where a complete type is required`, with the note of the type.
///
/// \param s The state.
/// \param ptr The address argument.
/// \param type The type.
static void errorIncomplete(Sema *s, const Expr *ptr, QualType type) {
  Sema_errorIncomplete(
      s, ptr->range.start, type, "incomplete type %T where a complete type is required", type);
}

/// Check what the address argument of `__c11_atomic_*` points to, as Clang does, with its errors at
/// the callee: an atomic type, not const if the operation modifies it, and that the operation
/// takes. A pointer an addition moves must point to a complete type. subc has atomic types of
/// incomplete types, which Clang refuses: no operation takes one.
///
/// \param s The state.
/// \param op The operation.
/// \param ptr The address argument, a pointer.
/// \param pointee What it points to.
/// \param loc The callee.
/// \return false after an error.
static bool
checkC11Operand(Sema *s, const AtomicOp *op, const Expr *ptr, QualType pointee, SMLoc loc) {
  if (QualType_kind(pointee) != TY_ATOMIC) {
    errorOperand(s, loc, "_Atomic type", ptr);
    return false;
  }
  if (op->modifies && (QualType_quals(pointee) & QUAL_CONST)) {
    errorOperand(s, loc, "non-const _Atomic type", ptr);
    return false;
  }
  QualType value = QualType_valueType(pointee);
  if (!operandAllowed(s, value, op->operand)) {
    char words[80];
    snprintf(words, sizeof(words), "atomic %s", operandWords(op->operand));
    errorOperand(s, loc, words, ptr);
    return false;
  }
  if (!QualType_isComplete(value)) {
    errorIncomplete(s, ptr, value);
    return false;
  }
  if (op->params[0] == 'd' && QualType_kind(value) == TY_POINTER) {
    QualType moved = Sema_pointee(s, value);
    if (QualType_kind(moved) != TY_FUNCTION && !QualType_isComplete(moved)) {
      errorIncomplete(s, ptr, moved);
      return false;
    }
  }
  return true;
}

/// Check what the address argument of `__atomic_*` points to, as Clang does, with its errors at the
/// callee: not a const object, or an array of them, if the operation modifies it, and a type that
/// the operation takes.
///
/// \param s The state.
/// \param op The operation.
/// \param ptr The address argument, a pointer.
/// \param pointee What it points to.
/// \param loc The callee.
/// \return false after the error.
static bool
checkGnuOperand(Sema *s, const AtomicOp *op, const Expr *ptr, QualType pointee, SMLoc loc) {
  if (op->modifies && QualType_hasElementQual(pointee, QUAL_CONST)) {
    errorOperand(s, loc, "non-const type", ptr);
    return false;
  }
  if (!operandAllowed(s, pointee, op->operand) ||
      (op->operand == OPERAND_ANY && !isTriviallyCopyable(pointee))) {
    errorOperand(s, loc, operandWords(op->operand), ptr);
    return false;
  }
  return true;
}

/// \param s The state.
/// \param op An operation.
/// \param value Its value type.
/// \return the type of its result.
static QualType resultType(Sema *s, const AtomicOp *op, QualType value) {
  switch (op->result) {
  case RESULT_VOID:
    return Sema_builtinType(s, TY_VOID);
  case RESULT_BOOL:
    return Sema_builtinType(s, TY_BOOL);
  case RESULT_VALUE:
    break;
  }
  return value;
}

/// The builtin a `__sync_*` call is made to: the one of its value's size, as Clang rewrites the
/// call (`__sync_fetch_and_add` of an `int *` calls `__sync_fetch_and_add_4`).
///
/// \param s The state.
/// \param op The operation.
/// \param value The value type, an integer or a pointer.
/// \param range Where the callee is written.
/// \return its declaration, or NULL if the table has none.
static Decl *sizedSyncBuiltin(Sema *s, const AtomicOp *op, QualType value, SMRange range) {
  char name[64];
  snprintf(name, sizeof(name), "__sync_%s_%u", op->name, (unsigned)QualType_sizeOf(value));
  const UniqString *str = StringTable_getString(s->strings, StringRef_fromCString(name));
  Ident *id = IdentTable_get(s->idents, str);
  Decl *d = Scope_lookup(id, NS_ORDINARY);
  if (d)
    return Sema_isTableBuiltin(d) ? d : NULL;
  return Sema_lookupBuiltin(s, id, range);
}

/// \param s The state.
/// \param param The character of a parameter (see AtomicOp::params).
/// \param value The value type.
/// \param address The type of the address argument.
/// \return its type.
static QualType paramType(Sema *s, char param, QualType value, QualType address) {
  switch (param) {
  case 'v':
    return value;
  case 'd':
    return QualType_kind(value) == TY_POINTER
        ? Sema_targetIntType(s, TypeTable_target(s->types)->ptrdiffType)
        : value;
  case 'p':
    return Sema_pointerTo(s, value);
  case 'a':
    return address;
  case 'b':
    return Sema_builtinType(s, TY_BOOL);
  default:
    return Sema_builtinType(s, TY_INT);
  }
}

/// Convert an argument of an atomic builtin to the type of its parameter, as a call does.
///
/// \param s The state.
/// \param arg The argument, converted in place.
/// \param type The type.
/// \return false after an error.
static bool convertArg(Sema *s, Expr **arg, QualType type) {
  AssignSite site = {ASSIGN_PASSING, (*arg)->range.start, NULL, NULL};
  *arg = Sema_checkAssignment(s, TypeTable_passedParam(s->types, type), *arg, &site);
  return *arg != NULL;
}

/// Warn, as Clang does, of a pointer argument whose object the operation reads or writes and that
/// folds to a null pointer: `null passed to a callee that requires a non-null argument`, at the
/// callee, in an evaluated call.
///
/// \param s The state.
/// \param arg The argument, not converted to the type of its parameter.
/// \param loc The callee.
static void checkNotNull(Sema *s, const Expr *arg, SMLoc loc) {
  if (Sema_mayRun(s) && Sema_foldsToFalse(s, arg))
    Sema_warnWhenRun(
        s, arg, loc, WARN_NONNULL, "null passed to a callee that requires a non-null argument");
}

/// The values of the memory orders, those of `__ATOMIC_RELAXED` and the other macros.
enum {
  ORDER_RELAXED,
  ORDER_CONSUME,
  ORDER_ACQUIRE,
  ORDER_RELEASE,
  ORDER_ACQ_REL,
  ORDER_SEQ_CST,
};

/// Warn, as Clang does, of a memory order that the operation cannot have, if it is an integer
/// constant expression (any other is judged when the program runs): `memory order argument to
/// atomic operation is invalid`, with `success` or `failure` before it for those of a comparison,
/// at the argument.
///
/// \param s The state.
/// \param param The character of its parameter (see AtomicOp::params).
/// \param arg The argument, converted.
static void checkOrder(Sema *s, char param, const Expr *arg) {
  ConstValue v;
  if (!Sema_isIntegerConstantExpr(s, arg, &v) || !ConstValue_isKnown(&v))
    return;
  Int128 order = ConstValue_int(&v);
  bool valid = Int128_ucmp(order, Int128_fromU64(ORDER_SEQ_CST)) <= 0;
  switch (param) {
  case 'l':
  case 'F':
    valid = valid && order.lo != ORDER_RELEASE && order.lo != ORDER_ACQ_REL;
    break;
  case 's':
    valid = valid && order.lo != ORDER_CONSUME && order.lo != ORDER_ACQUIRE &&
        order.lo != ORDER_ACQ_REL;
    break;
  default:
    break;
  }
  if (!valid) {
    Sema_warning(
        s,
        arg->range.start,
        WARN_ATOMIC_MEMORY_ORDERING,
        "%smemory order argument to atomic operation is invalid",
        param == 'S'       ? "success "
            : param == 'F' ? "failure "
                           : "");
  }
}

/// `__c11_atomic_*` and `__atomic_*`, as Clang's BuildAtomicExpr() checks them: the number of
/// arguments, the address, then each other argument in turn, then the memory orders.
///
/// \param s The state.
/// \param family FAMILY_C11 or FAMILY_ATOMIC.
/// \param op Its operation.
/// \param call The call.
/// \return false after an error.
static bool
checkAtomicCall(Sema *s, CustomFamily family, const AtomicOp *op, TypecheckedCall *call) {
  if (!checkArgCount(s, call, 1 + (unsigned)strlen(op->params), false))
    return false;
  QualType pointee;
  if (!convertAddress(s, call, &pointee))
    return false;
  Expr **args = call->args;
  SMLoc loc = call->calleeRange.start;
  if (family == FAMILY_C11 ? !checkC11Operand(s, op, args[0], pointee, loc)
                           : !checkGnuOperand(s, op, args[0], pointee, loc))
    return false;
  QualType value = QualType_valueType(pointee);
  checkNotNull(s, args[0], loc);
  for (unsigned i = 1; i < call->count; ++i) {
    char param = op->params[i - 1];
    if (param == 'p' || param == 'a')
      checkNotNull(s, args[i], loc);
    if (!convertArg(s, &args[i], paramType(s, param, value, args[0]->type)))
      return false;
  }
  for (unsigned i = 1; i < call->count; ++i) {
    char param = op->params[i - 1];
    if (strchr("lsoSF", param))
      checkOrder(s, param, args[i]);
  }
  call->result = resultType(s, op, value);
  return true;
}

/// `__sync_*`, as Clang's SemaBuiltinAtomicOverloaded() checks them: first that no argument is the
/// name of a builtin (see Sema_checkNotBuiltinName()), then the address, of an integer or a pointer
/// that is not const (`address argument to atomic builtin cannot be const-qualified`), then the
/// number of arguments, and each value in turn. More arguments may follow (GCC's list of the
/// variables that the barrier is about): they stay as written, not converted, so a name among them
/// is not read. `nand` has Clang's warning that GCC changed its meaning, at the `)`.
///
/// \param s The state.
/// \param op Its operation.
/// \param call The call; made to the builtin of the value's size.
/// \return false after an error.
static bool checkSyncCall(Sema *s, const AtomicOp *op, TypecheckedCall *call) {
  Expr **args = call->args;
  SMLoc loc = call->calleeRange.start;
  bool isBuiltinName = false;
  for (unsigned i = 0; i < call->count; ++i)
    isBuiltinName |= !Sema_checkNotBuiltinName(s, args[i]);
  if (isBuiltinName)
    return false;
  QualType pointee;
  if (!checkArgCount(s, call, 1, true) || !convertAddress(s, call, &pointee))
    return false;
  if (!operandAllowed(s, pointee, op->operand)) {
    Sema_error(
        s,
        loc,
        "address argument to atomic builtin must be a pointer to %s (%T invalid)",
        operandWords(op->operand),
        args[0]->type);
    return false;
  }
  if (QualType_quals(pointee) & QUAL_CONST) {
    Sema_error(
        s,
        loc,
        "address argument to atomic builtin cannot be const-qualified (%T invalid)",
        args[0]->type);
    return false;
  }
  unsigned values = (unsigned)strlen(op->params);
  if (!checkArgCount(s, call, 1 + values, true))
    return false;
  if (strstr(op->name, "nand")) {
    Sema_warning(
        s,
        call->rparenLoc,
        WARN_SYNC_FETCH_AND_NAND_SEMANTICS_CHANGED,
        "the semantics of this intrinsic changed with GCC version 4.4 - the newer semantics are "
        "provided here");
  }
  QualType value = QualType_unqualified(pointee);
  for (unsigned i = 1; i <= values; ++i) {
    if (!convertArg(s, &args[i], value))
      return false;
  }
  call->callTo = sizedSyncBuiltin(s, op, value, call->calleeRange);
  call->result = resultType(s, op, value);
  return true;
}

/// `__builtin_launder`, as Clang's SemaBuiltinLaunder() checks it: its argument, an array or a
/// function decayed, must be a pointer to a complete object type (`non-pointer argument to
/// '__builtin_launder' is not allowed`, `function pointer ...`, `void pointer ...`, `incomplete
/// type 'T' where a complete type is required`, at the callee); it is the type of the result.
///
/// \param s The state.
/// \param call The call.
/// \return false after an error.
static bool checkLaunder(Sema *s, TypecheckedCall *call) {
  if (!checkArgCount(s, call, 1, false))
    return false;
  QualType type = call->args[0]->type;
  TypeKind k = QualType_kind(type);
  if (k == TY_ARRAY)
    type = Sema_pointerTo(s, ArrayType_element(type));
  else if (k == TY_FUNCTION)
    type = Sema_pointerTo(s, type);
  const char *wrong = NULL;
  QualType pointee = type;
  if (QualType_kind(type) != TY_POINTER) {
    wrong = "non-pointer";
  } else {
    pointee = Sema_pointee(s, type);
    if (QualType_kind(pointee) == TY_FUNCTION)
      wrong = "function pointer";
    else if (QualType_kind(pointee) == TY_VOID)
      wrong = "void pointer";
  }
  SMLoc loc = call->calleeRange.start;
  if (wrong) {
    Sema_error(s, loc, "%s argument to '__builtin_launder' is not allowed", wrong);
    return false;
  }
  if (!QualType_isComplete(pointee)) {
    Sema_errorIncomplete(
        s, loc, pointee, "incomplete type %T where a complete type is required", pointee);
    return false;
  }
  call->args[0] = Sema_defaultConversion(s, call->args[0]);
  if (!call->args[0])
    return false;
  call->result = type;
  return true;
}

/// \param t A type.
/// \return whether `__builtin_align_up` takes it as an integer: an integer type but `_Bool` and
///   the enumerations.
static bool isAlignInteger(QualType t) {
  TypeKind k = QualType_kind(t);
  return QualType_isIntegerType(t) && k != TY_BOOL && k != TY_ENUM;
}

/// Check the alignment of `__builtin_align_up` and its siblings when it folds, as Clang does,
/// at the alignment (at its operator): `requested alignment must be 1 or greater`, `requested
/// alignment must be N or smaller` (N 2 to the width of the operand's type less one), `requested
/// alignment is not a power of 2`; Clang's warning `aligning a value to 1 byte is a no-op` (`the
/// result of checking whether a value is aligned to 1 byte is always true`) for 1.
///
/// \param s The state.
/// \param isAligned Whether the builtin is `__builtin_is_aligned`.
/// \param srcWidth The width in bits of the operand's type.
/// \param align The alignment, converted.
/// \return false after an error.
static bool checkAlignment(Sema *s, bool isAligned, unsigned srcWidth, const Expr *align) {
  ConstValue v;
  if (!Sema_foldConstant(s, align, &v))
    return true;
  Int128 a = ConstValue_int(&v);
  bool isUnsigned = TypeTable_isUnsignedKind(s->types, QualType_kind(ConstValue_type(&v)));
  SMLoc loc = align->loc;
  if (isUnsigned ? Int128_isZero(a) : Int128_scmp(a, Int128_fromU64(1)) < 0) {
    Sema_error(s, loc, "requested alignment must be 1 or greater");
    return false;
  }
  Int128 max = Int128_shl(Int128_fromU64(1), srcWidth - 1);
  if (Int128_ucmp(a, max) > 0) {
    char text[INT128_DECIMAL_SIZE];
    Int128_toDecimal(max, false, text);
    Sema_error(s, loc, "requested alignment must be %s or smaller", text);
    return false;
  }
  if (!Int128_isZero(Int128_and(a, Int128_sub(a, Int128_fromU64(1))))) {
    Sema_error(s, loc, "requested alignment is not a power of 2");
    return false;
  }
  if (Int128_ucmp(a, Int128_fromU64(1)) == 0) {
    Sema_warning(
        s,
        loc,
        WARN_ALIGNMENT_BUILTIN_USELESS,
        isAligned ? "the result of checking whether a value is aligned to 1 byte is always true"
                  : "aligning a value to 1 byte is a no-op");
  }
  return true;
}

/// `__builtin_align_up`, `__builtin_align_down` and `__builtin_is_aligned`, as Clang's
/// SemaBuiltinAlignment() checks them: the operand, an array decayed, must be an integer (not
/// `_Bool`, not an enumeration) or a pointer to an object (`operand of type 'T' where
/// arithmetic or pointer type is required`), the alignment an integer (`used type 'T' where
/// integer is required`), both at the argument (at its operator, as Clang puts them); the result
/// has the operand's type, qualifiers kept, or is `_Bool` for `__builtin_is_aligned`.
///
/// \param s The state.
/// \param isAligned Whether the builtin is `__builtin_is_aligned`.
/// \param call The call.
/// \return false after an error.
static bool checkAlign(Sema *s, bool isAligned, TypecheckedCall *call) {
  if (!checkArgCount(s, call, 2, false))
    return false;
  Expr **args = call->args;
  QualType src = args[0]->type;
  if (QualType_kind(src) == TY_ARRAY)
    src = Sema_pointerTo(s, ArrayType_element(src));
  bool isPtr = QualType_kind(src) == TY_POINTER;
  if ((!isPtr && !isAlignInteger(src)) ||
      (isPtr && QualType_kind(Sema_pointee(s, src)) == TY_FUNCTION)) {
    Sema_error(
        s, args[0]->loc, "operand of type %T where arithmetic or pointer type is required", src);
    return false;
  }
  if (!isAlignInteger(args[1]->type)) {
    Sema_error(s, args[1]->loc, "used type %T where integer is required", args[1]->type);
    return false;
  }
  for (unsigned i = 0; i < 2; ++i) {
    args[i] = Sema_defaultConversion(s, args[i]);
    if (!args[i])
      return false;
  }
  unsigned width =
      isPtr ? (unsigned)QualType_sizeOf(src) * 8 : TypeTable_intWidth(s->types, QualType_kind(src));
  if (!checkAlignment(s, isAligned, width, args[1]))
    return false;
  call->result = isAligned ? Sema_builtinType(s, TY_BOOL) : src;
  return true;
}

/// `__builtin_assume_aligned(pointer, alignment[, offset])`, as Clang's SemaBuiltinAssumeAligned()
/// checks it: the pointer must convert to `const void *`, but has only its default conversion; the
/// alignment, which has none, must be an integer constant expression (`argument to
/// '__builtin_assume_aligned' must be a constant integer`), a power of 2 (`requested alignment is
/// not a power of 2`), as the bits of its type (the least value of a signed one is), and one above
/// 2^32 is Clang's warning `requested alignment must be 4294967296 bytes or smaller; maximum
/// alignment assumed`, all where the call starts; the offset is converted to `size_t`.
///
/// \param s The state.
/// \param call The call.
/// \return false after an error.
static bool checkAssumeAligned(Sema *s, TypecheckedCall *call) {
  Expr **args = call->args;
  SMLoc loc = call->start;
  if (call->count < 2)
    return checkArgCount(s, call, 2, false);
  if (call->count > 3) {
    Sema_error(
        s,
        call->rparenLoc,
        "too many arguments to function call, expected at most 3, have %u",
        call->count);
    return false;
  }
  QualType voidType = Sema_builtinType(s, TY_VOID);
  Expr *pointer = Sema_defaultConversion(s, args[0]);
  if (!pointer)
    return false;
  // The conversion of the argument as it is written is made for its diagnostics alone.
  if (!convertArg(s, &args[0], Sema_pointerTo(s, QualType_withQuals(voidType, QUAL_CONST))))
    return false;
  args[0] = pointer;
  ConstValue v;
  switch (Sema_checkConstant(s, args[1], CONST_ATTRIBUTE_ARG, &v)) {
  case CONST_STATUS_ICE:
    break;
  case CONST_STATUS_UNKNOWN:
    return false;
  case CONST_STATUS_INVALID:
    // Of an integer type, its value is one this host cannot compute, which was reported.
    if (QualType_isIntegerType(args[1]->type))
      return false;
    // fall through
  default:
    Sema_error(s, loc, "argument to '__builtin_assume_aligned' must be a constant integer");
    return false;
  }
  Int128 align = ConstValue_int(&v), max = Int128_fromU64((uint64_t)1 << 32);
  Int128 bits = Int128_truncate(align, (unsigned)QualType_sizeOf(v.type) * 8, false);
  if (Int128_isZero(bits) ||
      !Int128_isZero(Int128_and(bits, Int128_sub(bits, Int128_fromU64(1))))) {
    Sema_error(s, loc, "requested alignment is not a power of 2");
    return false;
  }
  if (TypeTable_isSignedInteger(s->types, v.type) ? Int128_scmp(align, max) > 0
                                                  : Int128_ucmp(align, max) > 0) {
    Sema_warning(
        s,
        loc,
        WARN_BUILTIN_ASSUME_ALIGNED_ALIGNMENT,
        "requested alignment must be 4294967296 bytes or smaller; maximum alignment assumed");
  }
  if (call->count == 3 &&
      !convertArg(s, &args[2], Sema_targetIntType(s, TypeTable_target(s->types)->sizeType)))
    return false;
  call->result = Sema_pointerTo(s, voidType);
  return true;
}

/// A comparison of two floating values, as Clang's SemaBuiltinUnorderedCompare() checks it: the
/// arguments, after the usual arithmetic conversions, must be of a real floating type (`ordered
/// compare requires two args of floating point type ('T' and 'U')`, at the first one); the result
/// is an `int`.
///
/// \param s The state.
/// \param call The call.
/// \return false after an error.
static bool checkCompare(Sema *s, TypecheckedCall *call) {
  if (!checkArgCount(s, call, 2, false))
    return false;
  Expr **args = call->args;
  for (unsigned i = 0; i < 2; ++i) {
    args[i] = Sema_usualUnaryConversion(s, args[i]);
    if (!args[i])
      return false;
  }
  if (!QualType_isArithmeticType(args[0]->type) || !QualType_isArithmeticType(args[1]->type) ||
      !QualType_isRealFloatingType(Sema_usualArithmetic(s, &args[0], &args[1]))) {
    Sema_error(
        s,
        args[0]->range.start,
        "ordered compare requires two args of floating point type (%T and %T)",
        args[0]->type,
        args[1]->type);
    return false;
  }
  call->result = Sema_builtinType(s, TY_INT);
  return true;
}

/// An operation with a check for overflow, as Clang's SemaBuiltinOverflow() checks it: two operands
/// of any integer types, which are not promoted (`operand argument to overflow builtin must be an
/// integer type ('T' invalid)`), and the address of the result (`result argument to overflow
/// builtin must be a pointer to a non-const integer type ('T' invalid)`); its result is `_Bool`.
///
/// \param s The state.
/// \param call The call.
/// \return false after an error.
static bool checkOverflow(Sema *s, TypecheckedCall *call) {
  if (!checkArgCount(s, call, 3, false))
    return false;
  for (unsigned i = 0; i < 3; ++i) {
    Expr *arg = call->args[i] = Sema_defaultConversion(s, call->args[i]);
    if (!arg)
      return false;
    QualType t = arg->type;
    if (i < 2) {
      if (!QualType_isIntegerType(t)) {
        Sema_error(
            s,
            arg->range.start,
            "operand argument to overflow builtin must be an integer type (%T invalid)",
            t);
        return false;
      }
      continue;
    }
    if (QualType_kind(t) != TY_POINTER || !QualType_isIntegerType(PointerType_pointee(t)) ||
        (QualType_quals(PointerType_pointee(t)) & QUAL_CONST)) {
      Sema_error(
          s,
          arg->range.start,
          "result argument to overflow builtin must be a pointer to a non-const integer type (%T "
          "invalid)",
          t);
      return false;
    }
  }
  call->result = Sema_builtinType(s, TY_BOOL);
  return true;
}

bool Sema_isTypecheckedBuiltin(const Decl *d) {
  if (!Sema_builtinChecksItsType(d))
    return false;
  const AtomicOp *op;
  return familyOf(Decl_name(d), &op) != FAMILY_NONE || Sema_builtinHasNoType(d);
}

bool Sema_checkTypecheckedBuiltinCall(Sema *s, const Decl *builtin, TypecheckedCall *call) {
  const char *name = Decl_name(builtin);
  const AtomicOp *op;
  CustomFamily family = familyOf(name, &op);
  call->callTo = NULL;
  switch (family) {
  case FAMILY_ATOMIC:
  case FAMILY_C11:
    if (op)
      return checkAtomicCall(s, family, op, call);
    break;
  case FAMILY_SYNC:
    if (op)
      return checkSyncCall(s, op, call);
    break;
  case FAMILY_LAUNDER:
    return checkLaunder(s, call);
  case FAMILY_ALIGN:
    return checkAlign(s, strcmp(name, "__builtin_is_aligned") == 0, call);
  case FAMILY_ASSUME_ALIGNED:
    return checkAssumeAligned(s, call);
  case FAMILY_COMPARE:
    return checkCompare(s, call);
  case FAMILY_OVERFLOW:
    return checkOverflow(s, call);
  case FAMILY_NONE:
    break;
  }
  // Its type string gives no type, and subc does not check it: no placeholder type.
  Sema_reportUnsupportedExpr(s, call->calleeRange.start);
  return false;
}
