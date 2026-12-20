#ifndef SEMAEXPR_H
#define SEMAEXPR_H

/// \file SemaExpr.h
/// The expressions of sema (SemaExpr.c) and the constant expressions that declarations need
/// (SemaConst.c): the parser hands sema the operands and operators of each expression, which sema
/// builds into typed trees (Expr.h), and asks it for the value of those a declaration needs.

#include "Sema.h"

// ---------------------------------------------------------------------------------------------
// Expressions (SemaExpr.c)
//
// Each function takes operands that are NULL when parsing them failed, after the diagnostic:
// it then returns NULL itself without another diagnostic. It also returns NULL after reporting
// an operand of the wrong type.

/// An integer, floating or character constant. An integer constant has the first type of C11
/// 6.4.4.1p5's list for its suffix and radix that can represent it, else (a decimal constant
/// without `u` too large for `long long`) `unsigned long long` as in Clang; a floating constant
/// the type of its suffix; a character constant `int`, or for a prefix `wchar_t`, `char16_t` or
/// `char32_t` (the target's). A constant whose token has an error has the value 0.
///
/// \param s The state (must not be NULL).
/// \param tok A CTOK_INT_CONST, CTOK_FLOAT_CONST or TOK_CHAR_CONST token (must not be NULL).
/// \return the literal.
Expr *Sema_actOnLiteral(Sema *s, const CToken *tok);

/// An identifier in an expression: a reference to an enumeration constant. An undeclared one is
/// Clang's `use of undeclared identifier 'x'`, unless it is called (\p called) or named
/// `__builtin_...` (a builtin subc does not know). One that names anything else, and those two,
/// are an expression subc does not support yet: \p unsupported is set and nothing is reported
/// (the parser reports the form and skips it, see Sema_reportUnsupportedExpr()).
///
/// \param s The state (must not be NULL).
/// \param id The identifier (must not be NULL).
/// \param range Where it is written.
/// \param called Whether a `(` follows it.
/// \param unsupported Receives whether the expression is a form not supported yet (must not be
///   NULL).
/// \return the reference, or NULL after the error or for a form not supported yet.
Expr *Sema_actOnIdentifier(Sema *s, Ident *id, SMRange range, bool called, bool *unsupported);

/// A parenthesized expression: its type and category are those of \p sub.
///
/// \param s The state (must not be NULL).
/// \param sub The expression between the parentheses, or NULL.
/// \param range From the `(` to past the `)`.
/// \return the node, or NULL.
Expr *Sema_actOnParen(Sema *s, Expr *sub, SMRange range);

/// A unary `+`, `-`, `~`, `!` or GNU `__extension__`. `+` and `-` take an arithmetic operand,
/// `~` an integer one, both promoted (C11 6.5.3.3), and have its promoted type; `!` takes a
/// scalar operand, not converted, as Clang does, and has the type `int`; `__extension__` has its
/// operand's type and category. An operand of another type is Clang's `invalid argument type
/// 'T' to unary expression` at the operator.
///
/// \param s The state (must not be NULL).
/// \param op EXPR_OP_PLUS, EXPR_OP_MINUS, EXPR_OP_NOT or EXPR_OP_LNOT.
/// \param opLoc The operator.
/// \param operand The operand, or NULL.
/// \return the node, or NULL.
Expr *Sema_actOnUnary(Sema *s, ExprOp op, SMLoc opLoc, Expr *operand);

/// A binary operator (C11 6.5.5-6.5.14, 6.5.17), with Clang's warnings on by default for it:
/// a comparison as an operand of `&`, `^` or `|`, `+` or `-` as an operand of a shift, `!x` as
/// the left operand of a comparison or `&`, a constant right operand of `&&` or `||` that is not
/// 0 or 1 (folded as Clang folds it for the warning), `2 ^ N` and `10 ^ N` with literals, and an
/// unused left operand of a comma. Its
/// operands are converted as C requires: the usual
/// arithmetic conversions for `* / % + - < > <= >= == != & ^ |`, the integer promotions of each
/// operand for `<< >>` (the type is the left one's), the promotions for `&& ||` (whose type is
/// `int`), none for the comma (whose type is the right operand's). An operand of the wrong type
/// (not arithmetic, or for `% << >> & ^ |` not an integer) is Clang's `invalid operands to binary
/// expression ('T1' and 'T2')` at the operator.
///
/// \param s The state (must not be NULL).
/// \param op An operator from EXPR_OP_MUL to EXPR_OP_COMMA.
/// \param opLoc The operator.
/// \param lhs The left operand, or NULL.
/// \param rhs The right operand, or NULL.
/// \return the node, or NULL.
Expr *Sema_actOnBinary(Sema *s, ExprOp op, SMLoc opLoc, Expr *lhs, Expr *rhs);

