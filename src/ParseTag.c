/// \file ParseTag.c
/// The parser of structure, union and enumeration specifiers (C11 6.7.2.1-6.7.2.3): their heads,
/// with GNU attributes and Clang's fixed underlying types, the members of structures and unions
/// (Clang's ParseStructUnionBody() and ParseStructDeclaration()), the constants of enumerations
/// (its ParseEnumBody()), and Clang 18's recovery: a missing `;` after a definition is reported
/// and synthesized, a missing `;` in a body before `}` is a warning, before anything else an
/// error and a skip.

#include "ParserInternal.h"

#include "SemaTag.h"

#include <string.h>

/// \param tok A token.
/// \return whether it is surely a type specifier (Clang's isKnownToBeTypeSpecifier(), which
///   sees typedef names only once annotated, so never in a lookahead).
static bool isKnownToBeTypeSpecifier(const CToken *tok) {
  if (tok->kind != CTOK_KEYWORD)
    return false;
  switch (tok->u.ident->canonical) {
  case KW_short:
  case KW_long:
  case KW___int128:
  case KW_signed:
  case KW_unsigned:
  case KW__Complex:
  case KW__Imaginary:
  case KW_void:
  case KW_char:
  case KW_int:
  case KW__Float16:
  case KW_float:
  case KW_double:
  case KW__Bool:
  case KW_struct:
  case KW_union:
  case KW_enum:
    return true;
  default:
    return false;
  }
}

/// \param p The parser.
/// \param couldBeBitfield Whether a `:` may follow because the type specifier may be that of a
///   bit-field; it may too when it belongs to what is around (see Parser_setColonTaken()).
/// \return whether the current token may follow a structure, union or enumeration specifier
///   (Clang's isValidAfterTypeSpecifier() in C): otherwise a `;` was forgotten after it. A
///   qualifier, `inline` or a storage class may, unless a type specifier follows it.
static bool isValidAfterTypeSpecifier(Parser *p, bool couldBeBitfield) {
  const CToken *tok = Parser_tok(p);
  switch (tok->kind) {
  case TOK_SEMI:
  case TOK_STAR:
  case TOK_AMP:
  case TOK_AMPAMP:
  case TOK_IDENT:
  case TOK_RPAREN:
  case TOK_LPAREN:
  case TOK_COMMA:
  case TOK_LBRACKET:
  case TOK_DOTDOTDOT:
  case TOK_RBRACE:
  case CTOK_PRAGMA_PACK:
    return true;
  case TOK_COLON:
    return couldBeBitfield || p->colonTaken_;
  case CTOK_KEYWORD:
    switch (tok->u.ident->canonical) {
    case KW___attribute__:
      return true;
    case KW_const:
    case KW_volatile:
    case KW_restrict:
    case KW__Atomic:
    case KW_inline:
    case KW_static:
    case KW_extern:
    case KW_typedef:
    case KW_register:
    case KW_auto:
      return !isKnownToBeTypeSpecifier(Parser_peekNext(p));
    default:
      return false;
    }
  default:
    return false;
  }
}

/// A missing `;` after a structure, union or enumeration specifier, as Clang recovers from it:
/// `expected ';' after struct` (union, enum) at the end of the previous token, or at a `:` written
/// for it, which is consumed; then a `;` is synthesized before the current token, so that the
/// declaration ends there.
///
/// \param p The parser.
/// \param kind `struct`, `union` or `enum`.
static void expectSemiAfterTag(Parser *p, const char *kind) {
  if (Parser_kind(p) == TOK_COLON) {
    SourceMgr_reportError(p->sm_, Parser_tokLoc(p), "expected ';' after %s", kind);
    Parser_consume(p);
  } else {
    SourceMgr_reportError(p->sm_, p->prevEnd_, "expected ';' after %s", kind);
  }
  Parser_synthesizeSemi(p);
}

// ---------------------------------------------------------------------------------------------
// Structures and unions

/// What a member declaration needs while it is parsed, in Parser::frames_: off the stack,
/// since a member may define a structure.
typedef struct MemberFrame {
  /// The specifiers.
  DeclSpec ds;
  /// The declarator being parsed.
  Declarator d;
} MemberFrame;

