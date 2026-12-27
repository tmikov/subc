#ifndef PARSESTMTINTERNAL_H
#define PARSESTMTINTERNAL_H

/// \file ParseStmtInternal.h
/// What the parts of the parser of function bodies share: the blocks and the statements that wait
/// for one in them (ParseBody.c), the statements (ParseStmt.c), and the declarations of a block and
/// the name a statement starts with (ParseStmtDecl.c).

#include "ParserInternal.h"

#include "SemaStmt.h"

// ---------------------------------------------------------------------------------------------
// Statements that wait (ParseBody.c)

/// What a statement that waits for one in it waits for.
typedef enum PendingStmtKind {
  /// `if (c)`: the statement the condition controls.
  PENDING_THEN,
  /// `if (c) x else`: the other one.
  PENDING_ELSE,
  /// `while (c)` or `for (...)`: the body.
  PENDING_LOOP,
  /// `do`: the body, then the `while`.
  PENDING_DO,
} PendingStmtKind;

/// A statement that waits for a statement in it. Two scopes are open for it: its own, and that of
/// the statement in it (C11 6.8.4p3, 6.8.5p5).
typedef struct PendingStmt {
  /// What it waits for.
  PendingStmtKind kind;
  /// Whether it is nothing whatever comes: of the condition of a `for`, nothing is left.
  bool isNothing;
  /// Its node. What is known of it already is there.
  Stmt *node;
  /// What `break` and `continue` mean outside of it.
  ParserStmtContext outer;
  /// The brackets open where it starts. Those it leaves open count, and stop the skipping after an
  /// error in it, until it ends, as in Clang (its ParenBraceBracketBalancer).
  BracketDepths start;
} PendingStmt;

/// Make a loop what `break` and `continue` leave from here on: its condition, the last clause of a
/// `for` and its body. Clang counts the first two in when it corrects a name there.
///
/// \param p The parser.
/// \param loop The loop.
/// \return what they meant before, for Parser::stmtContext_ after it.
ParserStmtContext Parser_enterLoop(Parser *p, Stmt *loop);

/// Leave a statement waiting for the one in it, and open their scopes. In a loop, `break` and
/// `continue` are its own from here on. PendingStmt::start is left to Parser_parseCompound().
///
/// \param p The parser. The scope of the statement itself is open.
/// \param kind What it waits for.
/// \param node Its node.
/// \param isNothing See PendingStmt::isNothing.
void Parser_pushPending(Parser *p, PendingStmtKind kind, Stmt *node, bool isNothing);

/// Parse a compound statement (C11 6.8.2), the current token being its `{`, in the current scope.
/// A missing `}` is Clang's `expected '}'` with its note; the statement is what was parsed.
///
/// \param p The parser.
/// \return the statement, or NULL if the parse was cut off at the `{`.
Stmt *Parser_parseCompound(Parser *p);

// ---------------------------------------------------------------------------------------------
// Statements (ParseStmt.c)

/// Skip what is left of a statement after an error: to the next `;`, or the `}` of the block, which
/// is not consumed.
///
/// \param p The parser.
/// \param takeSemi Whether to consume the `;`.
void Parser_skipStatement(Parser *p, bool takeSemi);

/// Expect the `;` after `return`, `break`, `continue` or `do ... while (c)`. Without it, Clang's
/// `expected ';' after return statement`, where Parser_expectSemi() has it, after which, unlike
/// after an expression, the rest is skipped to the next `;`, which stays there. After a statement
/// of which nothing is left, a missing one is not reported.
///
/// \param p The parser.
/// \param stmt The statement, or NULL; it is extended to the `;`.
/// \param name What Clang calls it.
void Parser_finishWithSemi(Parser *p, Stmt *stmt, const char *name);

