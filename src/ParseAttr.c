/// \file ParseAttr.c
/// The parser of GNU attribute lists (`__attribute__((...))`, Clang's ParseGNUAttributes()) and
/// of asm labels (`__asm__("name")`, Clang's ParseSimpleAsm() for a label), with Clang 18's
/// syntax errors and recovery.

#include "ParserInternal.h"

#include "StringBuffer.h"

#include <string.h>

/// Expect a `)` where Clang's ExpectAndConsume() does: consume it, or report `expected ')'` at
/// the end of the previous token.
///
/// \param p The parser.
/// \return whether it was there.
static bool expectRParen(Parser *p) {
  if (Parser_tryConsume(p, TOK_RPAREN))
    return true;
  SourceMgr_reportError(p->sm_, p->prevEnd_, "expected ')'");
  return false;
}

/// Parse the string literal that an attribute takes, as Clang's
/// ParseUnevaluatedStringInAttribute() does: parentheses around it are allowed, and anything else
/// is `expected string literal as argument of 'x' attribute`.
///
/// \param p The parser.
/// \param a The attribute.
/// \param out Receives its bytes, decoded (see Parser_parseUnevaluatedString()).
/// \return false after an error (reported).
static bool parseStringArgument(Parser *p, const Attr *a, StringBuffer *out) {
  GrowableBuffer *stack = &p->skipBrackets_;
  size_t base = ParserStack_count(stack, sizeof(ParserBracket));
  bool ok = true;
  while (ok && Parser_kind(p) == TOK_LPAREN) {
    ParserBracket br;
    ok = Parser_openBracket(p, &br);
    if (ok)
      ParserStack_push(stack, &br, sizeof(br));
  }
  if (ok && Parser_kind(p) != TOK_STRING) {
    SourceMgr_reportError(
        p->sm_,
        Parser_tokLoc(p),
        "expected string literal as argument of '%s' attribute",
        a->name->name->str.data);
    ok = false;
  }
  if (ok)
    ok = Parser_parseUnevaluatedString(p, out);
  // As in Clang, each parenthesis is closed after an error too.
  for (size_t i = ParserStack_count(stack, sizeof(ParserBracket)); i-- > base;) {
    ParserBracket br = ((const ParserBracket *)stack->data)[i];
    ParserStack_truncate(stack, i, sizeof(ParserBracket));
    Parser_closeBracket(p, &br);
  }
  return ok;
}

/// Parse an argument of an attribute that is an expression.
///
/// \param p The parser.
/// \param a The attribute.
/// \return the expression, that of `aligned` in the compilation's arena; NULL if nothing is left
///   of it.
static Expr *parseExpressionArgument(Parser *p, const Attr *a) {
  UndeclaredMark open = Sema_openUndeclared(p->sema_);
  EvalContext around = Sema_enterContext(p->sema_, EVAL_PLACE_ONCE);
  BumpAlloc *saved = NULL;
  if (a->kind == ATTR_ALIGNED)
    saved = Sema_setArena(p->sema_, p->sema_->alloc);
  Expr *e = Sema_closeUndeclared(p->sema_, open, Parser_parseAssignmentExpression(p));
  if (a->kind == ATTR_ALIGNED)
    Sema_setArena(p->sema_, saved);
  Sema_leaveContext(p->sema_, around);
  return e;
}

/// \param p The parser, at an identifier.
/// \param a The attribute.
/// \param first Whether it starts the first argument.
/// \return whether the identifier is the argument, not the start of an expression: where the
///   attribute takes an identifier, and, as Clang cannot know, alone as the first argument of an
///   attribute that is unknown or that Clang ignores.
static bool isIdentifierArgument(Parser *p, const Attr *a, bool first) {
  if (!a->info || (a->info->flags & ATTR_FLAG_SILENT)) {
    int next = first ? Parser_peekNext(p)->kind : TOK_EOF;
    return next == TOK_COMMA || next == TOK_RPAREN;
  }
  return (a->info->flags & ATTR_FLAG_IDENTS) || (first && (a->info->flags & ATTR_FLAG_IDENT));
}

/// \param p The parser.
/// \param a The attribute.
/// \param i The number of an argument, without an identifier before it.
/// \return whether it is a string literal.
static bool isStringArgument(const Attr *a, unsigned i) {
  unsigned strings = a->info ? a->info->stringArgs : 0;
  return strings == ATTR_STRINGS_ALL || (i < 8 && (strings >> i & 1));
}

