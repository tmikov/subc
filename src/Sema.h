#ifndef SEMA_H
#define SEMA_H

/// \file Sema.h
/// Sema - the semantic layer of the compiler proper.
///
/// The parser calls sema for every decision that needs the symbol table or the types. Sema owns
/// the scopes (see Scope.h) and the declarations, and reports its diagnostics, with Clang 18's
/// texts, through the SourceMgr.
///
/// At the start of a compilation sema declares at file scope, as Clang does, the implicit
/// typedefs `__builtin_va_list` (the target's, see TypeTable_vaList()), `__int128_t` and
/// `__uint128_t` (see TypeTable_int128Typedef()).
///
/// The parser hands sema what it parsed: the declaration specifiers one by one (DeclSpec, see
/// Sema_declSpecKeyword()), the derivations of each declarator (Declarator, DeclChunk), and the
/// operands and operators of each expression, which sema builds into typed trees (Expr.h). Sema
/// also keeps the translation unit's `#pragma pack` state, which the parser updates as it
/// consumes each pragma.
///
/// Sema's interface is split by subject: this header (declarations), SemaDeclSpec.h (specifiers,
/// declarators), SemaExpr.h (expressions and constant expressions), SemaTag.h (structures, unions
/// and enumerations), SemaStmt.h (function bodies and statements), SemaAttr.h (attributes),
/// SemaQual.h (qualifiers and atomic types). Every function that takes sema's state takes it first
/// and is named `Sema_*`, in these headers and in those that only sema's own files include
/// (SemaFunction.h, SemaExprInternal.h and the other `Internal.h` ones); a function of another
/// object sema defines is named after its type (`DeclSpec_*`).

#include "Decl.h"
#include "DiagRecorder.h"
#include "Expr.h"
#include "GrowableBuffer.h"
#include "IdentTable.h"
#include "Init.h"
#include "PragmaPack.h"
#include "Scope.h"
#include "SemaContext.h"
#include "SemaDeclSpec.h"
#include "SourceMgr.h"
#include "StringRefVoidTable.h"
#include "StringTable.h"
#include "TokenStream.h"
#include "Type.h"
#include "UintptrVoidTable.h"

#include <stdbool.h>

struct Stmt;

/// The working memory of the walk over an expression with modifications (see Sema::sequence_),
/// whose parts are described in SemaSequence.c (SequenceWalk).
typedef enum SequenceBuffer {
  /// The nodes being visited.
  SEQUENCE_FRAMES,
  /// The operators with regions being visited.
  SEQUENCE_REGIONS,
  /// The objects of the expression.
  SEQUENCE_OBJECTS,
  /// The modifications in the operands and calls being visited.
  SEQUENCE_EFFECTS,
  /// Their number.
  SEQUENCE_BUFFER_COUNT,
} SequenceBuffer;

/// The function whose body is being parsed. The parser keeps it on its machine stack (see
/// Sema_startFunctionBody()).
typedef struct FunctionState {
  /// The declaration of the definition, maybe an invalid one.
  Decl *fn;
  /// What the function returns, as written; NULL if it is not known because of an error.
  QualType resultType;
  /// Whether the body lost something to an error (see Stmt::hasError), once it is finished.
  bool hasError;
  /// Whether the definition is an inline one (C11 6.7.4p7), not the external definition.
  bool isInlineDefinition;
  /// Whether the function is `inline` and has external linkage, its definition an inline one or
  /// not.
  bool isExternalInline;
  /// Whether a declaration of such a function, up to its definition, has `extern` or `static`.
  bool hasStorageClass;
  /// The number of the body: the bodies of a compilation are numbered from 1.
  unsigned number;
  /// The number of the calls in it so far that may run.
  unsigned callCount;
  /// Whether a declaration in the body so far makes a scope that no jump may enter (see
  /// Sema_makesJumpScope()). As in Clang an object whose declarator or specifiers have an error
  /// does not count: its scope is one only beside another that does.
  bool hasJumpScope;
  /// Whether there was a `goto` or a `switch` in the body so far.
  bool hasJump;
  /// Whether there was an annotation `__attribute__((fallthrough));` in the body so far.
  bool hasFallthrough;
  /// The context around the body, for its end.
  EvalContext around_;
} FunctionState;

/// The state of the structures, unions and enumerations being defined (see SemaTag.h). All
/// fields are private.
typedef struct SemaTags {
  /// The structures, unions and enumerations being defined, the innermost last.
  GrowableBuffer frames_;
  /// RecordMember[]: the members of the structures and unions being defined, each one's after
  /// those of the one it is nested in.
  GrowableBuffer members_;
  /// The names of the members of the structures and unions being defined, those of their
  /// anonymous members' members included, each one's after those of the one it is nested in.
  GrowableBuffer names_;
  /// Ident * -> 1 + the index in \c names_ of the innermost entry of that name.
  UintptrVoidTable index_;
  /// Decl *[]: the constants of the enumerations being defined.
  GrowableBuffer enumConsts_;
  /// Decl *[]: what the structures and unions being defined declare in their bodies (see
  /// Decl::u.tag.children), each one's after those of the one it is nested in.
  GrowableBuffer children_;
} SemaTags;

/// A point in the parse of an expression, for the undeclared identifiers after it (see
/// Sema_openUndeclared()).
typedef struct UndeclaredMark {
  /// The number of those before it that no place has taken yet (Sema::openUndeclared_).
  size_t count;
  /// The size of the diagnostics of those before it that wait (Sema::deferredTypos_), in bytes.
  size_t waiting;
  /// The number of those before it that were corrected and that no place has taken yet
  /// (Sema::openCorrected_).
  size_t corrected;
} UndeclaredMark;

