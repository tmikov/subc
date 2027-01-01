#ifndef SEMAEXPRINTERNAL_H
#define SEMAEXPRINTERNAL_H

/// \file SemaExprInternal.h
/// What the files of sema's expressions share (SemaExpr.c, SemaExprBinary.c, SemaExprCond.c,
/// SemaExprTrait.c, SemaExprRef.c, SemaExprCall.c, SemaOverload.c, SemaExprAssign.c,
/// SemaExprLvalue.c, SemaExprConv.c, SemaConvert.c, SemaTypo.c, SemaBuiltin.c, SemaBuiltinTable.c,
/// SemaBuiltinAtomic.c, SemaExprWarn.c, SemaCompareWarn.c, SemaCallWarn.c, SemaSequence.c,
/// SemaReturnAddress.c, SemaUnused.c, SemaUse.c, SemaWaiting.c, SemaSideEffects.c, SemaRecovery.c,
/// SemaConstCheck.c, SemaConstStatic.c, SemaConstObjectSize.c): the conversions of operands, the
/// assignment conversion, the uses of what is declared, the warnings about operators, calls,
/// returned addresses and values that nothing uses, given as the nodes are made or kept until the
/// body ends, typo correction, and the folding they need; the builtin functions are in
/// SemaBuiltinInternal.h. Not part of sema's interface; named `Sema_*` as it is (see Sema.h).

#include "SemaExpr.h"
#include "Tree.h"

// ---------------------------------------------------------------------------------------------
// Conversions (SemaConvert.c)

/// Convert \p e to \p to with an implicit conversion node of kind \p kind (Clang's
/// ImpCastExprToType()): none if \p e has that type already, typedefs aside, and the
/// conversion is not one of the kinds that change the value category or decay. If \p e is an
/// implicit conversion of the same kind, the new one takes its place.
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

/// Sema_defaultConversion() of an expression whose type alone is of interest: nothing is said about
/// what the read of an lvalue does when it runs.
///
/// \param s The state.
/// \param e An expression, or NULL.
/// \return the converted expression, or NULL.
Expr *Sema_unreadConversion(Sema *s, Expr *e);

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

/// The integer promotions of Sema_usualUnaryConversion().
///
/// \param s The state.
/// \param e What Sema_defaultConversion() or Sema_unreadConversion() gave.
/// \return the converted expression, or NULL for NULL.
Expr *Sema_promoteOperand(Sema *s, Expr *e);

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

/// \param s The state.
/// \param e An expression (must not be NULL).
/// \return whether it is a null pointer constant, or may be one for Clang, as subc does not compute
///   a part of it (see Sema_mayBeIntegerConstantExpr()). A warning about what is none is not for
///   one of those.
bool Sema_mayBeNullPointerConstant(Sema *s, const Expr *e);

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
/// \return the value converted to the unqualified \p to, a null pointer constant to \p to with its
///   qualifiers, as in Clang; or NULL after an error.
Expr *Sema_checkAssignment(Sema *s, QualType to, Expr *from, const AssignSite *site);

/// \param e An expression whose type is known.
/// \return whether it may be assigned to (Clang's isModifiableLvalue(); see
///   Sema_checkModifiableLvalue(), which says what is wrong if not).
bool Sema_isModifiableLvalue(const Expr *e);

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
///   parser is: what it parses is evaluated, or may be when it is built again (see SemaContext.h).
///   Sema_warnWhenRun() alone may give them.
bool Sema_mayRun(const Sema *s);

/// \param s The state.
/// \return whether a reference where the parser is uses what it names, as Clang's evaluation
///   contexts decide it: not in the operand of `sizeof`, `_Alignof` or `typeof`, nor in the
///   controlling expression of `_Generic`; but in the bound of an array anywhere, in those too, and
///   in every association of `_Generic` and operand of `__builtin_choose_expr`, selected or not.
bool Sema_isUse(const Sema *s);

/// The use of a declaration that an expression, or an initializer without a designator, names
/// (Clang's DiagnoseUseOfDecl() and MarkAnyDeclReferenced()): the warning or the error about one
/// that is deprecated or unavailable (see Sema_checkAvailability()), then Sema_useChosen()
/// (SemaUse.c).
///
/// \param s The state.
/// \param d The declaration, of any kind.
/// \param loc Where it is named.
void Sema_useDecl(Sema *s, Decl *d, SMLoc loc);

/// Sema_useDecl() for the member of an overload set whose address is taken: Clang does not look at
/// its attributes then, as it does in a call. An object or a function is used (Decl::used) if
/// Sema_isUse(), or once the operand it is in turns out to run; in an inline function with external
/// linkage, one with internal linkage is `static function 'g' is used in an inline function with
/// external linkage`, with the notes `use 'static' to give inline function 'f' internal linkage`
/// and `'g' declared here`, evaluated or not (SemaUse.c).
///
/// \param s The state.
/// \param d The declaration.
/// \param loc Where it is named.
void Sema_useChosen(Sema *s, Decl *d, SMLoc loc);

