/// \file SemaExprLvalue.c
/// The modifiable lvalues that the assignments, `++`, `--` and `__builtin_va_arg` need, with Clang
/// 18's diagnostics (its CheckForModifiableLvalue(), DiagnoseConstAssignment() and
/// DiagnoseRecursiveConstFields()): values, casts, arrays, functions, `void`, incomplete types,
/// const-qualified objects and members, structures and unions with const-qualified members.

#include "SemaExprInternal.h"
#include "SemaTag.h"

#include "StringBuffer.h"
#include "UintptrVoidTable.h"
#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>

/// \param t A type.
/// \return its canonical form, unqualified.
static QualType canonicalUnqualified(QualType t) {
  return QualType_unqualified(QualType_canonical(t));
}

/// \param t A type.
/// \return the structure or union an object of it holds, canonical and unqualified: of an atomic
///   type the type it holds. Another type is of no use to the caller.
static QualType heldRecord(QualType t) {
  return canonicalUnqualified(QualType_valueType(t));
}

/// \param t A type.
/// \return whether it is a structure or union, atomic or not.
static bool holdsRecord(QualType t) {
  TypeKind k = QualType_kind(QualType_valueType(t));
  return k == TY_STRUCT || k == TY_UNION;
}

/// \param t A type.
/// \param dereferenced Whether it is the type of a pointer through which the object is reached.
/// \return whether an object of it may be modified (Clang's IsTypeModifiable()).
static bool isTypeModifiable(QualType t, bool dereferenced) {
  if (dereferenced && QualType_kind(t) == TY_POINTER)
    t = PointerType_pointee(t);
  return !QualType_hasElementQual(t, QUAL_CONST);
}

/// \param e A member access.
/// \return the member it accesses.
static const RecordMember *accessedMember(const Expr *e) {
  return RecordType_member(e->u.member.record, e->u.member.memberIndex);
}

/// \param m A member.
/// \return where Clang's notes about it point: its name, or where an anonymous member's would
///   be.
static SMLoc memberLoc(const RecordMember *m) {
  return m->decl ? m->decl->nameRange.start : NULL;
}

/// \param m A member.
/// \return its name, or "" for an anonymous one.
static const char *memberName(const RecordMember *m) {
  return m->name ? m->name->str.data : "";
}

/// The diagnostic of an assignment to a const-qualified lvalue being built, with its notes.
typedef struct ConstDiag {
  /// The error's text, once it is known.
  StringBuffer text;
  /// Whether the error's text is set.
  bool emitted;
  /// The notes' texts, xmalloc'ed.
  StringBuffer *noteTexts;
  /// The notes, xmalloc'ed.
  DiagnosticInfo *notes;
  /// The number of notes.
  unsigned count;
  /// The room in \c noteTexts and \c notes.
  unsigned capacity;
} ConstDiag;

/// Add a note to \p d.
///
/// \param d The diagnostic.
/// \param loc Where the note goes.
/// \param format The note's text, with `%s` for \p name and `%T` for \p t.
/// \param name The name.
/// \param t The type.
static void constNote(ConstDiag *d, SMLoc loc, const char *format, const char *name, QualType t) {
  if (d->count == d->capacity) {
    d->capacity = d->capacity ? d->capacity * 2 : 4;
    d->noteTexts = xrealloc(d->noteTexts, d->capacity * sizeof(StringBuffer));
    d->notes = xrealloc(d->notes, d->capacity * sizeof(DiagnosticInfo));
  }
  StringBuffer *b = &d->noteTexts[d->count];
  StringBuffer_init(b);
  for (const char *p = format; *p; ++p) {
    if (p[0] == '%' && p[1] == 's') {
      StringBuffer_append(b, name);
      ++p;
    } else if (p[0] == '%' && p[1] == 'T') {
      QualType_printQuoted(t, b);
      ++p;
    } else {
      StringBuffer_pushBack(b, *p);
    }
  }
  d->notes[d->count] = (DiagnosticInfo){.kind = DIAG_KIND_NOTE, .primaryLoc = loc};
  ++d->count;
}

/// Set the text of the error of \p d, unless it is set.
///
/// \param d The diagnostic.
/// \param format The text, with one `%s` (\p name) and one `%T` (\p t), in that order, or fewer.
/// \param name The name.
/// \param t The type.
static void constError(ConstDiag *d, const char *format, const char *name, QualType t) {
  if (d->emitted)
    return;
  d->emitted = true;
  for (const char *p = format; *p; ++p) {
    if (p[0] == '%' && p[1] == 's') {
      StringBuffer_append(&d->text, name);
      ++p;
    } else if (p[0] == '%' && p[1] == 'T') {
      QualType_printQuoted(t, &d->text);
      ++p;
    } else {
      StringBuffer_pushBack(&d->text, *p);
    }
  }
}

