#ifndef SEMASTMT_H
#define SEMASTMT_H

/// \file SemaStmt.h
/// The statements of sema (SemaStmt.c, SemaStmtWarn.c, SemaSwitch.c, SemaLabel.c, SemaJump.c,
/// SemaAttrStmt.c) and the bodies they are in (SemaFunction.c).
///
/// The parser makes the nodes of the statements that others are in, since they have their address
/// before what is in them is parsed (see Stmt.h), and hands sema the expressions: each full
/// expression of a statement (C11 6.8p4) once it is parsed. What has an error is a statement still,
/// marked (Stmt::hasError), wherever Clang keeps one.

#include "Sema.h"
#include "Stmt.h"

// ---------------------------------------------------------------------------------------------
// Function bodies (SemaFunction.c)

/// Open the scope of the outermost block of a function body, and declare in it again the parameters
/// of the definition, and the tags and enumeration constants declared among them (C11 6.2.1p4).
/// Sema_popScope() closes it.
///
/// \param s The state, with only the file scope open (must not be NULL).
/// \param fn The function derivation of the definition's declarator (must not be NULL).
void Sema_enterBodyScope(Sema *s, const DeclChunk *fn);

/// Open a scope with the parameters of a function for the arguments of an attribute after its
/// declarator. Sema_popScope() closes it.
///
/// \param s The state (must not be NULL).
/// \param fn The function derivation of the declarator (must not be NULL).
/// \param d The declarator, whose name is declared too, if it is not yet: every use of it is taken
///   for one with an error; NULL if its name is not in scope.
void Sema_enterAttrScope(Sema *s, const DeclChunk *fn, const Declarator *d);

/// Start the body of a function: \p f becomes the current function (Sema::function), and the
/// expressions parsed are evaluated ones (EVAL_PLACE_BODY).
///
/// \param s The state, outside of a body (must not be NULL).
/// \param f The function's state to initialize (must not be NULL); it must stay where it is until
///   Sema_finishFunctionBody().
/// \param fn The declaration of the definition, valid or not (must not be NULL).
void Sema_startFunctionBody(Sema *s, FunctionState *f, Decl *fn);

/// End the body of the current function, at its `}` or where the parse gave it up, and give it to
/// the function (Decl::u.function.body). Its labels are checked (see Sema_finishLabels()), then
/// that it has a prototype: of a definition with an identifier list, or with `()` after such a one,
/// Clang warns that it has none, and of the declaration before it if that has none either, unless
/// the definition was warned of where it was declared; then the jumps in it (see
/// Sema_checkJumps()), and the warnings are given that waited for the end of the body, but for
/// those about what control never comes to (see Sema_analyzeFlow()). There is no current function
/// any more. At last, unless an error came before, it is reported at the `}` that control comes to
/// it: of a function that returns a value, but for `main`, `non-void function does not return a
/// value`, with `in all control paths` if a `return` or a call that does not return is reached; of
/// one with `_Noreturn` or the attribute `noreturn`, `function declared 'noreturn' should not
/// return`; then the annotations `fallthrough` are checked (see Sema_checkFallthrough()).
///
/// \param s The state (must not be NULL).
/// \param body The body, or NULL if nothing is left of it.
void Sema_finishFunctionBody(Sema *s, struct Stmt *body);

/// Forget what the declarations of the body that was finished keep of the arena of expressions
/// (Sema::cur), once nobody looks at the body any more: the initializers of the objects with
/// automatic storage duration and no constant type, the statements of the labels (SemaBlockDecl.c).
///
/// \param s The state (must not be NULL).
void Sema_releaseBody(Sema *s);

// ---------------------------------------------------------------------------------------------
// Declarations (SemaBlockDecl.c)

/// Check the declaration of a `for` (C11 6.8.5p3), as Clang does once the loop is complete: an
/// object with static storage duration is `declaration of non-local variable in 'for' loop` at its
/// name, and becomes invalid; without any object, `non-variable declaration in 'for' loop` at the
/// first declaration. Beside an object, Clang allows any name; here each name of something else,
/// the enumeration constants of a new enumeration too, is reported so as an extension.
///
/// \param s The state (must not be NULL).
/// \param init The first clause of the loop (Stmt::u.forLoop.init), or NULL; an expression is left
///   alone.
void Sema_checkForDeclaration(Sema *s, const Stmt *init);

