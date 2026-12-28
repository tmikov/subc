#ifndef SEMAEXPRINTERNAL_H
#define SEMAEXPRINTERNAL_H

/// \file SemaExprInternal.h
/// What the files of sema's expressions share (SemaExpr.c, SemaExprBinary.c, SemaExprCond.c,
/// SemaExprTrait.c, SemaExprRef.c, SemaExprCall.c, SemaOverload.c, SemaExprAssign.c,
/// SemaExprLvalue.c, SemaExprConv.c, SemaConvert.c, SemaTypo.c, SemaBuiltin.c, SemaBuiltinTable.c,
/// SemaBuiltinAtomic.c, SemaExprWarn.c, SemaRecovery.c, SemaConst.c): the conversions of operands,
/// the assignment conversion, the builtin functions, the warnings about operators, called as the
/// nodes are made, typo correction, and the folding they need. Not part of sema's interface; named
/// `Sema_*` as it is (see Sema.h).

#include "SemaExpr.h"

// ---------------------------------------------------------------------------------------------
// Builtin functions (SemaBuiltin.c)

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
  /// `int __builtin_strcmp(const char *, const char *)`.
  BUILTIN_STRCMP,
  /// `int __builtin_strncmp(const char *, const char *, size_t)`.
  BUILTIN_STRNCMP,
  /// `int __builtin_memcmp(const void *, const void *, size_t)`.
  BUILTIN_MEMCMP,
  /// The number of ids.
  BUILTIN_COUNT,
} BuiltinId;

/// \param d A declaration (must not be NULL).
/// \return the builtin function it declares whose calls sema folds or checks, or BUILTIN_NONE.
BuiltinId Sema_builtinId(const Decl *d);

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
/// floating-point environment, in which nothing traps (`sqrt` sets `errno` on Linux, not on
/// macOS), and Decl::noreturn for one sema declared itself (SemaBuiltinTable.c).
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
///   `__c11_atomic_*`, `__builtin_launder`, `__builtin_align_up`, `__builtin_align_down` or
///   `__builtin_is_aligned`, or that has no type (see Sema_builtinHasNoType())
///   (SemaBuiltinAtomic.c).
bool Sema_isTypecheckedBuiltin(const Decl *d);

/// \param builtin A builtin (must not be NULL).
/// \return whether it is of the families `__c11_atomic_*`, `__atomic_*` and `__sync_*`, the fences,
///   the builtins of flags and the lock-free ones included (SemaBuiltinAtomic.c).
bool Sema_isAtomicBuiltin(const Decl *builtin);

/// \param builtin A builtin (must not be NULL).
/// \return whether its calls are Clang's AtomicExpr, not a CallExpr: the operations of
///   `__c11_atomic_*` and `__atomic_*` on an object, whose type is checked apart; not `__sync_*`,
///   the fences, the builtins of flags nor the lock-free ones (SemaBuiltinAtomic.c).
bool Sema_isAtomicOperation(const Decl *builtin);

/// Check a call to a builtin whose type is checked apart (see Sema_isTypecheckedBuiltin()) as
/// Clang does, with its diagnostics, and give the type of its result: of `__atomic_*`,
/// `__sync_*` and `__c11_atomic_*`, the number of arguments, the address argument (the type it
/// points to, unqualified and not atomic, is the value type; a `__sync_*` call is made to the
/// builtin of the value's size), the values, converted as arguments are, and the memory orders; of
/// `__builtin_launder`, its pointer argument; of `__builtin_align_up` and
/// `__builtin_align_down`, the operand and the alignment (the operand's type, `_Bool` for
/// `__builtin_is_aligned`). Any other is Clang's `expressions of this kind are not supported yet`
/// (see Sema_reportUnsupportedExpr()) at the callee (SemaBuiltinAtomic.c).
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

// ---------------------------------------------------------------------------------------------
// Conversions (SemaConvert.c)

/// Convert \p e to \p to with an implicit conversion node of kind \p kind (Clang's
/// ImpCastExprToType()): none if \p e has that type already, typedefs aside, and the
/// conversion is not one of the kinds that change the value category or decay.
///
/// \param s The state.
/// \param e An expression (must not be NULL).
/// \param to The type.
/// \param kind What the conversion does.
/// \return \p e, or its conversion.
Expr *Sema_implicitCast(Sema *s, Expr *e, QualType to, CastKind kind);

/// The implicit conversion of \p e to the type of an object it is stored in: to \p to, or for an
/// atomic type first to the type it holds, with \p kind, then to the atomic type. A conversion that
/// only adds qualifiers to what a pointer points to (CAST_NOOP) is, as in Clang, the last one
/// alone.
///
/// \param s The state.
/// \param e A value (must not be NULL).
/// \param to The type of the object, unqualified.
/// \param kind What the conversion to the type of the value does.
/// \return \p e, or its conversion.
Expr *Sema_implicitStore(Sema *s, Expr *e, QualType to, CastKind kind);

/// The conversions every operand takes where its value is used (Clang's
/// DefaultFunctionArrayLvalueConversion()): a function designator to a pointer to the function,
/// an array to a pointer to its first element, the value of an lvalue (its qualifiers
/// dropped). A value of atomic type, read from an atomic object or a member of a value, is then
/// converted to the type it holds (an lvalue of type `_Atomic void`, of which nothing can be
/// read, to `void`): no converted operand has an atomic type. A reference to an overload set is
/// Clang's error `reference to overloaded function could not be resolved; did you mean to call it?`
/// with a note at each candidate, a builtin function not called `builtin functions must be directly
/// called`. An operand whose type depends on an error (see Expr_isUnchecked()) is converted by the
/// type it shows, and is then checked, as in Clang; it stays unchecked if it shows none or needs no
/// conversion (an atomic value that is not read from an lvalue has none).
///
/// \param s The state.
/// \param e An expression, or NULL.
/// \return the converted expression, or NULL (for NULL, or after the error).
Expr *Sema_defaultConversion(Sema *s, Expr *e);

/// Convert the value of an expression that nothing uses, as Clang's IgnoredValueConversions() does
/// in C: a function designator decays, an lvalue is read (one of an incomplete enumeration type
/// becomes `void`), its type must be complete; any other value stays as it is.
///
/// \param s The state.
/// \param e The expression.
/// \return its value, or NULL after an error that leaves none (a builtin function not called).
Expr *Sema_unusedValue(Sema *s, Expr *e);

/// The default conversions of Sema_defaultConversion(), then the integer promotions of an
/// operand of integer type, a bit-field promoted as Clang promotes it (Clang's
/// UsualUnaryConversions()).
///
/// \param s The state.
/// \param e An expression, or NULL.
/// \return the converted expression, or NULL.
Expr *Sema_usualUnaryConversion(Sema *s, Expr *e);