/// The semantic state of one compilation. The fields may be read; they are set by Sema_init().
struct Sema {
  /// Receives the diagnostics.
  SourceMgr *sm;
  /// The compilation's types.
  TypeTable *types;
  /// The compilation's identifiers.
  IdentTable *idents;
  /// The strings of the identifiers.
  StringTable *strings;
  /// The compilation's arena: the declarations, the types, the texts kept for later, and every
  /// expression that something of them points to (the bound of an array, the initializer of an
  /// object with static storage duration, the operands of attributes and of `_Static_assert`).
  BumpAlloc *alloc;
  /// The arena of expressions, statements and initializers that nothing reads after the external
  /// declaration they are in; \c alloc when nobody set another (see Sema_setArena()).
  BumpAlloc *cur;
  /// The open scopes.
  Scopes scopes;
  /// The `#pragma pack` state of the translation unit.
  PragmaPack pack;
  /// How the expression being parsed is evaluated (see SemaContext.h). Set by Sema_enterContext()
  /// and Sema_leaveContext().
  EvalContext context;
  /// The function whose body is being parsed; NULL outside of a body.
  FunctionState *function;
  /// Decl *[]: the objects of the body being parsed whose initializers are in the arena of
  /// expressions (see Sema_releaseBody()).
  GrowableBuffer bodyInits_;
  /// Decl *[]: the labels of the body being parsed, those that are only named by a `goto` too, in
  /// the order in which they are named (see Sema_lookupLabel()).
  GrowableBuffer bodyLabels_;
  /// The number of function bodies started.
  unsigned bodyCount_;
  /// While the initializer of an object is parsed, the object: the owner of the compound
  /// literals in it (see Sema_setInitOwner()); NULL otherwise.
  Decl *initOwner;
  /// Above 0 while the indexes of `__builtin_offsetof` are parsed, by the number of such operators
  /// around: an undeclared identifier's diagnostics wait in \c deferredTypos_, as Clang's delayed
  /// typo correction has them, until the outermost operator is checked (see
  /// Sema_beginDeferTypos()), or before that the place or the operator they are in reports them
  /// (see Sema_closeUndeclared() and Sema_reportWaitingTypos()).
  unsigned deferTypos_;
  /// The number of undeclared identifiers reported in the expressions being parsed that no place of
  /// theirs has taken yet (see Sema_openUndeclared()).
  size_t openUndeclared_;
  /// The number of names corrected in the expressions being parsed, an identifier's or a member's,
  /// that no place of theirs has taken yet: Clang says nothing of an unused value before it has
  /// made the correction, at the end of the place (see Sema_hasCorrected()).
  size_t openCorrected_;
  /// The number of typo corrections tried (SemaTypo.c): past Clang's limit of 50 (its
  /// `-fspell-checking-limit`), no more is tried, which keeps a broken file from costing
  /// quadratic time.
  unsigned typosCorrected_;
  /// The place of the last undeclared identifier no correction was found for where a statement
  /// starts (see Sema_correctStatementName()): the expression does not look for one again.
  SMLoc failedTypo_;
  /// DeferredTypo[]: the diagnostics waiting (SemaExprRef.c).
  GrowableBuffer deferredTypos_;
  /// DeferredTypo[]: those that waited in a `__builtin_offsetof` which is wrong for a reason of its
  /// own (it names no member, its index is no integer), or in such an item of a brace-enclosed list
  /// (a designator's index is no constant): with it Clang loses the expression they are in, and
  /// reports them at the end of the translation unit.
  GrowableBuffer lateTypos_;
  /// The nodes being evaluated by the evaluation of a constant expression, the deepest last
  /// (SemaConst.c); empty between evaluations.
  GrowableBuffer evalFrames_;
  /// The results of the evaluated nodes whose parent is not done yet (SemaConst.c).
  GrowableBuffer evalResults_;
  /// SavedEvaluation[]: what the evaluation was before each `__builtin_object_size` whose operand
  /// it is in, the innermost last (SemaConstObjectSize.c).
  GrowableBuffer evalSaved_;
  /// What the evaluations for warnings, and those that ask for an integer constant expression, keep
  /// of nodes, by node and kind of evaluation (KeptValue, in \c cur; SemaConstMemo.c), until
  /// Sema_forgetWarnedValues().
  UintptrVoidTable warnedValues_;
  /// The number of nodes the evaluations of constant expressions have visited: their cost, which
  /// the tests check.
  size_t evaluatedNodes;
  /// How often a `__builtin_constant_p` was taken for 0 where a constant is required, though it is
  /// 1 for Clang if that has a value of the operand, which subc does not compute (see
  /// NodeResult::notComputed). A change of it says that the value found meanwhile may be another
  /// one.
  size_t guessedConstantPs_;
  /// The number of pairs of association types of `_Generic` compared for compatibility: their
  /// cost, which the tests check.
  size_t genericPairsCompared;
  /// The number of items the checks of brace-enclosed initializers have checked against a
  /// subobject: their cost, which the tests check.
  size_t initItemsChecked;
  /// The number of steps the folds of `__builtin_memcmp`, `__builtin_strcmp` and
  /// `__builtin_strncmp` have taken, each over a stretch of elements that hold one value: their
  /// cost, which the tests check.
  size_t compareSteps;
  /// The overflow warnings of the constant expression being evaluated, given once it is known
  /// to be an integer constant expression (SemaConst.c).
  GrowableBuffer evalOverflows_;
  /// By SequenceBuffer: the working memory of the walk over an expression with modifications
  /// (SemaSequence.c), empty between two walks. It is not given back before the end of the
  /// translation unit, so that an expression needs no allocation; its size is what the largest
  /// expression needed, a few entries at most for each node.
  GrowableBuffer sequence_[SEQUENCE_BUFFER_COUNT];
  /// The structures, unions and enumerations being defined.
  SemaTags tags_;
  /// By entry of the table of builtins (see SemaBuiltinTable.c): the declarations of the builtin
  /// functions sema declared, once their name was first used, NULL for the others; xmalloc'ed
  /// when the first one is, NULL before.
  struct Decl **builtinDecls_;
  /// Decl *[]: the first declarations of the functions that are used and must be defined in this
  /// translation unit, in the order of their first uses (SemaUse.c).
  GrowableBuffer undefinedUses_;
  /// By name: what is known of the sections that `section` attributes put something in
  /// (SemaAttrEntity.c).
  StringRefVoidTable sections_;
  /// Records what the check of one element of a GNU range, or the walk of a node shared by the
  /// elements of a run, reports, to report it again for the others (SemaInitDesig.c,
  /// SemaExprConv.c, SemaConstCheck.c).
  DiagRecorder recorder;
  /// WaitingEntry[]: the warnings about what the function being parsed does when it runs, which
  /// wait for the end of its body, in the order they arose (SemaWaiting.c). What an entry points to
  /// is in the arena that was set when it arose (\c cur, or \c alloc for what is kept longer), so
  /// that it is there until the external declaration is finished. Empty outside of a body.
  GrowableBuffer waiting_;
  /// WaitingEntry[]: what the operands being parsed would give if they were built again (see
  /// SemaContext.h). Empty when EvalContext::again of \c context is EVAL_AGAIN_NEVER, but for what
  /// is of the operands around it.
  GrowableBuffer again_;
  /// The last warning given to Sema_warnWhenRun(), if it waits: the notes that follow go with it.
  /// NULL if it was reported at once.
  struct WaitingWarning *lastWaiting_;
  /// WaitingDeclUse[]: the uses of deprecated and unavailable declarations in the declarations
  /// being parsed, which wait until what each of these declares is known, those of the innermost
  /// declaration last (SemaAvailability.c). One buffer for the whole compilation, empty between
  /// external declarations and in the statements of a body.
  GrowableBuffer uses_;
  /// Whether such uses wait now: a declaration is being parsed.
  bool usesWait_;
};

