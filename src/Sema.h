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
/// Sema's interface is split by subject: this header (declarations, specifiers, declarators),
/// SemaExpr.h (expressions and constant expressions), SemaTag.h (structures, unions and
/// enumerations), SemaAttr.h (attributes), SemaQual.h (qualifiers and atomic types). Every
/// function that takes sema's state takes it first and is named `Sema_*`, in these headers and in
/// the internal ones that only sema's own files include (SemaExprInternal.h, SemaTagInternal.h); a
/// function of another object sema defines is named after its type (`DeclSpec_*`).

#include "Attr.h"
#include "Decl.h"
#include "DiagRecorder.h"
#include "Expr.h"
#include "GrowableBuffer.h"
#include "IdentTable.h"
#include "Init.h"
#include "PragmaPack.h"
#include "Scope.h"
#include "SourceMgr.h"
#include "StringTable.h"
#include "TokenStream.h"
#include "Type.h"
#include "UintptrVoidTable.h"

#include <stdbool.h>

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
} UndeclaredMark;

/// The semantic state of one compilation. The fields may be read; they are set by Sema_init().
typedef struct Sema {
  /// Receives the diagnostics.
  SourceMgr *sm;
  /// The compilation's types.
  TypeTable *types;
  /// The compilation's identifiers.
  IdentTable *idents;
  /// The strings of the identifiers.
  StringTable *strings;
  /// The compilation's arena: the declarations.
  BumpAlloc *alloc;
  /// The open scopes.
  Scopes scopes;
  /// The `#pragma pack` state of the translation unit.
  PragmaPack pack;
  /// Above 0 while the operand of a `sizeof` or `_Alignof` is parsed: it is not evaluated, and
  /// Clang's warnings about unused values are not given there (see Sema_setUnevaluated()).
  unsigned unevaluated;
  /// Whether the expression being parsed is potentially evaluated, as an initializer is (see
  /// Sema_setEvaluated()): Clang's warnings about what an operator does when it runs (a division
  /// by zero, a shift count out of range, an index out of bounds) are given there only, and not
  /// in an unevaluated operand (see \c unevaluated) in it. False in the constant expressions of
  /// declarations (array bounds, enumerators, bit-field widths, `_Static_assert`).
  bool evaluated;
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
  /// The number of typo corrections tried (SemaTypo.c): past Clang's limit of 50 (its
  /// `-fspell-checking-limit`), no more is tried, which keeps a broken file from costing
  /// quadratic time.
  unsigned typosCorrected_;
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
  /// The number of nodes the evaluations of constant expressions have visited: their cost, which
  /// the tests check.
  size_t evaluatedNodes;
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
  /// The structures, unions and enumerations being defined.
  SemaTags tags_;
  /// By entry of the table of builtins (see SemaBuiltinTable.c): the declarations of the builtin
  /// functions sema declared, once their name was first used, NULL for the others; xmalloc'ed
  /// when the first one is, NULL before.
  struct Decl **builtinDecls_;
  /// Records what the check of one element of a GNU range, or the walk of a node shared by the
  /// elements of a run, reports, to report it again for the others (SemaInitDesig.c,
  /// SemaExprConv.c, SemaConstCheck.c).
  DiagRecorder recorder;
} Sema;

/// Open the file scope and declare the built-in typedefs in it; start the `#pragma pack` state
/// with no value and an empty stack.
///
/// \param s The state to initialize (must not be NULL).
/// \param sm Receives the diagnostics (must not be NULL).
/// \param types The compilation's types (must not be NULL).
/// \param idents The compilation's identifiers (must not be NULL).
/// \param strings The strings of \p idents (must not be NULL).
/// \param alloc The compilation's arena (must not be NULL).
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

/// Report an error whose text may quote types as Clang quotes them. The format is printf's,
/// restricted to `%s`, `%d`, `%u`, `%llu`, `%zu` and `%%`, with `%T`, which takes a QualType and
/// prints it quoted (see QualType_printQuoted()). After a fatal error has silenced the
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
  return QualType_kind(QualType_valueType(t)) == TY_VOID;
}

