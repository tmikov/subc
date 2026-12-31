#ifndef SEMAATTRINTERNAL_H
#define SEMAATTRINTERNAL_H

/// \file SemaAttrInternal.h
/// What the files of the attributes share: SemaAttr.c (the attributes of declarations),
/// SemaAttrEntity.c (those that say how an object or a function is linked, called or generated),
/// SemaAttrCall.c (those that say which arguments a call must have),
/// SemaAttrTag.c (those of structures, unions and enumerations, and `transparent_union`),
/// SemaAttrStmt.c (those of statements) and SemaAttrCheck.c (what any of them can be on, and the
/// number of their arguments). Not part of sema's interface; named `Sema_*` as it is (see
/// Sema.h).

#include "SemaAttr.h"

/// \param s The state.
/// \param a An attribute.
/// \return whether the attribute exists on the target, for a declaration or a statement that takes
///   it itself. Clang looks at that only then: a type takes `nocf_check` on every target.
bool Sema_isKnownAttr(const Sema *s, const Attr *a);

/// Check an attribute of a declaration as Clang does before what is particular to it, in its order:
/// - an unknown one is `unknown attribute 'x' ignored`, one of another language (ATTR_IGNORE)
///   `'x' attribute ignored`;
/// - one that is only for statements is the error `'x' attribute cannot be applied to a
///   declaration`;
/// - one that cannot be on the declaration (see AttrSubjects) is `'x' attribute only applies to
///   ...`, an error or a warning;
/// - the number of its arguments (see Sema_checkAttrArgCount()).
///
/// \param s The state.
/// \param a The attribute, with a name.
/// \param on What the declaration is (see Sema_attrOn()).
/// \return whether the attribute stays.
bool Sema_checkAttr(Sema *s, const Attr *a, unsigned on);

/// Check the number of arguments of an attribute, with the errors of Clang: `'x' attribute takes
/// no arguments`, `takes one argument`, `requires exactly N arguments`, `takes at least N
/// arguments`, `takes no more than N arguments`.
///
/// \param s The state.
/// \param a The attribute, one of the table.
/// \return whether it is right, or not known (see ATTR_FLAG_SKIP_ARGS).
bool Sema_checkAttrArgCount(Sema *s, const Attr *a);

/// Report an attribute without effect where it is written: \p format at it, with its name for
/// the first `%s`.
///
/// \param s The state.
/// \param a The attribute.
/// \param format The text.
void Sema_warnIgnoredAttr(Sema *s, const Attr *a, const char *format);

/// The declaration an attribute is on, which is not made yet (see Sema_actOnAttr()).
typedef struct AttrOwner {
  /// Its kind.
  DeclKind kind;
  /// What it is (see Sema_attrOn()).
  unsigned on;
  /// Its specifiers; NULL for a tag.
  const DeclSpec *ds;
  /// Its declarator; NULL for a tag.
  const Declarator *d;
  /// Its type, which `mode` replaces.
  QualType *type;
} AttrOwner;

/// Act on one attribute of a declaration (see Sema_processDeclAttrs()).
///
/// \param s The state.
/// \param owner The declaration.
/// \param a The attribute.
/// \param out What the attributes give.
/// \param value Receives the alignment of `aligned`, 0 after an error.
/// \return whether Clang keeps the attribute on the declaration (see DeclExtra::attrs).
bool Sema_actOnAttr(
    Sema *s,
    const AttrOwner *owner,
    const Attr *a,
    DeclAttrs *out,
    unsigned *value);

