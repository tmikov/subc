/// \file SemaLabel.c
/// The labels of a function body (C11 6.8.1, 6.8.6.1). A whole function sees each of its labels, so
/// that they are in no scope: Ident::label leads to the one of a name, from its first use to the
/// end of the body.

#include "SemaAttr.h"
#include "SemaExprInternal.h"
#include "SemaStmt.h"

#include <assert.h>
#include <string.h>

Decl *Sema_lookupLabel(Sema *s, Ident *id, SMRange range) {
  assert(s->function && "a label is in a function");
  if (!id->label) {
    id->label = Decl_create(s->alloc, DECL_LABEL, id, range, range, Sema_builtinType(s, TY_VOID));
    GrowableBuffer_append(&s->bodyLabels_, &id->label, sizeof(id->label));
  }
  return id->label;
}

/// Take the attributes of a label.
///
/// \param s The state.
/// \param label The label.
/// \param attrs Them.
static void takeAttrs(Sema *s, Decl *label, const AttrList *attrs) {
  DeclSpec ds;
  DeclSpec_init(&ds, attrs->first->loc);
  ds.attrs = *attrs;
  Declarator d;
  memset(&d, 0, sizeof(d));
  QualType type = label->type;
  DeclAttrs taken;
  Sema_processDeclAttrs(s, DECL_LABEL, &ds, &d, false, &type, &taken);
  Sema_applyDeclAttrs(s, label, &taken, &d);
}

bool Sema_actOnLabel(Sema *s, Stmt *stmt, const AttrList *attrs) {
  Decl *label = stmt->u.label.decl;
  if (attrs)
    takeAttrs(s, label, attrs);
  SMLoc loc = stmt->range.start;
  if (label->u.label.stmt) {
    // Nothing is wrong with those of a `__label__`, which are several labels.
    if (!label->invalid) {
      SourceMgr_reportError(s->sm, loc, "redefinition of label '%s'", Decl_name(label));
      SourceMgr_reportNote(s->sm, label->nameRange.start, "previous definition is here");
    }
    return false;
  }
  label->u.label.stmt = stmt;
  label->nameRange = (SMRange){loc, loc + label->ident->name->str.length};
  label->range = (SMRange){loc, stmt->range.end};
  return true;
}

Stmt *Sema_actOnGoto(Sema *s, SMRange range, Decl *label) {
  Stmt *jump = Stmt_create(s->cur, STMT_GOTO, range);
  jump->u.label.decl = label;
  return jump;
}

bool Sema_finishLabels(Sema *s) {
  Decl *const *labels = (Decl *const *)s->bodyLabels_.data;
  size_t count = s->bodyLabels_.used / sizeof(Decl *);
  bool ok = true;
  for (int inMacro = 0; inMacro < 2; ++inMacro) {
    for (size_t i = 0; i < count; ++i) {
      Decl *label = labels[i];
      SMLoc loc = label->nameRange.start;
      label->ident->label = NULL;
      if (label->u.label.stmt || label->invalid ||
          (SourceMgr_getExpansionLoc(s->sm, loc) != loc) != (inMacro != 0))
        continue;
      SourceMgr_reportError(s->sm, loc, "use of undeclared label '%s'", Decl_name(label));
      label->invalid = true;
      ok = false;
    }
  }
  return ok;
}