/// Declare a named declaration in the current scope, with the rules of its kind of scope:
/// - an enumeration constant, in any scope: a name the scope declares already is `redefinition of
///   enumerator 'x'` (`redefinition of 'x'` after something else) with the note `previous
///   definition is here`, and the constant is dropped;
/// - in the scope of a function's parameters, a parameter: a name declared there already is
///   `redefinition of parameter 'a'` with the note `previous declaration is here`, and the
///   parameter becomes unnamed (Decl::ident NULL) and invalid;
/// - at file scope, an object, a function or a typedef name, with the rules of C11 6.2.2
///   (linkage), 6.2.7 (composite types) and 6.9 (definitions), and Clang's diagnostics, below.
///
/// Declarations in a block are not parsed yet: their branch is to come.
///
/// Before the call the declaration has its name, ranges, type (resolved), storage class as
/// written, attributes, parameters for a function, and DEF_FULL for a function with a body or an
/// object with an initializer. Sema sets DEF_TENTATIVE for an object without `extern` and
/// without an initializer, and the linkage: internal with `static`; for a redeclaration, that of
/// the earlier declaration; else external for an object or a function, none for the others.
///
/// When a declaration of the name is already visible at file scope (the head of its chain):
/// - of another kind: `redefinition of 'x' as different kind of symbol`;
/// - typedef names: the underlying types must be the same (alignment aside, see
///   QualType_isSame()), else `typedef redefinition with different types ('T1'
///   vs 'T2')`;
/// - objects: the types must be compatible (QualType_compatible()), else `redefinition` (for a
///   definition or a tentative definition) or `redeclaration of 'x' with a different type: 'T1'
///   vs 'T2'`; `static` after a declaration with external linkage is `static declaration of 'x'
///   follows non-static declaration`; neither `static` nor `extern` after a first declaration
///   with `static` is `non-static declaration of 'x' follows static declaration`;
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
/// visible: the earlier one stays in force; it is kept among the file scope's declarations.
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
///   of the parameters DECL_PARAM; at file scope DECL_VAR, DECL_FUNCTION or DECL_TYPEDEF.
/// \return false if \p d is dropped: an enumeration constant that redefines a name, which Clang
///   leaves out of its enumeration; it is then not recorded at all. true otherwise.
bool Sema_declare(Sema *s, Decl *d);

/// Set the depth of unevaluated operands (Sema::unevaluated): the parser adds one while it
/// parses the operand of `sizeof` or `_Alignof`, and sets 0 while it parses an array bound in a
/// type name, which is evaluated again, as in Clang.
///
/// \param s The state (must not be NULL).
/// \param depth The new depth.
/// \return the depth before.
unsigned Sema_setUnevaluated(Sema *s, unsigned depth);

/// Start deferring the diagnostics of undeclared identifiers (see Sema::deferTypos_): the parser
/// calls it before the indexes of `__builtin_offsetof`.
///
/// \param s The state (must not be NULL).
/// \return what to give Sema_endDeferTypos().
UndeclaredMark Sema_beginDeferTypos(Sema *s);

/// Stop deferring the diagnostics of undeclared identifiers begun by Sema_beginDeferTypos(), after
/// the operator. Those that still wait are reported if it is valid; in another such operator they
/// go on waiting. If nothing is left of it they are kept for the end of the translation unit (see
/// Sema::lateTypos_).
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
  return (UndeclaredMark){s->openUndeclared_, s->deferredTypos_.used};
}

/// \param s The state (must not be NULL).
/// \param open What Sema_openUndeclared() gave.
/// \return whether there was an undeclared identifier since that no place in between has taken.
bool Sema_hasUndeclared(const Sema *s, UndeclaredMark open);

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

/// Set whether the expression being parsed is potentially evaluated (Sema::evaluated): the parser
/// sets it while it parses an initializer.
///
/// \param s The state (must not be NULL).
/// \param evaluated Whether it is.
/// \return the value before.
bool Sema_setEvaluated(Sema *s, bool evaluated);

/// Open a scope inside the current one (see Scope_push()).
///
/// \param s The state (must not be NULL).
/// \param kind The kind of the scope, not SCOPE_FILE.
void Sema_pushScope(Sema *s, ScopeKind kind);

/// Close the current scope (see Scope_pop()), not the file scope.
///
/// \param s The state (must not be NULL).
void Sema_popScope(Sema *s);

// ---------------------------------------------------------------------------------------------
// Declaration specifiers (SemaType.c)

/// The type specifier keyword or name of a DeclSpec (Clang's DeclSpec::TST).
typedef enum TypeSpecType {
  /// None written.
  TST_UNSPECIFIED,
  /// void.
  TST_VOID,
  /// char.
  TST_CHAR,
  /// int.
  TST_INT,
  /// __int128.
  TST_INT128,
  /// _Float16.
  TST_FLOAT16,
  /// float.
  TST_FLOAT,
  /// double.
  TST_DOUBLE,
  /// _Bool.
  TST_BOOL,
  /// A typedef name: DeclSpec::typeName.
  TST_TYPENAME,
  /// `__typeof__(type-name)`: DeclSpec::typeName.
  TST_TYPEOF,
  /// `_Atomic(type-name)`: DeclSpec::typeName, the type in the parentheses.
  TST_ATOMIC,
  /// A structure: DeclSpec::typeName, DeclSpec::tagDecl.
  TST_STRUCT,
  /// A union: DeclSpec::typeName, DeclSpec::tagDecl.
  TST_UNION,
  /// An enumeration: DeclSpec::typeName, DeclSpec::tagDecl.
  TST_ENUM,
  /// A type specifier that was reported as an error (an unknown type name, an unsupported
  /// type); the declaration is invalid and its type is `int`.
  TST_ERROR,
} TypeSpecType;

/// The `short`, `long` or `long long` of a DeclSpec.
typedef enum TypeSpecWidth {
  /// None written.
  TSW_NONE,
  /// short.
  TSW_SHORT,
  /// long.
  TSW_LONG,
  /// long long.
  TSW_LONG_LONG,
} TypeSpecWidth;

/// The `signed` or `unsigned` of a DeclSpec.
typedef enum TypeSpecSign {
  /// None written.
  TSS_NONE,
  /// signed.
  TSS_SIGNED,
  /// unsigned.
  TSS_UNSIGNED,
} TypeSpecSign;

