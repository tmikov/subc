/// \file ParseExpr.c
/// The parser of expressions (C11 6.5), for the forms subc supports: literals, enumeration
/// constants, parentheses, the unary operators `+ - ~ !`, casts to integer types, `sizeof` and
/// `_Alignof`, the binary operators, the comma and the conditional operator. Any other form is
/// reported once as not supported yet and skipped as a unit (Parser_unsupportedExpr()).
///
/// Without brackets the parse is iterative. The binary and conditional operators are parsed by
/// precedence climbing on two stacks of the parser's own (operands and pending operators), a `?`
/// waiting on the operator stack for its `:` like an open bracket; the prefix operators and
/// casts in front of an operand wait on a third stack until it is parsed. Only parentheses (and
/// the type names in them) recurse, and they are bounded by the bracket limit.

#include "ParserInternal.h"

#include <assert.h>
#include <string.h>

/// The precedences of the binary operators, the conditional and the comma; 0 for a token that
/// is none.
enum {
  PREC_NONE,
  PREC_COMMA,
  PREC_ASSIGNMENT,
  PREC_CONDITIONAL,
  PREC_LOR,
  PREC_LAND,
  PREC_OR,
  PREC_XOR,
  PREC_AND,
  PREC_EQUALITY,
  PREC_RELATIONAL,
  PREC_SHIFT,
  PREC_ADDITIVE,
  PREC_MULTIPLICATIVE,
};

/// What a pending operator is.
typedef enum PendingOpKind {
  /// A binary operator waiting for its right operand.
  PENDING_BINARY,
  /// A `?` waiting for its second operand and its `:`.
  PENDING_QUESTION,
  /// A conditional operator past its `:`, waiting for its third operand.
  PENDING_CONDITIONAL,
  /// GNU `a ?: b`, waiting for its third operand.
  PENDING_GNU_CONDITIONAL,
} PendingOpKind;

/// An operator on the operator stack.
typedef struct PendingOp {
  /// What it is.
  PendingOpKind kind;
  /// The operator of PENDING_BINARY.
  ExprOp op;
  /// Its precedence.
  int prec;
  /// The operator, or the `?`.
  SMLoc loc;
  /// The `:` of PENDING_CONDITIONAL and PENDING_GNU_CONDITIONAL.
  SMLoc colonLoc;
  /// The second operand of PENDING_CONDITIONAL, or NULL after an error.
  Expr *middle;
} PendingOp;

/// What a pending prefix is.
typedef enum PendingPrefixKind {
  /// A unary operator.
  PREFIX_UNARY,
  /// A cast.
  PREFIX_CAST,
  /// `sizeof` or `_Alignof` of an expression.
  PREFIX_TRAIT,
  /// GNU `__extension__`, whose operand is parsed with the extensions silenced.
  PREFIX_EXTENSION,
} PendingPrefixKind;

/// A prefix operator or a cast waiting for its operand.
typedef struct PendingPrefix {
  /// What it is.
  PendingPrefixKind kind;
  /// The operator of PREFIX_UNARY.
  ExprOp op;
  /// The keyword of PREFIX_TRAIT as written.
  Keyword spelling;
  /// The operator, the `(` of a cast, or the keyword.
  SMLoc loc;
  /// The type of PREFIX_CAST.
  QualType type;
  /// Whether the type name of PREFIX_CAST is valid.
  bool typeOk;
} PendingPrefix;