/// The usual arithmetic conversions of two operands converted by Sema_usualUnaryConversion()
/// (C11 6.3.1.8): each converted to the common type, but a real floating operand whose other
/// operand is complex floating to the element type of the common type, as Clang does.
///
/// \param s The state.
/// \param lhs The left operand, of arithmetic type, replaced by its conversion.
/// \param rhs The right operand, of arithmetic type, replaced by its conversion.
/// \return the common type.
QualType Sema_usualArithmetic(Sema *s, Expr **lhs, Expr **rhs);

/// Convert a scalar value to a scalar type (Clang's PrepareScalarCast()): gives the kind of the
/// conversion and, where Clang makes two (an integer to a complex floating type), converts
/// \p e to the intermediate type first.
///
/// \param s The state.
/// \param e A converted operand of scalar type (see Sema_defaultConversion()), replaced by its
///   intermediate conversion if one is needed.
/// \param to A scalar type: arithmetic, a pointer or a block pointer.
/// \return the kind of the conversion to \p to.
CastKind Sema_prepareScalarCast(Sema *s, Expr **e, QualType to);

/// Convert \p e implicitly to the scalar type \p to, unless it has that type (see
/// Sema_prepareScalarCast()).
///
/// \param s The state.
/// \param e The operand, an rvalue of scalar type, replaced by its conversion.
/// \param to A scalar type: arithmetic, a pointer or a block pointer.
void Sema_convertScalar(Sema *s, Expr **e, QualType to);

/// \param a A pointer type.
/// \param b A pointer type.
/// \return whether they are the same but for the qualifiers at each level of pointers and arrays
///   (Clang's hasCvrSimilarType() and hasSimilarType()).
bool Sema_cvrSimilar(QualType a, QualType b);

/// What kind of null pointer constant an expression is (Clang's NullPointerConstantKind).
typedef enum NullPointerKind {
  /// Not a null pointer constant.
  NULL_POINTER_NONE,
  /// An integer constant expression of value 0 that is not an integer literal: `'\0'`, `1 - 1`,
  /// `(char)0`, which Clang's `-Wnon-literal-null-conversion` reports where it becomes a pointer.
  NULL_POINTER_ZERO_EXPRESSION,
  /// The integer literal 0 (`0`, `0L`, `0u`), under parentheses or a cast to `void *`.
  NULL_POINTER_ZERO_LITERAL,
} NullPointerKind;

/// \param s The state.
/// \param e An expression (must not be NULL).
/// \return what kind of null pointer constant (C11 6.3.2.3p3) it is, as Clang's
///   isNullPointerConstant() decides it: an integer constant expression of value 0, or one cast to
///   an unqualified `void *`, looked for through parentheses, implicit conversions and the
///   operand `_Generic` and `__builtin_choose_expr` select (`(void *)(void *)0` is not one).
NullPointerKind Sema_nullPointerKind(Sema *s, const Expr *e);

/// \param s The state.
/// \param e An expression (must not be NULL).
/// \return whether it is a null pointer constant (see Sema_nullPointerKind()).
bool Sema_isNullPointerConstant(Sema *s, const Expr *e);

/// \param t A type.
/// \return whether it is a scalar type: arithmetic, a pointer or a block pointer.
bool Sema_isScalarType(QualType t);

/// \param s The state.
/// \param t A type.
/// \return the pointer to \p t.
QualType Sema_pointerTo(Sema *s, QualType t);

/// \param s The state.
/// \param t A pointer type.
/// \return the type it points to, its sugar kept.
QualType Sema_pointee(Sema *s, QualType t);

// ---------------------------------------------------------------------------------------------
// The assignment conversion (SemaExprAssign.c)

/// What the assignment conversion makes of a value of a type converted to another (Clang's
/// AssignConvertType in C).
typedef enum AssignResult {
  /// Allowed, silently (Clang's Compatible).
  ASSIGN_COMPATIBLE,
  /// A pointer to an integer: `incompatible pointer to integer conversion ...`, an error by
  /// default.
  ASSIGN_POINTER_TO_INT,
  /// An integer to a pointer: `incompatible integer to pointer conversion ...`, an error by
  /// default.
  ASSIGN_INT_TO_POINTER,
  /// A pointer to a function to and from `void *`: `... converts between void pointer and
  /// function pointer` with `-pedantic`.
  ASSIGN_FUNCTION_VOID_POINTER,
  /// Pointers to incompatible object types: `incompatible pointer types ...`.
  ASSIGN_INCOMPATIBLE_POINTER,
  /// Pointers to incompatible function types: `incompatible function pointer types ...`, an
  /// error by default.
  ASSIGN_INCOMPATIBLE_FUNCTION_POINTER,
  /// Pointers to integer types that differ in their sign: `... converts between pointers to
  /// integer types with different sign`.
  ASSIGN_INCOMPATIBLE_POINTER_SIGN,
  /// A pointer to a type with qualifiers the target's lacks: `... discards qualifiers`.
  ASSIGN_DISCARDS_QUALIFIERS,
  /// Pointers to pointers that differ in their qualifiers at a deeper level: `... discards
  /// qualifiers in nested pointer types`.
  ASSIGN_NESTED_QUALIFIERS,
  /// An integer that is not a null pointer constant to a block pointer: `invalid block pointer
  /// conversion ...`, an error.
  ASSIGN_INT_TO_BLOCK_POINTER,
  /// Block pointers of incompatible function types: `incompatible block pointer types ...`, an
  /// error.
  ASSIGN_INCOMPATIBLE_BLOCK_POINTER,
  /// Anything else: `... incompatible type ...`, an error.
  ASSIGN_INCOMPATIBLE,
} AssignResult;

/// Where an assignment conversion is, which decides its texts.
typedef enum AssignContext {
  /// The right operand of `=` (or of a compound assignment): `assigning to 'T' from 'U'`.
  ASSIGN_ASSIGNING,
  /// An argument to its parameter: `passing 'U' to parameter of type 'T'`, the argument's type
  /// first.
  ASSIGN_PASSING,
  /// An initializer: `initializing 'T' with an expression of type 'U'`.
  ASSIGN_INITIALIZING,
  /// The value of `return`: `returning 'U' from a function with result type 'T'`, the value's type
  /// first.
  ASSIGN_RETURNING,
} AssignContext;

/// An assignment conversion's place and what its diagnostics need.
typedef struct AssignSite {
  /// Where it is.
  AssignContext context;
  /// Where its diagnostic goes: the `=` of an assignment, the start of an argument or of a returned
  /// value, the name of the object an initializer initializes.
  SMLoc loc;
  /// ASSIGN_PASSING: where the note `passing argument to parameter 'x' here` goes; NULL for
  /// none (a call through a pointer).
  SMLoc paramLoc;
  /// ASSIGN_PASSING: the parameter's name, or NULL for `passing argument to parameter here`.
  const char *paramName;
} AssignSite;

