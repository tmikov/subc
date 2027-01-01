#ifndef SEMAAVAILABILITY_H
#define SEMAAVAILABILITY_H

/// \file SemaAvailability.h
/// The uses of declarations with the attribute `deprecated` or `unavailable`: Clang 18's warning
/// `'f' is deprecated` and its error `'f' is unavailable`, each with the note that says where the
/// attribute is.
///
/// Nothing is said of the use of a deprecated declaration in one that is deprecated or unavailable
/// itself, nor of that of an unavailable one in one that is unavailable. So what a declaration uses
/// in its specifiers, in its declarator and in its initializer waits until the declaration is made
/// and its attributes are known (Clang's delayed diagnostics). The parser says where these parts
/// are: a DeclUses for each declaration, opened before its specifiers.
///
///     DeclUses uses = Sema_openDeclUses(s);
///     ...                                     // the specifiers
///     Sema_startDeclaratorUses(s, &uses);     // before the first declarator
///     ...                                     // each declarator, its initializer; it is declared
///     Sema_giveDeclUses(s, &uses, decl);
///     Sema_closeDeclUses(s, &uses);
///
/// The uses that wait are a stack in the state (Sema::uses_), one buffer for the whole compilation.
/// A DeclUses gives back what is on it above its start, after an error too.

#include "Sema.h"

/// The uses that wait for a declaration. All fields are private.
typedef struct DeclUses {
  /// Where those of its specifiers start in Sema::uses_, in bytes.
  size_t start_;
  /// Where those of its declarators start.
  size_t declarator_;
  /// Sema::usesWait_ before it.
  bool waited_;
} DeclUses;

/// Report the use of a declaration with the attribute `deprecated` or `unavailable`; it waits if
/// the declaration it is in is being parsed. A typedef name without either is as the structure,
/// union or enumeration it stands for, an enumeration constant as its enumeration.
///
/// \param s The state.
/// \param d The declaration found by its name (must not be NULL).
/// \param loc Where it is used.
void Sema_checkAvailability(Sema *s, const Decl *d, SMLoc loc);

/// \param s The state.
/// \param type A type, looked at through typedef names.
/// \return the declaration of the structure, union or enumeration that it is, as Clang's
///   TagType::getDecl() gives it: the one that defines it, also while it does, else the first; NULL
///   for any other type.
Decl *Sema_tagOfType(const Sema *s, QualType type);

/// \param s The state.
/// \param d A declaration (must not be NULL).
/// \return whether Sema_checkAvailability() has something to say of a use of it.
bool Sema_isUseReported(const Sema *s, const Decl *d);

/// \param s The state.
/// \return whether the use of an unavailable declaration where the parser is is an error: not in
///   one that is unavailable itself, the object being initialized included. An initializer list
///   with such a use is kept there, which Clang loses: it looks at the innermost declaration alone,
///   and takes the list for one with an error, also in a structure or an enumeration in an
///   unavailable function. What needs its value or its size then has another one there, or none,
///   without a word.
bool Sema_isUnavailableRefused(Sema *s);

/// \param s The state.
/// \param d A declaration (must not be NULL).
/// \return whether Clang does not take it for the correction of a typo in an expression, as its use
///   is an error at once: one that waits for a declaration comes too late.
bool Sema_isCorrectionRefused(Sema *s, const Decl *d);

/// Start the specifiers of a declaration: from now on uses wait.
///
/// \param s The state.
/// \return what the other functions take, on the machine stack of the parser.
DeclUses Sema_openDeclUses(Sema *s);

/// Start the first declarator.
///
/// \param s The state.
/// \param uses The declaration's (must not be NULL).
void Sema_startDeclaratorUses(Sema *s, DeclUses *uses);

/// End a declarator, or a declaration without one: report what it uses, then what the specifiers
/// before it use, in the declaration they made. The first valid declaration of several takes the
/// uses of the specifiers. As in Clang nothing is said of what an invalid one uses until the next
/// valid one, which takes that too.
///
/// \param s The state.
/// \param uses The declaration's (must not be NULL).
/// \param d What was declared; NULL if nothing was.
void Sema_giveDeclUses(Sema *s, DeclUses *uses, const Decl *d);

/// Drop what was not given of a declarator, as Clang does between those of the members of a
/// structure or union.
///
/// \param s The state.
/// \param uses The declaration's (must not be NULL).
void Sema_dropDeclaratorUses(Sema *s, DeclUses *uses);

/// End a declaration: what was not given is dropped, and uses wait again if they did before it.
/// Another call changes nothing.
///
/// \param s The state.
/// \param uses The declaration's (must not be NULL).
void Sema_closeDeclUses(Sema *s, DeclUses *uses);

/// End the value of an enumeration constant, opened as a declaration: what it uses waits on for
/// the attributes after the enumeration (see Sema_giveEnumeratorUses()).
///
/// \param s The state.
/// \param uses The constant's (must not be NULL).
/// \param d The constant; NULL if it was dropped.
void Sema_keepEnumeratorUses(Sema *s, DeclUses *uses, const Decl *d);

/// Report what the values of the constants of an enumeration use, each use in its constant.
///
/// \param s The state, the enumeration still the innermost definition.
/// \param start Sema::uses_.used at its opening brace.
void Sema_giveEnumeratorUses(Sema *s, size_t start);

/// Let the uses of a record of diagnostics wait again, as items of the kind DIAG_ITEM_USE, a number
/// of times over, for what stands for other elements of a GNU range.
///
/// \param s The state.
/// \param record The record (must not be NULL).
/// \param times How many times.
void Sema_replayDeclUses(Sema *s, const DiagRecord *record, uint64_t times);

#endif // SEMAAVAILABILITY_H
