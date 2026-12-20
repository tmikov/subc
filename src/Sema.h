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

#include "Attr.h"
#include "Decl.h"
#include "Expr.h"
#include "GrowableBuffer.h"
#include "IdentTable.h"
#include "PragmaPack.h"
#include "Scope.h"
#include "SourceMgr.h"
#include "StringTable.h"
#include "TokenStream.h"
#include "Type.h"

#include <stdbool.h>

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
  /// The nodes being evaluated by the evaluation of a constant expression, the deepest last
  /// (SemaConst.c); empty between evaluations.
  GrowableBuffer evalFrames_;
  /// The results of the evaluated nodes whose parent is not done yet (SemaConst.c).
  GrowableBuffer evalResults_;
  /// The overflow warnings of the constant expression being evaluated, given once it is known
  /// to be an integer constant expression (SemaConst.c).
  GrowableBuffer evalOverflows_;
  /// The structures, unions and enumerations being defined (see SemaTag.h); xmalloc'ed.
  struct SemaTags *tags_;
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

/// Declare an object, a function, a typedef name or an enumeration constant at file scope, with
/// the rules of C11 6.2.2 (linkage), 6.2.7 (composite types) and 6.9 (definitions), and Clang's
/// diagnostics.
///
/// Before the call the declaration has its name, ranges, type (resolved), storage class as
/// written, attributes, parameters for a function, and DEF_FULL for a function with a body or an
/// object with an initializer. Sema sets DEF_TENTATIVE for an object without `extern` and
/// without an initializer, and the linkage: internal with `static`; for a redeclaration, that of
/// the earlier declaration; else external for an object or a function, none for the others.
///
/// When a declaration of the name is already visible at file scope (the head of its chain):
/// - of another kind: `redefinition of 'x' as different kind of symbol`; an enumeration
///   constant: `redefinition of enumerator 'x'`, or `redefinition of 'x'` after something else;
/// - typedef names: the underlying types must be the same (alignment aside, see
///   QualType_isSameIgnoringAlignment()), else `typedef redefinition with different types ('T1'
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
/// kept on the declaration (Decl::attrs) that the definition of the entity does not have are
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
/// \param s The state, with only the file scope open (must not be NULL).
/// \param d A named DECL_VAR, DECL_FUNCTION, DECL_TYPEDEF or DECL_ENUM_CONST declaration, not yet
///   declared (must not be NULL).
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
  /// The type of TST_TYPENAME, TST_TYPEOF, TST_STRUCT, TST_UNION and TST_ENUM.
  QualType typeName;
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
  /// The type qualifiers (QUAL_*).
  unsigned quals;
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
  /// Whether an error made the declaration invalid (an unknown type name, an unsupported type).
  bool invalid;
} DeclSpec;

/// Start the specifiers of a declaration: none yet.
///
/// \param ds The specifiers to initialize (must not be NULL).
/// \param start Where they start.
void DeclSpec_init(DeclSpec *ds, SMLoc start);

/// \param ds The specifiers (must not be NULL).
/// \return whether a type specifier is written: a type keyword or name, `short`, `long`,
///   `signed`, `unsigned`, `_Complex` or `_Imaginary` (Clang's DeclSpec::hasTypeSpecifier()).
///   After it an identifier is never a typedef name.
bool DeclSpec_hasTypeSpecifier(const DeclSpec *ds);

/// Add a keyword specifier: a storage class, `_Thread_local`, a type qualifier, `inline`,
/// `_Noreturn`, or a type specifier keyword (`void`, `char`, `short`, `int`, `long`, `float`,
/// `double`, `signed`, `unsigned`, `_Bool`, `_Complex`, `_Imaginary`, `__int128`). One that cannot
/// be combined with an earlier one is reported and dropped, as Clang does: `cannot combine with
/// previous 'X' declaration specifier` (an error), `duplicate 'X' declaration specifier` (a
/// warning for a qualifier, `inline` and `_Noreturn`, which C11 allows twice; an extension
/// warning on by default for the others).
///
/// \param s The state (must not be NULL).
/// \param ds The specifiers (must not be NULL).
/// \param kw The canonical keyword (see Keyword_canonical()).
/// \param range Where it is written.
void Sema_declSpecKeyword(Sema *s, DeclSpec *ds, Keyword kw, SMRange range);