/// The constraints of the assignment conversion of a value of type \p from to type \p to,
/// without a diagnostic and without the null pointer constants (Clang's
/// CheckAssignmentConstraints()): arithmetic types, pointers (Clang's
/// checkPointerTypesForAssignment()), block pointers (see QualType_blockAssignment()),
/// integers and pointers, compatible structures and unions. Top-level qualifiers are ignored.
///
/// \param s The state.
/// \param to The type converted to.
/// \param from The type of the value, after its lvalue conversion and decay.
/// \param kind Receives the kind of the conversion, when it is not ASSIGN_INCOMPATIBLE and not
///   between arithmetic types (see Sema_prepareScalarCast()).
/// \return the result.
AssignResult Sema_assignmentConstraints(Sema *s, QualType to, QualType from, CastKind *kind);

/// The assignment conversion of \p from to \p to (C11 6.5.16.1), of an initializer, the right
/// operand of `=`, an argument or a returned value, as Clang's CheckSingleAssignmentConstraints()
/// and DiagnoseAssignmentResult() have it: the value's default conversions (a reference to an
/// overload set is the member the target type selects, see the note), a null pointer constant
/// to any pointer (`-Wnon-literal-null-conversion` for one that is not a literal 0), an
/// argument to a transparent union (the first member that takes it), then the constraints (see
/// Sema_assignmentConstraints()) with Clang's diagnostics: errors, errors by default (an integer
/// to and from a pointer, incompatible function pointers), warnings (incompatible object
/// pointers, discarded qualifiers, pointer sign), with Clang's suggestion (`; dereference with
/// *`) and, for an argument, the note at its parameter. The source type in the texts is that of
/// \p from as written (an array before its decay).
///
/// \param s The state.
/// \param to The type converted to (its qualifiers appear in the texts).
/// \param from The value, not converted (must not be NULL).
/// \param site Where the conversion is.
/// \return the value converted to the unqualified \p to, or NULL after an error.
Expr *Sema_checkAssignment(Sema *s, QualType to, Expr *from, const AssignSite *site);

/// Check that \p e may be assigned to, as Clang's CheckForModifiableLvalue() does for `=`, the
/// compound assignments, `++` and `--`: a function is `non-object type 'T' is not assignable`, a
/// value `expression is not assignable` (a cast of an lvalue `assignment to cast is illegal,
/// lvalue casts are not supported`, at the cast), an object of a const-qualified type `cannot
/// assign to variable 'x' with const-qualified type 'const int'` (or the member's, or `read-only
/// variable is not assignable`), with a note at the declaration; an array `array type 'T' is not
/// assignable`, `void` or an incomplete type `incomplete type 'T' is not assignable`, a structure
/// or union with a const-qualified member `cannot assign to variable 's' with const-qualified
/// data member 'c'`, with a note at each such member.
///
/// \param s The state.
/// \param e The operand, not converted.
/// \param opLoc The operator, where the errors go.
/// \return false after the error.
bool Sema_checkModifiableLvalue(Sema *s, const Expr *e, SMLoc opLoc);

/// \param s The state.
/// \param arg An argument, converted.
/// \param from Its type.
/// \param to A parameter's type it does not convert to.
/// \return the suggestion that ends Clang's note about a candidate the argument does not suit:
///   `; dereference the argument with *`, `; take the address of the argument with &`, `; remove
///   *`, `; remove &`, or "".
const char *Sema_argumentFixText(Sema *s, const Expr *arg, QualType from, QualType to);

/// Report a diagnostic with notes, which go with it: dropped with it when it is a warning that is
/// dropped.
///
/// \param s The state.
/// \param id The warning, or WARN_NONE for an error.
/// \param loc Where it goes.
/// \param message Its text.
/// \param notes The notes (may be NULL if \p count is 0).
/// \param count Their number.
void Sema_reportWithNotes(
    Sema *s,
    WarningID id,
    SMLoc loc,
    const char *message,
    const DiagnosticInfo *notes,
    unsigned count);

// ---------------------------------------------------------------------------------------------
// Warnings about the values of evaluated expressions (SemaExprConv.c)

/// \param s The state.
/// \return whether the warnings about what operators do when they run are asked for where the
/// parser
///   is: it is evaluated there, or may be when it is built again (see SemaContext.h).
///   Sema_warnWhenRun() alone may give them.
bool Sema_mayRun(const Sema *s);

/// \param s The state.
/// \return whether a reference where the parser is uses what it names, as Clang's evaluation
///   contexts decide it: not in the operand of `sizeof`, `_Alignof` or `typeof`, nor in the
///   controlling expression of `_Generic`; but in the bound of an array anywhere, in those too, and
///   in every association of `_Generic` and operand of `__builtin_choose_expr`, selected or not.
bool Sema_isUse(const Sema *s);

/// A reference to an object or a function where the parser is, once it is known which one of an
/// overload set it is (Clang's DiagnoseUseOfDecl() and MarkAnyDeclReferenced()): it is used
/// (Decl::used) if Sema_isUse(), or once the operand it is in turns out to run; in an inline
/// function with external linkage, one with internal linkage is `static function 'g' is used in an
/// inline function with external linkage`, with the notes `use 'static' to give inline function 'f'
/// internal linkage` and `'g' declared here`, evaluated or not (SemaUse.c). Nothing for a
/// declaration of another kind.
///
/// \param s The state.
/// \param d The declaration.
/// \param loc Where it is named.
void Sema_useDecl(Sema *s, Decl *d, SMLoc loc);

/// Keep a use for when the operand the parser is in is built again (SemaWaiting.c):
/// Sema_useAgain() is called for it then.
///
/// \param s The state, in such an operand (see EvalContext::again).
/// \param d The declaration.
/// \param loc Where it is named.
void Sema_pushUse(Sema *s, Decl *d, SMLoc loc);

/// What Sema_useDecl() does of a reference, when the operand it is in is built again.
///
/// \param s The state.
/// \param d The declaration.
/// \param loc Where it is named.
/// \param evaluated Whether it is evaluated then.
void Sema_useAgain(Sema *s, Decl *d, SMLoc loc, bool evaluated);

/// \param s The state.
/// \param d A function.
/// \return whether it is a builtin, declared by sema or by the program (Clang's getBuiltinID())
///   (SemaBuiltinTable.c).
bool Sema_isBuiltinFunction(Sema *s, const Decl *d);

/// \param s The state.
/// \param d A function (must not be NULL).
/// \return whether it is a builtin that is no library function, such as `__builtin_abs`, which no
///   file can define (SemaBuiltinTable.c).
bool Sema_isBuiltinAlone(Sema *s, const Decl *d);

// ---------------------------------------------------------------------------------------------
// Warnings that wait for the end of the function (SemaWaiting.c)

/// Append to \p out the text of \p format with its arguments (see Sema_error()) (Sema.c).
///
/// \param out Receives the text.
/// \param format The format.
/// \param ap The arguments.
void Sema_formatText(StringBuffer *out, const char *format, va_list ap);

