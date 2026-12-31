/// \file test_token_stream_api.c
/// Unit tests for the interface of the token stream: the lookahead, the bracket depths, the
/// pieces of joined strings, the lookahead around pragma runs, and the first token of a line.
///
/// Every test function runs in a forked child (see PPFixture_runIsolated()).

#include "StreamFixture.h"
#include "test_common.h"

#include <string.h>

/// \return true if \p tok is the identifier \p name.
static bool isIdent(const CToken *tok, const char *name) {
  return tok->kind == TOK_IDENT && strcmp(tok->u.ident->name->data, name) == 0;
}

/// Lookahead: up to four tokens, TOK_EOF past the end, and next() gives what peek() showed.
static void test_peek(void) {
  StreamFixture f;
  StreamFixture_init(&f, NULL, "a b");
  const CToken *p0 = TokenStream_peek(&f.ts, 0);
  const CToken *p1 = TokenStream_peek(&f.ts, 1);
  const CToken *p2 = TokenStream_peek(&f.ts, 2);
  const CToken *p3 = TokenStream_peek(&f.ts, 3);
  TEST_ASSERT(isIdent(p0, "a"), "peek(0) is a");
  TEST_ASSERT(isIdent(p1, "b"), "peek(1) is b");
  TEST_ASSERT(p2->kind == TOK_EOF, "peek(2) is the end");
  TEST_ASSERT(p3->kind == TOK_EOF, "peek(3) is the end");
  TEST_ASSERT(TokenStream_peek(&f.ts, 0) == p0, "peek(0) again is the same token");
  TEST_ASSERT(isIdent(TokenStream_next(&f.ts), "a"), "next() gives a");
  TEST_ASSERT(isIdent(TokenStream_peek(&f.ts, 0), "b"), "then peek(0) is b");
  TEST_ASSERT(TokenStream_peek(&f.ts, 3)->kind == TOK_EOF, "and peek(3) the end");
  TEST_ASSERT(isIdent(TokenStream_next(&f.ts), "b"), "next() gives b");
  for (int i = 0; i != 3; ++i)
    TEST_ASSERT(TokenStream_next(&f.ts)->kind == TOK_EOF, "next() keeps giving the end");
  TEST_ASSERT(TokenStream_peek(&f.ts, 3)->kind == TOK_EOF, "and so does peek()");
  StreamFixture_done(&f);
  TEST_PASS();
}

/// peek() past the lookahead asserts.
static void test_peek_too_far(void) {
#ifndef NDEBUG
  StreamFixture f;
  StreamFixture_init(&f, NULL, "a b c d e");
  TEST_ASSERT_ABORTS_WITH(
      TokenStream_peek(&f.ts, TOKEN_STREAM_LOOKAHEAD),
      "the lookahead holds TOKEN_STREAM_LOOKAHEAD tokens",
      "peek(4) asserts");
  StreamFixture_done(&f);
#endif
  TEST_PASS();
}

/// A consumed string keeps its contents while the lookahead fills behind it.
static void test_consumed_string_survives_peek(void) {
  StreamFixture f;
  StreamFixture_init(&f, NULL, "\"x\" a b c");
  const CToken *str = TokenStream_next(&f.ts);
  TEST_ASSERT(str->kind == TOK_STRING, "next() gives the string");
  const char *data = str->u.string.data;
  TEST_ASSERT(TokenStream_peek(&f.ts, 3)->kind == TOK_EOF, "peek(3) is the end");
  TEST_ASSERT(isIdent(TokenStream_peek(&f.ts, 2), "c"), "peek(2) is c");
  TEST_ASSERT(str->kind == TOK_STRING, "the consumed token is still the string");
  TEST_ASSERT(
      str->u.string.data == data && str->u.string.length == 1 && data[0] == 'x',
      "its contents are intact");
  TEST_ASSERT(isIdent(TokenStream_next(&f.ts), "a"), "next() gives a");
  StreamFixture_done(&f);
  TEST_PASS();
}

