/// \file ParseDecl.c
/// The parser of declaration specifiers (C11 6.7.1-6.7.5), with Clang 18's decisions between a
/// typedef name and a declarator name. Declarators, parameter lists and type names are in
/// ParseDeclarator.c, declarations in ParseDeclaration.c, external declarations in
/// ParseExternal.c.

#include "ParserInternal.h"

/// \param kw A canonical keyword.
/// \return whether it is a type specifier, a type qualifier or `__attribute__`, which can start
///   a type name.
static bool isTypeKeyword(Keyword kw) {
  switch (kw) {
  case KW_void:
  case KW_char:
  case KW_short:
  case KW_int:
  case KW_long:
  case KW__Float16:
  case KW_float:
  case KW_double:
  case KW_signed:
  case KW_unsigned:
  case KW__Bool:
  case KW__Complex:
  case KW__Imaginary:
  case KW___int128:
  case KW_const:
  case KW_volatile:
  case KW_restrict:
  case KW__Atomic:
  case KW___typeof__:
  case KW___auto_type:
  case KW_struct:
  case KW_union:
  case KW_enum:
  // As in Clang, GNU attributes may start a specifier-qualifier list.
  case KW___attribute__:
    return true;
  default:
    return false;
  }
}

bool Parser_isTypeIdentifier(Parser *p, const CToken *tok) {
  return tok->kind == TOK_IDENT && Sema_lookupTypedef(p->sema_, tok->u.ident);
}

void Parser_useTypeName(Parser *p, const CToken *tok) {
  if (tok->kind != TOK_IDENT || tok->range.start == p->usedTypeName_)
    return;
  const Decl *type = Sema_lookupTypedef(p->sema_, tok->u.ident);
  if (!type)
    return;
  p->usedTypeName_ = tok->range.start;
  Sema_checkAvailability(p->sema_, type, tok->range.start);
}

bool Parser_isTypeNameStart(Parser *p, const CToken *tok) {
  if (tok->kind == CTOK_KEYWORD)
    return isTypeKeyword(tok->u.ident->canonical);
  return Parser_isTypeIdentifier(p, tok);
}

bool Parser_isDeclarationSpecifier(Parser *p, const CToken *tok) {
  if (Parser_isTypeNameStart(p, tok))
    return true;
  if (tok->kind != CTOK_KEYWORD)
    return false;
  switch (tok->u.ident->canonical) {
  case KW_typedef:
  case KW_extern:
  case KW_static:
  case KW_auto:
  case KW_register:
  case KW__Thread_local:
  case KW___thread:
  case KW_inline:
  case KW__Noreturn:
  case KW__Alignas:
  case KW__Static_assert:
  case KW___attribute__:
    return true;
  default:
    return false;
  }
}

/// \param tok A token.
/// \return whether it can follow the name in a declarator (Clang's
///   isValidAfterIdentifierInDeclarator()): an identifier followed by one is taken as the name
///   being declared, with an implicit `int`, rather than as a type name that is not declared.
static bool isValidAfterIdentifierInDeclarator(const CToken *tok) {
  switch (tok->kind) {
  case CTOK_KEYWORD:
    return tok->u.ident->canonical == KW___asm__;
  case TOK_LBRACKET:
  case TOK_LPAREN:
  case TOK_RPAREN:
  case TOK_SEMI:
  case TOK_COMMA:
  case TOK_EQ:
  case TOK_LBRACE:
  case TOK_COLON:
    return true;
  default:
    return false;
  }
}

// ---------------------------------------------------------------------------------------------
// Declaration specifiers

