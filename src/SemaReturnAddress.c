/// \file SemaReturnAddress.c
/// The address of a local object that a function returns (the part of Clang's
/// checkInitializerLifetime() for C): given at once for each `return`, also one that control never
/// comes to.
///
/// Clang looks for the address in the value returned and, where that is read from a `const` object
/// of the function, in the initializer of that object, and so on. What an initializer leads to is
/// found here once, at the declaration, and kept there without what leads nowhere
/// (Decl::u.var.addresses); each `return` then follows only what it is warned about.

#include "SemaExprInternal.h"

#include "Init.h"
#include "UintptrVoidTable.h"
#include "VarSizeVector.h"

#include <assert.h>
#include <string.h>

/// The objects that can be read one through another before an address is no longer followed (`***p`
/// reads three).
#define MAX_READS 32

/// The times that an initializer of a range of elements counts. Clang has the elements one by one,
/// and no memory for many more.
#define MAX_REPEATED (1u << 20)

/// An address in a value, or a repetition of addresses found before in the same value.
///
/// The value may be that of an object that is itself read as an address, `*p` for `int *const
/// *const p`: what matters is then not the address in the initializer of `p`, but what is in the
/// object there. `levels` says for which numbers of such reads there is something to follow.
typedef struct StackAddress {
  /// Bit n: whether it leads to the address of a local object if n more reads are made of it.
  uint32_t levels;
  /// The reads that the value itself makes: 0 for `&x`, 1 for `p`. Not for a repetition.
  unsigned reads;
  /// The object, a DECL_VAR or DECL_PARAM with automatic storage duration; NULL for a repetition.
  const Decl *decl;
  /// The name of the object, where it is used.
  SMLoc loc;
  /// Of a repetition: the first address repeated.
  size_t begin;
  /// Of a repetition: past the last one.
  size_t end;
  /// Of a repetition: how many times.
  unsigned times;
} StackAddress;

struct StackAddresses {
  /// The bits of StackAddress::levels of all of them.
  uint32_t levels;
  /// Their number.
  size_t count;
  /// The addresses, in the order of the source.
  StackAddress items[];
};

/// What a task of the search is about.
typedef enum TaskKind {
  /// The addresses that are the value of an expression.
  TASK_VALUE,
  /// The objects that an lvalue is, or is a part of.
  TASK_LVALUE,
  /// The addresses in an initializer.
  TASK_INIT,
  /// Those in the entries of a list, from one on.
  TASK_ENTRIES,
  /// What to do when all in an initializer that is shared are found.
  TASK_END,
} TaskKind;

/// A part of a value that is still to be searched.
typedef struct Task {
  /// What it is.
  TaskKind kind;
  /// TASK_VALUE, TASK_LVALUE: the reads around the expression.
  unsigned reads;
  /// TASK_INIT, TASK_END: how many elements in a row have the initializer.
  unsigned times;
  /// TASK_VALUE, TASK_LVALUE: the expression.
  const Expr *expr;
  /// The others: the initializer.
  const Init *init;
  /// TASK_ENTRIES: the next entry; TASK_END: the first address found in the initializer.
  uint64_t next;
} Task;

/// The number of tasks for which nothing is allocated.
#define INLINE_TASKS 8

/// The number of addresses for which nothing is allocated.
#define INLINE_FOUND 4

/// A search for the addresses in a value.
typedef struct Search {
  /// What is still to be searched, the next one last.
  VarSizeVector tasks;
  /// The addresses found (StackAddress), without those that lead nowhere.
  VarSizeVector found;
  /// Whether \c shared and \c spans are initialized: once an initializer is shared.
  bool hasShared;
  /// The initializers that are shared and done: the index in \c spans, plus 1.
  UintptrVoidTable shared;
  /// For each of those a StackAddress that repeats what is in it.
  VarSizeVector spans;
  /// The room of \c tasks.
  Task inlineTasks[INLINE_TASKS];
  /// The room of \c found.
  StackAddress inlineFound[INLINE_FOUND];
} Search;

/// \param w The search to begin.
static void Search_init(Search *w) {
  w->hasShared = false;
  VarSizeVector_initInline(&w->tasks, sizeof(Task), w->inlineTasks, INLINE_TASKS);
  VarSizeVector_initInline(&w->found, sizeof(StackAddress), w->inlineFound, INLINE_FOUND);
}

/// \param w The search, whose memory is given back.
static void Search_done(Search *w) {
  VarSizeVector_done(&w->tasks);
  VarSizeVector_done(&w->found);
  if (w->hasShared) {
    UintptrVoidTable_done(&w->shared);
    VarSizeVector_done(&w->spans);
  }
}

