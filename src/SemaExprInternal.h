#ifndef SEMAEXPRINTERNAL_H
#define SEMAEXPRINTERNAL_H

/// \file SemaExprInternal.h
/// What the files of sema's expressions share (SemaExpr.c, SemaExprRef.c, SemaConvert.c,
/// SemaBuiltin.c, SemaBuiltinTable.c, SemaBuiltinAtomic.c, SemaExprWarn.c, SemaConst.c): the
/// conversions of operands, the builtin functions, the warnings about operators, called as the
/// nodes are made, and the folding they need. Not part of sema's interface; named `Sema_*` as it is
/// (see Sema.h).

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
  /// `long __builtin_expect(long, long)`: its first argument.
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

/// Check a call to a builtin whose type is checked apart (see Sema_isTypecheckedBuiltin()) as
/// Clang does, with its diagnostics, and give the type of its result: of `__atomic_*`,
/// `__sync_*` and `__c11_atomic_*`, the number of arguments and the address argument (the type
/// it points to, unqualified, is the value type; a `__sync_*` call is made to the builtin of the
/// value's size); of `__builtin_launder`, its pointer argument; of `__builtin_align_up` and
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
/// visible at file scope (not from an inner scope). A library function (`strlen`) is Clang's
/// default error `call to undeclared library function 'strlen' with type 'T'; ISO C99 and later
/// do not support implicit function declarations` with the note `include the header <string.h> or
/// explicitly provide a declaration for 'strlen'` (SemaBuiltinTable.c).
///
/// \param s The state.
/// \param id An identifier with no visible declaration.
/// \param range Where it is used.
/// \return the declaration, or NULL if \p id names no builtin function of the table.
Decl *Sema_lookupBuiltin(Sema *s, Ident *id, SMRange range);

/// Report Clang's note `'f' is a builtin with type 'T'` (SemaBuiltinTable.c).
///
/// \param s The state.
/// \param name The builtin's name.
/// \param loc Where the note goes.
/// \param type The builtin's type.
void Sema_noteBuiltinType(Sema *s, const char *name, SMLoc loc, QualType type);

/// Check the first visible declaration of a function at file scope against the builtin of the
/// table of its name, which was not declared yet, as Clang does: another type for a library
/// function is Clang's warning `incompatible redeclaration of library function 'f'`, for another
/// builtin the error `conflicting types for 'f'`, each with the note of Sema_noteBuiltinType() at
/// the declaration (SemaBuiltinTable.c).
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
/// operandFolds), `__builtin_classify_type` from its operand's type, `__builtin_expect` its
/// first argument's value, `__builtin_strlen` of a string literal, the floating constants
/// (`__builtin_huge_val`, `__builtin_inf`, `__builtin_nan` with an integer payload),
/// `__builtin_align_up`, `__builtin_align_down` and `__builtin_is_aligned` of an integer.
///
/// \param s The state.
/// \param e The call.
/// \param id Its builtin (not BUILTIN_NONE).
/// \param operandFolds For BUILTIN_CONSTANT_P, whether the operand folds.
/// \param args For BUILTIN_EXPECT and the alignment builtins, the values of the two arguments,
///   or NULL if one has none.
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

/// The conversions every operand takes where its value is used (Clang's
/// DefaultFunctionArrayLvalueConversion()): a function designator to a pointer to the function,
/// an array to a pointer to its first element, the value of an lvalue (its qualifiers
/// dropped). A reference to an overload set is Clang's error `reference to overloaded function
/// could not be resolved; did you mean to call it?` with a note at each candidate, a builtin
/// function not called `builtin functions must be directly called`.
///
/// \param s The state.
/// \param e An expression, or NULL.
/// \return the converted expression, or NULL (for NULL, or after the error).
Expr *Sema_defaultConversion(Sema *s, Expr *e);

/// The default conversions of Sema_defaultConversion(), then the integer promotions of an
/// operand of integer type, a bit-field promoted as Clang promotes it (Clang's
/// UsualUnaryConversions()).
///
/// \param s The state.
/// \param e An expression, or NULL.
/// \return the converted expression, or NULL.
Expr *Sema_usualUnaryConversion(Sema *s, Expr *e);

/// The usual arithmetic conversions of two operands converted by Sema_usualUnaryConversion()
/// (C11 6.3.1.8): each converted to the common type, a real operand to the element type of a
/// complex common type, as Clang does.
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

/// Convert \p e, converted by Sema_defaultConversion(), to \p to as an implicit conversion of
/// scalar types, `_Bool` and null pointer constants included, without diagnostics: the
/// conversion of an argument to its parameter and of the right operand of an assignment until
/// their constraints are checked. A value of a structure or union type of the same type is left
/// as it is, and so is one that no conversion takes to \p to.
///
/// \param s The state.
/// \param e The expression (must not be NULL).
/// \param to The type.
/// \return \p e, or its conversion.
Expr *Sema_convertImplicitly(Sema *s, Expr *e, QualType to);

/// \param s The state.
/// \param e An expression (must not be NULL).
/// \return whether it is a null pointer constant (C11 6.3.2.3p3): an integer constant expression
///   of value 0, or one cast to `void *`, under parentheses.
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
// The other files of expressions

/// Set the flags of a node whose children are complete (SemaExpr.c).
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

/// The operation of a compound assignment on the value of its left operand and its right
/// operand, both converted by Sema_usualUnaryConversion(), as the binary operator checks and
/// converts them, without the binary operator's own warnings about the operands' forms (`2 ^
/// 3`, `!x & y`): `invalid operands to binary expression ('T1' and 'T2')` for an operand of the
/// wrong type (SemaExpr.c).
///
/// \param s The state.
/// \param op The binary operator, from EXPR_OP_MUL to EXPR_OP_OR.
/// \param opLoc The compound assignment operator.
/// \param lhs The value of the left operand, replaced by its conversion.
/// \param rhs The right operand, replaced by its conversion.
/// \return the type of the operation; a NULL type after the error.
QualType Sema_checkCompoundOperands(Sema *s, ExprOp op, SMLoc opLoc, Expr **lhs, Expr **rhs);

/// \param e An expression (must not be NULL).
/// \return the reference to an overload set \p e is under parentheses, or that is the operand
///   of `&` that \p e is: an expression whose value no conversion can give until a call or a
///   target type selects a member of the set; NULL for any other (SemaExprRef.c).
const Expr *Sema_overloadPlaceholder(const Expr *e);

/// Unary `&` (C11 6.5.3.2): of a function designator or of an lvalue that is not a bit-field
/// (Clang's `address of bit-field requested`) nor a `register` object (`address of register
/// variable requested`); anything else is `cannot take the address of an rvalue of type 'T'`.
/// The type is the pointer to the operand's type (SemaExprRef.c).
///
/// \param s The state.
/// \param opLoc The `&`.
/// \param operand The operand, not converted (must not be NULL).
/// \return the node, or NULL after an error.
Expr *Sema_actOnAddressOf(Sema *s, SMLoc opLoc, Expr *operand);

/// Unary `*` (C11 6.5.3.2): of a pointer, converted; an lvalue of the type pointed to, or a
/// function designator. Another operand is `indirection requires pointer operand ('T'
/// invalid)` (SemaExprRef.c).
///
/// \param s The state.
/// \param opLoc The `*`.
/// \param operand The operand, not converted (must not be NULL).
/// \return the node, or NULL after an error.
Expr *Sema_actOnDeref(Sema *s, SMLoc opLoc, Expr *operand);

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
/// is not.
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

#endif // SEMAEXPRINTERNAL_H