/// Parse `_Alignas ( type-name )` or `_Alignas ( constant-expression )`, the current token
/// being `_Alignas`. The alignment of a type is taken when it is complete; an expression is
/// evaluated for each declaration (see Sema_declSpecAlignAs()). Without its `(`, Clang's
/// `expected '('` at the end of `_Alignas`, and the specifier is dropped, as it is when nothing is
/// left of the expression or the type name; the `)` is wanted all the same.
///
/// \param p The parser.
/// \param ds The specifiers.
static COMPILER_NEVER_INLINE void parseAlignAs(Parser *p, DeclSpec *ds) {
  SMRange range = Parser_consume(p);
  SMLoc typeLoc = Parser_kind(p) == TOK_LPAREN ? Parser_peekNext(p)->range.start : NULL;
  if (!typeLoc) {
    SourceMgr_reportError(p->sm_, range.end, "expected '('");
    return;
  }
  ParserBracket br;
  if (!Parser_openBracket(p, &br))
    return;
  unsigned typeAlign = 0;
  Expr *e = NULL;
  bool isType = Parser_isTypeNameStart(p, Parser_tok(p));
  // The attribute it becomes keeps the expression.
  BumpAlloc *saved = Sema_setArena(p->sema_, p->sema_->alloc);
  if (isType) {
    QualType t;
    bool valid = Parser_parseTypeNameResult(p, &t, true) == TYPE_NAME_VALID;
    if (valid && QualType_kind(t) == TY_FUNCTION) {
      // Clang's alignment of a function type here; that of `_Alignof` is 1.
      typeAlign = 4;
    } else if (valid && (QualType_hasError(t) || !QualType_isComplete(t))) {
      // Checked, or not known, as that of `_Alignof` is.
      e = Sema_actOnTraitType(p->sema_, KW__Alignas, typeLoc, t, p->prevEnd_);
      isType = false;
    } else if (valid) {
      typeAlign = QualType_alignOf(t);
    }
  } else {
    e = Parser_parseConstantExpression(p);
    if (!e)
      Parser_skipUntil(p, TOK_RPAREN, 0, PARSER_SKIP_STOP_AT_SEMI | PARSER_SKIP_STOP_BEFORE_MATCH);
  }
  Sema_setArena(p->sema_, saved);
  Parser_closeBracket(p, &br);
  if (!e && !typeAlign)
    return;
  range.end = p->prevEnd_;
  Sema_declSpecAlignAs(p->sema_, ds, e, isType, typeAlign, range);
}

/// Record a type specifier that depends on an error (see DeclSpec::typeHasError): what it
/// declares is invalid.
///
/// \param p The parser.
/// \param ds The specifiers.
/// \param type The type, or a NULL type if it is not known.
/// \param dependent Whether the type depends on the error (see DeclSpec::typeIsDependent).
/// \param range The specifier.
static void
declSpecTypeWithError(Parser *p, DeclSpec *ds, QualType type, bool dependent, SMRange range) {
  if (!ds->invalid) {
    ds->typeHasError = true;
    ds->typeIsDependent = dependent;
  }
  Sema_declSpecType(p->sema_, ds, type.type ? TST_TYPEOF : TST_ERROR, type, range);
  ds->invalid = true;
}

/// Parse `_Atomic ( type-name )` (C11 6.7.2.4), the current token being the `_Atomic` and the next
/// one the `(`, as Clang's ParseAtomicSpecifier() does. A type name that is invalid, or a `)` that
/// is not found, leaves no type specifier: what a missing one gives follows. The type name is kept
/// off the stack: it may recurse.
///
/// \param p The parser.
/// \param ds The specifiers.
static COMPILER_NEVER_INLINE void parseAtomicSpecifier(Parser *p, DeclSpec *ds) {
  SMRange range = Parser_consume(p);
  ParserBracket br;
  if (!Parser_openBracket(p, &br))
    return;
  QualType t;
  ParsedTypeName *tn = FixedSizePool_alloc(&p->frames_);
  Parser_beginOperandTypeName(p, tn);
  SMLoc valueLoc = DeclSpec_typeLoc(&tn->ds);
  TypeNameResult result = Parser_endTypeName(p, tn, &t);
  FixedSizePool_free(&p->frames_, tn);
  if (result != TYPE_NAME_VALID) {
    Parser_skipUntil(p, TOK_RPAREN, 0, PARSER_SKIP_STOP_AT_SEMI);
    return;
  }
  if (Parser_endBracket(p, &br) == BRACKET_LEFT_OPEN)
    return;
  range.end = p->prevEnd_;
  Sema_declSpecType(p->sema_, ds, TST_ATOMIC, t, range);
  // Used only if `_Atomic( )` is the type specifier.
  ds->valueLoc = valueLoc;
}

