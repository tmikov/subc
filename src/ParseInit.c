/// \file ParseInit.c
/// The parser of initializers (C11 6.7.9) and compound literals (6.5.2.5), as Clang's
/// ParseBraceInitializer() and ParseInitializerWithPotentialDesignator() parse them: a
/// brace-enclosed list is read whole, with its designators, into an InitList (Init.h), which sema
/// then checks against the type it initializes.
///
/// Nested lists recurse, under the bracket limit; the items and designators of the lists being
/// parsed wait on stacks of the parser's own (Parser::initItems_, Parser::initDesigs_).

#include "ParserInternal.h"

#include <string.h>

/// Parse the value of an item: a brace-enclosed list, or an assignment-expression.
///
/// \param p The parser.
/// \param item Receives the value.
/// \return false if nothing is left of it.
static bool parseValue(Parser *p, InitItem *item) {
  if (Parser_kind(p) == TOK_LBRACE) {
    item->list = Parser_parseBraceInitializer(p);
    return item->list != NULL;
  }
  item->expr = Parser_parseAssignmentExpression(p);
  return item->expr != NULL;
}

/// Parse the index of an array designator, or the first or last of a range, the expression as
/// Clang's ParseAssignmentExpression() (the first) or ParseConstantExpression() (the last)
/// reads it; if nothing is left of it, the rest is skipped up to and including the `]`, not past a
/// `;` nor past the `}` of the list, even as the first token skipped (`{ [i[1] }`): the list then
/// ends there and what follows it is parsed, where Clang skips the rest of the file.
///
/// \param p The parser.
/// \param last Whether it is the last index of a range.
/// \param e Receives the expression, or NULL if nothing is left of it.
/// \return whether \p e is one.
static bool parseIndex(Parser *p, bool last, Expr **e) {
  *e = last ? Parser_parseConstantExpression(p) : Parser_parseAssignmentExpression(p);
  if (*e)
    return true;
  Parser_skipUntil(
      p, TOK_RBRACKET, TOK_RBRACE, PARSER_SKIP_STOP_AT_SEMI | PARSER_SKIP_STOP_BEFORE_MATCH);
  Parser_tryConsume(p, TOK_RBRACKET);
  return false;
}

/// Parse the designators of an item, the current token being its first: GNU `name:`, or `.name`
/// and `[index]` (GNU `[first ... last]`, with Clang's extension warning at the `...`) in any
/// number, then the `=` (Clang's `expected '=' or another designator` at what follows, but after a
/// single array designator, which is GNU's `[index] value`, with Clang's warning); a `.` must be
/// followed by a name (Clang's `expected a field designator, such as '.field = 4'`). The
/// designators go to the arena of the initializer (Sema::cur).
///
/// \param p The parser.
/// \param item Receives the designators.
/// \return false after an error.
static bool parseDesignators(Parser *p, InitItem *item);

/// Push the `.name` and `[index]` designators of an item on Parser::initDesigs_, above those of
/// the items being parsed around it: an index may hold a compound literal whose own designators
/// go above them, and leave the stack as it found it.
///
/// \param p The parser.
/// \return false after an error.
static bool pushDesignators(Parser *p) {
  GrowableBuffer *stack = &p->initDesigs_;
  while (Parser_kind(p) == TOK_DOT || Parser_kind(p) == TOK_LBRACKET) {
    InitDesig d;
    memset(&d, 0, sizeof(d));
    if (Parser_kind(p) == TOK_DOT) {
      d.kind = INIT_DESIG_FIELD;
      d.dotLoc = Parser_consume(p).start;
      if (Parser_kind(p) != TOK_IDENT) {
        SourceMgr_reportError(
            p->sm_, Parser_tokLoc(p), "expected a field designator, such as '.field = 4'");
        return false;
      }
      d.name = Parser_tok(p)->u.ident;
      d.nameLoc = Parser_consume(p).start;
      ParserStack_push(stack, &d, sizeof(d));
      continue;
    }
    ParserBracket br;
    if (!Parser_openBracket(p, &br))
      return false;
    d.kind = INIT_DESIG_INDEX;
    d.lbracketLoc = br.openLoc;
    if (!parseIndex(p, false, &d.firstExpr))
      return false;
    if (Parser_kind(p) == TOK_DOTDOTDOT) {
      SourceMgr_reportWarning(
          p->sm_, Parser_tokLoc(p), WARN_GNU_ARRAY_RANGE, "use of GNU array range extension");
      d.kind = INIT_DESIG_RANGE;
      d.ellipsisLoc = Parser_consume(p).start;
      if (!parseIndex(p, true, &d.lastExpr))
        return false;
    }
    d.rbracketLoc = Parser_kind(p) == TOK_RBRACKET ? Parser_tokLoc(p) : p->prevEnd_;
    Parser_closeBracket(p, &br);
    ParserStack_push(stack, &d, sizeof(d));
  }
  return true;
}

