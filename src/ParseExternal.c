/// \file ParseExternal.c
/// The parser of external declarations (C11 6.9) at file scope: function definitions,
/// `_Static_assert`, and the translation unit. Declarations are in ParseDeclaration.c, function
/// bodies in ParseBody.c.

#include "ParserInternal.h"

#include "SemaStmt.h"
#include "StringBuffer.h"

#include <assert.h>
#include <string.h>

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

void Parser_parseFunctionDefinition(Parser *p, const DeclSpec *ds, Declarator *d, DeclUses *uses) {
  if (ds->storageClass == SC_TYPEDEF)
    SourceMgr_reportError(p->sm_, Parser_tokLoc(p), "function definition declared 'typedef'");
  if (d->chunks[0].u.function.identList) {
    // The derivations are on a stack that the declarators of the list use too.
    DeclChunk *chunks = BumpAlloc_alloc(p->sema_->cur, d->chunkCount * sizeof(DeclChunk));
    memcpy(chunks, d->chunks, d->chunkCount * sizeof(DeclChunk));
    d->chunks = chunks;
    Parser_parseDeclarationList(p, &chunks[0]);
  }
  if (Parser_kind(p) != TOK_LBRACE) {
    Parser_errorExpected(p, "function body after function declarator");
    Parser_skipUntil(p, TOK_LBRACE, 0, PARSER_SKIP_STOP_AT_SEMI | PARSER_SKIP_STOP_BEFORE_MATCH);
    if (Parser_kind(p) != TOK_LBRACE)
      return;
  }
  warnAttributesOnDefinition(p, d);
  Decl *decl = Sema_actOnDeclarator(p->sema_, ds, d, DEF_FULL);
  Sema_giveDeclUses(p->sema_, uses, decl);
  Sema_closeDeclUses(p->sema_, uses);
  Parser_parseFunctionBody(p, decl, &d->chunks[0]);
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

/// Parse `_Static_assert ( constant-expression , string-literal ) ;`, at file scope, in a block or
/// among the members of a record, the current token being `_Static_assert`, as Clang's
/// ParseStaticAssertDeclaration() does, and act on it
/// (see Sema_actOnStaticAssert()). Without its `(`, Clang's `expected '('` at the next token;
/// without the message, the C23 extension `'_Static_assert' with no message is a C23 extension`
/// at the `)`; without the comma, `expected ','` at the end of the condition, after which the
/// rest is skipped to the `;`; with another message than a string literal, `expected string
/// literal for diagnostic message in static_assert`; without the `;`, `expected ';' after
/// '_Static_assert'` (see Parser_expectSemi()). After an error in the condition or the message, the
/// rest of the declaration is skipped (Parser_skipMalformedDecl()) and nothing is checked.
///
/// \param p The parser.
/// \return the declaration, or NULL.
Decl *Parser_parseStaticAssert(Parser *p) {
  SMLoc kwLoc = Parser_consume(p).start;
  if (Parser_kind(p) != TOK_LPAREN) {
    Parser_errorExpected(p, "'('");
    Parser_skipMalformedDecl(p);
    return NULL;
  }
  ParserBracket br;
  if (!Parser_openBracket(p, &br))
    return NULL;
  // The declaration keeps it.
  BumpAlloc *saved = Sema_setArena(p->sema_, p->sema_->alloc);
  Expr *cond = Parser_parseConstantExpression(p);
  Sema_setArena(p->sema_, saved);
  if (!cond) {
    Parser_skipMalformedDecl(p);
    return NULL;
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
    StringBuffer_done(&message);
    return NULL;
  } else if (Parser_kind(p) != TOK_STRING) {
    SourceMgr_reportError(
        p->sm_,
        Parser_tokLoc(p),
        "expected string literal for diagnostic message in static_assert");
    Parser_skipMalformedDecl(p);
    StringBuffer_done(&message);
    return NULL;
  } else if (!Parser_parseUnevaluatedString(p, &message)) {
    Parser_skipMalformedDecl(p);
    StringBuffer_done(&message);
    return NULL;
  } else {
    hasMessage = true;
  }
  Parser_closeBracket(p, &br);
  Parser_expectSemi(p, "expected ';' after '_Static_assert'");
  Decl *d = Sema_actOnStaticAssert(p->sema_, kwLoc, cond, hasMessage ? &message : NULL);
  StringBuffer_done(&message);
  return d;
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
  // Also lists without an attribute in them, which leave nothing in `leading`.
  bool hasAttributes = Parser_keyword(p) == KW___attribute__;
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
    Parser_parseExtraSemi(p, "outside of a function");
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
    if (hasAttributes || silenced)
      Parser_errorExpected(p, "external declaration");
    break;
  case CTOK_PRAGMA_PACK:
    Parser_applyPragma(p);
    break;
  default:
    if (Parser_keyword(p) != KW__Static_assert) {
      Parser_parseDeclaration(p, DECLARATOR_FILE, &leading, leadingRange, NULL);
      break;
    }
    if (hasAttributes)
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

/// Give back the statements and the expressions of an external declaration that nothing keeps: what
/// is read later is in the compilation's arena (see Sema_setArena()).
///
/// \param p The parser, after the declaration.
static void resetDeclArena(Parser *p) {
  assert(p->sema_->cur == &p->declArena_ && "each place that sets another arena sets it back");
  Sema_forgetWarnedValues(p->sema_);
  assert(Sema_isBetweenDeclarations(p->sema_) && "nothing of the declaration is open in sema");
  // The stacks whose items point to expressions.
  assert(!p->chunks_.used && !p->operands_.used && !p->prefixes_.used && "nor in the parser");
  assert(!p->callArgs_.used && !p->genericAssocs_.used && !p->offsetofParts_.used && "nor a call");
  assert(!p->initItems_.used && !p->initDesigs_.used && "nor an initializer");
  assert(!p->pendingStmts_.used && !p->stmtItems_.used && "nor a statement");
  assert(!p->groupDecls_.used && "nor a declaration");
  assert(!p->stmtContext_.breakTarget && !p->stmtContext_.continueTarget && "nor a loop");
  BumpAlloc_reset(&p->declArena_);
}

void Parser_parseTranslationUnit(Parser *p) {
  // C11 6.9p1 asks for one external declaration at least. As in Clang, a pragma its parser
  // takes is one, and the warning is located at the end of the main file.
  if (Parser_kind(p) == TOK_EOF && !TokenStream_sawDeclarationPragma(p->ts_))
    SourceMgr_reportWarning(
        p->sm_,
        Parser_tokLoc(p),
        WARN_EMPTY_TRANSLATION_UNIT,
        "ISO C requires a translation unit to contain at least one declaration");
  BumpAlloc *outer = Sema_setArena(p->sema_, &p->declArena_);
  while (Parser_kind(p) != TOK_EOF) {
    // As in Clang, brackets that an error leaves open stop the skipping up to the end of the
    // declaration (see Parser_skipUntil()).
    BracketDepths depths = Parser_bracketDepths(p);
    parseExternalDeclaration(p);
    Parser_restoreDepths(p, depths);
    resetDeclArena(p);
  }
  Sema_setArena(p->sema_, outer);
  Sema_actOnEndOfTranslationUnit(p->sema_);
}
