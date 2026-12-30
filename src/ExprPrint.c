/// \file ExprPrint.c
/// The printing of expressions as Clang's StmtPrinter prints them (Expr_print()), for
/// diagnostics (the condition of a failed `_Static_assert`, the operand that is never null of a
/// comparison or condition, the base of an address constant) and type spellings (`typeof (e)`).
/// The tree is walked without recursion: the parts still to print wait on a stack of the
/// printer's own, the next one on top.

#include "Expr.h"

#include "Decl.h"
#include "GrowableBuffer.h"
#include "Init.h"

#include <assert.h>
#include <string.h>

/// What a part of the text still to print is.
typedef enum PrintItemKind {
  /// An expression.
  PRINT_NODE,
  /// A fixed text.
  PRINT_TEXT,
  /// A type, as diagnostics spell it without quotes.
  PRINT_TYPE,
  /// A brace-enclosed initializer as written.
  PRINT_LIST,
} PrintItemKind;

/// A part of the text still to print.
typedef struct PrintItem {
  /// What it is.
  PrintItemKind kind;
  /// PRINT_NODE: the expression.
  const Expr *e;
  /// PRINT_TEXT: the text, NUL-terminated, static or in the compilation's arena.
  const char *text;
  /// PRINT_TYPE: the type.
  QualType type;
  /// PRINT_LIST: the initializer.
  const InitList *list;
} PrintItem;

/// The parts of one node, in the order they are printed, before they go on the stack.
typedef struct PrintParts {
  /// The parts.
  PrintItem items[8];
  /// Their number.
  unsigned count;
} PrintParts;

/// \param parts The parts.
/// \param e An expression to print.
static void addNode(PrintParts *parts, const Expr *e) {
  assert(parts->count < 8 && "room for the part");
  PrintItem it = {PRINT_NODE, e, NULL, {NULL, 0}, NULL};
  parts->items[parts->count++] = it;
}

/// \param parts The parts.
/// \param text A text to print, static.
static void addText(PrintParts *parts, const char *text) {
  assert(parts->count < 8 && "room for the part");
  PrintItem it = {PRINT_TEXT, NULL, text, {NULL, 0}, NULL};
  parts->items[parts->count++] = it;
}

/// \param parts The parts.
/// \param t A type to print.
static void addType(PrintParts *parts, QualType t) {
  assert(parts->count < 8 && "room for the part");
  PrintItem it = {PRINT_TYPE, NULL, NULL, t, NULL};
  parts->items[parts->count++] = it;
}

/// Push the parts on the stack, the first on top.
///
/// \param stack The stack of PrintItem.
/// \param parts The parts.
static void pushParts(GrowableBuffer *stack, const PrintParts *parts) {
  for (unsigned i = parts->count; i-- > 0;)
    GrowableBuffer_append(stack, &parts->items[i], sizeof(PrintItem));
}

// ---------------------------------------------------------------------------------------------
// Literals

/// \param c A character.
/// \param quote The quote of the literal: `'` or `"`.
/// \return its escape sequence among those Clang's escapeCStyle() writes, or NULL.
static const char *escapeOf(uint32_t c, char quote) {
  switch (c) {
  case '\\':
    return "\\\\";
  case '\a':
    return "\\a";
  case '\b':
    return "\\b";
  case '\f':
    return "\\f";
  case '\n':
    return "\\n";
  case '\r':
    return "\\r";
  case '\t':
    return "\\t";
  case '\v':
    return "\\v";
  case '\'':
    return quote == '\'' ? "\\'" : NULL;
  case '"':
    return quote == '"' ? "\\\"" : NULL;
  default:
    return NULL;
  }
}

/// \param c A character.
/// \return whether it is printable ASCII (Clang's isPrintable()).
static bool isPrintableChar(uint32_t c) {
  return c >= 0x20 && c < 0x7f;
}

