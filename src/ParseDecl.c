/// \file ParseDecl.c
/// The parser of the parts of declarations (C11 6.7): declaration specifiers, declarators,
/// parameter lists and type names, with Clang 18's decisions between a typedef name and a
/// declarator name. External declarations are in ParseExternal.c.

#include "ParserInternal.h"

#include "SemaAttr.h"

#include <assert.h>
#include <string.h>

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

/// \param p The parser.
/// \param tok A token.
/// \return whether \p tok is an identifier that names a type here: a typedef name.
static bool isTypeIdentifier(Parser *p, const CToken *tok) {
  return tok->kind == TOK_IDENT && Sema_lookupTypedef(p->sema_, tok->u.ident);
}

bool Parser_isTypeNameStart(Parser *p, const CToken *tok) {
  if (tok->kind == CTOK_KEYWORD)
    return isTypeKeyword(tok->u.ident->canonical);
  return isTypeIdentifier(p, tok);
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
  case KW_inline:
  case KW__Noreturn:
  case KW__Alignas:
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

static TypeNameResult parseTypeName(Parser *p, QualType *type, bool operand);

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
  if (isType) {
    QualType t;
    bool valid = parseTypeName(p, &t, true) == TYPE_NAME_VALID;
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
    if (!Parser_skipUntil(p, TOK_RPAREN, 0, PARSER_SKIP_STOP_AT_SEMI))
      Parser_abandonBracket(p, &br);
    return;
  }
  if (Parser_endBracket(p, &br) == BRACKET_LEFT_OPEN)
    return;
  range.end = p->prevEnd_;
  Sema_declSpecType(p->sema_, ds, TST_ATOMIC, t, range);
  // Used only if `_Atomic( )` is the type specifier.
  ds->valueLoc = valueLoc;
}

/// Record the type specifier `__typeof__ ( expression )`.
///
/// \param p The parser.
/// \param ds The specifiers.
/// \param e The expression, or NULL if nothing is left of it.
/// \param type Its type, or a NULL type.
/// \param range The specifier.
static void declSpecTypeof(Parser *p, DeclSpec *ds, const Expr *e, QualType type, SMRange range) {
  if (e && Expr_hasFlag(e, EXPR_FLAG_HAS_ERROR))
    declSpecTypeWithError(p, ds, type, Expr_hasFlag(e, EXPR_FLAG_VALUE_UNKNOWN), range);
  else
    Sema_declSpecType(p->sema_, ds, type.type ? TST_TYPEOF : TST_ERROR, type, range);
}

/// Parse `__typeof__ ( type-name )` or `__typeof__ ( expression )`, the current token being
/// `__typeof__`, as Clang's ParseTypeofSpecifier() does: of a type name, the typeof sugar of the
/// type name (see TypeTable_typeof()); a type name followed by `{` starts a compound literal, the
/// expression whose type it is. Of an
/// expression, an unevaluated operand: the parenthesized expression alone (a postfix operator
/// after it belongs to the declarator, as in Clang), whose type is that of
/// Sema_actOnTypeofExpr(). Without its `(`, Clang's `expected
/// '(' after '__typeof__'` (the keyword as written), and the type specifier is an error.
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
    unsigned depth = Sema_setUnevaluated(p->sema_, p->sema_->unevaluated + 1);
    Expr *e = Parser_parseParenExpression(p);
    Sema_setUnevaluated(p->sema_, depth);
    t = Sema_actOnTypeofExpr(p->sema_, e, lparenLoc);
    range.end = p->prevEnd_;
    declSpecTypeof(p, ds, e, t, range);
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
    unsigned depth = Sema_setUnevaluated(p->sema_, p->sema_->unevaluated + 1);
    Expr *e = Parser_parseCompoundLiteral(p, ok ? t : (QualType){NULL, 0}, br.openLoc);
    Sema_setUnevaluated(p->sema_, depth);
    t = Sema_actOnTypeofExpr(p->sema_, e, br.openLoc);
    range.end = p->prevEnd_;
    declSpecTypeof(p, ds, e, t, range);
    return;
  }
  range.end = p->prevEnd_;
  if (ok)
    t = TypeTable_typeof(p->sema_->types, t);
  Sema_declSpecType(p->sema_, ds, ok ? TST_TYPEOF : TST_ERROR, t, range);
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
        if (!Parser_isDeclarationSpecifier(p, tok))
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
      Parser_consume(p);
      Sema_declSpecType(p->sema_, ds, TST_TYPENAME, td->type, range);
      continue;
    }
    if (context != DECLARATOR_TYPE_NAME && isValidAfterIdentifierInDeclarator(Parser_peekNext(p)))
      return;
    Parser_consume(p);
    SourceMgr_reportError(p->sm_, range.start, "unknown type name '%s'", id->name->str.data);
    Sema_declSpecType(p->sema_, ds, TST_ERROR, (QualType){NULL, 0}, range);
  }
}

