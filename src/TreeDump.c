/// \file TreeDump.c
/// The text of the typed trees. One walk writes it (TreeWalk): a node writes its line when it is
/// entered; what is in no child of a node (the bounds in a type, the attributes, the holes of an
/// initializer list) is written where its place among the children is.

#include "TreeDumpInternal.h"

#include "Attr.h"
#include "GrowableBuffer.h"
#include "Init.h"
#include "Stmt.h"
#include "Tree.h"

#include <assert.h>
#include <string.h>

/// \param w The writer to initialize.
/// \param d The dump.
/// \param out Receives the lines.
static void TreeWriter_init(TreeWriter *w, TreeDump *d, StringBuffer *out) {
  w->d = d;
  w->out = out;
  StringBuffer_init(&w->placeKeys);
  UintptrVoidTable_initWithCapacity(&w->inTags, 8);
  UintptrVoidTable_initWithCapacity(&w->widths, 8);
}

/// \param w The writer, whose memory is freed.
static void TreeWriter_done(TreeWriter *w) {
  UintptrVoidTable_done(&w->widths);
  UintptrVoidTable_done(&w->inTags);
  StringBuffer_done(&w->placeKeys);
}

// ---------------------------------------------------------------------------------------------
// Lines, keys and values

void TreeWriter_startLine(TreeWriter *w, unsigned depth, const char *kind) {
  StringBuffer_appendSprintf(w->out, "%u\t%s", depth, kind);
}

void TreeWriter_endNode(TreeWriter *w) {
  StringBuffer_appendStringBuffer(w->out, &w->placeKeys);
  StringBuffer_clear(&w->placeKeys);
  StringBuffer_pushBack(w->out, '\n');
}

void TreeDump_appendEscaped(StringBuffer *out, const char *data, size_t length) {
  for (size_t i = 0; i < length; ++i) {
    unsigned char c = (unsigned char)data[i];
    if (c == '\\')
      StringBuffer_append(out, "\\\\");
    else if (c >= 0x20 && c < 0x7f)
      StringBuffer_pushBack(out, (char)c);
    else
      StringBuffer_appendSprintf(out, "\\x%02x", c);
  }
}

void TreeDump_key(StringBuffer *out, const char *name, const char *value) {
  StringBuffer_appendSprintf(out, "\t%s=", name);
  TreeDump_appendEscaped(out, value, strlen(value));
}

void TreeDump_keyNumber(StringBuffer *out, const char *name, uint64_t value) {
  StringBuffer_appendSprintf(out, "\t%s=%llu", name, (unsigned long long)value);
}

void TreeDump_keyFlag(StringBuffer *out, const char *name, bool holds) {
  if (holds)
    StringBuffer_appendSprintf(out, "\t%s=1", name);
}

void TreeWriter_keyInteger(TreeWriter *w, const char *name, QualType type, Int128 value) {
  char digits[INT128_DECIMAL_SIZE];
  Int128_toDecimal(value, TypeTable_isSignedInteger(w->d->s_->types, type), digits);
  TreeDump_key(w->out, name, digits);
}

void TreeDump_keyType(StringBuffer *out, const char *name, QualType type) {
  StringBuffer text;
  StringBuffer_init(&text);
  QualType_print(type, &text);
  TreeDump_key(out, name, text.data);
  StringBuffer_done(&text);
}

void TreeWriter_typeKeys(TreeWriter *w, QualType type) {
  StringBuffer written, desugared;
  StringBuffer_init(&written);
  StringBuffer_init(&desugared);
  QualType_print(type, &written);
  QualType_printDesugared(type, &desugared);
  TreeDump_key(w->out, "type", written.data);
  if (!StringBuffer_equals(&written, &desugared))
    TreeDump_key(w->out, "desugared", desugared.data);
  StringBuffer_done(&desugared);
  StringBuffer_done(&written);
}

/// Append a key and the number of what a pointer stands for.
///
/// \param w The writer.
/// \param name The key.
/// \param entity The first declaration (Decl *) of an entity, or a member without a declaration
///   (RecordMember *).
static void keyNumberOf(TreeWriter *w, const char *name, const void *entity) {
  UintptrVoidTable *numbers = &w->d->numbers_;
  bool isNew;
  UintptrVoidTableEntry *entry = UintptrVoidTable_insertKey(numbers, (uintptr_t)entity, &isNew);
  if (isNew)
    entry->value = (void *)(uintptr_t)UintptrVoidTable_size(numbers);
  TreeDump_keyNumber(w->out, name, (uintptr_t)entry->value);
}