/// The `_Complex` or `_Imaginary` of a DeclSpec.
typedef enum TypeSpecComplex {
  /// None written.
  TSC_NONE,
  /// _Complex.
  TSC_COMPLEX,
  /// _Imaginary.
  TSC_IMAGINARY,
} TypeSpecComplex;

/// The declaration specifiers of one declaration (C11 6.7), as the parser hands them to sema
/// one by one. Sema reports a specifier that cannot be combined with the earlier ones as Clang
/// does, and drops it (the later one); Sema_finishDeclSpec() then checks the combination as a
/// whole. The fields may be read; they are set only through the functions below.
typedef struct DeclSpec {
  /// From the first specifier to the end of the last one; an empty range where the specifiers
  /// would start when there are none.
  SMRange range;
  /// Whether any specifier was written.
  bool any;
  /// The storage-class specifier: SC_NONE, SC_EXTERN, SC_STATIC, SC_AUTO, SC_REGISTER or
  /// SC_TYPEDEF.
  unsigned storageClass;
  /// Where \c storageClass was written.
  SMLoc storageLoc;
  /// Whether `_Thread_local` is written.
  bool threadLocal;
  /// Where `_Thread_local` was written.
  SMLoc threadLoc;
  /// The type specifier keyword or name.
  TypeSpecType type;
  /// Where \c type was written.
  SMLoc typeLoc;
  /// The type of TST_TYPENAME, TST_TYPEOF, TST_STRUCT, TST_UNION and TST_ENUM; the type that
  /// TST_ATOMIC makes atomic.
  QualType typeName;
  /// For TST_ATOMIC, where the type specifiers of the type name in its parentheses start, those of
  /// the innermost `_Atomic( )`.
  SMLoc valueLoc;
  /// The declaration of the tag of TST_STRUCT, TST_UNION and TST_ENUM.
  struct Decl *tagDecl;
  /// Whether the specifier of TST_STRUCT, TST_UNION or TST_ENUM has a body: it defines its tag.
  bool tagDefinition;
  /// The end of the closing brace of a specifier with a body.
  SMLoc tagEnd;
  /// short, long, long long.
  TypeSpecWidth width;
  /// Where the first word of \c width was written.
  SMLoc widthLoc;
  /// signed, unsigned.
  TypeSpecSign sign;
  /// Where \c sign was written.
  SMLoc signLoc;
  /// _Complex, _Imaginary.
  TypeSpecComplex complex;
  /// Where \c complex was written.
  SMLoc complexLoc;
  /// The type qualifiers but `_Atomic` (QUAL_*).
  unsigned quals;
  /// Whether `_Atomic` is written as a qualifier.
  bool isAtomic;
  /// Where the first such `_Atomic` was written.
  SMLoc atomicLoc;
  /// Where the first `const` was written.
  SMLoc constLoc;
  /// Where the first `volatile` was written.
  SMLoc volatileLoc;
  /// Where the first `restrict` was written.
  SMLoc restrictLoc;
  /// Whether `inline` is written.
  bool isInline;
  /// Where the first `inline` was written.
  SMLoc inlineLoc;
  /// Whether `_Noreturn` is written.
  bool isNoreturn;
  /// Where the first `_Noreturn` was written.
  SMLoc noreturnLoc;
  /// The GNU attributes and the `_Alignas` specifiers (ATTR_ALIGNAS) among the specifiers, in
  /// the order written. They belong to every declarator of the declaration.
  AttrList attrs;
  /// Whether the `_Alignas` specifiers of \c attrs are dropped, after an error that says the
  /// declaration cannot have them.
  bool alignAsDropped;
  /// Whether they are those of a type name that is an operand of its own (see
  /// Parser_beginOperandTypeName()) or of a fixed underlying type. Set by the parser.
  bool isOperand;
  /// Whether an error made the declaration invalid (an unknown type name, an unsupported type).
  bool invalid;
  /// Whether the type specifier is a `__typeof__` that was parsed whole of an expression with an
  /// error in it: \c invalid, but not an error of the parse, nor a type specifier with an error in
  /// Clang. TST_TYPEOF if the expression has a type all the same, else TST_ERROR. Set by the
  /// parser.
  bool typeHasError;
  /// Whether \c typeHasError and that expression has no value: its type depends on the error for
  /// Clang. Set by the parser.
  bool typeIsDependent;
} DeclSpec;

/// Start the specifiers of a declaration: none yet.
///
/// \param ds The specifiers to initialize (must not be NULL).
/// \param start Where they start.
void DeclSpec_init(DeclSpec *ds, SMLoc start);

/// \param tst A type specifier.
/// \return its name in Clang's diagnostics (DeclSpec::getSpecifierName()): `int`, `struct`, ...
const char *TypeSpecType_name(TypeSpecType tst);

/// \param ds The specifiers (must not be NULL).
/// \return whether a type specifier is written: a type keyword or name, `short`, `long`,
///   `signed`, `unsigned`, `_Complex`, `_Imaginary` or `_Atomic ( )` (Clang's
///   DeclSpec::hasTypeSpecifier()). After it an identifier is never a typedef name.
bool DeclSpec_hasTypeSpecifier(const DeclSpec *ds);