/// Parse the type qualifiers after a `*` or `^` or in the brackets of an array derivation,
/// reporting a qualifier written twice as Clang does. `_Atomic` is a qualifier there even before a
/// `(` (`int *_Atomic (p);`), as in both compilers. After a `*` or `^`, GNU attributes among them
/// are the declarator's (Declarator::chunkAttrs).
///
/// \param p The parser.
/// \param d The declarator.
/// \param staticLoc Whether `static` may be among them (in brackets), and receives where it is
///   (NULL if it is not there); NULL after a `*` or `^`.
/// \param atomic Receives whether `_Atomic` is among them.
/// \return the other qualifiers (QUAL_*).
static COMPILER_NEVER_INLINE unsigned
parseTypeQualifiers(Parser *p, Declarator *d, SMLoc *staticLoc, bool *atomic) {
  DeclSpec qs;
  DeclSpec_init(&qs, Parser_tokLoc(p));
  for (;;) {
    Keyword kw = Parser_keyword(p);
    if (kw == KW_const || kw == KW_volatile || kw == KW_restrict || kw == KW__Atomic) {
      SMRange range = Parser_consume(p);
      Sema_declSpecKeyword(p->sema_, &qs, kw, range);
    } else if (kw == KW_static && staticLoc) {
      *staticLoc = Parser_consume(p).start;
    } else if (kw == KW___attribute__ && !staticLoc) {
      Parser_parseAttributes(p, &d->chunkAttrs, 0);
    } else {
      *atomic = qs.isAtomic;
      return qs.quals;
    }
  }
}

// ---------------------------------------------------------------------------------------------
// Declarators

static void parseDeclaratorLevel(Parser *p, Declarator *d);

/// \param p The parser.
/// \return the derivations of the declarators being parsed.
static DeclChunk *chunkAt(Parser *p, size_t i) {
  return &((DeclChunk *)p->chunks_.data)[i];
}

size_t Parser_parseDeclarator(Parser *p, Declarator *d, DeclaratorContext context) {
  memset(d, 0, sizeof(*d));
  d->context = context;
  d->range.start = Parser_tokLoc(p);
  d->nameRange.start = d->nameRange.end = d->range.start;
  size_t base = ParserStack_count(&p->chunks_, sizeof(DeclChunk));
  SMLoc before = p->prevEnd_;
  parseDeclaratorLevel(p, d);
  d->range.end = p->prevEnd_ != before ? p->prevEnd_ : d->range.start;
  return base;
}

void Parser_finishDeclarator(Parser *p, Declarator *d, size_t base) {
  d->chunkCount = ParserStack_count(&p->chunks_, sizeof(DeclChunk)) - base;
  d->chunks = d->chunkCount ? chunkAt(p, base) : NULL;
}

void Parser_popChunks(Parser *p, size_t base) {
  ParserStack_truncate(&p->chunks_, base, sizeof(DeclChunk));
}