/// Parse the arguments of an attribute, the current token being their `(`, as Clang's
/// ParseAttributeArgsCommon() does (see the table for what each is). After an error in one, the
/// rest is skipped to the `)` and the attribute is dropped.
///
/// \param p The parser.
/// \param a The attribute.
/// \return whether the attribute is kept.
static bool parseArguments(Parser *p, Attr *a) {
  Parser_consume(p);
  bool ok = true;
  // Clang counts the string literals after an identifier from 0.
  unsigned expressions = 0;
  if (Parser_kind(p) != TOK_RPAREN) {
    do {
      bool first = a->argCount == 0;
      AttrArg arg;
      memset(&arg, 0, sizeof(arg));
      arg.range.start = Parser_tokLoc(p);
      if (Parser_kind(p) == TOK_IDENT && isIdentifierArgument(p, a, first)) {
        arg.ident = Parser_tok(p)->u.ident;
        Parser_consume(p);
      } else if (isStringArgument(a, expressions)) {
        StringBuffer sb;
        StringBuffer_init(&sb);
        ok = parseStringArgument(p, a, &sb);
        if (ok && first) {
          char *copy = BumpAlloc_alloc(p->sema_->alloc, sb.length + 1);
          memcpy(copy, sb.data, sb.length + 1);
          arg.string = StringRef_fromData(copy, sb.length);
        }
        StringBuffer_done(&sb);
        ++expressions;
      } else {
        arg.expr = parseExpressionArgument(p, a);
        ok = arg.expr != NULL;
        ++expressions;
      }
      if (!ok)
        break;
      arg.range.end = p->prevEnd_;
      if (first)
        a->arg = arg;
      ++a->argCount;
    } while (Parser_tryConsume(p, TOK_COMMA));
  }
  if (!ok) {
    Parser_skipUntil(p, TOK_RPAREN, 0, PARSER_SKIP_STOP_AT_SEMI);
    return false;
  }
  return expectRParen(p);
}

/// \param kind A token kind.
/// \return whether a token of that kind is an operator that takes an operand after it.
static bool expectsOperand(int kind) {
  if (kind == TOK_SEMI || kind == TOK_COMMA)
    return false;
  return (kind >= TOK_AMP && kind <= TOK_PIPEEQ) || kind == TOK_DIV || kind == TOK_DOT ||
      kind == TOK_ARROW;
}

/// Skip the arguments of an attribute that Clang parses with a parser of its own (see
/// ATTR_FLAG_SKIP_ARGS), whose `(` is consumed, to their `)`,
/// as balanced tokens, with the errors of Clang's parse of them as an expression list that a
/// balanced skip can see, and its recovery:
/// - where an operand is expected (after the `(`, a `,`, an operator, a `(` or `[`), a `[`,
///   `{`, closer, `,`, `;` or the end of the file is `expected expression`; the rest is then
///   skipped to the closer of each bracket still open and to the `)` of the arguments, as each
///   level of Clang's parse skips, not past a `;`;
/// - after an operand, a closer of another kind than the innermost opener's, a `;` or the end of
///   the file is, in a nested bracket, Clang's `expected ')'` with its note (see
///   Parser_closeBracket()), after which the bracket counts as closed; at the level of the
///   arguments, `expected ')'` at the end of the previous token, and nothing is skipped.
/// The numeric constants of `availability`, a version tuple such as `10.12.1` that Clang reads
/// by its spelling, are not converted; the others are, as Clang parses them.
///
/// \param p The parser.
/// \param a The attribute.
/// \return false after an error: the attribute is dropped, as in Clang.
static bool skipAttributeArguments(Parser *p, const Attr *a) {
  bool versions = a->info && strcmp(a->info->name, "availability") == 0;
  if (versions)
    ++p->skipping_;
  GrowableBuffer *stack = &p->skipBrackets_;
  size_t base = ParserStack_count(stack, sizeof(ParserBracket));
  bool operand = Parser_kind(p) != TOK_RPAREN;
  bool ok = true;
  bool exprError = false;
  for (;;) {
    size_t depth = ParserStack_count(stack, sizeof(ParserBracket)) - base;
    int kind = Parser_kind(p);
    const ParserBracket *top =
        depth ? &((const ParserBracket *)stack->data)[base + depth - 1] : NULL;
    int close = top ? top->close : TOK_RPAREN;
    bool closer = kind == TOK_RPAREN || kind == TOK_RBRACKET || kind == TOK_RBRACE;
    if (operand &&
        (closer || kind == TOK_LBRACKET || kind == TOK_LBRACE || kind == TOK_COMMA ||
         kind == TOK_SEMI || kind == TOK_EOF)) {
      Parser_errorExpected(p, "expression");
      ok = false;
      exprError = true;
      break;
    }
    if (kind == close) {
      Parser_consume(p);
      if (!top)
        break;
      ParserStack_truncate(stack, base + depth - 1, sizeof(ParserBracket));
      operand = false;
      continue;
    }
    if (closer || kind == TOK_SEMI || kind == TOK_EOF) {
      if (!top) {
        SourceMgr_reportError(p->sm_, p->prevEnd_, "expected ')'");
        ok = false;
        break;
      }
      ParserBracket br = *top;
      ParserStack_truncate(stack, base + depth - 1, sizeof(ParserBracket));
      Parser_closeBracket(p, &br);
      operand = false;
      continue;
    }
    if (kind == TOK_LPAREN || kind == TOK_LBRACKET || kind == TOK_LBRACE) {
      ParserBracket br;
      if (!Parser_openBracket(p, &br)) {
        ok = false;
        break;
      }
      ParserStack_push(stack, &br, sizeof(br));
      operand = kind != TOK_LBRACE;
      continue;
    }
    bool postfix = !operand && (kind == TOK_PLUSPLUS || kind == TOK_MINUSMINUS);
    operand = kind == TOK_COMMA || (expectsOperand(kind) && !postfix);
    // Nothing is left of an expression with a malformed constant (reported).
    bool unusable = Parser_tok(p)->flags & CTOKEN_FLAG_UNUSABLE;
    Parser_consume(p);
    if (unusable) {
      ok = false;
      exprError = true;
      break;
    }
  }
  if (versions)
    --p->skipping_;
  if (exprError) {
    // Each level of Clang's parse skips to its closer, the innermost first.
    for (size_t i = ParserStack_count(stack, sizeof(ParserBracket)); i-- > base;) {
      const ParserBracket *br = &((const ParserBracket *)stack->data)[i];
      if (!Parser_skipUntil(p, br->close, 0, PARSER_SKIP_STOP_AT_SEMI))
        Parser_abandonBracket(p, br);
    }
    Parser_skipUntil(p, TOK_RPAREN, 0, PARSER_SKIP_STOP_AT_SEMI);
  } else {
    for (size_t i = ParserStack_count(stack, sizeof(ParserBracket)); i-- > base;)
      Parser_abandonBracket(p, &((const ParserBracket *)stack->data)[i]);
  }
  ParserStack_truncate(stack, base, sizeof(ParserBracket));
  return ok;
}