/// A token's diagnostics are reported when it enters the lookahead, once.
static void test_converted_once(void) {
  StreamFixture f;
  StreamFixture_init(&f, NULL, "'ab' x");
  TestSourceMgr *tsm = &f.pp.tsm;
  TEST_ASSERT(TokenStream_peek(&f.ts, 0)->kind == TOK_CHAR_CONST, "peek(0) is the constant");
  TEST_ASSERT(
      TestSourceMgr_getDiagnosticCount(tsm) == 1, "its warning is reported when it is peeked");
  TokenStream_peek(&f.ts, 0);
  const CToken *tok = TokenStream_next(&f.ts);
  TEST_ASSERT(tok->kind == TOK_CHAR_CONST && tok->u.charConst.value == 24930, "next() gives it");
  TEST_ASSERT(isIdent(TokenStream_next(&f.ts), "x"), "then x");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(tsm) == 1, "the warning is reported once");
  StreamFixture_done(&f);
  TEST_PASS();
}

/// The depths count consumed openers and closers, one by one.
static void test_depth(void) {
  StreamFixture f;
  StreamFixture_init(&f, NULL, "( [ { ) ] }");
  static const int expected[6][3] = {
      {1, 0, 0},
      {1, 1, 0},
      {1, 1, 1},
      {0, 1, 1},
      {0, 0, 1},
      {0, 0, 0},
  };
  for (int i = 0; i != 6; ++i) {
    TokenStream_next(&f.ts);
    TEST_ASSERT(TokenStream_depth(&f.ts, TOK_LPAREN) == expected[i][0], "the depth of (");
    TEST_ASSERT(TokenStream_depth(&f.ts, TOK_LBRACKET) == expected[i][1], "the depth of [");
    TEST_ASSERT(TokenStream_depth(&f.ts, TOK_LBRACE) == expected[i][2], "the depth of {");
  }
  StreamFixture_done(&f);
  TEST_PASS();
}

/// Peeked tokens are not counted; an unmatched closer goes below zero; the depths can be set.
static void test_depth_peek_and_set(void) {
  StreamFixture f;
  StreamFixture_init(&f, NULL, "( ( ] ]");
  TEST_ASSERT(TokenStream_peek(&f.ts, 2)->kind == TOK_RBRACKET, "peek(2) is ]");
  TEST_ASSERT(TokenStream_depth(&f.ts, TOK_LPAREN) == 0, "peeked openers are not counted");
  TokenStream_next(&f.ts);
  TEST_ASSERT(TokenStream_depth(&f.ts, TOK_LPAREN) == 1, "a consumed opener is");
  TokenStream_next(&f.ts);
  TokenStream_next(&f.ts);
  TokenStream_next(&f.ts);
  TEST_ASSERT(TokenStream_depth(&f.ts, TOK_LBRACKET) == -2, "unmatched closers go below zero");
  TokenStream_setDepth(&f.ts, TOK_LBRACKET, 0);
  TokenStream_setDepth(&f.ts, TOK_LBRACE, 5);
  TEST_ASSERT(TokenStream_depth(&f.ts, TOK_LBRACKET) == 0, "the depth of [ is set");
  TEST_ASSERT(TokenStream_depth(&f.ts, TOK_LBRACE) == 5, "the depth of { is set");
  TEST_ASSERT(TokenStream_depth(&f.ts, TOK_LPAREN) == 2, "the depth of ( is left alone");
  StreamFixture_done(&f);
  TEST_PASS();
}

/// The braces of a pragma are never counted.
static void test_depth_pragma(void) {
  StreamFixture f;
  StreamFixture_init(&f, NULL, "_Pragma(\"vendor }\") {\n#pragma vendor ( [\n");
  TEST_ASSERT(TokenStream_next(&f.ts)->kind == TOK_LBRACE, "the pragma is dropped");
  TEST_ASSERT(TokenStream_next(&f.ts)->kind == TOK_EOF, "and so is the directive");
  TEST_ASSERT(TokenStream_depth(&f.ts, TOK_LBRACE) == 1, "the depth of { is 1");
  TEST_ASSERT(TokenStream_depth(&f.ts, TOK_LPAREN) == 0, "the depth of ( is 0");
  TEST_ASSERT(TokenStream_depth(&f.ts, TOK_LBRACKET) == 0, "the depth of [ is 0");
  StreamFixture_done(&f);
  TEST_PASS();
}