size_t Parser_frameSize(void) {
  size_t size = sizeof(MemberFrame) > sizeof(TagHead) ? sizeof(MemberFrame) : sizeof(TagHead);
  return size > sizeof(ParsedTypeName) ? size : sizeof(ParsedTypeName);
}

/// Parse a struct-declaration (C11 6.7.2.1), Clang's ParseStructDeclaration(): `__extension__`
/// before it (which silences the extensions of the whole declaration), a specifier-qualifier list
/// (nothing at all is `type name requires a specifier or qualifier`, and the type is an error),
/// then `;` for a declaration without declarators, or member declarators separated by commas,
/// each perhaps a bit-field, with GNU attributes before (after a comma) and after it. The `;`
/// after it is the body's to expect.
///
/// \param p The parser.
static void parseStructDeclaration(Parser *p) {
  unsigned silenced = 0;
  while (Parser_keyword(p) == KW___extension__) {
    SourceMgr_pushExtensionsSilenced(p->sm_);
    ++silenced;
    Parser_consume(p);
  }
  MemberFrame *f = FixedSizePool_alloc(&p->frames_);
  DeclSpec *ds = &f->ds;
  Declarator *d = &f->d;
  DeclSpec_init(ds, Parser_tokLoc(p));
  Parser_parseDeclarationSpecifiers(p, ds, DECLARATOR_MEMBER);
  Sema_finishDeclSpec(p->sema_, ds);
  if (!ds->any && !ds->attrs.first) {
    SMLoc loc = Parser_tokLoc(p);
    SourceMgr_reportError(p->sm_, loc, "type name requires a specifier or qualifier");
    if (!DeclSpec_hasTypeSpecifier(ds))
      Sema_declSpecType(p->sema_, ds, TST_ERROR, (QualType){NULL, 0}, (SMRange){loc, loc});
  }
  Sema_checkTypeNameSpecifiers(p->sema_, ds);
  if (Parser_kind(p) == TOK_SEMI) {
    Sema_actOnMemberNoDeclarators(p->sema_, ds);
  } else {
    for (bool first = true;; first = false) {
      // Attributes before a later declarator are its own.
      AttrList leading;
      AttrList_init(&leading);
      if (!first)
        Parser_parseAttributes(p, &leading, 0);
      size_t base;
      if (Parser_kind(p) != TOK_COLON) {
        bool colonTaken = Parser_setColonTaken(p, true);
        base = Parser_parseDeclarator(p, d, DECLARATOR_MEMBER);
        Parser_setColonTaken(p, colonTaken);
      } else {
        memset(d, 0, sizeof(*d));
        d->context = DECLARATOR_MEMBER;
        d->range.start = d->range.end = d->nameRange.start = d->nameRange.end = Parser_tokLoc(p);
        base = ParserStack_count(&p->chunks_, sizeof(DeclChunk));
      }
      if (leading.first) {
        d->attrs = leading;
        d->attrBatches = 1;
        d->leadingAttrs = true;
      }
      Expr *width = NULL;
      if (Parser_tryConsume(p, TOK_COLON)) {
        unsigned bad = p->badNumbers_, mark = Parser_mark(p);
        width = Parser_parseConstantExpression(p);
        if (!width && Parser_failed(p, mark))
          Parser_skipUntil(p, TOK_SEMI, 0, PARSER_SKIP_STOP_BEFORE_MATCH);
        // A malformed constant (reported) drops Clang's width: the member is not a bit-field.
        else if (p->badNumbers_ != bad)
          width = NULL;
      }
      Parser_parseDeclaratorAttributes(p, d);
      Parser_finishDeclarator(p, d, base);
      Sema_actOnField(p->sema_, ds, d, width);
      Parser_popChunks(p, base);
      if (!Parser_tryConsume(p, TOK_COMMA))
        break;
    }
  }
  FixedSizePool_free(&p->frames_, f);
  // As in Clang, the token after the declaration is read while the extensions are silenced.
  if (silenced)
    Parser_tok(p);
  while (silenced--)
    SourceMgr_popExtensionsSilenced(p->sm_);
}