/// Open the file scope and declare the built-in typedefs in it; start the `#pragma pack` state
/// with no value and an empty stack.
///
/// \param s The state to initialize (must not be NULL).
/// \param sm Receives the diagnostics (must not be NULL).
/// \param types The compilation's types (must not be NULL).
/// \param idents The compilation's identifiers (must not be NULL).
/// \param strings The strings of \p idents (must not be NULL).
/// \param alloc The compilation's arena (must not be NULL), the one of expressions too until
///   Sema_setArena().
/// All of them must outlive the state.
void Sema_init(
    Sema *s,
    SourceMgr *sm,
    TypeTable *types,
    IdentTable *idents,
    StringTable *strings,
    BumpAlloc *alloc);

/// Close every scope, so that no identifier leads to a declaration any more, and free the
/// state's own memory, the `#pragma pack` state's included. The declarations stay valid as long
/// as the arena.
///
/// \param s The state (must not be NULL).
void Sema_done(Sema *s);

/// Make \p arena the one new expressions, statements and initializers go to.
///
/// The parser gives them an arena of its own, which it resets after each external declaration, and
/// sets the compilation's (Sema::alloc) while it parses an expression that is kept longer: the
/// bound of an array, the operand of `typeof`, `_Alignas`, an attribute or `_Static_assert`, and
/// the initializer of an object with static storage duration, with all that is built inside. What
/// sema computes from an initializer and keeps in it is in the arena set then.
///
/// \param s The state (must not be NULL).
/// \param arena The arena (must not be NULL).
/// \return the one until now, to be set again.
BumpAlloc *Sema_setArena(Sema *s, BumpAlloc *arena);

/// Forget the values that the evaluations for warnings keep, as they are found by the addresses of
/// nodes: before the arena of expressions is reset, whose memory the next nodes have
/// (SemaConstMemo.c).
///
/// \param s The state (must not be NULL).
void Sema_forgetWarnedValues(Sema *s);

/// For the assertion that the arena of expressions may be reset: sema holds no expression of a
/// declaration being parsed.
///
/// \param s The state (must not be NULL).
/// \return whether nothing is open but the file scope: no structure, union or enumeration being
///   defined, no function body, no evaluation, no record of diagnostics, no initializer nor
///   operand, no undeclared identifier that no place has taken or whose diagnostics wait, no
///   warning that waits for the end of a body, no value kept for warnings.
bool Sema_isBetweenDeclarations(const Sema *s);

/// Report an error whose text may quote types as Clang quotes them. The format is printf's,
/// restricted to `%s`, `%d`, `%u`, `%llu`, `%zu` and `%%`, with `%T`, which takes a QualType and
/// prints it quoted (see QualType_printQuoted()), and `%C`, which prints its canonical type quoted
/// (see QualType_printCanonical()). After a fatal error has silenced the
/// diagnostics (SourceMgr_isSilenced()), nothing is formatted.
///
/// \param s The state (must not be NULL).
/// \param loc Where the error is.
/// \param format The format (must not be NULL).
void Sema_error(Sema *s, SMLoc loc, const char *format, ...);

