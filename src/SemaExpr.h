#ifndef SEMAEXPR_H
#define SEMAEXPR_H

/// \file SemaExpr.h
/// The expressions of sema (SemaExpr.c, and SemaExprTrait.c, SemaExprBinary.c, SemaExprCond.c and
/// the others named at their functions) and the constant expressions that declarations need
/// (SemaConst.c): the parser hands sema the operands and operators of each expression, which sema
/// builds into typed trees (Expr.h), and asks it for the value of those a declaration needs.

#include "Sema.h"

// ---------------------------------------------------------------------------------------------
// Expressions (SemaExpr.c)
//
// An error leaves of an expression what it leaves in Clang, an expression or nothing, and the
// parser goes on or skips by that alone. NULL is "nothing is left": after an error for which Clang
// keeps no expression, or over an operand that is NULL (nothing more is reported then). An error
// for which Clang keeps one returns it: a recovery expression over the operands as written (see
// Sema_recoveryExpr()), or, where Clang goes on with what was meant (a typo corrected, a function
// declared implicitly, the other one of `.` and `->`), that. Their own errors leave nothing of
// subscripts, casts, `sizeof` and `_Alignof`, `_Generic`, the builtins that are keywords, compound
// literals, malformed constants and strings; of the other operators, calls, members and identifiers
// they leave a node. What Clang makes of an undeclared identifier is for the parser to ask (see
// Sema_openUndeclared()).
//
// An operand may be an expression with an error in it. One whose type depends on the error is not
// checked (see Expr_isUnchecked()): the node over it has its operands as they are, without a
// diagnostic but for what another operand says by itself (an overload set in `f + bad`, of which
// nothing selects a function). As in Clang, the unary `+`, `-`, `~` and `!`, member accesses,
// subscripts and the constructs that convert an operand before they look at it go by the type it
// shows, if it shows one: `-(s = bad)` is reported. One whose value alone depends on the error is
// checked as any other, and has no value where a constant is asked for, about which nothing is
// reported.

/// What stands for an expression with an error (Clang's RecoveryExpr): an lvalue of the type
/// TY_UNKNOWN, with the three marks of Expr::flags EXPR_ERROR_MARKS has. Reports nothing.
///
/// \param s The state (must not be NULL).
/// \param range Where the expression is written.
/// \param loc Where diagnostics about it as an operand would point.
/// \param subs The operands it was made of that are left, none NULL; copied into its
///   arena. May be NULL if \p count is 0.
/// \param count Their number.
/// \return the node (SemaRecovery.c).
Expr *Sema_recoveryExpr(Sema *s, SMRange range, SMLoc loc, Expr *const *subs, size_t count);

/// An integer, floating or character constant. An integer constant has the first type of C11
/// 6.4.4.1p5's list for its suffix and radix that can represent it, else (a decimal constant
/// without `u` too large for `long long`) `unsigned long long` as in Clang; a floating constant
/// the type of its suffix; a character constant `int`, or for a prefix `wchar_t`, `char16_t` or
/// `char32_t` (the target's). One with an error that Clang corrects (a bad escape sequence, an
/// integer too large) has the value the token has.
///
/// \param s The state (must not be NULL).
/// \param tok A CTOK_INT_CONST, CTOK_FLOAT_CONST or TOK_CHAR_CONST token (must not be NULL).
/// \return the literal, or NULL for a malformed one (CTOKEN_FLAG_UNUSABLE).
Expr *Sema_actOnLiteral(Sema *s, const CToken *tok);

/// How the parser sees an identifier in an expression, which typo correction needs.
typedef struct IdentifierContext {
  /// Whether a `(` follows it.
  bool called;
  /// Whether it is the first token in parentheses, where a type name may start: the type
  /// specifiers are then candidates of typo correction.
  bool typeCast;
  /// Whether a `)` follows it.
  bool beforeRParen;
  /// Whether a `break` may be there, were it a statement.
  bool canBreak;
  /// Whether a `continue` may be there.
  bool canContinue;
  /// Whether a `case` or a `default` may be there.
  bool canCase;
} IdentifierContext;

/// An identifier in an expression (it does not name a typedef): a reference to an enumeration
/// constant, an object or a parameter (an lvalue), a function (a function designator), a builtin
/// function sema knows (see SemaBuiltinInternal.h), or an overload set of more than one function
/// with the `overloadable` attribute (EXPR_OVERLOAD_REF). An undeclared one that is called is
/// declared implicitly as `int ()`, made visible in the innermost block, with Clang's default error
/// `call to undeclared function 'f'; ISO C99 and later do not support implicit function
/// declarations`
/// (with the notes `did you mean 'g'?` and `'g' declared here` for a function it may have meant,
/// see Sema_correctFunction()), or `use of unknown builtin '__builtin_x'` for a name of that form;
/// any other undeclared one is the error `use of undeclared identifier 'x'`, with Clang's typo
/// correction (see Sema_correctIdentifier()): `...; did you mean 'y'?` and the note `'y' declared
/// here`, the reference then made to `y`; for a keyword suggested, a reference to an empty
/// overload set if a `)` follows (Clang's recovery), else the keyword the parser takes in place of
/// the identifier, whether an expression may start with it or not; without a correction, a recovery
/// expression. An invalid declaration is one too, without a diagnostic.
///
/// \param s The state (must not be NULL).
/// \param id The identifier (must not be NULL).
/// \param range Where it is written.
/// \param ctx How it is used (must not be NULL).
/// \param replacement Receives the name of the keyword the parser must take in place of the
///   identifier, or NULL.
/// \return the reference or the recovery expression; NULL with \p replacement.
Expr *Sema_actOnIdentifier(
    Sema *s,
    Ident *id,
    SMRange range,
    const IdentifierContext *ctx,
    const char **replacement);