/// Consume a stray `;` in a body, and those right after it on its line: Clang's extension
/// `extra ';' inside a struct` (union) at the first.
///
/// \param p The parser.
/// \param kind `struct` or `union`.
static void extraSemi(Parser *p, const char *kind) {
  SMLoc loc = Parser_consume(p).start;
  while (Parser_kind(p) == TOK_SEMI && !(Parser_tok(p)->flags & CTOKEN_FLAG_LINE_START))
    Parser_consume(p);
  SourceMgr_reportWarning(p->sm_, loc, WARN_EXTRA_SEMI, "extra ';' inside a %s", kind);
}

/// Parse the body of a structure or union, the current token being its `{`, as Clang's
/// ParseStructUnionBody() does: struct-declarations, `_Static_assert`, `#pragma pack` (applied
/// between them) and stray `;`; a missing `;` before the `}` is the extension warning `expected
/// ';' at end of declaration list`, before anything else that error, after which the rest of the
/// declaration is skipped (to a `;`, which is consumed, or before the `}`). Then the GNU attributes
/// after the `}`, and the record is completed.
///
/// \param p The parser.
/// \param tag The record's tag.
/// \param head The specifier's head.
/// \return the end of the `}` (of the last token if it is missing).
static SMLoc parseRecordBody(Parser *p, Decl *tag, const TagHead *head) {
  ParserBracket br;
  if (!Parser_openBracket(p, &br))
    return p->prevEnd_;
  Sema_startRecord(p->sema_, tag, head);
  bool inRecord = p->inRecord_;
  p->inRecord_ = true;
  const char *kind = Keyword_spelling(head->keyword);
  while (Parser_kind(p) != TOK_RBRACE && Parser_kind(p) != TOK_EOF) {
    if (Parser_kind(p) == TOK_SEMI) {
      extraSemi(p, kind);
      continue;
    }
    if (Parser_keyword(p) == KW__Static_assert) {
      Parser_parseStaticAssert(p);
      continue;
    }
    if (Parser_kind(p) == CTOK_PRAGMA_PACK) {
      Parser_applyPragma(p);
      continue;
    }
    parseStructDeclaration(p);
    if (Parser_tryConsume(p, TOK_SEMI))
      continue;
    if (Parser_kind(p) == TOK_RBRACE) {
      SourceMgr_reportWarning(
          p->sm_,
          p->prevEnd_,
          WARN_EXPECTED_SEMI_DECL_LIST,
          "expected ';' at end of declaration list");
      break;
    }
    SourceMgr_reportError(p->sm_, p->prevEnd_, "expected ';' at end of declaration list");
    Parser_skipUntil(p, TOK_RBRACE, 0, PARSER_SKIP_STOP_AT_SEMI | PARSER_SKIP_STOP_BEFORE_MATCH);
    Parser_tryConsume(p, TOK_SEMI);
  }
  Parser_closeBracket(p, &br);
  p->inRecord_ = inRecord;
  SMLoc end = p->prevEnd_;
  AttrList attrs;
  AttrList_init(&attrs);
  Parser_parseAttributes(p, &attrs, 0);
  Sema_finishRecord(p->sema_, tag, &attrs);
  return end;
}

// ---------------------------------------------------------------------------------------------
// Enumerations

