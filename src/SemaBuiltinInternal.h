#ifndef SEMABUILTININTERNAL_H
#define SEMABUILTININTERNAL_H

/// \file SemaBuiltinInternal.h
/// The builtin functions, for the files of sema that call, fold, declare or redeclare them:
/// SemaBuiltin.c (the ones sema folds or checks itself, by their BuiltinId), SemaBuiltinTable.c
/// (the table of Clang's builtins, and their declarations) and SemaBuiltinAtomic.c (the ones whose
/// type is checked apart). Not part of sema's interface; named `Sema_*` as it is (see Sema.h).

#include "SemaExpr.h"

/// The builtin functions whose calls sema folds or checks itself (see Sema_lookupBuiltin()); their
/// declarations carry the id (DeclExtra::builtinId).
typedef enum BuiltinId {
  /// Not a builtin.
  BUILTIN_NONE,
  /// `int __builtin_constant_p()`: whether its operand folds to a constant.
  BUILTIN_CONSTANT_P,
  /// `int __builtin_classify_type()`: GCC's class of its operand's type.
  BUILTIN_CLASSIFY_TYPE,
  /// `long __builtin_expect(long, long)` and `__builtin_expect_with_probability(long, long,
  /// double)`: the first argument, the only one evaluated.
  BUILTIN_EXPECT,
  /// `size_t __builtin_strlen(const char *)`.
  BUILTIN_STRLEN,
  /// `double __builtin_huge_val(void)`: infinity.
  BUILTIN_HUGE_VAL,
  /// `float __builtin_huge_valf(void)`.
  BUILTIN_HUGE_VALF,
  /// `long double __builtin_huge_vall(void)`.
  BUILTIN_HUGE_VALL,
  /// `double __builtin_inf(void)`.
  BUILTIN_INF,
  /// `float __builtin_inff(void)`.
  BUILTIN_INFF,
  /// `long double __builtin_infl(void)`.
  BUILTIN_INFL,
  /// `double __builtin_nan(const char *)`: a quiet NaN whose payload the string gives.
  BUILTIN_NAN,
  /// `float __builtin_nanf(const char *)`.
  BUILTIN_NANF,
  /// `long double __builtin_nanl(const char *)`.
  BUILTIN_NANL,
  /// `double __builtin_nans(const char *)`: a signaling NaN.
  BUILTIN_NANS,
  /// `float __builtin_nansf(const char *)`.
  BUILTIN_NANSF,
  /// `long double __builtin_nansl(const char *)`.
  BUILTIN_NANSL,
  /// `T __builtin_align_up(T, size_t)`: an integer rounded up to a multiple of a power of 2.
  BUILTIN_ALIGN_UP,
  /// `T __builtin_align_down(T, size_t)`: rounded down.
  BUILTIN_ALIGN_DOWN,
  /// `_Bool __builtin_is_aligned(T, size_t)`: whether an integer is a multiple of a power of 2.
  BUILTIN_IS_ALIGNED,
  /// `_Bool __c11_atomic_is_lock_free(size_t)`: whether objects of a size are lock-free.
  BUILTIN_C11_ATOMIC_IS_LOCK_FREE,
  /// `_Bool __atomic_is_lock_free(size_t, const volatile void *)`: whether an object of a size at
  /// an address is; like the other two, only its first argument is evaluated.
  BUILTIN_ATOMIC_IS_LOCK_FREE,
  /// `_Bool __atomic_always_lock_free(size_t, const volatile void *)`: false where the other two
  /// are not known.
  BUILTIN_ATOMIC_ALWAYS_LOCK_FREE,
  /// `int __builtin_clz(unsigned)`, `__builtin_clzl` and `__builtin_clzll`: the leading zero
  /// bits of a value other than 0.
  BUILTIN_CLZ,
  /// `__builtin_ctz`, `__builtin_ctzl`, `__builtin_ctzll`: the trailing zero bits of a value
  /// other than 0.
  BUILTIN_CTZ,
  /// `__builtin_popcount`, `__builtin_popcountl`, `__builtin_popcountll`: the bits set.
  BUILTIN_POPCOUNT,
  /// `__builtin_parity`, `__builtin_parityl`, `__builtin_parityll`: the bits set, modulo 2.
  BUILTIN_PARITY,
  /// `int __builtin_ffs(int)`, `__builtin_ffsl`, `__builtin_ffsll`: one plus the index of the
  /// lowest bit set, 0 for 0.
  BUILTIN_FFS,
  /// `int __builtin_clrsb(int)`, `__builtin_clrsbl`, `__builtin_clrsbll`: the leading bits
  /// equal to the sign bit, after it.
  BUILTIN_CLRSB,
  /// `int __builtin_eh_return_data_regno(int)`: the number of the register for one of the two
  /// values a handler of exceptions gets, the same as its argument on every target; -1 for
  /// another one.
  BUILTIN_EH_RETURN_DATA_REGNO,
  /// `__builtin_bswap16`, `__builtin_bswap32`, `__builtin_bswap64`: the bytes reversed.
  BUILTIN_BSWAP,
  /// `double __builtin_fabs(double)`, `__builtin_fabsf`, `__builtin_fabsl`.
  BUILTIN_FABS,
  /// `double __builtin_copysign(double, double)`, `__builtin_copysignf`, `__builtin_copysignl`.
  BUILTIN_COPYSIGN,
  /// `double __builtin_fmax(double, double)`, `__builtin_fmaxf`, `__builtin_fmaxl`.
  BUILTIN_FMAX,
  /// `double __builtin_fmin(double, double)`, `__builtin_fminf`, `__builtin_fminl`.
  BUILTIN_FMIN,
  /// `int __builtin_isnan(...)`: whether a floating value is a NaN.
  BUILTIN_ISNAN,
  /// `int __builtin_isinf(...)`: whether it is an infinity.
  BUILTIN_ISINF,
  /// `int __builtin_isfinite(...)`: whether it is neither an infinity nor a NaN.
  BUILTIN_ISFINITE,
  /// `int __builtin_isnormal(...)`: whether it is finite, not zero and not subnormal.
  BUILTIN_ISNORMAL,
  /// `int __builtin_isinf_sign(...)`: -1 for -infinity, 1 for +infinity, else 0.
  BUILTIN_ISINF_SIGN,
  /// `int __builtin_fpclassify(int, int, int, int, int, ...)`: the argument the class of the
  /// floating value (the sixth) selects, NaN, infinite, normal, subnormal or zero.
  BUILTIN_FPCLASSIFY,
  /// `int __builtin_isfpclass(...)`, `__builtin_issignaling`, `__builtin_issubnormal`,
  /// `__builtin_iszero`, `__builtin_signbit`: the other questions about a floating value; not
  /// folded.
  BUILTIN_FP_TEST,
  /// `int __builtin_strcmp(const char *, const char *)`.
  BUILTIN_STRCMP,
  /// `int __builtin_strncmp(const char *, const char *, size_t)`.
  BUILTIN_STRNCMP,
  /// `int __builtin_memcmp(const void *, const void *, size_t)`.
  BUILTIN_MEMCMP,
  /// `size_t __builtin_object_size(const void *, int)`, `__builtin_dynamic_object_size`: the bytes
  /// from an address to the end of its object.
  BUILTIN_OBJECT_SIZE,
  /// `void __builtin_va_start(va_list, ...)`, `__builtin_stdarg_start`.
  BUILTIN_VA_START,
  /// The number of ids.
  BUILTIN_COUNT,
} BuiltinId;