/// A string literal (C11 6.4.5), adjacent ones joined: an lvalue of type array of `char` (also
/// for `u8`), of the target's wchar_t, char16_t or char32_t, of the length of its contents and
/// the terminating NUL. Its contents are copied into its arena (Sema::cur).
///
/// \param s The state (must not be NULL).
/// \param tok A TOK_STRING token (must not be NULL).
/// \return the literal, or NULL for a malformed one (CTOKEN_FLAG_UNUSABLE).
Expr *Sema_actOnStringLiteral(Sema *s, const CToken *tok);

/// The predefined identifier `__func__` (C11 6.4.2.2), or GNU `__FUNCTION__` or
/// `__PRETTY_FUNCTION__`, outside a function as Clang makes it: Clang's warning `predefined
/// identifier is only valid inside function`, and an lvalue of type `const char[N]` for the
/// string `""` (`"top level"` for `__PRETTY_FUNCTION__`).
///
/// \param s The state (must not be NULL).
/// \param kind Which one it is.
/// \param range Where it is written.
/// \return the node.
Expr *Sema_actOnPredefined(Sema *s, PredefinedKind kind, SMRange range);

/// A subscript `a[i]` or `i[a]` (C11 6.5.2.1): each operand takes its default conversions; one
/// must be a pointer to a complete object type (or `void`: the extension `subscript of a pointer
/// to void is a GNU extension`, the result a value, as Clang makes it), the other an integer. The
/// result is an lvalue of the type pointed to. Clang's errors: `subscripted value is not an array,
/// pointer, or vector`, `array subscript is not an integer` (at the `[`), `subscript of pointer
/// to function type 'T'` (at the base), `subscript of pointer to incomplete type 'T'`.
///
/// \param s The state (must not be NULL).
/// \param lhs The operand before the `[`, or NULL.
/// \param lbracketLoc The `[`.
/// \param rhs The operand in the brackets, or NULL.
/// \param rbracket The `]`.
/// \return the node, or NULL.
Expr *Sema_actOnSubscript(Sema *s, Expr *lhs, SMLoc lbracketLoc, Expr *rhs, SMRange rbracket);

/// A call (C11 6.5.2.2), with Clang's diagnostics (SemaExprCall.c). The callee takes its default
/// conversions (a builtin function its own, BuiltinFnToFnPtr) and must be a pointer to a function
/// or a block pointer, else Clang's `called object type 'T' is not a function or function pointer`
/// at the `(`; a reference to an overload set calls the member overload resolution chooses (its
/// errors `call to 'f' is ambiguous` and `no matching function for call to 'f'`, with notes at the
/// candidates). With a prototype, the number of arguments must be the parameters' (`too few
/// arguments to function call, expected 2, have 1` at the `)`, `too many ...` at the first one too
/// many, with `'f' declared here`), each argument with a parameter takes the assignment
/// conversion (see Sema_checkAssignment()), with the note at the parameter; the others, and those
/// of a function without a prototype (Clang's warning `passing arguments to 'f' without a
/// prototype is deprecated ...` at the `(`), take the default argument promotions (an incomplete
/// type is `argument type 'T' is incomplete`). The type is the function's return type,
/// unqualified.
///
/// \param s The state (must not be NULL).
/// \param callee The called expression, or NULL.
/// \param lparenLoc The `(`.
/// \param args The arguments, none NULL; copied.
/// \param count Their number.
/// \param rparen The `)`.
/// \return the node, or NULL.
Expr *Sema_actOnCall(
    Sema *s,
    Expr *callee,
    SMLoc lparenLoc,
    Expr *const *args,
    unsigned count,
    SMRange rparen);

/// A member access `s.m` or `p->m` (C11 6.5.2.3): the member found also through anonymous
/// members (each access to an anonymous member a node of its own, flagged implicit), of the
/// member's type with the qualifiers of the structure; `.` an lvalue if its operand is one,
/// `->` (whose operand takes its default conversions) always. Clang's errors: `member reference
/// base type 'T' is not a structure or union`, `member reference type 'T' is a pointer; did you
/// mean to use '->'?` (`is not a pointer; did you mean to use '.'?`), `member reference type 'T'
/// is not a pointer`, `incomplete definition of type 'T'`, `no member named 'm' in 'T'` (with
/// `; did you mean 'n'?` and the note `'n' declared here` for a member it may have meant, see
/// Sema_correctMember(), the access then made to that member). After the wrong one of `.` and
/// `->`, the access is made with the other: `s->m` is then a member of the value of `s`, no
/// lvalue. A function that takes no arguments and returns what the operator is for is `base of
/// member reference is a function; perhaps you meant to call it with no arguments?`, the access
/// then made to the result of that call.
///
/// \param s The state (must not be NULL).
/// \param base The operand, or NULL.
/// \param arrow Whether it is `->`.
/// \param opLoc The `.` or `->`.
/// \param name The member's name (must not be NULL).
/// \param nameRange Where it is written.
/// \return the node, or NULL.
Expr *Sema_actOnMember(
    Sema *s,
    Expr *base,
    bool arrow,
    SMLoc opLoc,
    const Ident *name,
    SMRange nameRange);

/// Prefix or postfix `++` or `--` (C11 6.5.2.4, 6.5.3.1) of a modifiable lvalue of arithmetic or
/// pointer type, not converted; the type is the operand's, unqualified. Another type is Clang's
/// `cannot increment value of type 'T'` (`decrement`); a pointer to `void`, a function or an
/// incomplete type as for pointer arithmetic (see Sema_checkArithmeticPointer()); a complex
/// value the extension `ISO C does not support '++'/'--' on complex integer type 'T'`; an operand
/// that is not modifiable the errors of Sema_checkModifiableLvalue().
///
/// \param s The state (must not be NULL).
/// \param op From EXPR_OP_PRE_INC to EXPR_OP_POST_DEC.
/// \param opRange The operator.
/// \param operand The operand, or NULL.
/// \return the node, or NULL.
Expr *Sema_actOnIncDec(Sema *s, ExprOp op, SMRange opRange, Expr *operand);