/// Give a warning about what \p e does when it runs (Clang's DiagRuntimeBehavior() and
/// DiagIfReachable()), or about an unused value. In a function body it waits for
/// Sema_flushWaiting(), with the notes given to it by Sema_noteWaiting(); outside of one it is
/// reported at once. In an operand that may be built again it is kept for then too, and given now
/// only if it is that of an unused value in a constant expression (see Sema_finishOperand()). It is
/// the caller's affair whether such warnings are given where the parser is (see Sema_mayRun()).
///
/// \param s The state.
/// \param e What must be reached for the warning to be of use: the expression Clang gives; it is
///   kept until the end of the body. NULL for a warning that does not wait for that.
/// \param loc Where the warning is.
/// \param id The warning.
/// \param format The format, as for Sema_error().
void Sema_warnWhenRun(Sema *s, const Expr *e, SMLoc loc, WarningID id, const char *format, ...);

/// Give a note to the warning last given to Sema_warnWhenRun(): it is reported after it, when it
/// is.
///
/// \param s The state.
/// \param loc Where the note is.
/// \param format The format, as for Sema_error().
void Sema_noteWaiting(Sema *s, SMLoc loc, const char *format, ...);

/// Report what waits, in the order it arose. Called at the closing brace of the function, after
/// every other diagnostic of its body.
/// What SourceMgr makes of each warning (`-w`, the error limit) is decided now, by the place it
/// has.
///
/// \param s The state.
void Sema_flushWaiting(Sema *s);

/// Report what a record holds again (see DiagRecorder_replay()); what waits in it waits again, as
/// many times.
///
/// \param s The state.
/// \param diags The record, or NULL (nothing to report); it must be in the arena set now
///   (Sema::cur), or live longer.
/// \param times How many times.
void Sema_replayDiags(Sema *s, const DiagRecord *diags, uint64_t times);

/// \param e An expression.
/// \return what a `_Generic` or `__builtin_choose_expr` selects; NULL for any other node
///   (SemaExprConv.c).
const Expr *Sema_selectedExpr(const Expr *e);

/// Clang's CheckArrayAccess() of an operand, in a potentially evaluated expression only: each
/// subscript reached through member accesses, `&` and `*` (and both operands of a conditional)
/// whose index folds out of the bounds of an array of constant size (the index one past the end
/// allowed under `&`), but for the last member of a structure: `array index 5 is past the end of
/// the array (that has type 'int[4]')`, `array index -1 is before the beginning of the array`,
/// with the note `array 'a' declared here`.
///
/// \param s The state.
/// \param e The operand, or NULL.
void Sema_checkArrayAccess(Sema *s, const Expr *e);

/// Clang's DiagnoseAlwaysNonNullPointer(): an address (`&g`), a function or an array used as a
/// truth value (`address of 'g' will always evaluate to 'true'`, `address of function 'f' will
/// always evaluate to 'true'` with the note `prefix with the address-of operator to silence this
/// warning`) or compared with a null pointer (`comparison of address of 'g' equal to a null
/// pointer is always false`). Not in a macro's replacement list, nor in an argument of a macro if
/// the context is in a replacement list, nor for a truth value without a value because of an error
/// (see EXPR_FLAG_VALUE_UNKNOWN). The parentheses around a truth value are looked through.
///
/// \param s The state.
/// \param e The pointer.
/// \param compared -1 for a truth value; for a comparison, 1 for `==`, 0 for `!=`.
/// \param ctx Where the context of the conversion is, or NULL.
void Sema_warnAlwaysNonNull(Sema *s, const Expr *e, int compared, SMLoc ctx);

/// Clang's checks of a complete expression (its CheckCompletedExpr()), unless it is not evaluated:
/// the indexes out of bounds (see Sema_checkArrayAccess()), then each implicit conversion that
/// changes a constant's value (a floating literal to an integer, an integer constant to a
/// narrower type or to a floating type, a constant assigned to a bit-field), between
/// enumeration types, and of an address to a truth value; the selected association of `_Generic`
/// and the chosen operand of `__builtin_choose_expr` only, not the operands of `sizeof` and
/// `_Alignof`.
///
/// \param s The state.
/// \param e The expression, or NULL.
/// \param ctx Where its context is (the name of the object it initializes).
void Sema_checkCompletedExpr(Sema *s, const Expr *e, SMLoc ctx);

/// Clang's warning about a constant that a bit-field initialized from it truncates (its
/// CheckBitFieldInitialization()): `implicit truncation from 'int' to bit-field changes value
/// from 4 to -4` (`... to a one-bit wide bit-field ...`), unless it is not evaluated
/// (SemaExprConv.c).
///
/// \param s The state.
/// \param bf The bit-field.
/// \param value Its initializer, converted.
/// \param loc Where the warning goes: the initializer.
void Sema_checkBitFieldInit(Sema *s, const RecordMember *bf, const Expr *value, SMLoc loc);

/// Clang's checks of a complete initializer that is a brace-enclosed list (its CheckCompletedExpr()
/// of the semantic list), unless it is not evaluated: the implicit conversions of each
/// expression, as Sema_checkCompletedExpr() checks them (without the indexes out of bounds), in
/// Clang's order, the last element first (an element of a GNU range once for each of its
/// elements), then the overflows (see Sema_checkIntOverflowInit()) (SemaExprConv.c).
///
/// \param s The state.
/// \param init The tree.
/// \param ctx Where its context is (its `{`).
void Sema_checkCompletedInit(Sema *s, const Init *init, SMLoc ctx);

/// An initializer: its assignment conversion (see Sema_checkAssignment()), then the checks of a
/// complete expression (see Sema_checkCompletedExpr()).
///
/// \param s The state.
/// \param to The type of the object.
/// \param init The initializer, not converted.
/// \param site Where it is.
/// \return the converted initializer, or NULL after an error.
Expr *Sema_checkInitializer(Sema *s, QualType to, Expr *init, const AssignSite *site);

// ---------------------------------------------------------------------------------------------
// Typo correction (SemaTypo.c)

/// A name suggested for a typo.
typedef struct TypoCorrection {
  /// The name.
  const char *name;
  /// The declaration it names, or NULL for a keyword or a member.
  const Decl *decl;
  /// The member it names, or NULL.
  const RecordMember *member;
  /// Set also without a correction: whether there are candidates close enough. Without one they
  /// are as close as each other, or invalid.
  bool near;
} TypoCorrection;