/// Report an error about a type that is not complete, as Sema_error() does, and the note of
/// Sema_noteIncompleteType(); neither if Sema_isIncompleteReported().
///
/// \param s The state (must not be NULL).
/// \param loc Where the error is.
/// \param t The incomplete type.
/// \param format The format (must not be NULL).
void Sema_errorIncomplete(Sema *s, SMLoc loc, QualType t, const char *format, ...);

/// Report a note whose text may quote types, as Sema_error() does.
///
/// \param s The state (must not be NULL).
/// \param loc Where the note is.
/// \param format The format (must not be NULL).
void Sema_note(Sema *s, SMLoc loc, const char *format, ...);

/// Report a warning whose text may quote types, as Sema_error() does.
///
/// \param s The state (must not be NULL).
/// \param loc Where the warning is.
/// \param id The warning.
/// \param format The format (must not be NULL).
void Sema_warning(Sema *s, SMLoc loc, WarningID id, const char *format, ...);

/// \param t A type.
/// \return whether it is `void` or the atomic type of `void`. Clang does not have the latter; GCC
///   treats it as `void` as the type of a declaration, a result or a parameter, and where a pointer
///   to it is dereferenced, subscripted or added to.
static inline bool Sema_isVoidObject(QualType t) {
  // Asked of each object: not by a walk of the names of the type.
  TypeKind k = QualType_kind(t);
  return k == TY_VOID || (k == TY_ATOMIC && QualType_kind(AtomicType_value(t)) == TY_VOID);
}

/// Declare a named declaration in the current scope, with the rules of its kind of scope:
/// - an enumeration constant, in any scope: a name the scope declares already is `redefinition of
///   enumerator 'x'` (`redefinition of 'x'` after something else) with the note `previous
///   definition is here`, and the constant is dropped;
/// - in the scope of a function's parameters, a parameter: a name declared there already is
///   `redefinition of parameter 'a'` with the note `previous declaration is here`, and the
///   parameter becomes unnamed (Decl::ident NULL) and invalid;
/// - at file scope and in a block, an object, a function or a typedef name, with the rules of C11
///   6.2.2 (linkage), 6.2.7 (composite types) and 6.9 (definitions), and Clang's diagnostics,
///   below.
///
/// Before the call the declaration has its name, ranges, type (resolved), storage class as
/// written, attributes, parameters for a function, and DEF_FULL for a function with a body or an
/// object with an initializer. Sema sets DEF_TENTATIVE for an object without `extern` and
/// without an initializer at file scope, DEF_FULL in a block, and the linkage: internal with
/// `static` at file scope; for a redeclaration, that of the earlier declaration; else external for
/// an object or a function, but none for an object of a block without `extern`, nor for the others.
///
/// The earlier declaration is that of the current scope; without one, for a declaration with
/// linkage in a block, the one with linkage that the scopes around have, that of the builtin of its
/// name, or the first one of the name in a block that is closed (Ident::linked), whose type is
/// compared but not taken over. With an earlier declaration:
/// - of another kind: `redefinition of 'x' as different kind of symbol`;
/// - typedef names: the underlying types must be the same (alignment aside, see
///   QualType_isSame()), else `typedef redefinition with different types ('T1'
///   vs 'T2')`;
/// - objects: the types must be compatible (QualType_compatible()), else `redefinition` (for a
///   definition or a tentative definition) or `redeclaration of 'x' with a different type: 'T1'
///   vs 'T2'`; `static` after a declaration with external linkage is `static declaration of 'x'
///   follows non-static declaration`; neither `static` nor `extern` after a first declaration
///   with `static` is `non-static declaration of 'x' follows static declaration`; in a block,
///   where one of the two has no linkage, `redefinition of 'x'`, `extern declaration of 'x' follows
///   non-extern declaration` or `non-extern declaration of 'x' follows extern declaration`;
///   `_Thread_local` on one but not the other is an error, but the two are linked;
/// - functions: after an invalid one, the new one is invalid, not linked and not made visible,
///   without a diagnostic; `static` after a declaration with external linkage is an error as for
///   objects; the types must be compatible, else `conflicting types for 'f'`; between one without
///   a parameter type list and one with parameters, Clang's warning comes first, at the one
///   without: `a function declaration without a prototype is deprecated in all versions of C and
///   is treated as a zero-parameter prototype in C23, conflicting with a previous declaration`
///   (`subsequent` when the one without is the earlier one; `definition` instead of
///   `declaration` only for the new one, when it is a definition), or, when the type of the one
///   without has parameters (an earlier one with a prototype gave them), `a function declaration
///   without a prototype is deprecated in all versions of C and is not supported in C23`; with
///   the note `conflicting prototype is here` at the one with, except when the one without is a
///   new definition.
///
/// Each error has the note `previous declaration is here` or `previous definition is here` (for
/// a definition or a tentative definition, a typedef name, an enumeration constant, and every
/// declaration of another kind) at the earlier declaration's name; no note for an implicit one.
/// A conflicting declaration is invalid, keeps its own type, is not linked and is not made
/// visible if its own scope has the earlier one, which stays in force; at file scope it is kept
/// among the declarations.
///
/// Otherwise the declaration is linked to the earlier one (Decl::prev, Decl::first), gets the
/// composite type (TypeTable_composite(), with the later type preferred for an object and the
/// earlier one for a function, as Clang merges them), and becomes the visible one. A second
/// definition (DEF_FULL) of the same entity is then `redefinition of 'x'`, with the note at the
/// earlier valid definition: it stays linked but is invalid, as in Clang; but a GNU89 inline
/// definition (`extern inline` with `gnu_inline`) may be followed by another definition. The
/// attributes are merged as Clang's mergeDeclAttributes() merges them (for an object before its
/// type is checked, for a function once its type is compatible): an asm label and the attributes
/// kept on the declaration (DeclExtra::attrs) that the definition of the entity does not have are
/// `attribute declaration must precede definition` at each, with the note `previous definition is
/// here`, and dropped (`_Alignas`: `'_Alignas' must be specified on definition if it is specified
/// on any declaration` at the definition, with the note `declared with '_Alignas' attribute
/// here`); an asm label that differs from the earlier one is `conflicting asm label`, with the
/// note `previous declaration is here` at the earlier label. The declaration inherits the asm
/// label and the attributes it does not have.
///
/// A function whose name is an overload set (a function of it is `overloadable`), or that is
/// `overloadable` itself, redeclares the function of the set with the same parameter types (the
/// return type not counting; with a function without a prototype, any), else it is a new
/// function of the set, visible beside the others; a second one without the attribute is `at
/// most one overload for a given name may lack the 'overloadable' attribute`, with the note
/// `previous unmarked overload of function is here`. A redeclaration with the attribute when
/// the earlier declaration has none, or the reverse, is `redeclaration of 'f' must (not) have
/// the 'overloadable' attribute` with the note `previous (unmarked) overload of function is here`,
/// after which it has it as the earlier one does.
///
/// A declaration already invalid when it comes is not checked against an earlier one; it is made
/// visible only if no declaration of its name is.
///
/// \param s The state (must not be NULL).
/// \param d A named declaration not yet declared (must not be NULL): DECL_ENUM_CONST; in the scope
///   of the parameters DECL_PARAM; at file scope and in a block DECL_VAR, DECL_FUNCTION or
///   DECL_TYPEDEF.
/// \return false if \p d is dropped: an enumeration constant that redefines a name, which Clang
///   leaves out of its enumeration; it is then not recorded at all. true otherwise.
bool Sema_declare(Sema *s, Decl *d);