// ---------------------------------------------------------------------------------------------
// Statements (SemaStmt.c)

/// What becomes of an identifier at the start of a statement (see
/// Sema_correctStatementName()).
typedef enum StatementNameFix {
  /// It stays as it is, not reported.
  STATEMENT_NAME_KEPT,
  /// Another word takes its place.
  STATEMENT_NAME_REPLACED,
  /// It is a tag, written without its keyword; its use was reported (Sema_checkAvailability()).
  STATEMENT_NAME_TAG,
  /// It is a tag, written without its keyword, and alone: nothing is left of it but the `;`.
  STATEMENT_NAME_DROPPED,
} StatementNameFix;

/// What decides what an identifier at the start of a statement may have meant.
typedef struct StatementNameContext {
  /// The kind of the token after it: no `(`, which makes it a function.
  int next;
  /// Whether the statement is one of those of a block, and may be a declaration.
  bool blockItem;
  /// Whether a `break` may be there.
  bool canBreak;
  /// Whether a `continue` may be there.
  bool canContinue;
  /// Whether a `case` or a `default` may be there.
  bool canCase;
} StatementNameContext;

/// Look for what an undeclared identifier at the start of a statement may have meant, as Clang's
/// ClassifyName() does with the parser's StatementFilterCCC: a tag of its name, `must use 'struct'
/// tag to refer to type 'S'` (its keyword would declare another one before a `;`, so that it is
/// dropped there); else the only name closest to it among those that may start a statement with
/// such a token after them: `use of undeclared identifier 'x'; did you mean 'y'?` for an object, a
/// function, an enumeration constant or a keyword, `unknown type name 'x'; did you mean 'y'?` for a
/// typedef name, with the note `'y' declared here`; before a `=`, only an object. A declared one
/// that is no type and hides a tag is meant for the tag if another identifier follows, or after a
/// function `*` or `&`: the same error, with the note `struct 'S' is hidden by a non-type
/// declaration of 'S' here`.
/// Without a correction nothing is reported, and none is looked for in the expression.
///
/// \param s The state (must not be NULL).
/// \param id The identifier.
/// \param range Where it is.
/// \param ctx What is around it.
/// \param replacement Receives the word that takes its place, or the keyword of the tag.
/// \return what becomes of it.
StatementNameFix Sema_correctStatementName(
    Sema *s,
    const Ident *id,
    SMRange range,
    const StatementNameContext *ctx,
    const char **replacement);

/// What every full expression of a statement ends with, whatever the statement did with it before:
/// the undeclared identifiers in it are taken (see Sema_closeUndeclared()), the expression kept;
/// then come the warnings about a completed expression (see Sema_checkCompletedExpr(),
/// Sema_checkIntOverflow()).
///
/// \param s The state (must not be NULL).
/// \param open What Sema_openUndeclared() gave before the expression.
/// \param e The expression, a value, or NULL if nothing is left of it.
/// \param ctx Where its context is: the keyword of its statement, or the expression itself.
/// \return the expression, or NULL if nothing is left of it.
Expr *Sema_finishFullExpr(Sema *s, UndeclaredMark open, Expr *e, SMLoc ctx);

/// Finish a full expression whose value nothing uses, that of an expression statement or the first
/// or third clause of a `for`: its value, an lvalue still, is converted (C11 6.3.2.1), `incomplete
/// type 'T' where a complete type is required` if it has none; Clang warns that it is unused if it
/// has no effect (see Sema_warnUnusedStmt()); then it is finished as any other (see
/// Sema_finishFullExpr()).
///
/// \param s The state (must not be NULL).
/// \param open What Sema_openUndeclared() gave before the expression.
/// \param e The expression, or NULL if nothing is left of it.
/// \return the expression, or NULL if nothing is left of it.
Expr *Sema_finishUnusedExpr(Sema *s, UndeclaredMark open, Expr *e);

