#ifndef SEMACONSTINTERNAL_H
#define SEMACONSTINTERNAL_H

/// \file SemaConstInternal.h
/// What the files of the constant evaluator share: `SemaConst.c` (the walk of a tree and the
/// arithmetic nodes), `SemaConstAddress.c` (lvalues and addresses), `SemaConstRead.c` (the reads of
/// constant objects), `SemaConstInit.c` (the values the nodes of an initializer give),
/// `SemaConstBuiltin.c` (the calls of builtin functions it folds), `SemaConstObjectSize.c`
/// (`__builtin_object_size`), `SemaConstUnknown.c` (whether a node has a value where the host
/// cannot compute what decides it), `SemaConstMemo.c` (what the evaluations for warnings remember),
/// `SemaConstCheck.c` (the contexts: what each makes of an evaluation, with Clang 18's diagnostics)
/// and `SemaConstStatic.c` (the static initializers). Nothing else may include it but
/// `SemaInitUnion.c`, which looks for the object an initializer copies.

#include "Init.h"
#include "SemaBuiltinInternal.h"
#include "SemaExprInternal.h"

/// Whether a subexpression is an integer constant expression, as Clang's CheckICE() classifies
/// it, from the best to the worst.
typedef enum IceKind {
  /// An integer constant expression.
  ICE_YES,
  /// One only where it is not evaluated: a `/` or `%` whose right operand is 0, the signed
  /// `MIN / -1` and `MIN % -1`, a comma; also an operator with such an operand, where which one is
  /// evaluated depends on a value this host cannot compute.
  ICE_IF_UNEVALUATED,
  /// Perhaps one for Clang, in either way, or not one: it has a part that is one if it has a value,
  /// which subc does not compute (NodeResult::notComputed). Nowhere is it taken for one.
  ICE_NOT_COMPUTED,
  /// Not one.
  ICE_NO,
} IceKind;

/// What the evaluation knows of a node once its children are done.
typedef struct NodeResult {
  /// Whether the node is an integer constant expression.
  IceKind ice;
  /// Whether it has a value: no operation in it that its value depends on failed. Computed also
  /// for a node that is not evaluated, without its problems being recorded, since whether its
  /// parent is an integer constant expression may depend on it.
  bool hasValue;
  /// The value, of the node's type, when \c hasValue; perhaps unknown (see ConstValue::known).
  /// Of an lvalue (and a function designator), the address of the object (or function) it
  /// designates, of the node's type.
  ConstValue value;
  /// Of a node with \c hasValue: if a value this host cannot compute decides whether it has one, as
  /// in `1.0L ? 1 : i` and `1 / (int)1.0L`, the floating type whose format the host lacks (see
  /// ConstValue::unknownCause); otherwise its type is NULL. `__builtin_constant_p` depends on it.
  QualType undecidedCause;
  /// Without a value: whether that is only because subc does not compute what Clang does (a builtin
  /// function that it does not fold, a value this host has no format for, the size of an array with
  /// such a bound). What Clang makes of an expression without a value must not be made of this one
  /// (`__builtin_object_size`).
  bool notComputed;
} NodeResult;

/// A node on the path of the walk.
typedef struct EvalFrame {
  /// The node.
  const Expr *e;
  /// Whether it is evaluated: the operations it does are those of the expression's value.
  bool evaluated;
  /// Whether it is the operand of `&` (through parentheses, `__extension__` and selections): an
  /// lvalue of type `void` (`*` of a `void *`) designates an object only there; elsewhere its value
  /// is wanted, which it has not.
  bool addressed;
  /// ConstEvalState::undefined before it: while a node is evaluated, that says whether something in
  /// the node was undefined behaviour.
  bool undefinedBefore;
  /// Whether a problem or a failure was recorded before it.
  bool problemBefore;
  /// Whether it is the address `__builtin_object_size` asks about, or gives its base: an access to
  /// a member of something without a value is then the base itself (see CONST_BASE_MEMBER).
  bool unknownBase;
  /// Evaluation::sideEffects before it.
  bool effectsBefore;
  /// Whether it is in a `__builtin_constant_p(x) ? a : b` (see Sema_isConstantPChoice()), where
  /// Clang's evaluator does not ignore side effects before a value (its EM_ConstantFold), but in a
  /// comma that is not evaluated as an operator of integers (see needsLeft() in SemaConst.c), whose
  /// left operand it ignores everywhere, and in a cast to `void`. Not with Evaluation::goesOn.
  bool foldsOnly;
  /// Sema::evaluatedNodes before it.
  size_t nodesBefore;
  /// The number of its children visited.
  unsigned next;
} EvalFrame;

