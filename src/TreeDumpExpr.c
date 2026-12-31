/// \file TreeDumpExpr.c
/// The lines of the dump of the trees for expressions.

#include "TreeDumpInternal.h"

#include <assert.h>
#include <string.h>

/// \param e An expression.
/// \return Clang's name of its kind.
static const char *exprKind(const Expr *e) {
  switch (e->kind) {
  case EXPR_INT_LITERAL:
    return "IntegerLiteral";
  case EXPR_FLOAT_LITERAL:
    return "FloatingLiteral";
  case EXPR_CHAR_LITERAL:
    return "CharacterLiteral";
  case EXPR_ENUM_CONST:
  case EXPR_DECL_REF:
    return "DeclRefExpr";
  case EXPR_PAREN:
    return "ParenExpr";
  case EXPR_UNARY:
    return "UnaryOperator";
  case EXPR_BINARY:
    return "BinaryOperator";
  case EXPR_CONDITIONAL:
    return e->u.conditional.omitted ? "BinaryConditionalOperator" : "ConditionalOperator";
  case EXPR_OPAQUE_VALUE:
    return "OpaqueValueExpr";
  case EXPR_CAST:
    return "CStyleCastExpr";
  case EXPR_IMPLICIT_CAST:
    return "ImplicitCastExpr";
  case EXPR_SIZEOF:
  case EXPR_ALIGNOF:
    return "UnaryExprOrTypeTraitExpr";
  case EXPR_OVERLOAD_REF:
    return "UnresolvedLookupExpr";
  case EXPR_STRING_LITERAL:
    return "StringLiteral";
  case EXPR_SUBSCRIPT:
    return "ArraySubscriptExpr";
  case EXPR_CALL:
    return "CallExpr";
  case EXPR_MEMBER:
    return "MemberExpr";
  case EXPR_ASSIGN:
    return e->u.assign.op == EXPR_OP_ASSIGN ? "BinaryOperator" : "CompoundAssignOperator";
  case EXPR_GENERIC:
    return "GenericSelectionExpr";
  case EXPR_CHOOSE:
    return "ChooseExpr";
  case EXPR_OFFSETOF:
    return "OffsetOfExpr";
  case EXPR_TYPES_COMPATIBLE:
    return "TypeTraitExpr";
  case EXPR_VA_ARG:
    return "VAArgExpr";
  case EXPR_PREDEFINED:
    return "PredefinedExpr";
  case EXPR_TRANSPARENT_UNION:
  case EXPR_COMPOUND_LITERAL:
    return "CompoundLiteralExpr";
  case EXPR_RECOVERY:
    return "RecoveryExpr";
  }
  assert(false && "unknown expression kind");
  return "";
}

/// Append the encoding of a floating literal.
///
/// \param w The writer.
/// \param v Its value.
static void keyBits(TreeWriter *w, const ConstValue *v) {
  if (!ConstValue_isKnown(v)) {
    TreeDump_key(w->out, "bits", "unknown");
    return;
  }
  unsigned digits = 0;
  switch (v->u.f.format) {
  case TARGET_FLOAT_IEEE_HALF:
    digits = 4;
    break;
  case TARGET_FLOAT_IEEE_SINGLE:
    digits = 8;
    break;
  case TARGET_FLOAT_IEEE_DOUBLE:
    digits = 16;
    break;
  case TARGET_FLOAT_X87_EXTENDED:
    digits = 20;
    break;
  case TARGET_FLOAT_IEEE_QUAD:
    digits = 32;
    break;
  }
  Int128 bits = ConstFloat_toBits(&v->u.f);
  StringBuffer_append(w->out, "\tbits=");
  while (digits-- > 0) {
    uint64_t half = digits < 16 ? bits.lo : bits.hi;
    StringBuffer_pushBack(w->out, "0123456789abcdef"[half >> digits % 16 * 4 & 15]);
  }
}