void TreeWriter_keyEntity(TreeWriter *w, const char *name, const Decl *decl) {
  keyNumberOf(w, name, decl->first);
}

void TreeWriter_keyMember(TreeWriter *w, const RecordMember *member) {
  if (member->decl)
    TreeWriter_keyEntity(w, "decl", member->decl);
  else
    keyNumberOf(w, "decl", member);
}

void TreeWriter_keyName(TreeWriter *w, const Decl *decl) {
  if (decl->ident)
    TreeDump_key(w->out, "name", Decl_name(decl));
}

// ---------------------------------------------------------------------------------------------
// Statements

/// \param s A statement, not an expression statement.
/// \return Clang's name of its kind.
static const char *stmtKind(const Stmt *s) {
  switch (s->kind) {
  case STMT_NULL:
    return "NullStmt";
  case STMT_COMPOUND:
    return "CompoundStmt";
  case STMT_DECL:
    return "DeclStmt";
  case STMT_EXPR:
    break;
  case STMT_IF:
    return "IfStmt";
  case STMT_SWITCH:
    return "SwitchStmt";
  case STMT_CASE:
    return "CaseStmt";
  case STMT_DEFAULT:
    return "DefaultStmt";
  case STMT_WHILE:
    return "WhileStmt";
  case STMT_DO:
    return "DoStmt";
  case STMT_FOR:
    return "ForStmt";
  case STMT_LABEL:
    return "LabelStmt";
  case STMT_GOTO:
    return "GotoStmt";
  case STMT_BREAK:
    return "BreakStmt";
  case STMT_CONTINUE:
    return "ContinueStmt";
  case STMT_RETURN:
    return "ReturnStmt";
  case STMT_ATTRIBUTED:
    return "AttributedStmt";
  }
  assert(false && "a statement with a line");
  return "";
}

/// Write the line of a statement and those of the attributes on it.
///
/// \param w The writer.
/// \param s The statement, not an expression statement.
/// \param depth Its depth.
static void writeStmt(TreeWriter *w, const Stmt *s, unsigned depth) {
  TreeWriter_startLine(w, depth, stmtKind(s));
  if (s->kind == STMT_CASE && s->u.caseLabel.constant) {
    const ConstValue *v = s->u.caseLabel.constant;
    TreeWriter_keyInteger(w, "constant", v->type, ConstValue_int(v));
  }
  if (s->kind == STMT_LABEL || s->kind == STMT_GOTO) {
    TreeWriter_keyEntity(w, "label", s->u.label.decl);
    TreeWriter_keyName(w, s->u.label.decl);
  }
  TreeWriter_endNode(w);
  if (s->kind == STMT_LABEL)
    TreeWriter_attrs(w, depth + 1, s->u.label.decl);
  if (s->kind == STMT_ATTRIBUTED) {
    for (const Attr *a = s->u.attributed.attrs; a; a = a->next)
      TreeWriter_attrNamed(w, depth + 1, a->info->name);
  }
}

// ---------------------------------------------------------------------------------------------
// Initializers

/// \param list A list.
/// \return whether its entries have the keys `first` and `last`: that of an array, or of a complex
///   type with its two parts, not with one value of that type or none.
static bool hasElements(const Init *list) {
  TypeKind kind = QualType_kind(list->type);
  return kind == TY_ARRAY || (kind == TY_COMPLEX && Init_slot(list, 1));
}

/// \param list A list.
/// \return the number of subobjects its lines are for: the elements of an array (of one without a
///   bound, up to the last that is set), the members of a structure; 0 for a union, a scalar or a
///   complex value, of which nothing stands for what is not initialized.
static uint64_t subobjectCount(const Init *list) {
  switch (QualType_kind(list->type)) {
  case TY_ARRAY:
    return ArrayType_bound(list->type) == ARRAY_BOUND_CONSTANT ? ArrayType_size(list->type) : 0;
  case TY_STRUCT:
    return RecordType_memberCount(list->type);
  default:
    return 0;
  }
}