/// Enter a place where expressions are evaluated in a way of its own: Sema::context is what \p
/// place makes of the one around it.
///
/// \param s The state (must not be NULL).
/// \param place The place.
/// \return the context around it, to give Sema_leaveContext().
EvalContext Sema_enterContext(Sema *s, EvalPlace place);

/// Leave the place entered last.
///
/// \param s The state (must not be NULL).
/// \param around What Sema_enterContext() gave.
void Sema_leaveContext(Sema *s, EvalContext around);

/// \param s The state (must not be NULL).
/// \return whether the context is the one between declarations, with nothing of an operand left.
bool Sema_isInitialContext(const Sema *s);

/// Start deferring the diagnostics of undeclared identifiers (see Sema::deferTypos_): the parser
/// calls it before the indexes of `__builtin_offsetof`.
///
/// \param s The state (must not be NULL).
/// \return what to give Sema_endDeferTypos().
UndeclaredMark Sema_beginDeferTypos(Sema *s);

/// Stop deferring the diagnostics of undeclared identifiers begun by Sema_beginDeferTypos(), after
/// the operator. Those that still wait are reported if it is valid; in another such operator they
/// go on waiting. If nothing is left of it they are kept for the end of the translation unit (see
/// Sema::lateTypos_). The operator is a place that takes the names corrected in it (see
/// Sema_hasCorrected()).
///
/// \param s The state (must not be NULL).
/// \param open What Sema_beginDeferTypos() gave.
/// \param valid Whether the operator is valid.
void Sema_endDeferTypos(Sema *s, UndeclaredMark open, bool valid);

/// Report the diagnostics of undeclared identifiers that wait since \p open. The parser calls it
/// where nothing is left of an operand, for the other operands of the same operator, as Clang does.
/// Nothing waits outside the indexes of `__builtin_offsetof`.
///
/// \param s The state (must not be NULL).
/// \param open What Sema_openUndeclared() gave before the first operand.
void Sema_reportWaitingTypos(Sema *s, UndeclaredMark open);

/// Leave the diagnostics of undeclared identifiers that wait since \p open to the end of the
/// translation unit (see Sema::lateTypos_): what they are in is wrong for a reason of its own.
///
/// \param s The state (must not be NULL).
/// \param open What Sema_openUndeclared() gave before it.
void Sema_loseWaitingTypos(Sema *s, UndeclaredMark open);

/// The start of a place that takes the undeclared identifiers in it. An undeclared
/// identifier (without a correction), or the name of an unknown member with candidates none of
/// which is suggested, leaves a node, but nothing of the innermost place it is in at whose end
/// Clang corrects the delayed typos of an expression: parentheses, the operand of a cast, both
/// operands of a subscript, the control and each association of `_Generic`, an element of a
/// brace-enclosed list, a constant expression, the bound of an array, an argument of an attribute.
/// The parser calls this where such a place starts and Sema_closeUndeclared() where it ends; the
/// end of an initializer, and of an external declaration, takes them and keeps the expression.
///
/// \param s The state (must not be NULL).
/// \return where it starts, to give Sema_closeUndeclared().
static inline UndeclaredMark Sema_openUndeclared(const Sema *s) {
  // Asked before every operand.
  return (UndeclaredMark){s->openUndeclared_, s->deferredTypos_.used, s->openCorrected_};
}

