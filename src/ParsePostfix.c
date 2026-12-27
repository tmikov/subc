/// \file ParsePostfix.c
/// The parser of primary and postfix expressions (C11 6.5.1, 6.5.2): literals, identifiers,
/// parenthesized expressions, GNU statement expressions (reported), string
/// literals, `_Generic`, the builtins that are keywords (`__builtin_offsetof`,
/// `__builtin_va_arg`, `__builtin_types_compatible_p`, `__builtin_choose_expr`), the predefined
/// identifiers (`__func__`), then the postfix
/// operators: subscripts, calls, member access, `++` and `--`, with Clang 18's syntax errors and
/// recovery.
///
/// A chain of postfix operators is parsed by a loop; only the brackets of subscripts, calls and
/// builtins recurse, bounded by the bracket limit. Their elements wait on stacks of the parser's
/// own (Parser::callArgs_, Parser::genericAssocs_, Parser::offsetofParts_), copied once complete.

#include "ParserInternal.h"

#include <string.h>

/// Parse a type name (C11 6.7.7) and make its type, the parse kept off the machine stack: a
/// type name may recurse (`int[sizeof(...)]`).
///
/// \param p The parser.
/// \param type Receives the type.
/// \param typeLoc Receives where its type specifier is (Clang's TypeLoc begin: the qualifiers
///   are not part of it); may be NULL.
/// \param tagLoc Receives the name (or the keyword) of the structure, union or enumeration the
///   type name defines, NULL if it defines none; may be NULL.
/// \return what the type name gives.
static COMPILER_NEVER_INLINE TypeNameResult
parseTypeName(Parser *p, QualType *type, SMLoc *typeLoc, SMLoc *tagLoc) {
  ParsedTypeName *tn = FixedSizePool_alloc(&p->frames_);
  Parser_beginOperandTypeName(p, tn);
  if (tagLoc) {
    const DeclSpec *ds = &tn->ds;
    *tagLoc = NULL;
    if (ds->tagDefinition && ds->tagDecl)
      *tagLoc = ds->tagDecl->ident ? ds->tagDecl->nameRange.start : ds->typeLoc;
  }
  if (typeLoc)
    *typeLoc = DeclSpec_typeLoc(&tn->ds);
  TypeNameResult result = Parser_endTypeName(p, tn, type);
  FixedSizePool_free(&p->frames_, tn);
  return result;
}

/// Give up a builtin's parentheses after an error, as Clang's SkipUntil(r_paren, StopAtSemi)
/// does: skip to its `)`, consumed, not past a `;`.
///
/// \param p The parser.
/// \param br The `(`.
/// \return NULL, the expression.
static Expr *skipToCloseParen(Parser *p, const ParserBracket *br) {
  // The `)` that is found may be that of another bracket, still to be consumed then.
  if (!Parser_skipUntil(p, TOK_RPAREN, 0, PARSER_SKIP_STOP_AT_SEMI))
    Parser_abandonBracket(p, br);
  return NULL;
}

/// Consume a token of kind \p kind, else Clang's `expected X` at the end of the previous token,
/// as its ExpectAndConsume() reports it.
///
/// \param p The parser.
/// \param kind The token kind.
/// \param what Its spelling in the message: `','`, `':'`, `'('`.
/// \return whether it was there.
static bool expectAndConsume(Parser *p, int kind, const char *what) {
  if (Parser_tryConsume(p, kind))
    return true;
  SourceMgr_reportError(p->sm_, p->prevEnd_, "expected %s", what);
  return false;
}

/// Consume a `,`, else Clang's `expected ','` at the end of the previous token.
///
/// \param p The parser.
/// \return whether it was there.
static bool expectComma(Parser *p) {
  return expectAndConsume(p, TOK_COMMA, "','");
}

/// Open the `(` after a keyword, else Clang's `expected '('` at the end of the keyword.
///
/// \param p The parser.
/// \param br Receives the bracket.
/// \return false if it is missing or the parse was cut off.
static bool openParen(Parser *p, ParserBracket *br) {
  if (Parser_kind(p) != TOK_LPAREN) {
    SourceMgr_reportError(p->sm_, p->prevEnd_, "expected '('");
    return false;
  }
  return Parser_openBracket(p, br);
}