/// Act on an attribute of an object or a function that says how it is linked, called or generated
/// (SemaAttrEntity.c), once Sema_checkAttr() has let it pass:
/// - `cleanup(f)`: `f` must be a function (`'cleanup' argument is not a function`, `'cleanup'
///   argument 'f' is not a function`) of one parameter (`'cleanup' function 'f' must take 1
///   parameter`) that takes the address of the object without a diagnostic (`'cleanup' function 'f'
///   parameter has type 'T' which is incompatible with type 'U'`); each of several is checked, the
///   first that passes counts;
/// - `section("name")`: on macOS the name must have the form of Mach-O (`argument to 'section'
///   attribute is not valid for this target: ...`); one that differs from an earlier one of the
///   declaration is `section does not match previous declaration`, and is dropped;
/// - `alias("name")` and `ifunc("name")`: not on a definition (`definition 'f' cannot also be an
///   alias`), and no `alias` on macOS (`aliases are not supported on darwin`);
/// - `weakref`: not in a block (`weakref declaration of 'f' must be in a global context`);
/// - `tls_model("model")`: one of the four models;
/// - `warn_unused_result`: not on a function that returns `void`;
/// - `nomerge` on an object: only on a pointer to a function;
/// - `returns_nonnull` and the others of ATTR_POINTER_RESULT: only on a function that returns a
///   pointer;
/// - `nonnull(N, ...)`: integer constants (`'nonnull' attribute requires parameter 1 to be an
///   integer constant`), each the number of a parameter (`'nonnull' attribute parameter 1 is out of
///   bounds`) that is a pointer (`'nonnull' attribute only applies to pointer arguments`; one that
///   is not is left out); `nonnull attribute applied to function with no pointer arguments`; of a
///   parameter it is for its own calls, `'nonnull' attribute when used on parameters takes no
///   arguments` if it is not a function;
/// - `sentinel(N, M)`: integer constants, `'sentinel' parameter 1 less than zero`, `'sentinel'
///   parameter 2 not 0 or 1`; only on a variadic function or a pointer to one;
/// - `pure`, `const`, `weak`, `naked`, `used`: what they need of the merged declaration is
///   checked by Sema_checkMergedAttrs().
///
/// \param s The state.
/// \param owner The declaration.
/// \param a The attribute.
/// \param out What the attributes give.
/// \return whether Clang keeps the attribute on the declaration.
bool Sema_actOnEntityAttr(Sema *s, const AttrOwner *owner, const Attr *a, DeclAttrs *out);

/// \param type A type.
/// \return the function type it is, or that it points to; {NULL, 0} for any other type (Clang's
///   Decl::getFunctionType()).
QualType Sema_functionTypeOf(QualType type);

/// \param type The type of a parameter or of the result of a function.
/// \return whether `nonnull` and `returns_nonnull` may be said of it: a pointer, or a transparent
///   union with a member that is one (Clang's isValidPointerAttrType()).
bool Sema_isNonNullType(QualType type);

/// Act on `nonnull` and `sentinel` (SemaAttrCall.c), as Sema_actOnEntityAttr() says.
///
/// \param s The state.
/// \param owner The declaration.
/// \param a The attribute.
/// \param out What the attributes give.
/// \return whether Clang keeps the attribute on the declaration.
bool Sema_actOnCallAttr(Sema *s, const AttrOwner *owner, const Attr *a, DeclAttrs *out);

/// \param s The state.
/// \param a An attribute that a declaration keeps.
/// \return \p a, or for `nonnull` and `sentinel`, whose values sema has taken, a copy that does not
///   lead to the expressions of its arguments, which are gone before the declaration.
const Attr *Sema_withoutArgExprs(Sema *s, const Attr *a);

/// What Clang checks at the end of each list of attributes: a `weakref` without the name of its
/// target, there or in an `alias`, is `weakref declaration of 'f' must also have an alias
/// attribute` at the first attribute of the list that is not one of function types, and is dropped.
///
/// \param s The state.
/// \param owner The declaration.
/// \param first That attribute of the list.
/// \param out What the attributes give so far.
void Sema_finishAttrList(Sema *s, const AttrOwner *owner, const Attr *first, DeclAttrs *out);

/// `transparent_union` on a typedef of a union, as Clang's handleTransparentUnionAttr() takes
/// it: on a union not defined, `transparent_union attribute can only be applied to a union
/// definition; attribute ignored`; else the union is checked (see Sema_checkTransparentUnion())
/// and becomes transparent.
///
/// \param s The state.
/// \param a The attribute.
/// \param type The union type.
/// \return whether the union is transparent.
bool Sema_typedefTransparentUnion(Sema *s, const Attr *a, QualType type);

#endif // SEMAATTRINTERNAL_H
