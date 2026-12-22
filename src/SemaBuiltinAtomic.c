/// \file SemaBuiltinAtomic.c
/// The calls to the builtins of Clang's table whose type is checked apart (attribute `t`) that C
/// code meets: the GNU atomic builtins `__atomic_*`, the legacy `__sync_*` (each call made to
/// the builtin of its operand's size, as Clang makes it), the C11 `__c11_atomic_*`,
/// `__builtin_launder`, `__builtin_align_up`, `__builtin_align_down` and
/// `__builtin_is_aligned`: their numbers of arguments, the operands Clang requires and the
/// types of their results, with Clang 18's diagnostics. Any other such builtin whose type string
/// gives no type (`v.`) is an expression subc does not support yet.

#include "SemaExprInternal.h"
#include "SemaTag.h"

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
} CustomFamily;

/// What the object an atomic builtin's address argument points to may be.
typedef enum AtomicOperand {
  /// Any complete object type (Clang's "trivially-copyable type").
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
  /// The value: the type pointed to, unqualified.
  RESULT_VALUE,
  /// `void`.
  RESULT_VOID,
  /// `_Bool`.
  RESULT_BOOL,
} AtomicResult;

/// An operation of `__atomic_*`, `__sync_*` or `__c11_atomic_*`.
typedef struct AtomicOp {
  /// Its name without the family's prefix (and for `__sync_*` without the size).
  const char *name;
  /// Its number of arguments; for `__sync_*`, the least number.
  unsigned args;
  /// What the address argument may point to.
  AtomicOperand operand;
  /// Whether it modifies the object pointed to, which must then not be const.
  bool modifies;
  /// Its result.
  AtomicResult result;
} AtomicOp;

/// The operations of `__atomic_*`, as Clang 18 checks them (its SemaAtomicOpsOverloaded()).
static const AtomicOp kAtomicOps[] = {
    {"load_n", 2, OPERAND_INT_PTR, false, RESULT_VALUE},
    {"load", 3, OPERAND_ANY, false, RESULT_VOID},
    {"store_n", 3, OPERAND_INT_PTR, true, RESULT_VOID},
    {"store", 3, OPERAND_ANY, true, RESULT_VOID},
    {"exchange_n", 3, OPERAND_INT_PTR, true, RESULT_VALUE},
    {"exchange", 4, OPERAND_ANY, true, RESULT_VOID},
    {"compare_exchange_n", 6, OPERAND_INT_PTR, true, RESULT_BOOL},
    {"compare_exchange", 6, OPERAND_ANY, true, RESULT_BOOL},
    {"fetch_add", 3, OPERAND_INT_PTR_FLOAT, true, RESULT_VALUE},
    {"fetch_sub", 3, OPERAND_INT_PTR_FLOAT, true, RESULT_VALUE},
    {"add_fetch", 3, OPERAND_INT_PTR_FLOAT, true, RESULT_VALUE},
    {"sub_fetch", 3, OPERAND_INT_PTR_FLOAT, true, RESULT_VALUE},
    {"fetch_max", 3, OPERAND_INT_FLOAT, true, RESULT_VALUE},
    {"fetch_min", 3, OPERAND_INT_FLOAT, true, RESULT_VALUE},
    {"max_fetch", 3, OPERAND_INT_FLOAT, true, RESULT_VALUE},
    {"min_fetch", 3, OPERAND_INT_FLOAT, true, RESULT_VALUE},
    {"fetch_and", 3, OPERAND_INT, true, RESULT_VALUE},
    {"fetch_or", 3, OPERAND_INT, true, RESULT_VALUE},
    {"fetch_xor", 3, OPERAND_INT, true, RESULT_VALUE},
    {"fetch_nand", 3, OPERAND_INT, true, RESULT_VALUE},
    {"and_fetch", 3, OPERAND_INT, true, RESULT_VALUE},
    {"or_fetch", 3, OPERAND_INT, true, RESULT_VALUE},
    {"xor_fetch", 3, OPERAND_INT, true, RESULT_VALUE},
    {"nand_fetch", 3, OPERAND_INT, true, RESULT_VALUE},
};