/// Add a type specifier that is not a keyword: a typedef name (TST_TYPENAME), `__typeof__` of a
/// type name (TST_TYPEOF), or one already reported as an error (TST_ERROR: the declaration
/// becomes invalid). After another type specifier it is reported as Sema_declSpecKeyword()
/// does and dropped.
///
/// \param s The state (must not be NULL).
/// \param ds The specifiers (must not be NULL).
/// \param tst TST_TYPENAME, TST_TYPEOF or TST_ERROR.
/// \param type The type it names; ignored for TST_ERROR.
/// \param range Where it is written.
void Sema_declSpecType(Sema *s, DeclSpec *ds, TypeSpecType tst, QualType type, SMRange range);

/// Add an `_Alignas` specifier, as an attribute of kind ATTR_ALIGNAS at the end of the
/// specifiers' attributes. Its value is taken for each declaration that has it (see
/// Sema_processDeclAttrs()), as Clang does: a declaration without a declarator, or one that
/// cannot have `_Alignas`, never evaluates it.
///
/// \param s The state, whose arena records the specifier (must not be NULL).
/// \param ds The specifiers (must not be NULL).
/// \param expr The operand, an expression; NULL for a type name, or after an error.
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

/// Make the specifiers invalid after an error the parser reported about one of them.
///
/// \param ds The specifiers (must not be NULL).
/// \param range Where that specifier is written: the specifiers' range covers it.
void DeclSpec_setInvalid(DeclSpec *ds, SMRange range);

/// The type the specifiers give one declarator (Clang's ConvertDeclSpecToType()): with no type
/// specifier, `int` with Clang's error `type specifier missing, defaults to 'int'; ISO C99 and
/// later do not support implicit int` at \p declLoc; with `_Imaginary`, the real type with the
/// error `imaginary types are not supported`. The qualifiers are added as Clang's
/// BuildQualifiedType() adds them: on a function type, `const` and `volatile` are the warning
/// `'const' qualifier on function type 'F' has unspecified behavior` at each and dropped;
/// `restrict` on what is not a pointer is `restrict requires a pointer or reference ('int' is
/// invalid)` at it, and on a pointer to a function `pointer to function type 'T' may not be
/// 'restrict' qualified`, and dropped.
///
/// \param s The state (must not be NULL).
/// \param ds The specifiers, finished (see Sema_finishDeclSpec()) (must not be NULL).
/// \param declLoc Where the declarator starts: its name, or where its name would be.
/// \return the type.
QualType Sema_declSpecToType(Sema *s, const DeclSpec *ds, SMLoc declLoc);

/// \param s The state (must not be NULL).
/// \param id An identifier (must not be NULL).
/// \return the visible declaration of \p id if it is a typedef name, else NULL.
Decl *Sema_lookupTypedef(Sema *s, const Ident *id);

// ---------------------------------------------------------------------------------------------
// Declarators (SemaType.c, Sema.c)

