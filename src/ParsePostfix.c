/// \file ParsePostfix.c
/// The parser of primary and postfix expressions (C11 6.5.1, 6.5.2): literals, identifiers,
/// parenthesized expressions, GNU statement expressions (reported at file scope), string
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
/// \return false if the type name is invalid (see Parser_failed()).
static COMPILER_NEVER_INLINE bool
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
  bool ok = Parser_endTypeName(p, tn, type);
  FixedSizePool_free(&p->frames_, tn);
  return ok;
}

/// Give up a builtin's parentheses after an error, as Clang's SkipUntil(r_paren, StopAtSemi)
/// does: skip to its `)`, consumed, not past a `;`.
///
/// \param p The parser.
/// \param br The `(`.
/// \return NULL, the expression.
static Expr *skipToCloseParen(Parser *p, const ParserBracket *br) {
  Parser_skipUntil(p, TOK_RPAREN, 0, PARSER_SKIP_STOP_AT_SEMI);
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
/// \return the expression, or NULL if there is none (see Parser_failed()).
static COMPILER_NEVER_INLINE Expr *parseGeneric(Parser *p) {
  SMLoc kwLoc = Parser_consume(p).start;
  ParserBracket br;
  if (!openParen(p, &br))
    return NULL;
  Expr *control = NULL;
  QualType controlType = {NULL, 0};
  SMLoc controlLoc = Parser_tokLoc(p);
  // Whether each operand and type name gave something.
  bool complete = true;
  unsigned mark = Parser_mark(p);
  if (Parser_isTypeNameStart(p, Parser_tok(p))) {
    complete = parseTypeName(p, &controlType, &controlLoc, NULL);
    if (!complete && Parser_failed(p, mark))
      return skipToCloseParen(p, &br);
    SourceMgr_reportWarning(
        p->sm_,
        controlLoc,
        WARN_GENERIC_TYPE_EXTENSION,
        "passing a type argument as the first operand to '_Generic' is a Clang extension");
  } else {
    Sema_setUnevaluated(p->sema_, p->sema_->unevaluated + 1);
    control = Parser_parseAssignmentExpression(p);
    Sema_setUnevaluated(p->sema_, p->sema_->unevaluated - 1);
    complete = control != NULL;
    if (!control && Parser_failed(p, mark))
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
    mark = Parser_mark(p);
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
      bool ok = parseTypeName(p, &a.type, &a.typeRange.start, NULL);
      Parser_setColonTaken(p, colonTaken);
      if (!ok) {
        complete = false;
        if (Parser_failed(p, mark))
          goto fail;
      }
    }
    a.typeRange.end = p->prevEnd_;
    if (!expectAndConsume(p, TOK_COLON, "':'"))
      goto fail;
    mark = Parser_mark(p);
    a.expr = Parser_parseAssignmentExpression(p);
    if (!a.expr) {
      complete = false;
      if (Parser_failed(p, mark))
        goto fail;
    }
    ParserStack_push(stack, &a, sizeof(a));
  } while (Parser_tryConsume(p, TOK_COMMA));
  if (!Parser_closeBracket(p, &br))
    goto done;
  if (complete) {
    unsigned count = (unsigned)(ParserStack_count(stack, sizeof(GenericAssoc)) - base);
    GenericAssoc *assocs = (GenericAssoc *)stack->data + base;
    result = Sema_actOnGeneric(
        p->sema_, kwLoc, control, controlType, controlLoc, assocs, count, p->prevEnd_);
  }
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
/// \return the expression, or NULL if there is none (see Parser_failed()).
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
  bool typeOk = parseTypeName(p, &type, NULL, &tagLoc);
  if (tagLoc) {
    SourceMgr_reportWarning(
        p->sm_,
        tagLoc,
        WARN_GNU_OFFSETOF_EXTENSIONS,
        "defining a type within '__builtin_offsetof' is a Clang extension");
  }
  if (!expectComma(p))
    return skipToCloseParen(p, &br);
  GrowableBuffer *stack = &p->offsetofParts_;
  size_t base = ParserStack_count(stack, sizeof(OffsetOfDesignator));
  Expr *result = NULL;
  bool complete = typeOk;
  // An undeclared identifier in an index is reported once the operator is found valid.
  size_t typoMark = Sema_beginDeferTypos(p->sema_);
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
      unsigned mark = Parser_mark(p);
      d.index = Parser_parseExpression(p);
      if (!d.index) {
        complete = false;
        if (Parser_failed(p, mark)) {
          Parser_abandonBracket(p, &sq);
          skipToCloseParen(p, &br);
          goto done;
        }
      }
      d.endLoc = Parser_tokLoc(p);
      Parser_closeBracketAnyway(p, &sq);
      d.range.end = p->prevEnd_;
    } else {
      break;
    }
    ParserStack_push(stack, &d, sizeof(d));
  }
  if (Parser_closeBracket(p, &br) && complete) {
    unsigned count = (unsigned)(ParserStack_count(stack, sizeof(OffsetOfDesignator)) - base);
    const OffsetOfDesignator *parts = (const OffsetOfDesignator *)stack->data + base;
    result = Sema_actOnOffsetOf(p->sema_, kwLoc, type, parts, count, p->prevEnd_);
  }