/// The operations of `__sync_*`, as Clang 18 checks them (its SemaBuiltinAtomicOverloaded()):
/// the address argument points to an integer or a pointer, never const.
static const AtomicOp kSyncOps[] = {
    {"fetch_and_add", 2, OPERAND_INT_PTR, true, RESULT_VALUE},
    {"fetch_and_sub", 2, OPERAND_INT_PTR, true, RESULT_VALUE},
    {"fetch_and_or", 2, OPERAND_INT_PTR, true, RESULT_VALUE},
    {"fetch_and_and", 2, OPERAND_INT_PTR, true, RESULT_VALUE},
    {"fetch_and_xor", 2, OPERAND_INT_PTR, true, RESULT_VALUE},
    {"fetch_and_nand", 2, OPERAND_INT_PTR, true, RESULT_VALUE},
    {"add_and_fetch", 2, OPERAND_INT_PTR, true, RESULT_VALUE},
    {"sub_and_fetch", 2, OPERAND_INT_PTR, true, RESULT_VALUE},
    {"or_and_fetch", 2, OPERAND_INT_PTR, true, RESULT_VALUE},
    {"and_and_fetch", 2, OPERAND_INT_PTR, true, RESULT_VALUE},
    {"xor_and_fetch", 2, OPERAND_INT_PTR, true, RESULT_VALUE},
    {"nand_and_fetch", 2, OPERAND_INT_PTR, true, RESULT_VALUE},
    {"val_compare_and_swap", 3, OPERAND_INT_PTR, true, RESULT_VALUE},
    {"bool_compare_and_swap", 3, OPERAND_INT_PTR, true, RESULT_BOOL},
    {"lock_test_and_set", 2, OPERAND_INT_PTR, true, RESULT_VALUE},
    {"lock_release", 1, OPERAND_INT_PTR, true, RESULT_VOID},
    {"swap", 2, OPERAND_INT_PTR, true, RESULT_VALUE},
};