/// An overflow of an evaluated operation, reported if the expression is an integer constant
/// expression.
typedef struct OverflowWarning {
  /// The operator.
  SMLoc loc;
  /// The value, wrapped.
  ConstValue value;
  /// The type the warning names.
  QualType type;
} OverflowWarning;

/// The state of one evaluation.
typedef struct Evaluation {
  /// The state.
  Sema *s;
  /// The problems of the evaluated operations.
  ConstEvalState state;
  /// Where the problem \c state keeps comes from: its operator, or the operand that is not a
  /// constant of a failure without a problem (NULL if Clang says nothing of that operand).
  SMLoc noteLoc;
  /// Whether only the value matters, not the diagnostics nor the integer-constant-expression
  /// status: an evaluated operand known to have no value (EXPR_FLAG_NEVER_CONSTANT,
  /// EXPR_FLAG_FOLD_FAILED) is then not walked.
  bool quiet;
  /// Whether the side effects before a value are ignored, as Clang's EM_IgnoreSideEffects has it:
  /// an evaluated comma has the value of its right operand whatever the left one is, and an
  /// evaluated `&&` or `||` whose left operand has no value has one if the right one decides it.
  /// The evaluation then succeeds if the root has a value, whatever \c state says.
  bool ignoreSideEffects;
  /// Whether it is for a warning or for what control does, not where a constant is required: then a
  /// `__builtin_constant_p` of what is not constant has no value unless its operand may have side
  /// effects (Clang's InConstantContext is false).
  bool forWarning;
  /// Whether the results of the nodes are kept for the evaluations after it that keep theirs, and
  /// taken from them (SemaConstMemo.c): those for warnings do, and those that only ask for an
  /// integer constant expression. A result taken has all of its fields, but of a node without a
  /// value for a warning, whose integer-constant-expression status is then not known. Of what is
  /// recorded beside the results SemaConst_takeKept() says what is right after one was taken.
  bool keeps;
  /// Whether side effects may have been skipped so far, as Clang's HasSideEffects: the evaluation
  /// went on after an operand without a value, by \c ignoreSideEffects or \c goesOn. A
  /// `__builtin_constant_p` after that is never 1.
  bool sideEffects;
  /// Whether an operand passed over has no value only because subc does not compute it
  /// (NodeResult::notComputed): Clang may have passed over nothing.
  bool passedNotComputed;
  /// EvalFrame::foldsOnly of the root, set before the evaluation; during it, that of the node whose
  /// result is computed.
  bool foldsOnly;
  /// Whether the evaluation goes on where nothing can give the whole a value any more, for the
  /// overflows in what is left (see Sema_checkIntOverflow()), as Clang's does with
  /// CheckingForUndefinedBehavior: to the other operand of a binary operator or a subscript, to
  /// both arms of a `a ? b : c` whose condition has no value, and to the operands of an assignment
  /// of integers.
  bool goesOn;
  /// Whether a `__builtin_constant_p` was evaluated, here or in a compound literal read: the value
  /// may be another one in another mode.
  bool usesConstantP;
} Evaluation;

/// Go on after an evaluated operand without a value (Evaluation::sideEffects).
///
/// \param ev The evaluation.
/// \param operand Its result; NULL if none was evaluated, before the operands of an assignment.
static inline void SemaConst_passOver(Evaluation *ev, const NodeResult *operand) {
  ev->sideEffects = true;
  ev->passedNotComputed = ev->passedNotComputed || (operand && operand->notComputed);
}

/// Start an evaluation: nothing recorded (SemaConst.c).
///
/// \param ev The evaluation to initialize.
/// \param s The state.
void SemaConst_start(Evaluation *ev, Sema *s);

/// \param ev The evaluation.
/// \param evaluated Whether a node of it is evaluated; the operand of a `__builtin_constant_p`,
///   which is not, has no value if side effects are passed over in it.
/// \return the mode of the node whose result is computed, or before the evaluation that of the root
///   (SemaConst.c).
ConstMode SemaConst_mode(const Evaluation *ev, bool evaluated);