/// \param w The search.
/// \param t What is to be searched next.
static void pushTask(Search *w, Task t) {
  *(Task *)VarSizeVector_pushBack(&w->tasks) = t;
}

/// \param w The search.
/// \param a An address, kept if it leads anywhere.
static void pushFound(Search *w, StackAddress a) {
  if (!a.levels)
    return;
  *(StackAddress *)VarSizeVector_pushBack(&w->found) = a;
}

/// \param w The search.
/// \param begin The index of an address found.
/// \return the bits of StackAddress::levels of that one and of all after it.
static uint32_t levelsFrom(const Search *w, size_t begin) {
  uint32_t levels = 0;
  for (size_t i = begin; i < w->found.size; ++i)
    levels |= ((const StackAddress *)w->found.data)[i].levels;
  return levels;
}

/// Note a name that the search has come to.
///
/// \param w The search.
/// \param ref The reference.
/// \param reads The reads around it.
static void foundName(Search *w, const Expr *ref, unsigned reads) {
  const Decl *d = ref->u.declRef.decl;
  bool isObject = d->kind == DECL_VAR && d->duration == STORAGE_AUTOMATIC;
  if ((!isObject && d->kind != DECL_PARAM) || reads >= MAX_READS)
    return;
  StackAddress a = {.reads = reads, .decl = d, .loc = ref->range.start, .levels = !reads};
  // An object in its own initializer has none yet: it is not followed again.
  if (isObject && d->u.var.addresses) {
    uint32_t inner = d->u.var.addresses->levels;
    a.levels |= reads ? inner >> (reads - 1) : inner << 1;
  }
  pushFound(w, a);
}

/// \param e A cast or a conversion.
/// \return whether it is a cast of an operand that depends on an error, which has no kind in Clang:
///   nothing is followed through it.
static bool isUncheckedCast(const Expr *e) {
  return e->kind == EXPR_CAST && Expr_hasFlag(e->u.cast.operand, EXPR_FLAG_VALUE_UNKNOWN);
}

/// \param e An expression.
/// \return the expression whose value, or whose object, \p e is or is a part of: through
///   parentheses and what they stand for, a `,`, a conversion that changes nothing and `.member`
///   (Clang's skipRValueSubobjectAdjustments()).
static const Expr *skipAdjustments(const Expr *e) {
  for (;;) {
    e = Expr_ignoreParensAndSelections(e);
    if ((e->kind == EXPR_CAST || e->kind == EXPR_IMPLICIT_CAST) &&
        e->u.cast.castKind == CAST_NOOP && !isUncheckedCast(e)) {
      e = e->u.cast.operand;
    } else if (e->kind == EXPR_BINARY && e->u.binary.op == EXPR_OP_COMMA) {
      e = e->u.binary.rhs;
    } else if (e->kind == EXPR_MEMBER && !e->u.member.arrow && e->u.member.record.type) {
      if (RecordType_member(e->u.member.record, e->u.member.memberIndex)->bitWidth >= 0)
        return e;
      e = e->u.member.base;
    } else {
      return e;
    }
  }
}

/// Go on from an expression to the next one on the way to the address that is its value.
///
/// \param w The search, which gets the third operand of a `?:`.
/// \param e The expression, without what skipAdjustments() looks through.
/// \param t Its task, changed to that of the next one.
/// \return whether there is one.
static bool stepValue(Search *w, const Expr *e, Task *t) {
  switch (e->kind) {
  case EXPR_CAST:
  case EXPR_IMPLICIT_CAST:
    t->expr = e->u.cast.operand;
    switch (e->u.cast.castKind) {
    case CAST_LVALUE_TO_RVALUE:
      ++t->reads;
      t->kind = TASK_LVALUE;
      return true;
    case CAST_ARRAY_TO_POINTER_DECAY:
      t->kind = TASK_LVALUE;
      return true;
    case CAST_BITCAST:
    case CAST_TO_UNION:
    case CAST_INTEGRAL_TO_POINTER:
    case CAST_POINTER_TO_INTEGRAL:
    case CAST_INTEGRAL:
      return true;
    default:
      return false;
    }
  case EXPR_UNARY:
    t->expr = e->u.unary.operand;
    t->kind = TASK_LVALUE;
    return e->u.unary.op == EXPR_OP_ADDR;
  case EXPR_BINARY:
    if (QualType_kind(e->type) != TY_POINTER ||
        (e->u.binary.op != EXPR_OP_ADD && e->u.binary.op != EXPR_OP_SUB))
      return false;
    t->expr =
        QualType_kind(e->u.binary.lhs->type) == TY_POINTER ? e->u.binary.lhs : e->u.binary.rhs;
    return true;
  case EXPR_CONDITIONAL:
    t->expr = e->u.conditional.rhs;
    pushTask(w, *t);
    t->expr = e->u.conditional.lhs;
    return true;
  default:
    return false;
  }
}