/// Parse one attribute of a list, the current token being its name (an identifier or a
/// keyword), and append it to \p list. One subc rejects is reported here (see ATTR_REJECT).
///
/// \param p The parser.
/// \param list Receives the attribute.
/// \param batch The number of the list of attributes (see Attr::batch).
static void parseAttribute(Parser *p, AttrList *list, unsigned batch) {
  const CToken *tok = Parser_tok(p);
  Attr *a = BumpAlloc_alloc(p->sema_->alloc, sizeof(Attr));
  memset(a, 0, sizeof(*a));
  a->name = tok->u.ident;
  a->loc = tok->range.start;
  a->batch = batch;
  a->info = Attr_lookup(a->name->name->str, TypeTable_target(p->sema_->types));
  a->kind = a->info ? (AttrKind)a->info->kind : ATTR_UNKNOWN;
  Parser_consume(p);
  if (a->info && a->info->action == ATTR_REJECT && a->kind != ATTR_MS_STRUCT) {
    SourceMgr_reportError(
        p->sm_, a->loc, "'%s' attribute is not supported", a->name->name->str.data);
  }
  if (Parser_kind(p) == TOK_LPAREN) {
    bool kept;
    if (a->info && (a->info->flags & ATTR_FLAG_SKIP_ARGS)) {
      Parser_consume(p);
      kept = skipAttributeArguments(p, a);
      a->argCount = 1;
    } else {
      kept = parseArguments(p, a);
    }
    if (!kept)
      return;
  }
  AttrList_append(list, a);
}

/// Report the `(` missing after `__attribute__` or after its first `(` (Clang's `expected '('
/// after 'attribute'`, `expected '(' after '('`, at the end of the previous token), and skip to
/// the next `)`, not past a `;`.
///
/// \param p The parser.
/// \param after What the `(` should follow.
static void missingLParen(Parser *p, const char *after) {
  SourceMgr_reportError(p->sm_, p->prevEnd_, "expected '(' after '%s'", after);
  Parser_skipUntil(p, TOK_RPAREN, 0, PARSER_SKIP_STOP_AT_SEMI);
}

bool Parser_isAttributeStart(Parser *p) {
  return Parser_keyword(p) == KW___attribute__;
}