/// Start an evaluation in a mode (SemaConst.c).
///
/// \param ev The evaluation to initialize.
/// \param s The state.
/// \param mode The mode of the root.
void SemaConst_startMode(Evaluation *ev, Sema *s, ConstMode mode);

/// Evaluate \p root, which is evaluated, without recursion (SemaConst.c).
///
/// \param ev The evaluation, started.
/// \param root The expression.
/// \param out Receives its result.
void SemaConst_evaluate(Evaluation *ev, const Expr *root, NodeResult *out);

/// \param e An expression of a structure, union or array type.
/// \return the lvalue whose object \p e reads (converted to its value, through parentheses and
///   conversions that change nothing), NULL if it reads none (SemaConstStatic.c).
const Expr *SemaConst_copiedLvalue(const Expr *e);

/// Find the object an lvalue designates, or one that a member of a value is part of, without a
/// diagnostic (SemaConstStatic.c).
///
/// \param s The state.
/// \param lvalue The lvalue, or a value of a structure, union or array type.
/// \param out Receives its address, whose path is known.
/// \return whether it is one where a constant is required.
bool SemaConst_objectAddress(Sema *s, const Expr *lvalue, ConstAddress *out);

/// Evaluate the lvalue \p lvalue, which is evaluated, without recursion, to the address of what it
/// designates, not read (SemaConst.c).
///
/// \param ev The evaluation, started.
/// \param lvalue The lvalue, or a value of a structure, union or array type.
/// \param out Receives its result.
void SemaConst_evaluateAddress(Evaluation *ev, const Expr *lvalue, NodeResult *out);

/// Record what an operation reported, if it is evaluated: its problem in the evaluation's state
/// (with its location if the state keeps it), and an overflow in the list of overflow warnings
/// (SemaConst.c).
///
/// \param ev The evaluation.
/// \param evaluated Whether the operation is evaluated.
/// \param p The problem.
/// \param d The detail.
/// \param loc The operator.
/// \param result The result of the operation (for an overflow).
void SemaConst_record(
    Evaluation *ev,
    bool evaluated,
    ConstProblem p,
    const ConstDetail *d,
    SMLoc loc,
    const ConstValue *result);

/// Record an evaluated operand that is not a constant: a failure without a note (Clang's note
/// without a text of its own), whose location becomes that of the error if nothing was kept
/// before (SemaConst.c).
///
/// \param ev The evaluation.
/// \param evaluated Whether the operand is evaluated.
/// \param loc The operand, or NULL for a failure Clang has no note for at all: a problem kept
///     before stays, and without one the error is at the start of the whole expression.
void SemaConst_recordFailure(Evaluation *ev, bool evaluated, SMLoc loc);

/// Record what another evaluation, that of a part of what is evaluated here, reported: all but its
/// overflow warnings, which are given once (SemaConst.c).
///
/// \param ev The evaluation.
/// \param state What the other recorded.
/// \param loc Evaluation::noteLoc of the other.
void SemaConst_recordState(Evaluation *ev, const ConstEvalState *state, SMLoc loc);

/// Report the overflow warnings an evaluation recorded, in the order of its operations
/// (SemaConstCheck.c).
///
/// \param s The state.
void SemaConst_reportOverflows(Sema *s);

/// \param e An expression.
/// \return where Clang's diagnostics about it point when it is the culprit (its getExprLoc()):
///   the operator of a unary or binary operator and of an assignment, the member name of a
///   member access, the location of the pointer operand of a subscript, the start of anything
///   else (a cast, a conditional, a call, an implicit conversion, a parenthesized expression).
SMLoc SemaConst_exprLoc(const Expr *e);

/// \param done The results of nodes.
/// \param count Their number.
/// \return whether each has a value (SemaConstBuiltin.c).
bool SemaConst_haveValues(const NodeResult *done, unsigned count);

/// \param r A result.
/// \param truth Receives whether its value is true.
/// \return whether its truth is known: it has a value, which this host computed, and which is
///   not the address of a weak declaration (SemaConstAddress.c).
bool SemaConst_truth(const NodeResult *r, bool *truth);

/// \param e A call.
/// \return the builtin function it calls, or BUILTIN_NONE.
BuiltinId SemaConst_calledBuiltin(const Expr *e);