/// Parse the bracket of an array derivation (C11 6.7.6.2), the current token being its `[`.
/// If nothing is left of the bound, the declarator is invalid, the derivation is dropped, and what
/// follows is skipped to the `]`; but a malformed constant alone is as no bound, as in Clang.
/// `static` without a bound, or with `*`, is Clang's error at it, and dropped.
///
/// \param p The parser.
/// \param d The declarator.
COMPILER_ALWAYS_INLINE void parseArraySuffix(Parser *p, Declarator *d) {
  ParserBracket br;
  if (!Parser_openBracket(p, &br))
    return;
  // The derivation is made after the bound, whose parse may recurse, to keep it off the stack.
  SMLoc staticLoc = NULL;
  bool atomic = false;
  unsigned quals = parseTypeQualifiers(p, d, &staticLoc, &atomic);
  bool isStatic = staticLoc != NULL;
  bool isStar = false;
  Expr *size = NULL;
  if (Parser_kind(p) == TOK_STAR && Parser_peekNext(p)->kind == TOK_RBRACKET) {
    Parser_consume(p);
    isStar = true;
    if (staticLoc) {
      SourceMgr_reportError(
          p->sm_,
          staticLoc,
          "'static' may not be used with an unspecified variable length array size");
      isStatic = false;
    }
  } else if (Parser_kind(p) == TOK_RBRACKET) {
    if (staticLoc) {
      SourceMgr_reportError(p->sm_, staticLoc, "'static' may not be used without an array size");
      isStatic = false;
    }
  } else {
    bool numberAlone = (Parser_kind(p) == CTOK_INT_CONST || Parser_kind(p) == CTOK_FLOAT_CONST) &&
        Parser_peekNext(p)->kind == TOK_RBRACKET;
    // The bound is evaluated, also in the type name of `sizeof`.
    unsigned unevaluated = Sema_setUnevaluated(p->sema_, 0);
    UndeclaredMark open = Sema_openUndeclared(p->sema_);
    size = Sema_closeUndeclared(p->sema_, open, Parser_parseAssignmentExpression(p));
    Sema_setUnevaluated(p->sema_, unevaluated);
    if (!size && !numberAlone) {
      d->invalid = true;
      Parser_skipUntil(p, TOK_RBRACKET, 0, PARSER_SKIP_STOP_AT_SEMI);
      Parser_abandonBracket(p, &br);
      return;
    }
  }
  Parser_closeBracket(p, &br);
  DeclChunk *c = ParserStack_add(&p->chunks_, sizeof(DeclChunk));
  memset(c, 0, sizeof(*c));
  c->kind = CHUNK_ARRAY;
  c->loc = br.openLoc;
  c->end = p->prevEnd_;
  c->u.array.quals = quals;
  c->u.array.atomic = atomic;
  c->u.array.isStatic = isStatic;
  c->u.array.isStar = isStar;
  c->u.array.size = size;
}

/// \param p The parser.
/// \return whether the parameters of the function declarator whose `(` was just consumed are an
///   identifier list (Clang's isFunctionDeclaratorIdentifierList()): an identifier that is not
///   a type name followed by `,` or `)`.
static bool isIdentifierList(Parser *p) {
  const CToken *tok = Parser_tok(p);
  if (tok->kind != TOK_IDENT || isTypeIdentifier(p, tok))
    return false;
  int next = Parser_peekNext(p)->kind;
  return next == TOK_COMMA || next == TOK_RPAREN;
}

