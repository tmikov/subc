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
/// limit. So that a level of the recursion takes little of the machine stack, what waits for an
/// operand is on the parser's stacks, not in local variables, and what needs more of those (a type
/// name, `sizeof`) is in functions of its own.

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
} PendingOp;

/// An operand on the operand stack.
typedef struct PendingOperand {
  /// The expression; NULL if nothing is left of it, or while it is parsed.
  Expr *expr;
  /// What Sema_openUndeclared() gave before it (before its first operand, if operators have been
  /// applied to it).
  UndeclaredMark open;
} PendingOperand;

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
  /// GNU `__real__` or `__imag__`, reported as not supported yet.
  PREFIX_UNSUPPORTED,
} PendingPrefixKind;

/// The use of a structure, union or enumeration by a cast, which waits for the operand.
typedef struct TagUse {
  /// Its declaration; NULL if there is none.
  const Decl *decl;
  /// Where it is used.
  SMLoc loc;
} TagUse;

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
  /// The operator of PREFIX_UNARY, whole.
  SMRange range;
  /// The type of PREFIX_CAST.
  QualType type;
  /// What the type name of PREFIX_CAST gave.
  TypeNameResult typeResult;
  /// What PREFIX_CAST uses once its operand is parsed.
  TagUse used;
  /// What Sema_openUndeclared() gave before the operand of PREFIX_CAST or PREFIX_TRAIT.
  UndeclaredMark open;
  /// The context around the operand of PREFIX_TRAIT.
  EvalContext around;
  /// What Sema_markAgain() gave before the operand of PREFIX_TRAIT.
  size_t mark;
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
/// and the groups still open are left so.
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
/// \param used For a cast, receives the use that waits for the operand; NULL otherwise.
/// \return what the type name gives; \p type is NULL but for TYPE_NAME_VALID.
static COMPILER_NEVER_INLINE TypeNameResult
parseParenTypeName(Parser *p, QualType *type, SMLoc *openLoc, bool *compound, TagUse *used) {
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
  *compound = Parser_kind(p) == TOK_LBRACE;
  if (used && !*compound) {
    tn->ds.isUsedLater = true;
    *used = (TagUse){Sema_specifiedTag(p->sema_, &tn->ds), tn->ds.usedLoc};
  }
  TypeNameResult result = Parser_endTypeName(p, tn, type);
  FixedSizePool_free(&p->frames_, tn);
  if (result != TYPE_NAME_VALID)
    *type = (QualType){NULL, 0};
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
static COMPILER_NEVER_INLINE bool atStartOfLine(Parser *p) {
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

/// Put a prefix operator or a cast on the stack.
///
/// \param p The parser.
/// \param kind What it is.
/// \param loc PendingPrefix::loc.
/// \return it, the rest zero; valid until the stack grows.
static PendingPrefix *pushPrefix(Parser *p, PendingPrefixKind kind, SMLoc loc) {
  PendingPrefix *pp = ParserStack_add(&p->prefixes_, sizeof(PendingPrefix));
  memset(pp, 0, sizeof(*pp));
  pp->kind = kind;
  pp->loc = loc;
  return pp;
}

/// Parse a cast, the current token being its `(` and the next one the start of a type name, and put
/// it on the stack; or the compound literal that it starts, with its postfix operators, the operand
/// of the prefixes before it.
///
/// \param p The parser.
/// \param e Receives the compound literal, or NULL if nothing is left of it; not written otherwise.
/// \return whether the operand is still to come; false also after an error of the parse in the type
///   name.
static COMPILER_NEVER_INLINE bool parseCastPrefix(Parser *p, Expr **e) {
  UndeclaredMark open = Sema_openUndeclared(p->sema_);
  QualType type;
  SMLoc loc;
  bool compound;
  TagUse used = {NULL, NULL};
  TypeNameResult result = parseParenTypeName(p, &type, &loc, &compound, &used);
  if (p->cutOff_)
    return false;
  if (compound) {
    Expr *literal = Parser_parseCompoundLiteral(p, type, loc);
    *e = Parser_parsePostfixOperators(p, literal, open);
    return false;
  }
  if (result == TYPE_NAME_MALFORMED)
    return false;
  PendingPrefix *pp = pushPrefix(p, PREFIX_CAST, loc);
  pp->type = type;
  pp->typeResult = result;
  pp->used = used;
  pp->open = Sema_openUndeclared(p->sema_);
  return true;
}

/// Leave the operand of `sizeof` or `_Alignof`, an expression, and make the operator.
///
/// \param p The parser.
/// \param spelling The keyword as written.
/// \param loc The keyword.
/// \param operand The operand, or NULL if nothing is left of it.
/// \param around The context around it.
/// \param mark What Sema_markAgain() gave before it.
/// \return the expression, or NULL if nothing is left of it.
static Expr *finishTraitExpr(
    Parser *p,
    Keyword spelling,
    SMLoc loc,
    Expr *operand,
    EvalContext around,
    size_t mark) {
  Sema_leaveContext(p->sema_, around);
  // Nothing is given of one that may have a constant size for Clang.
  bool runs = spelling == KW_sizeof && operand && QualType_isVariableArray(operand->type) &&
      !QualType_isSizeNotComputed(operand->type);
  Expr *e = Sema_actOnTraitExpr(p->sema_, spelling, loc, operand);
  Sema_finishOperand(p->sema_, mark, runs ? OPERAND_RUN : OPERAND_RUN_NONE);
  return e;
}

/// Parse the operand of `sizeof` or `_Alignof` that starts with a parenthesized type name, and its
/// postfix operators, the current token being its `(`: the type, or a compound literal, an
/// expression that is not evaluated.
///
/// \param p The parser.
/// \param spelling The keyword as written.
/// \param loc The keyword.
/// \return the expression, or NULL if nothing is left of it.
static COMPILER_NEVER_INLINE Expr *parseTraitOfTypeName(Parser *p, Keyword spelling, SMLoc loc) {
  UndeclaredMark open = Sema_openUndeclared(p->sema_);
  QualType type;
  SMLoc openLoc;
  bool compound;
  size_t mark = Sema_markAgain(p->sema_);
  EvalContext around = Sema_enterContext(p->sema_, EVAL_PLACE_OPERAND);
  TypeNameResult result = parseParenTypeName(p, &type, &openLoc, &compound, NULL);
  if (compound && !p->cutOff_) {
    Expr *operand = Parser_parseCompoundLiteral(p, type, openLoc);
    if (operand)
      operand = Parser_parsePostfixOperators(p, operand, open);
    return finishTraitExpr(p, spelling, loc, operand, around, mark);
  }
  Sema_leaveContext(p->sema_, around);
  Expr *e = NULL;
  if (result == TYPE_NAME_VALID && !p->cutOff_)
    e = Sema_actOnTraitType(p->sema_, spelling, loc, type, p->prevEnd_);
  bool runs = e && spelling == KW_sizeof && QualType_isVariablyModified(type) &&
      !QualType_areBoundsNotComputed(type);
  Sema_finishOperand(p->sema_, mark, runs ? OPERAND_RUN : OPERAND_RUN_AROUND);
  if (p->cutOff_)
    return NULL;
  return parseSuffixAfterTrait(p, e, open);
}

/// \param spelling The keyword of `sizeof` or `_Alignof` as written.
/// \return its name in Clang's message about a type name without parentheses: `sizeof`,
///   `_Alignof`, or `__alignof` for both GNU spellings.
static const char *traitKeywordName(Keyword spelling) {
  return spelling == KW_sizeof ? "sizeof" : spelling == KW__Alignof ? "_Alignof" : "__alignof";
}

/// Parse a type name without its parentheses after `sizeof` or `_Alignof`: Clang's error, after
/// which there is no expression.
///
/// \param p The parser.
/// \param spelling The keyword as written.
/// \param kwEnd The end of the keyword.
static COMPILER_NEVER_INLINE void parseBareTypeName(Parser *p, Keyword spelling, SMLoc kwEnd) {
  QualType t;
  Parser_parseTypeName(p, &t);
  SourceMgr_reportError(
      p->sm_,
      kwEnd,
      "expected parentheses around type name in %s expression",
      traitKeywordName(spelling));
}

/// Parse `sizeof` or `_Alignof`, the current token being the keyword: with the parenthesized type
/// name after it; or put it on the stack.
///
/// \param p The parser.
/// \param e Receives the expression, or NULL if nothing is left of it; not written if the operand
///   is still to come.
/// \return whether the operand is still to come.
static bool parseTraitPrefix(Parser *p, Expr **e) {
  Keyword spelling = Parser_tok(p)->u.ident->keyword;
  SMRange range = Parser_consume(p);
  if (Parser_kind(p) == TOK_LPAREN && Parser_isTypeNameStart(p, Parser_peekNext(p))) {
    *e = parseTraitOfTypeName(p, spelling, range.start);
    return false;
  }
  if (Parser_isTypeNameStart(p, Parser_tok(p))) {
    parseBareTypeName(p, spelling, range.end);
    *e = NULL;
    return false;
  }
  // The operand is not evaluated.
  PendingPrefix *pp = pushPrefix(p, PREFIX_TRAIT, range.start);
  pp->spelling = spelling;
  pp->open = Sema_openUndeclared(p->sema_);
  pp->mark = Sema_markAgain(p->sema_);
  pp->around = Sema_enterContext(p->sema_, EVAL_PLACE_OPERAND);
  return true;
}

/// Parse the operand of `sizeof` or `_Alignof` in parentheses, an expression, and its postfix
/// operators, the current token being its `(`.
///
/// \param p The parser.
/// \return the expression, or NULL if nothing is left of it.
static COMPILER_NEVER_INLINE Expr *parseTraitParenOperand(Parser *p) {
  UndeclaredMark open = Sema_openUndeclared(p->sema_);
  Expr *e = Parser_parseParenExpression(p);
  // Clang leaves the postfix operators after the parentheses if nothing is left of them.
  return e ? Parser_parsePostfixOperators(p, e, open) : NULL;
}

/// Apply prefix operators and casts to their operand, from the innermost out, and take them off the
/// stack.
///
/// \param p The parser.
/// \param base The size of the stack below them, in bytes.
/// \param e The operand, or NULL if nothing is left of it.
/// \return the expression, or NULL if nothing is left of it.
static COMPILER_NEVER_INLINE Expr *applyPrefixes(Parser *p, size_t base, Expr *e) {
  GrowableBuffer *stack = &p->prefixes_;
  for (; stack->used > base; stack->used -= sizeof(PendingPrefix)) {
    const PendingPrefix *pp = ParserStack_top(stack, sizeof(PendingPrefix));
    switch (pp->kind) {
    case PREFIX_UNARY: {
      // Clang tells `*` it is the operand of `&` when no parentheses separate them.
      bool addressOf = stack->used > base + sizeof(PendingPrefix) && pp[-1].kind == PREFIX_UNARY &&
          pp[-1].op == EXPR_OP_ADDR;
      e = Sema_actOnUnary(p->sema_, pp->op, pp->loc, e, addressOf);
      break;
    }
    case PREFIX_CAST:
      // As in Clang, which makes the type of a cast now: also with an undeclared identifier in the
      // operand, but not where nothing is left of that for another reason.
      if (pp->used.decl && e)
        Sema_checkAvailability(p->sema_, pp->used.decl, pp->used.loc);
      e = Sema_closeUndeclared(p->sema_, pp->open, e);
      if (pp->typeResult == TYPE_NAME_VALID)
        e = Sema_actOnCast(p->sema_, pp->loc, pp->type, e);
      else
        e = NULL;
      break;
    case PREFIX_TRAIT:
      e = finishTraitExpr(p, pp->spelling, pp->loc, e, pp->around, pp->mark);
      Sema_forgetCorrected(p->sema_, pp->open, Sema_openUndeclared(p->sema_));
      break;
    case PREFIX_EXTENSION:
      e = Sema_actOnUnary(p->sema_, EXPR_OP_EXTENSION, pp->loc, e, false);
      SourceMgr_popExtensionsSilenced(p->sm_);
      break;
    case PREFIX_UNSUPPORTED:
      // Nothing is said about what depends on its value or its type.
      if (e)
        e = Sema_recoveryExpr(p->sema_, (SMRange){pp->loc, e->range.end}, pp->loc, &e, 1);
      break;
    }
  }
  return e;
}

/// Report that no expression starts at the current token. After `++` or `--` Clang reports it at
/// the operator, the first of several in a row, and puts it back: what then skips the rest begins
/// with it.
///
/// \param p The parser.
/// \param base The size of the stack of prefixes below those in front of the token, in bytes.
static COMPILER_NEVER_INLINE void reportNoOperand(Parser *p, size_t base) {
  GrowableBuffer *stack = &p->prefixes_;
  const PendingPrefix *first = NULL;
  while (stack->used > base) {
    const PendingPrefix *pp = ParserStack_top(stack, sizeof(PendingPrefix));
    if (pp->kind != PREFIX_UNARY || (pp->op != EXPR_OP_PRE_INC && pp->op != EXPR_OP_PRE_DEC))
      break;
    first = pp;
    stack->used -= sizeof(PendingPrefix);
  }
  if (first) {
    Parser_putBack(p, first->op == EXPR_OP_PRE_INC ? TOK_PLUSPLUS : TOK_MINUSMINUS, first->range);
  }
  Parser_errorExpected(p, "expression");
}

/// Parse an operand that starts with a `(`, the current token, and no type name after it.
///
/// \param p The parser.
/// \param base The size of the stack of prefixes below those in front of the operand, in bytes.
/// \return the expression, or NULL if nothing is left of it.
static Expr *parseParenOperand(Parser *p, size_t base) {
  if (p->prefixes_.used > base) {
    const PendingPrefix *before = ParserStack_top(&p->prefixes_, sizeof(PendingPrefix));
    if (before->kind == PREFIX_CAST)
      return Parser_parseCastOperand(p, before->typeResult != TYPE_NAME_INVALID);
    if (before->kind == PREFIX_TRAIT)
      return parseTraitParenOperand(p);
  }
  bool none;
  return Parser_parsePostfixExpression(p, &none);
}

/// Parse a cast-expression (C11 6.5.4) or a unary-expression (6.5.3): the prefix operators and
/// casts in front of the operand are collected on the parser's stack, then applied to it from
/// the innermost out. `sizeof` and `_Alignof` followed by a parenthesized type name are an
/// operand of their own; followed by anything else they take a unary-expression, which is not
/// evaluated. A cast to a type name with an error of the parse is given up there; to one whose type
/// is invalid, once its operand is parsed. GNU's `__real__` and `__imag__` are subc's error
/// `'__real__' is not supported yet`, and with their operand an expression with an error.
///
/// \param p The parser.
/// \return the expression, or NULL if nothing is left of it.
static Expr *parseCastExpression(Parser *p) {
  size_t base = p->prefixes_.used;
  Expr *e = NULL;
  for (;;) {
    const CToken *tok = Parser_tok(p);
    ExprOp op;
    if (unaryOp(tok->kind, &op)) {
      SMRange range = Parser_consume(p);
      PendingPrefix *pp = pushPrefix(p, PREFIX_UNARY, range.start);
      pp->op = op;
      pp->range = range;
      continue;
    }
    if (tok->kind == TOK_LPAREN) {
      if (!Parser_isTypeNameStart(p, Parser_peekNext(p)))
        e = parseParenOperand(p, base);
      else if (parseCastPrefix(p, &e))
        continue;
      break;
    }
    if (tok->kind == CTOK_KEYWORD) {
      Keyword canonical = tok->u.ident->canonical;
      if (canonical == KW___extension__) {
        // The silencing starts before the operand's first token is read, and ends once its
        // operator is applied, as Clang's does.
        SourceMgr_pushExtensionsSilenced(p->sm_);
        SMLoc loc = Parser_consume(p).start;
        pushPrefix(p, PREFIX_EXTENSION, loc);
        continue;
      }
      if (canonical == KW___real__ || canonical == KW___imag__) {
        SourceMgr_reportError(
            p->sm_,
            tok->range.start,
            "'%s' is not supported yet",
            canonical == KW___real__ ? "__real__" : "__imag__");
        pushPrefix(p, PREFIX_UNSUPPORTED, Parser_consume(p).start);
        continue;
      }
      if (canonical == KW_sizeof || canonical == KW__Alignof) {
        if (parseTraitPrefix(p, &e))
          continue;
        break;
      }
    }
    bool none;
    e = Parser_parsePostfixExpression(p, &none);
    if (none)
      reportNoOperand(p, base);
    break;
  }
  return p->prefixes_.used > base ? applyPrefixes(p, base, e) : e;
}

// ---------------------------------------------------------------------------------------------
// Binary and conditional expressions

/// \param p The parser.
/// \return the last pending operator, valid until the stack grows.
static PendingOp *lastOp(Parser *p) {
  return ParserStack_top(&p->operators_, sizeof(PendingOp));
}

/// \param p The parser.
/// \return the last operand, valid until the stack grows.
static PendingOperand *lastOperand(Parser *p) {
  return ParserStack_top(&p->operands_, sizeof(PendingOperand));
}

/// \param p The parser.
/// \return the last operand, taken off the stack.
static Expr *popOperand(Parser *p) {
  Expr *e = lastOperand(p)->expr;
  p->operands_.used -= sizeof(PendingOperand);
  return e;
}

/// Apply the last pending operator, a binary or a conditional one, to its operands.
///
/// \param p The parser.
static COMPILER_NEVER_INLINE void reduce(Parser *p) {
  const PendingOp *op = lastOp(p);
  Expr *rhs = popOperand(p);
  PendingOperand *left = lastOperand(p);
  Expr *lhs = left->expr;
  // As in Clang, where nothing is left of an operand, what waits of the others is reported.
  if (!lhs || !rhs || (op->kind == PENDING_CONDITIONAL && !op->middle))
    Sema_reportWaitingTypos(p->sema_, left->open);
  // The result takes the place of the left operand.
  switch (op->kind) {
  case PENDING_CONDITIONAL:
    left->expr = Sema_actOnConditional(p->sema_, lhs, op->loc, op->middle, op->colonLoc, rhs);
    break;
  case PENDING_GNU_CONDITIONAL:
    left->expr = Sema_actOnGnuConditional(p->sema_, lhs, op->loc, op->colonLoc, rhs);
    break;
  case PENDING_ASSIGN:
    left->expr = Sema_actOnAssign(p->sema_, op->op, op->loc, lhs, rhs);
    break;
  default:
    assert(op->kind == PENDING_BINARY && "a binary operator");
    left->expr = Sema_actOnBinary(
        p->sema_, op->op, op->loc, lhs, rhs, Sema_hasCorrected(p->sema_, left->open));
    break;
  }
  p->operators_.used -= sizeof(PendingOp);
}

/// Parse an operand and put it on the stack.
///
/// \param p The parser.
/// \return it, valid until the stack grows.
static PendingOperand *parseOperand(Parser *p) {
  PendingOperand *operand = ParserStack_add(&p->operands_, sizeof(PendingOperand));
  operand->expr = NULL;
  operand->open = Sema_openUndeclared(p->sema_);
  Expr *e = parseCastExpression(p);
  operand = lastOperand(p);
  operand->expr = e;
  return operand;
}

/// Parse the operand after the last pending operator. As in Clang, if nothing is left of it, what
/// waits of the operand before it is reported at once; but the second operand of a `?` is an
/// expression of its own.
///
/// \param p The parser.
static void parseNextOperand(Parser *p) {
  const PendingOperand *operand = parseOperand(p);
  if (!operand->expr) {
    bool alone = lastOp(p)->kind == PENDING_QUESTION;
    Sema_reportWaitingTypos(p->sema_, alone ? operand->open : operand[-1].open);
  }
}

/// Put an operator on the stack.
///
/// \param p The parser.
/// \param kind What it is.
/// \param op PendingOp::op.
/// \param prec Its precedence.
/// \param loc PendingOp::loc.
/// \return it, valid until the stack grows.
static PendingOp *pushOperator(Parser *p, PendingOpKind kind, ExprOp op, int prec, SMLoc loc) {
  PendingOp *pending = ParserStack_add(&p->operators_, sizeof(PendingOp));
  *pending = (PendingOp){.kind = kind, .op = op, .prec = prec, .loc = loc};
  return pending;
}

/// Apply the operators after the innermost pending `?`: its second operand has ended.
///
/// \param p The parser.
/// \return the `?`, valid until the stack grows.
static PendingOp *endMiddle(Parser *p) {
  while (lastOp(p)->kind != PENDING_QUESTION)
    reduce(p);
  return lastOp(p);
}

/// Make the innermost pending `?` a conditional operator waiting for its third operand.
///
/// \param p The parser.
/// \param colonLoc Where its `:` is.
static void closeQuestion(Parser *p, SMLoc colonLoc) {
  PendingOp *q = endMiddle(p);
  q->kind = PENDING_CONDITIONAL;
  q->colonLoc = colonLoc;
  q->middle = popOperand(p);
  if (!q->middle)
    Sema_reportWaitingTypos(p->sema_, lastOperand(p)->open);
}

/// Report that the second operand of the innermost pending `?` ends without its `:`, and go on as
/// if it were there.
///
/// \param p The parser.
static COMPILER_NEVER_INLINE void closeQuestionWithoutColon(Parser *p) {
  const PendingOp *question = endMiddle(p);
  SMLoc loc = Parser_tokLoc(p);
  Parser_errorExpected(p, "':'");
  SourceMgr_reportNote(p->sm_, question->loc, "to match this '?'");
  closeQuestion(p, loc);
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
  const size_t opBase = p->operators_.used;
  size_t questions = 0;
  // Outside the second operands of its own conditional operators.
  bool colonTaken = p->colonTaken_;
  parseOperand(p);
  for (;; parseNextOperand(p)) {
    int kind = Parser_kind(p);
    ExprOp op = EXPR_OP_ASSIGN;
    if (assignmentOperator(kind, &op) && (questions || minPrec <= PREC_ASSIGNMENT)) {
      // Its left operand is what has higher precedence; an assignment before it waits for its
      // right operand, which this one is part of.
      while (p->operators_.used > opBase && lastOp(p)->kind != PENDING_QUESTION &&
             lastOp(p)->prec > PREC_ASSIGNMENT)
        reduce(p);
      SMLoc loc = Parser_consume(p).start;
      pushOperator(p, PENDING_ASSIGN, op, PREC_ASSIGNMENT, loc);
      continue;
    }
    if (questions && kind == TOK_COLON) {
      closeQuestion(p, Parser_consume(p).start);
      Parser_setColonTaken(p, --questions || colonTaken);
      continue;
    }
    op = EXPR_OP_COMMA;
    int prec = binaryPrec(kind, &op);
    bool taken = prec != PREC_NONE && prec >= (questions ? PREC_COMMA : minPrec);
    if (taken && prec == PREC_COMMA) {
      taken = !cannotStartOperand(p, Parser_peekNext(p));
      if (!taken)
        Parser_useTypeName(p, Parser_peekNext(p));
    }
    if (!taken) {
      if (!questions)
        break;
      closeQuestionWithoutColon(p);
      Parser_setColonTaken(p, --questions || colonTaken);
      continue;
    }
    if (kind != TOK_QUESTION) {
      // The binary operators are left-associative.
      while (p->operators_.used > opBase && lastOp(p)->kind != PENDING_QUESTION &&
             lastOp(p)->prec >= prec)
        reduce(p);
      SMLoc loc = Parser_consume(p).start;
      pushOperator(p, PENDING_BINARY, op, prec, loc);
      continue;
    }
    // The condition is everything of higher precedence before the `?`.
    while (p->operators_.used > opBase && lastOp(p)->kind == PENDING_BINARY &&
           lastOp(p)->prec > PREC_CONDITIONAL)
      reduce(p);
    if (Parser_peekNext(p)->kind == TOK_COLON) {
      // GNU `a ?: b`: the condition is the second operand too.
      SMLoc loc = Parser_consume(p).start;
      SMLoc colonLoc = Parser_consume(p).start;
      pushOperator(p, PENDING_GNU_CONDITIONAL, op, prec, loc)->colonLoc = colonLoc;
      continue;
    }
    ++questions;
    Parser_setColonTaken(p, true);
    SMLoc loc = Parser_consume(p).start;
    pushOperator(p, PENDING_QUESTION, op, prec, loc);
  }
  while (p->operators_.used > opBase)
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

Expr *Parser_parseOpenConstant(Parser *p) {
  // It does not run, whatever it is in.
  EvalContext around = Sema_enterContext(p->sema_, EVAL_PLACE_CONSTANT);
  Expr *e = parseBinary(p, PREC_CONDITIONAL);
  Sema_leaveContext(p->sema_, around);
  return e;
}

Expr *Parser_parseConstantExpression(Parser *p) {
  UndeclaredMark open = Sema_openUndeclared(p->sema_);
  return Sema_closeUndeclared(p->sema_, open, Parser_parseOpenConstant(p));
}
