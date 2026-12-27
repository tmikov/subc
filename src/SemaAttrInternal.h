#ifndef SEMAATTRINTERNAL_H
#define SEMAATTRINTERNAL_H

/// \file SemaAttrInternal.h
/// What the files of the attributes share: SemaAttr.c (the attributes of declarations) and
/// SemaAttrTag.c (those of structures, unions and enumerations, and `transparent_union`). Not part
/// of sema's interface; named `Sema_*` as it is (see Sema.h).

#include "SemaAttr.h"

/// Report `'x' attribute takes no arguments` if \p a has any.
///
/// \param s The state.
/// \param a The attribute.
/// \return whether it has none.
bool Sema_checkNoAttrArguments(Sema *s, const Attr *a);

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
/// \param ds Its specifiers.
/// \param isInline Whether `inline` is written on it.
/// \param a The attribute.
/// \param type The type of the declaration, replaced by `mode`.
/// \param out What the attributes give.
/// \param value Receives the alignment of `aligned`, 0 after an error.
/// \return whether Clang keeps the attribute on the declaration (see DeclExtra::attrs).
bool Sema_actOnAttr(
    Sema *s,
    DeclKind kind,
    const DeclSpec *ds,
    bool isInline,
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