/// Parse an identifier list (C11 6.7.6), the current token being its first identifier, as
/// Clang's ParseFunctionDeclaratorIdentifierList(): a typedef name in it is `unexpected type name
/// 'T': expected identifier` and a repeated identifier `redefinition of parameter 'a'` (the
/// parse goes on); anything else where an identifier should be is `expected identifier`, after
/// which the rest of the parentheses is skipped and the list forgotten (the derivation is `()`).
///
/// \param p The parser.
/// \param c The function derivation.
static void parseIdentifierList(Parser *p, DeclChunk *c) {
  c->u.function.identList = true;
  c->u.function.identLoc = Parser_tokLoc(p);
  // The identifiers so far, on the stack of the parameters.
  size_t base = ParserStack_count(&p->params_, sizeof(Ident *));
  do {
    const CToken *tok = Parser_tok(p);
    if (tok->kind != TOK_IDENT) {
      Parser_errorExpected(p, "identifier");
      Parser_skipUntil(p, TOK_RPAREN, 0, PARSER_SKIP_STOP_AT_SEMI | PARSER_SKIP_STOP_BEFORE_MATCH);
      c->u.function.identList = false;
      break;
    }
    Ident *id = tok->u.ident;
    const char *name = id->name->str.data;
    if (Sema_lookupTypedef(p->sema_, id))
      SourceMgr_reportError(
          p->sm_, tok->range.start, "unexpected type name '%s': expected identifier", name);
    bool seen = false;
    for (size_t i = base; i < ParserStack_count(&p->params_, sizeof(Ident *)) && !seen; ++i)
      seen = ((Ident **)p->params_.data)[i] == id;
    if (seen)
      SourceMgr_reportError(p->sm_, tok->range.start, "redefinition of parameter '%s'", name);
    else
      ParserStack_push(&p->params_, &id, sizeof(id));
    Parser_consume(p);
  } while (Parser_tryConsume(p, TOK_COMMA));
  ParserStack_truncate(&p->params_, base, sizeof(Ident *));
}

/// Parse the default argument of a parameter, which C++ has, the current token being its `=`, as
/// Clang does: the expression, and if anything is left of it, `C does not support default
/// arguments`. The parameter is invalid from there on, and with it the function. In the declarator
/// of a member Clang keeps the tokens for later, and never says anything; subc has no such
/// exception.
///
/// \param p The parser.
/// \param param The parameter.
static COMPILER_NEVER_INLINE void parseDefaultArgument(Parser *p, Decl *param) {
  SMLoc equalLoc = Parser_consume(p).start;
  UndeclaredMark open = Sema_openUndeclared(p->sema_);
  if (Sema_closeUndeclared(p->sema_, open, Parser_parseAssignmentExpression(p))) {
    SourceMgr_reportError(p->sm_, equalLoc, "C does not support default arguments");
  } else {
    Parser_skipUntil(
        p, TOK_COMMA, TOK_RPAREN, PARSER_SKIP_STOP_AT_SEMI | PARSER_SKIP_STOP_BEFORE_MATCH);
  }
  param->invalid = true;
}

/// Parse a parameter declaration (C11 6.7.6.3), with GNU attributes after its declarator, and
/// declare it in the prototype scope. Nothing at all where a parameter should be is Clang's
/// `expected parameter declarator`. A default argument is an error (see parseDefaultArgument()).
///
/// \param p The parser.
/// \param firstAttrs Attributes written before it, after the `(` of the parameters (see
///   parseDirectDeclarator()), moved to its specifiers; NULL for none.
/// \return the parameter, or NULL after that error.
static Decl *parseParameter(Parser *p, AttrList *firstAttrs) {
  DeclSpec ds;
  DeclSpec_init(&ds, Parser_tokLoc(p));
  if (firstAttrs)
    AttrList_appendList(&ds.attrs, firstAttrs);
  Parser_parseDeclarationSpecifiers(p, &ds, DECLARATOR_PARAM);
  Sema_finishDeclSpec(p->sema_, &ds);
  Declarator d;
  size_t base = Parser_parseDeclarator(p, &d, DECLARATOR_PARAM);
  Parser_parseDeclaratorAttributes(p, &d);
  Parser_finishDeclarator(p, &d, base);
  Decl *param = NULL;
  if (!ds.any && !d.ident && !d.chunkCount) {
    SourceMgr_reportError(p->sm_, ds.range.start, "expected parameter declarator");
  } else {
    param = Sema_actOnParam(p->sema_, &ds, &d);
    if (Parser_kind(p) == TOK_EQ)
      parseDefaultArgument(p, param);
  }
  Parser_popChunks(p, base);
  return param;
}