/// An assignment (C11 6.5.16) to a modifiable lvalue (see Sema_checkModifiableLvalue()), not
/// converted (SemaExprAssign.c): `=` converts the right operand to the left operand's type by the
/// assignment conversion (see Sema_checkAssignment(), its diagnostics at the `=`; Clang's warning
/// for `x =- 1`); a compound assignment checks the binary operator's operands first, then that the
/// left operand is modifiable, then the assignment constraints of the operation's type (kept as
/// EXPR_ASSIGN's computeType) to the left operand's. The type is the left operand's, unqualified.
///
/// \param s The state (must not be NULL).
/// \param op EXPR_OP_ASSIGN or a compound assignment.
/// \param opLoc The operator.
/// \param lhs The left operand, or NULL.
/// \param rhs The right operand, or NULL.
/// \return the node, or NULL.
Expr *Sema_actOnAssign(Sema *s, ExprOp op, SMLoc opLoc, Expr *lhs, Expr *rhs);

/// A generic selection (C11 6.5.1.1): the association whose type is compatible with the type of
/// the controlling expression after its lvalue conversion (or, a Clang extension, with the
/// controlling type name, Clang's `passing a type argument as the first operand to '_Generic' is
/// a Clang extension` at it), else the `default` one; the node has the type and value category
/// of its expression. None is Clang's `controlling expression type 'T' not compatible with any
/// generic association type` at the controlling operand. The type names are checked first, as
/// Clang does (incomplete, not an object type, compatible with an earlier one's: errors; an array
/// or qualified type with a controlling expression: `... will never be selected ...`); side
/// effects in the controlling expression are `expression with side effects has no effect in an
/// unevaluated context`.
///
/// \param s The state (must not be NULL).
/// \param kwLoc The `_Generic`.
/// \param control The controlling expression, not converted; NULL for a type name.
/// \param controlType The controlling type name; a NULL type for an expression.
/// \param controlLoc Where the controlling operand starts (of a type name, its type specifier).
/// \param assocs The associations, no expression NULL; copied.
/// \param count Their number.
/// \param end Past the `)`.
/// \return the node, or NULL.
Expr *Sema_actOnGeneric(
    Sema *s,
    SMLoc kwLoc,
    Expr *control,
    QualType controlType,
    SMLoc controlLoc,
    GenericAssoc *assocs,
    unsigned count,
    SMLoc end);

/// `__builtin_choose_expr(c, a, b)`: \p lhs if the integer constant expression \p cond is not 0,
/// else \p rhs, not converted; the node has the chosen operand's type and value category.
/// Another condition is Clang's `'__builtin_choose_expr' requires a constant expression`.
///
/// \param s The state (must not be NULL).
/// \param kwLoc The keyword.
/// \param cond The condition, or NULL.
/// \param lhs The second operand, or NULL.
/// \param rhs The third operand, or NULL.
/// \param end Past the `)`.
/// \return the node, or NULL.
Expr *Sema_actOnChooseExpr(Sema *s, SMLoc kwLoc, Expr *cond, Expr *lhs, Expr *rhs, SMLoc end);

/// `__builtin_types_compatible_p(T, U)`: an `int`, 1 if the unqualified types are compatible.
///
/// \param s The state (must not be NULL).
/// \param kwLoc The keyword.
/// \param a The first type name.
/// \param b The second type name.
/// \param end Past the `)`.
/// \return the node.
Expr *Sema_actOnTypesCompatible(Sema *s, SMLoc kwLoc, QualType a, QualType b, SMLoc end);

/// `__builtin_va_arg(list, T)`: of type \p type, unqualified; a `va_list` of array type is used
/// through the pointer it decays to; another must be a modifiable lvalue (see
/// Sema_checkModifiableLvalue(), the errors at the keyword: `cannot assign to variable 'ap' with
/// const-qualified type ...`). An operand of another type is Clang's `first argument to 'va_arg'
/// is of type 'T' and not 'va_list'`.
///
/// Of \p type, at its specifier: an incomplete type is Clang's error `second argument to 'va_arg'
/// is of incomplete type 'T'`; a function type, an atomic type or an array of atomic elements its
/// `... is of non-POD type 'T'`, an error by default (WARN_NON_POD_VARARGS), which leaves the
/// expression, a function designator or, of an atomic type, a value of the type it wraps. Where
/// the expression is evaluated, a type that the default argument promotions change draws a warning
/// (WARN_VARARGS): `... is of promotable type 'char'; this va_arg has undefined behavior because
/// arguments will be promoted to 'int'`.
///
/// \param s The state (must not be NULL).
/// \param kwLoc The keyword.
/// \param list The `va_list` operand, or NULL.
/// \param type The type name.
/// \param typeLoc Where its type specifier is.
/// \param end Past the `)`.
/// \return the node, or NULL.
Expr *Sema_actOnVaArg(Sema *s, SMLoc kwLoc, Expr *list, QualType type, SMLoc typeLoc, SMLoc end);

/// A component of the member designator of `__builtin_offsetof` as written.
typedef struct OffsetOfDesignator {
  /// Whether it is a member name rather than a subscript.
  bool isField;
  /// The member name.
  const Ident *name;
  /// The member name, or the brackets.
  SMRange range;
  /// Where it starts: the `.` (the member name of the first one, which has none), or the `[`.
  SMLoc startLoc;
  /// Where Clang's diagnostics about it point: the member name, or the `]`.
  SMLoc endLoc;
  /// The index of a subscript, not converted.
  Expr *index;
} OffsetOfDesignator;