static bool parseDesignators(Parser *p, InitItem *item) {
  if (Parser_kind(p) == TOK_IDENT) {
    InitDesig d;
    memset(&d, 0, sizeof(d));
    d.kind = INIT_DESIG_FIELD;
    const CToken *name = Parser_tok(p);
    d.name = name->u.ident;
    d.nameLoc = name->range.start;
    Parser_consume(p);
    Parser_consume(p);
    SourceMgr_reportWarning(
        p->sm_,
        d.nameLoc,
        WARN_GNU_OLD_STYLE_DESIGNATOR,
        "use of GNU old-style field designator extension");
    item->gnuColon = true;
    item->desigs = BumpAlloc_alloc(p->sema_->cur, sizeof(InitDesig));
    item->desigs[0] = d;
    item->desigCount = 1;
    return true;
  }
  GrowableBuffer *stack = &p->initDesigs_;
  size_t base = ParserStack_count(stack, sizeof(InitDesig));
  bool ok = pushDesignators(p);
  size_t count = ParserStack_count(stack, sizeof(InitDesig)) - base;
  if (ok) {
    item->desigs = BumpAlloc_alloc(p->sema_->cur, count * sizeof(InitDesig));
    memcpy(item->desigs, (const InitDesig *)stack->data + base, count * sizeof(InitDesig));
    item->desigCount = (unsigned)count;
  }
  ParserStack_truncate(stack, base, sizeof(InitDesig));
  if (!ok)
    return false;
  if (Parser_tryConsume(p, TOK_EQ))
    return true;
  if (count == 1 && item->desigs[0].kind != INIT_DESIG_FIELD) {
    SourceMgr_reportWarning(
        p->sm_,
        Parser_tokLoc(p),
        WARN_GNU_MISSING_EQUAL_DESIGNATOR,
        "use of GNU 'missing =' extension in designator");
    return true;
  }
  SourceMgr_reportError(p->sm_, Parser_tokLoc(p), "expected '=' or another designator");
  return false;
}

/// Check the indexes of the array designators of an item once its value is parsed, as Clang's
/// ActOnDesignatedInitializer() does (see Sema_checkDesignatorIndex()); a range whose last index
/// is below its first is `array designator range [3, 1] is empty` at its `...`.
///
/// \param p The parser.
/// \param item The item.
/// \return false after an error.
static bool checkIndexes(Parser *p, InitItem *item) {
  bool ok = true;
  for (unsigned i = 0; i < item->desigCount; ++i) {
    InitDesig *d = &item->desigs[i];
    if (d->kind == INIT_DESIG_FIELD)
      continue;
    bool first = Sema_checkDesignatorIndex(p->sema_, d->firstExpr, &d->first);
    if (d->kind == INIT_DESIG_INDEX) {
      ok = ok && first;
      continue;
    }
    bool last = Sema_checkDesignatorIndex(p->sema_, d->lastExpr, &d->last);
    if (!first || !last) {
      ok = false;
      continue;
    }
    if (Expr_hasFlag(d->firstExpr, EXPR_FLAG_VALUE_UNKNOWN) ||
        Expr_hasFlag(d->lastExpr, EXPR_FLAG_VALUE_UNKNOWN))
      continue;
    if (d->last < d->first) {
      SourceMgr_reportError(
          p->sm_,
          d->ellipsisLoc,
          "array designator range [%llu, %llu] is empty",
          (unsigned long long)d->first,
          (unsigned long long)d->last);
      ok = false;
    }
  }
  return ok;
}