/// \param ds The specifiers (must not be NULL).
/// \return where the type specifiers start (Clang's DeclSpec::getTypeSpecStartLoc()): the first of
///   the type keyword or name, `short` or `long`, `signed` or `unsigned`, `_Complex`; NULL if none
///   is written.
SMLoc DeclSpec_typeSpecStart(const DeclSpec *ds);

/// \param ds The specifiers of a type name (must not be NULL).
/// \return where Clang locates the type (its TypeLoc::getBeginLoc()): the start of the type
///   specifiers, for `_Atomic( )` those of the type name in it; the start of \p ds if no type
///   specifier is written.
SMLoc DeclSpec_typeLoc(const DeclSpec *ds);

/// Add a keyword specifier: a storage class, `_Thread_local`, a type qualifier (`_Atomic` that is
/// not followed by `(` included), `inline`, `_Noreturn`, or a type specifier keyword (`void`,
/// `char`, `short`, `int`, `long`, `float`, `double`, `signed`, `unsigned`, `_Bool`, `_Complex`,
/// `_Imaginary`, `__int128`). One that cannot be combined with an earlier one is reported and
/// dropped, as Clang does: `cannot combine with previous 'X' declaration specifier` (an error),
/// `duplicate 'X' declaration specifier` (a warning for a qualifier, `inline` and `_Noreturn`,
/// which C11 allows twice; an extension warning on by default for the others).
///
/// \param s The state (must not be NULL).
/// \param ds The specifiers (must not be NULL).
/// \param kw The canonical keyword (see Keyword_canonical()).
/// \param range Where it is written.
void Sema_declSpecKeyword(Sema *s, DeclSpec *ds, Keyword kw, SMRange range);

/// Add a type specifier that is not a keyword: a typedef name (TST_TYPENAME), `__typeof__` of a
/// type name (TST_TYPEOF), `_Atomic ( type-name )` (TST_ATOMIC), or one already reported as an
/// error (TST_ERROR: the declaration becomes invalid). After another type specifier it is reported
/// as Sema_declSpecKeyword() does and dropped.
///
/// \param s The state (must not be NULL).
/// \param ds The specifiers (must not be NULL).
/// \param tst TST_TYPENAME, TST_TYPEOF, TST_ATOMIC or TST_ERROR.
/// \param type The type it names, for TST_ATOMIC the one in the parentheses, checked by
///   Sema_declSpecToType(); ignored for TST_ERROR.
/// \param range Where it is written.
void Sema_declSpecType(Sema *s, DeclSpec *ds, TypeSpecType tst, QualType type, SMRange range);

/// Add an `_Alignas` specifier, as an attribute of kind ATTR_ALIGNAS at the end of the
/// specifiers' attributes. Its value is taken for each declaration that has it (see
/// Sema_processDeclAttrs()), as Clang does: a declaration without a declarator, or one that
/// cannot have `_Alignas`, never evaluates it.
///
/// \param s The state, whose arena records the specifier (must not be NULL).
/// \param ds The specifiers (must not be NULL).
/// \param expr The operand, an expression; NULL for a type name.
/// \param isType Whether the operand is a type name.
/// \param typeAlign For a type name, its alignment; 0 if it is incomplete.
/// \param range Where the specifier is written.
void Sema_declSpecAlignAs(
    Sema *s,
    DeclSpec *ds,
    Expr *expr,
    bool isType,
    unsigned typeAlign,
    SMRange range);

/// Add the GNU attributes of an `__attribute__` list among the specifiers: each is recorded as
/// written before or after the type specifier (see Attr::beforeTypeSpec), and the specifiers'
/// range covers them; they do not count as specifiers written (DeclSpec::any).
///
/// \param ds The specifiers (must not be NULL).
/// \param attrs The attributes, moved to \p ds (must not be NULL).
/// \param range From the first `__attribute__` to the end of the last list.
void DeclSpec_addAttributes(DeclSpec *ds, AttrList *attrs, SMRange range);

/// Check the combination of the type specifiers as Clang's DeclSpec::Finish() does, in its
/// order, and repair it as Clang does: `signed` or `unsigned` with a type other than `char`,
/// `int` and `__int128` (`'float' cannot be signed or unsigned`: the sign is dropped); `short`,
/// `long` or `long long` with a type it cannot modify (`'long float' is invalid`: the type
/// becomes `int`); `_Complex` alone (`plain '_Complex' requires a type specifier; assuming
/// '_Complex double'`), with an integer type (the GNU extension `complex integer types are a
/// GNU extension`), or with another type (`'_Complex _Bool' is invalid`: dropped);
/// `_Thread_local` with a storage class other than `static` and `extern` (`cannot combine with
/// previous 'X' declaration specifier` at the later of the two: `_Thread_local` is dropped).
///
/// \param s The state (must not be NULL).
/// \param ds The specifiers, all added (must not be NULL).
void Sema_finishDeclSpec(Sema *s, DeclSpec *ds);