/// The conditional operator (C11 6.5.15) on a scalar condition (promoted) and arithmetic
/// operands, converted by the usual arithmetic conversions, whose type it has. A condition
/// whose truth is known from integer constants (`1 << 2`, `(1 ? 2 : 3)`) is Clang's
/// `converting the result of ... to a boolean always evaluates to ...`. Operands of
/// another type are Clang's `invalid operands to binary expression ('T1' and 'T2')` at the `?`.
///
/// \param s The state (must not be NULL).
/// \param cond The condition, or NULL.
/// \param questionLoc The `?`.
/// \param lhs The second operand, or NULL.
/// \param colonLoc The `:`.
/// \param rhs The third operand, or NULL.
/// \return the node, or NULL.
Expr *
Sema_actOnConditional(Sema *s, Expr *cond, SMLoc questionLoc, Expr *lhs, SMLoc colonLoc, Expr *rhs);

/// GNU `a ?: b`: the conditional operator whose second operand is the value of its condition
/// (see Expr::u.conditional), its type the usual arithmetic conversions of the promoted
/// condition and the third operand. Clang's extension `use of GNU ?: conditional expression
/// extension, omitting middle operand` at the `:`.
///
/// \param s The state (must not be NULL).
/// \param cond The condition, or NULL.
/// \param questionLoc The `?`.
/// \param colonLoc The `:`.
/// \param rhs The third operand, or NULL.
/// \return the node, or NULL.
Expr *Sema_actOnGnuConditional(Sema *s, Expr *cond, SMLoc questionLoc, SMLoc colonLoc, Expr *rhs);

/// Convert an expression to `_Bool` (Clang's PerformContextuallyConvertToBool() in C): an
/// implicit conversion node, unless it is a `_Bool` already.
///
/// \param s The state (must not be NULL).
/// \param e An expression of arithmetic type (must not be NULL).
/// \return \p e, or its conversion.
Expr *Sema_convertToBool(Sema *s, Expr *e);

/// \param type The type name of a cast.
/// \return whether the cast is an expression subc does not support yet: a cast to a type other
///   than an integer type (a complete enumeration included).
bool Sema_isUnsupportedCast(QualType type);

/// A cast `(T)e` to an integer type (a complete enumeration included, see
/// Sema_isUnsupportedCast()) of an arithmetic operand. The node has the type without its
/// qualifiers, as in Clang.
///
/// \param s The state (must not be NULL).
/// \param lparenLoc The `(`.
/// \param type The type name, an integer type.
/// \param operand The operand, or NULL.
/// \return the node, or NULL.
Expr *Sema_actOnCast(Sema *s, SMLoc lparenLoc, QualType type, Expr *operand);

/// `sizeof` or `_Alignof` (any spelling) of a type name, with the type `size_t`. A function
/// type and `void` are Clang's extension `invalid application of 'sizeof' to a function type`
/// (`a void type`; `alignof` for the other operator), which counts their size and alignment as
/// 1; an incomplete type is the error `invalid application of 'sizeof' to an incomplete type
/// 'T'`.
///
/// \param s The state (must not be NULL).
/// \param spelling KW_sizeof, KW__Alignof, KW___alignof or KW___alignof__.
/// \param kwLoc The keyword.
/// \param type The type name.
/// \param end Past the `)`.
/// \return the node, or NULL after an error.
Expr *Sema_actOnTraitType(Sema *s, Keyword spelling, SMLoc kwLoc, QualType type, SMLoc end);

