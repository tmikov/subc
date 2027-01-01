#ifndef STMT_H
#define STMT_H

/// \file Stmt.h
/// Stmt - the statements of a function body (C11 6.8), as sema and the parser build them.
///
/// A statement is a node with its kind, its place, whether something of it was lost to an error,
/// and what the kind needs. The nodes are made in the arena sema makes expressions in (Sema::cur)
/// and end with it, once the external declaration they are in has been parsed.
///
/// The node of a statement that others are in (`if`, a loop, a label ...) is made before what is in
/// it, so that a `break` or a `continue` can point to the statement it leaves or continues, and a
/// `case` to its `switch`. Such a pointer is a reference, as that of a `goto` to its label or of a
/// `switch` to its `case`s: only the parts of a statement make the tree.
///
/// Statements nest as deep as the source writes them (`else if`, `case` after `case`), so that
/// nothing may walk them by recursion: StmtWalk does it for those who want the statements alone,
/// TreeWalk (Tree.h) for those who want what is in them too.

#include "BumpAlloc.h"
#include "Expr.h"
#include "GrowableBuffer.h"
#include "SourceMgr.h"

#include <stdbool.h>
#include <stddef.h>

struct Attr;
struct ConstValue;
struct Decl;

/// The kind of a statement.
typedef enum StmtKind {
  /// `;`, or the place of a statement that an error left nothing of.
  STMT_NULL,
  /// `{ ... }`.
  STMT_COMPOUND,
  /// A declaration in a block.
  STMT_DECL,
  /// An expression and its `;`.
  STMT_EXPR,
  /// `if`, with or without `else`.
  STMT_IF,
  /// `switch`.
  STMT_SWITCH,
  /// `case` and the statement on it.
  STMT_CASE,
  /// `default` and the statement on it.
  STMT_DEFAULT,
  /// `while`.
  STMT_WHILE,
  /// `do ... while`.
  STMT_DO,
  /// `for`.
  STMT_FOR,
  /// A label and the statement on it.
  STMT_LABEL,
  /// `goto`.
  STMT_GOTO,
  /// `break`.
  STMT_BREAK,
  /// `continue`.
  STMT_CONTINUE,
  /// `return`.
  STMT_RETURN,
  /// A statement with attributes before it.
  STMT_ATTRIBUTED,
} StmtKind;

/// A statement. Its room is that of its kind: only the member of \c u its kind selects is there.
typedef struct Stmt {
  /// The kind; selects the member of \c u.
  StmtKind kind;
  /// Whether something in it was lost to an error: an expression in it contains one
  /// (EXPR_FLAG_HAS_ERROR), or a part of it, or a statement of a block, or a label on it, is
  /// missing because of one. Of a declaration, whether an error was reported in it.
  bool hasError;
  /// Of a STMT_NULL, whether its `;` is right after a macro that expands to nothing (see
  /// TOKEN_FLAG_AFTER_EMPTY_MACRO): Clang does not take it for one written by mistake. False
  /// otherwise.
  bool isAfterEmptyMacro;
  /// From its first token, of a declaration that after `__extension__`, to its last one: its `;` if
  /// it has one, but for the first clause of a `for`, whose `;` is the loop's. Without its `;`, a
  /// statement ends before what is reported in the place of the `;`, but an expression statement
  /// has a `:` or a `,` there. What stands for one lost to an error is empty.
  SMRange range;
  /// What the kind needs. A part is NULL only where the source may leave it out.
  union {
    /// STMT_COMPOUND.
    struct {
      /// The statements in it, in order; NULL if there are none.
      struct Stmt **items;
      /// The number of \c items.
      size_t count;
      /// Where its `}` starts; NULL if it was lost to an error.
      SMLoc closeLoc;
    } compound;
    /// STMT_DECL.
    struct {
      /// What the declaration declares, in order.
      struct Decl **decls;
      /// The number of \c decls.
      size_t count;
    } decl;
    /// STMT_EXPR.
    struct {
      /// The expression, its value converted (C11 6.3.2.1) but not used.
      Expr *expr;
    } expr;
    /// STMT_IF.
    struct {
      /// The condition: the value of a scalar type, as it is, not converted to a truth value.
      Expr *cond;
      /// The statement controlled by the condition.
      struct Stmt *then;
      /// The statement after `else`; NULL without `else`.
      struct Stmt *otherwise;
      /// The `)` of the condition; NULL if an error left none.
      SMLoc rParenLoc;
      /// The `else`; NULL without it.
      SMLoc elseLoc;
    } ifElse;
    /// STMT_SWITCH.
    struct {
      /// What it selects by, of integer type and promoted (C11 6.8.4.2p5); what stands for one with
      /// an error is of type `int`, or of no known type.
      Expr *cond;
      /// The body.
      struct Stmt *body;
      /// The `case`s that select in it, of whatever statements they are in, in the order of the
      /// source, and its `default`, which comes after those in the statement on it: references,
      /// linked by Stmt::u.caseLabel.next. NULL for none.
      struct Stmt *firstLabel;
      /// The last one of them; NULL for none.
      struct Stmt *lastLabel;
      /// Its `default`, one of them; NULL for none.
      struct Stmt *defaultLabel;
      /// Whether it selects by an enumeration and each of its constants has a `case`, but for those
      /// that need none (Decl::u.enumConst.mayBeMissing): control then goes to a `case`, as Clang's
      /// graph has it (its isAllEnumCasesCovered()). False if it selects by a constant, or by
      /// what may be one that is not known (Sema_hasUnknownValue()), and has no `default`. True
      /// without a label too, if none needs one: Clang's graph then goes on after the `switch`, but
      /// its warnings leave that out if the function ends there.
      bool coversEnum;
      /// Whether it has a `case` that is not among its labels, so that nothing is said of the
      /// values without one: a range, which is not supported, or one with its `:` of whose constant
      /// an error leaves nothing (`case nope:`, `case i:`, or none written). As in Clang not one
      /// whose `:` is not found (`case ;`).
      bool lacksCase;
      /// Where the last token before the `)` of \c cond starts, or that of what an error left of
      /// it.
      SMLoc condEndLoc;
      /// The `)` of \c cond; NULL if an error left none.
      SMLoc rParenLoc;
    } switchOn;
    /// STMT_WHILE and STMT_DO.
    struct {
      /// The condition, as Stmt::u.ifElse.cond.
      Expr *cond;
      /// The body.
      struct Stmt *body;
      /// The `)` of the condition; NULL if an error left none.
      SMLoc rParenLoc;
      /// The `while` of a STMT_DO. A STMT_WHILE has no room for it: it comes last.
      SMLoc whileLoc;
    } loop;
    /// STMT_FOR.
    struct {
      /// The first clause, STMT_EXPR or STMT_DECL; NULL for none.
      struct Stmt *init;
      /// The condition, as Stmt::u.ifElse.cond; NULL for none.
      Expr *cond;
      /// The third clause; NULL for none.
      Expr *step;
      /// The body.
      struct Stmt *body;
      /// The `)` after the clauses; NULL if an error left none.
      SMLoc rParenLoc;
    } forLoop;
    /// STMT_CASE and STMT_DEFAULT.
    struct {
      /// The constant of a `case`, or the first one of a GNU range, converted to the type of what
      /// its `switch` selects by, if both have one; NULL for `default`.
      Expr *value;
      /// The last constant of a GNU range; NULL otherwise.
      Expr *last;
      /// The statement on it.
      struct Stmt *body;
      /// The value of \c value, in the arena of the statement; NULL if an error leaves none, and
      /// for `default`.
      const struct ConstValue *constant;
      /// The `switch` it is a label of: a reference, not a part.
      struct Stmt *target;
      /// The next label of the same `switch` (see Stmt::u.switchOn.firstLabel); NULL for the last.
      struct Stmt *next;
    } caseLabel;
    /// STMT_LABEL and STMT_GOTO.
    struct {
      /// The label (DECL_LABEL): of a `goto`, a reference.
      struct Decl *decl;
      /// The statement on it; NULL for STMT_GOTO.
      struct Stmt *body;
    } label;
    /// STMT_BREAK and STMT_CONTINUE.
    struct {
      /// The statement around it that it leaves or continues: a reference, not a part.
      struct Stmt *target;
    } jump;
    /// STMT_RETURN.
    struct {
      /// The value, converted to the result type of the function (to `void` in one that returns
      /// none); NULL for none.
      Expr *value;
    } ret;
    /// STMT_ATTRIBUTED.
    struct {
      /// The attributes, those of attrs.def.
      struct Attr *attrs;
      /// How many calls the function had before the statement (FunctionState::callCount).
      unsigned callsBefore;
      /// The statement they are on.
      struct Stmt *body;
    } attributed;
  } u;
} Stmt;