done:
  if (Sema_endDeferTypos(p->sema_, typoMark, result != NULL))
    result = NULL;
  ParserStack_truncate(stack, base, sizeof(OffsetOfDesignator));
  return result;
}

/// Parse `__builtin_va_arg ( assignment-expression , type-name )`, the current token being the
/// keyword, as Clang does: after a missing `,` the rest is skipped to the `)` and the type name
/// is still looked for; a missing `)` is `expected ')'` without a note.
///
/// \param p The parser.
/// \return the expression, or NULL if there is none (see Parser_failed()).
static COMPILER_NEVER_INLINE Expr *parseVaArg(Parser *p) {
  SMLoc kwLoc = Parser_consume(p).start;
  ParserBracket br;
  if (!openAfterKeyword(p, "__builtin_va_arg", &br))
    return NULL;
  Expr *list = Parser_parseAssignmentExpression(p);
  bool ok = list != NULL;
  if (!expectComma(p)) {
    Parser_skipUntil(p, TOK_RPAREN, 0, PARSER_SKIP_STOP_AT_SEMI);
    ok = false;
  }
  QualType type = {NULL, 0};
  SMLoc typeLoc = Parser_tokLoc(p);
  if (!Parser_isTypeNameStart(p, Parser_tok(p))) {
    SourceMgr_reportError(p->sm_, typeLoc, "expected a type");
    ok = false;
  } else if (!parseTypeName(p, &type, &typeLoc, NULL)) {
    ok = false;
  }
  if (!expectCloseParen(p, &br) || !ok)
    return NULL;
  return Sema_actOnVaArg(p->sema_, kwLoc, list, type, typeLoc, p->prevEnd_);
}

/// Parse `__builtin_types_compatible_p ( type-name , type-name )`, the current token being the
/// keyword, as Clang parses a type trait: type names separated by commas, then Clang's `type
/// trait requires 2 arguments; have N arguments` at the keyword if there are not two.
///
/// \param p The parser.
/// \return the expression, or NULL if there is none (see Parser_failed()).
static COMPILER_NEVER_INLINE Expr *parseTypesCompatible(Parser *p) {
  SMLoc kwLoc = Parser_consume(p).start;
  ParserBracket br;
  if (!openParen(p, &br))
    return NULL;
  QualType types[2] = {{NULL, 0}, {NULL, 0}};
  unsigned count = 0;
  bool ok = true;
  do {
    QualType t;
    if (!Parser_isTypeNameStart(p, Parser_tok(p))) {
      SourceMgr_reportError(p->sm_, Parser_tokLoc(p), "expected a type");
      return skipToCloseParen(p, &br);
    }
    if (!parseTypeName(p, &t, NULL, NULL))
      ok = false;
    if (count < 2)
      types[count] = t;
    ++count;
  } while (Parser_tryConsume(p, TOK_COMMA));
  if (!Parser_closeBracket(p, &br))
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
  if (!ok)
    return NULL;
  return Sema_actOnTypesCompatible(p->sema_, kwLoc, types[0], types[1], p->prevEnd_);
}