/// \param e A binary operator.
/// \return whether it is a `/` or `%` of (complex) integers, which has no value for a divisor of 0.
bool SemaConst_isIntegerDivision(const Expr *e);

/// \param e A node.
/// \param kids The results of its children (see SemaConst.c), or that of the source of an
///   EXPR_OPAQUE_VALUE.
/// \param count Their number.
/// \return its NodeResult::undecidedCause, if it has a value (SemaConstUnknown.c).
QualType SemaConst_undecidedCause(const Expr *e, const NodeResult *kids, unsigned count);

/// \param e A node without a value.
/// \param kids The results of its children, as for SemaConst_undecidedCause().
/// \param count Their number.
/// \return whether it has none only because of a child that has none, or an unknown one, for that
///   reason (NodeResult::notComputed; SemaConstUnknown.c).
bool SemaConst_isNotComputed(const Expr *e, const NodeResult *kids, unsigned count);

/// \param e A node.
/// \param kids The results of its children, as for SemaConst_undecidedCause().
/// \param count Their number.
/// \return whether its value, or whether it has one, depends on the size of a type that subc does
///   not know (see QualType_isSizeNotComputed()), its children having values: a `sizeof`, a step
///   over elements of that type, or what moves, compares or measures an address in an object of it
///   (SemaConstUnknown.c).
bool SemaConst_goesByUnknownSize(const Expr *e, const NodeResult *kids, unsigned count);

/// What an evaluated node does on its way down, before its children (SemaConstAddress.c): a
/// conversion between a pointer and an integer records Clang's note before it evaluates its
/// operand, so that the note of an outer one comes first.
///
/// \param ev The evaluation.
/// \param e The node.
void SemaConst_enter(Evaluation *ev, const Expr *e);

/// The result of a reference to an object or function, a string literal, a subscript, a member
/// access, `&` or `*` (SemaConstAddress.c): the address of what it designates; of a member of the
/// value read from an object, the member's value, but for a structure, union or array its address.
///
/// \param ev The evaluation.
/// \param e The node.
/// \param evaluated Whether it is evaluated.
/// \param kids The results of its children.
/// \param r Receives its result.
void SemaConst_lvalueNode(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    const NodeResult *kids,
    NodeResult *r);

/// Convert the result of an lvalue to the value of the object it designates (SemaConstRead.c),
/// as the lvalue-to-rvalue conversion does: the root of an expression whose value a context
/// needs is converted so (Clang's DefaultLvalueConversion()).
///
/// \param ev The evaluation.
/// \param lvalue The lvalue.
/// \param evaluated Whether it is evaluated.
/// \param r Its result, which receives the value.
void SemaConst_readLvalue(Evaluation *ev, const Expr *lvalue, bool evaluated, NodeResult *r);

/// The result of a conversion whose operand or result is an address, or that reads an object
/// (SemaConstAddress.c).
///
/// \param ev The evaluation.
/// \param e The conversion.
/// \param evaluated Whether it is evaluated.
/// \param a The result of its operand.
/// \param r Receives its result.
/// \return whether it was such a conversion; otherwise nothing is done.
bool SemaConst_addressCast(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    const NodeResult *a,
    NodeResult *r);

/// The result of a binary operator whose operands are pointers or addresses converted to
/// integers (SemaConstAddress.c): pointer arithmetic, differences, comparisons.
///
/// \param ev The evaluation.
/// \param e The operator (not `&&`, `||` or the comma).
/// \param evaluated Whether it is evaluated.
/// \param kids The results of its operands, both with a value.
/// \param r Receives its value and whether it has one.
/// \return whether it was such an operator; otherwise nothing is done.
bool SemaConst_addressBinary(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    const NodeResult *kids,
    NodeResult *r);

/// The result of `-`, `~` or `!` of an address (SemaConstAddress.c).
///
/// \param ev The evaluation.
/// \param e The operator.
/// \param evaluated Whether it is evaluated.
/// \param a The result of its operand, with an address as its value.
/// \param r Receives its value and whether it has one.
void SemaConst_addressUnary(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    const NodeResult *a,
    NodeResult *r);

/// Start the detail of an operation: a value, no problem (SemaConstAddress.c).
///
/// \param d The detail.
void SemaConst_startDetail(ConstDetail *d);