/// Check the specifiers of a type name (C11 6.7.7), which are a specifier-qualifier-list, as
/// Clang's ParseSpecifierQualifierList() does: a storage class (`_Thread_local` included) is
/// `type name does not allow storage class to be specified`, `inline` and `_Noreturn` are `type
/// name does not allow function specifier to be specified`; each is then dropped.
///
/// \param s The state (must not be NULL).
/// \param ds The specifiers, finished (must not be NULL).
void Sema_checkTypeNameSpecifiers(Sema *s, DeclSpec *ds);

/// The type the specifiers give one declarator (Clang's ConvertDeclSpecToType()): with no type
/// specifier, `int` with Clang's error `type specifier missing, defaults to 'int'; ISO C99 and
/// later do not support implicit int` at \p declLoc; with `_Imaginary`, the real type with the
/// error `imaginary types are not supported`. `_Atomic ( type-name )` is checked as
/// Sema_atomicType() describes, at the keyword. The qualifiers are added as Clang's
/// BuildQualifiedType() adds them: on a function type, `const` and `volatile` are the warning
/// `'const' qualifier on function type 'F' has unspecified behavior` at each and dropped;
/// `_Atomic`, reported at it, and `restrict` as Sema_qualifiedType() describes, a wrong `restrict`
/// reported at it, or at \p declLoc when the qualifier `_Atomic` made the type atomic. A type
/// specifier with an error (DeclSpec::typeHasError) marks the type (see TypeTable_withError()).
///
/// \param s The state (must not be NULL).
/// \param ds The specifiers, finished (see Sema_finishDeclSpec()) (must not be NULL).
/// \param declLoc The declarator's name, or where its name would be.
/// \param invalid Set to true if there is no such atomic type (`_Atomic(int[3])`), or if the
///   specifiers name a type with an error in it (see DeclSpec::typeHasError and
///   Sema_writtenTypeHasError()), which makes the declarator invalid (see Declarator::invalid);
///   left alone otherwise (must not be NULL).
/// \return the type; without such an atomic type, `int` for the specifier `_Atomic( )`, and the
///   type without the qualifiers for the qualifier, as in Clang.
QualType Sema_declSpecToType(Sema *s, const DeclSpec *ds, SMLoc declLoc, bool *invalid);

/// \param s The state (must not be NULL).
/// \param id An identifier (must not be NULL).
/// \return the visible declaration of \p id if it is a typedef name, else NULL.
Decl *Sema_lookupTypedef(Sema *s, const Ident *id);

/// \param id An identifier (must not be NULL).
/// \return whether \p id names nothing here: no declaration of an ordinary identifier (C11
///   6.2.3) is visible, and it is not the name of a builtin function.
bool Sema_isUndeclared(const Ident *id);

// ---------------------------------------------------------------------------------------------
// Declarators (SemaType.c)

/// The kind of a derivation of a declarator.
typedef enum DeclChunkKind {
  /// `* qualifiers` or `^ qualifiers` (a block pointer): DeclChunk::u.pointer.
  CHUNK_POINTER,
  /// `[...]`: DeclChunk::u.array.
  CHUNK_ARRAY,
  /// `(...)`: DeclChunk::u.function.
  CHUNK_FUNCTION,
} DeclChunkKind;

/// One derivation of a declarator (C11 6.7.6): a pointer, an array or a function.
typedef struct DeclChunk {
  /// The kind; selects the member of \c u.
  DeclChunkKind kind;
  /// The `*`, `^`, `[` or `(`.
  SMLoc loc;
  /// The end of the derivation: past the `*` or `^` and its qualifiers, the `]` or the `)`.
  SMLoc end;
  /// What the kind needs.
  union {
    /// CHUNK_POINTER.
    struct {
      /// The qualifiers after the `*` or `^` but `_Atomic` (QUAL_*).
      unsigned quals;
      /// Whether `_Atomic` is among them.
      bool atomic;
      /// Whether it is `^`, a block pointer.
      bool block;
    } pointer;
    /// CHUNK_ARRAY.
    struct {
      /// The qualifiers in the brackets but `_Atomic` (QUAL_*).
      unsigned quals;
      /// Whether `_Atomic` is among them.
      bool atomic;
      /// Whether `static` is in the brackets.
      bool isStatic;
      /// Whether the bound is `*`.
      bool isStar;
      /// The bound, or NULL for none (or `*`, or one that failed to parse).
      Expr *size;
    } array;
    /// CHUNK_FUNCTION.
    struct {
      /// The parameters (DECL_PARAM), in the compilation's arena; NULL if there are none.
      Decl **params;
      /// The number of \c params.
      size_t paramCount;
      /// Whether the parameters end in `...`.
      bool variadic;
      /// The `...`, if \c variadic.
      SMLoc ellipsisLoc;
      /// Whether there is a parameter type list: false for `()` and for an identifier list.
      bool prototyped;
      /// Whether there is an identifier list (`f(a, b)`, a K&R declarator).
      bool identList;
      /// The first identifier of an identifier list.
      SMLoc identLoc;
    } function;
  } u;
} DeclChunk;