/// \param d A declaration (must not be NULL).
/// \return the builtin function it declares whose calls sema folds or checks, or BUILTIN_NONE.
BuiltinId Sema_builtinId(const Decl *d);

/// As in Clang, such a choice is an integer constant expression if it folds, whatever its operands
/// are (SemaBuiltin.c).
///
/// \param e A conditional operator (EXPR_CONDITIONAL).
/// \return whether its second operand is written and its condition is a call of
///   `__builtin_constant_p`, through parentheses, casts and selections.
bool Sema_isConstantPChoice(const Expr *e);

/// \param name The name of a builtin of the table.
/// \return the BuiltinId of that name, or BUILTIN_NONE (SemaBuiltin.c).
BuiltinId Sema_specialBuiltin(const char *name);

/// \param name A name.
/// \return its entry in the table of Clang's target-independent builtins (builtins.def), or -1
///   (SemaBuiltinTable.c).
int Sema_findBuiltin(const char *name);

/// \param name A name.
/// \return the header of the library function of that name whose type needs FILE, which Clang
///   declares only once FILE is (`fprintf`), or NULL (SemaBuiltinTable.c).
const char *Sema_builtinRequiredHeader(const char *name);

/// Give a function the marks that Clang gives the builtin it is (its AddKnownFunctionAttributes()):
/// Decl::isPure and Decl::isConst, by the letters of its entry, the target and the default
/// floating-point environment, in which nothing traps (`sqrt` sets `errno` on Linux, not on macOS)
/// (SemaBuiltinTable.c).
///
/// \param s The state.
/// \param d A function, declared by the program or by sema; it may be no builtin.
void Sema_addBuiltinMarks(Sema *s, Decl *d);

