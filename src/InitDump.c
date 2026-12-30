/// \file InitDump.c
/// The initializers in the text dump of the declarations of a translation unit. The trees are
/// walked off the machine stack.

#include "DeclDumpInternal.h"

#include "Expr.h"
#include "RecordLayout.h"

#include <inttypes.h>
#include <stdint.h>
#include <string.h>

/// The prefix of the line of a subobject.
typedef enum Label {
  /// None: the initializer of an object, the base and the changes of an update, the expression
  /// of a braced scalar.
  LABEL_NONE,
  /// `[first]` or `[first...last]`.
  LABEL_ELEMENT,
  /// `.name` or `.name...lastName`.
  LABEL_MEMBER,
} Label;

/// What an entry of the stack of the walk of an initializer is.
typedef enum LineKind {
  /// The line of a node, or of a hole.
  LINE_NODE,
  /// The line of subobjects that hold what those of a numbered list do.
  LINE_AS,
  /// The lines under a list, an update or an INIT_ATOMIC, to be collected once what precedes them
  /// is written.
  LINE_BODY,
} LineKind;

/// An entry of the stack of the walk of an initializer.
typedef struct InitLine {
  /// What it is.
  LineKind kind;
  /// The node; NULL for a hole.
  const Init *init;
  /// The levels of indentation.
  unsigned depth;
  /// The prefix.
  Label label;
  /// LABEL_ELEMENT and LABEL_MEMBER: the first and the last element or member.
  uint64_t first, last;
  /// LABEL_MEMBER: the first and the last member, NULL for an anonymous one.
  const UniqString *name, *lastName;
  /// The list whose subobject it is, or NULL; for a list under an INIT_ATOMIC, that of the atomic
  /// subobject.
  const Init *list;
  /// LINE_AS: the number of the list referred to.
  size_t number;
} InitLine;

/// Add a subobject of the list being walked.
///
/// \param d The dump.
/// \param line The line.
static void addChild(Dump *d, const InitLine *line) {
  GrowableBuffer_append(&d->children_, line, sizeof(*line));
}

/// \param d The dump.
/// \param depth The levels of indentation.
/// \param label The prefix.
/// \return a line of a node, the rest of it to be filled.
static InitLine nodeLine(const Init *init, unsigned depth, Label label) {
  InitLine line;
  memset(&line, 0, sizeof(line));
  line.kind = LINE_NODE;
  line.init = init;
  line.depth = depth;
  line.label = label;
  return line;
}

/// Collect the lines of the members of a structure's list, a hole between two initialized
/// members one line. An unnamed bit-field is no subobject.
///
/// \param d The dump.
/// \param init A list of a structure.
/// \param depth The levels of indentation of the lines.
static void collectMembers(Dump *d, const Init *init, unsigned depth) {
  size_t count = RecordType_memberCount(init->type);
  InitLine hole = nodeLine(NULL, depth, LABEL_MEMBER);
  hole.list = init;
  bool anyHole = false, anySet = false;
  for (size_t i = 0; i < count; ++i) {
    const RecordMember *m = RecordType_member(init->type, i);
    if (!m->name && m->bitWidth >= 0)
      continue;
    const Init *slot = Init_slot(init, i);
    if (!slot) {
      if (!anyHole) {
        hole.first = i;
        hole.name = m->name;
      }
      hole.last = i;
      hole.lastName = m->name;
      anyHole = true;
      continue;
    }
    if (anyHole && anySet && !init->keepHoles)
      addChild(d, &hole);
    anyHole = false;
    anySet = true;
    InitLine line = nodeLine(slot, depth, LABEL_MEMBER);
    line.list = init;
    line.first = line.last = i;
    line.name = line.lastName = m->name;
    addChild(d, &line);
  }
}

/// Collect the lines of the elements of a list of an array, a complex value or a braced scalar:
/// consecutive elements that hold one node one line, and so a hole between two of them.
///
/// \param d The dump.
/// \param init The list.
/// \param depth The levels of indentation of the lines.
static void collectElements(Dump *d, const Init *init, unsigned depth) {
  TypeKind k = QualType_kind(init->type);
  Label label = k == TY_ARRAY || k == TY_COMPLEX ? LABEL_ELEMENT : LABEL_NONE;
  InitLine run = nodeLine(NULL, depth, label);
  run.list = init;
  uint64_t count = Init_entryCount(init);
  for (uint64_t e = 0; e < count; ++e) {
    uint64_t first, last;
    const Init *slot = Init_entry(init, e, &first, &last);
    if (!slot)
      continue;
    if (run.init == slot && first == run.last + 1) {
      run.last = last;
      continue;
    }
    if (run.init) {
      addChild(d, &run);
      if (first > run.last + 1 && !init->keepHoles) {
        InitLine hole = nodeLine(NULL, depth, label);
        hole.list = init;
        hole.first = run.last + 1;
        hole.last = first - 1;
        addChild(d, &hole);
      }
    }
    run.init = slot;
    run.first = first;
    run.last = last;
  }
  if (run.init)
    addChild(d, &run);
}

