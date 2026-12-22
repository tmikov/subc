/// \file ParseExternal.c
/// The parser of external declarations (C11 6.9): declarations and function definitions at file
/// scope, whose bodies are skipped, initializers (an assignment-expression; a brace-enclosed one
/// is reported as not supported yet and skipped), `_Static_assert`, and Clang 18's recovery after
/// a declarator (its ParseDeclGroup()).

#include "ParserInternal.h"

#include "SemaTag.h"
#include "StringBuffer.h"

#include <string.h>

// ---------------------------------------------------------------------------------------------
// After a declarator

/// \param tok A token.
/// \return whether \p tok after a function declarator makes it a declaration rather than a
///   definition (Clang's isDeclarationAfterDeclarator()): `=`, `,`, `;`, an asm label or GNU
///   attributes.
static bool isDeclarationAfterDeclarator(const CToken *tok) {
  if (tok->kind == CTOK_KEYWORD) {
    Keyword kw = tok->u.ident->canonical;
    return kw == KW___asm__ || kw == KW___attribute__;
  }
  return tok->kind == TOK_EQ || tok->kind == TOK_COMMA || tok->kind == TOK_SEMI;
}

/// \param p The parser.
/// \return whether the current token, after a comma, might start a declarator at file scope
///   (Clang's MightBeDeclarator()): `*`, `(`, `^`, `...`, `__attribute__`, or an identifier
///   followed by a token that can follow the name of a declarator.
static bool mightBeDeclarator(Parser *p) {
  switch (Parser_kind(p)) {
  case TOK_STAR:
  case TOK_LPAREN:
  case TOK_CARET:
  case TOK_DOTDOTDOT:
    return true;
  case CTOK_KEYWORD:
    return Parser_keyword(p) == KW___attribute__;
  case TOK_IDENT: {
    const CToken *next = Parser_peekNext(p);
    switch (next->kind) {
    case TOK_COMMA:
    case TOK_EQ:
    case TOK_EQEQ:
    case TOK_LBRACE:
    case TOK_LPAREN:
    case TOK_LBRACKET:
    case TOK_LT:
    case TOK_RBRACE:
    case TOK_RPAREN:
    case TOK_RBRACKET:
    case TOK_SEMI:
      return true;
    case CTOK_KEYWORD:
      return next->u.ident->canonical == KW___asm__ || next->u.ident->canonical == KW___attribute__;
    default:
      return false;
    }
  }
  default:
    return false;
  }
}

/// Expect the `;` that ends a declaration, as Clang's ExpectAndConsumeSemi() does: a `)` or `]`
/// right before it is `extraneous ')' before ';'` and both are consumed; a `:` or `,` instead of
/// it, a common typo, is \p message at it, and it is consumed as the `;`; anything else is
/// \p message at the end of the previous token, and nothing is consumed.
///
/// \param p The parser.
/// \param message The error, without its location.
/// \return false if the `;` is missing.
static bool expectSemi(Parser *p, const char *message) {
  if (Parser_tryConsume(p, TOK_SEMI))
    return true;
  int kind = Parser_kind(p);
  if ((kind == TOK_RPAREN || kind == TOK_RBRACKET) && Parser_peekNext(p)->kind == TOK_SEMI) {
    SourceMgr_reportError(
        p->sm_, Parser_tokLoc(p), "extraneous '%c' before ';'", kind == TOK_RPAREN ? ')' : ']');
    Parser_consume(p);
    Parser_consume(p);
    return true;
  }
  if (kind == TOK_COLON || kind == TOK_COMMA) {
    SourceMgr_reportError(p->sm_, Parser_tokLoc(p), "%s", message);
    Parser_consume(p);
    return true;
  }
  SourceMgr_reportError(p->sm_, p->prevEnd_, "%s", message);
  return false;
}