void Parser_parseAttributes(Parser *p, AttrList *list, unsigned batch) {
  while (Parser_isAttributeStart(p)) {
    Parser_consume(p);
    if (!Parser_tryConsume(p, TOK_LPAREN)) {
      missingLParen(p, "attribute");
      return;
    }
    if (!Parser_tryConsume(p, TOK_LPAREN)) {
      missingLParen(p, "(");
      return;
    }
    do {
      // Clang eats the commas before each attribute: `__attribute__((,,,foo))`.
      while (Parser_tryConsume(p, TOK_COMMA))
        ;
      int kind = Parser_kind(p);
      if (kind != TOK_IDENT && kind != CTOK_KEYWORD)
        break;
      parseAttribute(p, list, batch);
    } while (Parser_kind(p) == TOK_COMMA);
    if (!expectRParen(p))
      Parser_skipUntil(p, TOK_RPAREN, 0, PARSER_SKIP_STOP_AT_SEMI);
    if (!expectRParen(p))
      Parser_skipUntil(p, TOK_RPAREN, 0, PARSER_SKIP_STOP_AT_SEMI);
  }
}

void Parser_parseDeclaratorAttributes(Parser *p, Declarator *d) {
  if (!Parser_isAttributeStart(p))
    return;
  Parser_parseAttributes(p, &d->attrs, d->attrBatches++);
}

/// Give up an asm label after an error, as Clang's ParseSimpleAsm() and
/// ParseAsmAttributesAfterDeclarator() do: when its `(` is open, skip to the `)` (not past a
/// `;`) and consume it; then skip to the next `;`, not consuming it.
///
/// \param p The parser.
/// \param br The `(`, or NULL if it is not open.
static void giveUpAsmLabel(Parser *p, const ParserBracket *br) {
  if (br) {
    if (Parser_skipUntil(
            p, TOK_RPAREN, 0, PARSER_SKIP_STOP_AT_SEMI | PARSER_SKIP_STOP_BEFORE_MATCH)) {
      Parser_consume(p);
    } else {
      Parser_abandonBracket(p, br);
    }
  }
  Parser_skipUntil(p, TOK_SEMI, 0, PARSER_SKIP_STOP_BEFORE_MATCH);
}

bool Parser_parseAsmLabel(Parser *p, Declarator *d) {
  Parser_consume(p);
  // One GNU asm qualifier, which Clang reports and drops outside a function.
  Keyword qual = Parser_keyword(p);
  if (qual == KW_volatile || qual == KW_inline || qual == KW_goto) {
    SourceMgr_reportError(
        p->sm_,
        Parser_tokLoc(p),
        "meaningless '%s' on asm outside function",
        qual == KW_volatile     ? "volatile"
            : qual == KW_inline ? "inline"
                                : "goto");
    Parser_consume(p);
  }
  if (Parser_kind(p) != TOK_LPAREN) {
    SourceMgr_reportError(p->sm_, Parser_tokLoc(p), "expected '(' after 'asm'");
    giveUpAsmLabel(p, NULL);
    return false;
  }
  ParserBracket br;
  if (!Parser_openBracket(p, &br))
    return false;
  const CToken *tok = Parser_tok(p);
  if (tok->kind != TOK_STRING) {
    SourceMgr_reportError(p->sm_, Parser_tokLoc(p), "expected string literal in 'asm'");
    giveUpAsmLabel(p, &br);
    return false;
  }
  bool malformed = (tok->flags & CTOKEN_FLAG_ERROR) != 0;
  LiteralEncoding encoding = tok->u.string.encoding;
  size_t length = tok->u.string.length;
  SMLoc loc = tok->range.start;
  char *label = NULL;
  if (!malformed && encoding == LITERAL_ENCODING_ORDINARY && length) {
    label = BumpAlloc_alloc(p->sema_->alloc, length + 1);
    memcpy(label, tok->u.string.data, length);
    label[length] = 0;
  }
  Parser_consume(p);
  // Clang reports these at the token after the string.
  const char *problem = malformed             ? NULL
      : encoding == LITERAL_ENCODING_WIDE     ? "cannot use wide string literal in 'asm'"
      : encoding != LITERAL_ENCODING_ORDINARY ? "cannot use unicode string literal in 'asm'"
      : !length                               ? "cannot use an empty string literal in 'asm'"
                                              : NULL;
  if (!label) {
    if (problem)
      SourceMgr_reportError(p->sm_, Parser_tokLoc(p), "%s", problem);
    giveUpAsmLabel(p, &br);
    return false;
  }
  d->asmLabel = StringRef_fromData(label, length);
  d->asmLoc = loc;
  Parser_closeBracket(p, &br);
  return true;
}