/// `sizeof` or `_Alignof` (any spelling) of an expression, with the type `size_t`, checked as
/// Sema_actOnTraitType() checks the expression's type. `_Alignof` so spelled is Clang's
/// extension warning `'_Alignof' applied to an expression is a GNU extension`; `__alignof` and
/// `__alignof__` are silent.
///
/// \param s The state (must not be NULL).
/// \param spelling KW_sizeof, KW__Alignof, KW___alignof or KW___alignof__.
/// \param kwLoc The keyword.
/// \param operand The operand, or NULL.
/// \return the node, or NULL.
Expr *Sema_actOnTraitExpr(Sema *s, Keyword spelling, SMLoc kwLoc, Expr *operand);

/// Report an expression form that subc does not support yet: the error `expressions of this
/// kind are not supported yet`.
///
/// \param s The state (must not be NULL).
/// \param loc Where the expression starts.
void Sema_reportUnsupportedExpr(Sema *s, SMLoc loc);

/// \param e An expression (must not be NULL).
/// \param value Receives the value when the function returns true (must not be NULL).
/// \return whether \p e is an integer constant written as such, under parentheses (Clang's
///   warnings ask about such literals).
bool Sema_literalValue(const Expr *e, uint64_t *value);

// ---------------------------------------------------------------------------------------------
// Constant expressions (SemaConst.c)

/// Where a declaration needs the value of a constant expression, and so which of Clang 18's
/// rules apply. Every context takes an integer constant expression (C11 6.6p6, as Clang decides
/// it), with Clang's warning `overflow in expression; result is V with type 'T'` at each of its
/// evaluated operations that overflows, but CONST_ATTRIBUTE_ARG; they differ in what they make
/// of another expression, which is evaluated with Clang's evaluator's rules.
typedef enum ConstContext {
  /// The bound of an array outside a structure or union. Any other bound makes a variable length
  /// array, without a diagnostic: a declaration at file scope then folds it, or reports it, at
  /// its name (see Sema_foldVariablyModified()). A bound of another type than an integer type
  /// is Clang's error `size of array has non-integer type 'T'`.
  CONST_ARRAY_SIZE_FILE,
  /// The bound of an array in a member of a structure or union: as CONST_ARRAY_SIZE_FILE (the
  /// member reports what it cannot fold with its own text).
  CONST_ARRAY_SIZE_FIELD,
  /// The value of an enumeration constant: GNU folding. A value the evaluator folds is accepted
  /// with Clang's `expression is not an integer constant expression; folding it to a constant is
  /// a GNU extension` (an extension, off by default) and the evaluator's note; one it cannot fold
  /// is the error `expression is not an integer constant expression`, with its note. Another
  /// type than an integer type is the error `integer constant expression must have integer
  /// type, not 'T'`.
  CONST_ENUMERATOR,
  /// The width of a bit-field: as CONST_ENUMERATOR.
  CONST_BIT_WIDTH,
  /// The condition of `_Static_assert`, converted to `_Bool` by the caller: as CONST_ENUMERATOR,
  /// but its error is `static assertion expression is not an integral constant expression`.
  CONST_STATIC_ASSERT,
  /// The operand of `_Alignas` or of the `aligned` attribute: no folding. Any other expression,
  /// and another type than an integer type, is the error `'aligned' attribute requires integer
  /// constant`, with the evaluator's note.
  CONST_ALIGNMENT,
  /// An integer argument of another attribute: no folding and no diagnostic of the evaluation,
  /// not even an overflow warning (the attribute reports a failure with its name, as Clang's
  /// do).
  CONST_ATTRIBUTE_ARG,
} ConstContext;

/// What Sema_checkConstant() made of an expression.
typedef enum ConstStatus {
  /// An integer constant expression; its value is given.
  CONST_STATUS_ICE,
  /// Not an integer constant expression, but the context folds it, and its value is given: GNU
  /// folding (reported), or for an array bound the fold of a declaration at file scope, which
  /// fails on undefined behaviour (nothing reported; the value may be negative).
  CONST_STATUS_FOLDED,
  /// Not an integer constant expression, and not folded: reported, but for an array bound and
  /// CONST_ATTRIBUTE_ARG.
  CONST_STATUS_NOT_CONSTANT,
  /// Not of an integer type (reported, but for CONST_ATTRIBUTE_ARG), or depending on a value
  /// this host cannot compute (always reported): subc's own error `constant expression cannot be
  /// evaluated on this host`, with the note that names the floating type whose format the host
  /// lacks (see CONST_PROBLEM_NOT_EVALUABLE).
  CONST_STATUS_INVALID,
} ConstStatus;