/// \param s The state (must not be NULL).
/// \param open What Sema_openUndeclared() gave.
/// \return whether there was an undeclared identifier since that no place in between has taken.
bool Sema_hasUndeclared(const Sema *s, UndeclaredMark open);

/// \param s The state (must not be NULL).
/// \param open What Sema_openUndeclared() gave.
/// \return whether the name of an identifier or a member was corrected since, and no place in
///   between has taken it. The first name of a statement is not counted: it is corrected before the
///   expression.
bool Sema_hasCorrected(const Sema *s, UndeclaredMark open);

/// Count the names corrected in an operand no longer (see Sema_hasCorrected()): that of `sizeof` or
/// `_Alignof`, or that of `__builtin_choose_expr` that is not chosen. The type of the operator does
/// not depend on it, and Clang does not wait for the correction to check what the operator is in.
///
/// \param s The state (must not be NULL).
/// \param start What Sema_openUndeclared() gave before the operand.
/// \param end What it gave after it.
void Sema_forgetCorrected(Sema *s, UndeclaredMark start, UndeclaredMark end);

/// The end of a place that keeps nothing of an expression with an undeclared identifier in it. The
/// diagnostics that wait since its start (see Sema::deferTypos_), those of corrected identifiers
/// too, are reported: not if nothing is left of the expression for another reason. What waited
/// before is not of the place.
///
/// \param s The state (must not be NULL).
/// \param open What Sema_openUndeclared() gave where the place starts; what the place takes is no
///   longer counted.
/// \param e The expression, or NULL.
/// \return NULL if an undeclared identifier was reported since and not taken, else \p e.
Expr *Sema_closeUndeclared(Sema *s, UndeclaredMark open, Expr *e);

/// Open a scope inside the current one (see Scope_push()).
///
/// \param s The state (must not be NULL).
/// \param kind The kind of the scope, not SCOPE_FILE.
void Sema_pushScope(Sema *s, ScopeKind kind);

/// \param s The state (must not be NULL).
/// \return whether the current scope is the file scope.
static inline bool Sema_atFileScope(const Sema *s) {
  return Scope_currentKind(&s->scopes) == SCOPE_FILE;
}

/// \param s The state (must not be NULL).
/// \return the number of the function body being parsed (FunctionState::number), or 0 outside of
/// one.
static inline unsigned Sema_bodyNumber(const Sema *s) {
  return s->function ? s->function->number : 0;
}

/// Close the current scope (see Scope_pop()), not the file scope.
///
/// \param s The state (must not be NULL).
void Sema_popScope(Sema *s);

// ---------------------------------------------------------------------------------------------
// Declarations (SemaDecl.c)

/// Make the declaration of a named declarator at file scope or in a block and declare it (see
/// Sema_declare()): a typedef name with `typedef`, a function if its type is a function type,
/// else an object. Each kind checks its specifiers as Clang does, in Clang's order, dropping
/// those C11 does not allow:
/// - a typedef name: `_Noreturn` and `inline` (`'X' can only appear on functions`), `_Alignas`
///   (`'_Alignas' attribute only applies to variables and fields`, at each);
/// - a function: `auto` or `register` (`illegal storage class on function`, invalid),
///   `_Thread_local` (`'_Thread_local' is only allowed on variable declarations`), `_Alignas`; in a
///   block `static` (C11 6.7.1p7);
///   for `main`, as Clang's CheckMain(): `static` (a warning), `inline` (an error), `_Noreturn` (an
///   extension warning with the note `remove '_Noreturn'`), a return type other than `int`
///   (`'main' must return 'int'`), its parameters (`...`, more than 3, 4 on the macOS targets,
///   each of the wrong type, one alone), each error making it invalid;
/// - an object: `_Noreturn`, `inline`, `_Alignas` with `register`; at file scope `auto` or
///   `register` (`illegal storage class on file-scoped variable` at the name, invalid); in a block
///   `_Thread_local` without `static` or `extern` (C11 6.7.1p3).
///
/// A variably modified type is what a typedef name, an automatic object and a `static` pointer of a
/// block may have. Where C11 6.7.6.2p2 forbids it (the file scope, an object with linkage, an array
/// of variable length that is `static` or `_Thread_local`) it is folded (see
/// Sema_foldVariablyModified()) with Clang's warning `variable length array folded to constant
/// array as an extension` at the name; when it cannot be folded, the declaration is invalid
/// and keeps its type, with Clang's error at the name: `variable length array declaration not
/// allowed at file scope` (see QualType_isVariableArray()) or `variably modified type declaration
/// not allowed at file scope`, in a block `cannot have 'extern' linkage` or `cannot have 'static'
/// storage duration` in the place of `not allowed at file scope`; for a typedef name of the file
/// scope, before both `array size is negative`, and between them `array is too large (N
/// elements)`. A function whose return type is variably modified is `function declaration cannot
/// have variably modified type`, invalid. The variable length array of any object with an
/// initializer is folded before its attributes, and also if the declaration is invalid; it is then
/// reported as that of a typedef name is. An object of type
/// `void` without `extern` is `variable has incomplete type 'void'`, invalid.
///
/// The specifiers left are recorded; a function gets the parameters of its first chunk if that
/// is a function derivation. A typedef whose specifiers define an anonymous structure, union or
/// enumeration of exactly its type names it, if it is the first (see TagType_setTypedefName()). A
/// definition with `typedef`, which the parser has reported, declares a function. After a function
/// definition is declared, a valid one whose result type is incomplete (but `void`) is `incomplete
/// result type 'T' in function definition` at its name, with the note of Sema_noteIncompleteType(),
/// and becomes invalid; then its parameters are checked as Clang's CheckParmsForFunctionDef() does:
/// one of incomplete type is `variable has incomplete type 'T'` with the note, and becomes invalid;
/// an unnamed one is the C23 extension `omitting the parameter name in a function definition is a
/// C23 extension`; a `[*]` bound in one's type the error `variable length array must be bound in
/// function definition`. An object named `main` with external linkage is, once declared, Clang's
/// warning `variable named 'main' with external linkage has undefined behavior` where its
/// declaration starts.
///
/// The attributes of the declaration are taken after the checks of its specifiers (see
/// Sema_processDeclAttrs()), `mode` changing its type; an object with `_Alignas` is checked
/// (Sema_checkAlignasUnderalignment()) before its type is folded; the asm label is recorded on
/// an object or a function. Once declared, an `overloadable` function whose type has no
/// prototype is `'overloadable' function 'f' must have a prototype`, and loses the attribute.
///
/// \param s The state, at file scope or in a block (must not be NULL).
/// \param ds The specifiers, finished (must not be NULL).
/// \param d The declarator, named (must not be NULL).
/// \param def DEF_FULL for a function definition, DEF_NONE otherwise.
/// \return the declaration.
Decl *Sema_actOnDeclarator(Sema *s, const DeclSpec *ds, Declarator *d, DefKind def);