/// The operations of `__c11_atomic_*` whose type is checked apart. subc has no `_Atomic` type,
/// so only their numbers of arguments matter.
static const AtomicOp kC11Ops[] = {
    {"load", 2, OPERAND_ANY, false, RESULT_VALUE},
    {"store", 3, OPERAND_ANY, true, RESULT_VOID},
    {"init", 2, OPERAND_ANY, true, RESULT_VOID},
    {"exchange", 3, OPERAND_ANY, true, RESULT_VALUE},
    {"fetch_add", 3, OPERAND_ANY, true, RESULT_VALUE},
    {"fetch_sub", 3, OPERAND_ANY, true, RESULT_VALUE},
    {"fetch_and", 3, OPERAND_ANY, true, RESULT_VALUE},
    {"fetch_or", 3, OPERAND_ANY, true, RESULT_VALUE},
    {"fetch_xor", 3, OPERAND_ANY, true, RESULT_VALUE},
    {"fetch_nand", 3, OPERAND_ANY, true, RESULT_VALUE},
    {"fetch_max", 3, OPERAND_ANY, true, RESULT_VALUE},
    {"fetch_min", 3, OPERAND_ANY, true, RESULT_VALUE},
    {"compare_exchange_strong", 5, OPERAND_ANY, true, RESULT_BOOL},
    {"compare_exchange_weak", 5, OPERAND_ANY, true, RESULT_BOOL},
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
  return FAMILY_NONE;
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

/// \param s The state.
/// \param t A type.
/// \param operand What it may be.
/// \return whether it is.
static bool operandAllowed(Sema *s, QualType t, AtomicOperand operand) {
  bool isInt = QualType_isIntegerType(t), isPtr = QualType_kind(t) == TY_POINTER;
  switch (operand) {
  case OPERAND_ANY:
    return QualType_isComplete(t);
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

/// Check the address argument of an atomic builtin, converted, as Clang does, all at the callee:
/// another type than a pointer is `address argument to atomic builtin must be a pointer ('T'
/// invalid)`; a pointer to an object of the wrong kind `address argument to atomic operation
/// must be a pointer to integer ('T' invalid)` (`atomic builtin` for `__sync_*`); a pointer to
/// a const object that the operation modifies `address argument to atomic operation must be a
/// pointer to non-const type ('T' invalid)` (`atomic builtin cannot be const-qualified` for
/// `__sync_*`).
///
/// \param s The state.
/// \param family FAMILY_ATOMIC or FAMILY_SYNC.
/// \param op The operation.
/// \param ptr The address argument.
/// \param loc The callee.
/// \param value Receives the value type: the type pointed to, unqualified.
/// \return false after the error.
static bool checkAddress(
    Sema *s,
    CustomFamily family,
    const AtomicOp *op,
    const Expr *ptr,
    SMLoc loc,
    QualType *value) {
  if (QualType_kind(ptr->type) != TY_POINTER) {
    Sema_error(
        s, loc, "address argument to atomic builtin must be a pointer (%T invalid)", ptr->type);
    return false;
  }
  QualType pointee = Sema_pointee(s, ptr->type);
  bool sync = family == FAMILY_SYNC;
  if (!operandAllowed(s, pointee, op->operand)) {
    Sema_error(
        s,
        loc,
        "address argument to atomic %s must be a pointer to %s (%T invalid)",
        sync ? "builtin" : "operation",
        operandWords(op->operand),
        ptr->type);
    return false;
  }
  if (op->modifies && (QualType_quals(pointee) & QUAL_CONST)) {
    Sema_error(
        s,
        loc,
        sync ? "address argument to atomic builtin cannot be const-qualified (%T invalid)"
             : "address argument to atomic operation must be a pointer to non-const type (%T "
               "invalid)",
        ptr->type);
    return false;
  }
  *value = QualType_unqualified(pointee);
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

/// The type an argument of an `__atomic_*` call other than the address takes, as Clang's
/// BuildAtomicExpr() converts them: the value of a `_n` form or of `store`, `exchange` and the
/// arithmetic, the value type (`ptrdiff_t` for arithmetic on a pointer); the value of the other
/// forms, a pointer to it, or the address argument's type; the `weak` flag of
/// `compare_exchange`, `_Bool`; the memory orders, `int`.
///
/// \param s The state.
/// \param op The operation.
/// \param i The index of the argument, from 1.
/// \param value The value type.
/// \param address The type of the address argument.
/// \return the type.
static QualType
atomicArgType(Sema *s, const AtomicOp *op, unsigned i, QualType value, QualType address) {
  const char *name = op->name;
  size_t len = strlen(name);
  bool byValue = len > 2 && strcmp(name + len - 2, "_n") == 0;
  bool load = strncmp(name, "load", 4) == 0, store = strncmp(name, "store", 5) == 0;
  bool exchange = strncmp(name, "exchange", 8) == 0;
  bool cmpxchg = strncmp(name, "compare_exchange", 16) == 0;
  bool arithmetic = !load && !store && !exchange && !cmpxchg;
  // The values of each form: load_n none, load, store, exchange_n and the arithmetic one,
  // exchange two, compare_exchange three.
  unsigned values = load && byValue ? 0 : exchange && !byValue ? 2 : cmpxchg ? 3 : 1;
  QualType byVal = byValue ? value : address;
  if (i > values)
    return Sema_builtinType(s, TY_INT);
  if (i == 1) {
    if (arithmetic)
      return QualType_kind(value) == TY_POINTER
          ? Sema_targetIntType(s, TypeTable_target(s->types)->ptrdiffType)
          : value;
    if (store || (exchange && byValue))
      return byVal;
    return Sema_pointerTo(s, value);
  }
  if (i == 2)
    return byVal;
  return Sema_builtinType(s, TY_BOOL);
}

/// `__atomic_*`, `__sync_*` and `__c11_atomic_*`.
///
/// \param s The state.
/// \param family Its family.
/// \param op Its operation.
/// \param call The call.
/// \return false after an error.
static bool
checkAtomicCall(Sema *s, CustomFamily family, const AtomicOp *op, TypecheckedCall *call) {
  Expr **args = call->args;
  SMLoc loc = call->calleeRange.start;
  // Clang counts the operands of `__sync_*` once it has checked the address.
  if (!checkArgCount(s, call, family == FAMILY_SYNC ? 1 : op->args, family == FAMILY_SYNC))
    return false;
  for (unsigned i = 0; i < call->count; ++i) {
    args[i] = Sema_defaultConversion(s, args[i]);
    if (!args[i])
      return false;
  }
  if (family == FAMILY_C11) {
    if (QualType_kind(args[0]->type) != TY_POINTER) {
      Sema_error(
          s,
          loc,
          "address argument to atomic builtin must be a pointer (%T invalid)",
          args[0]->type);
    } else {
      // subc has no _Atomic type for a pointer to point to.
      Sema_error(
          s,
          loc,
          "address argument to atomic operation must be a pointer to _Atomic type (%T invalid)",
          args[0]->type);
    }
    return false;
  }
  QualType value;
  if (!checkAddress(s, family, op, args[0], loc, &value))
    return false;
  if (family == FAMILY_SYNC) {
    if (!checkArgCount(s, call, op->args, true))
      return false;
    // The values take the value type, as arguments do.
    for (unsigned i = 1; i < op->args; ++i) {
      AssignSite site = {ASSIGN_PASSING, args[i]->range.start, NULL, NULL};
      args[i] = Sema_checkAssignment(s, value, args[i], &site);
      if (!args[i])
        return false;
    }
    call->callTo = sizedSyncBuiltin(s, op, value, call->calleeRange);
  } else {
    for (unsigned i = 1; i < call->count; ++i) {
      AssignSite site = {ASSIGN_PASSING, args[i]->range.start, NULL, NULL};
      args[i] =
          Sema_checkAssignment(s, atomicArgType(s, op, i, value, args[0]->type), args[i], &site);
      if (!args[i])
        return false;
    }
  }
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
    Sema_error(s, loc, "incomplete type %T where a complete type is required", pointee);
    Sema_noteIncompleteType(s, pointee);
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
  case FAMILY_SYNC:
  case FAMILY_C11:
    if (op)
      return checkAtomicCall(s, family, op, call);
    break;
  case FAMILY_LAUNDER:
    return checkLaunder(s, call);
  case FAMILY_ALIGN:
    return checkAlign(s, strcmp(name, "__builtin_is_aligned") == 0, call);
  case FAMILY_NONE:
    break;
  }
  // Its type string gives no type, and subc does not check it: no placeholder type.
  Sema_reportUnsupportedExpr(s, call->calleeRange.start);
  return false;
}