/// Make the type of `__typeof__` of an expression, once its context is left.
///
/// \param p The parser.
/// \param e The expression, or NULL if nothing is left of it.
/// \param lparenLoc The `(` before it.
/// \param mark What Sema_markAgain() gave before it.
/// \return the type; a NULL type after an error.
static QualType finishTypeofExpr(Parser *p, Expr *e, SMLoc lparenLoc, size_t mark) {
  QualType t = Sema_actOnTypeofExpr(p->sema_, e, lparenLoc);
  bool runs = t.type && QualType_isVariablyModified(t) && !QualType_areBoundsNotComputed(t);
  Sema_finishOperand(p->sema_, mark, runs ? OPERAND_RUN : OPERAND_RUN_NONE);
  return t;
}

/// Record the type specifier `__typeof__ ( expression )`.
///
/// \param p The parser.
/// \param ds The specifiers.
/// \param e The expression, or NULL if nothing is left of it.
/// \param type Its type, or a NULL type.
/// \param lparenLoc The `(`.
/// \param range The specifier.
static void declSpecTypeof(
    Parser *p,
    DeclSpec *ds,
    const Expr *e,
    QualType type,
    SMLoc lparenLoc,
    SMRange range) {
  if (e && Expr_hasFlag(e, EXPR_FLAG_HAS_ERROR))
    declSpecTypeWithError(p, ds, type, Expr_hasFlag(e, EXPR_FLAG_VALUE_UNKNOWN), range);
  else
    Sema_declSpecType(p->sema_, ds, type.type ? TST_TYPEOF : TST_ERROR, type, range);
  ds->usedLoc = lparenLoc;
  ds->isTypeofExpr = true;
}

/// Parse `__typeof__ ( type-name )` or `__typeof__ ( expression )`, the current token being
/// `__typeof__`, as Clang's ParseTypeofSpecifier() does: of a type name, the typeof sugar of the
/// type name (see TypeTable_typeof()); a type name followed by `{` starts a compound literal, the
/// expression whose type it is. Of an
/// expression, an unevaluated operand: the parenthesized expression alone (a postfix operator
/// after it belongs to the declarator, as in Clang), whose type is that of
/// Sema_actOnTypeofExpr(). The expression goes to the compilation's arena, as a type does. Without
/// its `(`, Clang's `expected '(' after '__typeof__'` (the keyword as written), and the type
/// specifier is an error.
///
/// \param p The parser.
/// \param ds The specifiers.
static COMPILER_NEVER_INLINE void parseTypeof(Parser *p, DeclSpec *ds) {
  const char *spelling = Parser_tok(p)->u.ident->name->str.data;
  SMRange range = Parser_consume(p);
  if (Parser_kind(p) != TOK_LPAREN) {
    SourceMgr_reportError(p->sm_, Parser_tokLoc(p), "expected '(' after '%s'", spelling);
    Sema_declSpecType(p->sema_, ds, TST_ERROR, (QualType){NULL, 0}, range);
    return;
  }
  QualType t = {NULL, 0};
  if (!Parser_isTypeNameStart(p, Parser_peekNext(p))) {
    SMLoc lparenLoc = Parser_tokLoc(p);
    size_t mark = Sema_markAgain(p->sema_);
    EvalContext around = Sema_enterContext(p->sema_, EVAL_PLACE_OPERAND);
    BumpAlloc *saved = Sema_setArena(p->sema_, p->sema_->alloc);
    Expr *e = Parser_parseParenExpression(p);
    Sema_setArena(p->sema_, saved);
    Sema_leaveContext(p->sema_, around);
    t = finishTypeofExpr(p, e, lparenLoc, mark);
    range.end = p->prevEnd_;
    declSpecTypeof(p, ds, e, t, lparenLoc, range);
    return;
  }
  ParserBracket br;
  if (!Parser_openBracket(p, &br))
    return;
  // As in Clang, the type is made once the `)` is matched; the parse is kept off the stack (a
  // type name may recurse).
  ParsedTypeName *tn = FixedSizePool_alloc(&p->frames_);
  bool colonTaken = Parser_setColonTaken(p, false);
  Parser_beginTypeName(p, tn);
  Parser_setColonTaken(p, colonTaken);
  Parser_closeBracket(p, &br);
  bool ok = Parser_endTypeName(p, tn, &t) == TYPE_NAME_VALID;
  FixedSizePool_free(&p->frames_, tn);
  // `(T) {`: Clang takes the operand for a compound literal, an expression not evaluated,
  // without the postfix operators after it.
  if (Parser_kind(p) == TOK_LBRACE) {
    size_t mark = Sema_markAgain(p->sema_);
    EvalContext around = Sema_enterContext(p->sema_, EVAL_PLACE_OPERAND);
    BumpAlloc *saved = Sema_setArena(p->sema_, p->sema_->alloc);
    Expr *e = Parser_parseCompoundLiteral(p, ok ? t : (QualType){NULL, 0}, br.openLoc);
    Sema_setArena(p->sema_, saved);
    Sema_leaveContext(p->sema_, around);
    t = finishTypeofExpr(p, e, br.openLoc, mark);
    range.end = p->prevEnd_;
    declSpecTypeof(p, ds, e, t, br.openLoc, range);
    return;
  }
  range.end = p->prevEnd_;
  if (ok)
    t = TypeTable_typeof(p->sema_->types, t);
  Sema_declSpecType(p->sema_, ds, ok ? TST_TYPEOF : TST_ERROR, t, range);
  ds->usedLoc = range.start;
}