/// Write the line of a subobject nothing is written for, or of a run of elements.
///
/// \param w The writer.
/// \param list The list.
/// \param type The type of the subobject or of an element.
/// \param depth The depth of the line.
static void startHole(TreeWriter *w, const Init *list, QualType type, unsigned depth) {
  TreeWriter_startLine(w, depth, list->keepHoles ? "NoInitExpr" : "ImplicitValueInitExpr");
  TreeWriter_typeKeys(w, type);
  TreeDump_key(w->out, "category", "prvalue");
}

/// Write the lines of the subobjects of a list from \p from to before \p to, for which nothing is
/// written.
///
/// \param w The writer.
/// \param list The list.
/// \param from The first one.
/// \param to The one after the last.
/// \param depth The depth of the lines.
static void
writeHoles(TreeWriter *w, const Init *list, uint64_t from, uint64_t to, unsigned depth) {
  if (from >= to)
    return;
  if (hasElements(list)) {
    bool isArray = QualType_kind(list->type) == TY_ARRAY;
    QualType element =
        isArray ? ArrayType_elementAsWritten(list->type) : ComplexType_element(list->type);
    startHole(w, list, element, depth);
    TreeDump_keyNumber(w->out, "first", from);
    TreeDump_keyNumber(w->out, "last", to - 1);
    StringBuffer_pushBack(w->out, '\n');
    return;
  }
  for (uint64_t i = from; i < to; ++i) {
    const RecordMember *m = RecordType_member(list->type, (size_t)i);
    if (RecordMember_isUnnamedBitField(m))
      continue;
    startHole(w, list, m->type, depth);
    StringBuffer_pushBack(w->out, '\n');
  }
}

/// Find where the holes before an entry of a list start: each hole is passed once, for the first
/// entry after it that is none.
///
/// \param list The list.
/// \param k An entry, or the number of entries for the holes at the end.
/// \return the subobject after the last entry before \p k that is no hole.
static uint64_t holesStart(const Init *list, uint64_t k) {
  while (k-- > 0) {
    uint64_t last;
    if (Init_entry(list, k, NULL, &last))
      return last + 1;
  }
  return 0;
}

/// Write what comes before the line of an entry of a list, the holes, and prepare the keys of its
/// place.
///
/// \param w The writer.
/// \param list The list.
/// \param k The entry, not a hole.
/// \param depth The depth of its line.
/// \return whether it has a line: not if it is the same node as the entry before it, for elements
///   that follow those of that one.
static bool startEntry(TreeWriter *w, const Init *list, uint64_t k, unsigned depth) {
  uint64_t first, last;
  const Init *node = Init_entry(list, k, &first, &last);
  bool numbered = hasElements(list);
  if (numbered && k > 0) {
    uint64_t before;
    if (Init_entry(list, k - 1, NULL, &before) == node && before + 1 == first)
      return false;
  }
  if (QualType_kind(list->type) == TY_STRUCT || numbered)
    writeHoles(w, list, holesStart(list, k), first, depth);
  if (!numbered)
    return true;
  uint64_t count = Init_entryCount(list);
  while (++k < count) {
    uint64_t next, nextLast;
    if (Init_entry(list, k, &next, &nextLast) != node || next != last + 1)
      break;
    last = nextLast;
  }
  TreeDump_keyNumber(&w->placeKeys, "first", first);
  TreeDump_keyNumber(&w->placeKeys, "last", last);
  return true;
}

/// Write the line of a node of an initializer; of an expression or a string literal, which have
/// none, prepare the keys for the line of the expression.
///
/// \param w The writer.
/// \param init The node.
/// \param depth Its depth.
static void writeInit(TreeWriter *w, const Init *init, unsigned depth) {
  const char *kind = "";
  switch (init->kind) {
  case INIT_EXPR:
    return;
  case INIT_STRING:
    TreeDump_keyType(&w->placeKeys, "init", init->type);
    return;
  case INIT_LIST:
    kind = "InitListExpr";
    break;
  case INIT_UPDATE:
    kind = "DesignatedInitUpdateExpr";
    break;
  case INIT_ATOMIC:
    kind = "AtomicInitExpr";
    break;
  }
  TreeWriter_startLine(w, depth, kind);
  TreeWriter_typeKeys(w, init->type);
  TreeDump_key(w->out, "category", "prvalue");
  if (init->kind == INIT_LIST) {
    size_t member = init->u.list.unionMember;
    if (QualType_kind(init->type) == TY_UNION && member != SIZE_MAX) {
      const RecordMember *m = RecordType_member(init->type, member);
      TreeDump_key(w->out, "field", m->name ? m->name->data : "");
      TreeWriter_keyMember(w, m);
    }
    TreeDump_keyFlag(w->out, "overridden", init->u.list.overridden != NULL);
  }
  if (init->kind == INIT_UPDATE)
    TreeDump_keyFlag(w->out, "elided", init->u.update.elided);
  TreeWriter_endNode(w);
}