/// Make the declaration of a parameter, with its declared type (see Decl_setParamType(); the
/// qualifiers, `static` and the bound of an array derivation written first are kept), and if it
/// is named, declare it in the current scope, the prototype's. Its specifiers are checked as
/// Clang's ActOnParamDeclarator() does, each dropped after its error: a storage class other than
/// `register` (`invalid storage class specifier in function declarator`, `_Thread_local` with
/// it), `_Thread_local`, `inline`, `_Noreturn`; then, after its type, a name already declared in
/// the prototype (`redefinition of parameter 'a'` with the note `previous declaration is here`:
/// the parameter is left unnamed and invalid), and `_Alignas` (`'_Alignas' attribute cannot be
/// applied to a function parameter`, at each); then its attributes (see Sema_processDeclAttrs()),
/// `mode` changing its type before it is adjusted.
///
/// \param s The state, with a prototype scope open (must not be NULL).
/// \param ds The specifiers, finished (must not be NULL).
/// \param d The declarator (must not be NULL); its name is dropped after a redefinition.
/// \return the declaration.
Decl *Sema_actOnParam(Sema *s, const DeclSpec *ds, Declarator *d);

/// Start the declaration list of a function definition with an identifier list (C11 6.9.1p6): the
/// function derivation gets an array of parameters, none of them there yet.
///
/// \param s The state (must not be NULL).
/// \param c The derivation, with its names (must not be NULL).
void Sema_startListedParams(Sema *s, DeclChunk *c);

/// Make the parameter that a declarator of the declaration list declares (see Sema_actOnParam()),
/// and give it its place among those of the identifier list; one with another name is `parameter
/// named 'b' is missing` at it, and stays declared in the scope of the list alone. What an error
/// left without a name has no place either.
///
/// \param s The state, with the scope of the list open (must not be NULL).
/// \param ds The specifiers, finished (must not be NULL).
/// \param d The declarator (must not be NULL).
/// \param c The function derivation (must not be NULL).
/// \param next The index of the name after that of the last parameter that got a place, 0 at first,
///   where the search starts: the parameters are mostly declared in the order of the list.
void Sema_actOnListedParam(Sema *s, const DeclSpec *ds, Declarator *d, DeclChunk *c, size_t *next);

/// End the declaration list: each name of the identifier list that it does not declare, from the
/// last to the first, is Clang's error by default `parameter 'a' was not declared, defaults to
/// 'int'; ISO C99 and later do not support implicit int` at the name, and declared as an `int`.
///
/// \param s The state, with the scope of the list open (must not be NULL).
/// \param c The function derivation (must not be NULL); each of its parameters is there after this.
void Sema_finishListedParams(Sema *s, DeclChunk *c);

/// A declaration without a declarator (`int;`, `struct S;`), as Clang's
/// ParsedFreeStandingDeclSpec() checks it outside a record (nothing after an invalid tag):
/// `inline`, `restrict`, `_Noreturn` are errors; `typedef requires a name`; `declaration does not
/// declare anything` without a tag (but after an error) or for an anonymous record; for a tag,
/// `'static' ignored on this declaration` and `attribute 'x' is ignored, place it after...`.
///
/// \param s The state (must not be NULL).
/// \param ds The specifiers, finished (must not be NULL).
/// \return the structure, union or enumeration it declares; NULL if none.
Decl *Sema_actOnNoDeclarators(Sema *s, const DeclSpec *ds);