/// \param f The fixture.
/// \param range A range in one of its buffers.
/// \return the name of the buffer that holds \p range.
static const char *bufferName(StreamFixture *f, SMRange range) {
  SourceMgr *sm = PP_getSourceMgr(&f->pp.pp);
  SourceBuffer *sb = SourceMgr_getBuffer(sm, SourceMgr_findBufferContainingLoc(sm, range.start));
  return sb->filename->data;
}

/// \return true if \p range is spelled \p text, in the buffer named \p buffer.
static bool isPiece(StreamFixture *f, SMRange range, const char *text, const char *buffer) {
  return SMRange_size(range) == strlen(text) && memcmp(range.start, text, strlen(text)) == 0 &&
      strcmp(bufferName(f, range), buffer) == 0;
}

/// A string's first or last piece may come from a macro: each piece's range is where it is
/// spelled, and the token's range is that of its first piece.
static void test_concat_pieces_from_macro(void) {
  StreamFixture f;
  StreamFixture_init(&f, NULL, "#define F \"f\"\nF \"x\" ; \"x\" F\n");
  const CToken *tok = TokenStream_next(&f.ts);
  TEST_ASSERT(tok->kind == TOK_STRING && tok->u.string.pieceCount == 2, "F \"x\" is one string");
  TEST_ASSERT(
      isPiece(&f, tok->u.string.pieces[0], "\"f\"", "<macro expansion>"),
      "its first piece is the macro's");
  TEST_ASSERT(isPiece(&f, tok->u.string.pieces[1], "\"x\"", "test.c"), "its second the source's");
  TEST_ASSERT(isPiece(&f, tok->range, "\"f\"", "<macro expansion>"), "its range is the first's");
  TEST_ASSERT(
      tok->u.string.length == 2 && memcmp(tok->u.string.data, "fx", 2) == 0, "its units are fx");
  TEST_ASSERT(TokenStream_next(&f.ts)->kind == TOK_SEMI, "then ;");
  tok = TokenStream_next(&f.ts);
  TEST_ASSERT(tok->kind == TOK_STRING && tok->u.string.pieceCount == 2, "\"x\" F is one string");
  TEST_ASSERT(
      isPiece(&f, tok->u.string.pieces[0], "\"x\"", "test.c"), "its first piece the source's");
  TEST_ASSERT(
      isPiece(&f, tok->u.string.pieces[1], "\"f\"", "<macro expansion>"), "its second the macro's");
  TEST_ASSERT(
      tok->u.string.length == 2 && memcmp(tok->u.string.data, "xf", 2) == 0, "its units are xf");
  TEST_ASSERT(TokenStream_next(&f.ts)->kind == TOK_EOF, "then the end");
  StreamFixture_done(&f);
  TEST_PASS();
}

/// A piece at the end of an included file joins the first one after the #include line.
static void test_concat_across_include(void) {
  static const PPTestFile files[] = {{"inc.h", "\"a\"\n", 0, false, false, NULL}};
  StreamFixture f;
  StreamFixture_initWithFiles(&f, NULL, files, 1, true, "#include \"inc.h\"\n\"b\"\n");
  const CToken *tok = TokenStream_next(&f.ts);
  TEST_ASSERT(tok->kind == TOK_STRING && tok->u.string.pieceCount == 2, "one string");
  TEST_ASSERT(isPiece(&f, tok->u.string.pieces[0], "\"a\"", "inc.h"), "its first piece in inc.h");
  TEST_ASSERT(isPiece(&f, tok->u.string.pieces[1], "\"b\"", "test.c"), "its second in test.c");
  TEST_ASSERT(
      tok->u.string.length == 2 && memcmp(tok->u.string.data, "ab", 2) == 0, "its units are ab");
  TEST_ASSERT(TokenStream_next(&f.ts)->kind == TOK_EOF, "then the end");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.pp.tsm) == 0, "nothing is reported");
  StreamFixture_done(&f);
  TEST_PASS();
}