/// Append the code units of a string literal and its prefix.
///
/// \param w The writer.
/// \param e The literal.
static void stringKeys(TreeWriter *w, const Expr *e) {
  LiteralEncoding encoding = e->u.string.encoding;
  bool bytes = encoding == LITERAL_ENCODING_ORDINARY || encoding == LITERAL_ENCODING_UTF8;
  StringBuffer_append(w->out, "\tunits=");
  for (size_t i = 0; i < e->u.string.length; ++i) {
    uint32_t unit;
    if (bytes)
      unit = (unsigned char)e->u.string.data[i];
    else
      memcpy(&unit, e->u.string.data + i * sizeof(unit), sizeof(unit));
    StringBuffer_appendSprintf(w->out, i ? " %02x" : "%02x", unit);
  }
  if (encoding != LITERAL_ENCODING_ORDINARY)
    TreeDump_key(w->out, "prefix", ParseString_getPrefix(encoding));
}

/// Append a key and what is between the parentheses of a builtin that takes types, as written.
///
/// \param w The writer.
/// \param name The key.
/// \param e The builtin.
static void keyOperands(TreeWriter *w, const char *name, const Expr *e) {
  StringBuffer text;
  StringBuffer_init(&text);
  Expr_print(e, w->d->s_->types, false, &text);
  size_t start = StringBuffer_indexOf(&text, '(', 0) + 1;
  assert(start < text.length && text.data[text.length - 1] == ')' && "a call");
  text.data[text.length - 1] = '\0';
  TreeDump_key(w->out, name, text.data + start);
  StringBuffer_done(&text);
}

/// Append the keys of a reference to a declaration.
///
/// \param w The writer.
/// \param decl The declaration.
static void referenceKeys(TreeWriter *w, const Decl *decl) {
  TreeWriter_keyEntity(w, "decl", decl);
  TreeDump_key(w->out, "declkind", TreeDump_declKind(decl));
  TreeWriter_keyName(w, decl);
  TreeDump_keyType(w->out, "decltype", decl->type);
}

/// Append the keys an expression has besides its type and its category.
///
/// \param w The writer.
/// \param e The expression.
static void exprKeys(TreeWriter *w, const Expr *e) {
  StringBuffer *out = w->out;
  switch (e->kind) {
  case EXPR_INT_LITERAL:
    TreeWriter_keyInteger(w, "value", e->type, e->u.intLiteral.value);
    return;
  case EXPR_CHAR_LITERAL: {
    TreeWriter_keyInteger(w, "value", e->type, e->u.intLiteral.value);
    LiteralEncoding encoding = (LiteralEncoding)e->u.intLiteral.encoding;
    if (encoding != LITERAL_ENCODING_ORDINARY)
      TreeDump_key(out, "prefix", ParseString_getPrefix(encoding));
    return;
  }
  case EXPR_FLOAT_LITERAL:
    keyBits(w, e->u.floatLiteral.value);
    return;
  case EXPR_STRING_LITERAL:
    stringKeys(w, e);
    return;
  case EXPR_ENUM_CONST:
    referenceKeys(w, e->u.enumConst.decl);
    return;
  case EXPR_DECL_REF:
    referenceKeys(w, e->u.declRef.decl);
    return;
  case EXPR_OVERLOAD_REF:
    if (e->u.declRef.decl)
      TreeWriter_keyName(w, e->u.declRef.decl);
    return;
  case EXPR_UNARY:
    TreeDump_key(out, "op", ExprOp_spelling(e->u.unary.op));
    TreeDump_keyFlag(
        out, "postfix", e->u.unary.op == EXPR_OP_POST_INC || e->u.unary.op == EXPR_OP_POST_DEC);
    return;
  case EXPR_BINARY:
    TreeDump_key(out, "op", ExprOp_spelling(e->u.binary.op));
    return;
  case EXPR_ASSIGN:
    TreeDump_key(out, "op", ExprOp_spelling(e->u.assign.op));
    if (e->u.assign.op != EXPR_OP_ASSIGN)
      TreeDump_keyType(out, "compute", e->u.assign.computeType);
    return;
  case EXPR_CAST:
  case EXPR_IMPLICIT_CAST:
    TreeDump_key(out, "cast", CastKind_name(e->u.cast.castKind));
    return;
  case EXPR_SIZEOF:
  case EXPR_ALIGNOF: {
    bool isStandard = e->u.trait.spelling == KW__Alignof;
    const char *alignName = isStandard ? "alignof" : "__alignof";
    TreeDump_key(out, "name", e->kind == EXPR_SIZEOF ? "sizeof" : alignName);
    if (e->u.trait.isType)
      TreeDump_keyType(out, "argtype", e->u.trait.argType);
    return;
  }
  case EXPR_MEMBER: {
    const RecordMember *m = RecordType_member(e->u.member.record, e->u.member.memberIndex);
    TreeDump_key(out, "name", m->name ? m->name->data : "");
    TreeDump_keyFlag(out, "arrow", e->u.member.arrow);
    TreeDump_keyNumber(out, "index", e->u.member.memberIndex);
    TreeWriter_keyMember(w, m);
    return;
  }
  case EXPR_GENERIC:
    if (!e->u.generic.control)
      TreeDump_keyType(out, "controltype", e->u.generic.controlType);
    return;
  case EXPR_CHOOSE:
    TreeDump_keyNumber(out, "chosen", e->u.choose.chooseLhs ? 1 : 2);
    return;
  case EXPR_OFFSETOF:
    keyOperands(w, "of", e);
    return;
  case EXPR_TYPES_COMPATIBLE:
    keyOperands(w, "types", e);
    return;
  case EXPR_PREDEFINED:
    TreeDump_key(out, "name", PredefinedKind_name(e->u.predefined.kind));
    return;
  case EXPR_PAREN:
  case EXPR_CONDITIONAL:
  case EXPR_OPAQUE_VALUE:
  case EXPR_SUBSCRIPT:
  case EXPR_CALL:
  case EXPR_VA_ARG:
  case EXPR_TRANSPARENT_UNION:
  case EXPR_COMPOUND_LITERAL:
  case EXPR_RECOVERY:
    return;
  }
  assert(false && "unknown expression kind");
}