/// Make a statement with the room its kind needs, everything but its kind and its range zero.
///
/// \param alloc The arena (must not be NULL).
/// \param kind The kind.
/// \param range Where it is, as far as it is known.
/// \return the statement, valid as long as the arena.
Stmt *Stmt_create(BumpAlloc *alloc, StmtKind kind, SMRange range);

/// \param s A statement (must not be NULL).
/// \return the body of a `while` or a `for`; NULL for any other statement, a `do` too.
Stmt *Stmt_whileOrForBody(const Stmt *s);

/// Set Stmt::hasError if one of the parts of \p s, statements and expressions, has an error; it
/// stays set if it was.
///
/// \param s A statement whose parts are all there (must not be NULL).
void Stmt_noteErrors(Stmt *s);

/// A walk over a statement and those in it, in the order of the source, without recursion. All
/// fields are private.
typedef struct StmtWalk {
  /// The statements entered and not left yet, each with the part to visit next, the innermost
  /// last.
  GrowableBuffer frames_;
  /// The statement to start with, until it is entered.
  Stmt *root_;
} StmtWalk;

/// Start a walk.
///
/// \param w The walk to initialize (must not be NULL).
/// \param root The statement, or NULL (nothing is visited).
void StmtWalk_init(StmtWalk *w, Stmt *root);

/// Go on to the next event. Each statement has two: it is entered, then come those of the
/// statements that are its parts, then it is left. The expressions in it are its reader's.
///
/// \param w The walk (must not be NULL).
/// \param stmt Receives the statement.
/// \param entering Receives true before what is in the statement, false after it.
/// \return false at the end; nothing is received then.
bool StmtWalk_next(StmtWalk *w, Stmt **stmt, bool *entering);

/// After an entering event, do not visit what is in the statement: its leaving event comes next.
///
/// \param w The walk (must not be NULL).
void StmtWalk_skip(StmtWalk *w);

/// \param w The walk, after an event (must not be NULL).
/// \param stmt The statement of the event.
/// \return the statement it is a part of, or NULL for the one the walk started with.
Stmt *StmtWalk_parent(const StmtWalk *w, const Stmt *stmt);

/// Free the memory of a walk, at its end or before.
///
/// \param w The walk (must not be NULL).
void StmtWalk_done(StmtWalk *w);

#endif // STMT_H