/// Parse the parts of an item of a brace-enclosed list: designators, if the current token may start
/// them (a `.`, a `[`, a name followed by `:`), and the value.
///
/// \param p The parser.
/// \param item Receives the item.
/// \return false if the item is wrong for a reason of its own.
static bool parseItemParts(Parser *p, InitItem *item) {
  memset(item, 0, sizeof(*item));
  int kind = Parser_kind(p);
  bool designated = kind == TOK_DOT || kind == TOK_LBRACKET ||
      (kind == TOK_IDENT && Parser_peekNext(p)->kind == TOK_COLON);
  if (!designated)
    return parseValue(p, item);
  if (!parseDesignators(p, item))
    return false;
  bool value = parseValue(p, item);
  return checkIndexes(p, item) && value;
}

/// Parse an item of a brace-enclosed list and put it on the parser's stack of items. It is a place
/// of its own, where what waits in it is reported, unless it is wrong for a reason of its own.
/// Nothing is left of one with an undeclared identifier, in its designators too.
///
/// \param p The parser.
/// \return false if nothing is left of it.
static COMPILER_NEVER_INLINE bool parseItem(Parser *p) {
  UndeclaredMark open = Sema_openUndeclared(p->sema_);
  InitItem item;
  bool ok = parseItemParts(p, &item);
  if (ok) {
    Sema_reportWaitingTypos(p->sema_, open);
    ok = !Sema_hasUndeclared(p->sema_, open);
  } else {
    Sema_loseWaitingTypos(p->sema_, open);
  }
  // The names corrected in it are taken too.
  Sema_closeUndeclared(p->sema_, open, NULL);
  if (ok)
    ParserStack_push(&p->initItems_, &item, sizeof(item));
  return ok;
}

InitList *Parser_parseBraceInitializer(Parser *p) {
  ParserBracket br;
  if (!Parser_openBracket(p, &br))
    return NULL;
  InitList *list = BumpAlloc_alloc(p->sema_->cur, sizeof(InitList));
  memset(list, 0, sizeof(*list));
  list->lbrace = br.openLoc;
  if (Parser_kind(p) == TOK_RBRACE) {
    SourceMgr_reportWarning(
        p->sm_,
        br.openLoc,
        WARN_C23_EMPTY_INITIALIZER,
        "use of an empty initializer is a C23 extension");
    list->rbrace = Parser_consume(p).start;
    list->end = p->prevEnd_;
    return list;
  }
  GrowableBuffer *stack = &p->initItems_;
  size_t base = ParserStack_count(stack, sizeof(InitItem));
  bool ok = true;
  for (;;) {
    if (!parseItem(p)) {
      ok = false;
      if (Parser_kind(p) != TOK_COMMA) {
        Parser_skipUntil(p, TOK_RBRACE, 0, PARSER_SKIP_STOP_BEFORE_MATCH);
        break;
      }
    }
    if (p->cutOff_ || !Parser_tryConsume(p, TOK_COMMA) || Parser_kind(p) == TOK_RBRACE)
      break;
  }
  size_t count = ParserStack_count(stack, sizeof(InitItem)) - base;
  list->rbrace = Parser_kind(p) == TOK_RBRACE ? Parser_tokLoc(p) : p->prevEnd_;
  BracketEnd end = Parser_endBracket(p, &br);
  list->end = p->prevEnd_;
  bool closed = end == BRACKET_CLOSED || end == BRACKET_CLOSED_AFTER_SEMI;
  if (count) {
    list->items = BumpAlloc_alloc(p->sema_->cur, count * sizeof(InitItem));
    memcpy(list->items, (const InitItem *)stack->data + base, count * sizeof(InitItem));
  }
  list->count = count;
  ParserStack_truncate(stack, base, sizeof(InitItem));
  if (!ok || !closed)
    return NULL;
  Sema_finishInitList(list);
  return list;
}

Expr *Parser_parseCompoundLiteral(Parser *p, QualType type, SMLoc lparen) {
  InitList *list = Parser_parseBraceInitializer(p);
  return list ? Sema_actOnCompoundLiteral(p->sema_, lparen, type, list) : NULL;
}