/// Where a declarator is parsed: what it may and must have.
typedef enum DeclaratorContext {
  /// A declaration at file scope: it must have a name.
  DECLARATOR_FILE,
  /// A parameter: it may have a name.
  DECLARATOR_PARAM,
  /// A type name (C11 6.7.7): it has no name.
  DECLARATOR_TYPE_NAME,
  /// A member of a structure or union: it must have a name, but for a bit-field.
  DECLARATOR_MEMBER,
} DeclaratorContext;

/// A declarator, parsed: its name and its derivations.
typedef struct Declarator {
  /// Where it is parsed.
  DeclaratorContext context;
  /// The name; NULL for an abstract declarator.
  Ident *ident;
  /// The range of the name; for an abstract declarator, an empty range where it would be.
  SMRange nameRange;
  /// From the start of the declarator to its end.
  SMRange range;
  /// The derivations, in Clang's order: the first is the one written closest to the name, which
  /// applies last. So `int *(*a)[3]` has the chunks `*` (of `(*a)`), `[3]`, `*`, and the type is
  /// built from the base type through the last chunk to the first.
  const DeclChunk *chunks;
  /// The number of \c chunks.
  size_t chunkCount;
  /// Whether an error made the declarator invalid (Clang's Declarator::isInvalidType()): the
  /// declaration it makes is invalid, and so is every later declarator of its declaration, which
  /// Clang does not declare.
  bool invalid;
  /// Whether an error made only the declaration of the declarator invalid, not the declarators
  /// after it: an invalid parameter of the function it declares, a variably modified type at file
  /// scope, an object of type `void` (Clang marks the declaration, not the declarator).
  bool declInvalid;
  /// Whether it is the declarator of a function definition: its first derivation may then have
  /// an identifier list.
  bool isDefinition;
  /// Whether an initializer follows. Set by the parser.
  bool hasInitializer;
  /// The GNU attributes written after the declarator, and, for a declarator after a comma,
  /// before it: they belong to this declarator only. They are in the order written; Clang
  /// handles each `__attribute__` list (see Attr::batch) in turn, the last one first.
  AttrList attrs;
  /// The number of lists of \c attrs.
  unsigned attrBatches;
  /// Whether the first list of \c attrs is written before the declarator (after a comma).
  bool leadingAttrs;
  /// The GNU attributes written among the derivations: after a `*`, after the `(` of a
  /// declarator in parentheses. Clang applies them to the declaration, as those of \c attrs.
  AttrList chunkAttrs;
  /// The asm label (`__asm__("name")`), in the compilation's arena; {NULL, 0} for none.
  StringRef asmLabel;
  /// The string literal of \c asmLabel.
  SMLoc asmLoc;
  /// Whether the declaration has the `overloadable` attribute, among its specifiers or after
  /// its declarator: a function derivation may then have `...` alone (set by sema).
  bool overloadable;
} Declarator;

/// Check that Blocks are enabled on the target (see Target::blocks): if not, report Clang's
/// error `blocks support disabled - compile with -fblocks or pick a deployment target that
/// supports them` at \p caret.
///
/// \param s The state (must not be NULL).
/// \param caret The `^` of a block pointer declarator or of a block literal.
/// \return whether Blocks are enabled.
bool Sema_checkBlocks(Sema *s, SMLoc caret);

/// \param c A function derivation (must not be NULL).
/// \return the number of its parameters: 0 for `(void)`, a single unnamed parameter of type
///   `void` (a typedef of `void` included, C11 6.7.6.3p10; an atomic `void`, which is reported,
///   too), else DeclChunk::u.function.paramCount.
size_t DeclChunk_paramCount(const DeclChunk *c);

