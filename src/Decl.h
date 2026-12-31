#ifndef DECL_H
#define DECL_H

/// \file Decl.h
/// Decl - the declarations of the compiler proper.
///
/// Every declaration the parser meets is a Decl, allocated in the compilation's arena: objects,
/// functions and their parameters, typedef names, enumeration constants, tags, the members of
/// structures and unions, `_Static_assert`s. A Decl keeps what the declaration says (its name,
/// type, storage class and attributes as written) and what sema decided about it (its linkage,
/// the earlier declaration of the same entity it redeclares, whether it is a definition, whether
/// it is invalid). Clang keeps an invalid declaration, flagged, usually with a repaired type;
/// so does subc.
///
/// A named declaration made visible in a scope (see Scope.h) heads its identifier's chain in its
/// name space; Decl::shadowed leads to the declaration it hides.

#include "BumpAlloc.h"
#include "ConstValue.h"
#include "IdentTable.h"
#include "SourceBuffer.h"
#include "StringRef.h"
#include "Type.h"

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

struct Attr;
struct Expr;
struct Stmt;

/// The kind of a declaration.
typedef enum DeclKind {
  /// An object (a variable).
  DECL_VAR,
  /// A function.
  DECL_FUNCTION,
  /// A parameter of a function.
  DECL_PARAM,
  /// A typedef name.
  DECL_TYPEDEF,
  /// An enumeration constant.
  DECL_ENUM_CONST,
  /// A structure, union or enumeration tag, or an anonymous one.
  DECL_TAG,
  /// A member of a structure or union.
  DECL_FIELD,
  /// A `_Static_assert` declaration, which has no name.
  DECL_STATIC_ASSERT,
  /// A label of a function body, or what a `goto` names in the place of one.
  DECL_LABEL,
} DeclKind;

/// The name spaces of C11 6.2.3 whose names the scopes hang on the identifiers. The members of a
/// structure or union belong to it instead; the labels of a function are in no scope (see
/// Ident::label).
typedef enum NameSpace {
  /// Objects, functions, typedef names, enumeration constants.
  NS_ORDINARY,
  /// The tags of structures, unions and enumerations.
  NS_TAG,
} NameSpace;

/// The storage-class specifiers written on a declaration (C11 6.7.1), as bits: `_Thread_local`
/// may come with `static` or `extern`.
enum {
  /// No storage-class specifier.
  SC_NONE = 0,
  /// extern.
  SC_EXTERN = 1,
  /// static.
  SC_STATIC = 2,
  /// auto.
  SC_AUTO = 4,
  /// register.
  SC_REGISTER = 8,
  /// typedef.
  SC_TYPEDEF = 16,
  /// _Thread_local.
  SC_THREAD_LOCAL = 32,
};

/// The linkage of an identifier (C11 6.2.2).
typedef enum Linkage {
  /// No linkage: a typedef name, an enumeration constant, a parameter, a tag, a member, an
  /// object in a block without `extern`.
  LINKAGE_NONE,
  /// Internal linkage.
  LINKAGE_INTERNAL,
  /// External linkage.
  LINKAGE_EXTERNAL,
} Linkage;

/// Whether a declaration of an object or a function is a definition (C11 6.7p5, 6.9).
typedef enum DefKind {
  /// Neither a definition nor a tentative definition.
  DEF_NONE,
  /// A tentative definition (C11 6.9.2): an object at file scope without an initializer and
  /// without `extern`. Several are allowed; one with no definition of the same object is
  /// completed at the end of the translation unit (C11 6.9.2p2).
  DEF_TENTATIVE,
  /// A definition: a function with its body, an object with an initializer, either with the
  /// `alias` attribute (or a function with `ifunc`).
  DEF_FULL,
} DefKind;

/// How long an object lives (C11 6.2.4).
typedef enum StorageDuration {
  /// Not an object or a parameter.
  STORAGE_NONE,
  /// Automatic: an object of a block without `static` or `extern`, a parameter.
  STORAGE_AUTOMATIC,
  /// Static: an object of the file scope, or one with `static` or `extern`.
  STORAGE_STATIC,
  /// Thread: with `_Thread_local`.
  STORAGE_THREAD,
} StorageDuration;

/// Where the prototype of the type of a function declaration is from.
typedef enum PrototypeOrigin {
  /// The type has none, or that of a library function which only the table of builtins gives.
  PROTOTYPE_NONE,
  /// The identifier list of a definition, and no parameter type list (see Decl_isUnprototyped()).
  PROTOTYPE_LISTED,
  /// A parameter type list, of the declaration or of an earlier one that was visible.
  PROTOTYPE_WRITTEN,
} PrototypeOrigin;

