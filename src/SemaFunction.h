#ifndef SEMAFUNCTION_H
#define SEMAFUNCTION_H

/// \file SemaFunction.h
/// The checks of the declarations of functions that SemaDecl.c makes (SemaFunction.c): those of
/// `main`, of the parameters of a function definition and of what its body has. Not part of sema's
/// interface; named `Sema_*` as it is (see Sema.h).

#include "Sema.h"

/// \param id The name of a function or an object at file scope.
/// \return whether it is `main`.
bool Sema_isMain(const Ident *id);

/// The checks of Clang's CheckMain() in C, in its order: on the specifiers, `static` (a warning),
/// `inline` (an error), `_Noreturn` (an extension warning on by default, with a note); a return
/// type other than `int` (`'main' must return 'int'` where the type specifiers start); for a
/// prototype, `...` (the extension `'main' is not allowed to be declared variadic`), more than 3
/// parameters (4 on the macOS targets: `too many parameters (N) for 'main': must be 0, 2, or 3`),
/// each of the first 3 (or 4) of another type than `int`, `char **`, `char **`, `char **` (`first
/// parameter of 'main' (argument count) must be of type 'int'`, ...), and one parameter alone
/// (the warning `only one parameter on 'main' declaration`, unless an error came before), all at
/// the name. Each error makes the declaration invalid.
///
/// \param s The state.
/// \param ds The specifiers.
/// \param d The declarator.
/// \param type The type of the function.
/// \return false after an error.
bool Sema_checkMain(Sema *s, const DeclSpec *ds, const Declarator *d, QualType type);

/// Check the parameters of a function definition as Clang's CheckParmsForFunctionDef() does,
/// each in turn: a valid one of incomplete type is `variable has incomplete type 'T'` with the
/// note of Sema_noteIncompleteType(), and becomes invalid (C11 6.9.1p7); one without a name is
/// the C23 extension `omitting the parameter name in a function definition is a C23 extension`
/// (C11 6.9.1p5); one whose type has a `[*]` bound the error `variable length array must be bound
/// in function definition`; all where its name is or would be.
///
/// \param s The state.
/// \param fn The function derivation of the definition's declarator.
void Sema_checkDefinitionParams(Sema *s, const DeclChunk *fn);

/// Clang's warning about an object that is not constant, `static` in the body of an inline
/// definition (C11 6.7.4p7), which each translation unit has a copy of: `non-constant static local
/// variable in inline function may be different in different files` at its `static`, with the note
/// `use 'static' to give inline function 'f' internal linkage` at the first declaration of the
/// function, unless a storage class is written on it. Nothing in the body of another function.
///
/// \param s The state, in a function body.
/// \param loc The `static`.
void Sema_warnStaticInInline(Sema *s, SMLoc loc);

/// Clang's note `use 'static' to give inline function 'f' internal linkage` at the first
/// declaration of the function whose body is being parsed, unless a storage class is written on one
/// of its declarations.
///
/// \param s The state, in the body of an inline function with external linkage.
void Sema_noteUseStatic(Sema *s);

/// Mark an object or a function as used (Decl::used). A function that has no definition when it is
/// first used, and must have one in this translation unit, is recorded with the place of the use
/// for Sema_reportUndefined() (SemaUse.c). The first use after a `static` declaration that gave the
/// function internal linkage counts as the first one.
///
/// \param s The state.
/// \param d A declaration of it.
/// \param loc Where it is used.
void Sema_markUsed(Sema *s, Decl *d, SMLoc loc);

/// Before a function is merged with its earlier declarations: one that is used and becomes `inline`
/// must have a definition; one that becomes `gnu_inline` need not (SemaUse.c).
///
/// \param s The state.
/// \param d The new declaration, not linked yet.
/// \param old The earlier one.
void Sema_redeclareUsed(Sema *s, const Decl *d, const Decl *old);

/// At the end of a translation unit without an error: each function that is used, must be defined
/// in it and is not, in the order of their first uses: `function 'g' has internal linkage but is
/// not defined` or `inline function 'g' is not defined`, at its first declaration, with the note
/// `used here` (SemaUse.c). Not a builtin.
///
/// \param s The state.
void Sema_reportUndefined(Sema *s);

#endif // SEMAFUNCTION_H