/// \param line The line of a node.
/// \return whether the node is given a number when it is written, so that a later line may refer
///   to it: several places hold it, or it is a list, or the changes of an update, that holds a
///   node several places hold. The list of an object itself is never referred to.
static bool isNumbered(const InitLine *line) {
  const Init *init = line->init;
  if (Init_isShared(init))
    return true;
  if (init->kind != INIT_LIST || !line->list)
    return false;
  uint64_t count = Init_entryCount(init);
  for (uint64_t i = 0; i < count; ++i) {
    const Init *slot = Init_entry(init, i, NULL, NULL);
    if (slot && Init_isShared(slot))
      return true;
  }
  return false;
}

/// \param d The dump.
/// \param init A node, or NULL.
/// \return the number it was written with, or 0 if it was not written or has none.
static size_t writtenNumber(Dump *d, const Init *init) {
  if (!init)
    return 0;
  UintptrVoidTableEntry *entry = UintptrVoidTable_find(&d->numbers_, (uintptr_t)init);
  return entry ? (size_t)(uintptr_t)entry->value : 0;
}

/// \param list A list.
/// \param first An element or member.
/// \param last Another, not below \p first.
/// \param node A node, or NULL for a hole.
/// \return whether each from \p first to \p last holds \p node in \p list.
static bool holdsThroughout(const Init *list, uint64_t first, uint64_t last, const Init *node) {
  for (uint64_t i = first;;) {
    if (!list->sparse && i >= list->u.list.count)
      return !node;
    uint64_t end;
    if (Init_stretch(list, i, &end) != node)
      return false;
    if (end >= last)
      return true;
    i = end + 1;
  }
}

/// How far the lines of a list agree with another list.
///
/// \param lines The lines of the list, in layout order.
/// \param count Their number.
/// \param at The first line to compare, of a node.
/// \param other The other list.
/// \return the last line of a node up to which every element or member from the first of line
///   \p at on, those between the lines included, holds in \p other what it holds in the list; \p at
///   - 1 if line \p at does not.
static size_t agreement(const InitLine *lines, size_t count, size_t at, const Init *other) {
  size_t end = at - 1;
  for (size_t i = at; i < count; ++i) {
    // Those between two lines are holes of the list.
    if (i > at && lines[i].first > lines[i - 1].last + 1 &&
        !holdsThroughout(other, lines[i - 1].last + 1, lines[i].first - 1, NULL))
      break;
    if (!holdsThroughout(other, lines[i].first, lines[i].last, lines[i].init))
      break;
    if (lines[i].init)
      end = i;
  }
  return end;
}

/// \param d The dump.
/// \param list A list.
/// \param other A list, or NULL.
/// \return whether the lines of \p list may refer to \p other: a written, numbered list of the
///   same type, whose holes mean what those of \p list mean.
static bool mayReferTo(Dump *d, const Init *list, const Init *other) {
  return other && other != list && other->kind == INIT_LIST &&
      other->type.type == list->type.type && other->type.quals == list->type.quals &&
      other->keepHoles == list->keepHoles && writtenNumber(d, other);
}

/// \param list A list.
/// \return its key in \c previous_: its type, and whether its holes keep values.
static uintptr_t previousKey(const Init *list) {
  // Types are aligned, so the lowest bit is free.
  return (uintptr_t)list->type.type | (uintptr_t)list->keepHoles;
}

/// \param list A list.
/// \param line The line of one of its subobjects.
/// \return the key in \c holders_ of what \p list holds there. Two different ones may have one
///   key, which only makes referToLists() try a list that agrees less.
static uintptr_t holderKey(const Init *list, const InitLine *line) {
  uint64_t h = (previousKey(list) ^ line->first) * UINT64_C(0x9E3779B97F4A7C15);
  h = (h ^ (uintptr_t)line->init) * UINT64_C(0xC2B2AE3D27D4EB4F);
  // Neither of the two keys the table reserves (0 and all ones).
  return ((uintptr_t)h | 2) & ~(uintptr_t)1;
}