/// Give \p r no value; not an integer constant expression (SemaConstAddress.c).
///
/// \param r The result.
void SemaConst_noValue(NodeResult *r);

/// Give \p r an address of type \p type; not an integer constant expression
/// (SemaConstAddress.c).
///
/// \param r The result.
/// \param type The type.
/// \param a The address.
void SemaConst_addressValue(NodeResult *r, QualType type, const ConstAddress *a);

/// \param t A type.
/// \return whether it is an array, structure or union type.
static inline bool SemaConst_isAggregate(QualType t) {
  TypeKind k = QualType_kind(t);
  return k == TY_ARRAY || k == TY_STRUCT || k == TY_UNION;
}

/// \param t A type pointed to.
/// \param size Receives its size for pointer arithmetic: 1 for `void` and functions (GNU C).
/// \return whether it has one (Clang's HandleSizeof(); SemaConstAddress.c): not for an incomplete
///   type or a variable length array.
bool SemaConst_elementSize(QualType t, uint64_t *size);

/// A leaf of an initializer tree: an INIT_EXPR, or the braced list of a scalar or complex type.
typedef struct SemaConstLeaf {
  /// The leaf.
  struct Init *init;
  /// The member of a structure or union it initializes, or NULL.
  const RecordMember *member;
} SemaConstLeaf;

/// The value zero of a type, as a hole of an initializer has it (SemaConstInit.c): a null
/// pointer, or 0; of a whole structure, union or array a value that is not computed.
///
/// \param tt The type table.
/// \param type The type.
/// \param out Receives the value.
void SemaConst_zeroValue(TypeTable *tt, QualType type, ConstValue *out);

/// \param part An entry of the initializer list of a scalar or complex type (may be NULL).
/// \return the expression in it, out of the braces of its own it may be in (`{{1}, {2}}`); NULL if
///   there is none (SemaConstInit.c).
Init *SemaConst_unbracedPart(Init *part);

/// The value of a complex object with a braced initializer: `{}` is zero, `{x}` the real part (or
/// the whole value, if \p x is complex), `{x, y}` the two parts, each possibly in braces of its
/// own (SemaConstInit.c).
///
/// \param tt The type table.
/// \param list The initializer list of a complex type, its values kept (see
///   Sema_checkStaticInit()).
/// \param mode The mode of the values.
/// \param type The complex type of the value, the list's or a sugared form of it.
/// \param out Receives the value.
/// \return false if the check of the list kept no value of a part, or one is not a number (the
///   address in `{(long)&g, 0}`).
bool SemaConst_complexOfList(
    TypeTable *tt,
    const Init *list,
    ConstMode mode,
    QualType type,
    ConstValue *out);

/// \param leaf An INIT_EXPR.
/// \param mode A mode.
/// \return what was kept of it in that mode (Init::value, Init::source and Init::sourceMode, or one
///   of Init::readings), each NULL if nothing was (SemaConstInit.c).
InitReading SemaConst_reading(const Init *leaf, ConstMode mode);

/// Keep what a leaf is in a mode (SemaConstInit.c).
///
/// \param alloc The arena of the leaf.
/// \param leaf The INIT_EXPR.
/// \param r What it is, and the mode.
void SemaConst_keepReading(BumpAlloc *alloc, Init *leaf, const InitReading *r);

/// Push the nodes under one of an initializer tree on a stack, the last first, so that they come
/// off it in the order of Tree_childAt() (SemaConstInit.c).
///
/// \param node An INIT_LIST of a structure, union, array or complex type, an INIT_UPDATE or an
///   INIT_ATOMIC, and the member it initializes: the base of an update initializes it as well.
/// \param withBase Whether the base of an update is one of them.
/// \param work The stack (SemaConstLeaf, of a node that is a leaf or not).
void SemaConst_pushParts(const SemaConstLeaf *node, bool withBase, GrowableBuffer *work);

/// The leaves under the bases of updates that elided braces made (Init::u.update.elided), which
/// Clang has no more in the initializer (SemaConstInit.c).
///
/// \param updates The updates (const Init *).
/// \param leaves Receives them (SemaConstLeaf), each node once, those of the first update first.
void SemaConst_replacedLeaves(const GrowableBuffer *updates, GrowableBuffer *leaves);