/// The definitions of an object or a function, as sema keeps them on its first declaration (see
/// Decl::first, Decl_defs()), so that no redeclaration walks the declarations before it. Only the
/// declarations linked to the first one (see Decl::prev) count.
typedef struct DeclDefs {
  /// The latest declaration that is a definition (DEF_FULL), an invalid one (a redefinition)
  /// included; NULL for none. It may be a GNU89 inline definition (`extern inline` with
  /// `gnu_inline`) of a function that a later `static` declaration made internal, which that body
  /// does not define: see Decl_entityDefinition().
  struct Decl *last;
  /// The latest valid declaration that is a definition; NULL for none.
  struct Decl *lastValid;
  /// For an object, the latest declaration that was a tentative definition when it was declared
  /// (an initializer may make it a definition since); NULL for none.
  struct Decl *lastTentative;
  /// The latest declaration made visible at file scope, the one Clang's lookup finds for the
  /// entity; NULL for none. A declaration in a block does not count.
  struct Decl *latest;
  /// The latest declaration linked, of any scope, closed ones included (Clang's
  /// getMostRecentDecl()); NULL while the first one is the only one. The linkage of the entity is
  /// its linkage, not that of the first one (see Decl_entityLinkage()).
  struct Decl *newest;
  /// The function body \c newest is in, as Sema::bodyCount_ numbers them; 0 at file scope.
  unsigned newestBody;
  /// Whether a declaration so far, of any scope, is `inline`: the later ones are then too, as in
  /// Clang.
  bool anyInline;
  /// Whether the function is used and must be defined in this translation unit, as far as is known
  /// (see Sema_reportUndefined()).
  bool needed;
} DeclDefs;

/// What the evaluation of the initializer of an object of a constant type gave (see
/// Decl::u.var.constStatus, Sema_cacheConstantObject()).
typedef enum VarConstStatus {
  /// Not evaluated: the object is not of a constant type, or has no initializer.
  VAR_CONST_NONE,
  /// A constant: Decl::u.var.constValue; for a structure, a union or an array, the values of
  /// the leaves of its initializer (Init::value).
  VAR_CONST_VALUE,
  /// Not a constant.
  VAR_CONST_NOT_CONSTANT,
  /// The same, but only because subc does not compute what Clang does (see
  /// NodeResult::notComputed).
  VAR_CONST_NOT_COMPUTED,
  /// Not known, because of an error in the initializer.
  VAR_CONST_UNKNOWN,
} VarConstStatus;

/// An attribute `nonnull`, in the compilation's arena.
typedef struct NonNullAttr {
  /// The attribute before it, of the same declaration or of an earlier one of the entity; NULL if
  /// it is the first.
  const struct NonNullAttr *before;
  /// Where it is.
  SMLoc loc;
  /// The number of \c params; 0 for every argument that is a pointer, also one after the
  /// parameters.
  size_t count;
  /// The indexes of the arguments, from 0; of a variadic function also those after the parameters.
  unsigned params[];
} NonNullAttr;

/// The parameters of a function that have the attribute `nonnull` themselves, in the compilation's
/// arena.
typedef struct NonNullParams {
  /// The number of parameters.
  size_t count;
  /// The attribute of each; NULL for one without it.
  SMLoc locs[];
} NonNullParams;

/// The attribute `sentinel` of a variadic function: one of the arguments of a call that are not for
/// a parameter must be a null pointer.
typedef struct SentinelAttr {
  /// How many arguments follow it.
  unsigned after;
  /// Whether it may be the argument of the last parameter.
  bool mayBeParam;
} SentinelAttr;