// ---------------------------------------------------------------------------------------------
// The walk

/// A tree being written: that of a declaration or a body, or a bound in a type of the one below it.
typedef struct Frame {
  /// The walk over it.
  TreeWalk walk;
  /// The depth of the next line.
  unsigned depth;
  /// What is left of the type whose bounds are written next; a NULL type for none.
  QualType bounds;
  /// Whether only the bounds of the outermost dimensions of \c bounds are.
  bool outermost;
  /// Whether the node entered last has no line of its own, nor any for what is in it.
  bool leftOut;
} Frame;

/// Start on a tree.
///
/// \param frames The trees being written.
/// \param root Its root.
/// \param depth The depth of the root.
static void pushFrame(GrowableBuffer *frames, TreeRef root, unsigned depth) {
  Frame f = {.depth = depth};
  TreeWalk_init(&f.walk, root);
  GrowableBuffer_append(frames, &f, sizeof(f));
}

/// \param f The tree being written.
/// \return the next bound to write of Frame::bounds; NULL if there is none.
static const Expr *nextBound(Frame *f) {
  if (!f->bounds.type)
    return NULL;
  bool isDimension =
      QualType_typeKind(f->bounds) == TY_ARRAY && QualType_isVariableArray(f->bounds);
  const Expr *bound = f->outermost && !isDimension ? NULL : Tree_nextBound(&f->bounds);
  if (!bound)
    f->bounds.type = NULL;
  return bound;
}

/// \param walk The walk, after \p step.
/// \param step A step.
/// \return the node \p step is a child of; one without a node for the root.
static TreeRef parentOf(const TreeWalk *walk, const TreeStep *step) {
  return step->depth ? TreeWalk_ancestor(walk, 1) : (TreeRef){TREE_STMT, TREE_PART, NULL, 0, 0};
}

/// \param ref A node.
/// \return the expression, NULL if it is another sort of node.
static const Expr *asExpr(TreeRef ref) {
  return ref.sort == TREE_EXPR ? ref.node : NULL;
}

/// \param ref A node.
/// \return the declaration, NULL if it is another sort of node.
static const Decl *asDecl(TreeRef ref) {
  return ref.sort == TREE_DECL ? ref.node : NULL;
}

/// \param ref A node.
/// \return the initializer list, NULL if it is another node.
static const Init *asList(TreeRef ref) {
  const Init *init = ref.sort == TREE_INIT ? ref.node : NULL;
  return init && init->kind == INIT_LIST ? init : NULL;
}

/// \param parent The node \p step is a child of.
/// \param step A step.
/// \return whether it is the expression of an association of a `_Generic`.
static bool isAssociation(TreeRef parent, const TreeStep *step) {
  const Expr *e = asExpr(parent);
  return e && e->kind == EXPR_GENERIC && step->index > 0;
}

/// \param parent The node \p step is a child of.
/// \param step A step at a node that is there.
/// \return by how many levels its children are deeper than it is: by one for each line that stands
///   for it.
static unsigned levelsOf(TreeRef parent, const TreeStep *step) {
  unsigned levels = isAssociation(parent, step) ? 2 : 1;
  switch (step->ref.sort) {
  case TREE_STMT: {
    const Stmt *s = step->ref.node;
    return s->kind == STMT_EXPR ? 0 : 1;
  }
  case TREE_EXPR:
    return levels + (asExpr(step->ref)->kind == EXPR_TRANSPARENT_UNION);
  case TREE_INIT: {
    const Init *init = step->ref.node;
    return init->kind == INIT_EXPR || init->kind == INIT_STRING ? 0 : 1;
  }
  case TREE_DECL:
    return 1;
  }
  assert(false && "unknown sort of node");
  return 1;
}