/// Look for a leaf under the bases of such updates of which something is left in the value of the
/// object: a part that holds a value (QualType_holdsValue()) and that no later change replaced. Of
/// a union only the member the changes initialize counts, if they do one (SemaConstInit.c).
///
/// \param updates The updates (const Init *), also those within the changes of another one, but not
///   those within a base.
/// \param wanted The leaves looked for, the keys, among those of SemaConst_replacedLeaves().
/// \return the first one of which something is left, in the order of the updates, then of the
///   object; NULL if there is none.
const Init *SemaConst_replacedLeafLeft(
    const GrowableBuffer *updates,
    const UintptrVoidTable *wanted);

/// Read the object at an address (Clang's handleLValueToRValueConversion()): a constant object
/// with a constant initializer, a string literal, a compound literal, with Clang's notes when
/// the read fails (SemaConstRead.c).
///
/// \param ev The evaluation.
/// \param evaluated Whether the read is evaluated.
/// \param a The address of the object read.
/// \param lvalueType The type read, qualified as the lvalue is (a volatile read fails).
/// \param loc Where the read is.
/// \param r Receives the value and whether it has one; not an integer constant expression.
/// \param run If not NULL, receives, when the read has a value and \p a designates an element of
///   an array of a known bound, the number of elements from it on, up to that bound, that an
///   initializer gives the same value at once (a hole, a GNU range, the zeros after a string),
///   for a walk over the array to read once; otherwise 1.
void SemaConst_readAddress(
    Evaluation *ev,
    bool evaluated,
    const ConstAddress *a,
    QualType lvalueType,
    SMLoc loc,
    NodeResult *r,
    uint64_t *run);

/// Fold a call of `__builtin_constant_p` or of an alignment builtin whose first argument is an
/// address, as Clang does (SemaConstBuiltin.c).
///
/// \param ev The evaluation.
/// \param e The call.
/// \param evaluated Whether it is evaluated.
/// \param id The builtin.
/// \param kids The results of its children (see the walk's childCount()).
/// \param r Receives its value and whether it has one.
/// \return whether it was such a call; otherwise nothing is done.
bool SemaConst_addressBuiltin(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    BuiltinId id,
    const NodeResult *kids,
    NodeResult *r);

/// \param call A call.
/// \param id Its builtin.
/// \return the number of its children the walk visits (SemaConstBuiltin.c): the arguments of a
///   builtin the evaluator folds, but only the first of `__builtin_expect`, and the value
///   classified then the five results of `__builtin_fpclassify`; none for a builtin it does not
///   fold, nor for a call with the wrong number of arguments.
unsigned SemaConst_builtinChildCount(const Expr *call, BuiltinId id);

/// \param call A call.
/// \param id Its builtin.
/// \param i The index of one of its children (see SemaConst_builtinChildCount()).
/// \return the child: the argument, but a classified value without its promotion to `double`.
const Expr *SemaConst_builtinChild(const Expr *call, BuiltinId id, unsigned i);

/// \param id The builtin of an evaluated call.
/// \param i The index of its next child (see SemaConst_builtinChildCount()).
/// \param done The results of its children before \p i.
/// \return whether child \p i is evaluated: not the operand of `__builtin_constant_p`, which is
///   folded only, nor the results of `__builtin_fpclassify` but the one its value selects, nor what
///   is after an argument without a value.
bool SemaConst_isBuiltinChildEvaluated(BuiltinId id, unsigned i, const NodeResult *done);

/// Fold a call of one of the builtins SemaConstBuiltin.c lists from the values of its children,
/// as Clang does: an integer constant expression when its value is an integer.
///
/// \param ev The evaluation.
/// \param e The call.
/// \param evaluated Whether it is evaluated.
/// \param id The builtin.
/// \param kids The results of its children (see SemaConst_builtinChildCount()).
/// \param r Receives its value and whether it has one.
/// \return whether it was such a call; otherwise nothing is done.
bool SemaConst_foldBuiltin(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    BuiltinId id,
    const NodeResult *kids,
    NodeResult *r);