/// Skip a brace-enclosed initializer, the current token being its `{`: initializers of this
/// kind are not supported yet, so it is reported once there (see Sema_reportUnsupportedExpr())
/// and skipped: brackets (not past a `;`, subject to the bracket limit) and `? :` as units, to
/// the next `,` or `;` outside them, or to a closer that does not belong to them, where Clang's
/// initializer would end too (`int k = {1} }` is then `expected ';' after top level
/// declarator`).
///
/// \param p The parser.
static void skipInitializer(Parser *p) {
  Sema_reportUnsupportedExpr(p->sema_, Parser_tokLoc(p));
  for (;;) {
    switch (Parser_kind(p)) {
    case TOK_COMMA:
    case TOK_SEMI:
    case TOK_EOF:
    case TOK_RPAREN:
    case TOK_RBRACKET:
    case TOK_RBRACE:
      return;
    case TOK_LPAREN:
    case TOK_LBRACKET:
    case TOK_LBRACE: {
      // Up to its closer, but not past a `;`, where Clang's parse of it would stop too.
      ParserBracket br;
      if (!Parser_openBracket(p, &br))
        return;
      if (!Parser_skipUntil(
              p,
              br.close,
              0,
              PARSER_SKIP_STOP_AT_SEMI | PARSER_SKIP_STOP_BEFORE_MATCH |
                  PARSER_SKIP_CONVERT_NUMBERS) ||
          !Parser_tryConsume(p, br.close))
        Parser_abandonBracket(p, &br);
      continue;
    }
    case TOK_QUESTION:
      Parser_consume(p);
      Parser_skipUntil(p, TOK_COLON, 0, PARSER_SKIP_STOP_AT_SEMI | PARSER_SKIP_CONVERT_NUMBERS);
      continue;
    default:
      Parser_consume(p);
      continue;
    }
  }
}

/// Parse what may follow a declarator that is not a function definition, an asm label then GNU
/// attributes (Clang's ParseAsmAttributesAfterDeclarator()); declare it, and parse its
/// initializer if it has one (Clang's ParseDeclarationAfterDeclaratorAndAttributes()): after an
/// error in it, the tokens up to the next `,` or `;` are skipped. After an error in the asm
/// label, nothing is declared (see Parser_parseAsmLabel()).
///
/// \param p The parser.
/// \param ds The specifiers.
/// \param d The declarator, named.
/// \return false after an error in the asm label.
static bool parseDeclarationAfterDeclarator(Parser *p, const DeclSpec *ds, Declarator *d) {
  if (Parser_keyword(p) == KW___asm__ && !Parser_parseAsmLabel(p, d))
    return false;
  Parser_parseDeclaratorAttributes(p, d);
  Decl *decl = Sema_actOnDeclarator(p->sema_, ds, d, DEF_NONE, NULL);
  if (Parser_tryConsume(p, TOK_EQ)) {
    if (Parser_kind(p) == TOK_LBRACE) {
      skipInitializer(p);
      Sema_actOnInitializer(p->sema_, decl, NULL);
    } else {
      unsigned unsupported = p->unsupported_;
      // An initializer is evaluated, unlike the constant expressions of declarations.
      bool evaluated = Sema_setEvaluated(p->sema_, true);
      Expr *init = Parser_parseAssignmentExpression(p);
      if (init)
        Sema_actOnInitializer(p->sema_, decl, init);
      Sema_setEvaluated(p->sema_, evaluated);
      if (!init && p->unsupported_ != unsupported) {
        // A form not supported yet: the initializer is taken as one whose value is not known.
        Parser_skipUntil(p, TOK_COMMA, 0, PARSER_SKIP_STOP_AT_SEMI | PARSER_SKIP_STOP_BEFORE_MATCH);
        Sema_actOnInitializer(p->sema_, decl, NULL);
      } else if (!init) {
        // As Clang: the rest of the initializer, up to the `,` or `;` after it.
        Parser_skipUntil(p, TOK_COMMA, 0, PARSER_SKIP_STOP_AT_SEMI | PARSER_SKIP_STOP_BEFORE_MATCH);
        Sema_actOnInitializerError(p->sema_, decl);
      }
    }
  } else {
    Sema_actOnUninitializedDecl(p->sema_, decl);
  }
  return true;
}

