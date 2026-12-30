#ifndef SCOPE_H
#define SCOPE_H

/// \file Scope.h
/// Scope - the scopes of C11 6.2.1 and the declarations visible in them.
///
/// Declarations hang on the identifiers: each Ident heads a chain per name space (Ident::ordinary,
/// Ident::tag) whose first declaration is the innermost visible one, so a lookup is one load.
/// Labels, which a whole function sees, are in no scope of these (see Ident::label). The scopes
/// form a stack. Declaring a name in the current scope pushes the declaration on its identifier's
/// chain (Decl::shadowed leads to the one it hides) and records it in the scope; leaving the scope
/// takes off the chains what it recorded, which makes the outer declarations visible again. A
/// redeclaration in the same scope is found at the head of the chain (Scope_lookupCurrent()).
///
/// The file scope also keeps every declaration made in it, in order, the hidden ones included
/// (see Scope_recordHidden()).

#include "Decl.h"
#include "GrowableBuffer.h"
#include "IdentTable.h"
#include "VoidVector.h"

#include <stddef.h>

/// The kind of a scope (C11 6.2.1p2).
typedef enum ScopeKind {
  /// The file scope, the outermost one.
  SCOPE_FILE,
  /// A block (C11 6.8.2), that of a function body with the parameters of the definition.
  SCOPE_BLOCK,
  /// A selection or iteration statement, or the statement in one (C11 6.8.4p3, 6.8.5p5), which are
  /// blocks of the standard without being written `{ }`.
  SCOPE_CONTROL,
  /// The parameters of the function that a declaration declares, before the body of a definition.
  SCOPE_PROTOTYPE,
  /// The parameters of a function type that is only a part of the declared type or of a type name:
  /// those of `typedef void F(int);`, `int (*p)(int);`, of a parameter, or in `(void (*)(int))q`.
  SCOPE_TYPE_PROTOTYPE,
  /// The declaration list of a definition with an identifier list (C11 6.9.1p6).
  SCOPE_DECLARATION_LIST,
} ScopeKind;

/// One open scope. All fields are private.
typedef struct ScopeFrame {
  /// The kind.
  ScopeKind kind_;
  /// The index in Scopes::visible_ of the first declaration the scope made visible.
  size_t start_;
} ScopeFrame;

/// A tag declared at file scope, but in a scope of its own that is not that of a function's
/// parameters (see Scope_listTag()).
typedef struct ListedTag {
  /// The declaration.
  Decl *decl;
  /// The number of declarations of the file scope made before it (see Scope_fileDecl()).
  size_t fileDeclsBefore;
} ListedTag;

/// The stack of open scopes of one compilation. All fields are private.
typedef struct Scopes {
  /// The open scopes, the outermost first; xmalloc'ed.
  ScopeFrame *frames_;
  /// The number of open scopes.
  size_t depth_;
  /// The room in \c frames_.
  size_t capacity_;
  /// vector<Decl *>: the declarations made visible in the open scopes, in order; each scope's
  /// begin at its ScopeFrame::start_.
  VoidVector visible_;
  /// vector<Decl *>: the declarations of the file scope, in order, the hidden ones included.
  VoidVector fileDecls_;
  /// vector<ListedTag>: the tags given to Scope_listTag() at file scope, in order.
  GrowableBuffer listedTags_;
} Scopes;

/// Initialize a stack with no scope open.
///
/// \param scopes The stack to initialize (must not be NULL).
void Scopes_init(Scopes *scopes);

/// Close every open scope (see Scope_pop()) and free the stack's own memory. The declarations
/// stay valid as long as their arena.
///
/// \param scopes The stack (must not be NULL).
void Scopes_done(Scopes *scopes);

/// Open a scope inside the current one. The first one opened must be the file scope, and only
/// that one.
///
/// \param scopes The stack (must not be NULL).
/// \param kind The kind of the new scope.
void Scope_push(Scopes *scopes, ScopeKind kind);

/// Close the current scope: every declaration it made visible leaves its identifier's chain, so
/// that the one it shadowed is visible again, and may be made visible again in another scope (the
/// parameters of a definition, in the scope of its body).
///
/// \param scopes The stack, with a scope open (must not be NULL).
void Scope_pop(Scopes *scopes);

/// \param scopes The stack, with a scope open (must not be NULL).
/// \return the kind of the current scope.
ScopeKind Scope_currentKind(const Scopes *scopes);

/// Make \p d visible in the current scope: push it on its identifier's chain in \p ns, hiding
/// the declaration visible there until now (Decl::shadowed), and record it in the scope.
///
/// \param scopes The stack, with a scope open (must not be NULL).
/// \param d A named declaration not yet made visible (must not be NULL).
/// \param ns The name space of its name.
void Scope_declare(Scopes *scopes, Decl *d, NameSpace ns);