/// Look for the name an undeclared identifier in an expression may have meant, with Clang's
/// measured rules: the visible objects, functions, parameters and enumeration constants (not the
/// typedef names, the invalid ones, nor the builtins that must be called), the keywords `sizeof`
/// and `_Alignof`, and where a type name may start the type specifiers; a typo of at least 3
/// characters, a candidate whose length is not too far from it (`|len(typo) - len(name)| * 3 <=
/// len(typo)`) at an edit distance of at most `(len(typo) + 2) / 3`, the closest, if no other name
/// is as close. In a function, but not in a structure or union there, nor before a `)`, a keyword
/// that starts a statement is suggested too, if it is closer than all of those. (Of a name and a
/// keyword as close as each other Clang takes the one its hash table has first.)
///
/// \param s The state.
/// \param id The identifier.
/// \param ctx How it is used.
/// \param out Receives the correction.
/// \return whether there is one.
bool Sema_correctIdentifier(
    Sema *s,
    const Ident *id,
    const IdentifierContext *ctx,
    TypoCorrection *out);

/// Look for the function an undeclared function that is called may have meant: as
/// Sema_correctIdentifier() among the visible functions, the typo also at least three times as
/// long as the distance (Clang's CorrectTypo()); an invalid function too. An implicitly declared
/// one is not suggested, but another one as near is not either then.
///
/// \param s The state.
/// \param id The identifier.
/// \param out Receives the correction.
/// \return whether there is one.
bool Sema_correctFunction(Sema *s, const Ident *id, TypoCorrection *out);

/// Look for the member of \p record (or of its anonymous members) an unknown member name may have
/// meant: as Sema_correctIdentifier(), the typo also at least three times as long as the
/// distance of the nearest candidate.
///
/// \param s The state.
/// \param record A complete structure or union type.
/// \param name The unknown name.
/// \param out Receives the correction.
/// \return whether there is one.
bool Sema_correctMember(Sema *s, QualType record, const UniqString *name, TypoCorrection *out);

/// Look for the member an unknown field designator may have meant: as Sema_correctMember(), among
/// the named members of \p record itself (not those of its anonymous members), as Clang's
/// FieldInitializerValidatorCCC has it (SemaTypo.c).
///
/// \param s The state.
/// \param record A complete structure or union type.
/// \param name The unknown name.
/// \param out Receives the correction.
/// \return whether there is one.
bool Sema_correctDesignator(Sema *s, QualType record, const UniqString *name, TypoCorrection *out);

// ---------------------------------------------------------------------------------------------
// Operators over an operand that is not checked (SemaRecovery.c)
//
// Each makes the node of an operator one of whose operands is unchecked (see Expr_isUnchecked()),
// the operands not converted, of the type TY_UNKNOWN unless said otherwise. The other operands
// may still be in error by themselves: an overload set that nothing selects a member of, or a
// builtin function that is not called (see Sema_checkUnevaluatedOperand()) leaves NULL.
//
// As in Clang, some constructs go by the type that such an operand shows, if it shows one: the
// unary `+`, `-`, `~` and `!`, member accesses, subscripts. Their own functions check it as any
// other operand. These, the unary `*`, `_Generic`, `?:` without a middle and `va_arg` convert it
// first (see Sema_defaultConversion()), and what a conversion gives is checked by its type.

/// A unary operator `&`, `*`, `++` or `--`; `*` gives an lvalue.
///
/// \param s The state.
/// \param op The operator.
/// \param opRange Where it is.
/// \param operand The operand, unchecked.
/// \return the node.
Expr *Sema_uncheckedUnary(Sema *s, ExprOp op, SMRange opRange, Expr *operand);

/// A binary operator: of type `int` for the comparisons, `&&` and `||`, of the type of its right
/// operand for the comma.
///
/// \param s The state.
/// \param op The operator.
/// \param opLoc Where it is.
/// \param lhs The left operand.
/// \param rhs The right operand.
/// \return the node, or NULL after an error.
Expr *Sema_uncheckedBinary(Sema *s, ExprOp op, SMLoc opLoc, Expr *lhs, Expr *rhs);

/// A conditional operator; a condition that is checked still gets the warnings about its truth
/// value (see Sema_warnCondition(), Sema_warnAlwaysNonNull()).
///
/// \param s The state.
/// \param cond The condition.
/// \param questionLoc The `?`.
/// \param lhs The second operand, or NULL for GNU `a ?: b`.
/// \param colonLoc The `:`.
/// \param rhs The third operand.
/// \return the node, or NULL after an error.
Expr *Sema_uncheckedConditional(
    Sema *s,
    Expr *cond,
    SMLoc questionLoc,
    Expr *lhs,
    SMLoc colonLoc,
    Expr *rhs);

/// An assignment, of the type of its left operand without its qualifiers, atomic if that is. An
/// overload set assigned by `=` is no error.
///
/// \param s The state.
/// \param op The operator.
/// \param opLoc Where it is.
/// \param lhs The left operand.
/// \param rhs The right operand.
/// \return the node, or NULL after an error.
Expr *Sema_uncheckedAssign(Sema *s, ExprOp op, SMLoc opLoc, Expr *lhs, Expr *rhs);

/// A member access whose operand shows no type, an lvalue that names no member (see
/// Expr::u.member.record).
///
/// \param s The state.
/// \param base The operand, unchecked.
/// \param arrow Whether it is `->`.
/// \param name The name of the member.
/// \param nameRange Where it is.
/// \return the node.
Expr *Sema_uncheckedMember(Sema *s, Expr *base, bool arrow, const Ident *name, SMRange nameRange);

/// \param items Expressions, none NULL.
/// \param count Their number.
/// \return whether one of them is unchecked (see Expr_isUnchecked()).
bool Sema_hasUnchecked(Expr *const *items, unsigned count);

/// A call whose callee or one of whose arguments is unchecked: no function of an overload set is
/// selected and no argument compared with a parameter; a builtin function as an argument is
/// still an error, an overload set is not.
///
/// \param s The state.
/// \param callee The callee.
/// \param args The arguments, in the arena of the node; the node has them.
/// \param count Their number.
/// \param rparen The `)`.
/// \return the node, or NULL after an error.
Expr *Sema_uncheckedCall(Sema *s, Expr *callee, Expr **args, unsigned count, SMRange rparen);

/// A cast of an operand that is unchecked, or whose value depends on an error
/// (EXPR_FLAG_VALUE_UNKNOWN), or one to a type with an error in it: of the type as written (of
/// the type it holds for an atomic one), whichever it is. One that no value, or not that of the
/// operand, can be cast to is not reported.
///
/// \param s The state.
/// \param lparenLoc The `(`.
/// \param type The type.
/// \param operand The operand.
/// \return the node.
Expr *Sema_uncheckedCast(Sema *s, SMLoc lparenLoc, QualType type, Expr *operand);

/// \param t The type of an expression.
/// \return whether it depends on an error (Clang's dependent types): not known, or with an error
///   that leaves something of it unknown (see QualType_hasError()). An expression of such a type is
///   not checked (see Expr_isUnchecked()); one that is not checked may have another type, by which
///   the operators that ask here go.
static inline bool Sema_typeHasError(QualType t) {
  return QualType_kind(t) == TY_UNKNOWN || QualType_hasError(t);
}

