#ifndef SEMADECLSPEC_H
#define SEMADECLSPEC_H

/// \file SemaDeclSpec.h
/// Declaration specifiers and declarators, as the parser hands them to sema (DeclSpec, Declarator),
/// and the types they give, with Clang 18's diagnostics and recovery. Part of sema's interface: see
/// Sema.h, which includes it.

#include "Attr.h"
#include "Decl.h"
#include "Expr.h"
#include "IdentTable.h"
#include "SourceBuffer.h"
#include "StringRef.h"
#include "Type.h"

#include <stdbool.h>
#include <stddef.h>

/// The semantic state of one compilation (see Sema.h).
typedef struct Sema Sema;

// ---------------------------------------------------------------------------------------------
// Declaration specifiers (SemaDeclSpec.c)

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
  /// Whether GNU's `__thread` is written, which was reported as not supported yet: an object that
  /// can live as long as a thread does then, and nothing is said where `__thread` cannot be.
  bool gnuThread;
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
  /// Where each declarator uses the declaration of the structure, union or enumeration that the
  /// type is (see Sema_checkAvailability()): of TST_STRUCT, TST_UNION and TST_ENUM, the tag, or the
  /// keyword if there is none; of TST_TYPEOF, `__typeof__` for a type name, the `(` for an
  /// expression.
  SMLoc usedLoc;
  /// Whether TST_TYPEOF is of an expression: Clang asks for its type once more if the operand it is
  /// in is built again.
  bool isTypeofExpr;
  /// Whether Sema_declSpecToType() does not report that use: its caller does (see
  /// Sema_specifiedTag()), or it was reported before.
  bool isUsedLater;
  /// The declaration of the tag of TST_STRUCT, TST_UNION and TST_ENUM.
  struct Decl *tagDecl;
  /// Whether the specifier of TST_STRUCT, TST_UNION or TST_ENUM made \c tagDecl: it is not one
  /// found.
  bool tagIsNew;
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
  /// Whether the type specifier is GNU's `__auto_type`, which was reported as not supported yet:
  /// TST_ERROR, with \c typeHasError and \c typeIsDependent, so that nothing is said about what
  /// the type of a declaration depends on; and nothing about its other declarators.
  bool isAutoType;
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
/// which C11 allows twice; an extension warning on by default for the others). GNU's `__thread` and
/// `__auto_type` are subc's error `'__thread' is not supported yet`, and what follows from them is
/// not reported (see DeclSpec::gnuThread and DeclSpec::isAutoType).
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

/// \param s The state (must not be NULL).
/// \param ds The specifiers (must not be NULL).
/// \return the declaration of the structure, union or enumeration that they name, define or, with
///   `__typeof__`, lead to, which each declarator uses at DeclSpec::usedLoc; NULL for any other
///   type (a typedef name is used where it is written).
struct Decl *Sema_specifiedTag(const Sema *s, const DeclSpec *ds);

/// The type the specifiers give one declarator (Clang's ConvertDeclSpecToType()), which uses what
/// they name (see Sema_specifiedTag()): with no type specifier, `int` with Clang's error `type
/// specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int` at
/// \p declLoc; with `_Imaginary`, the real type with the error `imaginary types are not
/// supported`. `_Atomic ( type-name )` is checked as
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

/// Report the name of a structure, a union or an enumeration written without its keyword where a
/// type is wanted: `must use 'struct' tag to refer to type 'S'`, with the note `struct 'S' is
/// hidden by a non-type declaration of 'S' here` for what the name is as an ordinary identifier.
///
/// \param s The state (must not be NULL).
/// \param id The identifier (must not be NULL).
/// \param loc Where it is.
/// \return the keyword the caller goes on with, or NULL, with nothing reported, if no tag of this
///   name is visible.
const char *Sema_reportMissingTag(Sema *s, const Ident *id, SMLoc loc);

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