/// `__builtin_offsetof(T, designator)`, of type size_t: each member found through anonymous
/// members, each index converted. Clang's errors: `offsetof requires struct, union, or class
/// type, 'T' invalid`, `offsetof of incomplete type 'T'` (also of the type of a member, at the `.`
/// of the next one), `no member named 'm' in 'S'` (at the
/// keyword, the tag without its keyword, `struct (unnamed at t.c:1:8)` for an anonymous one),
/// `offsetof requires array type, 'T' invalid` (at the
/// `]`), `array subscript is not an integer`, `cannot compute offset of bit-field 'b'` with the
/// note `bit-field is declared here`.
///
/// \param s The state (must not be NULL).
/// \param kwLoc The keyword.
/// \param type The type name.
/// \param parts The components as written.
/// \param count Their number.
/// \param end Past the `)`.
/// \return the node, or NULL after an error.
Expr *Sema_actOnOffsetOf(
    Sema *s,
    SMLoc kwLoc,
    QualType type,
    const OffsetOfDesignator *parts,
    unsigned count,
    SMLoc end);

/// Report a GNU statement expression, at file scope as Clang does: the extension `use of GNU
/// statement expression extension` at the `{`, then the error `statement expression not allowed
/// at file scope` at the `(`; in a function body that it is not supported yet.
///
/// \param s The state (must not be NULL).
/// \param lparenLoc The `(`.
/// \param lbraceLoc The `{`.
void Sema_reportStatementExpression(Sema *s, SMLoc lparenLoc, SMLoc lbraceLoc);

/// The type `__typeof__ ( expression )` (see TypeTable_typeofExpr()), printed as Clang prints it
/// (`typeof (x)`): the expression's type, qualifiers, arrays and functions kept. A bit-field is
/// Clang's `invalid application of 'typeof' to bit-field`, an overload set or a builtin function
/// not called as for `sizeof`, at the operand (its `(`).
///
/// Of a parameter `int a[n]`, `__typeof__(a)` is `int *` (C11 6.7.6.3p7), which is not variably
/// modified: `extern __typeof__(a) x;`, a member of that type and a function that returns it are
/// valid, as in GCC. Clang rejects them.
///
/// \param s The state (must not be NULL).
/// \param e The operand, its parentheses included, or NULL.
/// \param lparenLoc The `(`.
/// \return the type, also of an expression with an error that shows it; a NULL type after an error
///   and for one that is not checked (see Expr_isUnchecked()).
QualType Sema_actOnTypeofExpr(Sema *s, Expr *e, SMLoc lparenLoc);

/// A parenthesized expression: its type and category are those of \p sub.
///
/// \param s The state (must not be NULL).
/// \param sub The expression between the parentheses, or NULL.
/// \param range From the `(` to past the `)`.
/// \return the node, or NULL.
Expr *Sema_actOnParen(Sema *s, Expr *sub, SMRange range);

/// The parenthesized expressions right after a cast, `(T)(a, b)`, which Clang parses as a list: the
/// parenthesized expression whose comma operators, all at the `(`, are made of them here.
///
/// \param s The state (must not be NULL).
/// \param items The expressions, none NULL.
/// \param count Their number, not 0.
/// \param range From the `(` to past the `)`.
/// \param correctedAt The index of the first of them with a corrected name in it, from which on
///   Sema_actOnBinary()'s \c isCorrected is true for each comma; \p count or more if there is none,
///   or if Clang corrects the names in the list before it makes the commas.
/// \return the node; NULL after an error in a comma operator.
Expr *
Sema_actOnParenList(Sema *s, Expr *const *items, size_t count, SMRange range, size_t correctedAt);

/// A prefix operator: `+` and `-` take an arithmetic operand, `~` an integer (or complex) one,
/// promoted (C11 6.5.3.3), and have its promoted type; `!` takes a scalar operand with its
/// default conversions only, as Clang does, and has the type `int`; `__extension__` has its
/// operand's type and category; `&`, `*`, `++` and `--` are Sema_actOnIncDec()'s and sema's own
/// (see SemaExprInternal.h). An operand of another type is Clang's `invalid argument type 'T' to
/// unary expression` at the operator.
///
/// \param s The state (must not be NULL).
/// \param op A unary operator other than the postfix ones.
/// \param opLoc The operator.
/// \param operand The operand, or NULL.
/// \param addressOfOperand Whether the operator is itself the operand of a unary `&`, with no
///     parentheses between them, as the `*` of `&*p` is: Clang does not warn there that a
///     pointer to `void` is dereferenced.
/// \return the node, or NULL.
Expr *Sema_actOnUnary(Sema *s, ExprOp op, SMLoc opLoc, Expr *operand, bool addressOfOperand);