/// \param kind A token kind.
/// \param op Receives the operator of a binary operator.
/// \return the precedence of the token as an operator after an operand, PREC_NONE if it is not
///   one.
static int binaryPrec(int kind, ExprOp *op) {
  switch (kind) {
  case TOK_COMMA:
    *op = EXPR_OP_COMMA;
    return PREC_COMMA;
  case TOK_QUESTION:
    return PREC_CONDITIONAL;
  case TOK_PIPEPIPE:
    *op = EXPR_OP_LOR;
    return PREC_LOR;
  case TOK_AMPAMP:
    *op = EXPR_OP_LAND;
    return PREC_LAND;
  case TOK_PIPE:
    *op = EXPR_OP_OR;
    return PREC_OR;
  case TOK_CARET:
    *op = EXPR_OP_XOR;
    return PREC_XOR;
  case TOK_AMP:
    *op = EXPR_OP_AND;
    return PREC_AND;
  case TOK_EQEQ:
    *op = EXPR_OP_EQ;
    return PREC_EQUALITY;
  case TOK_BANGEQ:
    *op = EXPR_OP_NE;
    return PREC_EQUALITY;
  case TOK_LT:
    *op = EXPR_OP_LT;
    return PREC_RELATIONAL;
  case TOK_GT:
    *op = EXPR_OP_GT;
    return PREC_RELATIONAL;
  case TOK_LTEQ:
    *op = EXPR_OP_LE;
    return PREC_RELATIONAL;
  case TOK_GTEQ:
    *op = EXPR_OP_GE;
    return PREC_RELATIONAL;
  case TOK_LTLT:
    *op = EXPR_OP_SHL;
    return PREC_SHIFT;
  case TOK_GTGT:
    *op = EXPR_OP_SHR;
    return PREC_SHIFT;
  case TOK_PLUS:
    *op = EXPR_OP_ADD;
    return PREC_ADDITIVE;
  case TOK_MINUS:
    *op = EXPR_OP_SUB;
    return PREC_ADDITIVE;
  case TOK_STAR:
    *op = EXPR_OP_MUL;
    return PREC_MULTIPLICATIVE;
  case TOK_DIV:
    *op = EXPR_OP_DIV;
    return PREC_MULTIPLICATIVE;
  case TOK_PERCENT:
    *op = EXPR_OP_REM;
    return PREC_MULTIPLICATIVE;
  default:
    return PREC_NONE;
  }
}

static Expr *parseExpression(Parser *p);

/// \param kind A token kind.
/// \return whether it is an assignment operator (C11 6.5.16).
static bool isAssignmentOperator(int kind) {
  switch (kind) {
  case TOK_EQ:
  case TOK_STAREQ:
  case TOK_DIVEQ:
  case TOK_PERCENTEQ:
  case TOK_PLUSEQ:
  case TOK_MINUSEQ:
  case TOK_LTLTEQ:
  case TOK_GTGTEQ:
  case TOK_AMPEQ:
  case TOK_CARETEQ:
  case TOK_PIPEEQ:
    return true;
  default:
    return false;
  }
}

// ---------------------------------------------------------------------------------------------
// Expressions not supported yet

/// Skip a bracketed group, the current token being its opener, to its closer, as parsing it
/// would: each opener under the bracket limit; a closer of another kind, a `;` (but in braces)
/// or the end of the file is Clang's `expected ')'` (or `']'`, `'}'`) for the innermost group,
/// and the groups still open are given up.
///
/// \param p The parser.
static void skipBracketed(Parser *p) {
  GrowableBuffer *stack = &p->skipBrackets_;
  size_t base = ParserStack_count(stack, sizeof(ParserBracket));
  ParserBracket br;
  if (!Parser_openBracket(p, &br))
    return;
  ParserStack_push(stack, &br, sizeof(br));
  while (ParserStack_count(stack, sizeof(ParserBracket)) > base) {
    size_t top = ParserStack_count(stack, sizeof(ParserBracket)) - 1;
    ParserBracket cur = ((const ParserBracket *)stack->data)[top];
    int kind = Parser_kind(p);
    if (kind == cur.close) {
      Parser_consume(p);
      ParserStack_truncate(stack, top, sizeof(ParserBracket));
      continue;
    }
    switch (kind) {
    case TOK_LPAREN:
    case TOK_LBRACKET:
    case TOK_LBRACE:
      if (!Parser_openBracket(p, &br)) {
        ParserStack_truncate(stack, base, sizeof(ParserBracket));
        return;
      }
      ParserStack_push(stack, &br, sizeof(br));
      continue;
    case TOK_SEMI:
      if (cur.open == TOK_LBRACE) {
        Parser_consume(p);
        continue;
      }
      break;
    case TOK_RPAREN:
    case TOK_RBRACKET:
    case TOK_RBRACE:
    case TOK_EOF:
      break;
    default:
      Parser_consume(p);
      continue;
    }
    Parser_closeBracket(p, &cur);
    for (size_t i = top; i-- > base;)
      Parser_abandonBracket(p, &((const ParserBracket *)stack->data)[i]);
    ParserStack_truncate(stack, base, sizeof(ParserBracket));
  }
}