/// Make \p d visible in the current scope again, as Scope_declare() does, in the name space it was
/// visible in before its scope was closed: a parameter of a definition, or a tag or an enumeration
/// constant declared among them, in the scope of its body (C11 6.2.1p4).
///
/// \param scopes The stack, with a scope open (must not be NULL).
/// \param d A declaration that a closed scope made visible (must not be NULL).
void Scope_declareAgain(Scopes *scopes, Decl *d);

/// Record \p d among the declarations of the file scope without making its name visible: an
/// unnamed declaration (`_Static_assert`), or a conflicting redeclaration that lookup must not
/// find. In another scope nothing is recorded: only the file scope keeps its declarations.
///
/// \param scopes The stack, with a scope open (must not be NULL).
/// \param d A declaration not made visible (must not be NULL).
void Scope_recordHidden(Scopes *scopes, Decl *d);

/// Make \p d visible in the innermost open scope of kind \p kind or in the file scope, under the
/// scopes open inside that one: a function declared implicitly belongs to the block around it
/// (SCOPE_BLOCK), a builtin to the translation unit (SCOPE_FILE). Declarations of its name that
/// those inner scopes have go on hiding it.
///
/// \param scopes The stack, with a scope open (must not be NULL).
/// \param d A named declaration not yet made visible (must not be NULL).
/// \param ns The name space of its name.
/// \param kind The kind of scope.
void Scope_declareAround(Scopes *scopes, Decl *d, NameSpace ns, ScopeKind kind);

/// \param d A visible declaration (must not be NULL).
/// \return the declaration of its name it hides that the same scope made visible, or NULL.
static inline Decl *Scope_shadowedInScope(const Decl *d) {
  Decl *under = d->shadowed;
  return under && under->scopeDepth_ == d->scopeDepth_ ? under : NULL;
}

/// \param id An identifier (must not be NULL).
/// \param ns A name space.
/// \return the innermost visible declaration of \p id in \p ns, or NULL.
Decl *Scope_lookup(const Ident *id, NameSpace ns);

/// \param scopes The stack, with a scope open (must not be NULL).
/// \param id An identifier (must not be NULL).
/// \param ns A name space.
/// \return the visible declaration of \p id in \p ns if the current scope made it visible (a
///   declaration that a new one would redeclare), else NULL.
Decl *Scope_lookupCurrent(const Scopes *scopes, const Ident *id, NameSpace ns);

/// \param id An identifier (must not be NULL).
/// \param ns A name space.
/// \return the latest declaration of \p id in \p ns that the file scope made visible, hidden by
///   those of the inner scopes or not; NULL for none.
Decl *Scope_lookupFile(const Ident *id, NameSpace ns);

/// \param scopes The stack (must not be NULL).
/// \return the number of declarations of the file scope (see Scope_fileDecl()).
size_t Scope_fileDeclCount(const Scopes *scopes);

/// \param scopes The stack (must not be NULL).
/// \param i An index below Scope_fileDeclCount().
/// \return the declaration of the file scope at \p i, in the order they were made, hidden ones
///   included.
Decl *Scope_fileDecl(const Scopes *scopes, size_t i);

/// Record a tag just declared in the current scope for Scope_listedTags(), if that is the scope of
/// a declaration list (SCOPE_DECLARATION_LIST) or of parameters (SCOPE_TYPE_PROTOTYPE,
/// SCOPE_PROTOTYPE), and no block is open. It is not visible at file scope, but Clang has it among
/// the declarations there. Of those in the parameters of a declared function (SCOPE_PROTOTYPE) it
/// has only the structures and unions without a name: the others are not to be given to this.
///
/// \param scopes The stack, with a scope open (must not be NULL).
/// \param d The tag, visible or hidden, not one declared in the braces of a structure or union
///   (must not be NULL).
void Scope_listTag(Scopes *scopes, Decl *d);

/// \param scopes The stack (must not be NULL).
/// \param count Set to the number of tags.
/// \return the tags recorded by Scope_listTag(), which are no declarations of the file scope, in
///   the order they were made; valid until the next one is recorded.
const ListedTag *Scope_listedTags(const Scopes *scopes, size_t *count);

/// \param scopes The stack (must not be NULL).
/// \return the number of declarations the open scopes made visible (see Scope_visible()).
size_t Scope_visibleCount(const Scopes *scopes);

/// \param scopes The stack (must not be NULL; a scope must be open).
/// \return the index of the first declaration of the innermost scope: those from it on are its own.
///   Scope_declareAround() moves it.
size_t Scope_firstVisible(const Scopes *scopes);

/// \param scopes The stack (must not be NULL).
/// \param i An index below Scope_visibleCount().
/// \return the declaration the open scopes made visible at \p i, the outermost scope's first, in
///   the order they were made visible; another one may hide it since.
Decl *Scope_visible(const Scopes *scopes, size_t i);

#endif // SCOPE_H
