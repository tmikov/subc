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

#include <stdbool.h>
#include <stddef.h>

struct Attr;
struct Expr;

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
} DeclKind;

/// The name spaces of C11 6.2.3 whose names hang on the identifiers (the members of a structure
/// or union belong to it instead).
typedef enum NameSpace {
  /// Objects, functions, typedef names, enumeration constants.
  NS_ORDINARY,
  /// The tags of structures, unions and enumerations.
  NS_TAG,
  /// Labels.
  NS_LABEL,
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
  /// A definition: a function with its body, an object with an initializer.
  DEF_FULL,
} DefKind;

/// A declaration.
typedef struct Decl {
  /// The kind; selects the member of \c u.
  DeclKind kind;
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
  /// The storage-class specifiers written (SC_*).
  unsigned storage;
  /// The linkage, decided by sema (see Sema_declare()).
  Linkage linkage;
  /// Whether it is a definition. The parser sets DEF_FULL for a function with a body and an
  /// object with an initializer; sema sets DEF_TENTATIVE (see Sema_declare()).
  DefKind definition;
  /// Whether it is invalid: a diagnosed error made it so. It is kept, with the type it was given.
  bool invalid;
  /// Whether sema made it itself (the built-in typedefs), with no location.
  bool implicit;
  /// 0, or the value of `_Alignas`; the largest of several.
  unsigned alignAs;
  /// Whether it has `_Alignas`, written on it (even `_Alignas(0)`, the natural alignment) or
  /// inherited from an earlier declaration of the same object (see Sema_declare()).
  bool hasAlignAs;
  /// Whether `_Alignas` is written on it.
  bool ownAlignAs;
  /// Where the `_Alignas` that sema refers to is: the last one written on it, or the earlier
  /// declaration's whose alignment it inherits.
  SMLoc alignAsLoc;
  /// 0, or the N of the `aligned(N)` attributes, combined as the declaration's kind wants (see
  /// TypeTable_typeAligned() and TypeTable_objectAlign()).
  unsigned alignedAttr;
  /// Whether it has the `packed` attribute.
  bool packed;
  /// Whether it has `_Noreturn` or the `noreturn` attribute.
  bool noreturn;
  /// Whether it has the `inline` specifier.
  bool isInline;
  /// Whether it has the `deprecated` attribute: Clang warns where the name is used.
  bool deprecated;
  /// The message of the `deprecated` attribute, in the compilation's arena; {NULL, 0} for none.
  StringRef deprecatedMessage;
  /// The asm label (`__asm__("name")`), in the compilation's arena, written on it or inherited
  /// from an earlier declaration of the same entity; {NULL, 0} for none.
  StringRef asmLabel;
  /// The string literal of \c asmLabel.
  SMLoc asmLabelLoc;
  /// Whether \c asmLabel is written on it.
  bool ownAsmLabel;
  /// Whether a function has the `gnu_inline` attribute (written on an `inline` declaration, or
  /// inherited): with `extern` and `inline` written on a definition, the body is not an
  /// external definition (GNU89), and another definition may follow it.
  bool gnuInline;
  /// Whether a function has the `overloadable` attribute, written or given by sema (Clang's
  /// implicit one): it is one of an overload set whose members differ in their parameters.
  bool overloadable;
  /// Whether sema gave it \c overloadable, which is not written on it.
  bool implicitOverloadable;
  /// Whether it has the `unused` attribute.
  bool unused;
  /// Whether it has the `may_alias` attribute.
  bool mayAlias;
  /// Whether a typedef of a union has the `transparent_union` attribute.
  bool transparentUnion;
  /// Whether a structure or union, once complete, has a flexible array member or a member of a
  /// type that has one (Clang's hasFlexibleArrayMember()); set on the first declaration of its
  /// tag, the one its type leads to (see TagType_decl()).
  bool hasFlexibleArray;
  /// The attributes written on it that Clang keeps on a declaration (`_Alignas`, `aligned`,
  /// `deprecated`, `unused`, `may_alias`, `gnu_inline`, `mode`, and those subc drops that Clang
  /// keeps on a function or an object, see ATTR_FLAG_KEPT_FUNCTION), in the order sema took them,
  /// in the compilation's arena; NULL if none. A redeclaration after a definition reports
  /// those the definition does not have.
  const struct Attr *const *attrs;
  /// The number of \c attrs.
  size_t attrCount;
  /// The previous declaration of the same entity, to which sema linked this one; NULL for the
  /// first one, and for a redeclaration sema did not link because it conflicts.
  struct Decl *prev;
  /// The first declaration of the same entity: this one if \c prev is NULL, else prev->first.
  struct Decl *first;
  /// The declaration of the same name in the same name space that this one hides while it is
  /// visible (an outer one, or an earlier one of the same scope); set by Scope_declare().
  struct Decl *shadowed;
  /// The name space Scope_declare() made it visible in. Private to Scope.
  NameSpace ns_;
  /// The depth of the scope Scope_declare() made it visible in, from 1 for the file scope; 0 if
  /// it has not been made visible. Private to Scope.
  unsigned scopeDepth_;
  /// What the kind needs.
  union {
    /// DECL_VAR.
    struct {
      /// The initializer, or NULL.
      struct Expr *init;
    } var;
    /// DECL_FUNCTION.
    struct {
      /// The parameters as declared (DECL_PARAM), in the compilation's arena; NULL if there are
      /// none.
      struct Decl **params;
      /// The number of parameters.
      size_t paramCount;
      /// Whether this declaration has a parameter type list. Its type may still have a
      /// prototype without it, from an earlier declaration (see Sema_declare()).
      bool hasPrototype;
    } function;
    /// DECL_PARAM.
    struct {
      /// The type as written, before the adjustment of Decl_setParamType(): `int[4]` for
      /// `int a[const static 4]`.
      QualType writtenType;
      /// Whether `static` is written in the brackets of an array.
      bool bracketStatic;
      /// The expression of the bound of an array as written, or NULL.
      struct Expr *bound;
    } param;
    /// DECL_ENUM_CONST.
    struct {
      /// The value, of the constant's type.
      ConstValue value;
    } enumConst;
    /// DECL_STATIC_ASSERT.
    struct {
      /// The condition.
      struct Expr *cond;
    } staticAssert;
  } u;
} Decl;

/// Allocate a declaration in \p alloc, every field zero but those given, \c first (the new
/// declaration itself) and, for a typedef, \c storage (SC_TYPEDEF).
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

/// Give a function declaration its parameters and say whether it has a parameter type list.
///
/// \param fn A DECL_FUNCTION declaration (must not be NULL).
/// \param alloc The compilation's arena, where the array is copied (must not be NULL).
/// \param params The parameters, DECL_PARAM declarations; may be NULL if \p count is 0.
/// \param count The number of parameters.
/// \param hasPrototype Whether the declarator has a parameter type list (`f(void)`, `f(int)`),
///   rather than `f()`.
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
/// \param bracketStatic Whether `static` is written in the brackets of an array.
/// \param bound The expression of the bound of an array, or NULL.
void Decl_setParamType(
    Decl *param,
    TypeTable *tt,
    QualType written,
    unsigned bracketQuals,
    bool bracketStatic,
    struct Expr *bound);

/// \param d A named declaration (must not be NULL).
/// \return its name, NUL-terminated.
const char *Decl_name(const Decl *d);

#endif // DECL_H