/// Parse the body of an enumeration, the current token being its `{`, as Clang's ParseEnumBody()
/// does: an empty one is `use of empty enum`; each constant is an identifier (anything else is
/// `expected identifier`, skipped to the next `,` or `}`), with GNU attributes and perhaps `=` and
/// a constant expression, declared at once; two identifiers in a row are `missing ',' between
/// enumerators`; anything else after a constant is `expected '}' or ','` (after a value) or
/// `expected '= constant-expression' or end of enumerator definition`, skipped to the next `,` or
/// `}`; a comma may end the list. Then the GNU attributes after the `}`, and the enumeration is
/// completed.
///
/// \param p The parser.
/// \param tag The enumeration's tag.
/// \param head The specifier's head.
/// \return the end of the `}` (of the last token if it is missing).
static COMPILER_NEVER_INLINE SMLoc parseEnumBody(Parser *p, Decl *tag, const TagHead *head) {
  ParserBracket br;
  if (!Parser_openBracket(p, &br))
    return p->prevEnd_;
  Sema_startEnum(p->sema_, tag, head);
  bool inRecord = p->inRecord_;
  p->inRecord_ = false;
  if (Parser_kind(p) == TOK_RBRACE)
    SourceMgr_reportError(p->sm_, Parser_tokLoc(p), "use of empty enum");
  while (Parser_kind(p) != TOK_RBRACE) {
    const CToken *tok = Parser_tok(p);
    if (tok->kind != TOK_IDENT) {
      Parser_errorExpected(p, "identifier");
      if (Parser_skipUntil(p, TOK_COMMA, TOK_RBRACE, PARSER_SKIP_STOP_BEFORE_MATCH) &&
          Parser_tryConsume(p, TOK_COMMA))
        continue;
      break;
    }
    Ident *id = tok->u.ident;
    SMRange range = Parser_consume(p);
    AttrList attrs;
    AttrList_init(&attrs);
    Parser_parseAttributes(p, &attrs, 0);
    Expr *value = NULL;
    bool hasEqual = Parser_tryConsume(p, TOK_EQ);
    if (hasEqual) {
      unsigned bad = p->badNumbers_, mark = Parser_mark(p);
      value = Parser_parseConstantExpression(p);
      if (!value && Parser_failed(p, mark))
        Parser_skipUntil(p, TOK_COMMA, TOK_RBRACE, PARSER_SKIP_STOP_BEFORE_MATCH);
      // A malformed constant (reported) drops Clang's value: the constant takes the next one.
      else if (p->badNumbers_ != bad)
        value = NULL;
    }
    Sema_actOnEnumerator(p->sema_, id, range, value, &attrs);
    if (Parser_kind(p) == TOK_IDENT) {
      SourceMgr_reportError(p->sm_, p->prevEnd_, "missing ',' between enumerators");
      continue;
    }
    bool comma = false;
    if (Parser_kind(p) != TOK_RBRACE) {
      comma = Parser_tryConsume(p, TOK_COMMA);
      if (!comma) {
        if (hasEqual) {
          Parser_errorExpected(p, "'}' or ','");
        } else {
          SourceMgr_reportError(
              p->sm_,
              Parser_tokLoc(p),
              "expected '= constant-expression' or end of enumerator definition");
        }
        if (!Parser_skipUntil(p, TOK_COMMA, TOK_RBRACE, PARSER_SKIP_STOP_BEFORE_MATCH))
          break;
        if (Parser_tryConsume(p, TOK_COMMA))
          continue;
      }
    }
    // A comma may end the list (C99).
    if (comma && Parser_kind(p) == TOK_RBRACE)
      break;
  }
  Parser_closeBracket(p, &br);
  p->inRecord_ = inRecord;
  SMLoc end = p->prevEnd_;
  AttrList attrs;
  AttrList_init(&attrs);
  Parser_parseAttributes(p, &attrs, 0);
  Sema_finishEnum(p->sema_, tag, &attrs);
  return end;
}

/// \param p The parser.
/// \param tok A token.
/// \return whether it is a keyword that Clang takes for the start of a type after the `:` of a
///   member `enum E :` (its isCXXDeclarationSpecifier()): of the declaration specifiers it does not
///   know `_Bool`, `_Imaginary`, `_Alignas` and `_Noreturn` there.
static bool isEnumBaseKeyword(Parser *p, const CToken *tok) {
  if (tok->kind != CTOK_KEYWORD || !Parser_isDeclarationSpecifier(p, tok))
    return false;
  switch (tok->u.ident->canonical) {
  case KW__Bool:
  case KW__Imaginary:
  case KW__Alignas:
  case KW__Noreturn:
    return false;
  default:
    return true;
  }
}

