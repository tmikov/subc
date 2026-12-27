#ifndef SEMASTMT_H
#define SEMASTMT_H

/// \file SemaStmt.h
/// The statements of sema (SemaStmt.c) and the bodies they are in (SemaFunction.c).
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

/// Start the body of a function: \p f becomes the current function (Sema::function), and the
/// expressions parsed are evaluated ones (EVAL_PLACE_BODY).
///
/// \param s The state, outside of a body (must not be NULL).
/// \param f The function's state to initialize (must not be NULL); it must stay where it is until
///   Sema_finishFunctionBody().
/// \param fn The declaration of the definition, valid or not (must not be NULL).
void Sema_startFunctionBody(Sema *s, FunctionState *f, Decl *fn);

/// End the body of the current function, at its `}` or where the parse gave it up, and give it to
/// the function (Decl::u.function.body). There is no current function any more.
///
/// \param s The state (must not be NULL).
/// \param body The body, or NULL if nothing is left of it.
void Sema_finishFunctionBody(Sema *s, struct Stmt *body);

/// Forget what the declarations of the body that was finished keep of the arena of expressions
/// (Sema::cur), once nobody looks at the body any more: the initializers of the objects with
/// automatic storage duration and no constant type (SemaBlockDecl.c).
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
  /// It is a tag, written without its keyword.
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
/// the value of an expression used for nothing more, an lvalue still, is converted (C11 6.3.2.1),
/// `incomplete type 'T' where a complete type is required` if it has none; then come the warnings
/// about a completed expression (see Sema_checkCompletedExpr(), Sema_checkIntOverflow()).
///
/// \param s The state (must not be NULL).
/// \param open What Sema_openUndeclared() gave before the expression.
/// \param e The expression, or NULL if nothing is left of it.
/// \param ctx Where its context is: the keyword of its statement, or the expression itself.
/// \return the expression, or NULL if nothing is left of it.
Expr *Sema_finishFullExpr(Sema *s, UndeclaredMark open, Expr *e, SMLoc ctx);

/// Finish the condition of `if` or of a loop (C11 6.8.4.1p1, 6.8.5p2): its value, not converted to
/// a truth value. One that is not of scalar type is Clang's `statement requires expression of
/// scalar type ('T' invalid)` at the keyword, and like a builtin function not called leaves a
/// recovery expression over it; the warnings about a truth value that is always the same are given
/// (see Sema_warnCondition(), Sema_warnAlwaysNonNull()).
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
/// at the `return`.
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

#endif // SEMASTMT_H