/// A binary operator (C11 6.5.5-6.5.14, 6.5.17), its operands taking their default conversions
/// and integer promotions, with the pointer forms of `+`, `-` (pointer and integer, two
/// pointers to compatible types: ptrdiff_t; `void *` and function pointers as GNU extensions), the
/// comparisons (the null pointer constant or integer converted to the pointer's type, two
/// pointers to different types the right one to the left one's, with Clang's warnings about
/// distinct pointer types, pointers and integers, function pointers) and `&&`, `||` (scalar
/// operands), with Clang's warnings on by default for it (SemaExprBinary.c):
/// a comparison as an operand of `&`, `^` or `|`, `+` or `-` as an operand of a shift, `!x` as
/// the left operand of a comparison or `&`, a constant right operand of `&&` or `||` that is not
/// 0 or 1 (folded as Clang folds it for the warning), `2 ^ N` and `10 ^ N` with literals, and an
/// unused left operand of a comma. Its
/// operands are converted as C requires: the usual
/// arithmetic conversions for `* / % + - < > <= >= == != & ^ |`, the integer promotions of each
/// operand for `<< >>` (the type is the left one's), the promotions for `&& ||` (whose type is
/// `int`), none for the comma (whose type is the right operand's). An operand of the wrong type
/// (not arithmetic, or for `% << >> & ^ |` not an integer) is Clang's `invalid operands to binary
/// expression ('T1' and 'T2')` at the operator. In an evaluated expression (see
/// EVAL_EVALUATED), a division by zero, a shift count out of range and an index out of bounds
/// are Clang's warnings.
///
/// \param s The state (must not be NULL).
/// \param op An operator from EXPR_OP_MUL to EXPR_OP_COMMA.
/// \param opLoc The operator.
/// \param lhs The left operand, or NULL.
/// \param rhs The right operand, or NULL.
/// \param isCorrected Whether a name in the operands was corrected that no place in them has taken
///   (see Sema_hasCorrected()): Clang says nothing of the unused left operand of such a comma (see
///   Sema_warnUnusedLeft()).
/// \return the node, or NULL.
Expr *Sema_actOnBinary(Sema *s, ExprOp op, SMLoc opLoc, Expr *lhs, Expr *rhs, bool isCorrected);

/// The conditional operator (C11 6.5.15) on a scalar condition (promoted) and operands that
/// take their default conversions (SemaExprCond.c): of arithmetic types the usual arithmetic
/// conversions; the same structure or union; `void` (on one side only, a C99 extension); a pointer
/// and a null pointer constant, the pointer's type; a pointer to `void` and an object pointer,
/// `void *` with the qualifiers of both; two pointers (or block pointers) to compatible types, the
/// composite type, otherwise `void *` with Clang's warning `pointer type mismatch ('T1' and 'T2')`;
/// a pointer and an integer, the pointer's type with `pointer/integer type mismatch in conditional
/// expression`. Others are Clang's `incompatible operand types ('T1' and 'T2')` at the `?`; a
/// condition not scalar `used type 'T' where arithmetic or pointer type is required`, also at the
/// `?`. A condition whose truth is known from integer constants (`1
/// << 2`, `(1 ? 2 : 3)`) is Clang's `converting the result of ... to a boolean always evaluates to
/// ...`.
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

/// GNU `a ?: b` (SemaExprCond.c): the conditional operator whose second operand is the value of
/// its condition (EXPR_OPAQUE_VALUE), its type that of Sema_actOnConditional() for the
/// converted condition and the third operand. Clang's extension `use of GNU ?: conditional
/// expression extension, omitting middle operand` at the `:`.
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
/// \param e An expression of scalar type, converted (must not be NULL).
/// \return \p e, or its conversion.
Expr *Sema_convertToBool(Sema *s, Expr *e);

/// The value of an enumerator that is an atomic object: Clang converts it before it looks at its
/// type.
///
/// \param s The state.
/// \param e An expression (must not be NULL).
/// \return the value read from \p e, of the type the atomic type holds, or \p e if it has no
///   atomic type.
Expr *Sema_readIfAtomic(Sema *s, Expr *e);

/// A cast `(T)e` (C11 6.5.4) to `void`, a scalar type, or (GNU) a structure or union of the
/// operand's type or a union with a member of it. The operand takes its default conversions; the
/// node has the type without its qualifiers, as in Clang, and the cast kind Clang gives it; the
/// casts to a structure or union are Clang's extensions `C99 forbids casting nonscalar type 'T' to
/// the same type` and `cast to union type is a GNU extension`.
/// Clang's errors: `used type 'T' where arithmetic or pointer type is required` (an array, a
/// function or another structure), `cast to incomplete type 'T'` with its note, `cast to union type
/// from type 'T' not present in union` (at the `(`), `operand of type 'T' where arithmetic or
/// pointer type is required`, `pointer cannot be cast to type 'T'`, `operand of type 'T' cannot be
/// cast to a pointer type` (at the operand).
///
/// \param s The state (must not be NULL).
/// \param lparenLoc The `(`.
/// \param type The type name.
/// \param operand The operand, or NULL.
/// \return the node, or NULL.
Expr *Sema_actOnCast(Sema *s, SMLoc lparenLoc, QualType type, Expr *operand);

/// `sizeof` or `_Alignof` (any spelling) of a type name, with the type `size_t`
/// (SemaExprTrait.c). A function type and `void` are Clang's extension `invalid application of
/// 'sizeof' to a function type` (`a void type`; `alignof` for the other operator), which counts
/// their size and alignment as 1; an incomplete type is the error `invalid application of 'sizeof'
/// to an incomplete type 'T'`.
///
/// \param s The state (must not be NULL).
/// \param spelling KW_sizeof, KW__Alignof, KW___alignof or KW___alignof__.
/// \param kwLoc The keyword.
/// \param type The type name.
/// \param end Past the `)`.
/// \return the node, or NULL after an error.
Expr *Sema_actOnTraitType(Sema *s, Keyword spelling, SMLoc kwLoc, QualType type, SMLoc end);

/// Where an operand of `sizeof`, `_Alignof` or `typeof`, or a type name in an expression, starts,
/// for what is built again of it (see SemaContext.h).
///
/// \param s The state (must not be NULL).
/// \return what to give Sema_finishOperand() or Sema_finishTypeName().
size_t Sema_markAgain(const Sema *s);

/// The start of the bound of an array, after Sema_enterContext(), or of the parameters of a
/// function.
///
/// \param s The state (must not be NULL).
/// \return what to give Sema_finishBound() and Sema_setBoundRuns(), valid until the end of the
///   type name; 0 if the bound is not built again.
size_t Sema_startBound(Sema *s);

/// The end of the bound of an array, or of the parameters of a function.
///
/// \param s The state (must not be NULL).
/// \param bound What Sema_startBound() gave.
/// \param e The bound; NULL for parameters, or if nothing is left of it.
void Sema_finishBound(Sema *s, size_t bound, const Expr *e);

