#ifndef SEMAATTRINTERNAL_H
#define SEMAATTRINTERNAL_H

/// \file SemaAttrInternal.h
/// What the files of the attributes share: SemaAttr.c (the attributes of declarations),
/// SemaAttrTag.c (those of structures, unions and enumerations, and `transparent_union`),
/// SemaAttrStmt.c (those of statements) and SemaAttrCheck.c (what any of them can be on, and the
/// number of their arguments). Not part of sema's interface; named `Sema_*` as it is (see
/// Sema.h).

#include "SemaAttr.h"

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

/// Act on one attribute of a declaration (see Sema_processDeclAttrs()).
///
/// \param s The state.
/// \param kind The kind of the declaration.
/// \param on What it is (see Sema_attrOn()).
/// \param ds Its specifiers.
/// \param a The attribute.
/// \param type The type of the declaration, replaced by `mode`.
/// \param out What the attributes give.
/// \param value Receives the alignment of `aligned`, 0 after an error.
/// \return whether Clang keeps the attribute on the declaration (see DeclExtra::attrs).
bool Sema_actOnAttr(
    Sema *s,
    DeclKind kind,
    unsigned on,
    const DeclSpec *ds,
    const Attr *a,
    QualType *type,
    DeclAttrs *out,
    unsigned *value);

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