/// Evaluate a constant expression where a declaration needs its value, with Clang 18's rules for
/// \p ctx (see ConstContext). The integer-constant-expression status is Clang's (its
/// CheckICE()): an operand of floating type only as a floating literal (under parentheses) cast
/// to an integer type that can represent its value; a `/` or `%` whose right operand is 0, `MIN
/// / -1` and the comma only where they are not evaluated. The value is the evaluator's: every
/// operation is ConstValue's (ConstValue.h), `&&`, `||` and `?:` do not evaluate the operand they
/// skip, and the problems are kept as Clang keeps its notes (ConstEvalState), the note of a
/// failure on an operand that is not a constant becoming the location of the error, as in Clang.
///
/// \param s The state (must not be NULL).
/// \param e The expression (must not be NULL).
/// \param ctx Where it is.
/// \param out Receives the value for CONST_STATUS_ICE and CONST_STATUS_FOLDED, of the type of
///   \p e (must not be NULL).
/// \return what the expression is.
ConstStatus Sema_checkConstant(Sema *s, Expr *e, ConstContext ctx, ConstValue *out);

/// The alignment of the operand of `aligned` or `_Alignas` for a declaration, with Clang's
/// errors (its AddAlignedAttr()): the operand is checked as CONST_ALIGNMENT (see
/// Sema_checkConstant()), its bits read as an unsigned number; 0 is the natural alignment for
/// `_Alignas`; any other value that is not a power of 2 is `requested alignment is not a power
/// of 2`, one above 2^32 `requested alignment must be 4294967296 bytes or smaller`, both at
/// \p loc.
///
/// \param s The state (must not be NULL).
/// \param e The operand (must not be NULL).
/// \param loc The attribute's name or the `_Alignas` keyword.
/// \param isAlignas Whether it is `_Alignas`.
/// \param align Receives the alignment, capped at TYPE_MAX_ALIGN (must not be NULL).
/// \return false after an error.
bool Sema_checkAlignment(Sema *s, Expr *e, SMLoc loc, bool isAlignas, unsigned *align);

/// What Sema_foldVariablyModified() made of a type.
typedef enum VMFold {
  /// The type is not variably modified.
  VM_FOLD_NONE,
  /// Every variable length array in it was folded to a constant array.
  VM_FOLD_FOLDED,
  /// A bound did not fold.
  VM_FOLD_NOT_CONSTANT,
  /// A bound folded to a negative value.
  VM_FOLD_NEGATIVE,
  /// A bound folded to a value that makes its array too large (see QualType_isTooLarge()).
  VM_FOLD_TOO_LARGE,
} VMFold;

/// \param t A type.
/// \return whether it is variably modified: a variable length array, or a pointer to or an array
///   of a variably modified type.
bool Sema_isVariablyModified(QualType t);

/// \param t A type.
/// \return whether it is a variable length array, or an array of arrays one of which is (Clang's
///   choice of `variable length array declaration not allowed at file scope` over `variably
///   modified type declaration not allowed at file scope`).
bool Sema_isVariableLengthArray(QualType t);

/// Fold the variable length arrays of the variably modified type of a declaration that cannot
/// have one (at file scope, a member), as Clang's TryToFixInvalidVariablyModifiedType() does:
/// through pointers and arrays, the bound of each variable length array, the innermost first,
/// is folded as Clang's EvaluateAsInt() folds it (a failure, undefined behaviour or a value this
/// host cannot compute make it fail), and must be neither negative nor so large that its array
/// is too large. Nothing is reported.
///
/// \param s The state (must not be NULL).
/// \param t The type.
/// \param fixed Receives the type with constant arrays for VM_FOLD_FOLDED, its sugar dropped
///   above the innermost variable length array (must not be NULL).
/// \param bound Receives, for VM_FOLD_TOO_LARGE, the bound that makes its array too large
///   (must not be NULL).
/// \return what was made of the type.
VMFold Sema_foldVariablyModified(Sema *s, QualType t, QualType *fixed, ConstValue *bound);

#endif // SEMAEXPR_H