/// Consume the `(` after the keyword of a builtin, else Clang's `expected '(' after 'kw'` at the
/// end of the keyword.
///
/// \param p The parser.
/// \param kw The keyword as written.
/// \param br Receives the bracket.
/// \return false if it is missing or the parse was cut off.
static bool openAfterKeyword(Parser *p, const char *kw, ParserBracket *br) {
  if (Parser_kind(p) != TOK_LPAREN) {
    SourceMgr_reportError(p->sm_, p->prevEnd_, "expected '(' after '%s'", kw);
    return false;
  }
  return Parser_openBracket(p, br);
}

/// Check the `)` that ends a builtin as Clang does without matching it: if it is not the current
/// token, `expected ')'` there, without a note, and the bracket is given up.
///
/// \param p The parser.
/// \param br The `(`.
/// \return whether it was there (consumed).
static bool expectCloseParen(Parser *p, const ParserBracket *br) {
  if (Parser_kind(p) == TOK_RPAREN) {
    Parser_closeBracket(p, br);
    return true;
  }
  Parser_errorExpected(p, "')'");
  Parser_abandonBracket(p, br);
  return false;
}

// ---------------------------------------------------------------------------------------------
// Builtins and _Generic

/// Parse `_Generic ( assignment-expression , generic-assoc-list )` (C11 6.5.1.1), the current
/// token being `_Generic`, as Clang's ParseGenericSelectionExpression() does: a type name as the
/// controlling operand (Clang's extension `passing a type argument as the first operand to
/// '_Generic' is a Clang extension` at its type specifier), the controlling expression not
/// evaluated, a second `default` Clang's `duplicate default generic association` with its note.
///
/// \param p The parser.
/// \return the expression, or NULL if nothing is left of it.
static COMPILER_NEVER_INLINE Expr *parseGeneric(Parser *p) {
  SMLoc kwLoc = Parser_consume(p).start;
  ParserBracket br;
  if (!openParen(p, &br))
    return NULL;
  Expr *control = NULL;
  QualType controlType = {NULL, 0};
  SMLoc controlLoc = Parser_tokLoc(p);
  if (Parser_isTypeNameStart(p, Parser_tok(p))) {
    if (parseTypeName(p, &controlType, &controlLoc, NULL) != TYPE_NAME_VALID)
      return skipToCloseParen(p, &br);
    SourceMgr_reportWarning(
        p->sm_,
        controlLoc,
        WARN_GENERIC_TYPE_EXTENSION,
        "passing a type argument as the first operand to '_Generic' is a Clang extension");
  } else {
    UndeclaredMark open = Sema_openUndeclared(p->sema_);
    EvalContext around = Sema_enterContext(p->sema_, EVAL_PLACE_CONTROL);
    control = Parser_parseAssignmentExpression(p);
    Sema_leaveContext(p->sema_, around);
    control = Sema_closeUndeclared(p->sema_, open, control);
    if (!control)
      return skipToCloseParen(p, &br);
  }
  if (!expectComma(p))
    return skipToCloseParen(p, &br);
  GrowableBuffer *stack = &p->genericAssocs_;
  size_t base = ParserStack_count(stack, sizeof(GenericAssoc));
  SMLoc defaultLoc = NULL;
  Expr *result = NULL;
  do {
    GenericAssoc a;
    memset(&a, 0, sizeof(a));
    a.typeRange.start = Parser_tokLoc(p);
    if (Parser_keyword(p) == KW_default) {
      if (defaultLoc) {
        SourceMgr_reportError(p->sm_, Parser_tokLoc(p), "duplicate default generic association");
        SourceMgr_reportNote(p->sm_, defaultLoc, "previous default generic association is here");
        goto fail;
      }
      defaultLoc = a.typeRange.start;
      Parser_consume(p);
    } else if (!Parser_isTypeNameStart(p, Parser_tok(p))) {
      SourceMgr_reportError(p->sm_, Parser_tokLoc(p), "expected a type");
      goto fail;
    } else {
      // The `:` after the type name is the association's: `enum E: 1`.
      bool colonTaken = Parser_setColonTaken(p, true);
      TypeNameResult name = parseTypeName(p, &a.type, &a.typeRange.start, NULL);
      Parser_setColonTaken(p, colonTaken);
      if (name != TYPE_NAME_VALID)
        goto fail;
    }
    a.typeRange.end = p->prevEnd_;
    if (!expectAndConsume(p, TOK_COLON, "':'"))
      goto fail;
    UndeclaredMark open = Sema_openUndeclared(p->sema_);
    a.expr = Sema_closeUndeclared(p->sema_, open, Parser_parseAssignmentExpression(p));
    if (!a.expr)
      goto fail;
    ParserStack_push(stack, &a, sizeof(a));
  } while (Parser_tryConsume(p, TOK_COMMA));
  if (Parser_endBracket(p, &br) == BRACKET_LEFT_OPEN)
    goto done;
  unsigned count = (unsigned)(ParserStack_count(stack, sizeof(GenericAssoc)) - base);
  GenericAssoc *assocs = (GenericAssoc *)stack->data + base;
  result = Sema_actOnGeneric(
      p->sema_, kwLoc, control, controlType, controlLoc, assocs, count, p->prevEnd_);
  goto done;
fail:
  skipToCloseParen(p, &br);
done:
  ParserStack_truncate(stack, base, sizeof(GenericAssoc));
  return result;
}