/// The type of a declarator: \p base through its chunks, from the last to the first, checked as
/// Clang's GetFullTypeForDeclarator() checks them, with its texts and recovery:
/// - a pointer: `_Atomic` makes it atomic, and its `restrict` is checked, as
///   Sema_qualifiedType() describes, at the `*`;
/// - a block pointer (`^`): on a target without Blocks, Clang's error `blocks support disabled -
///   compile with -fblocks or pick a deployment target that supports them` at the `^` (see
///   Sema_checkBlocks()); a pointee that is not a function type, `block pointer to non-function
///   type is invalid` at the name (or where it would be), the declarator invalid and the type
///   `int`; else its `restrict` as for a pointer (`restrict requires a pointer or reference
///   ('int (^)(void)' is invalid)`), at the `^`;
/// - an array: `[*]` outside a prototype (`star modifier used outside of function prototype`,
///   the bound unknown), `static` or qualifiers in the brackets outside a prototype (`'static'
///   used in array declarator outside of function prototype`, `type qualifier ...`) or under a
///   pointer or array derivation (`... used in non-outermost array type derivation`), all at the
///   `[` and making the declarator invalid; then an element of function type (`'x' declared as
///   array of functions of type 'T'`) or of incomplete type (`array has incomplete element type
///   'T'`), at the `[`; the bound is checked as CONST_ARRAY_SIZE_FILE (see Sema_checkConstant()):
///   an integer constant expression gives a constant array, Clang's error `'x' declared as an
///   array with a negative size` (`array size is negative` without a name) at the bound for a
///   negative one, its extension `zero size arrays are an extension` for 0, `array is too large
///   (N elements)` at the bound when the array would be (see QualType_isTooLarge()); any other
///   bound gives a variable length array; one of another type, or that this host cannot compute,
///   makes the type `int`;
/// - a function: returning a function or an array (`function cannot return function type 'T'`,
///   `... array type 'T'`) at the `(`, not reported if the declarator is invalid already, the
///   return type becoming `int` in any case; a definition returning a
///   qualified or atomic `void` (the extension warning `function cannot return qualified void type
///   'const void'`); `...` without a parameter (`ISO C requires a named parameter before '...'`)
///   unless the declaration is `overloadable` (see Declarator::overloadable); an identifier list
///   outside the first derivation of a definition's declarator (C11 6.7.6.3p3), `a parameter list
///   without types is only allowed in a function definition` at its first identifier, the function
///   then without a prototype; the parameters of type `void` (C11 6.7.6.3p10: `'void' must be the
///   first and only parameter if specified`, `argument may not have 'void' type`, each such
///   parameter becoming an `int`; `'void' as parameter must not have type qualifiers`). An invalid
///   parameter does not make the declarator invalid.
///
/// A derivation that drops the type makes it `int` at that point, the declarator invalid. At the
/// end, each function derivation without parameters nor a prototype is Clang's extension `a
/// function declaration without a prototype is deprecated in all versions of C`
/// (-Wstrict-prototypes), at its `(`; `a block declaration without a prototype is deprecated `
/// if a block pointer derivation is written between it and the function derivation before it
/// (or the name).
///
/// \param s The state (must not be NULL).
/// \param base The type of the specifiers (see Sema_declSpecToType()).
/// \param d The declarator (must not be NULL); made invalid by an error.
/// \return the type.
QualType Sema_typeForDeclarator(Sema *s, QualType base, Declarator *d);

/// Make the declaration of a named declarator at file scope and declare it (see
/// Sema_declare()): a typedef name with `typedef`, a function if its type is a function type,
/// else an object. Each kind checks its specifiers as Clang does, in Clang's order, dropping
/// those C11 does not allow:
/// - a typedef name: `_Noreturn` and `inline` (`'X' can only appear on functions`), `_Alignas`
///   (`'_Alignas' attribute only applies to variables and fields`, at each);
/// - a function: `auto` or `register` (`illegal storage class on function`, invalid),
///   `_Thread_local` (`'_Thread_local' is only allowed on variable declarations`), `_Alignas`;
///   for `main`, as Clang's CheckMain(): `static` (a warning), `inline` (an error), `_Noreturn` (an
///   extension warning with the note `remove '_Noreturn'`), a return type other than `int`
///   (`'main' must return 'int'`), its parameters (`...`, more than 3, 4 on the macOS targets,
///   each of the wrong type, one alone), each error making it invalid;
/// - an object: `_Noreturn`, `auto` or `register` (`illegal storage class on file-scoped
///   variable` at the name, invalid), `inline`, `_Alignas` with `register`.
///
/// A variably modified type, which C11 forbids at file scope, is folded (see
/// Sema_foldVariablyModified()) with Clang's warning `variable length array folded to constant
/// array as an extension` at the name; when it cannot be folded, the declaration is invalid
/// and keeps its type, with Clang's error at the name: `variable length array declaration not
/// allowed at file scope` (Sema_isVariableLengthArray()) or `variably modified type declaration
/// not allowed at file scope`; for a typedef name, before both `array size is negative`, and
/// between them `array is too large (N elements)`. A function whose return type is variably
/// modified is `function declaration cannot have variably modified type`, invalid. The variable
/// length array of an object with an initializer is folded before its attributes, and also if the
/// declaration is invalid; it is then reported as that of a typedef name is. An object of type
/// `void` without `extern` is `variable has incomplete type 'void'`, invalid.
///
/// The specifiers left are recorded; a function gets the parameters of its first chunk if that
/// is a function derivation. A typedef whose specifiers define an anonymous structure, union or
/// enumeration of exactly its type names it, if it is the first (see TagType_setTypedefName()). A
/// definition with `typedef` is Clang's `function definition declared 'typedef'` at \p bodyLoc, and
/// declares a function. After a function definition is declared, a valid one whose result type is
/// incomplete (but `void`) is `incomplete result type 'T' in function definition` at its name, with
/// the note of Sema_noteIncompleteType(), and becomes invalid; then its parameters are checked as
/// Clang's CheckParmsForFunctionDef() does: one of incomplete type is `variable has incomplete type
/// 'T'` with the note, and becomes invalid; an unnamed one is the C23 extension `omitting the
/// parameter name in a function definition is a C23 extension`; a `[*]` bound in one's type the
/// error `variable length array must be bound in function definition`. An object named `main` with
/// external linkage is, once declared, Clang's warning `variable named 'main' with external linkage
/// has undefined behavior` where its declaration starts.
///
/// The attributes of the declaration are taken after the checks of its specifiers (see
/// Sema_processDeclAttrs()), `mode` changing its type; an object with `_Alignas` is checked
/// (Sema_checkAlignasUnderalignment()) before its type is folded; the asm label is recorded on
/// an object or a function. Once declared, an `overloadable` function whose type has no
/// prototype is `'overloadable' function 'f' must have a prototype`, and loses the attribute.
///
/// \param s The state, with only the file scope open (must not be NULL).
/// \param ds The specifiers, finished (must not be NULL).
/// \param d The declarator, named (must not be NULL).
/// \param def DEF_FULL for a function definition, DEF_NONE otherwise.
/// \param bodyLoc The `{` of a function definition; NULL otherwise.
/// \return the declaration.
Decl *Sema_actOnDeclarator(Sema *s, const DeclSpec *ds, Declarator *d, DefKind def, SMLoc bodyLoc);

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