/// \param encoding An encoding.
/// \return the prefix of a literal of that encoding.
static const char *prefixOf(LiteralEncoding encoding) {
  switch (encoding) {
  case LITERAL_ENCODING_ORDINARY:
    return "";
  case LITERAL_ENCODING_UTF8:
    return "u8";
  case LITERAL_ENCODING_WIDE:
    return "L";
  case LITERAL_ENCODING_UTF16:
    return "u";
  case LITERAL_ENCODING_UTF32:
    return "U";
  }
  return "";
}

/// Print a character literal, as Clang's CharacterLiteral::print() does.
///
/// \param e The literal.
/// \param out Receives the text.
static void printCharLiteral(const Expr *e, StringBuffer *out) {
  LiteralEncoding encoding = (LiteralEncoding)e->u.intLiteral.encoding;
  uint32_t v = (uint32_t)e->u.intLiteral.value.lo;
  StringBuffer_append(out, prefixOf(encoding));
  const char *escaped = escapeOf(v, '\'');
  if (escaped) {
    StringBuffer_appendSprintf(out, "'%s'", escaped);
    return;
  }
  // A sign-extended ordinary character.
  if ((v & ~0xFFu) == ~0xFFu && encoding == LITERAL_ENCODING_ORDINARY)
    v &= 0xFFu;
  if (v < 256 && isPrintableChar(v))
    StringBuffer_appendSprintf(out, "'%c'", (char)v);
  else if (v < 256)
    StringBuffer_appendSprintf(out, "'\\x%02x'", (unsigned)v);
  else if (v <= 0xFFFF)
    StringBuffer_appendSprintf(out, "'\\u%04x'", (unsigned)v);
  else
    StringBuffer_appendSprintf(out, "'\\U%08x'", (unsigned)v);
}

/// \param e A string literal.
/// \param i The index of a code unit.
/// \return the code unit.
static uint32_t codeUnit(const Expr *e, size_t i) {
  LiteralEncoding enc = e->u.string.encoding;
  if (enc == LITERAL_ENCODING_ORDINARY || enc == LITERAL_ENCODING_UTF8)
    return (unsigned char)e->u.string.data[i];
  uint32_t u;
  memcpy(&u, e->u.string.data + i * sizeof(uint32_t), sizeof(u));
  return u;
}