/// Parse `__builtin_offsetof ( type-name , member-designator )`, the current token being the
/// keyword, as Clang's ParseBuiltinPrimaryExpression() does: the designator an identifier, then
/// `. identifier` and `[ expression ]` in any number; `expected identifier` where a name is
/// missing. A type name that defines a structure, union or enumeration is Clang's extension
/// `defining a type within '__builtin_offsetof' is a Clang extension` at its tag.
///
/// \param p The parser.
/// \return the expression, or NULL if nothing is left of it.
static COMPILER_NEVER_INLINE Expr *parseOffsetOf(Parser *p) {
  SMLoc kwLoc = Parser_consume(p).start;
  ParserBracket br;
  if (!openAfterKeyword(p, "__builtin_offsetof", &br))
    return NULL;
  QualType type;
  if (!Parser_isTypeNameStart(p, Parser_tok(p))) {
    SourceMgr_reportError(p->sm_, Parser_tokLoc(p), "expected a type");
    return skipToCloseParen(p, &br);
  }
  SMLoc tagLoc = NULL;
  TypeNameResult name = parseTypeName(p, &type, NULL, &tagLoc);
  if (tagLoc) {
    SourceMgr_reportWarning(
        p->sm_,
        tagLoc,
        WARN_GNU_OFFSETOF_EXTENSIONS,
        "defining a type within '__builtin_offsetof' is a Clang extension");
  }
  if (name != TYPE_NAME_VALID || !expectComma(p))
    return skipToCloseParen(p, &br);
  GrowableBuffer *stack = &p->offsetofParts_;
  size_t base = ParserStack_count(stack, sizeof(OffsetOfDesignator));
  Expr *result = NULL;
  // An undeclared identifier in an index is reported once the operator is found valid.
  UndeclaredMark open = Sema_beginDeferTypos(p->sema_);
  for (bool first = true;; first = false) {
    OffsetOfDesignator d;
    memset(&d, 0, sizeof(d));
    d.startLoc = Parser_tokLoc(p);
    if (first || Parser_kind(p) == TOK_DOT) {
      if (!first)
        Parser_consume(p);
      if (Parser_kind(p) != TOK_IDENT) {
        Parser_errorExpected(p, "identifier");
        skipToCloseParen(p, &br);
        goto done;
      }
      d.isField = true;
      d.name = Parser_tok(p)->u.ident;
      d.range = Parser_consume(p);
      d.endLoc = d.range.start;
    } else if (Parser_kind(p) == TOK_LBRACKET) {
      ParserBracket sq;
      if (!Parser_openBracket(p, &sq))
        goto done;
      d.range.start = sq.openLoc;
      d.index = Parser_parseExpression(p);
      if (!d.index) {
        Parser_abandonBracket(p, &sq);
        skipToCloseParen(p, &br);
        goto done;
      }
      d.endLoc = Parser_tokLoc(p);
      Parser_closeBracket(p, &sq);
      d.range.end = p->prevEnd_;
    } else {
      break;
    }
    ParserStack_push(stack, &d, sizeof(d));
  }
  if (Parser_closeBracket(p, &br)) {
    unsigned count = (unsigned)(ParserStack_count(stack, sizeof(OffsetOfDesignator)) - base);
    const OffsetOfDesignator *parts = (const OffsetOfDesignator *)stack->data + base;
    result = Sema_actOnOffsetOf(p->sema_, kwLoc, type, parts, count, p->prevEnd_);
  }
done:
  Sema_endDeferTypos(p->sema_, open, result != NULL);
  ParserStack_truncate(stack, base, sizeof(OffsetOfDesignator));
  return result;
}