/// The data of the attributes that few declarations have, kept out of Decl (see Decl::extra) to
/// keep it small; in the compilation's arena.
typedef struct DeclExtra {
  /// The attribute `deprecated` of the declaration (see Decl::deprecated), its own or that of an
  /// earlier declaration of the same entity: the message is its first argument (a string without
  /// bytes for none, see Attr_firstArg()), and Attr::loc where it is written. Of several of its own
  /// it is the first one in \c attrs, which sema takes, as Clang 18, in the order of the source,
  /// but for a list right after a comma: it comes after the others of its declarator (of `int z, A
  /// d B;` it is \c B). NULL for none.
  const struct Attr *deprecated;
  /// The same for `unavailable` (see Decl::unavailable).
  const struct Attr *unavailable;
  /// The asm label (`__asm__("name")`), in the compilation's arena, written on the declaration or
  /// inherited from an earlier declaration of the same entity; {NULL, 0} for none.
  StringRef asmLabel;
  /// The string literal of \c asmLabel.
  SMLoc asmLabelLoc;
  /// Where the `_Alignas` that sema refers to is (see Decl::alignAs): the last one written on the
  /// declaration, or the earlier declaration's whose alignment it inherits.
  SMLoc alignAsLoc;
  /// 0, or the largest value of the declaration's `_Alignas` and `aligned` with an error in them
  /// (see Decl::alignHasError), which the merge with another declaration's `_Alignas` counts.
  unsigned errorAlign;
  /// The attributes written on the declaration that Clang keeps on it (`_Alignas`, `aligned`,
  /// `deprecated`, `unavailable`, `unused`, `may_alias`, `gnu_inline`, `mode`, and those subc drops
  /// that Clang keeps on a function or an object, see ATTR_FLAG_KEPT_FUNCTION), in the order sema
  /// took them, in the compilation's arena; NULL if none. A redeclaration after a definition
  /// reports those the definition does not have. Of a tag `deprecated` and `unavailable` alone (for
  /// the others see Decl::u.tag.attrBits).
  const struct Attr *const *attrs;
  /// The number of \c attrs.
  size_t attrCount;
  /// The attributes the earlier declarations of the same entity keep (their \c attrs), each kind
  /// once, in the compilation's arena (shared with the earlier declaration when it adds none):
  /// what Clang finds inherited on the declaration. NULL if none.
  const struct Attr *const *inherited;
  /// The number of \c inherited.
  size_t inheritedCount;
  /// The function of the `cleanup` attribute of an automatic object, which is called with the
  /// address of the object where its scope is left; NULL for none. Of several it is that of the
  /// first one, as in Clang; of those after the declarator GCC takes the last one.
  struct Decl *cleanup;
  /// The last `nonnull` of a function or a parameter, its own after those of the earlier
  /// declarations of the function; NULL for none. On a function it says which arguments of its
  /// calls must not be null, and so it does on a parameter that is a pointer to a function; any
  /// parameter that has it is not null itself.
  const NonNullAttr *nonNull;
  /// Of a function, those of its parameters that have `nonnull` on this declaration, or have none
  /// here but on an earlier one; NULL if there are none.
  const NonNullParams *nonNullParams;
  /// The first `sentinel` of a function, or an object or a parameter that is a pointer to one: its
  /// own, else that of an earlier declaration; NULL for none.
  const SentinelAttr *sentinel;
  /// The first `returns_nonnull` of a function, in the same way; NULL for none.
  SMLoc returnsNonNullLoc;
  /// On the first declaration of a function, where it is first used (see Decl::used) while it has
  /// no definition and needs one in this translation unit (with internal linkage, or `inline`):
  /// see Sema_reportUndefined(). NULL if it is not, or was used before it became `inline`; a use
  /// before it became `static` does not count.
  SMLoc usedLoc;
  /// For a builtin function sema declared itself (`__builtin_expect`, `strlen`), its entry in
  /// the table of builtins plus 1 (see SemaBuiltinTable.c); 0 for any other declaration.
  unsigned builtinIndex;
  /// For a builtin whose calls sema folds or checks itself, which one it is: a BuiltinId (see
  /// SemaBuiltinInternal.h); 0 for any other declaration.
  unsigned builtinId;
} DeclExtra;

