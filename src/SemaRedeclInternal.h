#ifndef SEMAREDECLINTERNAL_H
#define SEMAREDECLINTERNAL_H

/// \file SemaRedeclInternal.h
/// What the files of the redeclarations at file scope share: SemaRedecl.c (declarations in their
/// scopes, objects, typedef names, and what every redeclaration does) and SemaRedeclFunction.c
/// (functions and overload sets). Not part of sema's interface; named `Sema_*` as it is (see
/// Sema.h).

#include "Sema.h"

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

/// Keep \p d, which conflicts with an earlier declaration, invalid and out of sight.
///
/// \param s The state.
/// \param d The declaration.
void Sema_keepConflicting(Sema *s, Decl *d);

/// Make \p d the visible declaration of its name at file scope, and record whether the name is
/// an overload set there (Decl::overloadSet).
///
/// \param s The state.
/// \param d The declaration.
void Sema_makeVisible(Sema *s, Decl *d);

/// Link \p d to \p old, whose redeclaration it is, give it the composite type \p type,
/// \p old's linkage and the attributes it inherits, make it the visible declaration, and
/// report a second definition, unless the earlier one is a GNU89 inline definition.
///
/// \param s The state.
/// \param d The new declaration.
/// \param old The visible declaration of the same entity.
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
/// \param old The visible declaration of the same function.
void Sema_redeclareFunction(Sema *s, Decl *d, Decl *old);

/// Declare a function of a name that is an overload set, or that has the `overloadable`
/// attribute (Clang's CheckOverload() in C): it redeclares the function of the set that it is
/// one overload with (either has no prototype, or their parameters are the same, whatever the
/// return types; the latest such declaration), as any function redeclares another; otherwise it is
/// a new function of the set, visible beside the others, and without the attribute itself, when
/// another function of the set lacks it too, Clang's `at most one overload for a given name may
/// lack the 'overloadable' attribute` with the note `previous unmarked overload of function is
/// here`, after which it has the attribute.
///
/// \param s The state.
/// \param d The new function.
/// \param head The visible declaration of its name, a function.
void Sema_declareOverload(Sema *s, Decl *d, Decl *head);

#endif // SEMAREDECLINTERNAL_H