/// Parse `__builtin_va_arg ( assignment-expression , type-name )`, the current token being the
/// keyword, as Clang does: after a missing `,` the rest is skipped to the `)` and the type name
/// is still looked for; a missing `)` is `expected ')'` without a note.
///
/// \param p The parser.
/// \return the expression, or NULL if nothing is left of it.
static COMPILER_NEVER_INLINE Expr *parseVaArg(Parser *p) {
  SMLoc kwLoc = Parser_consume(p).start;
  ParserBracket br;
  if (!openAfterKeyword(p, "__builtin_va_arg", &br))
    return NULL;
  Expr *list = Parser_parseAssignmentExpression(p);
  if (!expectComma(p)) {
    Parser_skipUntil(p, TOK_RPAREN, 0, PARSER_SKIP_STOP_AT_SEMI);
    list = NULL;
  }
  QualType type = {NULL, 0};
  SMLoc typeLoc = Parser_tokLoc(p);
  TypeNameResult name = TYPE_NAME_MALFORMED;
  if (!Parser_isTypeNameStart(p, Parser_tok(p)))
    SourceMgr_reportError(p->sm_, typeLoc, "expected a type");
  else
    name = parseTypeName(p, &type, &typeLoc, NULL);
  bool nothing = !list || name != TYPE_NAME_VALID;
  // As in Clang, the `)` is what follows the expression then, and closes the bracket when it is
  // consumed.
  if (nothing && Parser_kind(p) == TOK_RPAREN)
    return NULL;
  if (!expectCloseParen(p, &br) || nothing)
    return NULL;
  return Sema_actOnVaArg(p->sema_, kwLoc, list, type, typeLoc, p->prevEnd_);
}

/// Parse `__builtin_types_compatible_p ( type-name , type-name )`, the current token being the
/// keyword, as Clang parses a type trait: type names separated by commas, then Clang's `type
/// trait requires 2 arguments; have N arguments` at the keyword if there are not two.
///
/// \param p The parser.
/// \return the expression, or NULL if nothing is left of it.
static COMPILER_NEVER_INLINE Expr *parseTypesCompatible(Parser *p) {
  SMLoc kwLoc = Parser_consume(p).start;
  ParserBracket br;
  if (!openParen(p, &br))
    return NULL;
  QualType types[2] = {{NULL, 0}, {NULL, 0}};
  unsigned count = 0;
  do {
    QualType t;
    if (!Parser_isTypeNameStart(p, Parser_tok(p))) {
      SourceMgr_reportError(p->sm_, Parser_tokLoc(p), "expected a type");
      return skipToCloseParen(p, &br);
    }
    if (parseTypeName(p, &t, NULL, NULL) != TYPE_NAME_VALID)
      return skipToCloseParen(p, &br);
    if (count < 2)
      types[count] = t;
    ++count;
  } while (Parser_tryConsume(p, TOK_COMMA));
  BracketEnd end = Parser_endBracket(p, &br);
  if (end != BRACKET_CLOSED && end != BRACKET_CLOSED_AFTER_SEMI)
    return NULL;
  if (count != 2) {
    SourceMgr_reportError(
        p->sm_,
        kwLoc,
        "type trait requires 2 arguments; have %u argument%s",
        count,
        count == 1 ? "" : "s");
    return NULL;
  }
  return Sema_actOnTypesCompatible(p->sema_, kwLoc, types[0], types[1], p->prevEnd_);
}