/// Report \p d at \p loc and free it.
///
/// \param s The state.
/// \param d The diagnostic.
/// \param loc Where the error goes.
static void constReport(Sema *s, ConstDiag *d, SMLoc loc) {
  for (unsigned i = 0; i < d->count; ++i)
    d->notes[i].message = d->noteTexts[i].data;
  Sema_reportWithNotes(s, WARN_NONE, loc, d->text.data, d->notes, d->count);
  for (unsigned i = 0; i < d->count; ++i)
    StringBuffer_done(&d->noteTexts[i]);
  free(d->noteTexts);
  free(d->notes);
  StringBuffer_done(&d->text);
}

/// Clang's DiagnoseConstAssignment(): the const-qualified part an assignment to \p e modifies:
/// `cannot assign to variable 'x' with const-qualified type 'const int'` (with the note
/// `variable 'x' declared const here`), `cannot assign to non-static data member 'm' with
/// const-qualified type 'const int'`, or `read-only variable is not assignable`.
///
/// \param s The state.
/// \param e The lvalue.
/// \param loc Where the error goes.
static void diagnoseConstAssignment(Sema *s, const Expr *e, SMLoc loc) {
  ConstDiag d = {.count = 0};
  StringBuffer_init(&d.text);
  bool dereferenced = false, nextDereferenced = false;
  for (;;) {
    dereferenced = nextDereferenced;
    e = Expr_ignoreParenImpCasts(e);
    if (e->kind == EXPR_MEMBER) {
      nextDereferenced = e->u.member.arrow;
      const RecordMember *m = accessedMember(e);
      if (!isTypeModifiable(m->type, dereferenced)) {
        constError(
            &d,
            "cannot assign to non-static data member '%s' with const-qualified type %T",
            memberName(m),
            m->type);
        constNote(
            &d,
            memberLoc(m),
            "non-static data member '%s' declared const here",
            memberName(m),
            m->type);
      }
      e = e->u.member.base;
      continue;
    }
    if (e->kind == EXPR_SUBSCRIPT) {
      e = e->u.subscript.swapped ? e->u.subscript.rhs : e->u.subscript.lhs;
      continue;
    }
    break;
  }
  if (e->kind == EXPR_DECL_REF) {
    const Decl *vd = e->u.declRef.decl;
    if (!isTypeModifiable(vd->type, dereferenced)) {
      constError(
          &d,
          "cannot assign to variable '%s' with const-qualified type %T",
          Decl_name(vd),
          vd->type);
      constNote(
          &d, vd->nameRange.start, "variable '%s' declared const here", Decl_name(vd), vd->type);
    }
  }
  if (!d.emitted)
    constError(&d, "read-only variable is not assignable", "", (QualType){NULL, 0});
  constReport(s, &d, loc);
}

/// The record types Clang's search for const-qualified members looks into, each once: the record
/// of the lvalue and those of its members, at any depth, in breadth-first order.
typedef struct RecordQueue {
  /// The records, xmalloc'ed.
  QualType *items;
  /// Their number.
  size_t count;
  /// The room.
  size_t capacity;
  /// The canonical records already in \c items.
  UintptrVoidTable seen;
} RecordQueue;

/// Add a record to the queue unless it was added before.
///
/// \param q The queue.
/// \param t A canonical, unqualified structure or union type.
static void pushRecord(RecordQueue *q, QualType t) {
  bool inserted;
  UintptrVoidTable_insertKey(&q->seen, (uintptr_t)t.type, &inserted);
  if (!inserted)
    return;
  if (q->count == q->capacity) {
    q->capacity = q->capacity ? q->capacity * 2 : 8;
    q->items = xrealloc(q->items, q->capacity * sizeof(QualType));
  }
  q->items[q->count++] = t;
}

/// Start a queue with \p first.
///
/// \param q The queue.
/// \param first A structure or union type.
static void beginRecords(RecordQueue *q, QualType first) {
  q->items = NULL;
  q->count = q->capacity = 0;
  UintptrVoidTable_init(&q->seen);
  pushRecord(q, first);
}

/// Free a queue.
///
/// \param q The queue.
static void endRecords(RecordQueue *q) {
  UintptrVoidTable_done(&q->seen);
  free(q->items);
}