/// Sema_useDecl() for what the correction of a typo names. Clang tries a correction with its
/// diagnostics off, so that nothing is said of a deprecated one, unless its use waits for a
/// declaration; an unavailable one is then none (see Sema_isCorrectionRefused(); SemaUse.c).
///
/// \param s The state.
/// \param d The declaration.
/// \param loc Where the typo is.
void Sema_useCorrected(Sema *s, Decl *d, SMLoc loc);

/// Keep a use for when the operand the parser is in is built again (SemaWaiting.c):
/// Sema_useAgain() is called for it then.
///
/// \param s The state, in such an operand (see EvalContext::again).
/// \param d The declaration.
/// \param loc Where it is named.
void Sema_pushUse(Sema *s, Decl *d, SMLoc loc);

/// Give a warning at once, and once more each time the operand the parser is in is built again,
/// evaluated or not: Clang gives it when it builds the expression (SemaWaiting.c).
///
/// \param s The state.
/// \param id The warning.
/// \param loc Where it is.
/// \param againLoc Where it is when it is given again.
/// \param message Its text.
/// \param notes Its notes; may be NULL if there are none.
/// \param count Their number.
void Sema_reportRepeated(
    Sema *s,
    WarningID id,
    SMLoc loc,
    SMLoc againLoc,
    const char *message,
    const DiagnosticInfo *notes,
    unsigned count);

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

/// Sema_formatText() for the arguments that follow (Sema.c).
///
/// \param out Receives the text.
/// \param format The format.
void Sema_format(StringBuffer *out, const char *format, ...);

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

/// Sema_warnWhenRun() for a warning about two expressions, which is of use only if control comes to
/// both.
///
/// \param s The state.
/// \param e One of them (must not be NULL).
/// \param other The other one, perhaps the same (must not be NULL).
/// \param loc Where the warning is.
/// \param id The warning.
/// \param format The format, as for Sema_error().
void Sema_warnWhenBothRun(
    Sema *s,
    const Expr *e,
    const Expr *other,
    SMLoc loc,
    WarningID id,
    const char *format,
    ...);

/// Give a note to the warning last given to Sema_warnWhenRun(): it is reported after it, when it
/// is.
///
/// \param s The state.
/// \param loc Where the note is.
/// \param format The format, as for Sema_error().
void Sema_noteWaiting(Sema *s, SMLoc loc, const char *format, ...);

/// What happens to the warnings that wait, at the closing brace of a function.
typedef enum WaitingVerdict {
  /// Each is given.
  WAITING_GIVE,
  /// None is.
  WAITING_DROP,
  /// Those are given whose expression control comes to.
  WAITING_BY_MARKS,
} WaitingVerdict;

/// Enter each expression that a waiting warning keeps into \p marks, those of the items of a record
/// each by itself, as FLOW_NOT_MET (see SemaFlow.h).
///
/// \param s The state.
/// \param marks The table.
/// \return whether there is any.
bool Sema_collectWaiting(Sema *s, UintptrVoidTable *marks);

/// Report the warnings that wait, in the order they arose, or drop them; WAITING_BY_MARKS drops
/// those of which an expression is FLOW_DEAD. Nothing waits after it. Called at the closing brace
/// of the function, after every other diagnostic of its body. What SourceMgr makes of each warning
/// (the error limit) is decided now, by the place it has.
///
/// \param s The state.
/// \param verdict What happens to them.
/// \param marks For WAITING_BY_MARKS, the table of Sema_collectWaiting() after
///   Sema_analyzeFlow(), else NULL. It is only read (UintptrVoidTable_find() has no form for a
///   constant table).
void Sema_flushWaiting(Sema *s, WaitingVerdict verdict, UintptrVoidTable *marks);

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

/// Clang's IgnoreParenImpCasts(): it looks through more than Expr_ignoreParenImpCasts().
///
/// \param e An expression.
/// \return \p e with its parentheses, `__extension__`, selections (see Sema_selectedExpr()) and
///   implicit conversions looked through (SemaExprConv.c).
const Expr *Sema_ignoreParenImpCasts(const Expr *e);

/// Clang's IgnoreParenCasts().
///
/// \param e An expression.
/// \return \p e with what Sema_ignoreParenImpCasts() looks through and its written casts looked
///   through (SemaExprConv.c).
const Expr *Sema_ignoreParenCasts(const Expr *e);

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

/// Clang's checks of a complete expression (its CheckCompletedExpr()), unless it is not evaluated:
/// the indexes out of bounds (see Sema_checkArrayAccess()), then each implicit conversion that
/// changes a constant's value (a floating literal to an integer, an integer constant to a
/// narrower type or to a floating type, a constant assigned to a bit-field), between
/// enumeration types, and of an address to a truth value; the selected association of `_Generic`
/// and the chosen operand of `__builtin_choose_expr` only, not the operands of `sizeof` and
/// `_Alignof`. Then the modifications that are not sequenced (see Sema_checkSequence()).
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
/// elements), then the modifications that are not sequenced (see Sema_checkSequenceInit()) and the
/// overflows (see Sema_checkIntOverflowInit()) (SemaExprConv.c).
///
/// \param s The state.
/// \param init The tree.
/// \param list The list as written.
void Sema_checkCompletedInit(Sema *s, const Init *init, const InitList *list);