/// Parse `__builtin_choose_expr ( assignment-expression , assignment-expression ,
/// assignment-expression )`, the current token being the keyword, as Clang does; a missing `)`
/// is `expected ')'` without a note.
///
/// \param p The parser.
/// \return the expression, or NULL if there is none (see Parser_failed()).
static COMPILER_NEVER_INLINE Expr *parseChooseExpr(Parser *p) {
  SMLoc kwLoc = Parser_consume(p).start;
  ParserBracket br;
  if (!openAfterKeyword(p, "__builtin_choose_expr", &br))
    return NULL;
  Expr *ops[3] = {NULL, NULL, NULL};
  for (unsigned i = 0; i < 3; ++i) {
    if (i && !expectComma(p))
      return skipToCloseParen(p, &br);
    unsigned mark = Parser_mark(p);
    ops[i] = Parser_parseAssignmentExpression(p);
    if (!ops[i] && Parser_failed(p, mark))
      return skipToCloseParen(p, &br);
  }
  if (!expectCloseParen(p, &br) || !ops[0] || !ops[1] || !ops[2])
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
  unsigned mark = Parser_mark(p);
  bool colonTaken = Parser_setColonTaken(p, false);
  Expr *e = Parser_parseExpression(p);
  Parser_setColonTaken(p, colonTaken);
  if (!e && Parser_failed(p, mark))
    return skipToCloseParen(p, &br);
  Parser_closeBracketAnyway(p, &br);
  if (!e)
    return NULL;
  SMRange range = {br.openLoc, p->prevEnd_};
  return Sema_actOnParen(p->sema_, e, range);
}

/// Parse the arguments of a call and its `)`, the current token being its `(`, and make the
/// call, as Clang's ParsePostfixExpressionSuffix() does: assignment-expressions separated by
/// commas, the tokens after one with an error skipped to the next `,` or `)`; after an error,
/// in the callee too, the rest is skipped to the `)`, consumed.
///
/// \param p The parser.
/// \param callee The called expression, or NULL.
/// \param mark What Parser_mark() gave before it.
/// \return the call, or NULL if there is none.
static COMPILER_NEVER_INLINE Expr *parseCall(Parser *p, Expr *callee, unsigned mark) {
  ParserBracket br;
  if (!Parser_openBracket(p, &br))
    return NULL;
  GrowableBuffer *stack = &p->callArgs_;
  size_t base = ParserStack_count(stack, sizeof(Expr *));
  bool sawError = !callee && Parser_failed(p, mark);
  bool complete = callee != NULL;
  if (Parser_kind(p) != TOK_RPAREN) {
    do {
      mark = Parser_mark(p);
      Expr *arg = Parser_parseAssignmentExpression(p);
      if (arg) {
        ParserStack_push(stack, &arg, sizeof(arg));
      } else if (Parser_failed(p, mark)) {
        sawError = true;
        Parser_skipUntil(p, TOK_COMMA, TOK_RPAREN, PARSER_SKIP_STOP_BEFORE_MATCH);
      } else {
        complete = false;
      }
    } while (Parser_tryConsume(p, TOK_COMMA));
  }
  Expr *result = NULL;
  if (sawError) {
    skipToCloseParen(p, &br);
  } else {
    SMRange rparen = Parser_tok(p)->range;
    if (Parser_closeBracket(p, &br) && complete) {
      unsigned count = (unsigned)(ParserStack_count(stack, sizeof(Expr *)) - base);
      result =
          Sema_actOnCall(p->sema_, callee, br.openLoc, (Expr **)stack->data + base, count, rparen);
    }
  }
  ParserStack_truncate(stack, base, sizeof(Expr *));
  return result;
}

/// Parse a subscript and its `]`, the current token being its `[`, as Clang does: the `]` is
/// matched even after an error.
///
/// \param p The parser.
/// \param base The operand before it, or NULL.
/// \return the subscript, or NULL if there is none.
static Expr *parseSubscript(Parser *p, Expr *base) {
  ParserBracket br;
  if (!Parser_openBracket(p, &br))
    return NULL;
  Expr *index = Parser_parseExpression(p);
  SMRange rbracket = Parser_tok(p)->range;
  if (!Parser_closeBracket(p, &br) || !base || !index)
    return NULL;
  return Sema_actOnSubscript(p->sema_, base, br.openLoc, index, rbracket);
}