/// The braces of an ignored pragma between two pieces are not counted.
static void test_concat_pragma_depth(void) {
  StreamFixture f;
  StreamFixture_init(&f, NULL, "\"a\" _Pragma(\"vendor }\") \"b\"");
  const CToken *tok = TokenStream_next(&f.ts);
  TEST_ASSERT(tok->kind == TOK_STRING && tok->u.string.pieceCount == 2, "one string");
  TEST_ASSERT(TokenStream_depth(&f.ts, TOK_LBRACE) == 0, "the depth of { is unchanged");
  TEST_ASSERT(TokenStream_next(&f.ts)->kind == TOK_EOF, "then the end");
  TEST_ASSERT(TokenStream_depth(&f.ts, TOK_LBRACE) == 0, "and still unchanged");
  StreamFixture_done(&f);
  TEST_PASS();
}

/// A joined string peeked, then consumed, is the same token with the same units.
static void test_concat_peek_then_next(void) {
  StreamFixture f;
  StreamFixture_init(&f, NULL, "\"a\" \"b\" x");
  const CToken *peeked = TokenStream_peek(&f.ts, 0);
  TEST_ASSERT(
      peeked->kind == TOK_STRING && peeked->u.string.pieceCount == 2, "peek(0): one string");
  TEST_ASSERT(isIdent(TokenStream_peek(&f.ts, 1), "x"), "peek(1) is x");
  const char *data = peeked->u.string.data;
  const CToken *tok = TokenStream_next(&f.ts);
  TEST_ASSERT(tok == peeked, "next() gives the same token");
  TEST_ASSERT(
      tok->u.string.data == data && tok->u.string.length == 2 && memcmp(data, "ab", 2) == 0,
      "with the same units");
  TEST_ASSERT(isIdent(TokenStream_next(&f.ts), "x"), "then x");
  StreamFixture_done(&f);
  TEST_PASS();
}

/// \return true if \p tok is a string of the ordinary characters \p text.
static bool isString(const CToken *tok, const char *text) {
  return tok->kind == TOK_STRING && tok->u.string.length == strlen(text) &&
      memcmp(tok->u.string.data, text, strlen(text)) == 0;
}

/// Two strings in the lookahead at once keep their contents, there and after being consumed.
///
/// \param src The source: a string, `;`, a string, `;`.
/// \param first The characters of the first string.
/// \param second The characters of the second string.
static void checkStringsInLookahead(const char *src, const char *first, const char *second) {
  StreamFixture f;
  StreamFixture_init(&f, NULL, src);
  const CToken *s1 = TokenStream_peek(&f.ts, 0);
  TEST_ASSERT(TokenStream_peek(&f.ts, 1)->kind == TOK_SEMI, "peek(1) is ;");
  const CToken *s2 = TokenStream_peek(&f.ts, 2);
  TEST_ASSERT(TokenStream_peek(&f.ts, 3)->kind == TOK_SEMI, "peek(3) is ;");
  TEST_ASSERT(isString(s1, first) && isString(s2, second), "both strings are intact");
  TEST_ASSERT(TokenStream_next(&f.ts) == s1 && isString(s1, first), "the first is consumed");
  TEST_ASSERT(isString(s2, second), "the second is intact");
  TEST_ASSERT(TokenStream_next(&f.ts)->kind == TOK_SEMI && isString(s2, second), "after ;");
  TEST_ASSERT(TokenStream_next(&f.ts) == s2 && isString(s2, second), "the second is consumed");
  TEST_ASSERT(TokenStream_next(&f.ts)->kind == TOK_SEMI, "then ;");
  TEST_ASSERT(TokenStream_next(&f.ts)->kind == TOK_EOF, "then the end");
  StreamFixture_done(&f);
}

/// Two strings, of one piece and of two, in the lookahead at once.
static void test_concat_strings_in_lookahead(void) {
  checkStringsInLookahead("\"a\"; \"b\";", "a", "b");
  checkStringsInLookahead("\"a\" \"c\"; \"b\" \"d\";", "ac", "bd");
  TEST_PASS();
}