/// \param t A type.
/// \return whether an error is in what it is written with (see QualType_error()), or in a bound of
///   a variable length array that shows only when it is evaluated (`int[k]` after `const int k =
///   f(1, 2);`): what is declared with such a type is invalid, or a member of it. The latter is not
///   looked for in the parameters of a function type.
bool Sema_writtenTypeHasError(QualType t);

/// What stands for a brace-enclosed initializer that is not checked because of a part of it (see
/// InitList::errorMarks).
///
/// \param s The state.
/// \param list The list.
/// \return a recovery expression (see Sema_recoveryExpr()) over the expressions of the list and
///   of its nested lists, in order, without the designators.
Expr *Sema_uncheckedInitList(Sema *s, const InitList *list);

/// Take the initializer of an object whose type has an error in it as Clang does: as written,
/// converted to nothing. That of an object that is not automatic must still be a constant if its
/// value is known, and no list is one: else the error of Sema_checkStaticInitializer().
///
/// \param s The state.
/// \param decl The object.
/// \param init The expression; NULL for a list.
/// \param list The list; NULL for an expression.
/// \return the initializer: \p init, or the node that stands for \p list.
Expr *Sema_unconvertedInit(Sema *s, const Decl *decl, Expr *init, const InitList *list);

/// What stands for an operator whose operands it does not take, after the error.
///
/// \param s The state.
/// \param operands The operands as written, in order (copied).
/// \param count Their number, not 0.
/// \return a recovery expression (see Sema_recoveryExpr()) over them, from the first to the last.
Expr *Sema_recoveryOver(Sema *s, Expr *const *operands, size_t count);

/// Give a recovery expression the type that what it stands for has all the same: it is an rvalue
/// then, whose value alone is not known.
///
/// \param e What Sema_recoveryExpr() gave.
/// \param type The type.
/// \return \p e.
Expr *Sema_typeRecovery(Expr *e, QualType type);

/// What stands for a call after an error in it.
///
/// \param s The state.
/// \param callee The callee as written.
/// \param args The arguments as written, copied.
/// \param count Their number.
/// \param rparen The `)`.
/// \param type The type the call has all the same, or a NULL type if it is not known.
/// \return a recovery expression over the callee and the arguments: an rvalue of \p type, if there
///   is one (see Sema_recoveryExpr() for the others).
Expr *Sema_recoveryCall(
    Sema *s,
    Expr *callee,
    Expr *const *args,
    unsigned count,
    SMRange rparen,
    QualType type);

// ---------------------------------------------------------------------------------------------
// The other files of expressions

/// Set the flags of a node whose children are complete (SemaExpr.c). Every node goes through it
/// once made, and again if a child or its kind changes: it alone sets the marks of the
/// expressions with an error (EXPR_ERROR_MARKS).
///
/// \param e The node.
/// \return \p e.
Expr *Sema_finishExpr(Expr *e);

/// \param a The first expression.
/// \param b The last expression.
/// \return the range from the start of \p a to the end of \p b.
static inline SMRange Sema_spanning(const Expr *a, const Expr *b) {
  SMRange r = {a->range.start, b->range.end};
  return r;
}

/// \param e An expression (must not be NULL).
/// \return where Clang's diagnostics about it as an operand point (its getExprLoc()): Expr::loc,
///   but for a conditional operator its start rather than its `?`.
static inline SMLoc Sema_exprLoc(const Expr *e) {
  return e->kind == EXPR_CONDITIONAL ? e->range.start : e->loc;
}

/// \param s The state.
/// \param kind A built-in kind.
/// \return that built-in type.
static inline QualType Sema_builtinType(Sema *s, TypeKind kind) {
  return TypeTable_builtin(s->types, kind);
}

/// \param s The state.
/// \param t An integer type of the target's table.
/// \return that type.
QualType Sema_targetIntType(Sema *s, TargetIntType t);

/// \param t A type.
/// \return whether it is a block pointer type.
bool Sema_isBlockPointer(QualType t);

/// \param t A type.
/// \return whether it is a pointer to `void`, qualified or not.
bool Sema_isVoidPointer(QualType t);

/// Clang's checkArithmeticOpPointerOperand(): arithmetic on a pointer to `void` or to a function
/// is Clang's extension `arithmetic on a pointer to void is a GNU extension` (`... to the function
/// type 'T' ...`), on a pointer to an incomplete type its error `arithmetic on a pointer to an
/// incomplete type 'T'` with the note at the type's declaration (SemaExprBinary.c).
///
/// \param s The state.
/// \param loc The operator.
/// \param pointer The pointer's type.
/// \return false after the error.
bool Sema_checkArithmeticPointer(Sema *s, SMLoc loc, QualType pointer);

/// The operation of a compound assignment on the value of its left operand and its right
/// operand, both converted by Sema_usualUnaryConversion(), as the binary operator checks and
/// converts them, without the binary operator's own warnings about the operands' forms (`2 ^
/// 3`, `!x & y`): `invalid operands to binary expression ('T1' and 'T2')` for an operand of the
/// wrong type (SemaExprBinary.c).
///
/// \param s The state.
/// \param op The binary operator, from EXPR_OP_MUL to EXPR_OP_OR.
/// \param opLoc The compound assignment operator.
/// \param lhs The value of the left operand, replaced by its conversion.
/// \param rhs The right operand, replaced by its conversion.
/// \return the type of the operation; a NULL type after the error.
QualType Sema_checkCompoundOperands(Sema *s, ExprOp op, SMLoc opLoc, Expr **lhs, Expr **rhs);

/// The members of an overload set (SemaOverload.c).
///
/// \param d The declaration visible for a name, a function.
/// \param out Receives the latest declaration of each entity of the set, in the order of the
///   name's chain (the latest first), xmalloc'ed: the caller frees it.
/// \return their number. Linear in the length of the chain.
size_t Sema_overloadCandidates(Decl *d, Decl ***out);

/// \param d A function visible for its name.
/// \return whether its name is an overload set of more than one function (SemaOverload.c).
bool Sema_isOverloadSet(const Decl *d);

/// Choose the member of an overload set a call calls, as Clang's overload resolution does in C:
/// each candidate that takes that many arguments, each converting implicitly to its parameter, is
/// viable; the best is the one better than every other: it has no incompatible pointer conversion
/// where the other has one, else none of its conversions is worse and one is better. Otherwise
/// Clang's `call to 'f' is ambiguous` with the note `candidate function` at each of the best (by
/// the ranks of their conversions, then by their places), or `no matching function for call to 'f'`
/// with a note at each candidate saying why it is not viable, at the callee.
///
/// \param s The state.
/// \param ref The reference to the set.
/// \param args The arguments, converted.
/// \param count Their number.
/// \param type Set after the error to the type the call has whichever was meant (Clang's
///   chooseRecoveryType()): the return type of the viable candidates, or of all if none is
///   viable, where it is the same; left as it is otherwise.
/// \return the declaration called, or NULL after the error.
Decl *
Sema_resolveOverload(Sema *s, const Expr *ref, Expr *const *args, unsigned count, QualType *type);