/// Skip the postfix operators (C11 6.5.2) at the current token: `[...]`, `(...)`, `.` or `->`
/// and a name, `++`, `--`.
///
/// \param p The parser.
static void skipPostfix(Parser *p) {
  for (;;) {
    switch (Parser_kind(p)) {
    case TOK_LBRACKET:
    case TOK_LPAREN:
      skipBracketed(p);
      continue;
    case TOK_DOT:
    case TOK_ARROW:
      Parser_consume(p);
      Parser_tryConsume(p, TOK_IDENT);
      continue;
    case TOK_PLUSPLUS:
    case TOK_MINUSMINUS:
      Parser_consume(p);
      continue;
    default:
      return;
    }
  }
}

/// Skip a cast-expression (C11 6.5.4) from the current token: its prefix operators and casts,
/// its primary expression (a braced group too, the initializer of a compound literal whose type
/// name was parsed) and its postfix operators. Where no operand starts, nothing more is
/// skipped: the caller reports what it expected.
///
/// \param p The parser.
static void skipCastExpression(Parser *p) {
  for (;;) {
    const CToken *tok = Parser_tok(p);
    switch (tok->kind) {
    case TOK_PLUS:
    case TOK_MINUS:
    case TOK_TILDE:
    case TOK_BANG:
    case TOK_AMP:
    case TOK_STAR:
    case TOK_PLUSPLUS:
    case TOK_MINUSMINUS:
      Parser_consume(p);
      continue;
    case TOK_LPAREN: {
      bool typeName = Parser_isTypeNameStart(p, Parser_peekNext(p));
      skipBracketed(p);
      if (typeName && Parser_kind(p) != TOK_LBRACE)
        continue; // A cast: its operand follows.
      if (typeName)
        skipBracketed(p);
      skipPostfix(p);
      return;
    }
    case TOK_LBRACE:
      skipBracketed(p);
      skipPostfix(p);
      return;
    case CTOK_KEYWORD:
      switch (tok->u.ident->canonical) {
      case KW___extension__:
        Parser_consume(p);
        continue;
      case KW_sizeof:
      case KW__Alignof:
        Parser_consume(p);
        if (Parser_kind(p) == TOK_LPAREN && Parser_isTypeNameStart(p, Parser_peekNext(p))) {
          skipBracketed(p);
          if (Parser_kind(p) == TOK_LBRACE) {
            skipBracketed(p);
            skipPostfix(p);
          }
          return;
        }
        continue;
      case KW__Generic:
      case KW___builtin_offsetof:
      case KW___builtin_va_arg:
        Parser_consume(p);
        if (Parser_kind(p) == TOK_LPAREN)
          skipBracketed(p);
        skipPostfix(p);
        return;
      default:
        return;
      }
    case TOK_IDENT:
    case CTOK_INT_CONST:
    case CTOK_FLOAT_CONST:
    case TOK_CHAR_CONST:
    case TOK_STRING:
      Parser_consume(p);
      skipPostfix(p);
      return;
    default:
      return;
    }
  }
}

/// Skip an assignment-expression (C11 6.5.16), or with \p commas an expression: to a `,` (but
/// with \p commas or in the second operand of a `?`), a `:` without its `?`, a closer, a `;` or
/// the end of the file, skipping brackets as units.
///
/// \param p The parser.
/// \param commas Whether commas are part of it.
static void skipExpression(Parser *p, bool commas) {
  unsigned questions = 0;
  for (;;) {
    switch (Parser_kind(p)) {
    case TOK_LPAREN:
    case TOK_LBRACKET:
    case TOK_LBRACE:
      skipBracketed(p);
      continue;
    case TOK_QUESTION:
      ++questions;
      break;
    case TOK_COLON:
      if (!questions)
        return;
      --questions;
      break;
    case TOK_COMMA:
      if (!commas && !questions)
        return;
      break;
    case TOK_RPAREN:
    case TOK_RBRACKET:
    case TOK_RBRACE:
    case TOK_SEMI:
    case TOK_EOF:
      return;
    default:
      break;
    }
    Parser_consume(p);
  }
}

Expr *Parser_unsupportedExpr(Parser *p, SMLoc start, UnsupportedSkip skip) {
  Sema_reportUnsupportedExpr(p->sema_, start);
  switch (skip) {
  case UNSUPPORTED_OPERAND:
    skipCastExpression(p);
    break;
  case UNSUPPORTED_POSTFIX:
    skipPostfix(p);
    break;
  case UNSUPPORTED_ASSIGNMENT:
    Parser_consume(p);
    skipExpression(p, false);
    break;
  case UNSUPPORTED_EXPRESSION:
    skipExpression(p, true);
    break;
  }
  return NULL;
}