/// A declaration.
typedef struct Decl {
  /// The kind; selects the member of \c u.
  DeclKind kind;
  /// The storage-class specifiers written (SC_*).
  unsigned storage : 6;
  /// The linkage (a Linkage), decided by sema (see Sema_declare()).
  unsigned linkage : 2;
  /// Whether it is a definition (a DefKind). The parser sets DEF_FULL for a function with a body
  /// and an object with an initializer; sema sets DEF_TENTATIVE (see Sema_declare()).
  unsigned definition : 2;
  /// Of an object or a parameter, how long it lives (a StorageDuration); STORAGE_NONE for the other
  /// kinds.
  unsigned duration : 2;
  /// The name space (a NameSpace) Scope_declare() made it visible in. Private to Scope.
  unsigned ns_ : 2;
  /// Whether it is invalid: a diagnosed error made it so. It is kept, with the type it was given.
  bool invalid : 1;
  /// Whether sema made it itself (the built-in typedefs), with no location.
  bool implicit : 1;
  /// Whether an object, a function or a typedef name is declared in a block (C11 6.2.1p4).
  bool inBlock : 1;
  /// Whether it has `_Alignas`, written on it (even `_Alignas(0)`, the natural alignment) or
  /// inherited from an earlier declaration of the same object (see Sema_declare()).
  bool hasAlignAs : 1;
  /// Whether `_Alignas` is written on it.
  bool ownAlignAs : 1;
  /// Whether an alignment written on it (`_Alignas`, `aligned`), or an `_Alignas` it inherits, has
  /// an error in it: such an alignment is not in \c alignAs nor \c alignedAttr, as it is never
  /// applied.
  bool alignHasError : 1;
  /// Whether the value of such an alignment is not known because of the error.
  bool alignUnknown : 1;
  /// Whether it has the `packed` attribute. On the first declaration of a tag, whether one of its
  /// declarations before its definition has it, as for \c alignedAttr. On the declaration that
  /// defines a tag, once its body is complete, whether the definition has it.
  bool packed : 1;
  /// Whether it has `_Noreturn`. The attribute `noreturn` is in the type of a function instead (see
  /// Type_isNoReturn()), as is what a builtin like `exit` and `abort` has.
  bool noreturn : 1;
  /// Whether it has the `inline` specifier.
  bool isInline : 1;
  /// Whether it has the `deprecated` attribute (DeclExtra::deprecated), written on it or on an
  /// earlier declaration of the same entity: Clang warns where the name is used.
  bool deprecated : 1;
  /// Whether it has the `unavailable` attribute (DeclExtra::unavailable), in the same way: to use
  /// the name is an error in Clang.
  bool unavailable : 1;
  /// Whether its asm label (see DeclExtra::asmLabel) is written on it.
  bool ownAsmLabel : 1;
  /// Whether a function has the `gnu_inline` attribute (written on an `inline` declaration, or
  /// inherited): with `extern` and `inline` written on a definition, the body is not an
  /// external definition (GNU89), and another definition may follow it.
  bool gnuInline : 1;
  /// Whether a function has the `overloadable` attribute, written or given by sema (Clang's
  /// implicit one): it is one of an overload set whose members differ in their parameters.
  bool overloadable : 1;
  /// Whether sema gave it \c overloadable, which is not written on it.
  bool implicitOverloadable : 1;
  /// Whether it has the `unused` attribute.
  bool unused : 1;
  /// Whether it has the `may_alias` attribute.
  bool mayAlias : 1;
  /// Whether a function has the `pure` attribute, or is a builtin Clang knows to be so: a call has
  /// no effect but its value, which may depend on memory. A call whose value is not used does
  /// nothing. With \c isConst, which says more, if each is of another declaration, or one is the
  /// builtin's. On what has a pointer to a function, an object, a parameter or a member, it is said
  /// of the calls through it; on any other declaration it means nothing.
  bool isPure : 1;
  /// Whether a function has the `const` attribute, or is a builtin Clang knows to be so: the value
  /// of a call depends on its arguments alone, and it has no effect. On another declaration as \c
  /// isPure.
  bool isConst : 1;
  /// Whether it has the `warn_unused_result` attribute: of a function, a call whose value is not
  /// used is worth a warning; of the first declaration of a tag (the one its type leads to, see
  /// TagType_decl()) and of a typedef name, a call of any function that returns the type; of a
  /// pointer to a function, a member and a parameter too, a call through it.
  bool warnUnusedResult : 1;
  /// Whether a function has the `alloc_size` attribute, which says how many bytes its result points
  /// to: `__builtin_object_size` knows of a call that it has a size, not which.
  bool allocSize : 1;
  /// On the first declaration of an object or a function, whether it is used where an expression
  /// may be evaluated, or is the target of an `alias` (Clang's isUsed()): a use in `sizeof` does
  /// not count.
  bool used : 1;
  /// Whether it is a definition only because of its `alias`, `ifunc` or `weakref("target")`: the
  /// name of another object or function.
  bool isAlias : 1;
  /// Whether a typedef of a union has the `transparent_union` attribute.
  bool transparentUnion : 1;
  /// Whether a structure or union, once complete, has a flexible array member or a member of a
  /// type that has one (Clang's hasFlexibleArrayMember()); set on the first declaration of its
  /// tag, the one its type leads to (see TagType_decl()).
  bool hasFlexibleArray : 1;
  /// For a visible function, whether its name is an overload set in its scope: it or a function of
  /// the same scope it hides (see Scope_shadowedInScope()) has the `overloadable` attribute
  /// (Clang's AllowOverloadingOfFunction()).
  bool overloadSet : 1;
  /// Whether a later declaration of the same entity in the same scope is visible in its place: of
  /// an overload set, only the others count, one for each function.
  bool replaced : 1;
  /// For a name without linkage in a block, whether a later declaration with linkage conflicted
  /// with it in its scope: a declaration in a block inside looks no further, as in Clang.
  bool hidesLinked : 1;
  /// For an object, whether its initializer contains an error (see EXPR_FLAG_HAS_ERROR), or could
  /// not be converted to its type.
  bool initHasError : 1;
  /// On the first declaration of an object, whether the end of the translation unit has looked at
  /// its tentative definitions (see Sema_actOnEndOfTranslationUnit()). Private to sema.
  bool tentativeChecked_ : 1;
  /// The name; NULL for an unnamed declaration (an unnamed parameter or bit-field, an anonymous
  /// tag or member, a `_Static_assert`).
  Ident *ident;
  /// The range of the name: where diagnostics about the declaration point. For an unnamed
  /// declaration, an empty range where the name would be; {NULL, NULL} for a declaration sema
  /// made itself (\c implicit).
  SMRange nameRange;
  /// The range of the whole declaration, from its first specifier; {NULL, NULL} for an implicit
  /// one.
  SMRange range;
  /// The type: of an object, a function or an enumeration constant, its type; of a parameter,
  /// its adjusted type (see Decl_setParamType()); of a typedef name, its typedef type (see
  /// TypeTable_typedef()), whose underlying type is the one written; of a tag, its structure,
  /// union or enumeration type; of a member, its type. Sema gives a redeclaration the composite
  /// type (see Sema_declare()).
  QualType type;
  /// 0, or the value of `_Alignas`; the largest of several (see also \c alignHasError).
  unsigned alignAs;
  /// 0, or the N of the `aligned(N)` attributes, combined as the declaration's kind wants (see
  /// TypeTable_typeAligned() and TypeTable_objectAlign()). On the first declaration of a tag, the
  /// largest of those its declarations before its definition have, which the definition takes on
  /// the macOS targets (see Sema_actOnTag()). On the declaration that defines a tag, once its
  /// body is complete, the N of the definition.
  unsigned alignedAttr;
  /// The depth of the scope Scope_declare() made it visible in, from 1 for the file scope; 0 if
  /// it is not visible (never made visible, or its scope is closed). Private to Scope.
  unsigned scopeDepth_;
  /// The data of the attributes few declarations have; NULL if it has none of them. Read it with
  /// Decl_extra(), write it with Decl_extraForWrite().
  DeclExtra *extra;
  /// The previous declaration of the same entity, to which sema linked this one; NULL for the
  /// first one, and for a redeclaration sema did not link because it conflicts.
  struct Decl *prev;
  /// The first declaration of the same entity: this one if \c prev is NULL, else prev->first.
  struct Decl *first;
  /// The declaration of the same name in the same name space that this one hides while it is
  /// visible (an outer one, or an earlier one of the same scope); set by Scope_declare().
  struct Decl *shadowed;
  /// What the kind needs.
  union {
    /// DECL_VAR.
    struct {
      /// On the first declaration, the definitions of the object (see Decl_defs()).
      DeclDefs defs;
      /// The initializer, resolved (see Init.h), or NULL. It is in the compilation's arena, but
      /// for that of an object with automatic storage duration and no constant type, which is in
      /// the arena of the external declaration (Sema::cur) and is read while its body is:
      /// Sema_releaseBody() clears it.
      struct Init *init;
      /// For a definition of an object of a constant type, whose value a constant expression
      /// may read: what the evaluation of its initializer gave (a VarConstStatus).
      unsigned char constStatus;
      /// With VAR_CONST_VALUE: whether a `__builtin_constant_p` in the initializer was taken for 0
      /// that may be 1 for Clang (see Sema::guessedConstantPs_). No warning goes by the value.
      bool isGuessed;
      /// For VAR_CONST_VALUE: the value, in the compilation's arena.
      const ConstValue *constValue;
      /// For an object of a constant type with automatic storage duration: the addresses of local
      /// objects that its initializer leads to, in the compilation's arena; NULL if there is none
      /// (see Sema_findInitAddresses()).
      const struct StackAddresses *addresses;
    } var;
    /// DECL_FUNCTION.
    struct {
      /// On the first declaration, the definitions of the function (see Decl_defs()).
      DeclDefs defs;
      /// The parameters as declared (DECL_PARAM), in the compilation's arena, also those of the
      /// declaration list of a definition with an identifier list (see
      /// Decl_hasIdentifierList()); NULL if there are none.
      struct Decl **params;
      /// The number of parameters.
      unsigned paramCount;
      /// Whether this declaration has a parameter type list. Its type may still have a
      /// prototype without it, from an earlier declaration (see Sema_declare()), or made of the
      /// promoted types of the parameters of an identifier list.
      bool hasPrototype;
      /// Where the prototype of its type is from (a PrototypeOrigin).
      unsigned char prototypeOrigin;
      /// Whether this is a definition whose body is parsed to its end: not while it is.
      bool bodyParsed;
      /// The body (STMT_COMPOUND), in the arena of expressions, which the parser resets after each
      /// external declaration: there only while the observer of bodies is told of the function (see
      /// Parser_setBodyObserver()), NULL at any other time.
      struct Stmt *body;
    } function;
    /// DECL_PARAM.
    struct {
      /// The type as written, before the adjustment of Decl_setParamType(): `int[4]` for
      /// `int a[const static 4]`.
      QualType writtenType;
      /// The expression of the bound of an array as written, in the compilation's arena, or
      /// NULL. If it is not constant it is evaluated at each entry to the function, though the
      /// parameter is a pointer (C11 6.9.1p10), and so is every other bound of \c writtenType:
      /// that of `int a[i++]` increments `i`. A function that is only declared evaluates none.
      struct Expr *bound;
      /// Whether `static` is written in the brackets of an array.
      bool bracketStatic;
      /// Whether those brackets follow a name in parentheses: `int (p)[static 3]`.
      bool isGrouped;
      /// In the body of its function, whether it was assigned to or its address was taken, by
      /// what Clang's warnings about `nonnull` go by (see Sema_noteModifiedParam()).
      bool isModified;
    } param;
    /// DECL_ENUM_CONST.
    struct {
      /// The value, of the constant's type (Decl::type), as ConstValue_int() gives it (see
      /// Decl_enumValue()).
      Int128 value;
      /// The enumeration type it belongs to, which Clang's diagnostics take as its type in C
      /// (`implicit conversion from enumeration type 'enum E' to ...`).
      QualType enumType;
      /// Whether \c value is Clang's wrap of an implicit increment past the largest type, or
      /// follows one by implicit increments: GCC's value is 2^64 more (see EnumValue::wrapped).
      bool wrapped;
      /// Whether the conversion to the constant's type at the closing brace changed the value, as
      /// that of 0xffffffff in an enumeration with `mode(SI)`: GCC's type is unsigned and keeps it.
      bool truncated;
      /// Whether the value was negative before that conversion.
      bool negative;
      /// While its enumeration is being defined, whether its value has an error in it, or comes
      /// after that of such a constant by implicit increments: the type of a reference to it is
      /// then not known. An ordinary constant once the enumeration is complete.
      bool hasError;
      /// Whether a `switch` over its enumeration has every constant without it, as in Clang: it has
      /// the attribute `deprecated`, `unavailable` or `unused`.
      bool mayBeMissing;
      /// Whether subc does not know that of it: it has the attribute `availability`, which it
      /// drops, on a target where that may make it deprecated or unavailable.
      bool hasUnknownAvailability;
    } enumConst;
    /// DECL_TAG.
    struct {
      /// For the declaration that defines a tag, at its closing brace: what was declared in its
      /// body, in order, in the compilation's arena: of a structure or union its members
      /// (DECL_FIELD, anonymous ones included), the tags declared in them and its
      /// `_Static_assert`s; of an enumeration its constants (those not dropped). NULL if none.
      struct Decl **children;
      /// The number of \c children.
      unsigned childCount;
      /// On the first declaration of a tag: the TAG_ATTR_* bits of the attributes its definition
      /// has, its own or those of its declarations before it, which a declaration after the
      /// definition does not report (see Sema_processTagDeclarationAttrs()).
      unsigned attrBits;
      /// On the first declaration of an enumeration: whether its definition has
      /// `enum_extensibility(open)`: values that none of its constants has are values of it.
      bool isOpenEnum;
      /// On the first declaration of an enumeration: whether one of its constants has an error only
      /// because subc does not know its value (see Sema_hasUnknownValue()), or a value that may be
      /// another one (see Sema::guessedConstantPs_): nothing is said of the values of the
      /// enumeration then.
      bool hasUnknownConst;
      /// On the first declaration of a tag: the declaration that defines it, once its body is
      /// complete; NULL before.
      struct Decl *definition;
    } tag;
    /// DECL_STATIC_ASSERT.
    struct {
      /// The condition, converted to `_Bool` (but one that is not checked), in the compilation's
      /// arena.
      struct Expr *cond;
    } staticAssert;
    /// DECL_LABEL. Its name is where it is defined, or the first `goto` to it before that; its
    /// type is `void`.
    struct {
      /// The statement it is on (STMT_LABEL), once that is parsed; NULL before, for a label that no
      /// statement has, and once the body it is in is given back (see Sema_releaseBody()).
      struct Stmt *stmt;
    } label;
  } u;
} Decl;