/// Finish the condition of `if` or of a loop (C11 6.8.4.1p1, 6.8.5p2): its value, not converted to
/// a truth value. One that is not of scalar type is Clang's `statement requires expression of
/// scalar type ('T' invalid)` at the keyword, and like a builtin function not called leaves a
/// recovery expression over it. First comes the warning about how it is written (see
/// Sema_warnConditionForm()); of one that can be a condition, those about a truth value that is
/// always the same are given (see Sema_warnCondition(), Sema_warnAlwaysNonNull()).
///
/// \param s The state (must not be NULL).
/// \param kwLoc The keyword of the statement.
/// \param open What Sema_openUndeclared() gave before the condition.
/// \param e The condition (must not be NULL, nor point to NULL); receives what it is finished,
///   never NULL.
/// \return false if it cannot be a condition. An error in an expression in it is none here.
bool Sema_actOnCondition(Sema *s, SMLoc kwLoc, UndeclaredMark open, Expr **e);

/// Make a `return` in the current function (C11 6.8.6.4). Its value is converted as if assigned to
/// an object of the result type, with Clang's texts (`returning 'U' from a function with
/// [incompatible] result type 'T'`, see Sema_checkAssignment()); one that cannot be leaves a
/// recovery expression. Without a value in a function that returns one, `non-void function 'f'
/// should return a value`, an error by default; with one in a function that returns none, `void
/// function 'f' should not return a value`, an error by default, the value converted to `void`, or
/// for one of type `void` the extension `void function 'f' should not return void expression`; all
/// at the `return`. Before those, in a function declared not to return the warning `function 'f'
/// declared 'noreturn' should not return` there.
///
/// \param s The state, in a function body (must not be NULL).
/// \param range From the `return` to the end of its value; the caller adds the `;`.
/// \param open What Sema_openUndeclared() gave before the value.
/// \param value The value, or NULL if none is written.
/// \return the statement.
Stmt *Sema_actOnReturn(Sema *s, SMRange range, UndeclaredMark open, Expr *value);

/// Make a `break` or a `continue` (C11 6.8.6.2, 6.8.6.3). Without a statement to leave, Clang's
/// `'break' statement not in loop or switch statement` or `'continue' statement not in loop
/// statement`.
///
/// \param s The state (must not be NULL).
/// \param kind STMT_BREAK or STMT_CONTINUE.
/// \param range The keyword; the caller adds the `;`.
/// \param target The statement it leaves or continues, or NULL for none.
/// \return the statement, or NULL after the error.
Stmt *Sema_actOnJump(Sema *s, StmtKind kind, SMRange range, Stmt *target);

// ---------------------------------------------------------------------------------------------
// How statements are written (SemaStmtWarn.c)

/// Clang's DiagnoseAssignmentAsCondition() and DiagnoseEqualityWithExtraParens(), for the condition
/// of `if`, `while`, `do` and `for`, each with two notes there. At the operator of an assignment
/// `=` or `|=` without parentheses around it: `using the result of an assignment as a condition
/// without parentheses`. At the `==` of a comparison in parentheses, of what may be assigned to:
/// `equality comparison with extraneous parentheses`; not if the `(` comes from a macro or its
/// argument, nor if the type of an operand depends on an error.
///
/// \param s The state (must not be NULL).
/// \param cond The condition as it was parsed (must not be NULL).
void Sema_warnConditionForm(Sema *s, const Expr *cond);

/// Warn of a `switch` that selects by a value that is 0 or 1 (EXPR_FLAG_BOOLEAN), unless its type
/// depends on an error: `switch condition has boolean value`. Clang does so once the `)` is parsed.
///
/// \param s The state (must not be NULL).
/// \param kwLoc The `switch`.
/// \param cond What it selects by (must not be NULL).
void Sema_warnSwitchCondition(Sema *s, SMLoc kwLoc, const Expr *cond);

/// Warn of an `else` after which a statement ends that is, through loops, `switch` and attributes
/// but no label, the last thing in an `if` without `else`: `add explicit braces to avoid dangling
/// else`.
///
/// \param s The state (must not be NULL).
/// \param elseLoc The `else` (must not be NULL).
void Sema_warnDanglingElse(Sema *s, SMLoc elseLoc);