// ---------------------------------------------------------------------------------------------
// Primary and postfix expressions

/// Parse a parenthesized expression, the current token being its `(`.
///
/// \param p The parser.
/// \return the expression, or NULL after an error.
static Expr *parseParenExpression(Parser *p) {
  ParserBracket br;
  if (!Parser_openBracket(p, &br))
    return NULL;
  Expr *e = parseExpression(p);
  if (!e) {
    Parser_skipUntil(p, TOK_RPAREN, 0, PARSER_SKIP_STOP_AT_SEMI);
    Parser_abandonBracket(p, &br);
    return NULL;
  }
  Parser_closeBracket(p, &br);
  SMRange range = {br.openLoc, p->prevEnd_};
  return Sema_actOnParen(p->sema_, e, range);
}

/// The postfix operators (C11 6.5.2) after an operand: none is supported yet. After an operand
/// that gave an error (NULL), they are skipped silently; after another one, the form is
/// reported at the operator and skipped.
///
/// \param p The parser.
/// \param e The operand, or NULL.
/// \return \p e if no postfix operator follows, else NULL.
static Expr *parsePostfix(Parser *p, Expr *e) {
  switch (Parser_kind(p)) {
  case TOK_LBRACKET:
  case TOK_LPAREN:
  case TOK_DOT:
  case TOK_ARROW:
  case TOK_PLUSPLUS:
  case TOK_MINUSMINUS:
    if (!e) {
      skipPostfix(p);
      return NULL;
    }
    return Parser_unsupportedExpr(p, Parser_tokLoc(p), UNSUPPORTED_POSTFIX);
  default:
    return e;
  }
}

/// Parse a postfix-expression (C11 6.5.2): a primary expression (6.5.1) and its postfix
/// operators. Where none can start, Clang's `expected expression`, and nothing is consumed; a
/// typedef name is `unexpected type name 'T': expected expression`. A string literal, `_Generic`,
/// `__builtin_offsetof`, `__builtin_va_arg`, a statement expression, and an identifier that
/// names an object or a function, is called or names a builtin (see Sema_actOnIdentifier()),
/// are not supported yet.
///
/// \param p The parser.
/// \return the expression, or NULL after an error.
static Expr *parsePostfixExpression(Parser *p) {
  const CToken *tok = Parser_tok(p);
  switch (tok->kind) {
  case CTOK_INT_CONST:
  case CTOK_FLOAT_CONST:
  case TOK_CHAR_CONST: {
    Expr *e = Sema_actOnLiteral(p->sema_, tok);
    Parser_consume(p);
    return parsePostfix(p, e);
  }
  case TOK_IDENT: {
    Ident *id = tok->u.ident;
    SMRange range = Parser_consume(p);
    if (Sema_lookupTypedef(p->sema_, id)) {
      SourceMgr_reportError(
          p->sm_,
          range.start,
          "unexpected type name '%s': expected expression",
          id->name->str.data);
      return NULL;
    }
    bool unsupported = false;
    Expr *e = Sema_actOnIdentifier(p->sema_, id, range, Parser_kind(p) == TOK_LPAREN, &unsupported);
    if (unsupported)
      return Parser_unsupportedExpr(p, range.start, UNSUPPORTED_POSTFIX);
    return parsePostfix(p, e);
  }
  case TOK_LPAREN:
    if (Parser_peekNext(p)->kind == TOK_LBRACE)
      return Parser_unsupportedExpr(p, tok->range.start, UNSUPPORTED_OPERAND);
    return parsePostfix(p, parseParenExpression(p));
  case TOK_STRING:
    return Parser_unsupportedExpr(p, tok->range.start, UNSUPPORTED_OPERAND);
  case CTOK_KEYWORD:
    switch (tok->u.ident->canonical) {
    case KW__Generic:
    case KW___builtin_offsetof:
    case KW___builtin_va_arg:
      return Parser_unsupportedExpr(p, tok->range.start, UNSUPPORTED_OPERAND);
    default:
      break;
    }
    break;
  default:
    break;
  }
  Parser_errorExpected(p, "expression");
  return NULL;
}

// ---------------------------------------------------------------------------------------------
// Unary and cast expressions