/// \param d A declaration (must not be NULL).
/// \return whether it is a builtin of the table that sema declared (SemaBuiltinTable.c).
bool Sema_isTableBuiltin(const Decl *d);

/// \param d A declaration (must not be NULL).
/// \return whether it is a library function of the table (`strlen`), which Clang declares like
///   any function, with its default error (SemaBuiltinTable.c).
bool Sema_isLibraryBuiltin(const Decl *d);

/// \param d A declaration (must not be NULL).
/// \return whether it is a builtin of the table that is not a library function
///   (`__builtin_abs`): its name must be called (SemaBuiltinTable.c).
bool Sema_builtinMustBeCalled(const Decl *d);

/// \param d A declaration (must not be NULL).
/// \return whether it is a builtin of the table that evaluates none of its arguments (attribute
///   `u`): `__builtin_constant_p`, `__builtin_object_size` (SemaBuiltinTable.c).
bool Sema_isUnevaluatedBuiltin(const Decl *d);

/// \param d A declaration (must not be NULL).
/// \return whether it is a builtin of the table whose type Clang checks apart (attribute `t`),
///   rather than against the type its type string gives (SemaBuiltinTable.c).
bool Sema_builtinChecksItsType(const Decl *d);

/// \param d A declaration (must not be NULL).
/// \return whether it is a builtin of the table whose type string gives no type, but a
///   placeholder for Clang's own checks (`v.`, `__atomic_load_n`) (SemaBuiltinTable.c).
bool Sema_builtinHasNoType(const Decl *d);

/// A call to a builtin whose type is checked apart (see Sema_checkTypecheckedBuiltinCall()).
typedef struct TypecheckedCall {
  /// Where the callee is written.
  SMRange calleeRange;
  /// Where the call starts: the callee, or the parentheses around it.
  SMLoc start;
  /// The arguments, not converted; converted in place.
  Expr **args;
  /// Their number.
  unsigned count;
  /// The `)`.
  SMLoc rparenLoc;
  /// Receives the type of the result.
  QualType result;
  /// Receives the builtin the call is made to instead (`__sync_fetch_and_add_4` for
  /// `__sync_fetch_and_add` of an `int *`), or NULL.
  Decl *callTo;
} TypecheckedCall;

/// \param d A declaration (must not be NULL).
/// \return whether it is a builtin whose calls Sema_checkTypecheckedBuiltinCall() checks: one
///   whose type Clang checks apart (see Sema_builtinChecksItsType()) that is atomic, `__sync_*`,
///   `__c11_atomic_*`, `__builtin_launder`, `__builtin_align_up`, `__builtin_align_down`,
///   `__builtin_is_aligned`, `__builtin_assume_aligned`, a comparison (`__builtin_isless`), an
///   operation with a check for overflow (`__builtin_add_overflow`), or that has no type (see
///   Sema_builtinHasNoType()) (SemaBuiltinAtomic.c).
bool Sema_isTypecheckedBuiltin(const Decl *d);

/// \param builtin A builtin (must not be NULL).
/// \return whether its calls are Clang's AtomicExpr, not a CallExpr: the operations of
///   `__c11_atomic_*` and `__atomic_*` on an object, whose type is checked apart; not `__sync_*`,
///   the fences, the builtins of flags nor the lock-free ones (SemaBuiltinAtomic.c).
bool Sema_isAtomicOperation(const Decl *builtin);