/// Record that a bound is that of an array of variable length, which runs when it is built again.
///
/// \param s The state (must not be NULL).
/// \param bound What Sema_startBound() gave.
void Sema_setBoundRuns(Sema *s, size_t bound);

/// The end of a type name or of a parameter, once its type is made. How its bounds are evaluated
/// when it is built again is then known; Clang builds that of the innermost array first. If the
/// type has an error, the operand around it has one too.
///
/// \param s The state (must not be NULL).
/// \param mark What Sema_markAgain() gave before it.
void Sema_finishTypeName(Sema *s, size_t mark);

/// Whether the operand of `sizeof`, `_Alignof` or `typeof` is evaluated.
typedef enum OperandRun {
  /// It is not: any other expression.
  OPERAND_RUN_NONE,
  /// It is not, but it is a type name: Clang builds it again, with an operand it is in, in the
  /// context around its operator.
  OPERAND_RUN_AROUND,
  /// It is. The operator is `sizeof`, the operand a type name of a variably modified type (see
  /// QualType_isVariablyModified()) or an expression whose type is an array of variable length (see
  /// QualType_isVariableArray()), and the operator has no error; or it is `typeof`, the operand an
  /// expression of a variably modified type.
  OPERAND_RUN,
} OperandRun;

/// The end of an operand of `sizeof`, `_Alignof` or `typeof`, after Sema_leaveContext() and once
/// the operator is checked. If the operand runs and the operator is not itself in an operand that
/// is not evaluated, what it gives when it is built again is given now: in a constant expression
/// only the warnings about unused values, and what its bounds of variable length do. It stays for
/// the `sizeof` around this one, if there is one, but for what does not run there.
///
/// \param s The state (must not be NULL).
/// \param mark What Sema_markAgain() gave before the operand.
/// \param run Whether it runs.
void Sema_finishOperand(Sema *s, size_t mark, OperandRun run);

/// `sizeof` or `_Alignof` (any spelling) of an expression, with the type `size_t`, checked as
/// Sema_actOnTraitType() checks the expression's type (SemaExprTrait.c). `_Alignof` so spelled is
/// Clang's extension warning `'_Alignof' applied to an expression is a GNU extension`; `__alignof`
/// and `__alignof__` are silent. Side effects in the operand are `expression with side effects has
/// no effect in an unevaluated context`; a parameter written as an array as the operand of
/// `sizeof`, `sizeof on array function parameter will return size of 'int *' instead of 'int[3]'`,
/// with the note `declared here`; an array decayed to the pointer that is the type of a binary
/// operand of `sizeof`, `sizeof on pointer operation will return size of 'int *' instead of
/// 'int[3]'`. The alignment of an object or a member is its declaration's (see
/// Expr::u.trait.declAlign).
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
/// evaluated operations that overflows, but CONST_ATTRIBUTE_ARG and CONST_CASE; they differ in what
/// they make of another expression, which is evaluated with Clang's evaluator's rules.
typedef enum ConstContext {
  /// The bound of an array outside a structure or union. Any other bound makes a variable length
  /// array, without a diagnostic: a declaration at file scope then folds it, or reports it, at
  /// its name (see Sema_foldVariablyModified()). A bound of another type than an integer type
  /// is Clang's error `size of array has non-integer type 'T'`, also if its value is not known
  /// because of an error in it but its type is (`int a[(double)f(1, 2)]`). The bound is the value
  /// read from an lvalue: Clang converts it before.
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
  /// The constant of a `case`: as CONST_ENUMERATOR, but its overflows are reported as those of any
  /// full expression, when it is finished.
  CONST_CASE,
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
  /// The condition of `__builtin_choose_expr`: no folding. Any other expression, and another type
  /// than an integer type, is the error `'__builtin_choose_expr' requires a constant expression`,
  /// with the evaluator's note.
  CONST_CHOOSE_EXPR,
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
  /// Without a value because of an error in it (EXPR_FLAG_VALUE_UNKNOWN): nothing more is
  /// reported.
  CONST_STATUS_UNKNOWN,
} ConstStatus;

/// Evaluate a constant expression where a declaration needs its value, with Clang 18's rules for
/// \p ctx (see ConstContext). The integer-constant-expression status is Clang's (its
/// CheckICE()): an operand of floating type only as a floating literal (under parentheses) cast
/// to an integer type that can represent its value; a `/` or `%` whose right operand is 0, `MIN
/// / -1` and the comma only where they are not evaluated. The value is the evaluator's: every
/// operation is ConstValue's (ConstValue.h), `&&`, `||` and `?:` do not evaluate the operand they
/// skip, and the problems are kept as Clang keeps its notes (ConstEvalState), the note of a
/// failure on an operand that is not a constant becoming the location of the error, as in Clang.
/// Addresses are Clang's (ConstAddress.h): the offsetof idiom `(unsigned long)&((T *)0)->m`
/// folds (GNU folding), with `this conversion is not allowed in a constant expression`; an
/// address converted to an integer is not an integer value, and does not fold; the value of a
/// constant object with a constant initializer is read (see Sema_cacheConstantObject()), and the
/// characters of a string literal. An expression that is an lvalue is read, as Clang converts it.
///
/// \param s The state (must not be NULL).
/// \param e The expression (must not be NULL).
/// \param ctx Where it is.
/// \param out Receives the value for CONST_STATUS_ICE and CONST_STATUS_FOLDED, of the type of
///   \p e (must not be NULL).
/// \return what the expression is.
ConstStatus Sema_checkConstant(Sema *s, Expr *e, ConstContext ctx, ConstValue *out);

