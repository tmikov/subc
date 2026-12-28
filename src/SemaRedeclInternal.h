#ifndef SEMAREDECLINTERNAL_H
#define SEMAREDECLINTERNAL_H

/// \file SemaRedeclInternal.h
/// What the files of the redeclarations share: SemaRedecl.c (declarations in their
/// scopes, objects, typedef names, and what every redeclaration does) and SemaRedeclFunction.c
/// (functions and overload sets). Not part of sema's interface; named `Sema_*` as it is (see
/// Sema.h).

#include "Sema.h"

/// Report the note Clang attaches to an error about a redeclaration, at the earlier
/// declaration's name: `previous definition is here` or `previous declaration is here`; for a
/// function sema declared where it was called, `previous implicit declaration is here`, or for a
/// builtin `'f' is a builtin with type 'T'` (unless \p asDefinition). A built-in typedef has no
/// location and gets none, as in Clang.
///
/// \param s The state.
/// \param old The earlier declaration.
/// \param asDefinition Whether to say `definition`.
void Sema_noteEarlierDecl(Sema *s, const Decl *old, bool asDefinition);

/// Report the usual note at an earlier declaration (Clang's getNoteDiagForInvalidRedeclaration):
/// `definition` if it is a definition or a tentative definition. An object without `extern` is
/// called one also if an error left nothing of its initializer, or it is a redefinition, although
/// it is no definition then (DEF_NONE).
///
/// \param s The state.
/// \param old The earlier declaration.
void Sema_notePreviousDecl(Sema *s, const Decl *old);

/// Report an error at \p d's name, naming \p d.
///
/// \param s The state.
/// \param d The declaration.
/// \param format A format with one `%s`, which receives the name.
void Sema_errorNamed(Sema *s, const Decl *d, const char *format);

/// Report a declaration of a name that an earlier one gives to something else: `redefinition of 'x'
/// as different kind of symbol`, with its note at the earlier one; a builtin that Clang declares
/// where the new one is, just before it, has a note of its own there too.
///
/// \param s The state.
/// \param d The new declaration.
/// \param old The earlier one.
void Sema_errorOtherKind(Sema *s, const Decl *d, const Decl *old);

/// \param fn A declaration.
/// \return whether it is a function whose body is, or would be, a GNU89 inline definition (Clang's
///   canRedefineFunction()): `extern` and `inline` written on it, and the `gnu_inline` attribute;
///   such a body is not an external definition, and another definition, even a `static` one, may
///   follow it.
bool Sema_isGnuInlineDefinition(const Decl *fn);

/// Keep \p d, which is invalid or conflicts with an earlier declaration, marked invalid: out of
/// sight if the current scope has a declaration of its name, else visible, as in Clang.
///
/// \param s The state.
/// \param d The declaration.
void Sema_keepConflicting(Sema *s, Decl *d);

/// Make \p d the visible declaration of its name in the current scope, and record whether the name
/// is an overload set there (Decl::overloadSet).
///
/// \param s The state.
/// \param d The declaration.
void Sema_makeVisible(Sema *s, Decl *d);

/// Link \p d to \p old, whose redeclaration it is, give it the composite type \p type,
/// \p old's linkage (but internal to a `static` function, which may follow a GNU89 inline
/// definition) and the attributes it inherits, make it the visible declaration, and
/// report a second definition, unless the earlier one is a GNU89 inline definition.
///
/// \param s The state.
/// \param d The new declaration.
/// \param old The declaration of the same entity found for it, visible or not.
/// \param type The type to give \p d.
void Sema_linkRedeclaration(Sema *s, Decl *d, Decl *old, QualType type);

/// Merge the attributes of a redeclaration as Clang's mergeDeclAttributes() does: those that \p d
/// adds after the definition of its entity are dropped, with the warning `attribute declaration
/// must precede definition` (`_Alignas` with an error at the definition); then an asm label that
/// differs from the earlier one's, `conflicting asm label` at the name, with the note `previous
/// declaration is here` at the earlier label; the new one keeps its own.
///
/// \param s The state.
/// \param d The new declaration.
/// \param old The visible declaration of its entity.
void Sema_mergeAttrs(Sema *s, Decl *d, const Decl *old);

/// Redeclare a function (Clang's MergeFunctionDecl, for C).
///
/// \param s The state.
/// \param d The new declaration.
/// \param old The declaration found for it, of the same function, visible or not.
/// \param merge Whether \p old was visible, so that its type is taken over (C11 6.2.7p4).
void Sema_redeclareFunction(Sema *s, Decl *d, Decl *old, bool merge);

/// Merge the type of a definition with an identifier list with that of an earlier prototype it is
/// not compatible with, as Clang's MergeFunctionDecl() does (a GNU extension: C11 6.7.6.3p15
/// compares the promoted types): the return types are compatible, the parameters are as many, and
/// each one's promoted type, or its own but for the qualifiers at every level (see
/// QualType_compatibleButQualifiers()), is compatible with the prototype's. Each parameter of
/// which only its own type is gives the warning `promoted type 'double' of K&R function parameter
/// is not compatible with the parameter type 'float' declared in a previous prototype` at it, with
/// the note `previous declaration is here` at the prototype's parameter. The merged type has the
/// parameters' own types, and is variadic if the prototype is.
///
/// \param s The state.
/// \param d The definition.
/// \param old The declaration with the prototype; NULL for a builtin, which gets no note.
/// \param oldType Its type.
/// \param type Receives the merged type.
/// \return false, with nothing reported, if the types do not match in this way either, or \p d is
///   no such definition.
bool Sema_mergeListedParams(
    Sema *s,
    const Decl *d,
    const Decl *old,
    QualType oldType,
    QualType *type);

/// Declare a function of a name that is an overload set, or that has the `overloadable`
/// attribute (Clang's CheckOverload() in C): it redeclares the function of the set that it is
/// one overload with (either has no prototype, or their parameters are the same, whatever the
/// return types; the latest such declaration), as any function redeclares another; otherwise it is
/// a new function of the set, visible beside the others, and without the attribute itself, when
/// another function of the set lacks it too, Clang's `at most one overload for a given name may
/// lack the 'overloadable' attribute` with the note `previous unmarked overload of function is
/// here`, after which it has the attribute. An overload set is what one scope declares. A function
/// that is none of the set is, last, compared with the one of a closed block (Ident::linked).
///
/// \param s The state.
/// \param d The new function.
/// \param head The declaration found for it, a function: the visible one of the scope it is in, or
///   that of a closed block.
/// \param merge Whether \p head was visible (see Sema_redeclareFunction()).
void Sema_declareOverload(Sema *s, Decl *d, Decl *head, bool merge);

/// \param a A function type.
/// \param b Another.
/// \return whether two functions of these types are one overload (Clang's IsOverload(), false,
///   in C): either has no prototype, or their parameters are the same in number and types and
///   both or neither are variadic. The return types do not count.
bool Sema_isSameOverload(QualType a, QualType b);

#endif // SEMAREDECLINTERNAL_H
