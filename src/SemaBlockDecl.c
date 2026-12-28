/// \file SemaBlockDecl.c
/// What the declarations of a block (C11 6.8.2) and of a `for` (6.8.5p3) have of their own: the
/// constraints on the latter, and what is forgotten of them with the arena of the body. They are
/// declared as those of the file scope are, by SemaDecl.c and SemaRedecl.c.

#include "SemaStmt.h"

void Sema_releaseBody(Sema *s) {
  Decl *const *decls = (Decl *const *)s->bodyInits_.data;
  for (size_t i = 0; i < s->bodyInits_.used / sizeof(Decl *); ++i)
    decls[i]->u.var.init = NULL;
  s->bodyInits_.used = 0;
  Decl *const *labels = (Decl *const *)s->bodyLabels_.data;
  for (size_t i = 0; i < s->bodyLabels_.used / sizeof(Decl *); ++i)
    labels[i]->u.label.stmt = NULL;
  s->bodyLabels_.used = 0;
}

/// Report the name of something that is no object in the declaration of a `for`, beside an object.
///
/// \param s The state.
/// \param d The declaration.
static void extensionInFor(Sema *s, const Decl *d) {
  SourceMgr_reportWarning(
      s->sm,
      d->nameRange.start,
      WARN_NON_VARIABLE_IN_FOR,
      "non-variable declaration in 'for' loop");
}

void Sema_checkForDeclaration(Sema *s, const Stmt *init) {
  if (!init || init->kind != STMT_DECL)
    return;
  const Decl *other = NULL;
  bool object = false;
  for (size_t i = 0; i < init->u.decl.count; ++i) {
    Decl *d = init->u.decl.decls[i];
    if (d->kind != DECL_VAR) {
      other = other ? other : d;
      continue;
    }
    object = true;
    if (d->duration != STORAGE_AUTOMATIC) {
      SourceMgr_reportError(
          s->sm, d->nameRange.start, "declaration of non-local variable in 'for' loop");
      d->invalid = true;
    }
  }
  if (!other)
    return;
  if (!object) {
    SourceMgr_reportError(s->sm, other->nameRange.start, "non-variable declaration in 'for' loop");
    return;
  }
  for (size_t i = 0; i < init->u.decl.count; ++i) {
    const Decl *d = init->u.decl.decls[i];
    if (d->kind != DECL_VAR && d->ident)
      extensionInFor(s, d);
    if (d->kind != DECL_TAG || QualType_kind(d->type) != TY_ENUM)
      continue;
    for (unsigned k = 0; k < d->u.tag.childCount; ++k)
      extensionInFor(s, d->u.tag.children[k]);
  }
}