/// Parse a parenthesized type name after `sizeof`, `_Alignof` or as a cast, the current token
/// being its `(`. A `{` after it, a compound literal, is not supported yet: it is reported and
/// skipped with its postfix operators.
///
/// \param p The parser.
/// \param type Receives the type.
/// \param openLoc Receives the `(`.
/// \param compound Receives whether a compound literal was reported and skipped.
/// \return false after an error (the type is then not to be used).
static COMPILER_NEVER_INLINE bool
parseParenTypeName(Parser *p, QualType *type, SMLoc *openLoc, bool *compound) {
  *compound = false;
  ParserBracket br;
  if (!Parser_openBracket(p, &br))
    return false;
  *openLoc = br.openLoc;
  // As in Clang, the type is made once the `)` is matched (its ParseParenExpression()). The
  // parse is kept off the stack: a type name may recurse (`sizeof(int[sizeof(...)])`).
  ParsedTypeName *tn = FixedSizePool_alloc(&p->frames_);
  Parser_beginTypeName(p, tn);
  Parser_closeBracket(p, &br);
  bool ok = Parser_endTypeName(p, tn, type);
  FixedSizePool_free(&p->frames_, tn);
  if (Parser_kind(p) == TOK_LBRACE) {
    Parser_unsupportedExpr(p, br.openLoc, UNSUPPORTED_OPERAND);
    *compound = true;
    return false;
  }
  return ok;
}

/// \param kind A token kind.
/// \param op Receives the operator.
/// \return whether the token is a supported unary operator.
static bool unaryOp(int kind, ExprOp *op) {
  switch (kind) {
  case TOK_PLUS:
    *op = EXPR_OP_PLUS;
    return true;
  case TOK_MINUS:
    *op = EXPR_OP_MINUS;
    return true;
  case TOK_TILDE:
    *op = EXPR_OP_NOT;
    return true;
  case TOK_BANG:
    *op = EXPR_OP_LNOT;
    return true;
  default:
    return false;
  }
}

/// \param p The parser.
/// \return whether the current token is the first of its line (Clang's isAtStartOfLine()):
///   the previous token is on another line.
static bool atStartOfLine(Parser *p) {
  SourceBufferLineInfo cur, prev;
  SourceMgr *sm = p->sm_;
  if (!SourceMgr_getLineInfo(sm, SourceMgr_getFileLoc(sm, Parser_tokLoc(p)), &cur) ||
      !SourceMgr_getLineInfo(sm, SourceMgr_getFileLoc(sm, p->prevEnd_), &prev))
    return false;
  return cur.physicalLineNo != prev.physicalLineNo || cur.physicalFileName != prev.physicalFileName;
}

/// After `sizeof` or `_Alignof` of a type name: a postfix operator there is not allowed by the
/// grammar. Clang's `expression cannot be followed by a postfix '(' operator; add parentheses`
/// for `[`, `(`, `++` and `--` (unless they start a line: the caller then reports what it
/// expected) and for `.` and `->`; the postfix operator is then parsed as such.
///
/// \param p The parser.
/// \param e The `sizeof` or `_Alignof` expression, or NULL.
/// \return \p e, or what the postfix operator after it gives.
static Expr *parseSuffixAfterTrait(Parser *p, Expr *e) {
  const char *spelling;
  switch (Parser_kind(p)) {
  case TOK_LBRACKET:
    spelling = "'['";
    break;
  case TOK_LPAREN:
    spelling = "'('";
    break;
  case TOK_PLUSPLUS:
    spelling = "'++'";
    break;
  case TOK_MINUSMINUS:
    spelling = "'--'";
    break;
  case TOK_DOT:
    spelling = "'.'";
    break;
  case TOK_ARROW:
    spelling = "'->'";
    break;
  default:
    return e;
  }
  if (Parser_kind(p) != TOK_DOT && Parser_kind(p) != TOK_ARROW && atStartOfLine(p))
    return e;
  if (e) {
    SourceMgr_reportError(
        p->sm_,
        Parser_tokLoc(p),
        "expression cannot be followed by a postfix %s operator; add parentheses",
        spelling);
  }
  return parsePostfix(p, e);
}

