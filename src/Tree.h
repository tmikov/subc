#ifndef TREE_H
#define TREE_H

/// \file Tree.h
/// Tree - the children of each node of the typed trees sema makes, listed in one place, and a walk
/// over them.
///
/// The trees have nodes of four sorts, which hold each other: statements (Stmt.h), expressions
/// (Expr.h), the nodes of initializers as sema resolves them (Init.h) and declarations (Decl.h).
/// The children of a node are all it holds, whether they are evaluated or not (TreeRole says so);
/// what it only refers to is none: the declaration a name stands for, the loop a `break` leaves,
/// the expression an EXPR_OPAQUE_VALUE is the value of. Of an initializer they are those of the
/// tree sema resolved: not the list as written (Expr::u.compound.syntax), nor a base that is there
/// for the diagnostics alone (Init::u.list.overridden).
///
/// The expressions in a type belong to the type, not to the node it is written in: who wants the
/// bounds asks Tree_nextBound(). Two more places hold expressions that are no children: the bound
/// in the brackets of a parameter (Decl::u.param.bound), which is in its type too unless it is
/// constant, and the arguments of attributes (AttrArg::expr).
///
/// A walk may leave some of the children out, or need another order than that of the source:
/// Clang's warnings and its evaluator do. It then keeps to itself which, and says so (SemaConst.c,
/// SemaExprConv.c). SemaFlow.c has a list of its own too: it takes them in the order in which they
/// are executed, that of Clang's graph of a function (the right operand of `=` first), without what
/// that graph does not contain, and with the bounds of arrays of variable length, which belong to
/// the type. A kind of node added to one of the enumerations must be added here, or the compiler
/// warns.

#include "GrowableBuffer.h"
#include "Type.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

struct Expr;

/// What sort of node a TreeRef refers to.
typedef enum TreeSort {
  /// A statement: a Stmt.
  TREE_STMT,
  /// An expression: an Expr.
  TREE_EXPR,
  /// A node of an initializer: an Init.
  TREE_INIT,
  /// A declaration: a Decl.
  TREE_DECL,
} TreeSort;

/// What a child is to its parent, for those who leave some out.
typedef enum TreeRole {
  /// Any child with no role of its own below.
  TREE_PART,
  /// Never evaluated: the operand of `sizeof` that is not of variable length, of `_Alignof`, the
  /// control of `_Generic`.
  TREE_UNEVALUATED,
  /// The parts of `_Generic` and `__builtin_choose_expr` that are not chosen.
  TREE_NOT_CHOSEN,
} TreeRole;

/// A child of a node, or a node to start from. A child that is not there (`for (;;)`, a hole of an
/// initializer) is there with a NULL node, so that the index of a child says which one it is.
typedef struct TreeRef {
  /// The sort of the node.
  TreeSort sort;
  /// What it is to its parent; TREE_PART for one to start from.
  TreeRole role;
  /// The node: a Stmt, an Expr, an Init or a Decl. NULL for a child that is not there.
  const void *node;
  /// The elements an entry of an initializer list is for, the first and the last one (of a
  /// structure or union, the index of the member). 0 for any other child.
  uint64_t first, last;
} TreeRef;

/// The number of children of a node, those that are not there counted. It is that of its kind, but
/// for:
/// - a block, a declaration in one, a call (the called expression, then the arguments), a
///   `_Generic` (the control, then the associations) and an EXPR_RECOVERY;
/// - `__builtin_offsetof`: one for each component of its designator, the index of a subscript; for
///   a member there is none;
/// - an INIT_LIST: its entries (Init_entry()), a run of a sparse list as one; the holes after the
///   last subobject set may be missing;
/// - a function: its parameters, then its body, which is not there but while the body is read
///   (Decl::u.function.body); the declaration that defines a structure, a union or an enumeration:
///   what is declared in its braces (Decl::u.tag.children).
///
/// Any other declaration has one child, its initializer or its condition, or none.
///
/// \param parent A node (not NULL).
/// \return how many children the node has.
size_t Tree_childCount(TreeRef parent);

/// Get a child, in constant time, but for the first access to a sparse list after a change, which
/// prepares its entries (Init_entry()).
///
/// \param parent A node (not NULL).
/// \param i The index of a child, below Tree_childCount().
/// \return child \p i. The order is that of the source, but for the entries of an initializer
///   list, which come in the order of the elements and members they initialize.
TreeRef Tree_childAt(TreeRef parent, size_t i);

/// Where a TreeWalk is.
typedef struct TreeStep {
  /// The node, or the child that is not there.
  TreeRef ref;
  /// The level, 0 for the root.
  unsigned depth;
  /// Which child of its parent it is; 0 for the root.
  size_t index;
  /// Whether the walk is about to go into the node or has just left its last child. A node without
  /// children is entered and left; a child that is not there is only entered.
  bool entering;
} TreeStep;

/// A walk over a node and all that is in it, in the order of Tree_childAt(), without recursion. A
/// node of an initializer that several places hold (Init_isShared()) is met in each. The nodes must
/// not change while they are walked. All fields are private.
typedef struct TreeWalk {
  /// The nodes entered and not left yet, each with the child to visit next, the innermost last.
  GrowableBuffer frames_;
  /// The node to start with, until it is entered; then its node is NULL.
  TreeRef root_;
  /// The level of the last step.
  unsigned depth_;
} TreeWalk;

/// Start a walk.
///
/// \param w The walk to initialize (must not be NULL).
/// \param root The node to start from; one that is NULL is not visited.
void TreeWalk_init(TreeWalk *w, TreeRef root);

/// Go on to the next step.
///
/// \param w The walk (must not be NULL).
/// \param step Receives it (must not be NULL).
/// \return false at the end; nothing is received then.
bool TreeWalk_next(TreeWalk *w, TreeStep *step);

/// Leave out the children of the node entered last; it is still left. For the step before it: after
/// one that entered no node there is nothing to leave out.
///
/// \param w The walk (must not be NULL).
void TreeWalk_skip(TreeWalk *w);

/// \param w The walk, after a step (must not be NULL).
/// \param up A number of levels, at least 1 and at most the TreeStep::depth of the last step.
/// \return the node \p up levels above that of the last step (1 is its parent).
TreeRef TreeWalk_ancestor(const TreeWalk *w, unsigned up);

/// Free the memory of a walk, at its end or before.
///
/// \param w The walk (must not be NULL).
void TreeWalk_done(TreeWalk *w);

/// The bounds of the arrays of variable length in a type as it is written, from the outermost,
/// through arrays, pointers (to blocks too), the results of functions and atomic types. An array
/// whose elements are of variable length is of variable length itself (C11 6.7.6.2p4), so that its
/// bound is one of them though it is constant: the `3` of `int[3][n]`, not that of `int (*[3])[n]`.
/// A typedef name or a `typeof` ends it: what is in it is evaluated where that is written. A `[*]`
/// is no bound.
///
/// \param type The type (must not be NULL); receives what is left of it after the bound found; at
///   the end, the type that ended it, or in which nothing is of variable length.
/// \return the next one, NULL if there is none.
const struct Expr *Tree_nextBound(QualType *type);

#endif // TREE_H
