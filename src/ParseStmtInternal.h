#ifndef PARSESTMTINTERNAL_H
#define PARSESTMTINTERNAL_H

/// \file ParseStmtInternal.h
/// What the parts of the parser of function bodies share: the blocks and the statements that wait
/// for one in them (ParseBody.c), the statements (ParseStmt.c), `switch`, the labels and `goto`
/// (ParseLabel.c), and the declarations of a block and the name a statement starts with
/// (ParseStmtDecl.c).

#include "ParserInternal.h"

#include "SemaStmt.h"

// ---------------------------------------------------------------------------------------------
// Statements that wait (ParseBody.c)

/// Where a statement is.
typedef enum StmtPlace {
  /// It is one of the statements of a block, and may be a declaration.
  STMT_PLACE_ITEM,
  /// It is after a label on one of them. A declaration there is one, as in C23, but with
  /// `__extension__` before it.
  STMT_PLACE_LABELED,
  /// It is a part of another statement, or after a label on one: a declaration is none.
  STMT_PLACE_PART,
} StmtPlace;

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
  /// `switch (e)`: the body.
  PENDING_SWITCH,
  /// `case c:`: the statement it is on.
  PENDING_CASE,
  /// `default:`: the same.
  PENDING_DEFAULT,
  /// `L:`: the same.
  PENDING_LABEL,
  /// A `case` with an error in it: the statement it would be on, which is there without it.
  PENDING_LOST_CASE,
  /// Attributes: the statement they are on.
  PENDING_ATTRIBUTED,
} PendingStmtKind;

/// A statement that waits for a statement in it. Two scopes are open for it, but for a label or
/// attributes: its own, and that of the statement in it (C11 6.8.4p3, 6.8.5p5).
typedef struct PendingStmt {
  /// What it waits for.
  PendingStmtKind kind;
  /// Whether it is nothing whatever comes: of the condition of a `for`, or of a `case` after it,
  /// nothing is left.
  bool isNothing;
  /// Of a label or attributes, where it is.
  StmtPlace place;
  /// Its node. What is known of it already is there. NULL for PENDING_LOST_CASE, and for a `case`
  /// that is not supported yet: what is left of them is the statement they are on.
  Stmt *node;
  /// The attributes of PENDING_LABEL, in the arena of the statement; NULL for none.
  const AttrList *attrs;
  /// What `break` and `continue` mean outside of it.
  ParserStmtContext outer;
  /// The brackets open where it starts. Those it leaves open count, and stop the skipping after an
  /// error in it, until it ends, as in Clang (its ParenBraceBracketBalancer).
  BracketDepths start;
} PendingStmt;

/// \param kind What a statement waits for.
/// \return whether that is the statement a label or attributes are on.
static inline bool PendingStmtKind_isPrefix(PendingStmtKind kind) {
  return kind == PENDING_CASE || kind == PENDING_DEFAULT || kind == PENDING_LABEL ||
      kind == PENDING_LOST_CASE || kind == PENDING_ATTRIBUTED;
}

/// Make a loop what `break` and `continue` leave from here on: its condition, the last clause of a
/// `for` and its body. Clang counts the first two in when it corrects a name there.
///
/// \param p The parser.
/// \param loop The loop.
/// \return what they meant before, for Parser::stmtContext_ after it.
ParserStmtContext Parser_enterLoop(Parser *p, Stmt *loop);

/// Leave a statement waiting for the one in it, and open their scopes. In a loop, `break` and
/// `continue` are its own from here on, in a `switch`, `break`, `case` and `default`.
/// PendingStmt::start is left to Parser_parseCompound().
///
/// \param p The parser. The scope of the statement itself is open.
/// \param kind What it waits for, not a label.
/// \param node Its node.
/// \param isNothing See PendingStmt::isNothing.
void Parser_pushPending(Parser *p, PendingStmtKind kind, Stmt *node, bool isNothing);