/// Write what is in the place of a child that is not there.
///
/// \param w The writer.
/// \param parent The node it is a child of.
/// \param depth The depth of its line.
static void writeAbsent(TreeWriter *w, TreeRef parent, unsigned depth) {
  // A hole of a list is written before the next entry, the bounds in a type after the operator.
  const Expr *e = asExpr(parent);
  if (asList(parent) ||
      (e && (e->kind == EXPR_SIZEOF || e->kind == EXPR_ALIGNOF || e->kind == EXPR_OFFSETOF)))
    return;
  // The body of a function is written while it is there.
  const Decl *fn = asDecl(parent);
  if (fn && fn->kind == DECL_FUNCTION) {
    const UintptrVoidTableEntry *body = UintptrVoidTable_find(&w->d->starts_, (uintptr_t)fn);
    if (body) {
      StringBuffer_append(w->out, w->d->bodies_.data + (uintptr_t)body->value);
      return;
    }
  }
  TreeWriter_startLine(w, depth, "null");
  StringBuffer_pushBack(w->out, '\n');
}

/// Write the lines of a node of the walk but for those of its children, and prepare those of the
/// bounds in its type.
///
/// \param w The writer.
/// \param f The tree.
/// \param parent The node it is a child of.
/// \param step The step at the node.
static void enterNode(TreeWriter *w, Frame *f, TreeRef parent, const TreeStep *step) {
  const Init *list = asList(parent);
  if (list && !startEntry(w, list, step->index, f->depth)) {
    TreeWalk_skip(&f->walk);
    f->leftOut = true;
    return;
  }
  bool inAssociation = isAssociation(parent, step);
  if (inAssociation)
    TreeWriter_association(w, asExpr(parent), (unsigned)(step->index - 1), f->depth);
  switch (step->ref.sort) {
  case TREE_STMT: {
    const Stmt *s = step->ref.node;
    if (s->kind != STMT_EXPR)
      writeStmt(w, s, f->depth);
    return;
  }
  case TREE_EXPR: {
    const Expr *e = step->ref.node;
    TreeWriter_expr(w, e, f->depth + inAssociation);
    if ((e->kind == EXPR_SIZEOF || e->kind == EXPR_ALIGNOF) && e->u.trait.isType) {
      f->bounds = e->u.trait.argType;
      f->outermost = true;
    }
    return;
  }
  case TREE_INIT:
    writeInit(w, step->ref.node, f->depth);
    return;
  case TREE_DECL: {
    const Decl *decl = step->ref.node;
    TreeWriter_decl(w, decl, f->depth);
    if (decl->kind == DECL_TYPEDEF) {
      f->bounds = TypedefType_underlying(decl->type);
      f->outermost = false;
    }
    return;
  }
  }
  assert(false && "unknown sort of node");
}

/// Write what comes after the children of a node.
///
/// \param w The writer.
/// \param f The tree.
/// \param ref The node.
/// \param depth The depth of its children.
static void leaveNode(TreeWriter *w, Frame *f, TreeRef ref, unsigned depth) {
  // Without its children it is left right after it was entered.
  if (f->leftOut) {
    f->leftOut = false;
    return;
  }
  const Decl *decl = asDecl(ref);
  if (decl && decl->kind != DECL_TAG)
    TreeWriter_attrs(w, depth, decl);
  const Init *list = asList(ref);
  if (list)
    writeHoles(w, list, holesStart(list, Init_entryCount(list)), subobjectCount(list), depth);
}

/// Write a tree.
///
/// \param w The writer.
/// \param root Its root.
/// \param depth The depth of the root.
static void writeTree(TreeWriter *w, TreeRef root, unsigned depth) {
  GrowableBuffer frames;
  GrowableBuffer_init(&frames, 4 * sizeof(Frame));
  pushFrame(&frames, root, depth);
  while (frames.used) {
    Frame *f = (Frame *)(frames.data + frames.used) - 1;
    const Expr *bound = nextBound(f);
    TreeStep step;
    if (bound) {
      pushFrame(&frames, (TreeRef){TREE_EXPR, TREE_PART, bound, 0, 0}, f->depth);
    } else if (!TreeWalk_next(&f->walk, &step)) {
      TreeWalk_done(&f->walk);
      frames.used -= sizeof(Frame);
    } else {
      TreeRef parent = parentOf(&f->walk, &step);
      if (!step.ref.node) {
        writeAbsent(w, parent, f->depth);
      } else if (step.entering) {
        enterNode(w, f, parent, &step);
        f->depth += levelsOf(parent, &step);
      } else {
        leaveNode(w, f, step.ref, f->depth);
        f->depth -= levelsOf(parent, &step);
      }
    }
  }
  GrowableBuffer_done(&frames);
}