/// Parse the parentheses of a function derivation (C11 6.7.6.3), whose `(` is consumed: nothing,
/// an identifier list, or a parameter type list, declared in a prototype scope of their own. The
/// derivation has a prototype when it has a parameter or `...`; `...` right after a parameter
/// is Clang's `C requires a comma prior to the ellipsis in a variadic function type`, the
/// function variadic all the same. A parameter type list nested in
/// more than PARSER_MAX_PROTOTYPE_DEPTH others is Clang's fatal error.
///
/// \param p The parser.
/// \param br The `(`.
/// \param firstAttrs GNU attributes written after the `(`, which belong to the first parameter;
///   NULL for none. With them, `)` right after is Clang's `argument required after attribute`.
static void parseFunctionParams(Parser *p, ParserBracket *br, AttrList *firstAttrs) {
  DeclChunk c;
  memset(&c, 0, sizeof(c));
  c.kind = CHUNK_FUNCTION;
  c.loc = br->openLoc;
  size_t base = ParserStack_count(&p->params_, sizeof(Decl *));
  Sema_pushScope(p->sema_, SCOPE_PROTOTYPE);
  ++p->prototypeDepth_;
  bool inRecord = p->inRecord_;
  p->inRecord_ = false;
  if (Parser_kind(p) == TOK_RPAREN) {
    // `()`: no information about the parameters.
    if (firstAttrs)
      SourceMgr_reportError(p->sm_, Parser_tokLoc(p), "argument required after attribute");
  } else if (isIdentifierList(p)) {
    parseIdentifierList(p, &c);
  } else if (p->prototypeDepth_ > PARSER_MAX_PROTOTYPE_DEPTH + 1) {
    SMLoc loc = Parser_tokLoc(p);
    SourceMgr_reportFatal(
        p->sm_, loc, "function scope depth exceeded maximum of %d", PARSER_MAX_PROTOTYPE_DEPTH);
    Parser_cutOff(p, loc);
  } else {
    do {
      if (Parser_kind(p) == TOK_DOTDOTDOT) {
        c.u.function.ellipsisLoc = Parser_consume(p).start;
        c.u.function.variadic = true;
        break;
      }
      Decl *param = parseParameter(p, firstAttrs);
      firstAttrs = NULL;
      if (param)
        ParserStack_push(&p->params_, &param, sizeof(param));
      // `int ...`: Clang's error, and the function is variadic all the same.
      if (Parser_kind(p) == TOK_DOTDOTDOT) {
        c.u.function.ellipsisLoc = Parser_consume(p).start;
        c.u.function.variadic = true;
        SourceMgr_reportError(
            p->sm_,
            c.u.function.ellipsisLoc,
            "C requires a comma prior to the ellipsis in a variadic function type");
        break;
      }
    } while (Parser_tryConsume(p, TOK_COMMA));
  }
  Parser_closeBracket(p, br);
  p->inRecord_ = inRecord;
  --p->prototypeDepth_;
  Sema_popScope(p->sema_);
  size_t count = ParserStack_count(&p->params_, sizeof(Decl *)) - base;
  if (count) {
    c.u.function.params = BumpAlloc_alloc(p->sema_->alloc, count * sizeof(Decl *));
    memcpy(c.u.function.params, (Decl **)p->params_.data + base, count * sizeof(Decl *));
  }
  c.u.function.paramCount = count;
  c.u.function.prototyped = count != 0 || c.u.function.variadic;
  ParserStack_truncate(&p->params_, base, sizeof(Decl *));
  c.end = p->prevEnd_;
  ParserStack_push(&p->chunks_, &c, sizeof(c));
}

/// Parse the parentheses of a function derivation, the current token being its `(` (see
/// parseFunctionParams()).
///
/// \param p The parser.
static void parseFunctionSuffix(Parser *p) {
  ParserBracket br;
  if (Parser_openBracket(p, &br))
    parseFunctionParams(p, &br, NULL);
}