void Parser_parseDeclarationSpecifiers(Parser *p, DeclSpec *ds, DeclaratorContext context) {
  for (;;) {
    const CToken *tok = Parser_tok(p);
    SMRange range = tok->range;
    if (tok->kind == CTOK_PRAGMA_PACK) {
      Parser_applyPragma(p);
      continue;
    }
    if (tok->kind == CTOK_KEYWORD) {
      Keyword kw = tok->u.ident->canonical;
      switch (kw) {
      case KW__Alignas:
        parseAlignAs(p, ds);
        continue;
      case KW__Atomic:
        // Before a `(` it is the specifier (C11 6.7.2.4p4).
        if (Parser_peekNext(p)->kind == TOK_LPAREN) {
          parseAtomicSpecifier(p, ds);
          continue;
        }
        Parser_consume(p);
        Sema_declSpecKeyword(p->sema_, ds, kw, range);
        continue;
      case KW___typeof__:
        parseTypeof(p, ds);
        continue;
      case KW_struct:
      case KW_union:
      case KW_enum:
        Parser_parseTagSpecifier(p, ds, context);
        // The name of a statement without the keyword was used before.
        if (ds->usedLoc && ds->usedLoc == p->usedTypeName_)
          ds->isUsedLater = true;
        continue;
      case KW___attribute__: {
        AttrList attrs;
        AttrList_init(&attrs);
        Parser_parseAttributes(p, &attrs, 0);
        range.end = p->prevEnd_;
        DeclSpec_addAttributes(ds, &attrs, range);
        continue;
      }
      default:
        if (kw == KW__Static_assert || !Parser_isDeclarationSpecifier(p, tok))
          return;
        Parser_consume(p);
        Sema_declSpecKeyword(p->sema_, ds, kw, range);
        continue;
      }
    }
    if (tok->kind != TOK_IDENT || DeclSpec_hasTypeSpecifier(ds))
      return;
    Ident *id = tok->u.ident;
    Decl *td = Sema_lookupTypedef(p->sema_, id);
    if (td) {
      Parser_useTypeName(p, tok);
      Parser_consume(p);
      Sema_declSpecType(p->sema_, ds, TST_TYPENAME, td->type, range);
      continue;
    }
    if (range.start == p->notName_ ||
        (context != DECLARATOR_TYPE_NAME && isValidAfterIdentifierInDeclarator(Parser_peekNext(p))))
      return;
    const char *keyword = Sema_reportMissingTag(p->sema_, id, range.start);
    if (keyword) {
      Parser_synthesizeWord(p, keyword, range);
      continue;
    }
    Parser_consume(p);
    SourceMgr_reportError(p->sm_, range.start, "unknown type name '%s'", id->name->str.data);
    Sema_declSpecType(p->sema_, ds, TST_ERROR, (QualType){NULL, 0}, range);
  }
}