/// An initializer after the declarator of \p decl, parsed after the declaration was made (its
/// name is in scope in it), as Clang's AddInitializerToDecl() takes it: an invalid declaration
/// ignores it; a typedef name or a function is `illegal initializer (only variables can be
/// initialized)` at its name, invalid; an `extern` object of a block (C11 6.7.9p5) is `declaration
/// of block scope identifier with linkage cannot have an initializer`, invalid; an object of
/// incomplete type (but an array of unknown bound of a complete element type) is `variable has
/// incomplete type 'T'`, invalid; an object with an earlier definition is `redefinition of 'x'`
/// with the note `previous definition is here`, invalid. Then the initializer, as Clang's
/// InitializationSequence checks it (see SemaInit.c): an expression is converted to the object's
/// type (an array takes a string literal, or a compound literal of its type, which complete an
/// array of unknown bound); a brace-enclosed list is checked as Clang's InitListChecker checks it
/// (SemaInitList.c), the array of unknown bound completed. Then Clang's checks of the complete
/// initializer; its warning
/// `'extern' variable has an initializer` for an object declared `extern`, but not after an error
/// in the initializer; and, if it does not have automatic storage duration, its constant
/// initializer (C11 6.7.9p4). The object becomes a definition, its typed initializer kept
/// (Decl::u.var.init): of an expression that is not converted, or a list with an error, a recovery
/// expression over it, or over the elements of the list (see Sema_recoveryExpr()).
/// Decl::initHasError says that there is an error in it. A list that an error leaves unchecked
/// gives an array of unknown bound one that is not known (ARRAY_BOUND_ERROR); an object whose type
/// has such a bound takes any initializer as it is written.
///
/// \param s The state (must not be NULL).
/// \param decl The declaration just made by Sema_actOnDeclarator() (must not be NULL).
/// \param init The initializer when it is an assignment-expression, else NULL.
/// \param list The initializer when it is a brace-enclosed list, else NULL; one of the two is there
///   (see Sema_actOnInitializerError() for one of which nothing is left).
void Sema_actOnInitializer(Sema *s, Decl *decl, Expr *init, InitList *list);

/// Make \p decl the object whose initializer is being parsed, the owner of the compound
/// literals in it (see ConstCompoundLiteral::owner).
///
/// \param s The state (must not be NULL).
/// \param decl The object, or NULL for none.
/// \return the object before.
Decl *Sema_setInitOwner(Sema *s, Decl *decl);

/// An initializer after the declarator of \p decl of which an error leaves nothing, as Clang's
/// ActOnInitializerError() takes it: the object stays as it was declared, but an object whose
/// type, its arrays' elements, is incomplete is `variable has incomplete type 'T'`, invalid.
///
/// \param s The state (must not be NULL).
/// \param decl The declaration just made by Sema_actOnDeclarator() (must not be NULL).
void Sema_actOnInitializerError(Sema *s, Decl *decl);

/// The end of a declaration that a declarator made, after its initializer if it has one: what is
/// checked of the attributes of an object then (Clang's FinalizeDeclaration(); see
/// Sema_checkMergedAttrs() and Sema_enterObjectSection()). Nothing for one of another kind.
///
/// \param s The state (must not be NULL).
/// \param decl The declaration (must not be NULL).
void Sema_finishObject(Sema *s, Decl *decl);

/// The end of the declarator of \p decl without an initializer, as Clang's
/// ActOnUninitializedDecl() takes it: the first declaration of an object, a tentative definition
/// with `static` (internal linkage), valid, of an incomplete type that is not an array (C11
/// 6.9.2p3) is Clang's extension warning on by default `tentative definition of variable with
/// internal linkage has incomplete non-array type 'T'`, with the note of
/// Sema_noteIncompleteType(); it stays valid, as GCC accepts it. An object of a block without
/// `extern` must have a complete type (C11 6.7p7): an array of unknown bound is `definition of
/// variable with array type needs an explicit size or an initializer`, invalid declarations
/// included, another type `variable has incomplete type 'T'`; it is then invalid.
///
/// \param s The state (must not be NULL).
/// \param decl The declaration just made by Sema_actOnDeclarator() (must not be NULL).
void Sema_actOnUninitializedDecl(Sema *s, Decl *decl);

/// A `_Static_assert` (C11 6.7.10): its condition, converted to `_Bool`, is
/// checked as CONST_STATIC_ASSERT (see Sema_checkConstant()). When it is 0, Clang's error:
/// `static assertion failed: msg` at the condition when it, or the part of it that failed (the
/// first operand of a chain of `&&` that is not an integer constant and evaluates to false), is
/// an integer constant; otherwise `static assertion failed due to requirement 'expr': msg` at
/// that part, printed as Clang prints it, followed for a binary operator other than `||` by the
/// note `expression evaluates to '4 == 8'` at the operator when an operand is worth it. Without a
/// message, the text ends before the `:`. At file scope the declaration is recorded among its own.
///
/// \param s The state (must not be NULL).
/// \param kwLoc The `_Static_assert`.
/// \param cond The condition (must not be NULL).
/// \param message The message, decoded; NULL for none.
/// \return the declaration, invalid if its condition is no constant.
Decl *Sema_actOnStaticAssert(Sema *s, SMLoc kwLoc, Expr *cond, const StringBuffer *message);

/// At the end of the translation unit, as Clang's ActOnEndOfTranslationUnit(): the `#pragma
/// pack` pushes left on the stack (PragmaPack_reportUnterminated()), the functions used and not
/// defined (Sema_reportUndefined()), then the tentative definitions of objects (C11 6.9.2p2): for
/// each object with one and no definition, its last one: an array of unknown bound is `tentative
/// array definition assumed to have one element` and gets one; an incomplete type is `tentative
/// definition has type 'T' that is never completed`, with the note of Sema_noteIncompleteType(),
/// and the object is invalid.
///
/// \param s The state, with only the file scope open (must not be NULL).
void Sema_actOnEndOfTranslationUnit(Sema *s);

#endif // SEMA_H