/// Leave a label waiting for the statement it is on.
///
/// \param p The parser.
/// \param kind What it is, a label.
/// \param place Where the label is.
/// \param node Its node, or NULL (see PendingStmt::node).
/// \param attrs The attributes of PENDING_LABEL, or NULL.
void Parser_pushLabel(
    Parser *p,
    PendingStmtKind kind,
    StmtPlace place,
    Stmt *node,
    const AttrList *attrs);

/// Note an error in a `case`: right after another one, nothing is wrong with where a statement is,
/// as in Clang; else the statement is left waiting for as it would be without the `case`.
///
/// \param p The parser.
/// \param place Where the `case` is.
void Parser_loseCase(Parser *p, StmtPlace place);

/// Make nothing of the `case`s that wait right before the current token.
///
/// \param p The parser.
/// \param place Where the current token is.
void Parser_dropCases(Parser *p, StmtPlace place);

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

/// The condition of a statement, in its parentheses.
typedef struct ParsedCondition {
  /// The condition, or what stands for it after an error.
  Expr *expr;
  /// Where its last token starts; of one that is not there, the `(`.
  SMLoc endLoc;
  /// The `)`; NULL if an error left none.
  SMLoc rParenLoc;
} ParsedCondition;

/// Parse the condition of `if` or `while`, or what a `switch` selects by, in its parentheses, as
/// Clang's ParseParenExprOrCondition() does: after an error that leaves nothing of it, the
/// statement goes on if the `)` follows; each `)` too many is `extraneous ')' after condition,
/// expected a statement`.
///
/// \param p The parser.
/// \param kwLoc The keyword.
/// \param kind STMT_IF, STMT_WHILE or STMT_SWITCH.
/// \param cond Receives the condition, unless nothing is left of the statement.
/// \return false if nothing is left of the statement: the rest was skipped past the next `;`.
bool Parser_parseCondition(Parser *p, SMLoc kwLoc, StmtKind kind, ParsedCondition *cond);

/// Parse what follows the body of a `do`: `while ( c ) ;`. Without the `while`, Clang's `expected
/// 'while' in do/while loop` with the note `to match this 'do'`, and the rest is skipped past the
/// next `;`; after a body of which nothing is left, neither, but a `;` right there is consumed.
///
/// \param p The parser.
/// \param s The statement; its body is there, or NULL.
/// \return the statement, or NULL if nothing is left of it.
Stmt *Parser_finishDo(Parser *p, Stmt *s);

/// Report a construct as not supported yet, at the current token.
///
/// \param p The parser.
/// \param what What is not, with its verb: `labels are`.
void Parser_reportUnsupported(Parser *p, const char *what);

/// Parse an expression statement (C11 6.8.3p2). After an error that leaves nothing of the
/// expression, the rest is skipped past the next `;`, or to the `}`; a missing `;` is `expected ';'
/// after expression`, and what follows is the next statement. In a `switch`, a constant before a
/// `:` is the one of a `case` (see Parser_parseCaseWithoutKeyword()).
///
/// \param p The parser.
/// \param place Where it is.
/// \param stmt Receives the statement, or NULL if nothing is left of it.
/// \return false if a statement is wanted still.
bool Parser_parseExprStatement(Parser *p, StmtPlace place, Stmt **stmt);

/// Parse a statement, or the beginning of one that others are in, which is left waiting (see
/// PendingStmt).
///
/// \param p The parser.
/// \param place Where it is.
/// \param stmt Receives the statement, or NULL if nothing is left of it.
/// \return false if a statement is wanted still.
bool Parser_parseStatement(Parser *p, StmtPlace place, Stmt **stmt);

// ---------------------------------------------------------------------------------------------
// `switch`, labels and `goto` (ParseLabel.c)

/// Parse `switch (e)`, the current token being the `switch`, and leave it waiting.
///
/// \param p The parser.
/// \return false if nothing is left of the statement.
bool Parser_parseSwitch(Parser *p);