/// Parse a `(` followed by GNU attributes in a direct declarator, the current token being the
/// `(`, as Clang's ParseParenDeclarator() does: the attributes are parsed first; then the
/// parentheses group a declarator, whose attributes they are (Declarator::chunkAttrs, after
/// those inside), unless the declarator may be abstract and `)` or a declaration specifier
/// follows: they are then the parameters of a function, the attributes the first one's.
///
/// \param p The parser.
/// \param d The declarator.
static void parseParenWithAttributes(Parser *p, Declarator *d) {
  ParserBracket br;
  if (!Parser_openBracket(p, &br))
    return;
  AttrList attrs;
  AttrList_init(&attrs);
  Parser_parseAttributes(p, &attrs, 0);
  const CToken *tok = Parser_tok(p);
  if (d->context == DECLARATOR_FILE || d->context == DECLARATOR_MEMBER ||
      (tok->kind != TOK_RPAREN && !Parser_isDeclarationSpecifier(p, tok))) {
    parseDeclaratorLevel(p, d);
    Parser_closeBracket(p, &br);
    AttrList_appendList(&d->chunkAttrs, &attrs);
    return;
  }
  d->nameRange.start = d->nameRange.end = tok->range.start;
  parseFunctionParams(p, &br, &attrs);
}

/// Parse array brackets written before the name of a declarator that must have one (at file
/// scope, in a member), the current token being the first `[`, as Clang's
/// ParseMisplacedBracketDeclarator() begins: their derivations are pushed, to be moved after the
/// rest of the declarator by finishMisplacedBrackets(). A `;` after them, where the name should
/// be, is the declarator's own error at the first `[` (`expected identifier or '('`, in a member
/// `expected member name or ';' after declaration specifiers`), and the declarator is invalid.
///
/// \param p The parser.
/// \param d The declarator.
/// \return false if the name is missing (reported).
static COMPILER_NEVER_INLINE bool parseMisplacedBrackets(Parser *p, Declarator *d) {
  SMLoc bracketLoc = Parser_tokLoc(p);
  while (Parser_kind(p) == TOK_LBRACKET && !p->cutOff_)
    parseArraySuffix(p, d);
  if (Parser_kind(p) != TOK_SEMI)
    return true;
  SourceMgr_reportError(
      p->sm_,
      bracketLoc,
      d->context == DECLARATOR_FILE ? "expected identifier or '('"
                                    : "expected member name or ';' after declaration specifiers");
  d->invalid = true;
  return false;
}

/// Move the derivations of brackets written before the name, chunks [start, mid), after those of
/// the rest of the declarator, [mid, end), so that they apply first, as if the brackets followed
/// the name; then, if the declarator has a name, Clang's `brackets are not allowed here; to
/// declare an array, place the brackets after the identifier` at its end.
///
/// \param p The parser.
/// \param d The declarator.
/// \param start Where the brackets' derivations start on the stack of derivations.
/// \param mid Where they end.
static COMPILER_NEVER_INLINE void
finishMisplacedBrackets(Parser *p, const Declarator *d, size_t start, size_t mid) {
  size_t end = ParserStack_count(&p->chunks_, sizeof(DeclChunk));
  GrowableBuffer saved;
  GrowableBuffer_init(&saved, (mid - start) * sizeof(DeclChunk));
  GrowableBuffer_append(&saved, chunkAt(p, start), (mid - start) * sizeof(DeclChunk));
  memmove(chunkAt(p, start), chunkAt(p, mid), (end - mid) * sizeof(DeclChunk));
  memcpy(chunkAt(p, start + (end - mid)), saved.data, saved.used);
  GrowableBuffer_done(&saved);
  if (d->ident && mid > start) {
    SourceMgr_reportError(
        p->sm_,
        p->prevEnd_,
        "brackets are not allowed here; to declare an array, place the brackets after the "
        "identifier");
  }
}