Expr *Parser_parsePostfixOperators(Parser *p, Expr *e, unsigned mark) {
  for (;;) {
    switch (Parser_kind(p)) {
    case TOK_LBRACKET:
      e = parseSubscript(p, e);
      continue;
    case TOK_LPAREN:
      e = parseCall(p, e, mark);
      continue;
    case TOK_DOT:
    case TOK_ARROW: {
      bool arrow = Parser_kind(p) == TOK_ARROW;
      SMLoc opLoc = Parser_consume(p).start;
      if (Parser_kind(p) != TOK_IDENT) {
        Parser_errorExpected(p, "identifier");
        e = NULL;
        continue;
      }
      const Ident *name = Parser_tok(p)->u.ident;
      SMRange nameRange = Parser_consume(p);
      e = Sema_actOnMember(p->sema_, e, arrow, opLoc, name, nameRange);
      continue;
    }
    case TOK_PLUSPLUS:
    case TOK_MINUSMINUS: {
      ExprOp op = Parser_kind(p) == TOK_PLUSPLUS ? EXPR_OP_POST_INC : EXPR_OP_POST_DEC;
      SMRange opRange = Parser_consume(p);
      e = Sema_actOnIncDec(p->sema_, op, opRange, e);
      continue;
    }
    default:
      return e;
    }
  }
}

/// \param id An identifier.
/// \param kind Receives which predefined identifier it is.
/// \return whether it is a predefined identifier: `__func__`, `__FUNCTION__` or
///   `__PRETTY_FUNCTION__`.
static bool predefinedName(const Ident *id, PredefinedKind *kind) {
  static const PredefinedKind kinds[] = {
      PREDEFINED_FUNC, PREDEFINED_FUNCTION, PREDEFINED_PRETTY_FUNCTION};
  const char *name = id->name->str.data;
  if (name[0] != '_' || name[1] != '_')
    return false;
  for (unsigned i = 0; i < 3; ++i) {
    if (strcmp(name, PredefinedKind_name(kinds[i])) == 0) {
      *kind = kinds[i];
      return true;
    }
  }
  return false;
}

Expr *Parser_parsePostfixExpression(Parser *p) {
  const CToken *tok = Parser_tok(p);
  unsigned mark = Parser_mark(p);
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
    Ident *id = tok->u.ident;
    PredefinedKind predefined;
    if (predefinedName(id, &predefined)) {
      // A keyword in Clang: no declaration hides it.
      e = Sema_actOnPredefined(p->sema_, predefined, Parser_consume(p));
      break;
    }
    SMRange range = Parser_consume(p);
    if (Sema_lookupTypedef(p->sema_, id)) {
      SourceMgr_reportError(
          p->sm_,
          range.start,
          "unexpected type name '%s': expected expression",
          id->name->str.data);
      return NULL;
    }
    IdentifierContext ctx = {
        Parser_kind(p) == TOK_LPAREN, range.start == p->parenStart_, Parser_kind(p) == TOK_RPAREN};
    const char *replacement;
    e = Sema_actOnIdentifier(p->sema_, id, range, &ctx, &replacement);
    // An undeclared identifier replaced by its typo correction is reported, and is an expression.
    if (e)
      Parser_recover(p, mark);
    if (replacement) {
      // Clang takes the keyword its typo correction suggests in place of the identifier and
      // parses the cast-expression again: a type specifier cannot start one.
      if (strcmp(replacement, "sizeof") != 0 && strcmp(replacement, "_Alignof") != 0) {
        SourceMgr_reportError(p->sm_, range.start, "expected expression");
        return NULL;
      }
      Parser_synthesizeKeyword(p, replacement, range);
      return Parser_parseCastExpression(p);
    }
    break;
  }
  case TOK_LPAREN:
    e = Parser_parseParenExpression(p);
    break;
  case TOK_CARET:
    return Parser_blockLiteral(p);
  case CTOK_KEYWORD:
    switch (tok->u.ident->canonical) {
    case KW__Generic:
      e = parseGeneric(p);
      break;
    case KW___builtin_offsetof:
      e = parseOffsetOf(p);
      break;
    case KW___builtin_va_arg:
      e = parseVaArg(p);
      break;
    case KW___builtin_types_compatible_p:
      e = parseTypesCompatible(p);
      break;
    case KW___builtin_choose_expr:
      e = parseChooseExpr(p);
      break;

    default:
      Parser_errorExpected(p, "expression");
      return NULL;
    }
    break;
  default:
    Parser_errorExpected(p, "expression");
    return NULL;
  }
  return Parser_parsePostfixOperators(p, e, mark);
}