/// Allocate a declaration in \p alloc, every field zero but those given, \c first (the new
/// declaration itself), for a typedef \c storage (SC_TYPEDEF), and \c duration: that of a
/// parameter, or of an object with static storage duration until sema knows better.
///
/// \param alloc The compilation's arena (must not be NULL).
/// \param kind The kind.
/// \param ident The name, or NULL.
/// \param nameRange The range of the name (see Decl::nameRange).
/// \param range The range of the whole declaration.
/// \param type The type (see Decl::type).
/// \return the declaration, valid as long as \p alloc.
Decl *Decl_create(
    BumpAlloc *alloc,
    DeclKind kind,
    Ident *ident,
    SMRange nameRange,
    SMRange range,
    QualType type);

/// Give a function declaration its parameters and say whether it has a parameter type list; that
/// also sets where its prototype is from, before it is linked to an earlier declaration.
///
/// \param fn A DECL_FUNCTION declaration (must not be NULL).
/// \param alloc The compilation's arena, where the array is copied (must not be NULL).
/// \param params The parameters, DECL_PARAM declarations; may be NULL if \p count is 0.
/// \param count The number of parameters.
/// \param hasPrototype Whether the declarator has a parameter type list (`f(void)`, `f(int)`),
///   rather than `f()` or the identifier list of a definition.
void Decl_setParams(
    Decl *fn,
    BumpAlloc *alloc,
    Decl *const *params,
    size_t count,
    bool hasPrototype);