/// Put one line in the place of consecutive subobjects that hold what the same ones of one
/// numbered list do. Two lists are tried, and the longer run kept:
/// - the one of the same type looked at before this one: elements that ranges overrode differ
///   little from their neighbours;
/// - of the latest lists that held what each subobject of this one holds, the one written first:
///   where the elements of an array fall into several kinds, one of this list's kind, whose
///   holes are where its own are.
///
/// \param d The dump, the lines of \p list collected.
/// \param list A list of a structure or an array.
static void referToLists(Dump *d, const Init *list) {
  InitLine *lines = (InitLine *)d->children_.data;
  size_t count = d->children_.used / sizeof(InitLine);
  UintptrVoidTableEntry *entry = UintptrVoidTable_find(&d->previous_, previousKey(list));
  const Init *candidates[2] = {entry ? entry->value : NULL, NULL};
  size_t oldest = 0;
  for (size_t i = 0; i < count; ++i) {
    entry = UintptrVoidTable_find(&d->holders_, holderKey(list, &lines[i]));
    if (!entry || !mayReferTo(d, list, entry->value))
      continue;
    size_t number = writtenNumber(d, entry->value);
    if (!oldest || number < oldest) {
      oldest = number;
      candidates[1] = entry->value;
    }
  }
  if (writtenNumber(d, list)) {
    UintptrVoidTable_set(&d->previous_, previousKey(list), (void *)list);
    for (size_t i = 0; i < count; ++i)
      UintptrVoidTable_set(&d->holders_, holderKey(list, &lines[i]), (void *)list);
  }

  size_t kept = 0;
  for (size_t i = 0; i < count; ++i) {
    InitLine line = lines[i];
    if (writtenNumber(d, line.init)) {
      // One subobject alone is named by its node, so a run must reach past the first.
      size_t end = i;
      const Init *other = NULL;
      for (unsigned c = 0; c < 2; ++c) {
        if (!mayReferTo(d, list, candidates[c]))
          continue;
        size_t reach = agreement(lines, count, i, candidates[c]);
        if (reach != i - 1 && reach > end) {
          end = reach;
          other = candidates[c];
        }
      }
      if (other) {
        line.kind = LINE_AS;
        line.number = writtenNumber(d, other);
        line.last = lines[end].last;
        line.lastName = lines[end].lastName;
        i = end;
      }
    }
    lines[kept++] = line;
  }
  d->children_.used = kept * sizeof(InitLine);
}

/// Put the lines under a node on the stack of the walk, the first one on top. Not one for each
/// child that Tree_childAt() (Tree.h) gives: the members of a structure are all looked at, those
/// after the last one set too, and consecutive subobjects that hold the same have one line.
///
/// \param d The dump.
/// \param init A list, an update or an INIT_ATOMIC.
/// \param list The list \p init is a subobject of, or NULL.
/// \param depth The levels of indentation of the lines.
static void pushChildren(Dump *d, const Init *init, const Init *list, unsigned depth) {
  d->children_.used = 0;
  if (init->kind == INIT_UPDATE) {
    InitLine base = nodeLine(init->u.update.base, depth, LABEL_NONE);
    InitLine updater = nodeLine(init->u.update.updater, depth, LABEL_NONE);
    updater.list = init;
    addChild(d, &base);
    addChild(d, &updater);
  } else if (init->kind == INIT_ATOMIC) {
    InitLine value = nodeLine(init->u.atomic.value, depth, LABEL_NONE);
    value.list = list;
    addChild(d, &value);
  } else if (QualType_kind(init->type) == TY_STRUCT) {
    collectMembers(d, init, depth);
    referToLists(d, init);
  } else if (QualType_kind(init->type) == TY_UNION) {
    size_t i = init->u.list.unionMember;
    const Init *slot = i == SIZE_MAX ? NULL : Init_slot(init, i);
    if (slot) {
      InitLine line = nodeLine(slot, depth, LABEL_MEMBER);
      line.list = init;
      line.first = line.last = i;
      line.name = line.lastName = RecordType_member(init->type, i)->name;
      addChild(d, &line);
    }
  } else {
    collectElements(d, init, depth);
    if (QualType_kind(init->type) == TY_ARRAY)
      referToLists(d, init);
  }
  for (size_t at = d->children_.used; at; at -= sizeof(InitLine))
    GrowableBuffer_append(&d->lines_, d->children_.data + at - sizeof(InitLine), sizeof(InitLine));
}