/// stepValue() for an lvalue, on the way to the object that it is or is a part of, or a value of a
/// structure or an array whose member or element it is.
static bool stepLvalue(Search *w, const Expr *e, Task *t) {
  switch (e->kind) {
  case EXPR_CAST:
  case EXPR_IMPLICIT_CAST:
    t->expr = e->u.cast.operand;
    return t->expr->category != VALUE_RVALUE;
  case EXPR_SUBSCRIPT:
    t->expr = e->u.subscript.swapped ? e->u.subscript.rhs : e->u.subscript.lhs;
    t->kind = TASK_VALUE;
    return true;
  case EXPR_DECL_REF:
    foundName(w, e, t->reads);
    return false;
  case EXPR_UNARY:
    t->expr = e->u.unary.operand;
    t->kind = TASK_VALUE;
    return e->u.unary.op == EXPR_OP_DEREF;
  case EXPR_CONDITIONAL:
    t->expr = e->u.conditional.rhs;
    pushTask(w, *t);
    t->expr = e->u.conditional.lhs;
    return true;
  default:
    return false;
  }
}

/// Search an initializer that more than one element has: only once, whatever has it.
///
/// \param w The search.
/// \param t Its TASK_INIT.
/// \return whether it has been searched already, and what was in it is repeated.
static bool isSharedDone(Search *w, const Task *t) {
  if (!w->hasShared) {
    w->hasShared = true;
    UintptrVoidTable_initWithCapacity(&w->shared, 8);
    VarSizeVector_initCapacity(&w->spans, sizeof(StackAddress), 0);
  }
  UintptrVoidTableEntry *entry = UintptrVoidTable_find(&w->shared, (uintptr_t)t->init);
  if (entry) {
    StackAddress a = *(StackAddress *)VarSizeVector_at(&w->spans, (uintptr_t)entry->value - 1);
    a.times = t->times;
    pushFound(w, a);
    return true;
  }
  Task end = *t;
  end.kind = TASK_END;
  end.next = w->found.size;
  pushTask(w, end);
  return false;
}

/// Remember what is in an initializer that more than one element has, all of it found, and repeat
/// it for the other elements of its range.
///
/// \param w The search.
/// \param t Its TASK_END.
static void endShared(Search *w, const Task *t) {
  size_t begin = (size_t)t->next;
  StackAddress a = {.levels = levelsFrom(w, begin), .begin = begin, .end = w->found.size};
  *(StackAddress *)VarSizeVector_pushBack(&w->spans) = a;
  UintptrVoidTable_set(&w->shared, (uintptr_t)t->init, (void *)(uintptr_t)w->spans.size);
  a.times = t->times - 1;
  if (a.times)
    pushFound(w, a);
}

/// \param t A type.
/// \return whether it is a structure or a union.
static bool isRecord(QualType t) {
  TypeKind k = QualType_kind(t);
  return k == TY_STRUCT || k == TY_UNION;
}

/// Search an initializer: an expression, each element of an array, and what is in the braces around
/// the value of a scalar. Clang does not look into a structure or a union.
///
/// \param w The search.
/// \param t Its TASK_INIT.
static void searchInit(Search *w, const Task *t) {
  if (Init_isShared(t->init) && isSharedDone(w, t))
    return;
  const Init *init = Init_diagNode(t->init);
  if (init->kind == INIT_EXPR)
    pushTask(w, (Task){.kind = TASK_VALUE, .expr = init->u.expr});
  else if (init->kind == INIT_LIST && !isRecord(init->type))
    pushTask(w, (Task){.kind = TASK_ENTRIES, .init = init});
}

/// Search the next entry of a list.
///
/// \param w The search.
/// \param t The TASK_ENTRIES of the list.
static void searchEntry(Search *w, Task t) {
  if (t.next >= Init_entryCount(t.init))
    return;
  uint64_t first, last;
  const Init *entry = Init_entry(t.init, t.next++, &first, &last);
  pushTask(w, t);
  if (!entry)
    return;
  unsigned times = last - first >= MAX_REPEATED ? MAX_REPEATED : (unsigned)(last - first) + 1;
  pushTask(w, (Task){.kind = TASK_INIT, .init = entry, .times = times});
}