/// \param e An expression.
/// \param isAddress Set to whether it is the address of the set.
/// \return whether it is a set of overloaded functions of which none was chosen, in parentheses or
///   after `&` or `__extension__`.
static bool isOverOverloadSet(const Expr *e, bool *isAddress) {
  *isAddress = false;
  while (e->kind == EXPR_PAREN || e->kind == EXPR_UNARY) {
    if (e->kind == EXPR_PAREN) {
      e = e->u.paren.sub;
      continue;
    }
    if (e->u.unary.op != EXPR_OP_ADDR && e->u.unary.op != EXPR_OP_EXTENSION)
      return false;
    *isAddress |= e->u.unary.op == EXPR_OP_ADDR;
    e = e->u.unary.operand;
  }
  return e->kind == EXPR_OVERLOAD_REF;
}

void TreeWriter_expr(TreeWriter *w, const Expr *e, unsigned depth) {
  TreeWriter_startLine(w, depth, exprKind(e));
  // A set of functions has no type of its own; that of the node is that of one of them.
  bool isAddress;
  if (isOverOverloadSet(e, &isAddress)) {
    if (e->kind != EXPR_OVERLOAD_REF) {
      TreeDump_key(w->out, "type", "<overloaded function type>");
      TreeDump_key(w->out, "category", isAddress ? "prvalue" : "lvalue");
    }
  } else {
    TreeWriter_typeKeys(w, e->type);
    TreeDump_key(w->out, "category", e->category == VALUE_LVALUE ? "lvalue" : "prvalue");
  }
  exprKeys(w, e);
  TreeWriter_endNode(w);
  if (e->kind != EXPR_TRANSPARENT_UNION)
    return;
  TreeWriter_startLine(w, depth + 1, "InitListExpr");
  TreeWriter_typeKeys(w, e->type);
  TreeDump_key(w->out, "category", "prvalue");
  const RecordMember *m = RecordType_member(e->type, e->u.unionArg.memberIndex);
  TreeDump_key(w->out, "field", m->name ? m->name->data : "");
  TreeWriter_keyMember(w, m);
  StringBuffer_pushBack(w->out, '\n');
}

void TreeWriter_association(TreeWriter *w, const Expr *e, unsigned i, unsigned depth) {
  const GenericAssoc *assoc = &e->u.generic.assocs[i];
  TreeWriter_startLine(w, depth, "Association");
  if (assoc->type.type)
    TreeWriter_typeKeys(w, assoc->type);
  TreeDump_keyFlag(w->out, "selected", i == e->u.generic.selected);
  StringBuffer_pushBack(w->out, '\n');
}