/// Parse `case c:`, the current token being the `case`, and leave it waiting. A `;` in the place of
/// the `:` is Clang's `expected ':' after 'case'` at it, and anything else that error after the
/// constant. After an error in the constant the rest is skipped to the `:`, or the `}`; before
/// a `;`, nothing is left, nor of the `case`s right before it. A GNU range is not supported yet.
///
/// \param p The parser.
/// \param place Where it is.
/// \return false if nothing is left, and no statement is wanted.
bool Parser_parseCase(Parser *p, StmtPlace place);

/// Take an expression for the constant of a `case` whose keyword was forgotten (see
/// Sema_takeCaseValue()), consume the `:`, the current token, and leave it waiting.
///
/// \param p The parser.
/// \param place Where it is.
/// \param e The expression.
void Parser_parseCaseWithoutKeyword(Parser *p, StmtPlace place, Expr *e);

/// Parse `default:`, the current token being the `default`, and leave it waiting. A `:` that is
/// missing is reported as after `case`.
///
/// \param p The parser.
/// \param place Where it is.
void Parser_parseDefault(Parser *p, StmtPlace place);

/// Parse `L:`, the current token being the name, with the attributes after it, which are its own,
/// and leave it waiting.
///
/// \param p The parser.
/// \param place Where it is.
/// \param leading The attributes before it, or NULL for none.
void Parser_parseLabel(Parser *p, StmtPlace place, AttrList *leading);

/// Parse a `goto` statement (C11 6.8.6.1), the current token being the `goto`. Anything but a name
/// after it is `expected identifier`, and what follows is the next statement; a `*`, GNU's jump to
/// a computed address, is not supported yet.
///
/// \param p The parser.
/// \return the statement, or NULL if nothing is left of it.
Stmt *Parser_parseGoto(Parser *p);

/// \param p The parser, the current token an identifier.
/// \return whether it is GNU's `__label__`, before a name.
bool Parser_isLocalLabels(Parser *p);

/// Report and skip a GNU declaration of labels, `__label__ L, M;`, which is not supported yet. No
/// use of these labels is reported.
///
/// \param p The parser, the current token being the `__label__`.
void Parser_skipLocalLabels(Parser *p);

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
/// \param leadingRange Where they are written, also a list without an attribute in it; both ends
///   NULL if there are none.
/// \return the statement, or NULL if it declares nothing.
Stmt *Parser_parseBlockDeclaration(Parser *p, SMLoc start, AttrList *leading, SMRange leadingRange);

/// Parse an item of a block that starts with `__extension__`, the current token: a declaration,
/// whose extensions are not reported, or an expression. Of several, all but the last are dropped.
///
/// \param p The parser.
/// \param stmt Receives the statement, or NULL if nothing is left of it.
/// \return false if a statement is wanted still.
bool Parser_parseExtension(Parser *p, Stmt **stmt);

/// Parse a statement that starts with GNU attributes, the current token. They are a label's before
/// one. One of a block is a declaration, unless a keyword of a statement or a block follows, or
/// Clang has the attributes for statements and what follows is no declaration: an identifier
/// declared as anything but a type is then Clang's `expected identifier or '('`, as Clang has
/// looked it up already. A declaration that is a part of another statement is reported as
/// anywhere. Before an `asm`, the attributes are `an attribute list cannot appear here`.
///
/// \param p The parser.
/// \param place Where it is.
/// \param stmt Receives the statement, or NULL if nothing is left of it.
/// \return false if a statement is wanted still.
bool Parser_parseAttributed(Parser *p, StmtPlace place, Stmt **stmt);

/// Correct the identifier a statement starts with, the current token, if it is not declared or
/// hides a tag, and is neither called nor a label (see Sema_correctStatementName()): what it may
/// have meant is the current token then.
///
/// \param p The parser.
/// \param place Where the statement is.
void Parser_correctFirstName(Parser *p, StmtPlace place);

#endif // PARSESTMTINTERNAL_H