/// Decide what the current token, the `:` after `enum E` in a member, starts, as Clang's
/// isEnumBase() does: a fixed underlying type or the width of a bit-field. A type is one, but for
/// the name of an arithmetic type before a `(`, a cast in C++. An undeclared identifier may be
/// meant for either: it is a type before a `{`, another specifier, or the `;` of a declaration of
/// the enumeration alone.
///
/// \param p The parser.
/// \param alone Whether nothing is written before the `enum`.
/// \return whether it is a fixed underlying type.
static bool isEnumBase(Parser *p, bool alone) {
  const CToken *tok = Parser_peekNext(p);
  if (tok->kind == TOK_IDENT) {
    const Ident *id = tok->u.ident;
    bool isType = Sema_lookupTypedef(p->sema_, id) != NULL;
    bool undeclared = Sema_isUndeclared(p->sema_, id);
    const CToken *after = Parser_peekSecond(p);
    if (after->kind == TOK_IDENT)
      return true;
    if (!undeclared)
      return isType && after->kind != TOK_LPAREN;
    return after->kind == TOK_LBRACE || (alone && after->kind == TOK_SEMI) ||
        isEnumBaseKeyword(p, after);
  }
  if (!isEnumBaseKeyword(p, tok))
    return false;
  switch (tok->u.ident->canonical) {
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
    return Parser_peekSecond(p)->kind != TOK_LPAREN;
  default:
    return true;
  }
}

/// Parse the fixed underlying type of an enumeration after its `:` (Clang's extension
/// `enumeration types with a fixed underlying type are a Clang extension` at the `:`): a
/// specifier-qualifier list without a declarator, as Clang's type-specifier-seq; nothing there is
/// `expected a type`. Sema checks the type (see Sema_actOnTag()). The specifiers are kept off the
/// stack: the type may hold another enumeration (`__typeof__`).
///
/// \param p The parser.
/// \param head Receives the type, `int` after an error.
/// \param colonLoc The `:`.
/// \return false after an error that leaves no type.
static COMPILER_NEVER_INLINE bool parseFixedType(Parser *p, TagHead *head, SMLoc colonLoc) {
  DeclSpec *ds = FixedSizePool_alloc(&p->frames_);
  DeclSpec_init(ds, Parser_tokLoc(p));
  ds->isOperand = true;
  Parser_parseDeclarationSpecifiers(p, ds, DECLARATOR_TYPE_NAME);
  Sema_finishDeclSpec(p->sema_, ds);
  if (!DeclSpec_hasTypeSpecifier(ds)) {
    SMLoc loc = Parser_tokLoc(p);
    SourceMgr_reportError(p->sm_, loc, "expected a type");
    Sema_declSpecType(p->sema_, ds, TST_ERROR, (QualType){NULL, 0}, (SMRange){loc, loc});
  }
  Sema_checkTypeNameSpecifiers(p->sema_, ds);
  bool invalid = false;
  QualType type = Sema_declSpecToType(p->sema_, ds, ds->range.start, &invalid);
  SourceMgr_reportWarning(
      p->sm_,
      colonLoc,
      WARN_FIXED_ENUM_EXTENSION,
      "enumeration types with a fixed underlying type are a Clang extension");
  head->fixed = true;
  head->fixedType = invalid ? TypeTable_builtin(p->sema_->types, TY_INT) : type;
  head->fixedLoc = DeclSpec_typeLoc(ds);
  bool ok = !invalid && ds->type != TST_ERROR;
  FixedSizePool_free(&p->frames_, ds);
  return ok;
}

// ---------------------------------------------------------------------------------------------
// The specifier