/// The lookahead stops at a #pragma pack: nothing after it is read or reported until it is
/// consumed.
static void test_pragma_pack_stops_peek(void) {
  StreamFixture f;
  StreamFixture_init(&f, NULL, "#pragma pack(1)\n'ab' x\n");
  TestSourceMgr *tsm = &f.pp.tsm;
  const CToken *pack = TokenStream_peek(&f.ts, 0);
  TEST_ASSERT(pack->kind == CTOK_PRAGMA_PACK, "peek(0) is the pack token");
  TEST_ASSERT(TokenStream_peek(&f.ts, 1) == pack, "peek(1) is the pack token too");
  TEST_ASSERT(TokenStream_peek(&f.ts, 3) == pack, "and so is peek(3)");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(tsm) == 0, "the constant is not converted yet");
  TEST_ASSERT(TokenStream_next(&f.ts) == pack, "next() gives the pack token");
  TEST_ASSERT(
      pack->u.pragmaPack.action == PRAGMA_PACK_SET && pack->u.pragmaPack.value == 1, "pack(1)");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(tsm) == 0, "nothing reported when it is consumed");
  TEST_ASSERT(TokenStream_peek(&f.ts, 1)->kind == TOK_IDENT, "then peek(1) is x");
  TEST_ASSERT(
      TestSourceMgr_getDiagnosticCount(tsm) == 1, "the multi-character warning is reported now");
  TEST_ASSERT(TokenStream_next(&f.ts)->kind == TOK_CHAR_CONST, "next() gives the constant");
  StreamFixture_done(&f);

  // The pack token ends a string: the token after the string is the pack token, then nothing.
  StreamFixture_init(&f, NULL, "\"a\" _Pragma(\"pack(2)\") 'ab'");
  TEST_ASSERT(TokenStream_peek(&f.ts, 0)->kind == TOK_STRING, "peek(0) is the string");
  pack = TokenStream_peek(&f.ts, 1);
  TEST_ASSERT(pack->kind == CTOK_PRAGMA_PACK, "peek(1) is the pack token");
  TEST_ASSERT(TokenStream_peek(&f.ts, 3) == pack, "peek(3) is the pack token");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(tsm) == 0, "the constant is not converted yet");
  StreamFixture_done(&f);
  TEST_PASS();
}

/// The braces of a pragma run between two consumed braces are never counted.
static void test_pragma_braces_one_by_one(void) {
  StreamFixture f;
  StreamFixture_init(&f, NULL, "{ _Pragma(\"vendor }\") }");
  TEST_ASSERT(TokenStream_next(&f.ts)->kind == TOK_LBRACE, "{");
  TEST_ASSERT(TokenStream_depth(&f.ts, TOK_LBRACE) == 1, "the depth is 1 after {");
  TEST_ASSERT(TokenStream_next(&f.ts)->kind == TOK_RBRACE, "then } (no token for the pragma)");
  TEST_ASSERT(TokenStream_depth(&f.ts, TOK_LBRACE) == 0, "the depth is 0 after }");
  TEST_ASSERT(TokenStream_next(&f.ts)->kind == TOK_EOF, "then the end");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.pp.tsm) == 0, "nothing is reported");
  StreamFixture_done(&f);
  TEST_PASS();
}

/// #pragma once in an included file is consumed by the preprocessor: nothing of it reaches the
/// stream.
static void test_pragma_once_in_header(void) {
  static const PPTestFile files[] = {{"o.h", "#pragma once\no\n", 0, false, false, NULL}};
  StreamFixture f;
  StreamFixture_initWithFiles(&f, NULL, files, 1, true, "#include \"o.h\"\n#include \"o.h\"\nx\n");
  const CToken *tok = TokenStream_next(&f.ts);
  TEST_ASSERT(isIdent(tok, "o"), "the header's token");
  TEST_ASSERT(isIdent(TokenStream_next(&f.ts), "x"), "then x: the header is not read again");
  TEST_ASSERT(TokenStream_next(&f.ts)->kind == TOK_EOF, "then the end");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.pp.tsm) == 0, "nothing is reported");
  StreamFixture_done(&f);
  TEST_PASS();
}