/// The attributes after the declarator of a function definition that GCC knows: Clang's
/// warning `GCC does not allow 'x' attribute in this position on a function definition` at
/// each, in Clang's order (each `__attribute__` list in turn, the last one first).
///
/// \param p The parser.
/// \param d The declarator.
static void warnAttributesOnDefinition(Parser *p, const Declarator *d) {
  for (unsigned batch = d->attrBatches; batch-- > 0;) {
    for (const Attr *a = d->attrs.first; a; a = a->next) {
      if (a->batch != batch || !a->info || !(a->info->flags & ATTR_FLAG_GCC))
        continue;
      SourceMgr_reportWarning(
          p->sm_,
          a->loc,
          WARN_GCC_COMPAT_ATTRIBUTE,
          "GCC does not allow '%s' attribute in this position on a function definition",
          a->name->name->str.data);
    }
  }
}

/// Parse the rest of a function definition, the current token being the `{` of its body or,
/// after an identifier list, the start of its declaration list: warn about the attributes after
/// its declarator (see warnAttributesOnDefinition()), declare it as a definition and skip the
/// body. A definition with an identifier list (a K&R definition) is reported once as
/// not supported yet; its declaration list is skipped with the body, and the function is
/// invalid.
///
/// \param p The parser.
/// \param ds The specifiers.
/// \param d The declarator, whose first derivation is a function.
static void parseFunctionDefinition(Parser *p, const DeclSpec *ds, Declarator *d) {
  const DeclChunk *fn = &d->chunks[0];
  if (fn->u.function.identList) {
    SourceMgr_reportError(
        p->sm_, fn->u.function.identLoc, "K&R-style function definitions are not supported yet");
    d->invalid = true;
    Parser_skipUntil(p, TOK_LBRACE, 0, PARSER_SKIP_STOP_BEFORE_MATCH | PARSER_SKIP_CONVERT_NUMBERS);
  }
  warnAttributesOnDefinition(p, d);
  SMLoc bodyLoc = Parser_tokLoc(p);
  Sema_actOnDeclarator(p->sema_, ds, d, DEF_FULL, bodyLoc);
  if (Parser_kind(p) == TOK_LBRACE)
    Parser_skipFunctionBody(p);
}

/// After the declarator of a function, `_Noreturn` written there: Clang's error `'_Noreturn'
/// keyword must precede function declarator`, after which the function is `_Noreturn` all the
/// same. GNU attributes after it are the declarator's, parsed before the error is reported.
///
/// \param p The parser.
/// \param ds The specifiers.
/// \param d The declarator.
static void misplacedNoreturn(Parser *p, DeclSpec *ds, Declarator *d) {
  SMLoc loc = Parser_consume(p).start;
  if (!ds->isNoreturn) {
    ds->isNoreturn = true;
    ds->noreturnLoc = loc;
  }
  Parser_parseDeclaratorAttributes(p, d);
  SourceMgr_reportError(p->sm_, loc, "'_Noreturn' keyword must precede function declarator");
}

/// After the specifiers of a declaration that defines a structure, union or enumeration, the
/// tokens that cannot be its declarator, as Clang's DiagnoseMissingSemiAfterTagDefinition()
/// finds them: an identifier followed by an identifier or a `*` (`struct S {...}` then `foo
/// y;`). That is `expected ';' after struct` (union, enum) at the end of its `}`, and the type
/// specifier is forgotten, so that the tokens are parsed as the specifiers of the declaration.
///
/// \param p The parser.
/// \param ds The specifiers, with a tag definition.
/// \return whether the specifiers must be parsed on.
static bool missingSemiAfterTagDefinition(Parser *p, DeclSpec *ds) {
  if (Parser_kind(p) != TOK_IDENT)
    return false;
  int next = Parser_peekNext(p)->kind;
  if (next != TOK_IDENT && next != TOK_STAR && next != TOK_AMP && next != TOK_AMPAMP)
    return false;
  SourceMgr_reportError(p->sm_, ds->tagEnd, "expected ';' after %s", TypeSpecType_name(ds->type));
  DeclSpec_clearTypeSpec(ds);
  return true;
}