/// \param spelling The keyword of `sizeof` or `_Alignof` as written.
/// \return its name in Clang's message about a type name without parentheses: `sizeof`,
///   `_Alignof`, or `__alignof` for both GNU spellings.
static const char *traitKeywordName(Keyword spelling) {
  return spelling == KW_sizeof ? "sizeof" : spelling == KW__Alignof ? "_Alignof" : "__alignof";
}

/// Parse a cast-expression (C11 6.5.4) or a unary-expression (6.5.3): the prefix operators and
/// casts in front of the operand are collected on the parser's stack, then applied to it from
/// the innermost out. `sizeof` and `_Alignof` followed by a parenthesized type name are an
/// operand of their own; followed by anything else they take a unary-expression. `&`, unary
/// `*`, `++`, `--` and a cast to a type other than an integer type are not supported yet.
///
/// \param p The parser.
/// \return the expression, or NULL after an error.
static Expr *parseCastExpression(Parser *p) {
  GrowableBuffer *stack = &p->prefixes_;
  size_t base = ParserStack_count(stack, sizeof(PendingPrefix));
  Expr *e = NULL;
  for (bool more = true; more;) {
    const CToken *tok = Parser_tok(p);
    PendingPrefix pp;
    memset(&pp, 0, sizeof(pp));
    pp.loc = tok->range.start;
    if (unaryOp(tok->kind, &pp.op)) {
      pp.kind = PREFIX_UNARY;
      Parser_consume(p);
      ParserStack_push(stack, &pp, sizeof(pp));
      continue;
    }
    switch (tok->kind) {
    case TOK_LPAREN:
      if (!Parser_isTypeNameStart(p, Parser_peekNext(p))) {
        e = parsePostfixExpression(p);
        more = false;
        break;
      }
      pp.kind = PREFIX_CAST;
      bool compound = false;
      pp.typeOk = parseParenTypeName(p, &pp.type, &pp.loc, &compound);
      if (p->cutOff_ || compound) {
        more = false;
        break;
      }
      if (pp.typeOk && Sema_isUnsupportedCast(pp.type)) {
        e = Parser_unsupportedExpr(p, pp.loc, UNSUPPORTED_OPERAND);
        more = false;
        break;
      }
      ParserStack_push(stack, &pp, sizeof(pp));
      break;
    case TOK_AMP:
    case TOK_STAR:
    case TOK_PLUSPLUS:
    case TOK_MINUSMINUS:
      e = Parser_unsupportedExpr(p, tok->range.start, UNSUPPORTED_OPERAND);
      more = false;
      break;
    case CTOK_KEYWORD:
      if (tok->u.ident->canonical == KW___extension__) {
        // The silencing starts before the operand's first token is read, and ends once its
        // operator is applied, as Clang's does.
        SourceMgr_pushExtensionsSilenced(p->sm_);
        pp.kind = PREFIX_EXTENSION;
        Parser_consume(p);
        ParserStack_push(stack, &pp, sizeof(pp));
        break;
      }
      if (tok->u.ident->canonical == KW_sizeof || tok->u.ident->canonical == KW__Alignof) {
        pp.kind = PREFIX_TRAIT;
        pp.spelling = tok->u.ident->keyword;
        SMLoc kwEnd = Parser_consume(p).end;
        if (Parser_kind(p) == TOK_LPAREN && Parser_isTypeNameStart(p, Parser_peekNext(p))) {
          QualType t;
          SMLoc openLoc;
          bool compound = false;
          if (parseParenTypeName(p, &t, &openLoc, &compound)) {
            e = Sema_actOnTraitType(p->sema_, pp.spelling, pp.loc, t, p->prevEnd_);
            e = parseSuffixAfterTrait(p, e);
          }
          more = false;
          break;
        }
        if (Parser_isTypeNameStart(p, Parser_tok(p))) {
          // A type name without its parentheses: Clang's error, recovered as if they were
          // there.
          QualType t;
          bool ok = Parser_parseTypeName(p, &t);
          SourceMgr_reportError(
              p->sm_,
              kwEnd,
              "expected parentheses around type name in %s expression",
              traitKeywordName(pp.spelling));
          if (ok)
            e = Sema_actOnTraitType(p->sema_, pp.spelling, pp.loc, t, p->prevEnd_);
          e = parseSuffixAfterTrait(p, e);
          more = false;
          break;
        }
        // The operand is not evaluated.
        Sema_setUnevaluated(p->sema_, p->sema_->unevaluated + 1);
        ParserStack_push(stack, &pp, sizeof(pp));
        break;
      }
      e = parsePostfixExpression(p);
      more = false;
      break;
    default:
      e = parsePostfixExpression(p);
      more = false;
      break;
    }
  }
  for (size_t i = ParserStack_count(stack, sizeof(PendingPrefix)); i-- > base;) {
    const PendingPrefix *pp = &((const PendingPrefix *)stack->data)[i];
    switch (pp->kind) {
    case PREFIX_UNARY:
      e = Sema_actOnUnary(p->sema_, pp->op, pp->loc, e);
      break;
    case PREFIX_CAST:
      e = pp->typeOk ? Sema_actOnCast(p->sema_, pp->loc, pp->type, e) : NULL;
      break;
    case PREFIX_TRAIT:
      Sema_setUnevaluated(p->sema_, p->sema_->unevaluated - 1);
      e = Sema_actOnTraitExpr(p->sema_, pp->spelling, pp->loc, e);
      break;
    case PREFIX_EXTENSION:
      e = Sema_actOnUnary(p->sema_, EXPR_OP_EXTENSION, pp->loc, e);
      SourceMgr_popExtensionsSilenced(p->sm_);
      break;
    }
  }
  ParserStack_truncate(stack, base, sizeof(PendingPrefix));
  return e;
}