/// Check that the initializer of an object with static storage duration is a constant, as
/// Clang's CheckForConstantInitializer() does with its isConstantInitializer(): through
/// parentheses, the selected association of `_Generic`, the chosen operand of
/// `__builtin_choose_expr`, `__extension__` and the conversions that do not change the value
/// (lvalue-to-rvalue, no-op, to a union, null pointer), a string literal is one, and the first
/// other node must evaluate, as a value or an address constant, a signed overflow and a floating
/// division by zero allowed: arithmetic constants, the addresses of objects with static storage
/// duration (not thread-local), of functions and of string literals plus offsets, pointer
/// differences within one object, comparisons Clang decides, addresses converted to integers of
/// their width (`(long)&g + 1`), the values of constant objects with constant initializers,
/// characters of string literals, `0 && g`. Otherwise Clang's error `initializer element is not
/// a compile-time constant` at that node (the operator of a unary or binary operator, the member
/// name of a member access, the start of a cast or of a conversion). The declaration stays valid.
///
/// \param s The state (must not be NULL).
/// \param init The initializer, converted to the object's type (must not be NULL).
/// \return false after the error.
bool Sema_checkStaticInitializer(Sema *s, const Expr *init);

/// Check the initializer tree of an object with static storage duration (or of a compound
/// literal at file scope), as Clang's CheckForConstantInitializer() does with its
/// isConstantInitializer(): each subobject in order, each expression as
/// Sema_checkStaticInitializer() checks it (a bit-field's must evaluate to an integer), to the
/// first that is not a constant, the error at it. With \p cacheValues, the value of each
/// expression is kept in its leaf (Init::value), for the constant expressions that read the
/// object. After them, what elided braces updated (Init::u.update.elided), which Clang has no more
/// in the initializer: an expression there that is not a constant is an error only if something
/// of it is left in the value of the object.
///
/// \param s The state (must not be NULL).
/// \param init The tree (must not be NULL).
/// \param cacheValues Whether the values are kept.
/// \return false after the error.
bool Sema_checkStaticInit(Sema *s, Init *init, bool cacheValues);

/// Evaluate the initializer tree of a compound literal with automatic storage duration, which may
/// have any expression in it, for the constant expressions that read the literal: as
/// Sema_checkStaticInit(), but that an expression is constant if it has a value, be it the address
/// of an automatic object, and that nothing is reported. If an expression fails, or may have
/// another value where no constant is required, it is evaluated for that too (see ConstMode).
///
/// \param s The state (must not be NULL).
/// \param init The tree (must not be NULL).
/// \param cacheValues Whether the values are kept.
/// \return what its expressions report, to the first that is not constant, and what they give in
///   each mode, in the arena set now; NULL if there is nothing, and the values are the same in all.
const ConstInitProblem *Sema_evaluateAutomaticInit(Sema *s, Init *init, bool cacheValues);

/// Evaluate the initializer tree of a compound literal with static storage duration, which
/// Sema_checkStaticInit() accepted, for what reads the literal where no constant is required (see
/// ConstMode).
///
/// \param s The state (must not be NULL).
/// \param init The tree (must not be NULL).
/// \return what it gives in each mode, in the arena set now, without a problem in
///   ConstInitProblem::state unless a bit-field has no value; NULL if its values are the same in
///   all, as they are but for a `__builtin_constant_p`.
const ConstInitProblem *Sema_evaluateStaticInit(Sema *s, Init *init);

/// The most times the diagnostics of one element are reported again for the other elements that
/// come out the same: those of a stretch of a GNU range (SemaInitDesig.c), those of a run in the
/// walks of an initializer tree (SemaExprConv.c, SemaConstCheck.c). Clang reports them for each
/// element; for a range of 2^40 elements it never ends. Past this many repetitions for one
/// stretch or run, the rest are left out: a million copies of each diagnostic already say what
/// there is to say, Clang's own run through 2^20 elements takes seconds, and the cap keeps the
/// time of a check bounded by its items, its overrides and the diagnostics it reports. The cap
/// is per stretch, and nested ranges multiply it: each stretch of the outer range replays what
/// the inner one reported, itself up to the cap (`[0 ... N][0 ... N] = 300` for an array of
/// `char` reports its warning up to 2^40 times). The time is then bounded by the diagnostics
/// reported, not by a constant; the memory stays that of the items, and with the warnings off
/// (`-w`) the check takes no time.
#define SEMA_REPEAT_MAX ((uint64_t)1 << 20)

/// Report a record of diagnostics (see DiagRecorder) again for \p times more elements, at most
/// SEMA_REPEAT_MAX times.
///
/// \param s The state (must not be NULL).
/// \param diags The record, or NULL.
/// \param times The number of elements.
void Sema_replayRepeats(Sema *s, const DiagRecord *diags, uint64_t times);

/// \param init An initializer tree (must not be NULL).
/// \return the start of the first update Clang has in it (an INIT_UPDATE that is not
///   Init::u.update.elided, or a list with Init::u.list.overridden), in the order of the
///   initializer, NULL if there is none.
SMLoc Sema_firstUpdate(const Init *init);

/// Set the marks of a brace-enclosed initializer, InitList::errorMarks, once its items are there:
/// those of its values, its nested lists included; all three if an index of a designator has no
/// value because of an error, so that what the list initializes is not known (as in Clang). Set
/// InitList::modifies too (SemaRecovery.c).
///
/// \param list The list (must not be NULL).
void Sema_finishInitList(InitList *list);

/// Check the index of an array designator, as Clang's CheckArrayDesignatorExpr() does: an integer
/// constant expression, folded with Clang's extension warning (the texts of an enumerator's
/// value, see CONST_ENUMERATOR), not negative (`array designator value '-1' is negative`).
///
/// \param s The state (must not be NULL).
/// \param index The index (must not be NULL).
/// \param value Receives the value (UINT64_MAX for a larger one).
/// \return false after an error.
bool Sema_checkDesignatorIndex(Sema *s, Expr *index, uint64_t *value);