/// Parse a declaration or a function definition at file scope (C11 6.7, 6.9.1) and declare each
/// of its declarators through sema, with Clang's recovery (its ParseDeclGroup()):
/// - a first declarator without a name gives up the declaration (Parser_skipMalformedDecl());
/// - GNU attributes follow a function declarator (and a misplaced `_Noreturn`); then any
///   declarator may have an asm label and GNU attributes (see parseDeclarationAfterDeclarator()),
///   and a declarator after a comma GNU attributes before it, all its own; after an error in the
///   asm label of the first declarator, the declaration ends there;
/// - a function declarator that is followed neither by what ends a declarator nor by the start
///   of a definition is `expected function body after function declarator`, unless a
///   declaration specifier follows (a missing `;`): nothing is declared, and the rest is skipped
///   to the next `;`;
/// - a comma followed, on the next line, by a token that cannot start a declarator was meant
///   for a `;`: `expected ';' at end of declaration` at the comma, and the declaration ends;
/// - once a declarator is invalid (Declarator::invalid, set by the parser or by sema), every later
///   one of the declaration is left out, as Clang's Declarator keeps its invalid flag from one
///   declarator to the next; so is every later one after a type specifier reported as an error;
/// - the `;` is expected as expectSemi() does, with `expected ';' after top level declarator`;
///   when it is missing, the parse goes on if a declaration specifier follows, else the rest of
///   the declaration is skipped (Parser_skipMalformedDecl()).
///
/// \param p The parser.
/// \param leading The GNU attributes before the declaration, moved to its specifiers.
/// \param leadingRange Where they are written.
static void parseDeclaration(Parser *p, AttrList *leading, SMRange leadingRange) {
  DeclSpec ds;
  DeclSpec_init(&ds, Parser_tokLoc(p));
  if (leading->first)
    DeclSpec_addAttributes(&ds, leading, leadingRange);
  Parser_parseDeclarationSpecifiers(p, &ds, DECLARATOR_FILE);
  if (ds.tagDefinition && missingSemiAfterTagDefinition(p, &ds))
    Parser_parseDeclarationSpecifiers(p, &ds, DECLARATOR_FILE);
  Sema_finishDeclSpec(p->sema_, &ds);
  if (Parser_kind(p) == TOK_SEMI) {
    Parser_consume(p);
    Sema_actOnNoDeclarators(p->sema_, &ds);
    return;
  }
  Declarator d;
  size_t base = Parser_parseDeclarator(p, &d, DECLARATOR_FILE);
  Parser_finishDeclarator(p, &d, base);
  if (!d.ident) {
    Parser_popChunks(p, base);
    Parser_skipMalformedDecl(p);
    return;
  }
  if (d.chunkCount && d.chunks[0].kind == CHUNK_FUNCTION) {
    Parser_parseDeclaratorAttributes(p, &d);
    if (Parser_keyword(p) == KW__Noreturn)
      misplacedNoreturn(p, &ds, &d);
    const CToken *tok = Parser_tok(p);
    if (!isDeclarationAfterDeclarator(tok)) {
      if (tok->kind == TOK_LBRACE ||
          (d.chunks[0].u.function.identList && Parser_isDeclarationSpecifier(p, tok))) {
        parseFunctionDefinition(p, &ds, &d);
        Parser_popChunks(p, base);
        return;
      }
      // A declaration specifier is a missing `;`, reported below.
      if (!Parser_isDeclarationSpecifier(p, tok)) {
        Parser_errorExpected(p, "function body after function declarator");
        Parser_popChunks(p, base);
        Parser_skipUntil(p, TOK_SEMI, 0, 0);
        return;
      }
    }
  }
  bool declared = parseDeclarationAfterDeclarator(p, &ds, &d);
  Parser_popChunks(p, base);
  // After an error in its asm label, Clang gives up the declaration where it stands: the `;`
  // is left for the next one.
  if (!declared)
    return;
  bool spoiled = d.invalid || ds.type == TST_ERROR;
  bool semiExpected = true;
  while (Parser_kind(p) == TOK_COMMA) {
    SMLoc commaLoc = Parser_consume(p).start;
    if ((Parser_tok(p)->flags & CTOKEN_FLAG_LINE_START) && !mightBeDeclarator(p)) {
      SourceMgr_reportError(p->sm_, commaLoc, "expected ';' at end of declaration");
      semiExpected = false;
      break;
    }
    // Attributes before a later declarator are its own.
    AttrList attrs;
    AttrList_init(&attrs);
    Parser_parseAttributes(p, &attrs, 0);
    base = Parser_parseDeclarator(p, &d, DECLARATOR_FILE);
    Parser_finishDeclarator(p, &d, base);
    d.attrs = attrs;
    d.attrBatches = d.leadingAttrs = attrs.first != NULL;
    if (!spoiled && !d.invalid && d.ident)
      parseDeclarationAfterDeclarator(p, &ds, &d);
    spoiled = spoiled || d.invalid;
    Parser_popChunks(p, base);
  }
  if (semiExpected && !expectSemi(p, "expected ';' after top level declarator") &&
      !Parser_isDeclarationSpecifier(p, Parser_tok(p))) {
    Parser_skipMalformedDecl(p);
  }
}