/// Parse `__builtin_choose_expr ( assignment-expression , assignment-expression ,
/// assignment-expression )`, the current token being the keyword, as Clang does; a missing `)`
/// is `expected ')'` without a note.
///
/// \param p The parser.
/// \return the expression, or NULL if nothing is left of it.
static COMPILER_NEVER_INLINE Expr *parseChooseExpr(Parser *p) {
  SMLoc kwLoc = Parser_consume(p).start;
  ParserBracket br;
  if (!openAfterKeyword(p, "__builtin_choose_expr", &br))
    return NULL;
  Expr *ops[3] = {NULL, NULL, NULL};
  for (unsigned i = 0; i < 3; ++i) {
    if (i && !expectComma(p))
      return skipToCloseParen(p, &br);
    ops[i] = Parser_parseAssignmentExpression(p);
    if (!ops[i])
      return skipToCloseParen(p, &br);
  }
  if (!expectCloseParen(p, &br))
    return NULL;
  return Sema_actOnChooseExpr(p->sema_, kwLoc, ops[0], ops[1], ops[2], p->prevEnd_);
}

// ---------------------------------------------------------------------------------------------
// Primary expressions

Expr *Parser_parseParenExpression(Parser *p) {
  ParserBracket br;
  if (!Parser_openBracket(p, &br))
    return NULL;
  if (Parser_kind(p) == TOK_LBRACE) {
    Sema_reportStatementExpression(p->sema_, br.openLoc, Parser_tokLoc(p));
    return skipToCloseParen(p, &br);
  }
  p->parenStart_ = Parser_tokLoc(p);
  UndeclaredMark open = Sema_openUndeclared(p->sema_);
  bool colonTaken = Parser_setColonTaken(p, false);
  Expr *e = Sema_closeUndeclared(p->sema_, open, Parser_parseExpression(p));
  Parser_setColonTaken(p, colonTaken);
  if (!e)
    return skipToCloseParen(p, &br);
  // As in Clang, without its `)` it is the expression alone.
  if (!Parser_closeBracket(p, &br))
    return e;
  SMRange range = {br.openLoc, p->prevEnd_};
  return Sema_actOnParen(p->sema_, e, range);
}

/// The list of expressions in the parentheses after a cast, before the postfix operators after
/// them: on the parser's stack Parser::callArgs_, no expression made of it yet.
typedef struct ParenList {
  /// The index in the stack of the first one.
  size_t base;
  /// The number of expressions.
  size_t count;
  /// The parentheses.
  SMRange range;
} ParenList;

/// \param p The parser.
/// \param e The operand of a postfix operator, or NULL if nothing is left of it.
/// \param list NULL, or the list that is the operand in its place.
/// \return the operand; that made of the list, NULL if none can be made.
static Expr *takeOperand(Parser *p, Expr *e, const ParenList *list) {
  if (LIKELY(!list))
    return e;
  Expr *const *items = (Expr *const *)p->callArgs_.data + list->base;
  return Sema_actOnParenList(p->sema_, items, list->count, list->range);
}

/// takeOperand() for the operators that leave a node after an error in their operand: so they do
/// if no expression can be made of a list.
///
/// \param p The parser.
/// \param e The operand, or NULL if nothing is left of it.
/// \param list NULL, or the list that is the operand in its place.
/// \return the expression, or NULL if nothing is left of it.
static Expr *takeOperandOrNode(Parser *p, Expr *e, const ParenList *list) {
  e = takeOperand(p, e, list);
  if (e || !list)
    return e;
  Expr *const *items = (Expr *const *)p->callArgs_.data + list->base;
  return Sema_recoveryExpr(p->sema_, list->range, list->range.start, items, list->count);
}