/// \param name The name of a member, NULL for an anonymous one.
/// \return what a designator writes for it.
static const char *memberName(const UniqString *name) {
  return name ? name->str.data : "(anonymous)";
}

/// Append the prefix of a line, with the space after it.
///
/// \param d The dump.
/// \param line The line.
static void appendLabel(Dump *d, const InitLine *line) {
  switch (line->label) {
  case LABEL_NONE:
    return;
  case LABEL_ELEMENT:
    StringBuffer_appendSprintf(d->out_, "[%" PRIu64, line->first);
    if (line->last != line->first)
      StringBuffer_appendSprintf(d->out_, "...%" PRIu64, line->last);
    StringBuffer_append(d->out_, "] ");
    return;
  case LABEL_MEMBER:
    StringBuffer_appendSprintf(d->out_, ".%s", memberName(line->name));
    if (line->last != line->first)
      StringBuffer_appendSprintf(d->out_, "...%s", memberName(line->lastName));
    StringBuffer_pushBack(d->out_, ' ');
    return;
  }
}

/// \param line The line of a node.
/// \return whether the node is a list (under an INIT_ATOMIC, perhaps) among the changes of an
///   update, but keeps nothing of the value updated: its holes are zero.
static bool startsFromZero(const InitLine *line) {
  const Init *parent = line->list, *init = Init_valueNode(line->init);
  TypeKind k = QualType_kind(init->type);
  return parent && parent->kind == INIT_LIST && parent->keepHoles && init->kind == INIT_LIST &&
      !init->keepHoles && (k == TY_STRUCT || k == TY_UNION || k == TY_ARRAY);
}

/// Write the line of a node, and put what belongs under it on the stack.
///
/// \param d The dump.
/// \param line The line, taken off the stack; its indentation and prefix are written.
static void writeNode(Dump *d, const InitLine *line) {
  const Init *n = line->init;
  if (!n) {
    StringBuffer_append(d->out_, "zero\n");
    return;
  }
  size_t number = writtenNumber(d, n);
  if (number) {
    StringBuffer_appendSprintf(
        d->out_, "-> #%zu%s\n", number, startsFromZero(line) ? " from zero" : "");
    return;
  }
  switch (n->kind) {
  case INIT_EXPR:
    StringBuffer_append(d->out_, "init ");
    Expr_print(n->u.expr, d->s_->types, false, d->out_);
    break;
  case INIT_STRING:
    StringBuffer_append(d->out_, "string ");
    Expr_print(n->u.string.literal, d->s_->types, false, d->out_);
    StringBuffer_appendSprintf(d->out_, " length=%" PRIu64, n->u.string.length);
    break;
  case INIT_LIST:
    StringBuffer_append(d->out_, "init-list");
    Dump_appendType(d, n->type);
    if (startsFromZero(line))
      StringBuffer_append(d->out_, " from zero");
    break;
  case INIT_UPDATE:
    StringBuffer_append(d->out_, n->u.update.elided ? "update elided" : "update");
    break;
  case INIT_ATOMIC:
    StringBuffer_append(d->out_, "atomic");
    Dump_appendType(d, n->type);
    break;
  }
  if (isNumbered(line)) {
    number = ++d->numberCount_;
    UintptrVoidTable_set(&d->numbers_, (uintptr_t)n, (void *)(uintptr_t)number);
    StringBuffer_appendSprintf(d->out_, " #%zu", number);
  }
  StringBuffer_pushBack(d->out_, '\n');
  if (n->kind == INIT_EXPR || n->kind == INIT_STRING)
    return;
  InitLine body = nodeLine(n, line->depth + 1, LABEL_NONE);
  body.kind = LINE_BODY;
  body.list = line->list;
  GrowableBuffer_append(&d->lines_, &body, sizeof(body));
}

void Dump_appendInit(Dump *d, const Init *init, unsigned depth) {
  InitLine root = nodeLine(init, depth, LABEL_NONE);
  d->lines_.used = 0;
  GrowableBuffer_append(&d->lines_, &root, sizeof(root));
  while (d->lines_.used) {
    d->lines_.used -= sizeof(InitLine);
    InitLine line;
    memcpy(&line, d->lines_.data + d->lines_.used, sizeof(line));
    if (line.kind == LINE_BODY) {
      pushChildren(d, line.init, line.list, line.depth);
      continue;
    }
    Dump_indent(d, line.depth);
    appendLabel(d, &line);
    if (line.kind == LINE_AS)
      StringBuffer_appendSprintf(d->out_, "as in #%zu\n", line.number);
    else
      writeNode(d, &line);
  }
}