/// Clang's DiagnoseRecursiveConstFields(): an assignment to a structure or union that has a
/// const-qualified member, at any depth: `cannot assign to variable 's' with const-qualified data
/// member 'c'` (`non-static data member 'n'`; `lvalue` for anything else, a parenthesized name
/// too; `nested` for a member of a member), with the note `data member 'c' declared const here` at
/// each such member. An array of const elements is const-qualified, but a member that is an array
/// of structures is not looked into: after `struct I { const int x; }; struct T { struct I a[1]; }
/// t, u;` Clang accepts `t = u`, and so does subc, though C11 6.3.2.1p1 looks into the elements
/// and GCC refuses it. An atomic structure is not modifiable either then (C11 6.3.2.1p1), nor one
/// with such an atomic member, as in GCC; Clang does not look into atomic types.
///
/// \param s The state.
/// \param e The lvalue, of a structure or union type, atomic or not.
/// \param loc Where the error goes.
static void diagnoseConstFields(Sema *s, const Expr *e, SMLoc loc) {
  ConstDiag d = {.count = 0};
  StringBuffer_init(&d.text);
  const char *what;
  const char *name = "";
  if (e->kind == EXPR_MEMBER) {
    what = "cannot assign to non-static data member '%s' with %sconst-qualified data member '%s'";
    name = memberName(accessedMember(e));
  } else if (e->kind == EXPR_DECL_REF) {
    what = "cannot assign to variable '%s' with %sconst-qualified data member '%s'";
    name = Decl_name(e->u.declRef.decl);
  } else {
    what = "cannot assign to lvalue%s with %sconst-qualified data member '%s'";
  }
  RecordQueue q;
  beginRecords(&q, heldRecord(e->type));
  for (size_t next = 0; next < q.count; ++next) {
    bool nested = next > 0;
    size_t n = RecordType_memberCount(q.items[next]);
    for (size_t i = 0; i < n; ++i) {
      const RecordMember *m = RecordType_member(q.items[next], i);
      if (QualType_hasElementQual(m->type, QUAL_CONST)) {
        if (!d.emitted) {
          d.emitted = true;
          StringBuffer_appendSprintf(&d.text, what, name, nested ? "nested " : "", memberName(m));
        }
        constNote(
            &d,
            memberLoc(m),
            nested ? "nested data member '%s' declared const here"
                   : "data member '%s' declared const here",
            memberName(m),
            m->type);
      }
      if (holdsRecord(m->type))
        pushRecord(&q, heldRecord(m->type));
    }
  }
  endRecords(&q);
  if (!d.emitted) {
    StringBuffer_done(&d.text);
    diagnoseConstAssignment(s, e, loc);
    return;
  }
  constReport(s, &d, loc);
}

/// \param t A complete structure or union type, atomic or not.
/// \return whether it has a const-qualified member, at any depth (Clang's hasConstFields(), but
///   through atomic types too, and like it not in the elements of arrays, see
///   diagnoseConstFields()).
static bool hasConstFields(QualType t) {
  RecordQueue q;
  beginRecords(&q, heldRecord(t));
  bool found = false;
  for (size_t next = 0; next < q.count && !found; ++next) {
    size_t n = RecordType_memberCount(q.items[next]);
    for (size_t i = 0; i < n && !found; ++i) {
      const RecordMember *m = RecordType_member(q.items[next], i);
      found = QualType_hasElementQual(m->type, QUAL_CONST);
      if (holdsRecord(m->type))
        pushRecord(&q, heldRecord(m->type));
    }
  }
  endRecords(&q);
  return found;
}

/// \param e An expression.
/// \return whether Clang classifies it as an lvalue: an lvalue, or a subscript or a `*` of a
///   pointer to `void`, which Clang's tree makes a prvalue.
static bool classifiedLvalue(const Expr *e) {
  const Expr *inner = Expr_ignoreParensAndSelections(e);
  return e->category == VALUE_LVALUE || inner->kind == EXPR_SUBSCRIPT ||
      (inner->kind == EXPR_UNARY && inner->u.unary.op == EXPR_OP_DEREF);
}

bool Sema_isModifiableLvalue(const Expr *e) {
  QualType t = e->type;
  return e->category != VALUE_FUNCTION && classifiedLvalue(e) &&
      !QualType_hasElementQual(t, QUAL_CONST) && QualType_kind(t) != TY_ARRAY &&
      QualType_isComplete(t) && !(holdsRecord(t) && hasConstFields(t));
}

bool Sema_checkModifiableLvalue(Sema *s, const Expr *e, SMLoc opLoc) {
  if (Sema_isModifiableLvalue(e))
    return true;
  if (e->category == VALUE_FUNCTION) {
    Sema_error(s, opLoc, "non-object type %T is not assignable", e->type);
    return false;
  }
  if (!classifiedLvalue(e)) {
    // A cast of an lvalue, `(int)i = 1`, at the cast; but `void` has no lvalue it could have been.
    const Expr *inner = Expr_ignoreParens(e);
    if (inner->kind == EXPR_CAST && QualType_kind(inner->type) != TY_VOID &&
        Expr_ignoreParenImpCasts(inner->u.cast.operand)->category == VALUE_LVALUE) {
      SourceMgr_reportError(
          s->sm, inner->loc, "assignment to cast is illegal, lvalue casts are not supported");
      return false;
    }
    SourceMgr_reportError(s->sm, opLoc, "expression is not assignable");
    return false;
  }
  QualType t = e->type;
  TypeKind k = QualType_kind(t);
  if (QualType_hasElementQual(t, QUAL_CONST)) {
    diagnoseConstAssignment(s, e, opLoc);
    return false;
  }
  if (k == TY_ARRAY) {
    Sema_error(s, opLoc, "array type %T is not assignable", t);
    return false;
  }
  if (!QualType_isComplete(t)) {
    Sema_errorIncomplete(s, opLoc, t, "incomplete type %T is not assignable", t);
    return false;
  }
  assert(holdsRecord(t) && hasConstFields(t) && "all else that is not modifiable is above");
  diagnoseConstFields(s, e, opLoc);
  return false;
}