/// Parse a direct declarator (C11 6.7.6): the name, or a declarator in parentheses, or nothing
/// for an abstract one; then its array and function derivations. At file scope and in a member
/// a declarator must have a name: anything else is Clang's `expected identifier or '('` (in a
/// member `expected member name or ';' after declaration specifiers`), and the declarator is
/// invalid.
///
/// \param p The parser.
/// \param d The declarator.
static void parseDirectDeclarator(Parser *p, Declarator *d) {
  const CToken *tok = Parser_tok(p);
  if (tok->kind == TOK_IDENT && d->context != DECLARATOR_TYPE_NAME) {
    d->ident = tok->u.ident;
    d->nameRange = Parser_consume(p);
  } else if (
      tok->kind == TOK_LPAREN && Parser_peekNext(p)->kind == CTOK_KEYWORD &&
      Parser_peekNext(p)->u.ident->canonical == KW___attribute__) {
    parseParenWithAttributes(p, d);
  } else if (tok->kind == TOK_LPAREN) {
    // In a declarator that may be abstract, `(` starts the parameters of a function when what
    // follows is `)` or a declaration specifier (C11 6.7.6.3p11); otherwise it groups.
    const CToken *next = Parser_peekNext(p);
    bool grouping = d->context == DECLARATOR_FILE || d->context == DECLARATOR_MEMBER ||
        (next->kind != TOK_RPAREN && !Parser_isDeclarationSpecifier(p, next));
    if (grouping) {
      ParserBracket br;
      if (!Parser_openBracket(p, &br))
        return;
      parseDeclaratorLevel(p, d);
      Parser_closeBracket(p, &br);
    } else {
      d->nameRange.start = d->nameRange.end = tok->range.start;
    }
  } else if (d->context == DECLARATOR_FILE) {
    Parser_errorExpected(p, "identifier or '('");
    d->invalid = true;
    return;
  } else if (d->context == DECLARATOR_MEMBER) {
    SourceMgr_reportError(
        p->sm_, tok->range.start, "expected member name or ';' after declaration specifiers");
    d->invalid = true;
    return;
  } else {
    d->nameRange.start = d->nameRange.end = tok->range.start;
  }
  while (!p->cutOff_) {
    int kind = Parser_kind(p);
    if (kind == TOK_LBRACKET)
      parseArraySuffix(p, d);
    else if (kind == TOK_LPAREN)
      parseFunctionSuffix(p);
    else
      break;
  }
}

/// Push the pointers and block pointers (`^`) at the current token on the stack of pointers.
///
/// \param p The parser.
/// \param d The declarator.
static void parsePointers(Parser *p, Declarator *d) {
  while (Parser_kind(p) == TOK_STAR || Parser_kind(p) == TOK_CARET) {
    DeclChunk c;
    memset(&c, 0, sizeof(c));
    c.kind = CHUNK_POINTER;
    c.u.pointer.block = Parser_kind(p) == TOK_CARET;
    c.loc = Parser_consume(p).start;
    c.u.pointer.quals = parseTypeQualifiers(p, d, NULL, &c.u.pointer.atomic);
    c.end = p->prevEnd_;
    ParserStack_push(&p->pointers_, &c, sizeof(c));
  }
}

/// Move the pointers from \p from on the stack of pointers to the stack of derivations, the
/// last written first.
///
/// \param p The parser.
/// \param from Where they start on the stack of pointers.
static void pushPointers(Parser *p, size_t from) {
  for (size_t i = ParserStack_count(&p->pointers_, sizeof(DeclChunk)); i-- > from;)
    ParserStack_push(&p->chunks_, &((DeclChunk *)p->pointers_.data)[i], sizeof(DeclChunk));
  ParserStack_truncate(&p->pointers_, from, sizeof(DeclChunk));
}

/// Parse one level of a declarator: its pointers and block pointers (`^`, checked by
/// Sema_typeForDeclarator()), then its direct declarator. The pointers of the level apply after
/// the derivations of its direct declarator, the last written first, so they are kept on a stack
/// of their own until the direct declarator is parsed: a run of `*` costs no recursion. Brackets
/// written before the name of a declarator that must have one, after the pointers, are taken as
/// written after the name, as Clang takes them (see parseMisplacedBrackets()); the pointers after
/// them apply before them.
///
/// \param p The parser.
/// \param d The declarator.
static void parseDeclaratorLevel(Parser *p, Declarator *d) {
  size_t base = ParserStack_count(&p->pointers_, sizeof(DeclChunk));
  parsePointers(p, d);
  size_t outer = ParserStack_count(&p->pointers_, sizeof(DeclChunk));
  size_t misplaced = 0, misplacedEnd = 0;
  bool named = true;
  if (Parser_kind(p) == TOK_LBRACKET &&
      (d->context == DECLARATOR_FILE || d->context == DECLARATOR_MEMBER)) {
    misplaced = ParserStack_count(&p->chunks_, sizeof(DeclChunk));
    named = parseMisplacedBrackets(p, d);
    misplacedEnd = ParserStack_count(&p->chunks_, sizeof(DeclChunk));
    if (named)
      parsePointers(p, d);
  }
  if (named)
    parseDirectDeclarator(p, d);
  pushPointers(p, outer);
  if (misplacedEnd > misplaced)
    finishMisplacedBrackets(p, d, misplaced, misplacedEnd);
  pushPointers(p, base);
}

