#ifndef SEMAFUNCTION_H
#define SEMAFUNCTION_H

/// \file SemaFunction.h
/// The checks of the declarations of functions that SemaDecl.c makes (SemaFunction.c): those of
/// `main` and of the parameters of a function definition. Not part of sema's interface; named
/// `Sema_*` as it is (see Sema.h).

#include "Sema.h"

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

#endif // SEMAFUNCTION_H