// ---------------------------------------------------------------------------------------------
// _Static_assert

/// \param c A character.
/// \return its value as a hexadecimal digit, or -1.
static int hexValue(char c) {
  if (c >= '0' && c <= '9')
    return c - '0';
  if (c >= 'a' && c <= 'f')
    return c - 'a' + 10;
  if (c >= 'A' && c <= 'F')
    return c - 'A' + 10;
  return -1;
}

/// Append the UTF-8 encoding of a code point.
///
/// \param out Receives it.
/// \param cp The code point, at most 0x10FFFF.
static void appendUtf8(StringBuffer *out, uint32_t cp) {
  if (cp < 0x80) {
    StringBuffer_pushBack(out, (char)cp);
  } else if (cp < 0x800) {
    StringBuffer_pushBack(out, (char)(0xC0 | (cp >> 6)));
    StringBuffer_pushBack(out, (char)(0x80 | (cp & 0x3F)));
  } else if (cp < 0x10000) {
    StringBuffer_pushBack(out, (char)(0xE0 | (cp >> 12)));
    StringBuffer_pushBack(out, (char)(0x80 | ((cp >> 6) & 0x3F)));
    StringBuffer_pushBack(out, (char)(0x80 | (cp & 0x3F)));
  } else {
    StringBuffer_pushBack(out, (char)(0xF0 | (cp >> 18)));
    StringBuffer_pushBack(out, (char)(0x80 | ((cp >> 12) & 0x3F)));
    StringBuffer_pushBack(out, (char)(0x80 | ((cp >> 6) & 0x3F)));
    StringBuffer_pushBack(out, (char)(0x80 | (cp & 0x3F)));
  }
}

/// \param c A position in the spelling of a string literal.
/// \param end The end of its contents (its closing quote).
/// \return the length of the line splice (a backslash and a new-line) at \p c, or 0.
static size_t spliceLength(const char *c, const char *end) {
  if (c[0] != '\\' || c + 1 >= end)
    return 0;
  if (c[1] == '\n')
    return 2;
  if (c[1] == '\r')
    return c + 2 < end && c[2] == '\n' ? 3 : 2;
  return 0;
}