/// A declaration without a declarator (`int;`, `struct S;`), as Clang's
/// ParsedFreeStandingDeclSpec() checks it outside a record (nothing after an invalid tag):
/// `inline`, `restrict`, `_Noreturn` are errors; `typedef requires a name`; `declaration does not
/// declare anything` without a tag (but after an error) or for an anonymous record; for a tag,
/// `'static' ignored on this declaration` and `attribute 'x' is ignored, place it after...`.
///
/// \param s The state (must not be NULL).
/// \param ds The specifiers, finished (must not be NULL).
void Sema_actOnNoDeclarators(Sema *s, const DeclSpec *ds);

/// An initializer after the declarator of \p decl, parsed after the declaration was made (its
/// name is in scope in it), as Clang's AddInitializerToDecl() takes it: an invalid declaration
/// ignores it; a typedef name or a function is `illegal initializer (only variables can be
/// initialized)` at its name, invalid; an object of incomplete type (but an array of unknown
/// bound of a complete element type) is `variable has incomplete type 'T'`, invalid; an object
/// with an earlier definition is `redefinition of 'x'` with the note `previous definition is
/// here`, invalid. Then the initializer, as Clang's InitializationSequence checks it (see
/// SemaInit.c): an expression is converted to the object's type (an array takes a string
/// literal, or a compound literal of its type, which complete an array of unknown bound); a
/// brace-enclosed list is checked as Clang's InitListChecker checks it (SemaInitList.c), the
/// array of unknown bound completed. Then Clang's checks of the complete initializer; its warning
/// `'extern' variable has an initializer` for an object declared `extern`, but not after an error
/// in the initializer; and its constant initializer (C11 6.7.9p4). The object becomes a definition,
/// its typed initializer kept (Decl::u.var.init): of an expression that is not converted, or a list
/// with an error, a recovery expression over it, or over the elements of the list (see
/// Sema_recoveryExpr()). Decl::initHasError says that there is an error in it. A list that an error
/// leaves unchecked gives an array of unknown bound one that is not known (ARRAY_BOUND_ERROR); an
/// object whose type has such a bound takes any initializer as it is written.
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

/// The end of the declarator of \p decl without an initializer, as Clang's
/// ActOnUninitializedDecl() takes it: the first declaration of an object, a tentative definition
/// with `static` (internal linkage), valid, of an incomplete type that is not an array (C11
/// 6.9.2p3) is Clang's extension warning on by default `tentative definition of variable with
/// internal linkage has incomplete non-array type 'T'`, with the note of
/// Sema_noteIncompleteType(); it stays valid, as GCC accepts it.
///
/// \param s The state (must not be NULL).
/// \param decl The declaration just made by Sema_actOnDeclarator() (must not be NULL).
void Sema_actOnUninitializedDecl(Sema *s, Decl *decl);

/// A `_Static_assert` at file scope (C11 6.7.10): its condition, converted to `_Bool`, is
/// checked as CONST_STATIC_ASSERT (see Sema_checkConstant()). When it is 0, Clang's error:
/// `static assertion failed: msg` at the condition when it, or the part of it that failed (the
/// first operand of a chain of `&&` that is not an integer constant and evaluates to false), is
/// an integer constant; otherwise `static assertion failed due to requirement 'expr': msg` at
/// that part, printed as Clang prints it, followed for a binary operator other than `||` by the
/// note `expression evaluates to '4 == 8'` at the operator when an operand is worth it. Without a
/// message, the text ends before the `:`. The declaration is recorded among the file scope's.
///
/// \param s The state (must not be NULL).
/// \param kwLoc The `_Static_assert`.
/// \param cond The condition (must not be NULL).
/// \param message The message, decoded; NULL for none.
void Sema_actOnStaticAssert(Sema *s, SMLoc kwLoc, Expr *cond, const StringBuffer *message);

/// At the end of the translation unit, as Clang's ActOnEndOfTranslationUnit(): the `#pragma
/// pack` pushes left on the stack (PragmaPack_reportUnterminated()), then the tentative
/// definitions of objects (C11 6.9.2p2): for each object with one and no definition,
/// its last one: an array of unknown bound is `tentative array definition assumed to have one
/// element` and gets one; an incomplete type is `tentative definition has type 'T' that is never
/// completed`, with the note of Sema_noteIncompleteType(), and the object is invalid.
///
/// \param s The state, with only the file scope open (must not be NULL).
void Sema_actOnEndOfTranslationUnit(Sema *s);

#endif // SEMA_H