/// The kind of a derivation of a declarator.
typedef enum DeclChunkKind {
  /// `* qualifiers`: DeclChunk::u.pointer.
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
  /// The `*`, `[` or `(`.
  SMLoc loc;
  /// The end of the derivation: past the `*` and its qualifiers, the `]` or the `)`.
  SMLoc end;
  /// What the kind needs.
  union {
    /// CHUNK_POINTER.
    struct {
      /// The qualifiers after the `*` (QUAL_*).
      unsigned quals;
    } pointer;
    /// CHUNK_ARRAY.
    struct {
      /// The qualifiers in the brackets (QUAL_*).
      unsigned quals;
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
  /// after it: a parameter that is invalid, a variably modified type at file scope, an object of
  /// type `void` (Clang marks the declaration, not the declarator).
  bool declInvalid;
  /// Whether it is the declarator of a function definition: its first derivation may then have
  /// an identifier list.
  bool isDefinition;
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

/// \param c A function derivation (must not be NULL).
/// \return the number of its parameters: 0 for `(void)`, a single unnamed parameter of type
///   `void` (a typedef of `void` included, C11 6.7.6.3p10), else DeclChunk::u.function.paramCount.
size_t DeclChunk_paramCount(const DeclChunk *c);

/// The type of a declarator: \p base through its chunks, from the last to the first, checked as
/// Clang's GetFullTypeForDeclarator() checks them, with its texts and recovery:
/// - a pointer: its `restrict` as Sema_declSpecToType() checks it, at the `*`;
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
///   `... array type 'T'`) at the `(`, the return type becoming `int`; a definition returning a
///   qualified `void` (the extension warning `function cannot return qualified void type 'const
///   void'`); `...` without a parameter (`ISO C requires a named parameter before '...'`) unless
///   the declaration is `overloadable` (see Declarator::overloadable); an identifier list outside
///   the first derivation of a definition's declarator (C11 6.7.6.3p3), `a parameter list without
///   types is only allowed in a function definition` at its first identifier, the function then
///   without a prototype; the parameters of type `void` (C11 6.7.6.3p10: `'void' must be the first
///   and only parameter if specified`, `argument may not have 'void' type`, each such parameter
///   becoming an `int`; `'void' as parameter must not have type qualifiers`). A function derivation
///   with an invalid parameter makes the declaration invalid (Declarator::declInvalid), not the
///   declarator.
///
/// A derivation that drops the type makes it `int` at that point, the declarator invalid. At the
/// end, each function derivation without parameters nor a prototype is Clang's extension `a
/// function declaration without a prototype is deprecated in all versions of C`
/// (-Wstrict-prototypes), at its `(`.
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
///   for `main`, `static` (a warning), `inline` (an error) and `_Noreturn` (an extension warning
///   with the note `remove '_Noreturn'`);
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
/// modified is `function declaration cannot have variably modified type`, invalid. An object of
/// type `void` without `extern` is `variable has incomplete type 'void'`, invalid.
///
/// The specifiers left are recorded; a function gets the parameters of its first chunk if that
/// is a function derivation. A definition with `typedef` is Clang's `function definition
/// declared 'typedef'` at \p bodyLoc, and declares a function. After a function definition is
/// declared, its parameters are checked as Clang's CheckParmsForFunctionDef() does: an unnamed
/// one is the C23 extension `omitting the parameter name in a function definition is a C23
/// extension`, a `[*]` bound in one's type the error `variable length array must be bound in
/// function definition`.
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

/// An initializer after the declarator of \p decl, whose expression is not supported yet (the
/// parser reports and skips it), as Clang's AddInitializerToDecl() takes it: an invalid
/// declaration ignores it; a typedef name or a function is `illegal initializer (only variables
/// can be initialized)` at its name, invalid; an object of incomplete type (but an array of
/// unknown bound of a complete element type) is `variable has incomplete type 'T'`, invalid; an
/// object with an earlier definition is `redefinition of 'x'` with the note `previous definition
/// is here`, invalid. Otherwise the object becomes a definition, with Clang's warning `'extern'
/// variable has an initializer` if it is declared `extern`.
///
/// \param s The state (must not be NULL).
/// \param decl The declaration just made by Sema_actOnDeclarator() (must not be NULL).
void Sema_actOnInitializer(Sema *s, Decl *decl);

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

// ---------------------------------------------------------------------------------------------
// Expressions (SemaExpr.c)
//
// Each function takes operands that are NULL when parsing them failed, after the diagnostic:
// it then returns NULL itself without another diagnostic. It also returns NULL after reporting
// an operand of the wrong type.

/// An integer, floating or character constant. An integer constant has the first type of C11
/// 6.4.4.1p5's list for its suffix and radix that can represent it, else (a decimal constant
/// without `u` too large for `long long`) `unsigned long long` as in Clang; a floating constant
/// the type of its suffix; a character constant `int`, or for a prefix `wchar_t`, `char16_t` or
/// `char32_t` (the target's). A constant whose token has an error has the value 0.
///
/// \param s The state (must not be NULL).
/// \param tok A CTOK_INT_CONST, CTOK_FLOAT_CONST or TOK_CHAR_CONST token (must not be NULL).
/// \return the literal.
Expr *Sema_actOnLiteral(Sema *s, const CToken *tok);

/// An identifier in an expression: a reference to an enumeration constant. An undeclared one is
/// Clang's `use of undeclared identifier 'x'`, unless it is called (\p called) or named
/// `__builtin_...` (a builtin subc does not know). One that names anything else, and those two,
/// are an expression subc does not support yet: \p unsupported is set and nothing is reported
/// (the parser reports the form and skips it, see Sema_reportUnsupportedExpr()).
///
/// \param s The state (must not be NULL).
/// \param id The identifier (must not be NULL).
/// \param range Where it is written.
/// \param called Whether a `(` follows it.
/// \param unsupported Receives whether the expression is a form not supported yet (must not be
///   NULL).
/// \return the reference, or NULL after the error or for a form not supported yet.
Expr *Sema_actOnIdentifier(Sema *s, Ident *id, SMRange range, bool called, bool *unsupported);

/// A parenthesized expression: its type and category are those of \p sub.
///
/// \param s The state (must not be NULL).
/// \param sub The expression between the parentheses, or NULL.
/// \param range From the `(` to past the `)`.
/// \return the node, or NULL.
Expr *Sema_actOnParen(Sema *s, Expr *sub, SMRange range);

/// A unary `+`, `-`, `~`, `!` or GNU `__extension__`. `+` and `-` take an arithmetic operand,
/// `~` an integer one, both promoted (C11 6.5.3.3), and have its promoted type; `!` takes a
/// scalar operand, not converted, as Clang does, and has the type `int`; `__extension__` has its
/// operand's type and category. An operand of another type is Clang's `invalid argument type
/// 'T' to unary expression` at the operator.
///
/// \param s The state (must not be NULL).
/// \param op EXPR_OP_PLUS, EXPR_OP_MINUS, EXPR_OP_NOT or EXPR_OP_LNOT.
/// \param opLoc The operator.
/// \param operand The operand, or NULL.
/// \return the node, or NULL.
Expr *Sema_actOnUnary(Sema *s, ExprOp op, SMLoc opLoc, Expr *operand);

/// A binary operator (C11 6.5.5-6.5.14, 6.5.17), with Clang's warnings on by default for it:
/// a comparison as an operand of `&`, `^` or `|`, `+` or `-` as an operand of a shift, `!x` as
/// the left operand of a comparison or `&`, a constant right operand of `&&` or `||` that is not
/// 0 or 1 (folded as Clang folds it for the warning), `2 ^ N` and `10 ^ N` with literals, and an
/// unused left operand of a comma. Its
/// operands are converted as C requires: the usual
/// arithmetic conversions for `* / % + - < > <= >= == != & ^ |`, the integer promotions of each
/// operand for `<< >>` (the type is the left one's), the promotions for `&& ||` (whose type is
/// `int`), none for the comma (whose type is the right operand's). An operand of the wrong type
/// (not arithmetic, or for `% << >> & ^ |` not an integer) is Clang's `invalid operands to binary
/// expression ('T1' and 'T2')` at the operator.
///
/// \param s The state (must not be NULL).
/// \param op An operator from EXPR_OP_MUL to EXPR_OP_COMMA.
/// \param opLoc The operator.
/// \param lhs The left operand, or NULL.
/// \param rhs The right operand, or NULL.
/// \return the node, or NULL.
Expr *Sema_actOnBinary(Sema *s, ExprOp op, SMLoc opLoc, Expr *lhs, Expr *rhs);

/// The conditional operator (C11 6.5.15) on a scalar condition (promoted) and arithmetic
/// operands, converted by the usual arithmetic conversions, whose type it has. A condition
/// whose truth is known from integer constants (`1 << 2`, `(1 ? 2 : 3)`) is Clang's
/// `converting the result of ... to a boolean always evaluates to ...`. Operands of
/// another type are Clang's `invalid operands to binary expression ('T1' and 'T2')` at the `?`.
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

/// GNU `a ?: b`: the conditional operator whose second operand is the value of its condition
/// (see Expr::u.conditional), its type the usual arithmetic conversions of the promoted
/// condition and the third operand. Clang's extension `use of GNU ?: conditional expression
/// extension, omitting middle operand` at the `:`.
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
/// \param e An expression of arithmetic type (must not be NULL).
/// \return \p e, or its conversion.
Expr *Sema_convertToBool(Sema *s, Expr *e);

/// \param type The type name of a cast.
/// \return whether the cast is an expression subc does not support yet: a cast to a type other
///   than an integer type (a complete enumeration included).
bool Sema_isUnsupportedCast(QualType type);

/// A cast `(T)e` to an integer type (a complete enumeration included, see
/// Sema_isUnsupportedCast()) of an arithmetic operand. The node has the type without its
/// qualifiers, as in Clang.
///
/// \param s The state (must not be NULL).
/// \param lparenLoc The `(`.
/// \param type The type name, an integer type.
/// \param operand The operand, or NULL.
/// \return the node, or NULL.
Expr *Sema_actOnCast(Sema *s, SMLoc lparenLoc, QualType type, Expr *operand);

/// `sizeof` or `_Alignof` (any spelling) of a type name, with the type `size_t`. A function
/// type and `void` are Clang's extension `invalid application of 'sizeof' to a function type`
/// (`a void type`; `alignof` for the other operator), which counts their size and alignment as
/// 1; an incomplete type is the error `invalid application of 'sizeof' to an incomplete type
/// 'T'`.
///
/// \param s The state (must not be NULL).
/// \param spelling KW_sizeof, KW__Alignof, KW___alignof or KW___alignof__.
/// \param kwLoc The keyword.
/// \param type The type name.
/// \param end Past the `)`.
/// \return the node, or NULL after an error.
Expr *Sema_actOnTraitType(Sema *s, Keyword spelling, SMLoc kwLoc, QualType type, SMLoc end);

/// `sizeof` or `_Alignof` (any spelling) of an expression, with the type `size_t`, checked as
/// Sema_actOnTraitType() checks the expression's type. `_Alignof` so spelled is Clang's
/// extension warning `'_Alignof' applied to an expression is a GNU extension`; `__alignof` and
/// `__alignof__` are silent.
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
/// evaluated operations that overflows, but CONST_ATTRIBUTE_ARG; they differ in what they make
/// of another expression, which is evaluated with Clang's evaluator's rules.
typedef enum ConstContext {
  /// The bound of an array outside a structure or union. Any other bound makes a variable length
  /// array, without a diagnostic: a declaration at file scope then folds it, or reports it, at
  /// its name (see Sema_foldVariablyModified()). A bound of another type than an integer type
  /// is Clang's error `size of array has non-integer type 'T'`.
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
} ConstStatus;

/// Evaluate a constant expression where a declaration needs its value, with Clang 18's rules for
/// \p ctx (see ConstContext). The integer-constant-expression status is Clang's (its
/// CheckICE()): an operand of floating type only as a floating literal (under parentheses) cast
/// to an integer type that can represent its value; a `/` or `%` whose right operand is 0, `MIN
/// / -1` and the comma only where they are not evaluated. The value is the evaluator's: every
/// operation is part 4's (ConstValue.h), `&&`, `||` and `?:` do not evaluate the operand they
/// skip, and the problems are kept as Clang keeps its notes (ConstEvalState), the note of a
/// failure on an operand that is not a constant becoming the location of the error, as in Clang.
///
/// \param s The state (must not be NULL).
/// \param e The expression (must not be NULL).
/// \param ctx Where it is.
/// \param out Receives the value for CONST_STATUS_ICE and CONST_STATUS_FOLDED, of the type of
///   \p e (must not be NULL).
/// \return what the expression is.
ConstStatus Sema_checkConstant(Sema *s, Expr *e, ConstContext ctx, ConstValue *out);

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
/// \param align Receives the alignment, capped at TYPE_MAX_ALIGN (must not be NULL).
/// \return false after an error.
bool Sema_checkAlignment(Sema *s, Expr *e, SMLoc loc, bool isAlignas, unsigned *align);

/// What Sema_foldVariablyModified() made of a type.
typedef enum VMFold {
  /// The type is not variably modified.
  VM_FOLD_NONE,
  /// Every variable length array in it was folded to a constant array.
  VM_FOLD_FOLDED,
  /// A bound did not fold.
  VM_FOLD_NOT_CONSTANT,
  /// A bound folded to a negative value.
  VM_FOLD_NEGATIVE,
  /// A bound folded to a value that makes its array too large (see QualType_isTooLarge()).
  VM_FOLD_TOO_LARGE,
} VMFold;

/// \param t A type.
/// \return whether it is variably modified: a variable length array, or a pointer to or an array
///   of a variably modified type.
bool Sema_isVariablyModified(QualType t);

/// \param t A type.
/// \return whether it is a variable length array, or an array of arrays one of which is (Clang's
///   choice of `variable length array declaration not allowed at file scope` over `variably
///   modified type declaration not allowed at file scope`).
bool Sema_isVariableLengthArray(QualType t);

/// Fold the variable length arrays of the variably modified type of a declaration that cannot
/// have one (at file scope, a member), as Clang's TryToFixInvalidVariablyModifiedType() does:
/// through pointers and arrays, the bound of each variable length array, the innermost first,
/// is folded as Clang's EvaluateAsInt() folds it (a failure, undefined behaviour or a value this
/// host cannot compute make it fail), and must be neither negative nor so large that its array
/// is too large. Nothing is reported.
///
/// \param s The state (must not be NULL).
/// \param t The type.
/// \param fixed Receives the type with constant arrays for VM_FOLD_FOLDED, its sugar dropped
///   above the innermost variable length array (must not be NULL).
/// \param bound Receives, for VM_FOLD_TOO_LARGE, the bound that makes its array too large
///   (must not be NULL).
/// \return what was made of the type.
VMFold Sema_foldVariablyModified(Sema *s, QualType t, QualType *fixed, ConstValue *bound);

#endif // SEMA_H