/// The order of the operands in Clang's AtomicExpr, which its walks go by: the address, the memory
/// order, the first value, the order after a failure, the second value, whether a comparison may
/// fail without a cause; `__c11_atomic_init` has no memory order (SemaBuiltinAtomic.c).
///
/// \param count The number of arguments of a call to an atomic operation (see
///   Sema_isAtomicOperation()).
/// \param place A place in that order, less than \p count.
/// \return the index of the argument there.
unsigned Sema_atomicOperandAt(unsigned count, unsigned place);

/// Check a call to a builtin whose type is checked apart (see Sema_isTypecheckedBuiltin()) as
/// Clang does, with its diagnostics, and give the type of its result: of `__atomic_*`,
/// `__sync_*` and `__c11_atomic_*`, the number of arguments, the address argument (the type it
/// points to, unqualified and not atomic, is the value type; a `__sync_*` call is made to the
/// builtin of the value's size), the values, converted as arguments are, and the memory orders; of
/// `__builtin_launder`, its pointer argument; of `__builtin_align_up` and
/// `__builtin_align_down`, the operand and the alignment (the operand's type, `_Bool` for
/// `__builtin_is_aligned`); of the comparisons, two floating values, converted to their common type
/// (`int`); of the operations with a check for overflow, two integers, not promoted, and the
/// address of an integer (`_Bool`). Any other is Clang's `expressions of this kind are not
/// supported yet` (see Sema_reportUnsupportedExpr()) at the callee (SemaBuiltinAtomic.c).
///
/// \param s The state.
/// \param builtin The builtin.
/// \param call The call.
/// \return false after an error.
bool Sema_checkTypecheckedBuiltinCall(Sema *s, const Decl *builtin, TypecheckedCall *call);

/// The declaration of the builtin function named \p id, if it is in the table of Clang's
/// target-independent builtins: made the first time, as Clang declares a builtin when its name is
/// first used, with the type Clang's type string gives it on the target, at the use, made
/// visible at file scope, also from an inner scope. A library function (`strlen`) is Clang's
/// default error `call to undeclared library function 'strlen' with type 'T'; ISO C99 and later
/// do not support implicit function declarations` with the note `include the header <string.h> or
/// explicitly provide a declaration for 'strlen'` (SemaBuiltinTable.c).
///
/// \param s The state.
/// \param id An identifier with no visible declaration.
/// \param range Where it is used.
/// \return the declaration, or NULL if \p id names no builtin function of the table.
Decl *Sema_lookupBuiltin(Sema *s, Ident *id, SMRange range);

/// Declare the builtin function named \p id where a new declaration of the name is, if it is not
/// yet (see Sema_lookupBuiltin()), without the error about a library function (SemaBuiltinTable.c).
///
/// \param s The state.
/// \param id An identifier with no visible declaration that has a linkage.
/// \param range Where it is declared.
/// \return the builtin's declaration, or NULL if \p id names no builtin function of the table.
Decl *Sema_declareBuiltin(Sema *s, Ident *id, SMRange range);

/// \param id An identifier (must not be NULL).
/// \return whether the table has a builtin function of that name (SemaBuiltinTable.c).
bool Sema_isBuiltinName(const Ident *id);

/// Report Clang's note `'f' is a builtin with type 'T'` (SemaBuiltinTable.c).
///
/// \param s The state.
/// \param name The builtin's name.
/// \param loc Where the note goes.
/// \param type The builtin's type.
void Sema_noteBuiltinType(Sema *s, const char *name, SMLoc loc, QualType type);

/// Report the declaration of a function that has the name of a builtin whose type is checked apart
/// (see Sema_builtinChecksItsType()), which no declaration can give, not even the builtin's own:
/// Clang's error `cannot redeclare builtin function 'f'`, with the note of Sema_noteBuiltinType()
/// where the builtin was first used or declared (SemaBuiltinTable.c).
///
/// \param s The state.
/// \param d The declaration.
/// \param builtin The builtin's declaration.
void Sema_errorBuiltinRedeclared(Sema *s, const Decl *d, const Decl *builtin);