/// Print a string literal, as Clang's StringLiteral::outputString() does.
///
/// \param e The literal.
/// \param out Receives the text.
static void printStringLiteral(const Expr *e, StringBuffer *out) {
  static const char hex[] = "0123456789ABCDEF";
  LiteralEncoding enc = e->u.string.encoding;
  size_t n = e->u.string.length;
  StringBuffer_append(out, prefixOf(enc));
  StringBuffer_pushBack(out, '"');
  size_t lastSlashX = n;
  for (size_t i = 0; i < n; ++i) {
    uint32_t c = codeUnit(e, i);
    const char *escaped = escapeOf(c, '"');
    if (escaped) {
      StringBuffer_append(out, escaped);
      continue;
    }
    // A UTF-16 surrogate pair is one code point.
    if (enc == LITERAL_ENCODING_UTF16 && i != n - 1 && c >= 0xd800 && c <= 0xdbff) {
      uint32_t trail = codeUnit(e, i + 1);
      if (trail >= 0xdc00 && trail <= 0xdfff) {
        c = 0x10000 + ((c - 0xd800) << 10) + (trail - 0xdc00);
        ++i;
      }
    }
    if (c > 0xff) {
      if (enc == LITERAL_ENCODING_WIDE || (c >= 0xd800 && c <= 0xdfff) || c >= 0x110000) {
        StringBuffer_append(out, "\\x");
        int shift = 28;
        while ((c >> shift) == 0)
          shift -= 4;
        for (; shift >= 0; shift -= 4)
          StringBuffer_pushBack(out, hex[(c >> shift) & 15]);
        lastSlashX = i;
        continue;
      }
      if (c > 0xffff) {
        StringBuffer_append(out, "\\U00");
        StringBuffer_pushBack(out, hex[(c >> 20) & 15]);
        StringBuffer_pushBack(out, hex[(c >> 16) & 15]);
      } else {
        StringBuffer_append(out, "\\u");
      }
      for (int shift = 12; shift >= 0; shift -= 4)
        StringBuffer_pushBack(out, hex[(c >> shift) & 15]);
      continue;
    }
    // A hexadecimal digit after a `\x` escape would be part of it.
    if (lastSlashX + 1 == i && c < 128 &&
        ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')))
      StringBuffer_append(out, "\"\"");
    if (isPrintableChar(c)) {
      StringBuffer_pushBack(out, (char)c);
    } else {
      StringBuffer_pushBack(out, '\\');
      StringBuffer_pushBack(out, (char)('0' + ((c >> 6) & 7)));
      StringBuffer_pushBack(out, (char)('0' + ((c >> 3) & 7)));
      StringBuffer_pushBack(out, (char)('0' + (c & 7)));
    }
  }
  StringBuffer_pushBack(out, '"');
}

/// Print an integer literal, its value and the suffix of its type.
///
/// \param e The literal.
/// \param tt The types.
/// \param out Receives the text.
static void printIntLiteral(const Expr *e, TypeTable *tt, StringBuffer *out) {
  char buf[INT128_DECIMAL_SIZE];
  Int128_toDecimal(e->u.intLiteral.value, TypeTable_isSignedInteger(tt, e->type), buf);
  StringBuffer_append(out, buf);
  switch (QualType_kind(e->type)) {
  case TY_UINT:
    StringBuffer_pushBack(out, 'U');
    break;
  case TY_LONG:
    StringBuffer_pushBack(out, 'L');
    break;
  case TY_ULONG:
    StringBuffer_append(out, "UL");
    break;
  case TY_LLONG:
    StringBuffer_append(out, "LL");
    break;
  case TY_ULLONG:
    StringBuffer_append(out, "ULL");
    break;
  default:
    break;
  }
}

/// Print a floating literal, as Clang's PrintFloatingLiteral() does: the value with enough
/// digits to be read back (APFloat::toString()), a `.` if it would read as an integer, and the
/// suffix of its type. A value this host cannot compute is printed as written.
///
/// \param e The literal.
/// \param out Receives the text.
static void printFloatLiteral(const Expr *e, StringBuffer *out) {
  const ConstValue *v = e->u.floatLiteral.value;
  if (!ConstValue_isKnown(v)) {
    StringBuffer_appendSprintf(out, "%.*s", (int)(e->range.end - e->range.start), e->range.start);
    return;
  }
  size_t start = out->length;
  ConstFloat_format(&v->u.f, 2 + ConstFloat_precision(v->u.f.format) * 59 / 196, out);
  bool integral = true;
  for (size_t i = start; i < out->length; ++i) {
    if (!strchr("-0123456789", out->data[i]))
      integral = false;
  }
  if (integral)
    StringBuffer_pushBack(out, '.');
  TypeKind k = QualType_kind(e->type);
  if (k == TY_FLOAT)
    StringBuffer_pushBack(out, 'F');
  else if (k == TY_LDOUBLE)
    StringBuffer_pushBack(out, 'L');
  else if (k == TY_FLOAT16)
    StringBuffer_append(out, "F16");
}

// ---------------------------------------------------------------------------------------------
// Nodes

/// \param spelling The keyword of `sizeof` or `_Alignof` as written.
/// \return the keyword Clang prints: `sizeof`, `_Alignof`, or `__alignof` for the GNU spellings.
static const char *traitSpelling(Keyword spelling) {
  switch (spelling) {
  case KW_sizeof:
    return "sizeof";
  case KW__Alignof:
    return "_Alignof";
  default:
    return "__alignof";
  }
}

/// Print a member access, as Clang's VisitMemberExpr() does: the operator is left out after the
/// access to an anonymous member, and the anonymous member's own name is nothing.
///
/// \param e The member access.
/// \param parts Receives the parts.
static void memberParts(const Expr *e, PrintParts *parts) {
  addNode(parts, e->u.member.base);
  const Expr *base = e->u.member.base;
  bool afterAnonymous = base->kind == EXPR_MEMBER && base->u.member.implicit;
  if (!afterAnonymous)
    addText(parts, e->u.member.arrow ? "->" : ".");
  if (!e->u.member.record.type) {
    addText(parts, e->u.member.name->data);
    return;
  }
  const RecordMember *m = RecordType_member(e->u.member.record, e->u.member.memberIndex);
  if (m->name)
    addText(parts, m->name->data);
}

/// Push operands separated by commas, and the `)` after them.
///
/// \param operands The operands; NULL if there are none.
/// \param count Their number.
/// \param stack The stack of parts still to print.
static void pushOperands(Expr *const *operands, size_t count, GrowableBuffer *stack) {
  // On the stack in reverse, each after its separator.
  PrintItem close = {PRINT_TEXT, NULL, ")", {NULL, 0}, NULL};
  GrowableBuffer_append(stack, &close, sizeof(close));
  for (size_t i = count; i-- > 0;) {
    PrintItem operand = {PRINT_NODE, operands[i], NULL, {NULL, 0}, NULL};
    GrowableBuffer_append(stack, &operand, sizeof(operand));
    if (i) {
      PrintItem comma = {PRINT_TEXT, NULL, ", ", {NULL, 0}, NULL};
      GrowableBuffer_append(stack, &comma, sizeof(comma));
    }
  }
}

/// Print the text of a node that has no children, or expand a node into its parts. The children are
/// listed here again, not taken from Tree_childAt() (Tree.h), as there is text between them: they
/// are in the same order, but for the initializer of a compound literal, printed as written. The
/// second operand of `a ?: b` and the string `__func__` stands for are not printed.
///
/// \param e The node.
/// \param tt The types.
/// \param stack The stack of parts still to print.
/// \param out Receives the text.
static void printNode(const Expr *e, TypeTable *tt, GrowableBuffer *stack, StringBuffer *out) {
  PrintParts parts;
  parts.count = 0;
  switch (e->kind) {
  case EXPR_INT_LITERAL:
    printIntLiteral(e, tt, out);
    return;
  case EXPR_FLOAT_LITERAL:
    printFloatLiteral(e, out);
    return;
  case EXPR_CHAR_LITERAL:
    printCharLiteral(e, out);
    return;
  case EXPR_STRING_LITERAL:
    printStringLiteral(e, out);
    return;
  case EXPR_ENUM_CONST:
    StringBuffer_append(out, Decl_name(e->u.enumConst.decl));
    return;
  case EXPR_DECL_REF:
  case EXPR_OVERLOAD_REF:
    // The empty overload set of a keyword's typo correction has no declaration.
    if (e->u.declRef.decl)
      StringBuffer_append(out, Decl_name(e->u.declRef.decl));
    return;
  case EXPR_PREDEFINED:
    StringBuffer_append(out, PredefinedKind_name(e->u.predefined.kind));
    return;
  case EXPR_PAREN:
    addText(&parts, "(");
    addNode(&parts, e->u.paren.sub);
    addText(&parts, ")");
    break;
  case EXPR_UNARY: {
    ExprOp op = e->u.unary.op;
    const Expr *sub = e->u.unary.operand;
    if (op == EXPR_OP_POST_INC || op == EXPR_OP_POST_DEC) {
      addNode(&parts, sub);
      addText(&parts, ExprOp_spelling(op));
      break;
    }
    addText(&parts, ExprOp_spelling(op));
    // A space where the operator would join the next token, as in Clang.
    const Expr *written = Expr_ignoreParenImpCasts(sub) == sub ? sub : NULL;
    if (op == EXPR_OP_EXTENSION ||
        ((op == EXPR_OP_PLUS || op == EXPR_OP_MINUS) && written && written->kind == EXPR_UNARY))
      addText(&parts, " ");
    addNode(&parts, sub);
    break;
  }
  case EXPR_BINARY:
    addNode(&parts, e->u.binary.lhs);
    addText(&parts, " ");
    addText(&parts, ExprOp_spelling(e->u.binary.op));
    addText(&parts, " ");
    addNode(&parts, e->u.binary.rhs);
    break;
  case EXPR_ASSIGN:
    addNode(&parts, e->u.assign.lhs);
    addText(&parts, " ");
    addText(&parts, ExprOp_spelling(e->u.assign.op));
    addText(&parts, " ");
    addNode(&parts, e->u.assign.rhs);
    break;
  case EXPR_CONDITIONAL:
    addNode(&parts, e->u.conditional.cond);
    if (e->u.conditional.omitted) {
      addText(&parts, " ?: ");
    } else {
      addText(&parts, " ? ");
      addNode(&parts, e->u.conditional.lhs);
      addText(&parts, " : ");
    }
    addNode(&parts, e->u.conditional.rhs);
    break;
  case EXPR_OPAQUE_VALUE:
    addNode(&parts, e->u.opaque.source);
    break;
  case EXPR_CAST:
    addText(&parts, "(");
    addType(&parts, e->u.cast.writtenType);
    addText(&parts, ")");
    addNode(&parts, e->u.cast.operand);
    break;
  case EXPR_IMPLICIT_CAST:
    addNode(&parts, e->u.cast.operand);
    break;
  case EXPR_SIZEOF:
  case EXPR_ALIGNOF:
    addText(&parts, traitSpelling(e->u.trait.spelling));
    if (e->u.trait.isType) {
      addText(&parts, "(");
      addType(&parts, e->u.trait.argType);
      addText(&parts, ")");
    } else {
      addText(&parts, " ");
      addNode(&parts, e->u.trait.argExpr);
    }
    break;
  case EXPR_SUBSCRIPT:
    addNode(&parts, e->u.subscript.lhs);
    addText(&parts, "[");
    addNode(&parts, e->u.subscript.rhs);
    addText(&parts, "]");
    break;
  case EXPR_CALL:
    pushOperands(e->u.call.args, e->u.call.argCount, stack);
    addNode(&parts, e->u.call.callee);
    addText(&parts, "(");
    break;
  case EXPR_MEMBER:
    memberParts(e, &parts);
    break;
  case EXPR_GENERIC: {
    PrintItem close = {PRINT_TEXT, NULL, ")", {NULL, 0}, NULL};
    GrowableBuffer_append(stack, &close, sizeof(close));
    for (unsigned i = e->u.generic.assocCount; i-- > 0;) {
      const GenericAssoc *a = &e->u.generic.assocs[i];
      PrintItem items[4] = {
          {PRINT_TEXT, NULL, ", ", {NULL, 0}, NULL},
          {PRINT_TEXT, NULL, "default", {NULL, 0}, NULL},
          {PRINT_TEXT, NULL, ": ", {NULL, 0}, NULL},
          {PRINT_NODE, a->expr, NULL, {NULL, 0}, NULL}};
      if (a->type.type) {
        items[1].kind = PRINT_TYPE;
        items[1].type = a->type;
      }
      for (unsigned j = 4; j-- > 0;)
        GrowableBuffer_append(stack, &items[j], sizeof(PrintItem));
    }
    addText(&parts, "_Generic(");
    if (e->u.generic.control)
      addNode(&parts, e->u.generic.control);
    else
      addType(&parts, e->u.generic.controlType);
    break;
  }
  case EXPR_CHOOSE:
    addText(&parts, "__builtin_choose_expr(");
    addNode(&parts, e->u.choose.cond);
    addText(&parts, ", ");
    addNode(&parts, e->u.choose.lhs);
    addText(&parts, ", ");
    addNode(&parts, e->u.choose.rhs);
    addText(&parts, ")");
    break;
  case EXPR_OFFSETOF: {
    PrintItem close = {PRINT_TEXT, NULL, ")", {NULL, 0}, NULL};
    GrowableBuffer_append(stack, &close, sizeof(close));
    // A member after the first component printed is preceded by `.`; an anonymous member is
    // not printed.
    unsigned firstPrinted = 0;
    while (firstPrinted < e->u.offsetOf.count &&
           e->u.offsetOf.comps[firstPrinted].kind == OFFSETOF_FIELD &&
           !e->u.offsetOf.comps[firstPrinted].name)
      ++firstPrinted;
    // The components, from the last.
    for (unsigned i = e->u.offsetOf.count; i-- > 0;) {
      const OffsetOfComponent *c = &e->u.offsetOf.comps[i];
      if (c->kind == OFFSETOF_ARRAY) {
        PrintItem items[3] = {
            {PRINT_TEXT, NULL, "[", {NULL, 0}, NULL},
            {PRINT_NODE, c->index, NULL, {NULL, 0}, NULL},
            {PRINT_TEXT, NULL, "]", {NULL, 0}, NULL}};
        for (unsigned j = 3; j-- > 0;)
          GrowableBuffer_append(stack, &items[j], sizeof(PrintItem));
        continue;
      }
      if (!c->name)
        continue;
      PrintItem name = {PRINT_TEXT, NULL, c->name->data, {NULL, 0}, NULL};
      GrowableBuffer_append(stack, &name, sizeof(name));
      if (i > firstPrinted) {
        PrintItem dot = {PRINT_TEXT, NULL, ".", {NULL, 0}, NULL};
        GrowableBuffer_append(stack, &dot, sizeof(dot));
      }
    }
    addText(&parts, "__builtin_offsetof(");
    addType(&parts, e->u.offsetOf.type);
    addText(&parts, ", ");
    break;
  }
  case EXPR_TYPES_COMPATIBLE:
    addText(&parts, "__builtin_types_compatible_p(");
    addType(&parts, e->u.typesCompatible.a);
    addText(&parts, ", ");
    addType(&parts, e->u.typesCompatible.b);
    addText(&parts, ")");
    break;
  case EXPR_TRANSPARENT_UNION:
    // Clang's compound literal of the union.
    addText(&parts, "(");
    addType(&parts, e->type);
    addText(&parts, "){");
    addNode(&parts, e->u.unionArg.operand);
    addText(&parts, "}");
    break;
  case EXPR_COMPOUND_LITERAL: {
    addText(&parts, "(");
    addType(&parts, e->type);
    addText(&parts, ")");
    PrintItem list = {PRINT_LIST, NULL, NULL, {NULL, 0}, e->u.compound.syntax};
    parts.items[parts.count++] = list;
    break;
  }
  case EXPR_VA_ARG:
    addText(&parts, "__builtin_va_arg(");
    addNode(&parts, e->u.vaArg.list);
    addText(&parts, ", ");
    addType(&parts, e->type);
    addText(&parts, ")");
    break;
  case EXPR_RECOVERY:
    pushOperands(e->u.recovery.subs, e->u.recovery.count, stack);
    addText(&parts, "<recovery-expr>(");
    break;
  }
  pushParts(stack, &parts);
}

/// Push the parts of a brace-enclosed initializer as written, as Clang's VisitInitListExpr() and
/// VisitDesignatedInitExpr() print them.
///
/// \param list The initializer.
/// \param stack The stack of parts still to print.
static void pushList(const InitList *list, GrowableBuffer *stack) {
  PrintItem close = {PRINT_TEXT, NULL, "}", {NULL, 0}, NULL};
  GrowableBuffer_append(stack, &close, sizeof(close));
  for (size_t i = list->count; i-- > 0;) {
    const InitItem *item = &list->items[i];
    PrintItem value = item->list ? (PrintItem){PRINT_LIST, NULL, NULL, {NULL, 0}, item->list}
                                 : (PrintItem){PRINT_NODE, item->expr, NULL, {NULL, 0}, NULL};
    GrowableBuffer_append(stack, &value, sizeof(value));
    if (item->desigCount) {
      PrintItem eq = {PRINT_TEXT, NULL, item->gnuColon ? ": " : " = ", {NULL, 0}, NULL};
      GrowableBuffer_append(stack, &eq, sizeof(eq));
    }
    for (unsigned j = item->desigCount; j-- > 0;) {
      const InitDesig *d = &item->desigs[j];
      if (d->kind == INIT_DESIG_FIELD) {
        // A designator sema added through an anonymous member is not printed.
        if (!d->name)
          continue;
        PrintItem name = {PRINT_TEXT, NULL, d->name->name->data, {NULL, 0}, NULL};
        GrowableBuffer_append(stack, &name, sizeof(name));
        if (!item->gnuColon) {
          PrintItem dot = {PRINT_TEXT, NULL, ".", {NULL, 0}, NULL};
          GrowableBuffer_append(stack, &dot, sizeof(dot));
        }
        continue;
      }
      PrintItem parts[5] = {
          {PRINT_TEXT, NULL, "[", {NULL, 0}, NULL},
          {PRINT_NODE, d->firstExpr, NULL, {NULL, 0}, NULL},
          {PRINT_TEXT, NULL, " ... ", {NULL, 0}, NULL},
          {PRINT_NODE, d->lastExpr, NULL, {NULL, 0}, NULL},
          {PRINT_TEXT, NULL, "]", {NULL, 0}, NULL}};
      GrowableBuffer_append(stack, &parts[4], sizeof(PrintItem));
      if (d->kind == INIT_DESIG_RANGE) {
        GrowableBuffer_append(stack, &parts[3], sizeof(PrintItem));
        GrowableBuffer_append(stack, &parts[2], sizeof(PrintItem));
      }
      GrowableBuffer_append(stack, &parts[1], sizeof(PrintItem));
      GrowableBuffer_append(stack, &parts[0], sizeof(PrintItem));
    }
    if (i) {
      PrintItem comma = {PRINT_TEXT, NULL, ", ", {NULL, 0}, NULL};
      GrowableBuffer_append(stack, &comma, sizeof(comma));
    }
  }
  PrintItem open = {PRINT_TEXT, NULL, "{", {NULL, 0}, NULL};
  GrowableBuffer_append(stack, &open, sizeof(open));
}

/// Print the parts on \p stack, the top first, until it is empty.
///
/// \param st The parts.
/// \param tt The types.
/// \param canonicalTypes Whether types are printed canonical.
/// \param out Receives the text.
static void printStack(GrowableBuffer *st, TypeTable *tt, bool canonicalTypes, StringBuffer *out);

void InitList_print(const InitList *list, TypeTable *tt, bool canonicalTypes, StringBuffer *out) {
  GrowableBuffer stack;
  GrowableBuffer_init(&stack, 16 * sizeof(PrintItem));
  pushList(list, &stack);
  printStack(&stack, tt, canonicalTypes, out);
  GrowableBuffer_done(&stack);
}

void Expr_print(const Expr *e, TypeTable *tt, bool canonicalTypes, StringBuffer *out) {
  GrowableBuffer stack;
  GrowableBuffer_init(&stack, 16 * sizeof(PrintItem));
  PrintItem first = {PRINT_NODE, e, NULL, {NULL, 0}, NULL};
  GrowableBuffer_append(&stack, &first, sizeof(first));
  printStack(&stack, tt, canonicalTypes, out);
  GrowableBuffer_done(&stack);
}

void Expr_printArrayBound(const void *sizeExpr, void *tt, StringBuffer *out) {
  Expr_print(sizeExpr, tt, false, out);
}

static void printStack(GrowableBuffer *st, TypeTable *tt, bool canonicalTypes, StringBuffer *out) {
  while (st->used) {
    st->used -= sizeof(PrintItem);
    PrintItem it;
    memcpy(&it, st->data + st->used, sizeof(it));
    switch (it.kind) {
    case PRINT_TEXT:
      StringBuffer_append(out, it.text);
      break;
    case PRINT_TYPE:
      QualType_print(canonicalTypes ? QualType_canonical(it.type) : it.type, out);
      break;
    case PRINT_NODE:
      printNode(it.e, tt, st, out);
      break;
    case PRINT_LIST:
      pushList(it.list, st);
      break;
    }
  }
}