/// Parser_parseTagSpecifier(), its head in Parser::frames_.
///
/// \param p The parser.
/// \param ds The specifiers.
/// \param context Where the declaration is.
/// \param head The head, zeroed.
static void parseTagSpecifier(Parser *p, DeclSpec *ds, DeclaratorContext context, TagHead *head) {
  head->keyword = Parser_keyword(p);
  head->kwLoc = Parser_consume(p).start;
  AttrList_init(&head->attrs);
  Parser_parseAttributes(p, &head->attrs, 0);
  bool isEnum = head->keyword == KW_enum;
  const char *kindName = Keyword_spelling(head->keyword);
  TypeSpecType tst = isEnum ? TST_ENUM : head->keyword == KW_union ? TST_UNION : TST_STRUCT;
  int kind = Parser_kind(p);
  if (isEnum && kind != TOK_IDENT && kind != TOK_LBRACE && kind != TOK_COLON) {
    Parser_errorExpected(p, "identifier or '{'");
    Sema_declSpecType(
        p->sema_, ds, TST_ERROR, (QualType){NULL, 0}, (SMRange){head->kwLoc, p->prevEnd_});
    Parser_skipUntil(p, TOK_COMMA, 0, PARSER_SKIP_STOP_AT_SEMI);
    return;
  }
  if (kind == TOK_IDENT) {
    head->name = Parser_tok(p)->u.ident;
    head->nameRange = Parser_consume(p);
  } else {
    head->nameRange.start = head->nameRange.end = head->kwLoc;
  }
  // In the body of a structure `enum E : 3` is a bit-field, unless a type follows the `:`;
  // elsewhere the `:` may be that of a _Generic association, or of a conditional operator.
  bool couldBeBitfield = p->inRecord_ && head->name;
  SMLoc colonLoc = NULL;
  bool fixedOk = false;
  if (isEnum && Parser_kind(p) == TOK_COLON && !p->colonTaken_ &&
      (!couldBeBitfield || isEnumBase(p, !ds->any && !ds->isOperand))) {
    colonLoc = Parser_consume(p).start;
    fixedOk = parseFixedType(p, head, colonLoc);
  }
  kind = Parser_kind(p);
  if (kind == TOK_LBRACE) {
    head->use = TAG_DEFINITION;
  } else if (
      context != DECLARATOR_TYPE_NAME &&
      (kind == TOK_SEMI ||
       ((Parser_tok(p)->flags & CTOKEN_FLAG_LINE_START) &&
        !isValidAfterTypeSpecifier(p, isEnum && couldBeBitfield)))) {
    head->use = TAG_DECLARATION;
    if (kind != TOK_SEMI)
      expectSemiAfterTag(p, kindName);
  } else {
    head->use = TAG_REFERENCE;
  }
  if (!head->name && head->use != TAG_DEFINITION) {
    if (isEnum) {
      SourceMgr_reportError(p->sm_, Parser_tokLoc(p), "unnamed enumeration must be a definition");
      Sema_declSpecType(
          p->sema_, ds, TST_ERROR, (QualType){NULL, 0}, (SMRange){head->kwLoc, p->prevEnd_});
    } else {
      SourceMgr_reportError(
          p->sm_, head->kwLoc, "declaration of anonymous %s must be a definition", kindName);
    }
    Parser_skipUntil(p, TOK_COMMA, 0, PARSER_SKIP_STOP_AT_SEMI);
    return;
  }
  if (fixedOk && head->use == TAG_REFERENCE) {
    SourceMgr_reportWarning(
        p->sm_,
        colonLoc,
        WARN_ENUM_BASE_IN_TYPE_SPECIFIER,
        "non-defining declaration of enumeration with a fixed underlying type is only permitted "
        "as a standalone declaration%s",
        ds->isOperand ? "" : "; missing list of enumerators?");
  }
  Decl *tag = Sema_actOnTag(p->sema_, head);
  bool definition = head->use == TAG_DEFINITION;
  if (!tag) {
    // Clang drops the definition of an enumeration redeclared with another underlying type.
    if (Parser_kind(p) == TOK_LBRACE) {
      ParserBracket br;
      if (Parser_openBracket(p, &br) &&
          (!Parser_skipUntil(p, TOK_RBRACE, 0, PARSER_SKIP_STOP_AT_SEMI)))
        Parser_abandonBracket(p, &br);
    }
    Sema_declSpecType(
        p->sema_, ds, TST_ERROR, (QualType){NULL, 0}, (SMRange){head->kwLoc, p->prevEnd_});
    return;
  }
  SMLoc braceEnd = NULL;
  if (definition)
    braceEnd = isEnum ? parseEnumBody(p, tag, head) : parseRecordBody(p, tag, head);
  Sema_declSpecTag(p->sema_, ds, tst, tag, (SMRange){head->kwLoc, p->prevEnd_}, braceEnd);
  // After a definition, a token that cannot follow it means a forgotten `;`; Clang does not
  // check a structure in a type name.
  if (definition && (isEnum || context != DECLARATOR_TYPE_NAME) &&
      !isValidAfterTypeSpecifier(p, isEnum && p->inRecord_))
    expectSemiAfterTag(p, kindName);
}

void Parser_parseTagSpecifier(Parser *p, DeclSpec *ds, DeclaratorContext context) {
  TagHead *head = FixedSizePool_alloc(&p->frames_);
  memset(head, 0, sizeof(*head));
  parseTagSpecifier(p, ds, context, head);
  FixedSizePool_free(&p->frames_, head);
}