/// Clang's DiagnoseEmptyStmtBody(), for `if` without `else` and `switch`: `if statement has empty
/// body` (`switch`) at a body that is a `;` on the line of the `)`, or for `switch` of the last
/// token before it, with a note; not if the `;` is right after a macro that expands to nothing. The
/// line of the `)` is the one a `#line` gives it, and of a `)` in a macro that of the invocation;
/// the line of the `;` is counted in the file it is written in, which for one in a macro is where
/// the macro is defined. Nothing is said, other than in Clang, if the token before the body is in
/// more than 100 macro expansions in each other.
///
/// \param s The state (must not be NULL).
/// \param stmt The statement (must not be NULL): a `switch`, or an `if` without `else`.
void Sema_warnEmptyBody(Sema *s, const Stmt *stmt);

/// Clang's DiagnoseEmptyLoopBody(), for `while` and `for`: the same, `while loop has empty body`
/// (`for`), if what follows the loop looks like its body: a block, or a statement that starts in a
/// column further to the right than the loop does; nothing either if one of the places compared is
/// in more than 100 expansions. Clang does so for each statement of a block once it is at the `}`
/// of it.
///
/// \param s The state (must not be NULL).
/// \param loop A statement of a block (must not be NULL); nothing is said of other statements.
/// \param next The statement after it in the same block (must not be NULL).
void Sema_warnEmptyLoopBody(Sema *s, const Stmt *loop, const Stmt *next);

// ---------------------------------------------------------------------------------------------
// `switch` (SemaSwitch.c)

/// Finish what a `switch` selects by (C11 6.8.4.2p1): its value, promoted. One that is not of
/// integer type is Clang's `statement requires expression of integer type ('T' invalid)` at the
/// keyword, and like a builtin function not called leaves a recovery expression over it, of type
/// `int`: the constants of the `case`s are converted to that.
///
/// \param s The state (must not be NULL).
/// \param kwLoc The `switch`.
/// \param open What Sema_openUndeclared() gave before the expression.
/// \param e The expression (must not be NULL).
/// \return what it is finished, never NULL.
Expr *Sema_actOnSwitchCondition(Sema *s, SMLoc kwLoc, UndeclaredMark open, Expr *e);

/// \param s The state (must not be NULL).
/// \param range Where the expression should have been.
/// \return what stands for an expression a `switch` selects by of which nothing is left, of type
///   `int`.
Expr *Sema_lostSwitchCondition(Sema *s, SMRange range);

/// The constant of a `case`.
typedef struct CaseValue {
  /// The expression, converted; NULL if nothing is left of it.
  Expr *expr;
  /// Its value, converted, in the arena of the statement; NULL if it is not known.
  const ConstValue *constant;
} CaseValue;

/// Check the constant of a `case` (C11 6.8.4.2p3), as Clang's ActOnCaseExpr() does: an integer
/// constant expression, folded as a GNU extension (see CONST_CASE), converted to the type of what
/// the `switch` selects by, with the warnings about a completed expression. Nothing is checked if
/// either of the two has no known type because of an error in it, and outside of a `switch` only
/// what every full expression is.
///
/// \param s The state (must not be NULL).
/// \param target The `switch`, or NULL outside of one.
/// \param e The expression, its undeclared identifiers taken (must not be NULL).
/// \param value Receives the constant; its expression is NULL after an error.
void Sema_checkCaseValue(Sema *s, const Stmt *target, Expr *e, CaseValue *value);

/// \param s The state (must not be NULL).
/// \param e An expression before a `:`, in a `switch` (must not be NULL).
/// \return whether it is one a `case` before it was forgotten for, as Clang decides it: an integer
///   constant expression, one of integer type whose value is not known because of an error, or one
///   whose type is not known.
bool Sema_isCaseValue(Sema *s, const Expr *e);