/// Parse the condition of `if` or `while` in its parentheses, as Clang's
/// ParseParenExprOrCondition() does: after an error that leaves nothing of it, the statement goes
/// on if the `)` follows; each `)` too many is `extraneous ')' after condition, expected a
/// statement`.
///
/// \param p The parser.
/// \param kwLoc The keyword.
/// \param name The keyword, as Clang names it.
/// \param cond Receives the condition.
/// \return false if nothing is left of the statement: the rest was skipped past the next `;`.
bool Parser_parseCondition(Parser *p, SMLoc kwLoc, const char *name, Expr **cond);

/// Parse what follows the body of a `do`: `while ( c ) ;`. Without the `while`, Clang's `expected
/// 'while' in do/while loop` with the note `to match this 'do'`, and the rest is skipped past the
/// next `;`; after a body of which nothing is left, neither, but a `;` right there is consumed.
///
/// \param p The parser.
/// \param s The statement; its body is there, or NULL.
/// \return the statement, or NULL if nothing is left of it.
Stmt *Parser_finishDo(Parser *p, Stmt *s);

/// Parse an expression statement (C11 6.8.3p2). After an error that leaves nothing of the
/// expression, the rest is skipped past the next `;`, or to the `}`; a missing `;` is `expected ';'
/// after expression`, and what follows is the next statement.
///
/// \param p The parser.
/// \param blockItem Whether it is one of the statements of a block, not the part of another one.
/// \return the statement, or NULL if nothing is left of it.
Stmt *Parser_parseExprStatement(Parser *p, bool blockItem);

/// Parse a statement, or the beginning of one that others are in, which is left waiting (see
/// PendingStmt).
///
/// \param p The parser.
/// \param blockItem Whether it is one of the statements of a block, not the part of another one: it
///   may be a declaration then.
/// \param stmt Receives the statement, or NULL if nothing is left of it.
/// \return false if a statement is wanted still.
bool Parser_parseStatement(Parser *p, bool blockItem, Stmt **stmt);

// ---------------------------------------------------------------------------------------------
// Declarations and first names (ParseStmtDecl.c)

/// Make the statement of a declaration.
///
/// \param p The parser.
/// \param range Where it is.
/// \param group What it declares.
/// \param errors The number of errors reported before it.
/// \return the statement, or NULL if it declares nothing, as in Clang.
Stmt *Parser_declStmt(Parser *p, SMRange range, const DeclGroup *group, unsigned errors);

/// Parse a declaration of a block (C11 6.8.2).
///
/// \param p The parser.
/// \param start Where it starts.
/// \param leading The attributes before it.
/// \param leadingRange Where they are written.
/// \return the statement, or NULL if it declares nothing.
Stmt *Parser_parseBlockDeclaration(Parser *p, SMLoc start, AttrList *leading, SMRange leadingRange);

/// Parse an item of a block that starts with `__extension__`, the current token: a declaration,
/// whose extensions are not reported, or an expression. Of several, all but the last are dropped.
///
/// \param p The parser.
/// \return the statement, or NULL if nothing is left of it.
Stmt *Parser_parseExtension(Parser *p);

/// Parse a statement that starts with GNU attributes, the current token. One of a block is a
/// declaration, unless a keyword of a statement, a label or a block follows, or Clang has the
/// attributes for statements and what follows is no declaration. A part of another statement is
/// none. Attributes on a statement are not supported yet, and it is skipped.
///
/// \param p The parser.
/// \param blockItem Whether it is one of the statements of a block.
/// \return the statement, or NULL if nothing is left of it.
Stmt *Parser_parseAttributed(Parser *p, bool blockItem);

/// Correct the identifier a statement starts with, the current token, if it is not declared or
/// hides a tag, and is neither called nor a label (see Sema_correctStatementName()): what it may
/// have meant is the current token then.
///
/// \param p The parser.
/// \param blockItem Whether the statement is one of those of a block.
void Parser_correctFirstName(Parser *p, bool blockItem);

#endif // PARSESTMTINTERNAL_H