/// Parse the arguments of a call and its `)`, the current token being its `(`, and make the
/// call, as Clang's ParsePostfixExpressionSuffix() does: assignment-expressions separated by
/// commas, the tokens after one of which nothing is left skipped to the next `,` or `)`; if nothing
/// is left of one of them, or of the callee, the rest is skipped to the `)`, consumed. So it is
/// where the `)` is missing after an undeclared identifier.
///
/// \param p The parser.
/// \param callee The called expression, or NULL if nothing is left of it.
/// \param list NULL, or the list that is called in its place.
/// \param open What Sema_openUndeclared() gave before it.
/// \return the call, or NULL if nothing is left of it.
static COMPILER_NEVER_INLINE Expr *
parseCall(Parser *p, Expr *callee, const ParenList *list, UndeclaredMark open) {
  ParserBracket br;
  if (!Parser_openBracket(p, &br))
    return NULL;
  GrowableBuffer *stack = &p->callArgs_;
  size_t base = ParserStack_count(stack, sizeof(Expr *));
  bool complete = callee || list;
  if (Parser_kind(p) != TOK_RPAREN) {
    do {
      Expr *arg = Parser_parseAssignmentExpression(p);
      if (arg) {
        ParserStack_push(stack, &arg, sizeof(arg));
      } else {
        complete = false;
        Parser_skipUntil(p, TOK_COMMA, TOK_RPAREN, PARSER_SKIP_STOP_BEFORE_MATCH);
      }
    } while (Parser_tryConsume(p, TOK_COMMA));
  }
  Expr *result = NULL;
  SMRange rparen = Parser_tok(p)->range;
  bool undeclared = Sema_hasUndeclared(p->sema_, open);
  if (!complete || (undeclared && Parser_kind(p) != TOK_RPAREN)) {
    // As in Clang, where nothing is left of one of them, what waits of the others is reported.
    Sema_reportWaitingTypos(p->sema_, open);
    skipToCloseParen(p, &br);
  } else {
    if (Parser_closeBracket(p, &br)) {
      unsigned count = (unsigned)(ParserStack_count(stack, sizeof(Expr *)) - base);
      Expr *called = takeOperandOrNode(p, callee, list);
      result = Sema_actOnCall(
          p->sema_, called, br.openLoc, (Expr *const *)stack->data + base, count, rparen);
    } else {
      Sema_reportWaitingTypos(p->sema_, open);
    }
  }
  ParserStack_truncate(stack, base, sizeof(Expr *));
  return result;
}

/// Parse a subscript and its `]`, the current token being its `[`, as Clang does: the `]` is
/// matched even after an error.
///
/// \param p The parser.
/// \param base The operand before it, or NULL if nothing is left of it.
/// \param list NULL, or the list that is the operand in its place.
/// \param open What Sema_openUndeclared() gave before it.
/// \return the subscript, or NULL if nothing is left of it.
static COMPILER_NEVER_INLINE Expr *
parseSubscript(Parser *p, Expr *base, const ParenList *list, UndeclaredMark open) {
  ParserBracket br;
  if (!Parser_openBracket(p, &br))
    return NULL;
  Expr *index = Sema_closeUndeclared(p->sema_, open, Parser_parseExpression(p));
  if (!index)
    Sema_reportWaitingTypos(p->sema_, open);
  SMRange rbracket = Parser_tok(p)->range;
  if (!Parser_closeBracket(p, &br) || !index)
    return NULL;
  Expr *indexed = takeOperand(p, base, list);
  return indexed ? Sema_actOnSubscript(p->sema_, indexed, br.openLoc, index, rbracket) : NULL;
}

/// \param kind A token kind.
/// \return whether it is that of a postfix operator.
static bool isPostfixOperator(int kind) {
  return kind == TOK_LBRACKET || kind == TOK_LPAREN || kind == TOK_DOT || kind == TOK_ARROW ||
      kind == TOK_PLUSPLUS || kind == TOK_MINUSMINUS;
}

/// Parser_parsePostfixOperators() for an operand that may be a list, of which, as in Clang, an
/// expression is made once the operator after it is parsed.
///
/// \param p The parser.
/// \param e The operand, or NULL if nothing is left of it.
/// \param list NULL, or the list that is the operand in its place.
/// \param open What Sema_openUndeclared() gave before it.
/// \return the expression, or NULL if nothing is left of it.
static Expr *parsePostfixOperators(Parser *p, Expr *e, const ParenList *list, UndeclaredMark open) {
  for (;; list = NULL) {
    int kind = Parser_kind(p);
    switch (kind) {
    case TOK_LBRACKET:
      e = parseSubscript(p, e, list, open);
      break;
    case TOK_LPAREN:
      e = parseCall(p, e, list, open);
      break;
    case TOK_DOT:
    case TOK_ARROW: {
      SMLoc opLoc = Parser_consume(p).start;
      if (Parser_kind(p) != TOK_IDENT) {
        Parser_errorExpected(p, "identifier");
        e = NULL;
        break;
      }
      const Ident *name = Parser_tok(p)->u.ident;
      SMRange nameRange = Parser_consume(p);
      e = takeOperandOrNode(p, e, list);
      e = Sema_actOnMember(p->sema_, e, kind == TOK_ARROW, opLoc, name, nameRange);
      break;
    }
    case TOK_PLUSPLUS:
    case TOK_MINUSMINUS: {
      ExprOp op = kind == TOK_PLUSPLUS ? EXPR_OP_POST_INC : EXPR_OP_POST_DEC;
      SMRange opRange = Parser_consume(p);
      e = Sema_actOnIncDec(p->sema_, op, opRange, takeOperandOrNode(p, e, list));
      break;
    }
    default:
      return takeOperand(p, e, list);
    }
  }
}

