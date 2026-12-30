/// \file SemaLabel.c
/// The labels of a function body (C11 6.8.1, 6.8.6.1). A whole function sees each of its labels, so
/// that they are in no scope: Ident::label leads to the one of a name, from its first use to the
/// end of the body.

#include "SemaAttr.h"
#include "SemaExprInternal.h"
#include "SemaStmt.h"
#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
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
  Sema_processDeclAttrs(s, DECL_LABEL, &ds, &d, 0, &type, &taken);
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
  s->function->hasJump = true;
  return jump;
}

/// A label that no statement has.
typedef struct LostLabel {
  /// The place of its first use.
  SourceOrder place;
  /// The label.
  Decl *label;
} LostLabel;

/// Compare two labels by their places as Clang orders them, for qsort().
static int compareLost(const void *a, const void *b) {
  return SourceOrder_compare(&((const LostLabel *)a)->place, &((const LostLabel *)b)->place);
}

bool Sema_finishLabels(Sema *s) {
  Decl *const *labels = (Decl *const *)s->bodyLabels_.data;
  size_t count = s->bodyLabels_.used / sizeof(Decl *);
  size_t lostCount = 0;
  for (size_t i = 0; i < count; ++i) {
    labels[i]->ident->label = NULL;
    lostCount += !labels[i]->u.label.stmt && !labels[i]->invalid;
  }
  if (!lostCount)
    return true;
  LostLabel *lost = xmallocArray(lostCount, sizeof(*lost));
  size_t n = 0;
  for (size_t i = 0; i < count; ++i) {
    Decl *label = labels[i];
    if (!label->u.label.stmt && !label->invalid)
      lost[n++] = (LostLabel){SourceMgr_getOrder(s->sm, label->nameRange.start), label};
  }
  qsort(lost, lostCount, sizeof(*lost), compareLost);
  for (size_t i = 0; i < lostCount; ++i) {
    Decl *label = lost[i].label;
    SourceMgr_reportError(
        s->sm, label->nameRange.start, "use of undeclared label '%s'", Decl_name(label));
    label->invalid = true;
  }
  free(lost);
  return false;
}