// ---------------------------------------------------------------------------------------------
// The translation unit

void TreeDump_init(TreeDump *d, Sema *s) {
  d->s_ = s;
  StringBuffer_init(&d->bodies_);
  UintptrVoidTable_initWithCapacity(&d->starts_, 8);
  UintptrVoidTable_initWithCapacity(&d->numbers_, 8);
}

void TreeDump_done(TreeDump *d) {
  UintptrVoidTable_done(&d->numbers_);
  UintptrVoidTable_done(&d->starts_);
  StringBuffer_done(&d->bodies_);
}

void TreeDump_addBody(void *context, const Decl *fn) {
  TreeDump *d = context;
  assert(fn->u.function.body && "the observer is told of a body");
  if (SourceMgr_hasErrors(d->s_->sm))
    return;
  // The table has no integers for values.
  void *start = (void *)(uintptr_t)d->bodies_.length;
  UintptrVoidTable_set(&d->starts_, (uintptr_t)fn, start);
  TreeWriter w;
  TreeWriter_init(&w, d, &d->bodies_);
  writeTree(&w, (TreeRef){TREE_STMT, TREE_PART, fn->u.function.body, 0, 0}, 1);
  TreeWriter_done(&w);
  StringBuffer_pushBack(&d->bodies_, '\0');
}

/// Remember what is declared in the braces of a tag: the children of its definition.
///
/// \param w The writer.
/// \param decl A declaration.
static void collectInTag(TreeWriter *w, const Decl *decl) {
  if (!TreeDump_isTagDefinition(decl))
    return;
  for (unsigned k = 0; k < decl->u.tag.childCount; ++k)
    UintptrVoidTable_set(&w->inTags, (uintptr_t)decl->u.tag.children[k], NULL);
}

/// Write a declaration with its line at depth 0, if it has one.
///
/// \param w The writer.
/// \param decl The declaration.
/// \return whether it has one: not one sema made itself, nor a child of a tag.
static bool writeOutermost(TreeWriter *w, const Decl *decl) {
  if (decl->implicit || UintptrVoidTable_find(&w->inTags, (uintptr_t)decl))
    return false;
  writeTree(w, (TreeRef){TREE_DECL, TREE_PART, decl, 0, 0}, 0);
  return true;
}

void TreeDump_print(TreeDump *d, StringBuffer *out) {
  if (SourceMgr_hasErrors(d->s_->sm))
    return;
  StringBuffer_append(out, "trees\n");
  size_t start = out->length;
  TreeWriter w;
  TreeWriter_init(&w, d, out);
  const Scopes *scopes = &d->s_->scopes;
  size_t count = Scope_fileDeclCount(scopes);
  size_t listedCount;
  const ListedTag *listed = Scope_listedTags(scopes, &listedCount);
  for (size_t i = 0; i < count; ++i)
    collectInTag(&w, Scope_fileDecl(scopes, i));
  size_t declarations = 0;
  size_t next = 0;
  for (size_t i = 0; i < count; ++i) {
    // A tag of a declaration list or a parameter comes before what is declared with it.
    for (; next < listedCount && listed[next].fileDeclsBefore <= i; ++next)
      declarations += writeOutermost(&w, listed[next].decl);
    declarations += writeOutermost(&w, Scope_fileDecl(scopes, i));
  }
  // In the initializer of the last object, or in a declaration of tags alone.
  for (; next < listedCount; ++next)
    declarations += writeOutermost(&w, listed[next].decl);
  TreeWriter_done(&w);
  size_t lines = 0;
  for (size_t i = start; i < out->length; ++i)
    lines += out->data[i] == '\n';
  StringBuffer_appendSprintf(
      out,
      "end\tfunctions=%zu\tdeclarations=%zu\tnodes=%zu\n",
      UintptrVoidTable_size(&d->starts_),
      declarations,
      lines);
}