/// Take the constant of a `case` whose keyword was forgotten: Clang's error `expected 'case'
/// keyword before expression` at the expression, which is converted without another diagnostic.
///
/// \param s The state (must not be NULL).
/// \param target The `switch` (must not be NULL).
/// \param e An expression Sema_isCaseValue() took.
/// \param value Receives the constant.
void Sema_takeCaseValue(Sema *s, const Stmt *target, Expr *e, CaseValue *value);

/// Make a `case` and add it to its `switch`, before the statement on it is parsed. Outside of one,
/// Clang's `'case' statement not in switch statement`.
///
/// \param s The state (must not be NULL).
/// \param range From the `case` to its `:`.
/// \param target The `switch`, or NULL outside of one.
/// \param value The constant, checked.
/// \return the statement, without the one on it; NULL after an error, that of its constant too.
Stmt *Sema_actOnCase(Sema *s, SMRange range, Stmt *target, const CaseValue *value);

/// Add a `default` to its `switch`, once the statement on it is parsed. Outside of one, Clang's
/// `'default' statement not in switch statement`.
///
/// \param s The state (must not be NULL).
/// \param label The statement (STMT_DEFAULT).
/// \param target The `switch`, or NULL outside of one.
/// \return false after the error: nothing is left of the label then, but the statement on it is.
bool Sema_actOnDefault(Sema *s, Stmt *label, Stmt *target);

/// End a `switch`, once its body is parsed: two `default`s are `multiple default labels in one
/// switch`, two `case`s of one value `duplicate case value '1'`, or `duplicate case value: '1' and
/// 'A' both equal '1'` where one of them is named in another way, with the note `previous case
/// defined here`, in Clang's order: the `default`s from the last one back, then the values, the
/// least one first. Nothing is reported if what the `switch` selects by has an error; one in a
/// `case` hides the values of the others, and the `default`s before it.
///
/// Clang's warnings, whether control comes to the `switch` or not. Among the `default`s, from the
/// last label back: `overflow converting case value to switch condition type (256 to 0)`, then
/// `comparison of different enumeration types in switch statement ('enum E' and 'enum F')`. After
/// the values, if none is there twice and no `case` was lost to an error: without a `default`, `no
/// case matching constant switch condition '3'`, and then nothing about an enumeration, nor
/// anything at all where the constant may be one that is not known (Sema_hasUnknownValue()); over
/// an enumeration, `case value not in enumerated type 'enum E'` for each such `case`, by value,
/// then, without a `default`, the constants that have none, by value: `enumeration value 'A' not
/// handled in switch`, or two or three of them, or their number and the first three. This is where
/// Stmt::u.switchOn.coversEnum is set. The constants are sorted once, in memory of the heap that is
/// freed here.
///
/// \param s The state (must not be NULL).
/// \param stmt The statement, its body there.
/// \return false after an error: nothing is left of the statement then, as in Clang.
bool Sema_finishSwitch(Sema *s, Stmt *stmt);

// ---------------------------------------------------------------------------------------------
// Labels (SemaLabel.c)

/// Find a label by its name, in the whole of the current function (C11 6.2.1p3), or make it where
/// it is named for the first time.
///
/// \param s The state, in a function body (must not be NULL).
/// \param id The name.
/// \param range Where it is written.
/// \return the label (DECL_LABEL).
Decl *Sema_lookupLabel(Sema *s, Ident *id, SMRange range);

/// Define a label, once the statement on it is parsed: its attributes are taken, then a second
/// definition is Clang's `redefinition of label 'L'` at the name, with the note `previous
/// definition is here`. As in Clang, of `L: L: ;` the first one is the second definition.
///
/// \param s The state, in a function body (must not be NULL).
/// \param stmt The statement (STMT_LABEL), which starts at the name.
/// \param attrs The attributes of the label, or NULL for none.
/// \return false after the error: nothing is left of the label then, but the statement on it is.
bool Sema_actOnLabel(Sema *s, Stmt *stmt, const AttrList *attrs);

/// Make a `goto` (C11 6.8.6.1).
///
/// \param s The state, in a function body (must not be NULL).
/// \param range From the `goto` to the name; the caller adds the `;`.
/// \param label The label.
/// \return the statement.
Stmt *Sema_actOnGoto(Sema *s, SMRange range, Decl *label);