// ---------------------------------------------------------------------------------------------
// Type names

/// Parser_beginTypeName() or Parser_beginOperandTypeName().
///
/// \param p The parser.
/// \param tn Receives the parse.
/// \param operand Whether the type name is an operand of its own.
static void beginTypeName(Parser *p, ParsedTypeName *tn, bool operand) {
  DeclSpec_init(&tn->ds, Parser_tokLoc(p));
  tn->ds.isOperand = operand;
  Parser_parseDeclarationSpecifiers(p, &tn->ds, DECLARATOR_TYPE_NAME);
  // Nothing left of the specifiers (after an anonymous structure that is not a definition).
  if (!operand && !tn->ds.any && !tn->ds.attrs.first) {
    SMLoc loc = Parser_tokLoc(p);
    SourceMgr_reportError(p->sm_, loc, "type name requires a specifier or qualifier");
    Sema_declSpecType(p->sema_, &tn->ds, TST_ERROR, (QualType){NULL, 0}, (SMRange){loc, loc});
  }
  Sema_finishDeclSpec(p->sema_, &tn->ds);
  if (operand && !DeclSpec_hasTypeSpecifier(&tn->ds)) {
    SMLoc loc = Parser_tokLoc(p);
    SourceMgr_reportError(p->sm_, loc, "expected a type");
    Sema_declSpecType(p->sema_, &tn->ds, TST_ERROR, (QualType){NULL, 0}, (SMRange){loc, loc});
  }
  Sema_checkTypeNameSpecifiers(p->sema_, &tn->ds);
  tn->base = Parser_parseDeclarator(p, &tn->d, DECLARATOR_TYPE_NAME);
}

void Parser_beginTypeName(Parser *p, ParsedTypeName *tn) {
  beginTypeName(p, tn, false);
}

void Parser_beginOperandTypeName(Parser *p, ParsedTypeName *tn) {
  beginTypeName(p, tn, true);
}

TypeNameResult Parser_endTypeName(Parser *p, ParsedTypeName *tn, QualType *type) {
  DeclSpec *ds = &tn->ds;
  Declarator *d = &tn->d;
  bool malformed = (ds->invalid && !ds->typeHasError) || d->invalid;
  Parser_finishDeclarator(p, d, tn->base);
  QualType base = Sema_declSpecToType(p->sema_, ds, d->nameRange.start, &d->invalid);
  *type = Sema_typeForDeclarator(p->sema_, base, d);
  Sema_checkTypeNameAttrs(p->sema_, ds, d, *type);
  Parser_popChunks(p, tn->base);
  // A type subc cannot represent (see ATTR_REJECT).
  bool rejected = AttrList_hasRejected(&ds->attrs) || AttrList_hasRejected(&d->chunkAttrs);
  if (malformed)
    return TYPE_NAME_MALFORMED;
  return ds->invalid || d->invalid || rejected ? TYPE_NAME_INVALID : TYPE_NAME_VALID;
}

/// Parse a type name (C11 6.7.7) and give its type at once (see Parser_beginTypeName()).
///
/// \param p The parser.
/// \param type Receives the type.
/// \param operand Whether the type name is an operand of its own (see
///   Parser_beginOperandTypeName()).
/// \return what it gives.
static TypeNameResult parseTypeName(Parser *p, QualType *type, bool operand) {
  ParsedTypeName tn;
  beginTypeName(p, &tn, operand);
  return Parser_endTypeName(p, &tn, type);
}

bool Parser_parseTypeName(Parser *p, QualType *type) {
  return parseTypeName(p, type, false) == TYPE_NAME_VALID;
}