/// Decode one string literal token of the message of `_Static_assert` as Clang decodes an
/// unevaluated string literal: an encoding prefix has no effect (Clang's warning at it), simple
/// escape sequences and universal character names are allowed (the latter appended in UTF-8),
/// and any other escape sequence is `invalid escape sequence '\101' in an unevaluated string
/// literal` at it.
///
/// \param p The parser.
/// \param piece The spelling of the token, prefix and quotes included.
/// \param out Receives the characters.
/// \return false after an invalid escape sequence.
static bool decodeUnevaluatedPiece(Parser *p, SMRange piece, StringBuffer *out) {
  const char *c = piece.start;
  const char *quote = memchr(c, '"', (size_t)(piece.end - c));
  if (!quote || piece.end - quote < 2)
    return false;
  if (quote != c) {
    SourceMgr_reportWarning(
        p->sm_,
        c,
        WARN_UNEVALUATED_STRING_PREFIX,
        "encoding prefix '%.*s' on an unevaluated string literal has no effect",
        (int)(quote - c),
        c);
  }
  const char *end = piece.end - 1;
  bool ok = true;
  for (c = quote + 1; c < end;) {
    size_t splice = spliceLength(c, end);
    if (splice) {
      c += splice;
      continue;
    }
    if (*c != '\\' || c + 1 >= end) {
      StringBuffer_pushBack(out, *c++);
      continue;
    }
    const char *esc = c;
    char e = c[1];
    c += 2;
    static const char kSimple[] = "'\"?\\abfnrtv";
    static const char kValues[] = "'\"?\\\a\b\f\n\r\t\v";
    const char *simple = strchr(kSimple, e);
    if (simple && e) {
      StringBuffer_pushBack(out, kValues[simple - kSimple]);
      continue;
    }
    if (e == 'u' || e == 'U') {
      uint32_t cp = 0;
      for (int i = 0, n = e == 'u' ? 4 : 8; i < n && c < end && hexValue(*c) >= 0; ++i)
        cp = cp * 16 + (uint32_t)hexValue(*c++);
      appendUtf8(out, cp > 0x10FFFF ? 0xFFFD : cp);
      continue;
    }
    // A numeric escape sequence, or one C does not have.
    if (e >= '0' && e <= '7') {
      for (int i = 1; i < 3 && c < end && *c >= '0' && *c <= '7'; ++i)
        ++c;
    } else if (e == 'x') {
      while (c < end && hexValue(*c) >= 0)
        ++c;
    }
    SourceMgr_reportError(
        p->sm_,
        esc,
        "invalid escape sequence '%.*s' in an unevaluated string literal",
        (int)(c - esc),
        esc);
    ok = false;
  }
  return ok;
}

bool Parser_parseUnevaluatedString(Parser *p, StringBuffer *out) {
  const CToken *tok = Parser_tok(p);
  bool ok = !(tok->flags & CTOKEN_FLAG_ERROR);
  for (size_t i = 0; i < tok->u.string.pieceCount; ++i) {
    if (!decodeUnevaluatedPiece(p, tok->u.string.pieces[i], out))
      ok = false;
  }
  Parser_consume(p);
  return ok;
}

/// Parse `_Static_assert ( constant-expression , string-literal ) ;`, at file scope or among the
/// members of a record, the current token being `_Static_assert`, as Clang's
/// ParseStaticAssertDeclaration() does, and act on it
/// (see Sema_actOnStaticAssert()). Without its `(`, Clang's `expected '('` at the next token;
/// without the message, the C23 extension `'_Static_assert' with no message is a C23 extension`
/// at the `)`; without the comma, `expected ','` at the end of the condition, after which the
/// rest is skipped to the `;`; with another message than a string literal, `expected string
/// literal for diagnostic message in static_assert`; without the `;`, `expected ';' after
/// '_Static_assert'` (see expectSemi()). After an error in the condition or the message, the
/// rest of the declaration is skipped (Parser_skipMalformedDecl()) and nothing is checked.
///
/// \param p The parser.
void Parser_parseStaticAssert(Parser *p) {
  SMLoc kwLoc = Parser_consume(p).start;
  if (Parser_kind(p) != TOK_LPAREN) {
    Parser_errorExpected(p, "'('");
    Parser_skipMalformedDecl(p);
    return;
  }
  ParserBracket br;
  if (!Parser_openBracket(p, &br))
    return;
  unsigned bad = p->badNumbers_;
  Expr *cond = Parser_parseConstantExpression(p);
  // A malformed constant (reported) makes Clang's condition invalid.
  if (!cond || p->badNumbers_ != bad) {
    Parser_skipMalformedDecl(p);
    Parser_abandonBracket(p, &br);
    return;
  }
  StringBuffer message;
  StringBuffer_init(&message);
  bool hasMessage = false;
  if (Parser_kind(p) == TOK_RPAREN) {
    SourceMgr_reportWarning(
        p->sm_,
        Parser_tokLoc(p),
        WARN_STATIC_ASSERT_NO_MESSAGE,
        "'_Static_assert' with no message is a C23 extension");
  } else if (!Parser_tryConsume(p, TOK_COMMA)) {
    SourceMgr_reportError(p->sm_, p->prevEnd_, "expected ','");
    Parser_skipUntil(p, TOK_SEMI, 0, 0);
    Parser_abandonBracket(p, &br);
    StringBuffer_done(&message);
    return;
  } else if (Parser_kind(p) != TOK_STRING) {
    SourceMgr_reportError(
        p->sm_,
        Parser_tokLoc(p),
        "expected string literal for diagnostic message in static_assert");
    Parser_skipMalformedDecl(p);
    Parser_abandonBracket(p, &br);
    StringBuffer_done(&message);
    return;
  } else if (!Parser_parseUnevaluatedString(p, &message)) {
    Parser_skipMalformedDecl(p);
    Parser_abandonBracket(p, &br);
    StringBuffer_done(&message);
    return;
  } else {
    hasMessage = true;
  }
  Parser_closeBracket(p, &br);
  expectSemi(p, "expected ';' after '_Static_assert'");
  Sema_actOnStaticAssert(p->sema_, kwLoc, cond, hasMessage ? &message : NULL);
  StringBuffer_done(&message);
}