/// End the labels of the current function: `use of undeclared label 'L'` for each that no statement
/// has, at the first `goto` to it, in the order of Clang's locations (see SourceMgr_getOrder()). No
/// identifier leads to a label any more.
///
/// \param s The state, at the end of a function body (must not be NULL).
/// \return false after an error.
bool Sema_finishLabels(Sema *s);

// ---------------------------------------------------------------------------------------------
// Jumps into scopes (SemaJump.c)

/// \param d A declaration in a block or in a `for`, valid or not, its type and its attributes
///   there.
/// \return whether a jump must not enter its scope: that of an object or a typedef name of variably
///   modified type (C11 6.8.6.1p1, 6.8.4.2p2), or of an object with the attribute `cleanup`.
bool Sema_makesJumpScope(const Decl *d);

/// Report the jumps of a function body that enter such a scope, as Clang does: `cannot jump from
/// this goto statement to its label` at the `goto`, `cannot jump from switch statement to this case
/// label` at each such `case` and `default`; each with a note at the name of every declaration
/// whose scope it enters, the innermost first: `jump bypasses initialization of variable length
/// array` for an object, `... of VLA typedef`, `... of variable with __attribute__((cleanup))`. The
/// last jump comes first, a `goto` or a `switch`, and of a `switch` its last label.
///
/// \param s The state, after Sema_finishLabels() (must not be NULL).
/// \param body The statements of the function, complete (must not be NULL).
void Sema_checkJumps(Sema *s, const Stmt *body);

// ---------------------------------------------------------------------------------------------
// Attributes (SemaAttrStmt.c)

/// Take the attributes of a statement once it is parsed, each as Clang's ProcessStmtAttribute()
/// does:
/// - an unknown one is `unknown attribute 'x' ignored`, one of another language `'x' attribute
///   ignored`; one that is for declarations is the error `'x' attribute cannot be applied to a
///   statement`; one that is for other statements `'x' attribute only applies to ...`; the number
///   of its arguments is checked (see Sema_checkAttrArgCount());
/// - `fallthrough` on a `case` or a `default` is `'fallthrough' attribute is only allowed on empty
///   statements` with the note `did you forget ';'?`; on an empty statement outside of a `switch`
///   the error `fallthrough annotation is outside switch statement` (that a label follows is for
///   Sema_checkFallthrough());
/// - `noinline` and `always_inline` are `attribute is ignored on this statement as it only applies
///   to functions; use '[[clang::noinline]]' on statements`;
/// - `nomerge` on a statement without a call is `'nomerge' attribute is ignored because there
///   exists no call expression inside the statement`;
/// - `opencl_unroll_hint` takes a positive integer constant;
/// - `musttail` on a `return` is subc's error `'musttail' attribute is not supported yet`: the
///   call must become a jump.
///
/// \param s The state, in a function body (must not be NULL).
/// \param stmt The attributes, a statement of kind STMT_ATTRIBUTED without its statement (must not
///   be NULL).
/// \param body The statement they are on (must not be NULL).
/// \param target The innermost `switch` around it, or NULL.
/// \return \p stmt, with the statement and the attributes that stay; or \p body if none does.
Stmt *Sema_actOnAttributed(Sema *s, Stmt *stmt, Stmt *body, const Stmt *target);

/// Report the annotations `__attribute__((fallthrough));` of a function body that are not right
/// before a label of a `switch` (SemaFallthrough.c): the error `fallthrough annotation does not
/// directly precede switch label` at each one from which no way leads to a `case` or a `default`
/// over nothing but `;`, blocks, `do`, the ends of `if`s and `switch`es, declarations of no object
/// and labels with a name, but for a label right on that `case` or `default` (`L: case 1:`), as in
/// Clang. They are in the order of the source, Clang 18's up to eight of them. One that control
/// never comes to, even if it comes to each label of a `switch`, is not reported (Clang does, of
/// some).
///
/// \param s The state (must not be NULL).
/// \param body The statements of the function, complete and without an error (must not be NULL).
void Sema_checkFallthrough(Sema *s, const Stmt *body);

#endif // SEMASTMT_H