/// The result of a node, if an evaluation before kept it (SemaConstMemo.c).
///
/// Of what the evaluation of the node would record, ConstEvalState::undefined,
/// Evaluation::sideEffects and Evaluation::passedNotComputed are recorded too. The rest is not to
/// be read once a result was taken: ConstEvalState::failed is set for each node without a value,
/// also where its evaluation records no failure; the problem (ConstEvalState::problem,
/// Evaluation::noteLoc), Evaluation::usesConstantP and the count of guesses at a
/// `__builtin_constant_p` (Sema::guessedConstantPs_) are as if there were nothing in the node.
///
/// \param ev The evaluation, with Evaluation::keeps.
/// \param f The frame of the node, not started.
/// \param r Receives its result.
/// \return whether it was kept; otherwise nothing is done.
bool SemaConst_takeKept(Evaluation *ev, const EvalFrame *f, NodeResult *r);

/// Keep the result of a node, if it is the same in every place, and is no value or took more than a
/// few nodes (SemaConstMemo.c).
///
/// \param ev The evaluation, with Evaluation::keeps, its state that of the node alone.
/// \param f The frame of the node.
/// \param r Its result.
void SemaConst_keep(const Evaluation *ev, const EvalFrame *f, const NodeResult *r);

/// \param e The first argument of `__builtin_object_size`.
/// \return the address it asks about: without the casts that only change the type pointed to, as
///   after one the path to a part of the object is not known any more (Clang's
///   ignorePointerCastsAndParens(); SemaConstObjectSize.c).
const Expr *SemaConst_objectSizeOperand(const Expr *e);

/// Enter the operand of a `__builtin_object_size`, whose side effects are ignored: until
/// SemaConst_leaveObjectSizeOperand() nothing of it counts for the evaluation around it
/// (SemaConstObjectSize.c).
///
/// \param ev The evaluation, saved.
void SemaConst_enterObjectSizeOperand(Evaluation *ev);

/// Leave the operand entered last (SemaConstObjectSize.c).
///
/// \param ev The evaluation, restored.
/// \param evaluated Whether the call is evaluated: the overflows in its operand are then kept.
void SemaConst_leaveObjectSizeOperand(Evaluation *ev, bool evaluated);

/// \param e A node with EvalFrame::unknownBase.
/// \param child One of its children.
/// \return whether \p child gives the base of its address (SemaConstObjectSize.c).
bool SemaConst_keepsUnknownBase(const Expr *e, const Expr *child);

/// The result of a node with EvalFrame::unknownBase, if that decides it (SemaConstObjectSize.c).
///
/// \param e The node.
/// \param kids The results of its children.
/// \param r Receives its result.
/// \return whether it is a member of something without a value; otherwise it is as any node.
bool SemaConst_unknownBase(const Expr *e, const NodeResult *kids, NodeResult *r);

/// \param call A call without a value.
/// \return whether Clang may have one, by a look at the arguments. SemaConst_mayFoldCall() knows
///   better, once they are evaluated (SemaConstObjectSize.c).
bool SemaConst_isCallNotComputed(const Expr *call);

/// \param call A call without a value.
/// \return whether Clang knows how many bytes there are where the result points to, which is
///   all that it knows of the result (SemaConstObjectSize.c).
bool SemaConst_isAllocation(const Expr *call);

/// \param call A call.
/// \return the number of its arguments if Clang computes the function that is called from their
///   values and subc does not (see Sema_isFoldedByClang()), otherwise 0. An evaluation for a
///   warning evaluates them, to know whether Clang can (SemaConstObjectSize.c).
unsigned SemaConst_argumentsToFold(const Expr *call);

/// \param call A call for which SemaConst_argumentsToFold() is not 0.
/// \param args The results of the arguments.
/// \return whether Clang may have a value of it: not if an argument has none, or is the address of
///   characters that no constant expression reads (SemaConstObjectSize.c).
bool SemaConst_mayFoldCall(const Expr *call, const NodeResult *args);

/// The result of a `__builtin_object_size`: the bytes from the address to the end of its object or
/// of the part of it, 0 past that; if it is not known, the most or the least there is if the
/// operand may have side effects, else no value (SemaConstObjectSize.c).
///
/// \param ev The evaluation.
/// \param e The call, with two arguments.
/// \param evaluated Whether it is evaluated.
/// \param kids The results of its second argument, then of its operand.
/// \param r Receives its result.
void SemaConst_objectSizeNode(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    const NodeResult *kids,
    NodeResult *r);

#endif // SEMACONSTINTERNAL_H