/// Without TokenStream_registerPragmas() the operand of #pragma pack is taken as written.
static void test_pragma_pack_unexpanded(void) {
  StreamFixture f;
  StreamFixture_initWithFiles(
      &f, NULL, NULL, 0, false, "#define N 1\n#pragma pack(N)\n#pragma pack(push, N)\n");
  const CToken *tok = TokenStream_next(&f.ts);
  TEST_ASSERT(
      tok->kind == CTOK_PRAGMA_PACK && tok->u.pragmaPack.action == PRAGMA_PACK_PUSH &&
          !tok->u.pragmaPack.hasValue && tok->u.pragmaPack.ident &&
          strcmp(tok->u.pragmaPack.ident->name->data, "N") == 0,
      "pack(push, N) pushes with the identifier N");
  TEST_ASSERT(TokenStream_next(&f.ts)->kind == TOK_EOF, "then the end");
  StringBuffer diags;
  StringBuffer_init(&diags);
  PPFixture_describeDiags(&f.pp, false, &diags);
  TEST_ASSERT(
      strcmp(diags.data, "warning 2:14 unknown action for '#pragma pack' - ignored") == 0,
      "N is an unknown action in pack(N)");
  StringBuffer_done(&diags);
  StreamFixture_done(&f);
  TEST_PASS();
}

/// A token that a new-line separates from the one before it starts its line, the first one too;
/// so does the token after a string whose pieces span lines, and a macro's expansion only where
/// the macro is written.
static void test_line_start(void) {
  StreamFixture f;
  StreamFixture_init(&f, NULL, "#define M a b\na b\n\"x\"\n\"y\" c\nd M\n,");
  static const bool expected[] = {true, false, true, false, true, false, false, true};
  for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i) {
    const CToken *tok = TokenStream_next(&f.ts);
    TEST_ASSERT(
        ((tok->flags & CTOKEN_FLAG_LINE_START) != 0) == expected[i], "the token starts its line");
  }
  TEST_ASSERT(TokenStream_next(&f.ts)->kind == TOK_EOF, "then the end");
  StreamFixture_done(&f);
  TEST_PASS();
}

/// Whether a run of a pragma Clang takes as a declaration was consumed: each such pragma, alone,
/// sets it once the stream has read past it; `pack`, other pragmas and a run of one word that
/// only starts like such a pragma do not.
static void test_declaration_pragma(void) {
  static const struct {
    const char *source;
    bool expected;
  } cases[] = {
      {"#pragma weak f\n", true},
      {"#pragma redefine_extname a b\n", true},
      {"#pragma unused(x)\n", true},
      {"#pragma float_control(push)\n", true},
      {"#pragma GCC visibility push(default)\n", true},
      {"#pragma clang fp contract(fast)\n", true},
      {"#pragma clang attribute pop\n", true},
      {"#pragma STDC FP_CONTRACT ON\n", true},
      {"#pragma STDC FENV_ACCESS ON\n", true},
      {"#pragma STDC FENV_ROUND FE_UPWARD\n", true},
      {"_Pragma(\"STDC CX_LIMITED_RANGE ON\")\n", true},
      {"#pragma pack(1)\n", false},
      {"#pragma GCC diagnostic ignored \"-Wall\"\n", false},
      {"#pragma GCC\n", false},
      {"#pragma STDC\n", false},
      {"#pragma STDC FOO\n", false},
      {"#pragma clang diagnostic push\n", false},
      {"#pragma\n", false},
      {"weak f;\n", false},
  };
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
    StreamFixture f;
    StreamFixture_init(&f, NULL, cases[i].source);
    TEST_ASSERT(!TokenStream_sawDeclarationPragma(&f.ts), "nothing is seen before the start");
    while (TokenStream_next(&f.ts)->kind != TOK_EOF) {
    }
    TEST_ASSERT(
        TokenStream_sawDeclarationPragma(&f.ts) == cases[i].expected,
        "the run is a declaration pragma or not");
    StreamFixture_done(&f);
  }
  TEST_PASS();
}