/// \param s The state.
/// \param d A declaration of an object, a function or a parameter.
/// \param range Where it is named.
/// \return the reference: EXPR_OVERLOAD_REF for a function whose name is an overload set of more
///   than one function, else EXPR_DECL_REF (SemaExprRef.c).
Expr *Sema_makeDeclRef(Sema *s, Decl *d, SMRange range);

/// Report the diagnostics of undeclared identifiers Sema_endDeferTypos() kept for the end of the
/// translation unit (SemaExprRef.c).
///
/// \param s The state.
void Sema_reportLateTypos(Sema *s);

/// \param e An expression (must not be NULL).
/// \return the reference to an overload set \p e is under parentheses, or that is the operand
///   of `&` that \p e is: an expression whose value no conversion can give until a call or a
///   target type selects a member of the set; NULL for any other (SemaExprRef.c).
const Expr *Sema_overloadPlaceholder(const Expr *e);

/// Unary `&` (C11 6.5.3.2): of a function designator or of an lvalue (a subscript of `void *`
/// included) that is not a bit-field (Clang's `address of bit-field requested`) nor a `register`
/// object (`address of register variable requested`), of unqualified `void` with the extension
/// `ISO C forbids taking the address of an expression of type 'void'`; anything else is `cannot
/// take the address of an rvalue of type 'T'`. The type is the pointer to the operand's type; of
/// `&*E`, E's type, nothing else checked (C11 6.5.3.2p3) (SemaExprRef.c).
///
/// \param s The state.
/// \param opLoc The `&`.
/// \param operand The operand, not converted (must not be NULL).
/// \return the node, or NULL after an error.
Expr *Sema_actOnAddressOf(Sema *s, SMLoc opLoc, Expr *operand);

/// Unary `*` (C11 6.5.3.2): of a pointer, converted; an lvalue of the type pointed to, or a
/// function designator. Another operand is `indirection requires pointer operand ('T'
/// invalid)` (SemaExprRef.c). A pointer to `void` is Clang's extension warning `ISO C does not
/// allow indirection on operand of type 'T'`, except in an unevaluated operand and as the
/// operand of `&`.
///
/// \param s The state.
/// \param opLoc The `*`.
/// \param operand The operand, not converted (must not be NULL).
/// \param addressOfOperand Whether the `*` is the operand of a unary `&` (`&*p`).
/// \return the node, or NULL after an error.
Expr *Sema_actOnDeref(Sema *s, SMLoc opLoc, Expr *operand, bool addressOfOperand);

/// Check the operand of `sizeof`, `_Alignof` or `__typeof__`, whose value is not used: a
/// reference to an overload set is the error of Sema_reportUnresolvedOverload(), a builtin
/// function `builtin functions must be directly called`, both at its start (SemaExprRef.c).
///
/// \param s The state.
/// \param e The operand (must not be NULL).
/// \return false after an error.
bool Sema_checkUnevaluatedOperand(Sema *s, const Expr *e);

/// Report a reference to an overload set used where it is not called: Clang's `reference to
/// overloaded function could not be resolved; did you mean to call it?` at \p loc, and the note
/// `possible target for call` at each member of the set, the latest first.
///
/// \param s The state.
/// \param e The reference (EXPR_OVERLOAD_REF).
/// \param loc Where the error goes.
void Sema_reportUnresolvedOverload(Sema *s, const Expr *e, SMLoc loc);

/// Evaluate \p e quietly as an integer constant expression (Clang's isIntegerConstantExpr()),
/// as Sema_checkConstant() would, without a diagnostic (SemaConst.c).
///
/// \param s The state.
/// \param e An expression of integer type.
/// \param out Receives its value when it is one (may be NULL).
/// \return whether it is an integer constant expression with a value.
bool Sema_isIntegerConstantExpr(Sema *s, const Expr *e, ConstValue *out);

/// Clang's DiagnoseBinOpPrecedence() for the warnings on by default: a comparison as an operand
/// of `&`, `^` or `|` (`& has lower precedence than ==; == will be evaluated first`, with two
/// notes), and `+` or `-` as an operand of a shift (`operator '<<' has lower precedence than
/// '+'; '+' will be evaluated first`, with a note). The operands are as written: parentheses
/// silence them.
///
/// \param s The state.
/// \param op The operator.
/// \param opLoc Where it is.
/// \param lhs The left operand, before its conversions.
/// \param rhs The right operand, before its conversions.
void Sema_warnPrecedence(Sema *s, ExprOp op, SMLoc opLoc, const Expr *lhs, const Expr *rhs);

/// Clang's diagnoseLogicalNotOnLHSofCheck(): `!x` as the left operand of a comparison or of
/// `&`, where neither x nor the right operand is known to be 0 or 1: `logical not is only
/// applied to the left hand side of this comparison` (`bitwise operator`), with two notes.
///
/// \param s The state.
/// \param op The operator: a comparison or EXPR_OP_AND.
/// \param lhs The left operand.
/// \param rhs The right operand.
void Sema_warnLogicalNot(Sema *s, ExprOp op, const Expr *lhs, const Expr *rhs);

/// Clang's warning for `&&` or `||` whose left operand is an integer (not `_Bool`) and whose
/// right operand folds to a value other than 0 and 1: `use of logical '&&' with constant
/// operand` and the notes `use '&' for a bitwise operation`, `remove constant to silence this
/// warning` (the last for `&&` only). Not for an operator in a macro expansion, nor when either
/// operand is an enumeration constant whose value is not 0 or 1.
///
/// \param s The state.
/// \param op EXPR_OP_LAND or EXPR_OP_LOR.
/// \param opLoc The operator.
/// \param lhs The left operand, before its conversions.
/// \param rhs The right operand, before its conversions.
void Sema_warnConstantLogicalOperand(
    Sema *s,
    ExprOp op,
    SMLoc opLoc,
    const Expr *lhs,
    const Expr *rhs);

/// Clang's diagnoseXorMisusedAsPow(): `2 ^ N` or `10 ^ N` with integer literals written in
/// decimal, which may have meant a power: `result of '2 ^ 3' is 1; did you mean '1 << 3' (8)?`
/// (`'1LL << N'` when `1 << N` overflows, `exponentiation` for N = 64, nothing beyond), `result
/// of '10 ^ 3' is 9; did you mean '1e3'?`, with the note `replace expression with '0x2 ^ 3' to
/// silence this warning`. The operands are the converted ones: a conversion or parentheses
/// silence it, and so does an operator in a macro expansion or two operands that both are.
///
/// \param s The state.
/// \param opLoc The `^`.
/// \param lhs The converted left operand.
/// \param rhs The converted right operand.
void Sema_warnXorAsPow(Sema *s, SMLoc opLoc, const Expr *lhs, const Expr *rhs);