Expr *Parser_parsePostfixOperators(Parser *p, Expr *e, UndeclaredMark open) {
  return parsePostfixOperators(p, e, NULL, open);
}

/// Parse the postfix operators after the parentheses after a cast.
///
/// \param p The parser.
/// \param base The index in Parser::callArgs_ of the first expression in them, which are the last
///   ones there.
/// \param openLoc The `(`; the `)` was the last token.
/// \param open What Sema_openUndeclared() gave before it.
/// \return the expression, or NULL if nothing is left of it.
static COMPILER_NEVER_INLINE Expr *
parseListOperators(Parser *p, size_t base, SMLoc openLoc, UndeclaredMark open) {
  ParenList list = {
      base, ParserStack_count(&p->callArgs_, sizeof(Expr *)) - base, {openLoc, p->prevEnd_}};
  return parsePostfixOperators(p, NULL, &list, open);
}

Expr *Parser_parseCastOperand(Parser *p, bool typeOk) {
  UndeclaredMark open = Sema_openUndeclared(p->sema_);
  ParserBracket br;
  if (!Parser_openBracket(p, &br))
    return NULL;
  if (Parser_kind(p) == TOK_LBRACE) {
    Sema_reportStatementExpression(p->sema_, br.openLoc, Parser_tokLoc(p));
    return skipToCloseParen(p, &br);
  }
  GrowableBuffer *stack = &p->callArgs_;
  size_t base = ParserStack_count(stack, sizeof(Expr *));
  p->parenStart_ = Parser_tokLoc(p);
  bool colonTaken = Parser_setColonTaken(p, false);
  Expr *item;
  do {
    item = Parser_parseAssignmentExpression(p);
    if (item)
      ParserStack_push(stack, &item, sizeof(item));
  } while (item && Parser_tryConsume(p, TOK_COMMA));
  Parser_setColonTaken(p, colonTaken);
  Expr *e = NULL;
  if (!item) {
    skipToCloseParen(p, &br);
  } else {
    Parser_closeBracket(p, &br);
    // The cast makes nothing of a list with an undeclared identifier, or for a type that is
    // invalid, and says nothing of its commas.
    if (isPostfixOperator(Parser_kind(p)) || (typeOk && !Sema_hasUndeclared(p->sema_, open)))
      e = parseListOperators(p, base, br.openLoc, open);
  }
  ParserStack_truncate(stack, base, sizeof(Expr *));
  return e;
}

/// Parse an identifier as a primary expression, the current token.
///
/// \param p The parser.
/// \param whole Receives whether the expression is a whole cast-expression, or nothing: no postfix
///   operators follow it.
/// \param none Receives whether it is nothing because no expression starts with the keyword that
///   took its place, now the current token (see Parser_parsePostfixExpression()).
/// \return the expression, or NULL if nothing is left of it.
static COMPILER_NEVER_INLINE Expr *parseIdentifier(Parser *p, bool *whole, bool *none) {
  Ident *id = Parser_tok(p)->u.ident;
  *whole = false;
  SMRange range = Parser_consume(p);
  const Decl *type = Sema_lookupTypedef(p->sema_, id);
  if (type) {
    // The error of an invalid one was reported where it is declared.
    if (!type->invalid) {
      SourceMgr_reportError(
          p->sm_,
          range.start,
          "unexpected type name '%s': expected expression",
          id->name->str.data);
    }
    return Sema_recoveryExpr(p->sema_, range, range.start, NULL, 0);
  }
  IdentifierContext ctx = {
      Parser_kind(p) == TOK_LPAREN,
      range.start == p->parenStart_,
      Parser_kind(p) == TOK_RPAREN,
      p->stmtContext_.breakTarget != NULL,
      p->stmtContext_.continueTarget != NULL,
      p->stmtContext_.switchTarget != NULL};
  const char *replacement;
  Expr *e = Sema_actOnIdentifier(p->sema_, id, range, &ctx, &replacement);
  if (replacement) {
    // Clang takes the keyword its typo correction suggests in place of the identifier and
    // parses the cast-expression again.
    *whole = true;
    Parser_synthesizeWord(p, replacement, range);
    if (Parser_keyword(p) == KW_sizeof || Parser_keyword(p) == KW__Alignof)
      return Parser_parseCastExpression(p);
    return Parser_parsePostfixExpression(p, none);
  }
  return e;
}