/// A compound literal (C11 6.5.2.5), as Clang's BuildCompoundLiteralExpr() makes it: of an
/// array of variable length, a list that is not empty makes it one of constant length, with Clang's
/// extension warning, or, if that cannot be done, is `variable-sized object may not be
/// initialized`, both at the `(`; of another incomplete type (but an array of unknown bound and a
/// function type), `variable has incomplete type 'T'` with its note; of a type that is not an
/// aggregate, a designator is `initialization of non-aggregate type 'T' with a designated
/// initializer list` at the `(`; then the list is checked as an initializer of the literal's
/// object (an array of unknown bound completed). Outside a function body, its storage duration
/// is static and its initializer must be a constant (see Sema_checkStaticInit()). An lvalue. Of a
/// type name with an error, the elements of the list are left, in a recovery expression.
///
/// \param s The state (must not be NULL).
/// \param lparen The `(` of the type name.
/// \param type The type name; a NULL type after an error in it.
/// \param list The initializer (must not be NULL).
/// \return the expression, or NULL after an error.
Expr *Sema_actOnCompoundLiteral(Sema *s, SMLoc lparen, QualType type, InitList *list);

/// Evaluate the initializer of an object of a constant type (`const`, or an array of `const`
/// elements) once its definition has it, as Clang's VarDecl::evaluateValue() does, so that the
/// constant expressions after it read its value (see Decl::u.var.constStatus): a scalar object
/// whose initializer evaluates as a static initializer's must (see Sema_checkStaticInitializer())
/// gets VAR_CONST_VALUE, one whose initializer does not VAR_CONST_NOT_CONSTANT; a structure, a
/// union or an array gets VAR_CONST_VALUE when the check of its initializer kept the value of
/// every expression in it (see Sema_checkStaticInit()) and the tree has no update (Clang's
/// evaluator does not take a DesignatedInitUpdateExpr). For an object with automatic storage
/// duration, whose initializer nothing has checked, its expressions are evaluated here, as in Clang
/// not where a constant is required: a `__builtin_constant_p` of what is not constant has no value
/// (CONST_MODE_WARNING). Nothing is reported. The value goes where the initializer is,
/// whose arena is the one set (see Sema_setArena()).
///
/// \param s The state (must not be NULL).
/// \param decl The definition, a DECL_VAR with its converted initializer (must not be NULL).
void Sema_cacheConstantObject(Sema *s, Decl *decl);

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
/// \param align Receives the alignment, capped at TYPE_MAX_ALIGN; 0 if it is not known because of
///   an error in \p e, reported (must not be NULL).
/// \return false after an error here.
bool Sema_checkAlignment(Sema *s, Expr *e, SMLoc loc, bool isAlignas, unsigned *align);

/// What Sema_foldVariablyModified() made of a type.
typedef enum VMFold {
  /// The type is not variably modified.
  VM_FOLD_NONE,
  /// Every variable length array in it was folded to a constant array.
  VM_FOLD_FOLDED,
  /// A bound did not fold, or is where none is folded.
  VM_FOLD_NOT_CONSTANT,
  /// A bound folded to a negative value.
  VM_FOLD_NEGATIVE,
  /// A bound folded to a value that makes its array too large (see QualType_isTooLarge()).
  VM_FOLD_TOO_LARGE,
} VMFold;

/// Fold the variable length arrays of the variably modified type of a declaration that cannot
/// have one, as Clang's TryToFixInvalidVariablyModifiedType() does: through the pointers and the
/// arrays of variable length of the declarator, the bound of each array, the innermost first, is
/// folded as Clang's EvaluateAsInt() folds it (a failure, undefined behaviour or a value this host
/// cannot compute make it fail), and must be neither negative nor so large that its array is too
/// large. A variable length array anywhere else is not folded, nor then is one outside it: under a
/// typedef name or a `__typeof__` (after `const int n = 3;` `static __typeof__(int[n]) x;` is an
/// error, `static int x[n];` is folded), in the elements of an array of constant length (`int
/// (*x[2])[n]`), in the return type of a function or in an atomic type. Nothing is reported.
///
/// \param s The state (must not be NULL).
/// \param t The type.
/// \param fixed Receives the type with constant arrays for VM_FOLD_FOLDED (must not be NULL).
/// \param bound Receives, for VM_FOLD_TOO_LARGE, the bound that makes its array too large
///   (must not be NULL).
/// \return what was made of the type.
VMFold Sema_foldVariablyModified(Sema *s, QualType t, QualType *fixed, ConstValue *bound);

/// Report how a variably modified type was folded: the warning `variable length array folded to
/// constant array as an extension`, `array size is negative` or `array is too large (N elements)`.
///
/// \param s The state (must not be NULL).
/// \param loc Where: the name of the declaration, or what stands for it.
/// \param fold What Sema_foldVariablyModified() returned: VM_FOLD_FOLDED, VM_FOLD_NEGATIVE or
///   VM_FOLD_TOO_LARGE.
/// \param bound The bound of an array that is too large (must not be NULL).
void Sema_reportFold(Sema *s, SMLoc loc, VMFold fold, const ConstValue *bound);

/// Fold a type that may not be variably modified and report what was made of it (Clang's
/// tryToFixVariablyModifiedVarType()): see Sema_foldVariablyModified() and Sema_reportFold().
///
/// \param s The state (must not be NULL).
/// \param loc Where the diagnostics go.
/// \param type The type, replaced by the folded one (must not be NULL).
/// \param failure The error if it is no constant; NULL for none.
/// \return whether the type is not variably modified now.
bool Sema_foldOrReport(Sema *s, SMLoc loc, QualType *type, const char *failure);

#endif // SEMAEXPR_H