/// Give a parameter its type: \p written adjusted (see TypeTable_paramType()), with the
/// qualifiers written in the brackets of an array; the written form, `static` and the bound's
/// expression are kept in Decl::u.param.
///
/// \param param A DECL_PARAM declaration (must not be NULL).
/// \param tt The compilation's types (must not be NULL).
/// \param written The type as written.
/// \param bracketQuals The qualifiers (QUAL_*) written in the brackets of an array; 0 otherwise.
/// \param bracketAtomic Whether `_Atomic` is written in the brackets of an array.
/// \param bracketStatic Whether `static` is written in the brackets of an array.
/// \param bound The expression of the bound of an array, or NULL.
void Decl_setParamType(
    Decl *param,
    TypeTable *tt,
    QualType written,
    unsigned bracketQuals,
    bool bracketAtomic,
    bool bracketStatic,
    struct Expr *bound);

/// \param d A named declaration (must not be NULL).
/// \return its name, NUL-terminated.
const char *Decl_name(const Decl *d);

/// \param d A function (must not be NULL).
/// \return whether it is declared not to return, by `_Noreturn` or by the attribute `noreturn` in
///   its type.
bool Decl_isNoReturn(const Decl *d);

/// \param d A declaration (must not be NULL).
/// \return the data of its rarely used attributes, all empty if it has none (never NULL).
const DeclExtra *Decl_extra(const Decl *d);

