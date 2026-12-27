/// \file ParseExpr.c
/// The parser of expressions (C11 6.5): the prefix operators, casts, `sizeof` and `_Alignof`,
/// the binary operators, the conditional operator, the assignments and the comma; the primary
/// and postfix expressions are ParsePostfix.c's, compound literals ParseInit.c's. A block literal
/// is reported and skipped as a unit (Parser_blockLiteral()).
///
/// Without brackets the parse is iterative. The binary, conditional and assignment operators are
/// parsed by precedence climbing on two stacks of the parser's own (operands and pending
/// operators), a `?` waiting on the operator stack for its `:` like an open bracket, an
/// assignment, right-associative, waiting for its right operand like a binary operator; the
/// prefix operators and casts in front of an operand wait on a third stack until it is parsed.
/// Only brackets (and the type names in them) recurse, and they are bounded by the bracket
/// limit.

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
  /// An assignment operator waiting for its right operand.
  PENDING_ASSIGN,
} PendingOpKind;

/// An operator on the operator stack.
typedef struct PendingOp {
  /// What it is.
  PendingOpKind kind;
  /// The operator of PENDING_BINARY and PENDING_ASSIGN.
  ExprOp op;
  /// Its precedence.
  int prec;
  /// The operator, or the `?`.
  SMLoc loc;
  /// The `:` of PENDING_CONDITIONAL and PENDING_GNU_CONDITIONAL.
  SMLoc colonLoc;
  /// The second operand of PENDING_CONDITIONAL, or NULL if nothing is left of it.
  Expr *middle;
  /// What Sema_openUndeclared() gave before the first operand, and before the operand after it.
  UndeclaredMark first, last;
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
  /// What the type name of PREFIX_CAST gave.
  TypeNameResult typeResult;
  /// What Sema_openUndeclared() gave before the operand of PREFIX_CAST.
  UndeclaredMark open;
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

/// \param kind A token kind.
/// \param op Receives the operator of an assignment operator.
/// \return whether it is an assignment operator (C11 6.5.16).
static bool assignmentOperator(int kind, ExprOp *op) {
  switch (kind) {
  case TOK_EQ:
    *op = EXPR_OP_ASSIGN;
    return true;
  case TOK_STAREQ:
    *op = EXPR_OP_MUL_ASSIGN;
    return true;
  case TOK_DIVEQ:
    *op = EXPR_OP_DIV_ASSIGN;
    return true;
  case TOK_PERCENTEQ:
    *op = EXPR_OP_REM_ASSIGN;
    return true;
  case TOK_PLUSEQ:
    *op = EXPR_OP_ADD_ASSIGN;
    return true;
  case TOK_MINUSEQ:
    *op = EXPR_OP_SUB_ASSIGN;
    return true;
  case TOK_LTLTEQ:
    *op = EXPR_OP_SHL_ASSIGN;
    return true;
  case TOK_GTGTEQ:
    *op = EXPR_OP_SHR_ASSIGN;
    return true;
  case TOK_AMPEQ:
    *op = EXPR_OP_AND_ASSIGN;
    return true;
  case TOK_CARETEQ:
    *op = EXPR_OP_XOR_ASSIGN;
    return true;
  case TOK_PIPEEQ:
    *op = EXPR_OP_OR_ASSIGN;
    return true;
  default:
    return false;
  }
}

// ---------------------------------------------------------------------------------------------
// Block literals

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

Expr *Parser_blockLiteral(Parser *p) {
  SMLoc caret = Parser_consume(p).start;
  if (Parser_kind(p) == TOK_LPAREN) {
    skipBracketed(p);
  } else if (Parser_kind(p) != TOK_LBRACE) {
    // Kept off the stack, as a type name may recurse.
    ParsedTypeName *tn = FixedSizePool_alloc(&p->frames_);
    Parser_beginTypeName(p, tn);
    QualType type;
    Parser_endTypeName(p, tn, &type);
    FixedSizePool_free(&p->frames_, tn);
  }
  if (Parser_kind(p) != TOK_LBRACE) {
    Parser_errorExpected(p, "expression");
    return NULL;
  }
  if (Sema_checkBlocks(p->sema_, caret))
    SourceMgr_reportError(p->sm_, caret, "block literals are not supported");
  skipBracketed(p);
  skipPostfix(p);
  return Sema_recoveryExpr(p->sema_, (SMRange){caret, p->prevEnd_}, caret, NULL, 0);
}

// ---------------------------------------------------------------------------------------------
// Unary and cast expressions

/// Parse a parenthesized type name after `sizeof`, `_Alignof` or as a cast, the current token
/// being its `(`. A `{` after it starts a compound literal, which the caller parses.
///
/// \param p The parser.
/// \param type Receives the type.
/// \param openLoc Receives the `(`.
/// \param compound Receives whether a `{` follows: the type name is that of a compound literal.
/// \return what the type name gives; \p type is NULL but for TYPE_NAME_VALID.
static COMPILER_NEVER_INLINE TypeNameResult
parseParenTypeName(Parser *p, QualType *type, SMLoc *openLoc, bool *compound) {
  *type = (QualType){NULL, 0};
  *compound = false;
  ParserBracket br;
  if (!Parser_openBracket(p, &br))
    return TYPE_NAME_MALFORMED;
  *openLoc = br.openLoc;
  // As in Clang, the type is made once the `)` is matched (its ParseParenExpression()). The
  // parse is kept off the stack: a type name may recurse (`sizeof(int[sizeof(...)])`).
  ParsedTypeName *tn = FixedSizePool_alloc(&p->frames_);
  bool colonTaken = Parser_setColonTaken(p, false);
  Parser_beginTypeName(p, tn);
  Parser_setColonTaken(p, colonTaken);
  Parser_closeBracket(p, &br);
  TypeNameResult result = Parser_endTypeName(p, tn, type);
  FixedSizePool_free(&p->frames_, tn);
  if (result != TYPE_NAME_VALID)
    *type = (QualType){NULL, 0};
  *compound = Parser_kind(p) == TOK_LBRACE;
  return result;
}

/// \param kind A token kind.
/// \param op Receives the operator.
/// \return whether the token is a prefix operator.
static bool unaryOp(int kind, ExprOp *op) {
  switch (kind) {
  case TOK_AMP:
    *op = EXPR_OP_ADDR;
    return true;
  case TOK_STAR:
    *op = EXPR_OP_DEREF;
    return true;
  case TOK_PLUSPLUS:
    *op = EXPR_OP_PRE_INC;
    return true;
  case TOK_MINUSMINUS:
    *op = EXPR_OP_PRE_DEC;
    return true;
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
/// \param e The `sizeof` or `_Alignof` expression, or NULL: nothing is parsed then.
/// \param open What Sema_openUndeclared() gave before it.
/// \return \p e, or what the postfix operator after it gives.
static Expr *parseSuffixAfterTrait(Parser *p, Expr *e, UndeclaredMark open) {
  if (!e)
    return NULL;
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
  SourceMgr_reportError(
      p->sm_,
      Parser_tokLoc(p),
      "expression cannot be followed by a postfix %s operator; add parentheses",
      spelling);
  return Parser_parsePostfixOperators(p, e, open);
}

/// Parse the operand of `sizeof` or `_Alignof` that starts with a parenthesized type name, and its
/// postfix operators, the current token being its `(`: the type, or a compound literal, an
/// expression that is not evaluated.
///
/// \param p The parser.
/// \param spelling The keyword as written.
/// \param loc The keyword.
/// \param open What Sema_openUndeclared() gave before it.
/// \return the expression, or NULL if nothing is left of it.
static Expr *parseTraitOfTypeName(Parser *p, Keyword spelling, SMLoc loc, UndeclaredMark open) {
  QualType type;
  SMLoc openLoc;
  bool compound;
  TypeNameResult result = parseParenTypeName(p, &type, &openLoc, &compound);
  if (p->cutOff_)
    return NULL;
  if (compound) {
    Sema_setUnevaluated(p->sema_, p->sema_->unevaluated + 1);
    Expr *operand = Parser_parseCompoundLiteral(p, type, openLoc);
    if (operand)
      operand = Parser_parsePostfixOperators(p, operand, open);
    Sema_setUnevaluated(p->sema_, p->sema_->unevaluated - 1);
    return Sema_actOnTraitExpr(p->sema_, spelling, loc, operand);
  }
  Expr *e = NULL;
  if (result == TYPE_NAME_VALID)
    e = Sema_actOnTraitType(p->sema_, spelling, loc, type, p->prevEnd_);
  return parseSuffixAfterTrait(p, e, open);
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
/// operand of their own; followed by anything else they take a unary-expression, which is not
/// evaluated. A cast to a type name with an error of the parse is given up there; to one whose type
/// is invalid, once its operand is parsed.
///
/// \param p The parser.
/// \return the expression, or NULL if nothing is left of it.
static Expr *parseCastExpression(Parser *p) {
  GrowableBuffer *stack = &p->prefixes_;
  size_t base = ParserStack_count(stack, sizeof(PendingPrefix));
  Expr *e = NULL;
  for (bool more = true; more;) {
    const CToken *tok = Parser_tok(p);
    UndeclaredMark open = Sema_openUndeclared(p->sema_);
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
        size_t count = ParserStack_count(stack, sizeof(pp));
        const PendingPrefix *before =
            count > base ? &((const PendingPrefix *)stack->data)[count - 1] : NULL;
        if (before && before->kind == PREFIX_CAST) {
          e = Parser_parseCastOperand(p, before->typeResult != TYPE_NAME_INVALID);
        } else if (before && before->kind == PREFIX_TRAIT) {
          // Clang leaves the postfix operators after the parentheses if nothing is left of them.
          e = Parser_parseParenExpression(p);
          if (e)
            e = Parser_parsePostfixOperators(p, e, open);
        } else {
          e = Parser_parsePostfixExpression(p);
        }
        more = false;
        break;
      }
      pp.kind = PREFIX_CAST;
      bool compound = false;
      pp.typeResult = parseParenTypeName(p, &pp.type, &pp.loc, &compound);
      if (p->cutOff_) {
        more = false;
        break;
      }
      if (compound) {
        // `(T){...}` and its postfix operators: the operand of the prefixes before it.
        e = Parser_parseCompoundLiteral(p, pp.type, pp.loc);
        e = Parser_parsePostfixOperators(p, e, open);
        more = false;
        break;
      }
      if (pp.typeResult == TYPE_NAME_MALFORMED) {
        more = false;
        break;
      }
      pp.open = Sema_openUndeclared(p->sema_);
      ParserStack_push(stack, &pp, sizeof(pp));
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
          e = parseTraitOfTypeName(p, pp.spelling, pp.loc, open);
          more = false;
          break;
        }
        if (Parser_isTypeNameStart(p, Parser_tok(p))) {
          // A type name without its parentheses: Clang's error, after which there is no
          // expression.
          QualType t;
          Parser_parseTypeName(p, &t);
          SourceMgr_reportError(
              p->sm_,
              kwEnd,
              "expected parentheses around type name in %s expression",
              traitKeywordName(pp.spelling));
          more = false;
          break;
        }
        // The operand is not evaluated.
        Sema_setUnevaluated(p->sema_, p->sema_->unevaluated + 1);
        ParserStack_push(stack, &pp, sizeof(pp));
        break;
      }
      e = Parser_parsePostfixExpression(p);
      more = false;
      break;
    default:
      e = Parser_parsePostfixExpression(p);
      more = false;
      break;
    }
  }
  for (size_t i = ParserStack_count(stack, sizeof(PendingPrefix)); i-- > base;) {
    const PendingPrefix *pp = &((const PendingPrefix *)stack->data)[i];
    switch (pp->kind) {
    case PREFIX_UNARY: {
      // Clang tells `*` it is the operand of `&` when no parentheses separate them.
      bool addressOf = i > base && pp[-1].kind == PREFIX_UNARY && pp[-1].op == EXPR_OP_ADDR;
      e = Sema_actOnUnary(p->sema_, pp->op, pp->loc, e, addressOf);
      break;
    }
    case PREFIX_CAST:
      e = Sema_closeUndeclared(p->sema_, pp->open, e);
      if (pp->typeResult == TYPE_NAME_VALID)
        e = Sema_actOnCast(p->sema_, pp->loc, pp->type, e);
      else
        e = NULL;
      break;
    case PREFIX_TRAIT:
      Sema_setUnevaluated(p->sema_, p->sema_->unevaluated - 1);
      e = Sema_actOnTraitExpr(p->sema_, pp->spelling, pp->loc, e);
      break;
    case PREFIX_EXTENSION:
      e = Sema_actOnUnary(p->sema_, EXPR_OP_EXTENSION, pp->loc, e, false);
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
  // As in Clang, where nothing is left of an operand, what waits of the others is reported.
  if (!lhs || !rhs || (op.kind == PENDING_CONDITIONAL && !op.middle))
    Sema_reportWaitingTypos(p->sema_, op.first);
  if (op.kind == PENDING_CONDITIONAL) {
    pushOperand(p, Sema_actOnConditional(p->sema_, lhs, op.loc, op.middle, op.colonLoc, rhs));
    return;
  }
  if (op.kind == PENDING_GNU_CONDITIONAL) {
    pushOperand(p, Sema_actOnGnuConditional(p->sema_, lhs, op.loc, op.colonLoc, rhs));
    return;
  }
  if (op.kind == PENDING_ASSIGN) {
    pushOperand(p, Sema_actOnAssign(p->sema_, op.op, op.loc, lhs, rhs));
    return;
  }
  assert(op.kind == PENDING_BINARY && "a binary operator");
  pushOperand(p, Sema_actOnBinary(p->sema_, op.op, op.loc, lhs, rhs));
}

/// Parse the operand after an operator. As in Clang, if nothing is left of it, what waits of the
/// operands before it is reported at once.
///
/// \param p The parser.
/// \param first PendingOp::first of the operator.
static void parseNextOperand(Parser *p, UndeclaredMark first) {
  Expr *e = parseCastExpression(p);
  if (!e)
    Sema_reportWaitingTypos(p->sema_, first);
  pushOperand(p, e);
}

/// Put an operator on the stack, and parse the operand after it.
///
/// \param p The parser.
/// \param op The operator, consumed; receives its marks.
/// \param base The number of operators below those of the expression.
/// \param start What Sema_openUndeclared() gave before the expression.
static void pushOperator(Parser *p, PendingOp *op, size_t base, UndeclaredMark start) {
  size_t count = opCount(p);
  op->first = count > base ? opAt(p, count - 1)->last : start;
  op->last = Sema_openUndeclared(p->sema_);
  ParserStack_push(&p->operators_, op, sizeof(*op));
  // The second operand of a `?` is an expression of its own.
  parseNextOperand(p, op->kind == PENDING_QUESTION ? op->last : op->first);
}

/// Apply the operators after the innermost pending `?`: its second operand has ended.
///
/// \param p The parser.
/// \return the `?`.
static PendingOp *endMiddle(Parser *p) {
  while (opAt(p, opCount(p) - 1)->kind != PENDING_QUESTION)
    reduce(p);
  return opAt(p, opCount(p) - 1);
}

/// Make the innermost pending `?` a conditional operator waiting for its third operand.
///
/// \param p The parser.
/// \param colonLoc Where its `:` is.
/// \return PendingOp::first of the operator.
static UndeclaredMark closeQuestion(Parser *p, SMLoc colonLoc) {
  PendingOp *q = endMiddle(p);
  q->kind = PENDING_CONDITIONAL;
  q->colonLoc = colonLoc;
  q->middle = popOperand(p);
  if (!q->middle)
    Sema_reportWaitingTypos(p->sema_, q->first);
  q->last = Sema_openUndeclared(p->sema_);
  return q->first;
}

/// \param p The parser.
/// \param tok A token after a comma.
/// \return whether no expression starts with it (Clang's isNotExpressionStart()): a brace, a
///   keyword of a statement, what starts a declaration.
static bool cannotStartOperand(Parser *p, const CToken *tok) {
  if (tok->kind == TOK_LBRACE || tok->kind == TOK_RBRACE)
    return true;
  if (tok->kind == CTOK_KEYWORD) {
    switch (tok->u.ident->canonical) {
    case KW_for:
    case KW_while:
    case KW_if:
    case KW_else:
    case KW_goto:
      return true;
    default:
      break;
    }
  }
  return Parser_isDeclarationSpecifier(p, tok);
}

/// Parse the binary operators, the comma and the conditional operator of precedence \p minPrec
/// or higher (C11 6.5.5-6.5.15, 6.5.17), by precedence climbing on the parser's stacks. The
/// second operand of a conditional is an expression, commas included. A `?` without its `:`
/// is Clang's `expected ':'` with the note `to match this '?'`, and the third operand is
/// parsed where the `:` should be, as Clang does. A comma before a token that cannot start an
/// operand is not taken: it belongs to what the expression is in. An assignment operator, where
/// one may be (\p minPrec allows it, or in the second operand of a `?`), takes as its left operand
/// what has a higher precedence before it, and is right-associative.
///
/// \param p The parser.
/// \param minPrec The lowest precedence of the operators to take: PREC_COMMA, PREC_ASSIGNMENT
///   or PREC_CONDITIONAL.
/// \return the expression, or NULL if nothing is left of it.
static Expr *parseBinary(Parser *p, int minPrec) {
  size_t opBase = opCount(p);
  UndeclaredMark start = Sema_openUndeclared(p->sema_);
  size_t questions = 0;
  // Outside the second operands of its own conditional operators.
  bool colonTaken = p->colonTaken_;
  pushOperand(p, parseCastExpression(p));
  for (;;) {
    int kind = Parser_kind(p);
    ExprOp assignOp = EXPR_OP_ASSIGN;
    if (assignmentOperator(kind, &assignOp) && (questions || minPrec <= PREC_ASSIGNMENT)) {
      // Its left operand is what has higher precedence; an assignment before it waits for its
      // right operand, which this one is part of.
      while (opCount(p) > opBase && opAt(p, opCount(p) - 1)->kind != PENDING_QUESTION &&
             opAt(p, opCount(p) - 1)->prec > PREC_ASSIGNMENT)
        reduce(p);
      PendingOp pending;
      memset(&pending, 0, sizeof(pending));
      pending.kind = PENDING_ASSIGN;
      pending.op = assignOp;
      pending.prec = PREC_ASSIGNMENT;
      pending.loc = Parser_consume(p).start;
      pushOperator(p, &pending, opBase, start);
      continue;
    }
    if (questions && kind == TOK_COLON) {
      UndeclaredMark first = closeQuestion(p, Parser_consume(p).start);
      Parser_setColonTaken(p, --questions || colonTaken);
      parseNextOperand(p, first);
      continue;
    }
    ExprOp op = EXPR_OP_COMMA;
    int prec = binaryPrec(kind, &op);
    bool taken = prec != PREC_NONE && prec >= (questions ? PREC_COMMA : minPrec);
    if (taken && prec == PREC_COMMA)
      taken = !cannotStartOperand(p, Parser_peekNext(p));
    if (!taken) {
      if (!questions)
        break;
      // The second operand of a `?` ends without its `:`.
      const PendingOp *question = endMiddle(p);
      SMLoc loc = Parser_tokLoc(p);
      Parser_errorExpected(p, "':'");
      SourceMgr_reportNote(p->sm_, question->loc, "to match this '?'");
      UndeclaredMark first = closeQuestion(p, loc);
      Parser_setColonTaken(p, --questions || colonTaken);
      parseNextOperand(p, first);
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
        pushOperator(p, &pending, opBase, start);
        continue;
      }
      pending.kind = PENDING_QUESTION;
      ++questions;
      Parser_setColonTaken(p, true);
    } else {
      // The binary operators are left-associative.
      while (opCount(p) > opBase && opAt(p, opCount(p) - 1)->kind != PENDING_QUESTION &&
             opAt(p, opCount(p) - 1)->prec >= prec)
        reduce(p);
      pending.kind = PENDING_BINARY;
      pending.op = op;
    }
    pending.loc = Parser_consume(p).start;
    pushOperator(p, &pending, opBase, start);
  }
  while (opCount(p) > opBase)
    reduce(p);
  return popOperand(p);
}

Expr *Parser_parseCastExpression(Parser *p) {
  return parseCastExpression(p);
}

Expr *Parser_parseExpression(Parser *p) {
  return parseBinary(p, PREC_COMMA);
}

Expr *Parser_parseAssignmentExpression(Parser *p) {
  return parseBinary(p, PREC_ASSIGNMENT);
}

Expr *Parser_parseConstantExpression(Parser *p) {
  UndeclaredMark open = Sema_openUndeclared(p->sema_);
  Expr *e = parseBinary(p, PREC_CONDITIONAL);
  return Sema_closeUndeclared(p->sema_, open, e);
}