/// Clang's checks of the conversion of the condition of `?:` to a boolean (its
/// CheckImplicitConversion() to `_Bool`): a floating literal (or its negation) other than 0 and
/// 1, `implicit conversion from 'double' to '_Bool' changes value from 2 to true`; and, from its
/// DiagnoseIntInBoolContext(), a shift of integer literals
/// whose value is known, `converting the result of '<<' to a boolean always evaluates to true`
/// (`false`), and a conditional whose second and third operands are integer literals not both 0
/// or 1, none of them 0: `converting the result of '?:' with integer constants to a boolean
/// always evaluates to 'true'`. Parentheses and implicit conversions are looked through, a cast
/// is not. Nothing is said of a condition without a value because of an error (see
/// EXPR_FLAG_VALUE_UNKNOWN).
///
/// \param s The state.
/// \param cond The condition, before its conversion.
void Sema_warnCondition(Sema *s, const Expr *cond);

/// Clang's DiagnoseUnusedExprResult() for the left operand of a comma, whose value is unused: a
/// comparison is `relational comparison result unused` (`equality`, `inequality`) at its
/// operator; anything else that has no effect is `left operand of comma operator has no
/// effect`, at the operator (or the `(` of a cast, the keyword of `sizeof`, the literal) of the
/// part whose value is unused, looked for through parentheses, implicit conversions,
/// `__extension__`, the right operand of a comma and the third operand of a conditional. Not
/// in the operand of `sizeof` or `_Alignof`, which is not evaluated, nor for an expression
/// written in the replacement list of a macro.
///
/// \param s The state.
/// \param lhs The left operand.
void Sema_warnUnusedLeft(Sema *s, const Expr *lhs);

/// Clang's DiagnoseBadShiftValues() for its warning on by default in every context: a `<<`
/// whose operands both fold (see Sema_foldConstant()), the right one to a count below the width of
/// the left one's type, the left one to a value that is signed and not negative, whose result
/// loses bits beyond the sign bit: `signed shift result (0x200000000) requires 35 bits to
/// represent, but 'int' only has 32 bits`. Its other warnings are given only where Clang's
/// runtime warnings are (not in the constant expressions of declarations), or are off by
/// default.
///
/// \param s The state.
/// \param opLoc The `<<`.
/// \param lhs The promoted left operand.
/// \param rhs The promoted right operand.
void Sema_warnShiftOverflow(Sema *s, SMLoc opLoc, const Expr *lhs, const Expr *rhs);

/// Clang's warning for an unevaluated operand (of `sizeof`, `_Alignof`, the controlling expression
/// of `_Generic`) that has side effects, without the possible ones (calls): `expression with side
/// effects has no effect in an unevaluated context` (SemaExprWarn.c).
///
/// \param s The state.
/// \param e The operand.
/// \param loc Where the warning goes.
void Sema_warnUnevaluatedSideEffects(Sema *s, const Expr *e, SMLoc loc);

/// \param e An expression.
/// \return whether evaluating it may have side effects, as Clang's HasSideEffects() with the
///   possible ones decides (SemaInit.c): an assignment, `++`, `--`, `__builtin_va_arg`, a call to
///   a function that is not a builtin or to an atomic builtin (see Sema_isAtomicBuiltin()), a read
///   of a volatile object, an expression with an error (EXPR_RECOVERY).
bool Sema_exprHasSideEffects(const Expr *e);

/// Fold \p e to an integer as Clang's EvaluateAsInt() folds an operand for a warning: without a
/// diagnostic, evaluated as Sema_checkConstant() evaluates it, failing if the evaluation fails
/// (an operand that is not a constant, a division by zero), meets undefined behaviour (an
/// overflow, a conversion out of range), or depends on a value this host cannot compute. A
/// shift count out of range folds, as in Clang.
///
/// \param s The state.
/// \param e An expression.
/// \param out Receives the value, an integer.
/// \return whether \p e folded.
bool Sema_foldConstant(Sema *s, const Expr *e, ConstValue *out);

/// Sema_foldConstant() where Clang allows undefined behaviour (its SE_AllowSideEffects): an
/// overflow has the value that wraps. For the warnings about an index and about a value converted.
///
/// \param s The state.
/// \param e An expression.
/// \param out Receives the value, an integer.
/// \return whether \p e folded.
bool Sema_foldWrapped(Sema *s, const Expr *e, ConstValue *out);

/// Clang's CheckForIntOverflow() of a complete expression in an evaluated context (an
/// initializer): through parentheses and casts to a unary or binary operator, the arguments of
/// a call, the last first (but not those of an atomic operation, see Sema_isAtomicOperation()),
/// and the index of a subscript, each operator is evaluated as Clang's EvaluateForOverflow()
/// evaluates it, and each evaluated signed operation that overflows is the warning `overflow in
/// expression; result is -2147483648 with type 'int'`, whether the whole is a constant or not
/// (SemaConstCheck.c). Both operands of an assignment of an integer to an object of an integer
/// type are evaluated too, as in Clang.
///
/// \param s The state.
/// \param e The expression.
void Sema_checkIntOverflow(Sema *s, const Expr *e);

/// Sema_checkIntOverflow() of each expression of an initializer tree, the last first, as Clang's
/// CheckForIntOverflow() takes an initializer list (SemaConstCheck.c).
///
/// \param s The state.
/// \param init The tree.
void Sema_checkIntOverflowInit(Sema *s, const Init *init);

/// Evaluate \p e as Clang's EvaluateAsRValue() does for a note: without a diagnostic, as
/// Sema_checkConstant() evaluates it, failing if the evaluation fails (an operand that is not a
/// constant, a division by zero) or depends on a value this host cannot compute; a result of
/// undefined behaviour (an overflow) is given, as Clang gives it.
///
/// \param s The state.
/// \param e An expression.
/// \param out Receives the value, an integer or a floating value.
/// \return whether \p e has a value.
bool Sema_evaluateConstant(Sema *s, const Expr *e, ConstValue *out);

/// Evaluate \p e as a condition, as Clang's EvaluateAsBooleanCondition() does for a warning:
/// without a diagnostic, an lvalue as the value of its object, and with side effects ignored (see
/// Evaluation::ignoreSideEffects): `(i++, p)` has the value of `p`, and `i && 0` is 0. Clang does
/// not ignore them in the operators of an integer type in a conditional operator whose condition
/// is a call of `__builtin_constant_p`; this does.
///
/// \param s The state.
/// \param e An expression.
/// \return whether it folds to 0 or to a null pointer; false if it has no value then, or is not
///   of scalar type.
bool Sema_foldsToFalse(Sema *s, const Expr *e);

#endif // SEMAEXPRINTERNAL_H