/// \param d A declaration (must not be NULL).
/// \return whether it is an object or a function that may have no definition in the program, its
///   address null then (Clang's isWeak()): its latest declaration has, or inherits, `weak`,
///   `weakref`, or `weak_import` while \p d, or of a function any declaration, is no definition.
bool Decl_isWeak(const Decl *d);

/// \param d A declaration (must not be NULL).
/// \param alloc The compilation's arena, where it is made if \p d has none yet (must not be
///   NULL).
/// \return the data of its rarely used attributes (Decl::extra), to change.
DeclExtra *Decl_extraForWrite(Decl *d, BumpAlloc *alloc);

/// \param d A DECL_ENUM_CONST declaration (must not be NULL).
/// \param tt The compilation's types (must not be NULL).
/// \param out Receives its value, of its type (must not be NULL).
void Decl_enumValue(const Decl *d, TypeTable *tt, ConstValue *out);

/// Give an enumeration constant its type and value.
///
/// \param d A DECL_ENUM_CONST declaration (must not be NULL).
/// \param tt The compilation's types (must not be NULL).
/// \param type Its type, an integer type.
/// \param value Its value, taken in the width of \p type (see ConstValue_initInt()).
void Decl_setEnumValue(Decl *d, TypeTable *tt, QualType type, Int128 value);