// ---------------------------------------------------------------------------------------------
// Binary and conditional expressions

/// \param p The parser.
/// \param i An index on the operator stack.
/// \return the operator there.
static PendingOp *opAt(Parser *p, size_t i) {
  return &((PendingOp *)p->operators_.data)[i];
}

/// \param p The parser.
/// \return the number of pending operators.
static size_t opCount(Parser *p) {
  return ParserStack_count(&p->operators_, sizeof(PendingOp));
}

/// \param p The parser.
/// \param e An operand, or NULL.
static void pushOperand(Parser *p, Expr *e) {
  ParserStack_push(&p->operands_, &e, sizeof(e));
}

/// \param p The parser.
/// \return the last operand, taken off the stack.
static Expr *popOperand(Parser *p) {
  size_t n = ParserStack_count(&p->operands_, sizeof(Expr *));
  assert(n && "an operand is pending");
  Expr *e = ((Expr **)p->operands_.data)[n - 1];
  ParserStack_truncate(&p->operands_, n - 1, sizeof(Expr *));
  return e;
}

/// Apply the last pending operator, a binary or a conditional one, to its operands.
///
/// \param p The parser.
static void reduce(Parser *p) {
  size_t top = opCount(p) - 1;
  PendingOp op = *opAt(p, top);
  ParserStack_truncate(&p->operators_, top, sizeof(PendingOp));
  Expr *rhs = popOperand(p);
  Expr *lhs = popOperand(p);
  if (op.kind == PENDING_CONDITIONAL) {
    pushOperand(p, Sema_actOnConditional(p->sema_, lhs, op.loc, op.middle, op.colonLoc, rhs));
    return;
  }
  if (op.kind == PENDING_GNU_CONDITIONAL) {
    pushOperand(p, Sema_actOnGnuConditional(p->sema_, lhs, op.loc, op.colonLoc, rhs));
    return;
  }
  assert(op.kind == PENDING_BINARY && "a binary operator");
  pushOperand(p, Sema_actOnBinary(p->sema_, op.op, op.loc, lhs, rhs));
}

/// End the second operand of the innermost pending `?`: apply the operators after it, and make
/// it a conditional operator waiting for its third operand.
///
/// \param p The parser.
/// \param colonLoc Where its `:` is.
static void closeQuestion(Parser *p, SMLoc colonLoc) {
  while (opAt(p, opCount(p) - 1)->kind != PENDING_QUESTION)
    reduce(p);
  PendingOp *q = opAt(p, opCount(p) - 1);
  q->kind = PENDING_CONDITIONAL;
  q->colonLoc = colonLoc;
  q->middle = popOperand(p);
}

