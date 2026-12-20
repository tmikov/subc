#ifndef SEMA_H
#define SEMA_H

/// \file Sema.h
/// Sema - the semantic layer of the compiler proper.
///
/// The parser calls sema for every decision that needs the symbol table or the types. Sema owns
/// the scopes (see Scope.h) and the declarations, and reports its diagnostics, with Clang 18's
/// texts, through the SourceMgr.
///
/// At the start of a compilation sema declares at file scope, as Clang does, the implicit
/// typedefs `__builtin_va_list` (the target's, see TypeTable_vaList()), `__int128_t` and
/// `__uint128_t` (see TypeTable_int128Typedef()).

#include "Decl.h"
#include "IdentTable.h"
#include "Scope.h"
#include "SourceMgr.h"
#include "StringTable.h"
#include "Type.h"

#include <stdbool.h>

/// The semantic state of one compilation. The fields may be read; they are set by Sema_init().
typedef struct Sema {
  /// Receives the diagnostics.
  SourceMgr *sm;
  /// The compilation's types.
  TypeTable *types;
  /// The compilation's identifiers.
  IdentTable *idents;
  /// The strings of the identifiers.
  StringTable *strings;
  /// The compilation's arena: the declarations.
  BumpAlloc *alloc;
  /// The open scopes.
  Scopes scopes;
} Sema;

/// Open the file scope and declare the built-in typedefs in it.
///
/// \param s The state to initialize (must not be NULL).
/// \param sm Receives the diagnostics (must not be NULL).
/// \param types The compilation's types (must not be NULL).
/// \param idents The compilation's identifiers (must not be NULL).
/// \param strings The strings of \p idents (must not be NULL).
/// \param alloc The compilation's arena (must not be NULL).
/// All of them must outlive the state.
void Sema_init(
    Sema *s,
    SourceMgr *sm,
    TypeTable *types,
    IdentTable *idents,
    StringTable *strings,
    BumpAlloc *alloc);

/// Close every scope, so that no identifier leads to a declaration any more, and free the
/// state's own memory. The declarations stay valid as long as the arena.
///
/// \param s The state (must not be NULL).
void Sema_done(Sema *s);

/// Declare an object, a function, a typedef name or an enumeration constant at file scope, with
/// the rules of C11 6.2.2 (linkage), 6.2.7 (composite types) and 6.9 (definitions), and Clang's
/// diagnostics.
///
/// Before the call the declaration has its name, ranges, type (resolved), storage class as
/// written, attributes, parameters for a function, and DEF_FULL for a function with a body or an
/// object with an initializer. Sema sets DEF_TENTATIVE for an object without `extern` and
/// without an initializer, and the linkage: internal with `static`; for a redeclaration, that of
/// the earlier declaration; else external for an object or a function, none for the others.
///
/// When a declaration of the name is already visible at file scope (the head of its chain):
/// - of another kind: `redefinition of 'x' as different kind of symbol`; an enumeration
///   constant: `redefinition of enumerator 'x'`, or `redefinition of 'x'` after something else;
/// - typedef names: the underlying types must be the same (alignment aside, see
///   QualType_isSameIgnoringAlignment()), else `typedef redefinition with different types ('T1'
///   vs 'T2')`;
/// - objects: the types must be compatible (QualType_compatible()), else `redefinition` (for a
///   definition or a tentative definition) or `redeclaration of 'x' with a different type: 'T1'
///   vs 'T2'`; `static` after a declaration with external linkage is `static declaration of 'x'
///   follows non-static declaration`; neither `static` nor `extern` after a first declaration
///   with `static` is `non-static declaration of 'x' follows static declaration`;
///   `_Thread_local` on one but not the other is an error, but the two are linked;
/// - functions: after an invalid one, the new one is invalid, not linked and not made visible,
///   without a diagnostic; `static` after a declaration with external linkage is an error as for
///   objects; the types must be compatible, else `conflicting types for 'f'`; between one without
///   a parameter type list and one with parameters, Clang's warning comes first, at the one
///   without: `a function declaration without a prototype is deprecated in all versions of C and
///   is treated as a zero-parameter prototype in C23, conflicting with a previous declaration`
///   (`subsequent` when the one without is the earlier one; `definition` instead of
///   `declaration` only for the new one, when it is a definition), or, when the type of the one
///   without has parameters (an earlier one with a prototype gave them), `a function declaration
///   without a prototype is deprecated in all versions of C and is not supported in C23`; with
///   the note `conflicting prototype is here` at the one with, except when the one without is a
///   new definition.
///
/// Each error has the note `previous declaration is here` or `previous definition is here` (for
/// a definition or a tentative definition, a typedef name, an enumeration constant, and every
/// declaration of another kind) at the earlier declaration's name; no note for an implicit one.
/// A conflicting declaration is invalid, keeps its own type, is not linked and is not made
/// visible: the earlier one stays in force; it is kept among the file scope's declarations.
///
/// Otherwise the declaration is linked to the earlier one (Decl::prev, Decl::first), gets the
/// composite type (TypeTable_composite(), with the later type preferred for an object and the
/// earlier one for a function, as Clang merges them), and becomes the visible one. A second
/// definition (DEF_FULL) of the same entity is then `redefinition of 'x'`, with the note at the
/// earlier valid definition: it stays linked but is invalid, as in Clang.
///
/// A declaration already invalid when it comes is not checked against an earlier one; it is made
/// visible only if no declaration of its name is.
///
/// \param s The state, with only the file scope open (must not be NULL).
/// \param d A named DECL_VAR, DECL_FUNCTION, DECL_TYPEDEF or DECL_ENUM_CONST declaration, not yet
///   declared (must not be NULL).
/// \return false if \p d is dropped: an enumeration constant that redefines a name, which Clang
///   leaves out of its enumeration; it is then not recorded at all. true otherwise.
bool Sema_declare(Sema *s, Decl *d);

#endif // SEMA_H