/// \param s The state.
/// \param d A declaration of a function (must not be NULL).
/// \return whether it declares the builtin of its name (Clang's getBuiltinID()), not another
///   function: not a `static` or an `overloadable` one, nor one of another type
///   (SemaBuiltinTable.c).
bool Sema_declaresBuiltin(Sema *s, const Decl *d);

/// Check the first visible declaration of a function at file scope against the builtin of the
/// table of its name, which was not declared yet, as Clang does: a builtin whose type is checked
/// apart cannot be declared again (see Sema_errorBuiltinRedeclared()), but by a `static` function,
/// which hides it; another type for a library function is Clang's warning `incompatible
/// redeclaration of library function 'f'`, for another builtin the error `conflicting types for
/// 'f'`, each with the note of Sema_noteBuiltinType() at the declaration. One without a prototype
/// takes the builtin's (SemaBuiltinTable.c).
///
/// \param s The state.
/// \param d The declaration, a named function.
/// \return false after the error.
bool Sema_checkBuiltinRedeclaration(Sema *s, Decl *d);

/// Check the arguments of a call to a builtin function whose arguments are not checked against
/// a prototype (`__builtin_constant_p`, `__builtin_classify_type`): one argument, which takes
/// only its default conversion (see Sema_defaultConversion()) for `__builtin_constant_p` and
/// none for `__builtin_classify_type`, as in Clang; else Clang's `too few arguments to function
/// call, expected 1, have 0` at the `)`, `too many arguments to function call, expected 1, have
/// N` at the second argument.
///
/// \param s The state.
/// \param id The builtin.
/// \param callee The reference to it.
/// \param args The arguments, not converted; converted in place.
/// \param count Their number.
/// \param rparenLoc The `)`.
/// \return false after an error.
bool Sema_checkCustomBuiltinCall(
    Sema *s,
    BuiltinId id,
    const Expr *callee,
    Expr **args,
    unsigned count,
    SMLoc rparenLoc);

/// \param id A builtin whose arguments are checked apart (see Sema_checkCustomBuiltinCall()).
/// \return whether it is one.
bool Sema_isCustomBuiltin(BuiltinId id);

/// What a call does with an argument its function has no parameter for.
typedef enum VariadicPassing {
  /// The default argument promotions (C11 6.5.2.2p6).
  PASS_PROMOTED,
  /// The default conversions alone, no promotion: a `float` stays one.
  PASS_CONVERTED,
  /// Nothing: an lvalue stays one.
  PASS_AS_WRITTEN,
} VariadicPassing;

/// \param fn The function a call names, or NULL.
/// \return what a call to it does with the arguments that have no parameter, as in Clang: the
///   builtins that classify a floating value take the value itself, and `__builtin_va_start` its
///   last parameter, not the value of that; any other function has them promoted.
VariadicPassing Sema_variadicPassing(const Decl *fn);

/// Fold a call to a builtin function: `__builtin_constant_p` from its operand's folding (\p
/// operandFolds), `__builtin_classify_type` from its operand's type, `__builtin_strlen` of a
/// string literal, the floating constants (`__builtin_huge_val`, `__builtin_inf`,
/// `__builtin_nan` with an integer payload), `__builtin_align_up`, `__builtin_align_down` and
/// `__builtin_is_aligned` of an integer. The builtins the constant evaluator folds from the
/// values of their arguments are SemaConstBuiltin.c's (SemaConst_foldBuiltin()).
///
/// \param s The state.
/// \param e The call.
/// \param id Its builtin (not BUILTIN_NONE).
/// \param operandFolds For BUILTIN_CONSTANT_P, whether the operand folds.
/// \param args For the alignment builtins, the values of the two arguments, or NULL if one has
///   none.
/// \param out Receives the value, of the type of \p e.
/// \return whether the call has a value.
bool Sema_foldBuiltinCall(
    Sema *s,
    const Expr *e,
    BuiltinId id,
    bool operandFolds,
    const ConstValue *args,
    ConstValue *out);

#endif // SEMABUILTININTERNAL_H