/// A name of an identifier list (C11 6.7.6.3p3).
typedef struct IdentListName {
  /// The name.
  Ident *ident;
  /// Where it is.
  SMRange range;
} IdentListName;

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
      /// Whether an attribute `noreturn` is for the function derivation written closer to the name:
      /// one written after it, or before it (see Declarator::noReturn), that does not go through
      /// it, as it is atomic.
      bool noReturn;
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
      /// Whether the brackets follow a declarator in parentheses.
      bool isGrouped;
      /// The bound, in the compilation's arena, or NULL for none (or `*`, or one that failed to
      /// parse).
      Expr *size;
      /// What Sema_startBound() gave for the bound; 0 for none.
      size_t bound;
    } array;
    /// CHUNK_FUNCTION.
    struct {
      /// The parameters (DECL_PARAM), in the compilation's arena; NULL if there are none. With an
      /// identifier list, those its declaration list declares, in the order of the names, once
      /// the parser has read it (see Parser_parseDeclarationList()): only in a definition.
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
      /// Whether an attribute `noreturn` written among the derivations is for the function type it
      /// makes: after the `*` of a pointer to it, or around it.
      bool noReturn;
      /// The names of an identifier list, each once, in the arena of expressions; NULL without one.
      const IdentListName *names;
      /// The number of \c names.
      size_t nameCount;
      /// What the scope of the parameters made visible, in order: those with a name, and the tags
      /// and enumeration constants declared among them or in the declaration list. In the arena of
      /// expressions, for the body of a definition (see Sema_enterBodyScope()); NULL if there is
      /// nothing.
      Decl **visible;
      /// The number of \c visible.
      size_t visibleCount;
    } function;
  } u;
} DeclChunk;

/// Where a declarator is parsed: what it may and must have.
typedef enum DeclaratorContext {
  /// A declaration at file scope: it must have a name.
  DECLARATOR_FILE,
  /// A declaration in a block: it must have a name.
  DECLARATOR_BLOCK,
  /// The declaration in the first clause of a `for`: it must have a name.
  DECLARATOR_FOR,
  /// A parameter: it may have a name.
  DECLARATOR_PARAM,
  /// A parameter in the declaration list of a function definition: it must have a name.
  DECLARATOR_LISTED_PARAM,
  /// A type name (C11 6.7.7): it has no name.
  DECLARATOR_TYPE_NAME,
  /// A member of a structure or union: it must have a name, but for a bit-field.
  DECLARATOR_MEMBER,
} DeclaratorContext;

/// \param context Where a declarator is parsed.
/// \return whether it is one of a declaration, also in the declaration list of a function
///   definition, not of a parameter in a prototype, a member or a type name.
static inline bool DeclaratorContext_isDeclaration(DeclaratorContext context) {
  return context == DECLARATOR_FILE || context == DECLARATOR_BLOCK || context == DECLARATOR_FOR ||
      context == DECLARATOR_LISTED_PARAM;
}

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
  /// Whether it is one of a declaration without `typedef`, whose first derivation, if it is that of
  /// a function, is that of the function it declares. Set by the parser.
  bool mayDeclareFunction;
  /// Where its derivations start on the parser's stack of them. Set by the parser.
  size_t chunkStart;
  /// Whether an initializer follows. Set by the parser.
  bool hasInitializer;
  /// Whether parentheses that group a declarator were opened: in a type name, which has no name, an
  /// identifier there is reported as one (`sizeof(int (x))`). Set by the parser.
  bool grouped;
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
  /// Whether \c chunkAttrs has a `noreturn` for the type that the specifiers name: no function
  /// derivation is between them. Clang gives each one to the function type under the pointers and
  /// arrays where it is written; if there is none, to the nearest function derivation closer to the
  /// name. Set by the parser.
  bool noReturn;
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
/// An attribute `noreturn` is part of the function type it is for: one among the derivations as
/// Declarator::noReturn says; one among the specifiers or after the declarator is for the function
/// derivation closest to the name (`void (*f(void))(void) __attribute__((noreturn));` is a function
/// that does not return, not one that returns a pointer to such a function), or without one for the
/// function type under the pointers and arrays of \p base. One for no function type, or with
/// arguments, is reported with the attributes of the declaration (see Sema_processDeclAttrs()).
///
/// \param s The state (must not be NULL).
/// \param ds The specifiers, whose attributes count (must not be NULL).
/// \param base The type of the specifiers (see Sema_declSpecToType()).
/// \param d The declarator (must not be NULL); made invalid by an error.
/// \return the type.
QualType Sema_typeForDeclarator(Sema *s, const DeclSpec *ds, QualType base, Declarator *d);

#endif // SEMADECLSPEC_H