/// Clang's SequenceChecker: warn of each object that a full expression modifies twice, or modifies
/// and uses, with no sequence point between (C11 6.5p2), once: `multiple unsequenced modifications
/// to 'i'` or `unsequenced modification and access to 'i'`, at the modification. The warnings are
/// given if both places run (Sema_warnWhenBothRun()). The value of the first operand of `&&`, `||`
/// and `?:` says which other operands are looked at; if it is a constant that subc does not know,
/// nothing is said that depends on it. Nothing is said of an expression with an error, and one
/// without EXPR_FLAG_MODIFIES is not looked at (SemaSequence.c).
///
/// \param s The state.
/// \param e The expression, or NULL.
void Sema_checkSequence(Sema *s, const Expr *e);

/// Sema_checkSequence() of an initializer that is a brace-enclosed list: its elements are not
/// sequenced, and one of a GNU range is there for each of its elements (SemaSequence.c).
///
/// \param s The state.
/// \param init The tree.
/// \param list The list as written.
void Sema_checkSequenceInit(Sema *s, const Init *init, const InitList *list);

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

/// The second operand of GNU `a ?: b`, before its conversions (SemaExprCond.c).
///
/// \param s The state.
/// \param source The condition, converted as an operand.
/// \return the EXPR_OPAQUE_VALUE, whose type, value category and place are those of \p source.
Expr *Sema_opaqueValue(Sema *s, Expr *source);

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

/// \param t An enumeration type.
/// \return whether it has a name for linkage: a tag, or a typedef name. Clang does not warn of the
///   mix of an enumeration without one with another (SemaExprConv.c).
bool Sema_enumHasName(QualType t);