/// \param d A DECL_VAR or DECL_FUNCTION declaration (must not be NULL).
/// \return the definitions of its entity, kept on its first declaration.
static inline DeclDefs *Decl_defs(const Decl *d) {
  Decl *first = d->first;
  assert((first->kind == DECL_VAR || first->kind == DECL_FUNCTION) && "not an object or function");
  return first->kind == DECL_VAR ? &first->u.var.defs : &first->u.function.defs;
}

/// \param d A DECL_VAR or DECL_FUNCTION declaration (must not be NULL).
/// \return the linkage of its entity: that of the latest declaration. An earlier one may have
///   another: a `static` function may follow a GNU89 inline definition, with external linkage, and
///   has internal linkage, as in GCC (C11 6.2.2p3).
static inline Linkage Decl_entityLinkage(const Decl *d) {
  const Decl *newest = Decl_defs(d)->newest;
  return (Linkage)(newest ? newest : d->first)->linkage;
}

/// \param d A DECL_VAR or DECL_FUNCTION declaration (must not be NULL).
/// \return the latest definition (DEF_FULL) of its entity, an invalid one included; NULL for none.
///   A GNU89 inline definition before a `static` declaration is not one: calls of the function that
///   the `static` one declares do not mean that body.
static inline Decl *Decl_entityDefinition(const Decl *d) {
  Decl *last = Decl_defs(d)->last;
  return last && (Linkage)last->linkage == Decl_entityLinkage(d) ? last : NULL;
}

/// \param d A declaration (must not be NULL).
/// \return whether it is a function definition with an identifier list (C11 6.9.1p6): its type is
///   the prototype made of the promoted types of its parameters, or after an earlier prototype
///   the composite type (`int (float, char)` after `int f(float, char);`: the parameters' own
///   types). So what a call passes is in the type of the declaration, for both, not in the types of
///   \c params. An argument for a parameter arrives with the type that this one has in the type of
///   the declaration, the promoted one if no earlier prototype says otherwise (a `float` as a
///   `double`, a `char` as an `int`), and is converted to the parameter's own type at the entry to
///   the function (6.9.1p10). No node says so: whoever generates code compares the two types.
///   Whether the type of the function has that prototype for the program is another matter: see
///   Decl_isUnprototyped().
static inline bool Decl_hasIdentifierList(const Decl *d) {
  return d->kind == DECL_FUNCTION && !d->u.function.hasPrototype && d->u.function.paramCount;
}

/// \param d A declaration (must not be NULL).
/// \return whether it declares a function whose parameters are known from the identifier list of a
///   definition alone, this declaration or an earlier one. That gives the function no prototype
///   (C11 6.7.6.3p14, 6.9.1p7), so the type of a reference to it has none, though that of the
///   declaration has the promoted types, for the comparison with later prototypes (6.7.6.3p15) and
///   for what calls pass. A prototype declared before the definition is part of the composite type
///   (6.2.7p3) and stays. Clang differs in both: for it the definition hides an earlier prototype,
///   and after the definition a declaration with `()` has a prototype.
static inline bool Decl_isUnprototyped(const Decl *d) {
  return d->kind == DECL_FUNCTION && d->u.function.prototypeOrigin == PROTOTYPE_LISTED;
}

/// Record \p d among the definitions of its entity (see DeclDefs) as what it is now: a
/// definition, a tentative definition, or neither; and whether it is `inline`.
///
/// \param d A DECL_VAR or DECL_FUNCTION declaration linked to the earlier declarations of its
///   entity, if any (must not be NULL).
static inline void Decl_recordDefinition(Decl *d) {
  DeclDefs *defs = Decl_defs(d);
  defs->anyInline = defs->anyInline || d->isInline;
  if (d->definition == DEF_FULL) {
    defs->last = d;
    if (!d->invalid)
      defs->lastValid = d;
  } else if (d->definition == DEF_TENTATIVE) {
    defs->lastTentative = d;
  }
}

#endif // DECL_H
