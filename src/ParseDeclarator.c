/// \file ParseDeclarator.c
/// The parser of declarators (C11 6.7.6) and type names (6.7.7): the derivations of a declarator,
/// kept on the parser's stack, parameter lists, and the abstract declarators of type names. The
/// declaration specifiers are in ParseDecl.c.

#include "ParserInternal.h"

#include "SemaAttr.h"

#include <assert.h>
#include <string.h>

/// Parse the type qualifiers after a `*` or `^` or in the brackets of an array derivation,
/// reporting a qualifier written twice as Clang does. `_Atomic` is a qualifier there even before a
/// `(` (`int *_Atomic (p);`), as in both compilers. After a `*` or `^`, GNU attributes among them
/// are the declarator's (Declarator::chunkAttrs).
///
/// \param p The parser.
/// \param d The declarator.
/// \param staticLoc In brackets, where `static` may be among them once: holds NULL, and receives
///   where it is. NULL after a `*` or `^`.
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
    } else if (kw == KW_static && staticLoc && !*staticLoc) {
      *staticLoc = Parser_consume(p).start;
      // After qualifiers it is the last word.
      if (qs.quals || qs.isAtomic)
        break;
    } else if (kw == KW___attribute__ && !staticLoc) {
      Parser_parseAttributes(p, &d->chunkAttrs, 0);
    } else {
      break;
    }
  }
  *atomic = qs.isAtomic;
  return qs.quals;
}

// ---------------------------------------------------------------------------------------------
// Declarators

static void parseDeclaratorLevel(Parser *p, Declarator *d);

/// \param p The parser.
/// \return the derivations of the declarators being parsed.
static DeclChunk *chunkAt(Parser *p, size_t i) {
  return &((DeclChunk *)p->chunks_.data)[i];
}