// ---------------------------------------------------------------------------------------------
// The translation unit

/// Parse an external declaration (C11 6.9). `__extension__` before it silences the extensions
/// of the whole declaration (see SourceMgr_pushExtensionsSilenced()), from the token after it on:
/// the silencing starts before that token is read, since the preprocessor and the token stream
/// report a token's diagnostics when it is read, and ends once the token after the declaration
/// is read, as in Clang.
///
/// \param p The parser.
static void parseExternalDeclaration(Parser *p) {
  // As Clang's ParseTopLevelDecl(), GNU attributes first: they belong to the declaration
  // specifiers, and are dropped before a `;` or anything else that is no declaration (before
  // `_Static_assert`, with Clang's error).
  AttrList leading;
  AttrList_init(&leading);
  SMRange leadingRange = {Parser_tokLoc(p), NULL};
  Parser_parseAttributes(p, &leading, 0);
  leadingRange.end = p->prevEnd_;
  unsigned silenced = 0;
  while (Parser_keyword(p) == KW___extension__) {
    SourceMgr_pushExtensionsSilenced(p->sm_);
    ++silenced;
    Parser_consume(p);
  }
  switch (Parser_kind(p)) {
  case TOK_SEMI:
    SourceMgr_reportWarning(
        p->sm_, Parser_tokLoc(p), WARN_EXTRA_SEMI, "extra ';' outside of a function");
    Parser_consume(p);
    break;
  case TOK_RBRACE:
    SourceMgr_reportError(p->sm_, Parser_tokLoc(p), "extraneous closing brace ('}')");
    Parser_consume(p);
    break;
  case TOK_PLUS:
  case TOK_MINUS:
    Parser_errorExpected(p, "external declaration");
    Parser_consume(p);
    break;
  case TOK_EOF:
    // Attributes or `__extension__` and nothing after them.
    if (leading.first || silenced)
      Parser_errorExpected(p, "external declaration");
    break;
  case CTOK_PRAGMA_PACK:
    Parser_applyPragma(p);
    break;
  default:
    if (Parser_keyword(p) != KW__Static_assert) {
      parseDeclaration(p, &leading, leadingRange);
      break;
    }
    if (leading.first)
      SourceMgr_reportError(p->sm_, leadingRange.start, "an attribute list cannot appear here");
    Parser_parseStaticAssert(p);
    break;
  }
  // As in Clang, whose lookahead has read the token after the declaration by then, that token
  // is read while the extensions are still silenced.
  if (silenced)
    Parser_tok(p);
  while (silenced--)
    SourceMgr_popExtensionsSilenced(p->sm_);
}

void Parser_parseTranslationUnit(Parser *p) {
  while (Parser_kind(p) != TOK_EOF)
    parseExternalDeclaration(p);
  Sema_actOnEndOfTranslationUnit(p->sema_);
}