/// The tokens right after a macro that expands to nothing, whichever of them the lookahead has.
static void test_after_empty_macro(void) {
  static const struct {
    const char *src;
    /// For each token whether it is marked: `y` or `n`.
    const char *marks;
  } cases[] = {
      {"a E b E E c E\n\n d", "nyyy"},
      {"E a E", "y"},
      {"E ID(a) b", "nn"},
      {"ID(E a) ID(a E) b", "nnn"},
      {"ID() a ID(E) b TWO c", "yyn"},
      // The name of a function-like macro that is not invoked, which is not marked: the token after
      // it is read before it is returned.
      {"E ID a ID E b", "nnny"},
      {"a ID E E b E ID c", "nnynn"},
      {"E \"a\" E \"b\" E c", "yy"},
      {"E 1 E 'a' E int", "yyy"},
      {"E\n#define X\n a", "n"},
      {"E\n#pragma pack(1)\n a", "nn"},
      {"E\n#include \"empty.h\"\n a", "n"},
      {"\n#include \"macro.h\"\n a", "y"},
  };
  static const PPTestFile files[] = {
      {"empty.h", "\n", 0, false, false, NULL},
      {"macro.h", "E\n", 0, false, false, NULL},
  };
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
    for (unsigned ahead = 0; ahead < TOKEN_STREAM_LOOKAHEAD; ++ahead) {
      StringBuffer src;
      StringBuffer_init(&src);
      StringBuffer_append(&src, "#define E\n#define ID(x) x\n#define TWO E E\n");
      StringBuffer_append(&src, cases[i].src);
      StreamFixture f;
      StreamFixture_initWithFiles(&f, NULL, files, 2, true, src.data);
      char marks[16];
      size_t count = 0;
      for (;;) {
        if (TokenStream_peek(&f.ts, 0)->kind != CTOK_PRAGMA_PACK)
          TokenStream_peek(&f.ts, ahead);
        const CToken *tok = TokenStream_next(&f.ts);
        if (tok->kind == TOK_EOF)
          break;
        TEST_ASSERT(count + 1 < sizeof(marks), "few tokens");
        marks[count++] = tok->flags & CTOKEN_FLAG_AFTER_EMPTY_MACRO ? 'y' : 'n';
      }
      marks[count] = 0;
      if (strcmp(marks, cases[i].marks) != 0)
        printf("  %s: %s, not %s (%u)\n", cases[i].src, marks, cases[i].marks, ahead);
      TEST_ASSERT(strcmp(marks, cases[i].marks) == 0, "the marked tokens");
      StreamFixture_done(&f);
      StringBuffer_done(&src);
    }
  }
  TEST_PASS();
}

int test_token_stream_api_main(void) {
  printf("Running token stream interface tests...\n");
  PPFixture_runIsolated(test_peek, "lookahead");
  PPFixture_runIsolated(test_peek_too_far, "peek past the lookahead");
  PPFixture_runIsolated(test_consumed_string_survives_peek, "a consumed string and peek");
  PPFixture_runIsolated(test_converted_once, "converted once");
  PPFixture_runIsolated(test_depth, "the depths");
  PPFixture_runIsolated(test_depth_peek_and_set, "the depths: peek and set");
  PPFixture_runIsolated(test_depth_pragma, "the depths: pragmas");
  PPFixture_runIsolated(test_concat_pieces_from_macro, "string pieces from a macro");
  PPFixture_runIsolated(test_concat_across_include, "string pieces in two files");
  PPFixture_runIsolated(test_concat_pragma_depth, "a pragma between string pieces");
  PPFixture_runIsolated(test_concat_peek_then_next, "a joined string peeked, then consumed");
  PPFixture_runIsolated(test_concat_strings_in_lookahead, "two joined strings in the lookahead");
  PPFixture_runIsolated(test_pragma_pack_stops_peek, "the lookahead stops at #pragma pack");
  PPFixture_runIsolated(test_pragma_braces_one_by_one, "the braces of a pragma run");
  PPFixture_runIsolated(test_pragma_once_in_header, "#pragma once in a header");
  PPFixture_runIsolated(test_pragma_pack_unexpanded, "#pragma pack not expanded");
  PPFixture_runIsolated(test_line_start, "the first token of a line");
  PPFixture_runIsolated(test_declaration_pragma, "the pragmas taken as declarations");
  PPFixture_runIsolated(test_after_empty_macro, "tokens after an empty macro");
  printf("All token stream interface tests passed!\n");
  return 0;
}