/// \param kw A canonical keyword that starts no expression.
/// \return whether Clang's parser knows it as a type specifier that would start one in C++, and
///   reports it by itself.
static bool startsCxxConversion(Keyword kw) {
  switch (kw) {
  case KW_void:
  case KW_char:
  case KW_short:
  case KW_int:
  case KW_long:
  case KW___int128:
  case KW_signed:
  case KW_unsigned:
  case KW__Float16:
  case KW_float:
  case KW_double:
  case KW_auto:
  case KW___typeof__:
    return true;
  default:
    return false;
  }
}

/// Report GNU's `&&L`, the address of a label, the current token being the `&&`, as not supported
/// yet. Without a name after it, it is Clang's `expected identifier`.
///
/// \param p The parser, in a function body.
/// \return what stands for the address, or NULL without a name.
static COMPILER_NEVER_INLINE Expr *parseLabelAddress(Parser *p) {
  SMRange range = Parser_consume(p);
  if (Parser_kind(p) != TOK_IDENT) {
    Parser_errorExpected(p, "identifier");
    return NULL;
  }
  range.end = Parser_consume(p).end;
  SourceMgr_reportError(p->sm_, range.start, "addresses of labels are not supported yet");
  return Sema_recoveryExpr(p->sema_, range, range.start, NULL, 0);
}

Expr *Parser_parsePostfixExpression(Parser *p, bool *none) {
  *none = false;
  const CToken *tok = Parser_tok(p);
  UndeclaredMark open = Sema_openUndeclared(p->sema_);
  Expr *e;
  switch (tok->kind) {
  case CTOK_INT_CONST:
  case CTOK_FLOAT_CONST:
  case TOK_CHAR_CONST:
    e = Sema_actOnLiteral(p->sema_, tok);
    Parser_consume(p);
    break;
  case TOK_STRING:
    e = Sema_actOnStringLiteral(p->sema_, tok);
    Parser_consume(p);
    break;
  case TOK_IDENT: {
    bool whole;
    e = parseIdentifier(p, &whole, none);
    if (whole)
      return e;
    break;
  }
  case TOK_LPAREN:
    e = Parser_parseParenExpression(p);
    break;
  case TOK_CARET:
    return Parser_blockLiteral(p);
  case TOK_AMPAMP:
    if (p->sema_->function)
      return parseLabelAddress(p);
    *none = true;
    return NULL;
  case CTOK_KEYWORD:
    switch (tok->u.ident->canonical) {
    case KW__Generic:
      e = parseGeneric(p);
      break;
    case KW___builtin_offsetof:
      e = parseOffsetOf(p);
      if (!e)
        return NULL;
      break;
    case KW___builtin_va_arg:
      e = parseVaArg(p);
      if (!e)
        return NULL;
      break;
    case KW___builtin_types_compatible_p:
      e = parseTypesCompatible(p);
      break;
    case KW___builtin_choose_expr:
      e = parseChooseExpr(p);
      if (!e)
        return NULL;
      break;
    case KW___func__:
      e = Sema_actOnPredefined(p->sema_, PREDEFINED_FUNC, Parser_consume(p));
      break;
    case KW___FUNCTION__:
      e = Sema_actOnPredefined(p->sema_, PREDEFINED_FUNCTION, Parser_consume(p));
      break;
    case KW___PRETTY_FUNCTION__:
      e = Sema_actOnPredefined(p->sema_, PREDEFINED_PRETTY_FUNCTION, Parser_consume(p));
      break;
    default:
      if (startsCxxConversion(tok->u.ident->canonical))
        Parser_errorExpected(p, "expression");
      else
        *none = true;
      return NULL;
    }
    break;
  default:
    *none = true;
    return NULL;
  }
  return isPostfixOperator(Parser_kind(p)) ? Parser_parsePostfixOperators(p, e, open) : e;
}