/// Parse the binary operators, the comma and the conditional operator of precedence \p minPrec
/// or higher (C11 6.5.5-6.5.15, 6.5.17), by precedence climbing on the parser's stacks. The
/// second operand of a conditional is an expression, commas included. A `?` without its `:`
/// is Clang's `expected ':'` with the note `to match this '?'`, and the third operand is
/// parsed where the `:` should be, as Clang does. An assignment operator, where one may be,
/// starts an assignment, which is not supported yet.
///
/// \param p The parser.
/// \param minPrec The lowest precedence of the operators to take: PREC_COMMA, PREC_ASSIGNMENT
///   or PREC_CONDITIONAL.
/// \return the expression, or NULL after an error.
static Expr *parseBinary(Parser *p, int minPrec) {
  size_t opBase = opCount(p);
  size_t questions = 0;
  pushOperand(p, parseCastExpression(p));
  for (;;) {
    int kind = Parser_kind(p);
    if (isAssignmentOperator(kind) && (questions || minPrec <= PREC_ASSIGNMENT)) {
      // An assignment, not supported yet. Its left operand is what has higher precedence.
      while (opCount(p) > opBase && opAt(p, opCount(p) - 1)->kind != PENDING_QUESTION &&
             opAt(p, opCount(p) - 1)->prec > PREC_ASSIGNMENT)
        reduce(p);
      Expr *lhs = popOperand(p);
      if (lhs) {
        pushOperand(p, Parser_unsupportedExpr(p, lhs->range.start, UNSUPPORTED_ASSIGNMENT));
      } else {
        // After an error in the left operand, the rest is skipped silently.
        Parser_consume(p);
        skipExpression(p, false);
        pushOperand(p, NULL);
      }
      continue;
    }
    if (questions && kind == TOK_COLON) {
      closeQuestion(p, Parser_consume(p).start);
      --questions;
      pushOperand(p, parseCastExpression(p));
      continue;
    }
    ExprOp op = EXPR_OP_COMMA;
    int prec = binaryPrec(kind, &op);
    if (prec == PREC_NONE || prec < (questions ? PREC_COMMA : minPrec)) {
      if (!questions)
        break;
      // The second operand of a `?` ends without its `:`.
      size_t q = opCount(p);
      while (opAt(p, --q)->kind != PENDING_QUESTION) {
      }
      SMLoc loc = Parser_tokLoc(p);
      Parser_errorExpected(p, "':'");
      SourceMgr_reportNote(p->sm_, opAt(p, q)->loc, "to match this '?'");
      closeQuestion(p, loc);
      --questions;
      pushOperand(p, parseCastExpression(p));
      continue;
    }
    PendingOp pending;
    memset(&pending, 0, sizeof(pending));
    pending.prec = prec;
    if (kind == TOK_QUESTION) {
      // The condition is everything of higher precedence before the `?`.
      while (opCount(p) > opBase && opAt(p, opCount(p) - 1)->kind == PENDING_BINARY &&
             opAt(p, opCount(p) - 1)->prec > PREC_CONDITIONAL)
        reduce(p);
      if (Parser_peekNext(p)->kind == TOK_COLON) {
        // GNU `a ?: b`: the condition is the second operand too.
        pending.kind = PENDING_GNU_CONDITIONAL;
        pending.loc = Parser_consume(p).start;
        pending.colonLoc = Parser_consume(p).start;
        ParserStack_push(&p->operators_, &pending, sizeof(pending));
        pushOperand(p, parseCastExpression(p));
        continue;
      }
      pending.kind = PENDING_QUESTION;
      ++questions;
    } else {
      // The binary operators are left-associative.
      while (opCount(p) > opBase && opAt(p, opCount(p) - 1)->kind != PENDING_QUESTION &&
             opAt(p, opCount(p) - 1)->prec >= prec)
        reduce(p);
      pending.kind = PENDING_BINARY;
      pending.op = op;
    }
    pending.loc = Parser_consume(p).start;
    ParserStack_push(&p->operators_, &pending, sizeof(pending));
    pushOperand(p, parseCastExpression(p));
  }
  while (opCount(p) > opBase)
    reduce(p);
  return popOperand(p);
}

/// Parse an expression (C11 6.5.17): assignment-expressions separated by commas.
///
/// \param p The parser.
/// \return the expression, or NULL after an error.
static Expr *parseExpression(Parser *p) {
  return parseBinary(p, PREC_COMMA);
}

Expr *Parser_parseExpression(Parser *p) {
  return parseExpression(p);
}

Expr *Parser_parseAssignmentExpression(Parser *p) {
  return parseBinary(p, PREC_ASSIGNMENT);
}

Expr *Parser_parseConstantExpression(Parser *p) {
  return parseBinary(p, PREC_CONDITIONAL);
}