/// Search all that is to be searched, in the order of the source.
///
/// \param w The search.
static void searchAll(Search *w) {
  while (w->tasks.size) {
    Task t = *(Task *)VarSizeVector_popBack(&w->tasks);
    switch (t.kind) {
    case TASK_INIT:
      searchInit(w, &t);
      break;
    case TASK_ENTRIES:
      searchEntry(w, t);
      break;
    case TASK_END:
      endShared(w, &t);
      break;
    case TASK_VALUE:
    case TASK_LVALUE:
      for (bool more = true; more;) {
        const Expr *e = skipAdjustments(t.expr);
        more = t.kind == TASK_VALUE ? stepValue(w, e, &t) : stepLvalue(w, e, &t);
      }
      break;
    }
  }
}

void Sema_findInitAddresses(Sema *s, Decl *decl) {
  assert(decl->duration == STORAGE_AUTOMATIC && !decl->u.var.addresses);
  Search w;
  Search_init(&w);
  pushTask(&w, (Task){.kind = TASK_INIT, .init = decl->u.var.init, .times = 1});
  searchAll(&w);
  if (w.found.size) {
    size_t size = w.found.size * sizeof(StackAddress);
    struct StackAddresses *a = BumpAlloc_alloc(s->alloc, sizeof(struct StackAddresses) + size);
    a->levels = levelsFrom(&w, 0);
    a->count = w.found.size;
    memcpy(a->items, w.found.data, size);
    decl->u.var.addresses = a;
  }
  Search_done(&w);
}

/// Addresses that are being followed.
typedef struct Follow {
  /// The object whose initializer has them; NULL for those of the value returned and for a
  /// repetition.
  const Decl *via;
  /// The addresses that \c next, \c begin and \c end count.
  const StackAddress *items;
  /// The next one.
  size_t next;
  /// The first one.
  size_t begin;
  /// Past the last one.
  size_t end;
  /// How many times they are still to be followed, this time included.
  unsigned times;
  /// The reads that are made of the value they are in.
  unsigned level;
} Follow;

/// Report the address of a local object that is returned.
///
/// \param s The state.
/// \param loc The name in the `return`.
/// \param d The object.
/// \param path The objects whose initializers lead to it (Follow).
static void reportAddress(Sema *s, SMLoc loc, const Decl *d, VarSizeVector *path) {
  SourceMgr_reportWarning(
      s->sm,
      loc,
      WARN_RETURN_STACK_ADDRESS,
      "address of stack memory associated with %s '%s' returned",
      d->kind == DECL_PARAM ? "parameter" : "local variable",
      Decl_name(d));
  for (size_t i = 0; i < path->size; ++i) {
    const Decl *via = ((const Follow *)VarSizeVector_at(path, i))->via;
    if (via) {
      Sema_note(
          s, via->nameRange.start, "via initialization of variable '%s' here", Decl_name(via));
    }
  }
}

/// Report each address of a local object that a value leads to.
///
/// \param s The state.
/// \param found The addresses in the value (StackAddress).
static void reportAddresses(Sema *s, VarSizeVector *found) {
  Follow inlineFollows[8];
  VarSizeVector path;
  VarSizeVector_initInline(&path, sizeof(Follow), inlineFollows, 8);
  *(Follow *)VarSizeVector_pushBack(&path) =
      (Follow){.items = found->data, .end = found->size, .times = 1};
  // The name in the `return`.
  SMLoc loc = NULL;
  while (path.size && !SourceMgr_isSilenced(s->sm)) {
    Follow *f = VarSizeVector_back(&path);
    if (f->next == f->end) {
      f->next = f->begin;
      if (!--f->times)
        VarSizeVector_popBack(&path);
      continue;
    }
    const StackAddress *a = &f->items[f->next++];
    if (!(a->levels >> f->level & 1))
      continue;
    if (path.size == 1) {
      loc = a->loc;
      if (SourceMgr_dropsWarningsAt(s->sm, loc))
        continue;
    }
    if (!a->decl) {
      Follow repeated = {
          .items = f->items,
          .next = a->begin,
          .begin = a->begin,
          .end = a->end,
          .times = a->times,
          .level = f->level};
      *(Follow *)VarSizeVector_pushBack(&path) = repeated;
    } else if (f->level + a->reads == 0) {
      reportAddress(s, loc, a->decl, &path);
    } else {
      const struct StackAddresses *inner = a->decl->u.var.addresses;
      Follow read = {
          .via = a->decl,
          .items = inner->items,
          .end = inner->count,
          .times = 1,
          .level = f->level + a->reads - 1};
      *(Follow *)VarSizeVector_pushBack(&path) = read;
    }
  }
  VarSizeVector_done(&path);
}

void Sema_checkReturnedAddress(Sema *s, const Expr *value) {
  Search w;
  Search_init(&w);
  pushTask(&w, (Task){.kind = TASK_VALUE, .expr = value});
  searchAll(&w);
  if (levelsFrom(&w, 0) & 1)
    reportAddresses(s, &w.found);
  Search_done(&w);
}