/// \param e An expression (must not be NULL).
/// \return where Clang's diagnostics about it as an operand point (its getExprLoc()): Expr::loc,
///   but for a conditional operator its start rather than its `?`, and for a subscript the start of
///   the array or pointer, also if that is what is written in the brackets.
static inline SMLoc Sema_exprLoc(const Expr *e) {
  while (e->kind == EXPR_SUBSCRIPT) {
    e = e->u.subscript.swapped ? e->u.subscript.rhs : e->u.subscript.lhs;
    if (e->kind == EXPR_IMPLICIT_CAST)
      return e->range.start;
  }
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

/// Make an expression that names an overload set (see Sema_overloadPlaceholder()) anew for the
/// function that was chosen, which is used by that: with the same parentheses and `&`
/// (SemaOverload.c).
///
/// \param s The state.
/// \param from The expression.
/// \param chosen The member of the set.
/// \return the expression, of the type of \p chosen or a pointer to it; NULL after the error about
///   the address of a builtin function.
Expr *Sema_referToChosen(Sema *s, const Expr *from, Decl *chosen);

/// Sema_makeDeclRef() without the use of what it names (SemaExprRef.c).
///
/// \param s The state.
/// \param d A declaration of an object, a function or a parameter.
/// \param range Where it is named.
/// \return the reference: EXPR_OVERLOAD_REF for a function whose name is an overload set of more
///   than one function, else EXPR_DECL_REF.
Expr *Sema_createDeclRef(Sema *s, Decl *d, SMRange range);

/// Refer to a declaration by its name, which uses it (see Sema_useDecl()); a member of an overload
/// set is used once it is chosen (SemaExprRef.c).
///
/// \param s The state.
/// \param d A declaration of an object, a function or a parameter.
/// \param range Where it is named.
/// \return the reference, as Sema_createDeclRef() makes it.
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
/// `&*E`, E's type, nothing else checked (C11 6.5.3.2p3). As in Clang the operand is what is under
/// parentheses, `__extension__` and the selections of `_Generic` and `__builtin_choose_expr`
/// (SemaExprRef.c).
///
/// \param s The state.
/// \param opLoc The `&`.
/// \param operand The operand, not converted (must not be NULL).
/// \return the node, or NULL after an error.
Expr *Sema_actOnAddressOf(Sema *s, SMLoc opLoc, Expr *operand);

/// Unary `*` (C11 6.5.3.2): of a pointer, converted; an lvalue of the type pointed to (a value if
/// that is unqualified `void`), or a function designator. Another operand is `indirection requires
/// pointer operand ('T' invalid)` (SemaExprRef.c). A pointer to `void` is Clang's extension warning
/// `ISO C does not allow indirection on operand of type 'T'`, except in an unevaluated operand and
/// as the operand of `&`.
///
/// \param s The state.
/// \param opLoc The `*`.
/// \param operand The operand, not converted (must not be NULL).
/// \param addressOfOperand Whether the `*` is the operand of a unary `&` (`&*p`).
/// \return the node, or NULL after an error.
Expr *Sema_actOnDeref(Sema *s, SMLoc opLoc, Expr *operand, bool addressOfOperand);

/// Append a message the program has written as Clang's diagnostics print a string argument (its
/// EscapeStringForDiagnostic()): printable characters, white space and printable UTF-8 as they
/// are; another code point as `<U+0007>`; a byte that is not UTF-8 as `<FF>` (SemaStaticAssert.c).
///
/// \param text The message.
/// \param out Receives the text.
void Sema_appendEscaped(StringRef text, StringBuffer *out);

/// \param e An expression (must not be NULL).
/// \return whether it is the name of a builtin function, in parentheses or selected perhaps, that
///   can only be called (SemaExprRef.c).
bool Sema_isUncalledBuiltin(const Expr *e);

/// Check that an expression is not the name of a builtin function, in parentheses or selected
/// perhaps, that can only be called: `builtin functions must be directly called`, at its start
/// (SemaExprRef.c).
///
/// \param s The state.
/// \param e The expression, which is not what is called (must not be NULL).
/// \return false after the error.
bool Sema_checkNotBuiltinName(Sema *s, const Expr *e);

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
/// as Sema_checkConstant() would, without a diagnostic (SemaConstCheck.c).
///
/// \param s The state.
/// \param e An expression of integer type.
/// \param out Receives its value when it is one (may be NULL).
/// \return whether it is an integer constant expression with a value.
bool Sema_isIntegerConstantExpr(Sema *s, const Expr *e, ConstValue *out);

/// Tell whether Clang may take \p e for an integer constant expression: subc does too, or whether
/// it is one depends on a part that subc does not compute, whatever the value of the whole is (`1
/// || strlen("abc")`). A warning about what is no such expression is not for one of those
/// (SemaConstCheck.c).
///
/// \param s The state.
/// \param e An expression.
/// \return whether it is one, or may be.
bool Sema_mayBeIntegerConstantExpr(Sema *s, const Expr *e);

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

/// The range of the values of an integer type or of a constant, as Clang's IntRange measures it.
typedef struct IntRange {
  /// The number of bits, with that of the sign if there is one.
  unsigned width;
  /// Whether no value is negative.
  bool nonNegative;
} IntRange;

/// \param s The state.
/// \param t An integer type, canonical (an enumeration's integer type is taken).
/// \return its range (SemaExprConv.c).
IntRange Sema_typeRange(Sema *s, QualType t);

/// \param v A value.
/// \param isSigned Whether it is signed.
/// \return its range (Clang's GetValueRange(); SemaExprConv.c).
IntRange Sema_valueRange(Int128 v, bool isSigned);

/// The values an expression may have as Clang's GetExprRange() finds them, for any that its
/// operands may have: more than its type has for some (`1 << n` is as wide as `int` and not
/// negative). Without recursion; it does not look into the operands of a comparison, `&&`, `||` or
/// `!`, so that no node is looked at for two comparisons around it (SemaCompareWarn.c).
///
/// \param s The state.
/// \param e An expression of integer type.
/// \param approximate Whether the result of `+`, `-` and `*` is taken to be no wider than their
///   operands, which is likely, but not certain.
/// \param enough An assignment to an object of a type of no more bits than this has the range of
///   the type, and is not looked into: for the conversion of the value of each assignment in a
///   chain, which asks only whether there are more.
/// \return their range.
IntRange Sema_exprRange(Sema *s, const Expr *e, bool approximate, unsigned enough);

/// Clang's Expr::isSameComparisonOperand(): whether two operands read one object. They are a name,
/// members of one or elements, under the same implicit conversions, or an enumeration constant.
/// Without recursion; the walk is over both in step, ends with the smaller one, and does not look
/// into an operator, so not into another comparison (SemaCompareWarn.c).
///
/// \param a An expression.
/// \param b Another one.
/// \return whether they are the same.
bool Sema_isSameOperand(const Expr *a, const Expr *b);

/// Clang's diagnoseTautologicalComparison(): an operand compared with itself (`self-comparison
/// always evaluates to true`), two arrays (`array comparison always evaluates to false`), neither
/// if an operand starts in a macro expansion, and a string literal compared with anything but a
/// null pointer constant (`result of comparison against a string literal is unspecified`). Not for
/// floating operands, nor where nothing is evaluated (SemaCompareWarn.c).
///
/// \param s The state.
/// \param op The comparison.
/// \param opLoc Where it is.
/// \param lhs The left operand, converted by Sema_defaultConversion() alone.
/// \param rhs The right operand, likewise.
void Sema_warnTautologicalCompare(
    Sema *s,
    ExprOp op,
    SMLoc opLoc,
    const Expr *lhs,
    const Expr *rhs);

/// Clang's `comparison of different enumeration types ('enum E' and 'enum F')`: at once, also in an
/// operand that is not evaluated. Not if one of them has no name (SemaCompareWarn.c).
///
/// \param s The state.
/// \param opLoc The comparison.
/// \param lt The type of the left operand, before the usual arithmetic conversions.
/// \param rt That of the right one.
void Sema_warnEnumCompare(Sema *s, SMLoc opLoc, QualType lt, QualType rt);

/// Clang's CheckFloatComparison(): a value converted from a floating type compared with a literal
/// that this type cannot represent: `floating-point comparison is always false; constant cannot be
/// represented exactly in type 'float'`. At once, also in an operand that is not evaluated
/// (SemaCompareWarn.c).
///
/// \param s The state.
/// \param op EXPR_OP_EQ or EXPR_OP_NE.
/// \param opLoc Where it is.
/// \param lhs The left operand, converted by the usual arithmetic conversions.
/// \param rhs The right operand, likewise.
void Sema_warnFloatCompare(Sema *s, ExprOp op, SMLoc opLoc, const Expr *lhs, const Expr *rhs);

/// Clang's CheckTautologicalComparison() for its warnings on by default: an integer compared with a
/// constant that its type does not have (`result of comparison of constant 300 with expression of
/// type 'unsigned char' is always false`), and what is known to be 0 or 1 with one that decides the
/// result (`b > 1`; for another type than `_Bool`, `... with boolean expression is always ...`).
/// The latter not for an enumeration constant or one from a macro, unless that names a truth value.
/// Nothing if the other side may be a constant that subc does not know (SemaCompareWarn.c).
///
/// \param s The state.
/// \param e A comparison.
void Sema_checkConstantCompare(Sema *s, const Expr *e);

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
/// always evaluates to 'true'`. Parentheses and implicit conversions around the condition are
/// looked through, a cast is not; those of the operands are not either: a literal, or `-` and one,
/// is one only alone. Nothing is said of a condition without a value because of an error (see
/// EXPR_FLAG_VALUE_UNKNOWN).
///
/// \param s The state.
/// \param cond The condition, before its conversion.
void Sema_warnCondition(Sema *s, const Expr *cond);

/// Clang's DiagnoseBadShiftValues() for its warning on by default in every context: a `<<`
/// whose operands both fold (see Sema_foldForWarning()), the right one to a count below the
/// width of the left one's type, the left one to a value that is signed and not negative, whose
/// result loses bits beyond the sign bit: `signed shift result (0x200000000) requires 35 bits to
/// represent, but 'int' only has 32 bits`. Its other warnings are given only where Clang's
/// runtime warnings are (not in the constant expressions of declarations), or are off by
/// default.
///
/// \param s The state.
/// \param opLoc The `<<`.
/// \param lhs The promoted left operand.
/// \param rhs The promoted right operand.
void Sema_warnShiftOverflow(Sema *s, SMLoc opLoc, const Expr *lhs, const Expr *rhs);

/// Clang's CheckForNullPointerDereference(), for an lvalue that is read or assigned to: `*` of a
/// null pointer constant, casts looked through, `indirection of non-volatile null pointer will be
/// deleted, not trap`, which waits (SemaExprWarn.c).
///
/// \param s The state.
/// \param e The lvalue.
void Sema_warnNullDereference(Sema *s, const Expr *e);

/// Clang's DiagnoseDivisionSizeofPointerOrArray(): the `sizeof` of an array divided by that of
/// something of another size than its elements, or the `sizeof` of a pointer divided by that of
/// what it points to (SemaExprTrait.c).
///
/// \param s The state.
/// \param opLoc The `/`.
/// \param lhs The left operand, converted.
/// \param rhs The right operand, converted.
void Sema_warnSizeofDivision(Sema *s, SMLoc opLoc, const Expr *lhs, const Expr *rhs);

/// Clang's warning for an unevaluated operand (of `sizeof`, `_Alignof`, the controlling expression
/// of `_Generic`) that has side effects, without the possible ones (calls): `expression with side
/// effects has no effect in an unevaluated context` (SemaExprWarn.c).
///
/// \param s The state.
/// \param e The operand.
/// \param loc Where the warning goes.
void Sema_warnUnevaluatedSideEffects(Sema *s, const Expr *e, SMLoc loc);

/// Report a warning with notes at the same location, all dropped together
/// (SemaExprWarn.c).
///
/// \param s The state.
/// \param id The warning.
/// \param loc Where.
/// \param message The warning's text.
/// \param note1 The first note's text, or NULL.
/// \param note2 The second note's text, or NULL.
void Sema_warnWithNotes(
    Sema *s,
    WarningID id,
    SMLoc loc,
    const char *message,
    const char *note1,
    const char *note2);

/// \param s The state.
/// \param loc A location.
/// \return whether \p loc is in a macro expansion (Clang's SourceLocation::isMacroID();
///   SemaExprWarn.c).
bool Sema_isInMacro(Sema *s, SMLoc loc);

/// The most macro expansions in each other that a warning looks for the origin of a token through.
/// With a statement at every depth of a deep nest, the steps would grow as the square of the depth.
#define SEMA_MAX_EXPANSION_DEPTH 100

/// SourceMgr_getExpansionLoc() in a bounded number of steps (SemaExprWarn.c).
///
/// \param s The state.
/// \param loc A token.
/// \return where the outermost macro it comes from is invoked, or \p loc if there is none; NULL if
///   it is in more than SEMA_MAX_EXPANSION_DEPTH expansions.
SMLoc Sema_getExpansionLoc(const Sema *s, SMLoc loc);

/// \param s The state.
/// \param loc A location.
/// \return whether \p loc comes from the replacement list of a macro, not from one of its arguments
///   (Clang's isMacroBodyExpansion(); SemaExprWarn.c).
bool Sema_isInMacroBody(Sema *s, SMLoc loc);

/// \param s The state.
/// \param loc A location, or NULL.
/// \return whether \p loc is in a macro expansion and was written in a system header, where Clang
///   says nothing about most conversions and unused values (its isInSystemMacro()): not so an
///   argument the user gave a macro of such a header. What `##` made was written where the `##` is
///   (SemaExprWarn.c).
bool Sema_isInSystemMacro(Sema *s, SMLoc loc);

// ---------------------------------------------------------------------------------------------
// Unused values (SemaUnused.c)

/// \param e A node whose children are complete.
/// \return whether an unused value of it draws no warning (see EXPR_FLAG_UNUSED_QUIET).
bool Sema_isUnusedQuiet(const Expr *e);

/// Clang's DiagnoseUnusedExprResult() for the left operand of a comma, whose value is unused, if it
/// has no effect (EXPR_FLAG_UNUSED_QUIET). The part of it that is unused, looked for through
/// parentheses, implicit conversions, `__extension__`, `_Generic`, `__builtin_choose_expr`, the
/// right operand of a comma and the third one of a conditional, says which warning and where: at
/// its operator, the `(` of a cast, the name of a member, the `]` of a subscript, else its start.
/// - A comparison, if it is the whole operand: `equality comparison result unused` (`inequality`,
///   `relational`), with the note `use '=' to turn this equality comparison into an assignment`
///   (`use '|=' to turn this inequality comparison into an or-assignment`) if its left operand is
///   an lvalue.
/// - A call, maybe under a cast to its own type, of what has the attribute `warn_unused_result`,
///   or returns a type that has it: `ignoring return value of function declared with
///   'warn_unused_result' attribute`; else of what is `pure` or `const`: `... declared with pure
///   attribute`.
/// - A cast to `void *`: `expression result unused; should this cast be to 'void'?`.
/// - A `volatile` lvalue that is not read: `expression result unused; assign into a variable to
///   force a volatile load`.
/// - Anything else: `left operand of comma operator has no effect`. This one waits for the end of
///   the body, and is given only if control comes to the operand; the others are given at once.
///
/// Nothing is said in the operand of `sizeof` or `_Alignof`, which is not evaluated, nor of what is
/// written in the replacement list of a macro or in a system header, but for `warn_unused_result`.
///
/// \param s The state.
/// \param lhs The left operand, its value converted (see Sema_unusedValue()).
/// \param isCorrected Whether a name in the operands of the comma was corrected (see
///   Sema_hasCorrected()). Clang corrects it later and does not check the comma then: nothing is
///   said, but where it builds the operand of a `sizeof` a second time (see SemaContext.h).
void Sema_warnUnusedLeft(Sema *s, const Expr *lhs, bool isCorrected);

/// The same for an expression that is a statement, or the first or third clause of a `for`. The
/// last text is `expression result unused`.
///
/// \param s The state.
/// \param e The expression, its value converted (see Sema_unusedValue()).
void Sema_warnUnusedStmt(Sema *s, const Expr *e);

/// What counts as a side effect: the two ways to ask Clang's HasSideEffects().
typedef enum SideEffects {
  /// Those that are certain, as Clang warns about them in an operand that is not evaluated: an
  /// assignment, `++`, `--`, `__builtin_va_arg` and the operations of `__c11_atomic_*` and
  /// `__atomic_*` (see Sema_isAtomicOperation()), no other call. A node from a macro expansion has
  /// none.
  SIDE_EFFECTS_CERTAIN,
  /// The possible ones too: an assignment, `++`, `--`, `__builtin_va_arg`, a call to a function
  /// that is neither `const` nor `pure`, by an attribute, also of the pointer, or as a builtin (so
  /// to any atomic builtin, and `__builtin_strlen`), a read of a volatile object, an expression
  /// with an error (EXPR_RECOVERY).
  SIDE_EFFECTS_POSSIBLE,
} SideEffects;

/// Look for side effects in a tree, without recursion (SemaSideEffects.c): not in the operands of
/// `sizeof` and `_Alignof`, the indexes of `__builtin_offsetof`, the parts of `_Generic` and
/// `__builtin_choose_expr` that are not chosen and their controls, nor in what elided braces
/// replaced (Init::u.update.elided). A node several places hold is looked at once.
///
/// \param s The state.
/// \param root An expression, or a node of an initializer.
/// \param which What counts.
/// \return whether there is one.
bool Sema_hasSideEffects(Sema *s, TreeRef root, SideEffects which);

/// Fold \p e to an integer where a constant is required, as Clang's EvaluateAsInt() does in a
/// constant expression: without a diagnostic, evaluated as Sema_checkConstant() evaluates it,
/// failing if the evaluation fails (an operand that is not a constant, a division by zero), meets
/// undefined behaviour (an overflow, a conversion out of range), or depends on a value this host
/// cannot compute. A shift count out of range folds, as in Clang. A warning about the value of an
/// expression has Sema_foldForWarning().
///
/// \param s The state.
/// \param e An expression.
/// \param out Receives the value, an integer.
/// \return whether \p e folded.
bool Sema_foldConstant(Sema *s, const Expr *e, ConstValue *out);

/// Sema_foldConstant() where Clang allows undefined behaviour: an overflow has the value that
/// wraps. For the constant of a `case`.
///
/// \param s The state.
/// \param e An expression.
/// \param out Receives the value, an integer.
/// \return whether \p e folded.
bool Sema_foldWrapped(Sema *s, const Expr *e, ConstValue *out);

/// What an evaluation for a warning passes over, as Clang's SideEffectsKind (its third kind, only
/// undefined behaviour, is used by no check of Sema).
typedef enum FoldAllow {
  /// SE_NoSideEffects: a side effect or undefined behaviour leaves no value.
  FOLD_STRICT,
  /// SE_AllowSideEffects: both are passed over: `(f(), 3)` is 3, `2147483647 + 1` what it wraps to.
  FOLD_SIDE_EFFECTS,
} FoldAllow;

/// Clang's EvaluateAsInt() outside of a constant expression, for a warning: without a diagnostic,
/// failing if \p e has no value, or depends on one this host cannot compute. A
/// `__builtin_constant_p` of what is not constant has none, but 0 if its operand may have side
/// effects. What is found is kept for the evaluations for warnings after it (SemaConstMemo.c), so
/// that asking for the operands of each operator of a chain costs linear time.
///
/// \param s The state.
/// \param e An expression.
/// \param allow What is passed over.
/// \param out Receives the value, an integer.
/// \return whether \p e folded.
bool Sema_foldForWarning(Sema *s, const Expr *e, FoldAllow allow, ConstValue *out);

/// Clang's EvaluateAsRValue() and EvaluateAsFloat() there: as Sema_foldForWarning(), but for any
/// arithmetic value.
///
/// \param s The state.
/// \param e An expression.
/// \param allow What is passed over.
/// \param out Receives the value, no address.
/// \return whether \p e has a value.
bool Sema_evaluateForWarning(Sema *s, const Expr *e, FoldAllow allow, ConstValue *out);

/// Clang's EvaluateAsBooleanCondition() there: what Sema_foldTruth() finds, for a warning that asks
/// for the operands of each operator in a tree.
///
/// \param s The state.
/// \param e An expression of scalar type.
/// \param truth Receives whether it is true.
/// \return whether that is known; if not, Sema_hasUnknownValue() with FOLD_SIDE_EFFECTS says
///   whether it is for Clang.
bool Sema_truthForWarning(Sema *s, const Expr *e, bool *truth);

/// \param call A call.
/// \return whether it is one of a function that Clang computes and subc does not, as
///   `strlen("abc")` or `__builtin_bitreverse8(1)`, and none of its arguments is never a constant
///   (EXPR_FLAG_NEVER_CONSTANT): Clang may have a value of it (SemaConstObjectSize.c).
bool Sema_isFoldedByClang(const Expr *call);

/// Tell the two reasons apart for which the two above fail: Clang has no value of \p e either, or
/// it may have one that subc does not know. A warning about what is no constant is for the first
/// alone. In the second the value of \p e, or with FOLD_STRICT whether it has one, depends on a
/// call to a function that Clang folds and subc does not, on a value of a floating format that this
/// host lacks, or on an error. What is found is kept for the other evaluations for warnings and
/// taken from them, so that this costs linear time too.
///
/// \param s The state.
/// \param e An expression.
/// \param allow What is passed over.
/// \return whether \p e may have a value that is not known; false if it has a known one. With
///   FOLD_STRICT it is true of `(i, __builtin_bitreverse8(1))` too, which has none.
bool Sema_hasUnknownValue(Sema *s, const Expr *e, FoldAllow allow);

/// Clang's CheckForIntOverflow() of a complete expression in an evaluated context (an
/// initializer): through parentheses and casts to a unary or binary operator, the arguments of
/// a call, the last first (but not those of an atomic operation, see Sema_isAtomicOperation()),
/// and the index of a subscript, each operator is evaluated as Clang's EvaluateForOverflow()
/// evaluates it (side effects and operands without a value do not end it, see
/// Evaluation::ignoreSideEffects), and each evaluated signed operation that overflows is the
/// warning `overflow in expression; result is -2147483648 with type 'int'`, whether the whole is a
/// constant or not (SemaConstCheck.c). Both operands of an assignment of an integer to an object of
/// an integer type are evaluated too, as in Clang.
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
/// Evaluation::ignoreSideEffects): `(i++, p)` has the value of `p`, and `i && 0` is 0. They are not
/// ignored in the operators in a conditional operator whose condition is a call of
/// `__builtin_constant_p` (see Evaluation::foldsOnly).
///
/// \param s The state.
/// \param e An expression.
/// \param truth Receives whether it is true.
/// \return whether it folds; false if it has no value then, is the address of an automatic object
///   or is not of scalar type.
bool Sema_foldTruth(Sema *s, const Expr *e, bool *truth);

/// \param s The state.
/// \param e An expression.
/// \return whether it folds to 0 or to a null pointer, as Sema_foldTruth() folds it.
bool Sema_foldsToFalse(Sema *s, const Expr *e);

/// Evaluate \p e as Sema_foldTruth() does, for its value (Clang's EvaluateAsRValue(), for what a
/// `switch` selects by).
///
/// \param s The state.
/// \param e An expression.
/// \param out Receives the value, an integer.
/// \return whether it has one; not an address converted to an integer.
bool Sema_foldIgnoringEffects(Sema *s, const Expr *e, ConstValue *out);

// ---------------------------------------------------------------------------------------------
// Pointers that must not be null, and those that are not (SemaCallWarn.c)

/// Clang's DiagnoseAlwaysNonNullPointer(): a pointer that is never null used as a truth value, or
/// compared with a null pointer. The value of a call of a function with `returns_nonnull` is
/// `nonnull function call 'f()' will evaluate to 'true' on first encounter`, or `comparison of
/// nonnull function call 'f()' equal to a null pointer is 'false' on first encounter`, with the
/// note `declared 'returns_nonnull' here`; so is a parameter with `nonnull`, its own or that of its
/// function (`nonnull parameter 'p' ...`), unless it was changed before (see
/// Sema_noteModifiedParam()). An address (`&g`), a function or an array is `address of 'g' will
/// always evaluate to 'true'`, `address of function 'f' will always evaluate to 'true'`,
/// `comparison of address of 'g' equal to a null pointer is always false`; for a function with the
/// notes `prefix with the address-of operator to silence this warning` and, if the value of a call
/// without arguments could have been meant, `suffix with parentheses to turn this into a function
/// call`. Not in a macro's replacement list, nor in an argument of a macro if the context is in a
/// replacement list, nor for a truth value without a value because of an error (see
/// EXPR_FLAG_VALUE_UNKNOWN). The parentheses around a truth value are looked through.
///
/// \param s The state.
/// \param e The pointer.
/// \param null What it is compared with; NULL_POINTER_NONE for a truth value.
/// \param isEqual For a comparison, whether it is `==`, not `!=`.
/// \param ctx Where the context is: of a comparison the null pointer.
/// \param again Whether to give the warning again where the operand it is in is built again: not if
///   the conversion is checked again there with the whole expression.
void Sema_warnAlwaysNonNull(
    Sema *s,
    const Expr *e,
    NullPointerKind null,
    bool isEqual,
    SMLoc ctx,
    bool again);

/// Note that a parameter may have another value than the one of the call from here on (Clang's
/// RecordModifiableNonNullParam()): evaluated or not, reached or not.
///
/// \param e The left operand of a simple assignment, or the operand of `&`: a parameter counts
///   without parentheses alone.
void Sema_noteModifiedParam(const Expr *e);

/// Clang's CheckStaticArrayArgument(): an argument of a parameter `T p[static N]` that is a null
/// pointer constant, `null passed to a callee that requires a non-null argument`, or an array with
/// fewer elements, `array argument is too small; contains 2 elements, callee requires at least 3`
/// (of another type with a smaller size: `is of size 8, callee requires at least 12`), with the
/// note `callee declares array parameter as static here`; at once.
///
/// \param s The state.
/// \param param The parameter.
/// \param arg The argument, converted.
/// \param loc Where the warning is: the start of the call.
void Sema_checkStaticArrayArgument(Sema *s, const Decl *param, const Expr *arg, SMLoc loc);

/// Clang's DiagnoseSentinelCalls(): the arguments of a call of something with the attribute
/// `sentinel` lack the null pointer it asks for: `missing sentinel in function call` after the
/// argument that is there, or `not enough variable arguments in 'f' declaration to fit a sentinel`
/// at the `(`, with the note `function has been explicitly marked sentinel here`; at once.
///
/// \param s The state.
/// \param callee What the call names: a function, or an object or a parameter that points to one.
/// \param calleeLoc The start of the called expression.
/// \param lparenLoc The `(`.
/// \param args The arguments as written, before their conversions.
/// \param count Their number.
void Sema_checkSentinel(
    Sema *s,
    const Decl *callee,
    SMLoc calleeLoc,
    SMLoc lparenLoc,
    Expr *const *args,
    unsigned count);

/// Clang's CheckNonNullArguments(): each argument that is a null pointer where the attribute
/// `nonnull` of what is called, or of the parameter of the function called, forbids it is `null
/// passed to a callee that requires a non-null argument`, if control comes to it: at the argument,
/// or at the `)` if `nonnull` is for every pointer.
///
/// \param s The state.
/// \param callee What the call names, as for Sema_checkSentinel().
/// \param args The arguments, converted.
/// \param count Their number.
/// \param rparenLoc The `)`.
void Sema_checkNonNullArguments(
    Sema *s,
    const Decl *callee,
    Expr *const *args,
    unsigned count,
    SMLoc rparenLoc);

/// A null pointer returned from a function with `returns_nonnull`: `null returned from function
/// that requires a non-null return value` at the `return`; at once.
///
/// \param s The state, in a function body.
/// \param loc The `return`.
/// \param value The value, converted.
void Sema_checkReturnedNull(Sema *s, SMLoc loc, const Expr *value);

// ---------------------------------------------------------------------------------------------
// The addresses of local objects that a function returns (SemaReturnAddress.c)

/// Find the addresses of local objects that the initializer of a constant object leads to, for the
/// `return`s that read the object, and keep them in Decl::u.var.addresses. The work is linear in
/// the initializer.
///
/// \param s The state.
/// \param decl The object: with automatic storage duration, of a constant type, its initializer
///   set.
void Sema_findInitAddresses(Sema *s, Decl *decl);

/// Clang's warning `address of stack memory associated with local variable 'x' returned`, for each
/// such address that the value of a `return` leads to, with a note for each constant object whose
/// initializer is on the way. The work is linear in the expression and in what is reported.
///
/// \param s The state.
/// \param value The value, converted to the type of the function's result.
void Sema_checkReturnedAddress(Sema *s, const Expr *value);

#endif // SEMAEXPRINTERNAL_H