size_t
Parser_parseDeclarator(Parser *p, const DeclSpec *ds, Declarator *d, DeclaratorContext context) {
  memset(d, 0, sizeof(*d));
  d->context = context;
  d->mayDeclareFunction = ds->storageClass != SC_TYPEDEF &&
      (context == DECLARATOR_FILE || context == DECLARATOR_BLOCK || context == DECLARATOR_FOR);
  d->range.start = Parser_tokLoc(p);
  d->nameRange.start = d->nameRange.end = d->range.start;
  d->chunkStart = ParserStack_count(&p->chunks_, sizeof(DeclChunk));
  SMLoc before = p->prevEnd_;
  parseDeclaratorLevel(p, d);
  d->range.end = p->prevEnd_ != before ? p->prevEnd_ : d->range.start;
  return d->chunkStart;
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
/// \param isGrouped Whether the bracket follows a declarator in parentheses.
COMPILER_ALWAYS_INLINE void parseArraySuffix(Parser *p, Declarator *d, bool isGrouped) {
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
  size_t bound = 0;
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
    // What the bound refers to is used, also in the type name of `sizeof`.
    EvalContext around = Sema_enterContext(p->sema_, EVAL_PLACE_BOUND);
    bound = Sema_startBound(p->sema_);
    UndeclaredMark open = Sema_openUndeclared(p->sema_);
    // The type keeps it.
    BumpAlloc *saved = Sema_setArena(p->sema_, p->sema_->alloc);
    size = Sema_closeUndeclared(p->sema_, open, Parser_parseAssignmentExpression(p));
    Sema_setArena(p->sema_, saved);
    Sema_finishBound(p->sema_, bound, size);
    Sema_leaveContext(p->sema_, around);
    if (!size && !numberAlone) {
      d->invalid = true;
      Parser_skipUntil(p, TOK_RBRACKET, 0, PARSER_SKIP_STOP_AT_SEMI);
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
  c->u.array.isGrouped = isGrouped;
  c->u.array.size = size;
  c->u.array.bound = bound;
}

/// \param p The parser.
/// \return whether the parameters of the function declarator whose `(` was just consumed are an
///   identifier list (Clang's isFunctionDeclaratorIdentifierList()): an identifier that is not
///   a type name followed by `,` or `)`.
static bool isIdentifierList(Parser *p) {
  const CToken *tok = Parser_tok(p);
  if (tok->kind != TOK_IDENT || Parser_isTypeIdentifier(p, tok))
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
/// \param c The function derivation, which gets the names.
static void parseIdentifierList(Parser *p, DeclChunk *c) {
  assert(!p->identNames_.used && "no identifier list is in another");
  bool ok = true;
  do {
    const CToken *tok = Parser_tok(p);
    if (tok->kind != TOK_IDENT) {
      Parser_errorExpected(p, "identifier");
      Parser_skipUntil(p, TOK_RPAREN, 0, PARSER_SKIP_STOP_AT_SEMI | PARSER_SKIP_STOP_BEFORE_MATCH);
      ok = false;
      break;
    }
    IdentListName item = {tok->u.ident, tok->range};
    Ident *id = item.ident;
    const char *name = id->name->str.data;
    if (Sema_lookupTypedef(p->sema_, id)) {
      Parser_useTypeName(p, tok);
      SourceMgr_reportError(
          p->sm_, tok->range.start, "unexpected type name '%s': expected identifier", name);
    }
    bool seen = false;
    const IdentListName *names = (const IdentListName *)p->identNames_.data;
    for (size_t i = 0; i < ParserStack_count(&p->identNames_, sizeof(item)) && !seen; ++i)
      seen = names[i].ident == id;
    if (seen)
      SourceMgr_reportError(p->sm_, tok->range.start, "redefinition of parameter '%s'", name);
    else
      ParserStack_push(&p->identNames_, &item, sizeof(item));
    Parser_consume(p);
  } while (Parser_tryConsume(p, TOK_COMMA));
  if (ok) {
    IdentListName *names = BumpAlloc_alloc(p->sema_->cur, p->identNames_.used);
    memcpy(names, p->identNames_.data, p->identNames_.used);
    c->u.function.identList = true;
    c->u.function.names = names;
    c->u.function.nameCount = ParserStack_count(&p->identNames_, sizeof(*names));
  }
  ParserStack_truncate(&p->identNames_, 0, sizeof(IdentListName));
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
/// `expected parameter declarator`. A keyword in the place of the name, after a declarator that is
/// valid without one, is `invalid parameter name: 'if' is a keyword`, and is left out. A default
/// argument is an error (see parseDefaultArgument()).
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
  size_t base = Parser_parseDeclarator(p, &ds, &d, DECLARATOR_PARAM);
  Parser_finishDeclarator(p, &d, base);
  Parser_parseDeclaratorAttributes(p, &d, false);
  Decl *param = NULL;
  if (!ds.any && !d.ident && !d.chunkCount) {
    SourceMgr_reportError(p->sm_, ds.range.start, "expected parameter declarator");
  } else {
    if (!d.invalid && !d.ident && Parser_kind(p) == CTOK_KEYWORD) {
      SourceMgr_reportError(
          p->sm_,
          Parser_tokLoc(p),
          "invalid parameter name: '%s' is a keyword",
          Parser_tok(p)->u.ident->name->str.data);
      Parser_consume(p);
    }
    param = Sema_actOnParam(p->sema_, &ds, &d);
    if (Parser_kind(p) == TOK_EQ)
      parseDefaultArgument(p, param);
  }
  Parser_popChunks(p, base);
  return param;
}

COMPILER_NEVER_INLINE void Parser_keepVisible(Parser *p, DeclChunk *c) {
  const Scopes *scopes = &p->sema_->scopes;
  size_t first = Scope_firstVisible(scopes);
  size_t count = Scope_visibleCount(scopes) - first;
  if (!count)
    return;
  c->u.function.visible = BumpAlloc_alloc(p->sema_->cur, count * sizeof(Decl *));
  c->u.function.visibleCount = count;
  for (size_t i = 0; i < count; ++i)
    c->u.function.visible[i] = Scope_visible(scopes, first + i);
}

/// Parse the parentheses of a function derivation (C11 6.7.6.3), whose `(` is consumed: nothing,
/// an identifier list, or a parameter type list, declared in a prototype scope of their own. The
/// derivation has a prototype when it has a parameter or `...`; `...` right after a parameter
/// is Clang's `C requires a comma prior to the ellipsis in a variadic function type`, the
/// function variadic all the same. A parameter type list nested in
/// more than PARSER_MAX_PROTOTYPE_DEPTH others is Clang's fatal error.
///
/// \param p The parser.
/// \param d The declarator.
/// \param br The `(`.
/// \param firstAttrs GNU attributes written after the `(`, which belong to the first parameter;
///   NULL for none. With them, `)` right after is Clang's `argument required after attribute`.
static void parseFunctionParams(Parser *p, Declarator *d, ParserBracket *br, AttrList *firstAttrs) {
  DeclChunk c;
  memset(&c, 0, sizeof(c));
  c.kind = CHUNK_FUNCTION;
  c.loc = br->openLoc;
  size_t base = ParserStack_count(&p->params_, sizeof(Decl *));
  bool isFunction =
      d->mayDeclareFunction && ParserStack_count(&p->chunks_, sizeof(DeclChunk)) == d->chunkStart;
  Sema_pushScope(p->sema_, isFunction ? SCOPE_PROTOTYPE : SCOPE_TYPE_PROTOTYPE);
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
    size_t params = Sema_startBound(p->sema_);
    do {
      if (Parser_kind(p) == TOK_DOTDOTDOT) {
        c.u.function.ellipsisLoc = Parser_consume(p).start;
        c.u.function.variadic = true;
        break;
      }
      size_t mark = Sema_markAgain(p->sema_);
      Decl *param = parseParameter(p, firstAttrs);
      Sema_finishTypeName(p->sema_, mark);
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
    Sema_finishBound(p->sema_, params, NULL);
  }
  Parser_closeBracket(p, br);
  p->inRecord_ = inRecord;
  --p->prototypeDepth_;
  Parser_keepVisible(p, &c);
  Sema_popScope(p->sema_);
  size_t count = ParserStack_count(&p->params_, sizeof(Decl *)) - base;
  if (count) {
    c.u.function.params = BumpAlloc_alloc(p->sema_->alloc, count * sizeof(Decl *));
    memcpy(c.u.function.params, (Decl **)p->params_.data + base, count * sizeof(Decl *));
  }
  c.u.function.paramCount = count;
  c.u.function.prototyped = count != 0 || c.u.function.variadic;
  c.u.function.noReturn = d->noReturn;
  d->noReturn = false;
  ParserStack_truncate(&p->params_, base, sizeof(Decl *));
  c.end = p->prevEnd_;
  ParserStack_push(&p->chunks_, &c, sizeof(c));
}

/// Parse the parentheses of a function derivation, the current token being its `(` (see
/// parseFunctionParams()).
///
/// \param p The parser.
/// \param d The declarator.
static void parseFunctionSuffix(Parser *p, Declarator *d) {
  ParserBracket br;
  if (Parser_openBracket(p, &br))
    parseFunctionParams(p, d, &br, NULL);
}

/// Parse a `(` followed by GNU attributes in a direct declarator, the current token being the
/// `(`, as Clang's ParseParenDeclarator() does: the attributes are parsed first; then the
/// parentheses group a declarator, whose attributes they are (Declarator::chunkAttrs, after
/// those inside), unless the declarator may be abstract and `)` or a declaration specifier
/// follows: they are then the parameters of a function, the attributes the first one's.
///
/// \param p The parser.
/// \param d The declarator.
/// \return whether the parentheses group a declarator.
static bool parseParenWithAttributes(Parser *p, Declarator *d) {
  ParserBracket br;
  if (!Parser_openBracket(p, &br))
    return false;
  AttrList attrs;
  AttrList_init(&attrs);
  Parser_parseAttributes(p, &attrs, 0);
  const CToken *tok = Parser_tok(p);
  if (DeclaratorContext_isDeclaration(d->context) || d->context == DECLARATOR_MEMBER ||
      (tok->kind != TOK_RPAREN && !Parser_isDeclarationSpecifier(p, tok))) {
    d->grouped = true;
    parseDeclaratorLevel(p, d);
    Parser_closeBracket(p, &br);
    d->noReturn = d->noReturn || Attr_hasNoReturn(attrs.first);
    AttrList_appendList(&d->chunkAttrs, &attrs);
    return true;
  }
  d->nameRange.start = d->nameRange.end = tok->range.start;
  parseFunctionParams(p, d, &br, &attrs);
  return false;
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
    parseArraySuffix(p, d, false);
  if (Parser_kind(p) != TOK_SEMI)
    return true;
  SourceMgr_reportError(
      p->sm_,
      bracketLoc,
      DeclaratorContext_isDeclaration(d->context)
          ? "expected identifier or '('"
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
/// invalid. A type name has no name: in parentheses that group, one is Clang's `type-id cannot have
/// a name`, and dropped; elsewhere the declarator ends before it.
///
/// \param p The parser.
/// \param d The declarator.
static void parseDirectDeclarator(Parser *p, Declarator *d) {
  const CToken *tok = Parser_tok(p);
  bool isGrouped = false;
  if (tok->kind == TOK_IDENT && d->context != DECLARATOR_TYPE_NAME &&
      tok->range.start != p->notName_) {
    d->ident = tok->u.ident;
    d->nameRange = Parser_consume(p);
  } else if (tok->kind == TOK_IDENT && d->grouped) {
    SourceMgr_reportError(p->sm_, tok->range.start, "type-id cannot have a name");
    d->nameRange = Parser_consume(p);
  } else if (
      tok->kind == TOK_LPAREN && Parser_peekNext(p)->kind == CTOK_KEYWORD &&
      Parser_peekNext(p)->u.ident->canonical == KW___attribute__) {
    isGrouped = parseParenWithAttributes(p, d);
  } else if (tok->kind == TOK_LPAREN) {
    // In a declarator that may be abstract, `(` starts the parameters of a function when what
    // follows is `)` or a declaration specifier (C11 6.7.6.3p11); otherwise it groups.
    const CToken *next = Parser_peekNext(p);
    bool grouping = DeclaratorContext_isDeclaration(d->context) ||
        d->context == DECLARATOR_MEMBER ||
        (next->kind != TOK_RPAREN && !Parser_isDeclarationSpecifier(p, next));
    if (grouping) {
      ParserBracket br;
      if (!Parser_openBracket(p, &br))
        return;
      d->grouped = true;
      parseDeclaratorLevel(p, d);
      Parser_closeBracket(p, &br);
      isGrouped = true;
    } else {
      // Where Clang has it: after the `(`.
      d->nameRange.start = d->nameRange.end = next->range.start;
    }
  } else if (DeclaratorContext_isDeclaration(d->context)) {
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
      parseArraySuffix(p, d, isGrouped);
    else if (kind == TOK_LPAREN)
      parseFunctionSuffix(p, d);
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
    const Attr *last = d->chunkAttrs.last;
    c.u.pointer.quals = parseTypeQualifiers(p, d, NULL, &c.u.pointer.atomic);
    c.u.pointer.noReturn = Attr_hasNoReturn(last ? last->next : d->chunkAttrs.first);
    c.end = p->prevEnd_;
    ParserStack_push(&p->pointers_, &c, sizeof(c));
  }
}

/// Move the pointers from \p from on the stack of pointers to the stack of derivations, the
/// last written first. An attribute `noreturn` after one of them waits for the function derivation
/// that the pointer is to (see Declarator::noReturn).
///
/// \param p The parser.
/// \param d The declarator.
/// \param from Where they start on the stack of pointers.
static void pushPointers(Parser *p, Declarator *d, size_t from) {
  for (size_t i = ParserStack_count(&p->pointers_, sizeof(DeclChunk)); i-- > from;) {
    DeclChunk *c = &((DeclChunk *)p->pointers_.data)[i];
    bool noReturn = d->noReturn || c->u.pointer.noReturn;
    c->u.pointer.noReturn = noReturn && c->u.pointer.atomic;
    d->noReturn = noReturn && !c->u.pointer.atomic;
    ParserStack_push(&p->chunks_, c, sizeof(DeclChunk));
  }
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
      (DeclaratorContext_isDeclaration(d->context) || d->context == DECLARATOR_MEMBER)) {
    misplaced = ParserStack_count(&p->chunks_, sizeof(DeclChunk));
    named = parseMisplacedBrackets(p, d);
    misplacedEnd = ParserStack_count(&p->chunks_, sizeof(DeclChunk));
    if (named)
      parsePointers(p, d);
  }
  if (named)
    parseDirectDeclarator(p, d);
  pushPointers(p, d, outer);
  if (misplacedEnd > misplaced)
    finishMisplacedBrackets(p, d, misplaced, misplacedEnd);
  pushPointers(p, d, base);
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
  tn->mark = Sema_markAgain(p->sema_);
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
  tn->base = Parser_parseDeclarator(p, &tn->ds, &tn->d, DECLARATOR_TYPE_NAME);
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
  // Clang makes no type then, and so has no use of what the specifiers name.
  if (malformed)
    ds->isUsedLater = true;
  QualType base = Sema_declSpecToType(p->sema_, ds, d->nameRange.start, &d->invalid);
  *type = Sema_typeForDeclarator(p->sema_, ds, base, d);
  Sema_checkTypeNameAttrs(p->sema_, ds, d, *type);
  Parser_popChunks(p, tn->base);
  // A type subc cannot represent (see ATTR_REJECT).
  bool rejected = AttrList_hasRejected(&ds->attrs) || AttrList_hasRejected(&d->chunkAttrs);
  TypeNameResult result = malformed           ? TYPE_NAME_MALFORMED
      : ds->invalid || d->invalid || rejected ? TYPE_NAME_INVALID
                                              : TYPE_NAME_VALID;
  Sema_finishTypeName(p->sema_, tn->mark);
  return result;
}

TypeNameResult Parser_parseTypeNameResult(Parser *p, QualType *type, bool operand) {
  ParsedTypeName tn;
  beginTypeName(p, &tn, operand);
  return Parser_endTypeName(p, &tn, type);
}

bool Parser_parseTypeName(Parser *p, QualType *type) {
  return Parser_parseTypeNameResult(p, type, false) == TYPE_NAME_VALID;
}
