/// \file test_pplex.c
/// Tests for the PPLex module.
///
/// Every test function runs in a forked child with a timeout (see runIsolated()), because
/// several of the bugs these tests guard against made the lexer loop forever or abort.

#include "PPLex.h"
#include "StringBuffer.h"
#include "TestSourceMgr.h"
#include "test_common.h"
#include "xmalloc.h"

#include <string.h>

/// Seconds a test function may run before it counts as hanging.
#define PPLEX_TEST_TIMEOUT 5

/// A lexer over a test buffer.
typedef struct LexFixture {
  /// Captures the diagnostics.
  TestSourceMgr tsm;
  /// Allocator for the identifier table and the continuation buffers.
  BumpAlloc alloc;
  /// Identifier table.
  StringTable idents;
  /// The test buffer (owned by the SourceMgr).
  SourceBuffer *sb;
  /// The lexer, started on the test buffer.
  PPLex lex;
} LexFixture;

/// Add a buffer named \p name holding \p len bytes of \p src, which may contain NUL characters,
/// to the SourceMgr of \p f.
///
/// \return the buffer (owned by the SourceMgr).
static SourceBuffer *addBuffer(LexFixture *f, const char *name, const char *src, size_t len) {
  char *data = xmalloc(len + 1);
  memcpy(data, src, len);
  data[len] = '\0';
  BufferZ bufZ;
  BufferZ_init(&bufZ, data, data + len, BufferZ_standardMallocDestructor, NULL);
  SourceBuffer *sb = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(
      sb, &bufZ, StringTable_getString(&f->tsm.st, StringRef_fromCString(name)), NULL);
  SourceMgr_addBuffer(&f->tsm.sm, sb);
  return sb;
}

/// Initialize \p f with a lexer started on a buffer named "test.c" holding \p len bytes of
/// \p src, which may contain NUL characters.
static void Fixture_initLen(LexFixture *f, const char *src, size_t len) {
  TestSourceMgr_init(&f->tsm);
  BumpAlloc_init(&f->alloc, 4096, 65536, 16384);
  StringTable_init(&f->idents, &f->alloc);

  f->sb = addBuffer(f, "test.c", src, len);

  PPLex_init(&f->lex, &f->alloc, &f->tsm.sm, &f->idents);
  PPLex_startBuffer(&f->lex, f->sb);
}

/// Initialize \p f with a lexer started on the NUL-terminated \p src.
static void Fixture_init(LexFixture *f, const char *src) {
  Fixture_initLen(f, src, strlen(src));
}

/// Release everything in \p f.
static void Fixture_done(LexFixture *f) {
  PPLex_stopBuffer(&f->lex);
  PPLex_done(&f->lex);
  StringTable_done(&f->idents);
  BumpAlloc_done(&f->alloc);
  TestSourceMgr_done(&f->tsm);
}

/// \param f The fixture.
/// \param tok A token of the lexer of \p f.
/// \return the offset of the token from the start of the test buffer: a token in a continuation
///     buffer is placed at the offset of the start of that buffer.
static size_t tokenOffset(const LexFixture *f, const Token *tok) {
  BufferID id = SourceMgr_findBufferContainingLoc(&f->tsm.sm, tok->range.start);
  const SourceBuffer *sb = SourceMgr_getBuffer(&f->tsm.sm, id);
  const char *start = BufferZ_getStart(&sb->buffer);
  SMLoc base = SourceBuffer_getBaseLocation(sb);
  return (size_t)((base ? base : start) - BufferZ_getStart(&f->sb->buffer)) +
      (size_t)(tok->range.start - start);
}

/// Append a description of the current token to \p out: "_" for white space, "$" for a
/// new-line, otherwise KIND(text), followed by the flags: E (error), X (escape), F (floating) and,
/// if \p f is not NULL, "@" and the offset of the token in the test buffer of \p f.
///
/// \param tok The token.
/// \param f The fixture whose lexer made the token, or NULL for no offset.
/// \param out Receives the description (appended).
static void describeToken(const Token *tok, const LexFixture *f, StringBuffer *out) {
  if (tok->kind == TOK_WHITESPACE) {
    StringBuffer_append(out, "_");
  } else if (tok->kind == TOK_EOL) {
    StringBuffer_append(out, "$");
  } else {
    StringBuffer_append(out, TokenKind_str(tok->kind));
    StringBuffer_pushBack(out, '(');
    StringBuffer_appendSequence(out, tok->range.start, tok->range.end);
    StringBuffer_pushBack(out, ')');
  }
  if (tok->flags & TOKEN_FLAG_ERROR)
    StringBuffer_pushBack(out, 'E');
  if (tok->flags & TOKEN_FLAG_HAS_ESCAPE)
    StringBuffer_pushBack(out, 'X');
  if (tok->flags & TOKEN_FLAG_FLOATING)
    StringBuffer_pushBack(out, 'F');
  if (f) {
    char offset[32];
    snprintf(offset, sizeof offset, "@%zu", tokenOffset(f, tok));
    StringBuffer_append(out, offset);
  }
}

/// Lex the rest of the buffer and describe the tokens before TOK_EOF, separated by spaces.
///
/// \param f The fixture.
/// \param withOffsets Whether the descriptions have the offset of the token in the buffer.
/// \param out Receives the description (appended).
static void lexRest(LexFixture *f, bool withOffsets, StringBuffer *out) {
  for (;;) {
    PPLex_next(&f->lex);
    if (f->lex.tok.kind == TOK_EOF)
      break;
    if (out->length)
      StringBuffer_pushBack(out, ' ');
    describeToken(&f->lex.tok, withOffsets ? f : NULL, out);
  }
  // EOF is sticky.
  PPLex_next(&f->lex);
  TEST_ASSERT(f->lex.tok.kind == TOK_EOF, "EOF must repeat");
}

/// Expands to a string literal and its length (without the terminating NUL), for literals with
/// embedded NUL characters.
#define LIT(s) (s), sizeof(s) - 1

/// Check that \p len bytes of \p src lex to the \p expectedLen bytes of \p expected (see
/// describeToken()) with exactly \p errors errors and \p warnings warnings.
static void checkLexLen(
    const char *src,
    size_t len,
    const char *expected,
    size_t expectedLen,
    unsigned errors,
    unsigned warnings) {
  LexFixture f;
  Fixture_initLen(&f, src, len);
  StringBuffer out;
  StringBuffer_init(&out);
  lexRest(&f, false, &out);
  if (out.length != expectedLen || memcmp(out.data, expected, expectedLen) != 0) {
    printf("  source:   '%s'\n  expected: '%s'\n  actual:   '%s'\n", src, expected, out.data);
    TEST_FAIL("unexpected tokens");
  }
  if (!TestSourceMgr_hasExactlyNErrors(&f.tsm, errors) ||
      !TestSourceMgr_hasExactlyNWarnings(&f.tsm, warnings)) {
    printf("  source: '%s'\n", src);
    TestSourceMgr_dumpDiagnostics(&f.tsm);
    TEST_FAIL("unexpected number of diagnostics");
  }
  StringBuffer_done(&out);
  Fixture_done(&f);
}

/// Check that the NUL-terminated \p src lexes to \p expected without diagnostics.
static void checkLex(const char *src, const char *expected) {
  checkLexLen(src, strlen(src), expected, strlen(expected), 0, 0);
}

/// Check that the NUL-terminated \p src lexes to \p expected with \p errors errors.
static void checkLexErrors(const char *src, const char *expected, unsigned errors) {
  checkLexLen(src, strlen(src), expected, strlen(expected), errors, 0);
}

/// Lex the next token of \p f and check its kind, text and location.
static void
expectToken(LexFixture *f, TokenKind kind, const char *text, unsigned line, unsigned column) {
  PPLex_next(&f->lex);
  const Token *tok = &f->lex.tok;
  if (tok->kind != kind || SMRange_size(tok->range) != strlen(text) ||
      memcmp(tok->range.start, text, strlen(text)) != 0) {
    printf(
        "  expected %s '%s', got %s '%.*s'\n",
        TokenKind_str(kind),
        text,
        TokenKind_str(tok->kind),
        (int)SMRange_size(tok->range),
        tok->range.start);
    TEST_FAIL("unexpected token");
  }
  SourceBufferLineInfo info;
  TEST_ASSERT(SourceMgr_getLineInfo(&f->tsm.sm, tok->range.start, &info), "token must be located");
  unsigned actualColumn = (unsigned)(info.loc - info.lineContents.data) + 1;
  if (info.logicalLineNo != line || actualColumn != column) {
    printf(
        "  '%s': expected %u:%u, got %zu:%u\n",
        text,
        line,
        column,
        info.logicalLineNo,
        actualColumn);
    TEST_FAIL("unexpected token location");
  }
}

/// Run \p fn in a forked child that must exit successfully within PPLEX_TEST_TIMEOUT seconds.
static void runIsolated(void (*fn)(void), const char *name) {
  printf("Testing %s...\n", name);
  fflush(stdout);
  pid_t pid = fork();
  TEST_ASSERT(pid >= 0, "fork should succeed");
  if (pid == 0) {
    alarm(PPLEX_TEST_TIMEOUT);
    fn();
    fflush(stdout);
    _exit(0);
  }
  int status;
  TEST_ASSERT(waitpid(pid, &status, 0) == pid, "waitpid failed");
  if (WIFSIGNALED(status) && WTERMSIG(status) == SIGALRM) {
    printf("  %s: timed out (infinite loop?)\n", name);
    TEST_FAIL("test timed out");
  }
  if (WIFSIGNALED(status)) {
    printf("  %s: killed by signal %d\n", name, WTERMSIG(status));
    TEST_FAIL("test crashed");
  }
  TEST_ASSERT(WIFEXITED(status) && WEXITSTATUS(status) == 0, "test failed");
}

/// Punctuators, digraphs and maximal munch.
static void test_punctuators(void) {
  checkLex(
      "[](){}.->++--&*+-~!/%<<>><><=>===!=^|&&||?:;...",
      "LBRACKET([) RBRACKET(]) LPAREN(() RPAREN()) LBRACE({) RBRACE(}) DOT(.) ARROW(->) "
      "PLUSPLUS(++) MINUSMINUS(--) AMP(&) STAR(*) PLUS(+) MINUS(-) TILDE(~) BANG(!) DIV(/) "
      "PERCENT(%) LTLT(<<) GTGT(>>) LT(<) GT(>) LTEQ(<=) GTEQ(>=) EQEQ(==) BANGEQ(!=) CARET(^) "
      "PIPE(|) "
      "AMPAMP(&&) PIPEPIPE(||) QUESTION(?) COLON(:) SEMI(;) DOTDOTDOT(...)");
  checkLex(
      "= *= /= %= += -= <<= >>= &= ^= |= , # ## <=",
      "EQ(=) _ STAREQ(*=) _ DIVEQ(/=) _ PERCENTEQ(%=) _ PLUSEQ(+=) _ MINUSEQ(-=) _ LTLTEQ(<<=) _ "
      "GTGTEQ(>>=) _ AMPEQ(&=) _ CARETEQ(^=) _ PIPEEQ(|=) _ COMMA(,) _ POUND(#) _ POUNDPOUND(##) "
      "_ LTEQ(<=)");
  checkLex(
      "<: :> <% %> %: %:%: %:%",
      "LBRACKET(<:) _ RBRACKET(:>) _ LBRACE(<%) _ RBRACE(%>) _ POUND(%:) _ POUNDPOUND(%:%:) _ "
      "POUND(%:) PERCENT(%)");
  checkLex("a+++++b ..", "IDENT(a) PLUSPLUS(++) PLUSPLUS(++) PLUS(+) IDENT(b) _ DOT(.) DOT(.)");
  // Trigraphs are not supported.
  checkLex("?\?=", "QUESTION(?) QUESTION(?) EQ(=)");
}

/// Identifiers, character constants and string literals.
static void test_identifiers_and_literals(void) {
  checkLex("_a1 a_b Z9 L Lx", "IDENT(_a1) _ IDENT(a_b) _ IDENT(Z9) _ IDENT(L) _ IDENT(Lx)");
  checkLex(
      "'a' L'b' \"s\" L\"t\" xL'c'",
      "CHAR_CONST('a') _ CHAR_CONST(L'b') _ STRING(\"s\") _ STRING(L\"t\") _ IDENT(xL) "
      "CHAR_CONST('c')");
  checkLex("'\\'' \"a\\\"b\"", "CHAR_CONST('\\'')X _ STRING(\"a\\\"b\")X");

  // The identifier is interned.
  LexFixture f;
  Fixture_init(&f, "abc abc");
  PPLex_next(&f.lex);
  UniqString *first = f.lex.tok.u.ident;
  TEST_ASSERT(first != NULL && strcmp(first->data, "abc") == 0, "identifier must be interned");
  PPLex_next(&f.lex);
  TEST_ASSERT(f.lex.tok.u.ident == NULL, "white space has no identifier");
  PPLex_next(&f.lex);
  TEST_ASSERT(f.lex.tok.u.ident == first, "same identifier, same UniqString");
  Fixture_done(&f);
}

/// Lexical errors in literals.
static void test_literal_errors(void) {
  checkLexErrors("''x", "CHAR_CONST('')E IDENT(x)", 1);
  checkLexErrors("\"abc\nx", "STRING(\"abc)E $ IDENT(x)", 1);
  checkLexErrors("'a", "CHAR_CONST('a)E", 1);
  // Splicing removes one backslash-new-line, which can leave a backslash at the end of a line.
  checkLexErrors("\"a\\\\\n\nx", "STRING(\"a\\)EX $ IDENT(x)", 1);
  checkLexErrors("'\\\\\n\nx", "CHAR_CONST('\\)EX $ IDENT(x)", 1);
  // A backslash at the end of the buffer is a splice, not an escape.
  checkLexErrors("\"a\\", "STRING(\"a)E $", 1);

  // An unterminated literal ends before the CR of a CR LF, which is white space; a CR that is
  // not followed by a new-line is part of the token.
  checkLexErrors("'abc\r\nx", "CHAR_CONST('abc)E _ $ IDENT(x)", 1);
  checkLexErrors("\"abc\r\nx", "STRING(\"abc)E _ $ IDENT(x)", 1);
  checkLexErrors("\"a\rb\nx", "STRING(\"a\rb)E $ IDENT(x)", 1);
  // In a continuation buffer, a CR before its final new-line is a lone CR of the last line's
  // contents, not a line ending: it stays in the token.
  checkLexErrors("'a\\\n\r", "CHAR_CONST('a\r)E $", 1);
  checkLexErrors("\"a\\\n\r", "STRING(\"a\r)E $", 1);
  checkLexErrors("'a\\\r\n\r\r\nx", "CHAR_CONST('a\r)E $ IDENT(x)", 1);
  checkLexErrors("\"a\\\r\n\r\r\nx", "STRING(\"a\r)E $ IDENT(x)", 1);
  // The diagnostic is at the CR (column 5 also when it was at the new-line, which is past the
  // end of the line's contents), so check its offset.
  LexFixture f;
  Fixture_init(&f, "'abc\r\n\"abc\r\n");
  StringBuffer out;
  StringBuffer_init(&out);
  lexRest(&f, false, &out);
  const char *base = BufferZ_getStart(&f.sb->buffer);
  const CapturedDiagnostic *d0 = TestSourceMgr_getDiagnostic(&f.tsm, 0);
  const CapturedDiagnostic *d1 = TestSourceMgr_getDiagnostic(&f.tsm, 1);
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 2, "two diagnostics");
  TEST_ASSERT(
      d0->primaryLoc == base + 4 && strcmp(d0->message, "unterminated character constant") == 0,
      "the character constant is reported at its CR");
  TEST_ASSERT(
      d1->primaryLoc == base + 10 && strcmp(d1->message, "unterminated string literal") == 0,
      "the string literal is reported at its CR");
  StringBuffer_done(&out);
  Fixture_done(&f);
}

/// Check that the NUL-terminated \p src has exactly one diagnostic, the error \p message at
/// \p offset bytes from its start.
static void checkErrorAtOffset(const char *src, size_t offset, const char *message) {
  LexFixture f;
  Fixture_init(&f, src);
  StringBuffer out;
  StringBuffer_init(&out);
  lexRest(&f, false, &out);
  const char *base = BufferZ_getStart(&f.sb->buffer);
  const CapturedDiagnostic *d = TestSourceMgr_getDiagnostic(&f.tsm, 0);
  if (TestSourceMgr_getDiagnosticCount(&f.tsm) != 1 || d->primaryLoc != base + offset ||
      strcmp(d->message, message) != 0) {
    printf("  source: '%s'\n", src);
    TestSourceMgr_dumpDiagnostics(&f.tsm);
    TEST_FAIL("unexpected diagnostic");
  }
  StringBuffer_done(&out);
  Fixture_done(&f);
}

/// The encoding prefixes of C11: a prefix immediately followed by a quote is part of the literal;
/// anything else is an identifier followed by whatever follows it.
static void test_prefixed_literals(void) {
  checkLex(
      "u8\"a\" u\"b\" U\"c\" L\"d\"",
      "STRING(u8\"a\") _ STRING(u\"b\") _ STRING(U\"c\") _ STRING(L\"d\")");
  checkLex("u'a' U'b' L'c'", "CHAR_CONST(u'a') _ CHAR_CONST(U'b') _ CHAR_CONST(L'c')");
  // C11 has no u8 character constant.
  checkLex("u8'a'", "IDENT(u8) CHAR_CONST('a')");
  checkLex("u \"a\"", "IDENT(u) _ STRING(\"a\")");
  checkLex("U8\"a\"", "IDENT(U8) STRING(\"a\")");
  checkLex("l\"a\"", "IDENT(l) STRING(\"a\")");
  checkLex("uu\"a\"", "IDENT(uu) STRING(\"a\")");
  checkLex("Lu\"a\"", "IDENT(Lu) STRING(\"a\")");
  checkLex("u8x\"a\"", "IDENT(u8x) STRING(\"a\")");
  checkLex("u8 'a'", "IDENT(u8) _ CHAR_CONST('a')");
  // A prefix at the end of the buffer, and before a splice.
  checkLex("u", "IDENT(u)");
  checkLex("U", "IDENT(U)");
  checkLex("u8", "IDENT(u8)");
  checkLex("u\\\n\"x\"", "STRING(u\"x\") $");
  checkLex("u8\\\n\"x\"", "STRING(u8\"x\") $");
  checkLex("U\\\n'x'", "CHAR_CONST(U'x') $");
  // The flags are those of the unprefixed literal.
  checkLex(
      "u8\"\\n\" u'\\'' U\"a\\\"b\"",
      "STRING(u8\"\\n\")X _ CHAR_CONST(u'\\'')X _ STRING(U\"a\\\"b\")X");
  checkLexErrors("u''x", "CHAR_CONST(u'')E IDENT(x)", 1);
  checkLexErrors("L\"abc\nx", "STRING(L\"abc)E $ IDENT(x)", 1);
  checkLexErrors("u8\"abc\nx", "STRING(u8\"abc)E $ IDENT(x)", 1);
  checkLexErrors("U'a\nx", "CHAR_CONST(U'a)E $ IDENT(x)", 1);
  // The errors are at the same place relative to the quote as for the unprefixed literal.
  checkErrorAtOffset("\"abc\n", 4, "unterminated string literal");
  checkErrorAtOffset("L\"abc\n", 5, "unterminated string literal");
  checkErrorAtOffset("u8\"abc\n", 6, "unterminated string literal");
  checkErrorAtOffset("u'a\n", 3, "unterminated character constant");
  // Reported at the start of the token, as Clang does.
  checkErrorAtOffset("U''", 0, "empty character constant");
  checkErrorAtOffset("''", 0, "empty character constant");
}

/// pp-numbers: the sign after an exponent letter, '_', and the FLOATING flag.
static void test_pp_numbers(void) {
  // The sign is only taken right after the exponent letter, and nothing after it is swallowed.
  checkLex("1e;", "NUMBER(1e)F SEMI(;)");
  checkLex(
      "1e+5 1E-5 1e+ 0x1p-3 0x1P+3f",
      "NUMBER(1e+5)F _ NUMBER(1E-5)F _ NUMBER(1e+)F _ "
      "NUMBER(0x1p-3)F _ NUMBER(0x1P+3f)F");
  checkLex("1+2 1.e", "NUMBER(1) PLUS(+) NUMBER(2) _ NUMBER(1.e)F");
  // A pp-number may contain any identifier character, including '_', and '.'.
  checkLex(
      "1_000 0x_ 1..2 08 1ULL",
      "NUMBER(1_000) _ NUMBER(0x_) _ NUMBER(1..2)F _ NUMBER(08) _ "
      "NUMBER(1ULL)");
  // In a hex number 'e' is a digit, not an exponent (but e+ still continues a pp-number).
  checkLex(
      "0xbeef 0xef 0x1e5 0XE 0xe+1",
      "NUMBER(0xbeef) _ NUMBER(0xef) _ NUMBER(0x1e5) _ "
      "NUMBER(0XE) _ NUMBER(0xe+1)");
  checkLex(
      "0x1.8p1 0x.8 1.5 .5 1e5",
      "NUMBER(0x1.8p1)F _ NUMBER(0x.8)F _ NUMBER(1.5)F _ "
      "NUMBER(.5)F _ NUMBER(1e5)F");
  // A number at the very end of the buffer must not read past it.
  checkLex("0xe", "NUMBER(0xe)");
  checkLex("1e", "NUMBER(1e)F");
  checkLex("1p", "NUMBER(1p)");
}

/// White space and comments form a single token.
static void test_whitespace(void) {
  checkLex("a \t\v\f\r b", "IDENT(a) _ IDENT(b)");
  checkLex("/*a*//*b*/#define", "_ POUND(#) IDENT(define)");
  checkLex("a/**/ /**/ //c\nb", "IDENT(a) _ $ IDENT(b)");
  checkLex("a // c\n", "IDENT(a) _ $");
  checkLex("x/*/ */y", "IDENT(x) _ IDENT(y)");
  // A block comment spanning lines is one token without new-lines.
  checkLex("a /* x\n y */ #\n", "IDENT(a) _ POUND(#) $");
  // CR LF line endings.
  checkLex("a\r\nb \r\n", "IDENT(a) _ $ IDENT(b) _ $");
  // The extent of a comment token.
  LexFixture f;
  Fixture_init(&f, "a /* x\n */ b");
  PPLex_next(&f.lex);
  PPLex_next(&f.lex);
  TEST_ASSERT(f.lex.tok.kind == TOK_WHITESPACE, "comment expected");
  TEST_ASSERT(SMRange_size(f.lex.tok.range) == 10, "the comment and the space after it");
  Fixture_done(&f);
}

/// Unterminated block comments are reported, with a note at the start of the comment, and the
/// white space token has the error flag.
static void test_unterminated_comment(void) {
  checkLexErrors("a /* x\ny", "IDENT(a) _E", 1);
  checkLexErrors("/*", "_E", 1);

  LexFixture f;
  Fixture_init(&f, "a\n  /* x\ny");
  PPLex_skipPastEOL(&f.lex);
  PPLex_next(&f.lex);
  TEST_ASSERT(f.lex.tok.flags & TOKEN_FLAG_ERROR, "the comment has the error flag");
  TEST_ASSERT(TestSourceMgr_hasErrorAt(&f.tsm, 3, 2, "unterminated comment"), "the error");
  const CapturedDiagnostic *note = TestSourceMgr_getDiagnostic(&f.tsm, 1);
  TEST_ASSERT(
      note != NULL && note->kind == DIAG_KIND_NOTE && note->line == 2 && note->column == 3 &&
          strcmp(note->message, "start of comment") == 0,
      "a note at the start of the comment");
  Fixture_done(&f);
}

/// NUL characters in the buffer are white space, also in comments.
static void test_nul(void) {
  checkLexLen(LIT("a\0b"), LIT("IDENT(a) _ IDENT(b)"), 0, 1);
  checkLexLen(LIT("a\0\0 \0b"), LIT("IDENT(a) _ IDENT(b)"), 0, 1);
  checkLexLen(LIT("// x\0y\nz"), LIT("_ $ IDENT(z)"), 0, 0);
  checkLexLen(LIT("/* \0 */z"), LIT("_ IDENT(z)"), 0, 0);
  checkLexLen(LIT("\"a\0b\""), LIT("STRING(\"a\0b\")"), 0, 0);
  checkLexLen(LIT("'\0'"), LIT("CHAR_CONST('\0')"), 0, 0);
}

/// Characters that cannot start another pp-token are single "other" tokens.
static void test_other(void) {
  checkLex("@$`", "OTHER(@) OTHER($) OTHER(`)");
  checkLex("a\\b", "IDENT(a) OTHER(\\) IDENT(b)");
  checkLex("a\\ \n", "IDENT(a) OTHER(\\) _ $");
  checkLex("\x01", "OTHER(\x01)");
  // A UTF-8 sequence is one character.
  checkLex("a\xC3\xA9z", "IDENT(a) OTHER(\xC3\xA9) IDENT(z)");
  checkLex("\xE2\x82\xAC\xF0\x9F\x98\x80", "OTHER(\xE2\x82\xAC) OTHER(\xF0\x9F\x98\x80)");
  // Stray continuation bytes are single characters, also after a complete sequence.
  checkLex("\x80\x80", "OTHER(\x80) OTHER(\x80)");
  checkLex("\xC3\xA9\x80\n", "OTHER(\xC3\xA9) OTHER(\x80) $");
  checkLex("\xE2\x82\xAC\x80", "OTHER(\xE2\x82\xAC) OTHER(\x80)");
  checkLex("\xF0\x9F\x98\x80\x80", "OTHER(\xF0\x9F\x98\x80) OTHER(\x80)");
  // Bytes that cannot lead a sequence take no continuation bytes.
  checkLex("\xF8\x80", "OTHER(\xF8) OTHER(\x80)");
}

/// Line splicing.
static void test_splices(void) {
  checkLex("a\\\nb", "IDENT(ab) $");
  checkLex("a\\\r\nb\r\n", "IDENT(ab) $");
  // Only the CR of CR LF belongs to the new-line: a backslash before CR CR LF is not a splice.
  checkLex("a\\\r\r\nb\r\n", "IDENT(a) OTHER(\\) _ $ IDENT(b) _ $");
  checkLex("#def\\\nine X\\\n 1\nY", "POUND(#) IDENT(define) _ IDENT(X) _ NUMBER(1) $ IDENT(Y)");
  // A splice inside a block comment.
  checkLex("/*x*\\\n/y", "_ IDENT(y) $");
  checkLex("a /* x\n *\\\n/ b\nc", "IDENT(a) _ IDENT(b) $ IDENT(c)");
  // A comment starting with a spliced "/" "*".
  checkLex("x/\\\n*c*/y\nz", "IDENT(x) _ IDENT(y) $ IDENT(z)");
  // A block comment starting on a spliced line and ending on a later line.
  checkLex("a \\\n/* c\nd */ e\nf", "IDENT(a) _ IDENT(e) $ IDENT(f)");
  checkLex("a /* \\\n c\nd \\\n e */ f\\\ng\nh", "IDENT(a) _ IDENT(fg) $ IDENT(h)");
  // A line comment continued by a splice.
  checkLex("// a\\\nb\nc", "_ $ IDENT(c)");
  // The final line is spliced.
  checkLex("a\\", "IDENT(a) $");
}

/// Token locations, also in spliced lines.
static void test_locations(void) {
  LexFixture f;
  Fixture_init(&f, "ab\\\ncd ef\n x\n/* a\nb \\\n*/ y\nc \\\n/* d\ne */ z");
  expectToken(&f, TOK_IDENT, "abcd", 1, 1);
  expectToken(&f, TOK_WHITESPACE, " ", 2, 3);
  expectToken(&f, TOK_IDENT, "ef", 2, 4);
  expectToken(&f, TOK_EOL, "\n", 2, 6);
  expectToken(&f, TOK_WHITESPACE, " ", 3, 1);
  expectToken(&f, TOK_IDENT, "x", 3, 2);
  expectToken(&f, TOK_EOL, "\n", 3, 3);
  // A comment continuing into a continuation buffer: its range ends with its first line.
  expectToken(&f, TOK_WHITESPACE, "/* a\n", 4, 1);
  expectToken(&f, TOK_IDENT, "y", 6, 4);
  expectToken(&f, TOK_EOL, "\n", 6, 5);
  // A comment continuing out of a continuation buffer: its range ends with that buffer.
  expectToken(&f, TOK_IDENT, "c", 7, 1);
  expectToken(&f, TOK_WHITESPACE, " /* d\n", 7, 2);
  expectToken(&f, TOK_IDENT, "z", 9, 6);
  Fixture_done(&f);
}

/// PPLex_skipPastEOL() skips comments as a whole.
static void test_skip_past_eol(void) {
  LexFixture f;
  Fixture_init(&f, "x /* a\n b */ y \"/*\"\nz");
  PPLex_next(&f.lex);
  PPLex_skipPastEOL(&f.lex);
  TEST_ASSERT(f.lex.tok.kind == TOK_EOL, "EOL expected");
  expectToken(&f, TOK_IDENT, "z", 3, 1);
  PPLex_skipPastEOL(&f.lex);
  TEST_ASSERT(f.lex.tok.kind == TOK_EOF, "EOF expected");
  Fixture_done(&f);
}

/// Lex the first token of \p src, the identifier `a`, skip the rest of its line with
/// PPLex_skipLineAsText() and check that the token left is \p end, and that the next token is the
/// identifier `z` at line \p zLine, column 1, or TOK_EOF if \p zLine is 0. No diagnostic.
///
/// \param src The source, which may contain NUL characters.
/// \param len The length of \p src.
/// \param end TOK_EOL or TOK_EOF.
/// \param zLine The line of `z`, or 0 if the buffer ends after the line.
static void checkSkipLineAsTextLen(const char *src, size_t len, TokenKind end, unsigned zLine) {
  LexFixture f;
  Fixture_initLen(&f, src, len);
  PPLex_next(&f.lex);
  TEST_ASSERT(f.lex.tok.kind == TOK_IDENT && *f.lex.tok.range.start == 'a', "a expected");
  PPLex_skipLineAsText(&f.lex);
  if (f.lex.tok.kind != end) {
    printf(
        "  source: '%s'\n  expected %s, got %s\n",
        src,
        TokenKind_str(end),
        TokenKind_str(f.lex.tok.kind));
    TEST_FAIL("unexpected end of the line");
  }
  if (end == TOK_EOL)
    TEST_ASSERT(*f.lex.tok.range.start == '\n', "TOK_EOL covers the new-line");
  if (zLine != 0) {
    expectToken(&f, TOK_IDENT, "z", zLine, 1);
  } else {
    PPLex_next(&f.lex);
    TEST_ASSERT(f.lex.tok.kind == TOK_EOF, "the end of the buffer expected");
  }
  if (TestSourceMgr_getDiagnosticCount(&f.tsm) != 0) {
    printf("  source: '%s'\n", src);
    TestSourceMgr_dumpDiagnostics(&f.tsm);
    TEST_FAIL("unexpected diagnostics");
  }
  Fixture_done(&f);
}

/// checkSkipLineAsTextLen() for a NUL-terminated source.
///
/// \param src The NUL-terminated source.
/// \param end TOK_EOL or TOK_EOF.
/// \param zLine The line of `z`, or 0 if the buffer ends after the line.
static void checkSkipLineAsText(const char *src, TokenKind end, unsigned zLine) {
  checkSkipLineAsTextLen(src, strlen(src), end, zLine);
}

/// PPLex_skipLineAsText() skips the rest of a line without lexing it.
static void test_skip_line_as_text(void) {
  checkSkipLineAsText("a\nz\n", TOK_EOL, 2);
  checkSkipLineAsText("a b c\nz\n", TOK_EOL, 2);
  checkSkipLineAsText("a it's\nz\n", TOK_EOL, 2);
  checkSkipLineAsText("a \"open\nz\n", TOK_EOL, 2);
  checkSkipLineAsText("a /* open\nz */\n", TOK_EOL, 2);
  checkSkipLineAsText("a // c\nz\n", TOK_EOL, 2);
  checkSkipLineAsText("a b\\\nc 'd\nz\n", TOK_EOL, 3);
  checkSkipLineAsText("a b\\\r\nc\nz\n", TOK_EOL, 3);
  checkSkipLineAsText("a b \\\n\\\n/* c\nz\n", TOK_EOL, 4);
  checkSkipLineAsText("a x\r\nz\n", TOK_EOL, 2);
  checkSkipLineAsText("a b", TOK_EOF, 0);
  checkSkipLineAsText("a 'b", TOK_EOF, 0);
  checkSkipLineAsText("a", TOK_EOF, 0);
  // A final backslash splices the line with nothing: its continuation buffer ends with a new-line.
  checkSkipLineAsText("a b\\", TOK_EOL, 0);
  // A NUL character that is not the end of the buffer is text like any other.
  static const char nul[] = "a b\0'c\nz\n";
  checkSkipLineAsTextLen(nul, sizeof(nul) - 1, TOK_EOL, 2);
}

/// #line mappings, also when the line after the directive is spliced.
static void test_line_mapping(void) {
  LexFixture f;
  Fixture_init(&f, "#\na\\\nb\nc\n#\nd\\\ne\nf\n");
  UniqString *file = StringTable_getString(&f.tsm.st, StringRef_fromCString("f.c"));
  expectToken(&f, TOK_POUND, "#", 1, 1);
  expectToken(&f, TOK_EOL, "\n", 1, 2);
  PPLex_appendLogicalLineMapping(&f.lex, 100, NULL);
  expectToken(&f, TOK_IDENT, "ab", 100, 1);
  expectToken(&f, TOK_EOL, "\n", 101, 2);
  expectToken(&f, TOK_IDENT, "c", 102, 1);
  expectToken(&f, TOK_EOL, "\n", 102, 2);
  expectToken(&f, TOK_POUND, "#", 103, 1);
  expectToken(&f, TOK_EOL, "\n", 103, 2);
  PPLex_appendLogicalLineMapping(&f.lex, 200, file);
  expectToken(&f, TOK_IDENT, "de", 200, 1);
  expectToken(&f, TOK_EOL, "\n", 201, 2);
  expectToken(&f, TOK_IDENT, "f", 202, 1);

  SourceBufferLineInfo info;
  TEST_ASSERT(SourceMgr_getLineInfo(&f.tsm.sm, f.lex.tok.range.start, &info), "must be located");
  TEST_ASSERT(info.logicalFileName == file, "the file name applies after the splice");
  TEST_ASSERT(strcmp(info.physicalFileName->data, "test.c") == 0, "physical file name");
  Fixture_done(&f);
}

/// Header names.
static void test_include_name(void) {
  LexFixture f;
  Fixture_init(&f, "<a/b.h> \"c.h\"x <d\n\"e");
  TEST_ASSERT(PPLex_scanIncludeName(&f.lex), "<a/b.h> is valid");
  TEST_ASSERT(f.lex.tok.kind == TOK_HEADER_NAME, "HEADER_NAME expected");
  TEST_ASSERT(SMRange_size(f.lex.tok.range) == 7, "the range includes the delimiters");
  PPLex_next(&f.lex);
  TEST_ASSERT(PPLex_scanIncludeName(&f.lex), "\"c.h\" is valid");
  TEST_ASSERT(f.lex.tok.kind == TOK_Q_HEADER_NAME, "Q_HEADER_NAME expected");
  TEST_ASSERT(SMRange_size(f.lex.tok.range) == 5, "the range includes the quotes");
  TEST_ASSERT(!PPLex_scanIncludeName(&f.lex), "x is not a header name");
  TEST_ASSERT(f.lex.tok.flags & TOKEN_FLAG_ERROR, "error flag expected");
  expectToken(&f, TOK_IDENT, "x", 1, 14);
  PPLex_next(&f.lex);
  TEST_ASSERT(!PPLex_scanIncludeName(&f.lex), "<d is unterminated");
  expectToken(&f, TOK_EOL, "\n", 1, 18);
  TEST_ASSERT(!PPLex_scanIncludeName(&f.lex), "\"e is unterminated");
  PPLex_next(&f.lex);
  TEST_ASSERT(f.lex.tok.kind == TOK_EOF, "EOF expected");
  TEST_ASSERT(TestSourceMgr_hasExactlyNErrors(&f.tsm, 3), "three errors expected");
  Fixture_done(&f);

  // An empty header name is reported; the token covers the delimiters.
  Fixture_init(&f, "<> \"\"x");
  TEST_ASSERT(!PPLex_scanIncludeName(&f.lex), "<> is empty");
  TEST_ASSERT(f.lex.tok.kind == TOK_HEADER_NAME, "HEADER_NAME expected");
  TEST_ASSERT(f.lex.tok.flags & TOKEN_FLAG_ERROR, "error flag expected");
  TEST_ASSERT(SMRange_size(f.lex.tok.range) == 2, "the range includes the delimiters");
  TEST_ASSERT(TestSourceMgr_hasErrorAt(&f.tsm, 1, 1, "empty filename"), "<> error");
  PPLex_next(&f.lex);
  TEST_ASSERT(!PPLex_scanIncludeName(&f.lex), "\"\" is empty");
  TEST_ASSERT(f.lex.tok.kind == TOK_Q_HEADER_NAME, "Q_HEADER_NAME expected");
  TEST_ASSERT(f.lex.tok.flags & TOKEN_FLAG_ERROR, "error flag expected");
  TEST_ASSERT(TestSourceMgr_hasErrorAt(&f.tsm, 1, 4, "empty filename"), "\"\" error");
  expectToken(&f, TOK_IDENT, "x", 1, 6);
  TEST_ASSERT(TestSourceMgr_hasExactlyNErrors(&f.tsm, 2), "two errors expected");
  Fixture_done(&f);

  // A '<' without '>' is reported at the end of the line, with a note at the '<'.
  Fixture_init(&f, "x <d\n");
  PPLex_next(&f.lex);
  PPLex_next(&f.lex);
  TEST_ASSERT(!PPLex_scanIncludeName(&f.lex), "<d is unterminated");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 2, "an error and a note");
  TEST_ASSERT(TestSourceMgr_hasErrorAt(&f.tsm, 1, 5, "expected '>'"), "the error");
  const CapturedDiagnostic *note = TestSourceMgr_getDiagnostic(&f.tsm, 1);
  TEST_ASSERT(
      note->kind == DIAG_KIND_NOTE && note->line == 1 && note->column == 3 &&
          strcmp(note->message, "to match this '<'") == 0,
      "the note at the '<'");
  Fixture_done(&f);
}

/// Lex the rest of the buffer of \p f (see lexRest()) and check that it is \p expected.
static void expectRest(LexFixture *f, bool withOffsets, const char *expected) {
  StringBuffer out;
  StringBuffer_init(&out);
  lexRest(f, withOffsets, &out);
  if (strcmp(out.data, expected) != 0) {
    printf("  expected: '%s'\n  actual:   '%s'\n", expected, out.data);
    TEST_FAIL("unexpected tokens");
  }
  StringBuffer_done(&out);
}

/// Check that the current token of \p f is TOK_EOF at the end of \p sb.
static void expectEOFAt(const LexFixture *f, const SourceBuffer *sb) {
  TEST_ASSERT(f->lex.tok.kind == TOK_EOF, "EOF expected");
  TEST_ASSERT(f->lex.tok.range.start == sb->buffer.end, "EOF at the end of the buffer");
}

/// Lex the whole of a new buffer holding \p src in the lexer of \p f, which has no active buffer,
/// check that it is \p expected (see lexRest()) and stop it.
static void lexOtherBuffer(LexFixture *f, const char *src, const char *expected) {
  SourceBuffer *sb = addBuffer(f, "other.h", src, strlen(src));
  PPLex_startBuffer(&f->lex, sb);
  expectRest(f, false, expected);
  PPLex_stopBuffer(&f->lex);
}

/// A suspended buffer resumes with the token after the saved position, also in spliced lines.
static void test_suspend_resume(void) {
  LexFixture f;
  PPLexPosition pos;
  Fixture_init(&f, "a\nb c\n");
  expectToken(&f, TOK_IDENT, "a", 1, 1);
  expectToken(&f, TOK_EOL, "\n", 1, 2);
  PPLex_suspendBuffer(&f.lex, &pos);
  TEST_ASSERT(f.lex.tok.kind == TOK_INVALID, "no token while suspended");
  lexOtherBuffer(&f, "x\\\ny\n", "IDENT(xy) $");
  PPLex_resumeBuffer(&f.lex, &pos);
  TEST_ASSERT(f.lex.tok.kind == TOK_INVALID, "no token until the next one is lexed");
  expectRest(&f, true, "IDENT(b)@2 _@3 IDENT(c)@4 $@5");
  expectEOFAt(&f, f.sb);
  Fixture_done(&f);

  // After the new-line of a spliced line.
  Fixture_init(&f, "a \\\n x\nb\n");
  PPLex_skipPastEOL(&f.lex);
  PPLex_suspendBuffer(&f.lex, &pos);
  lexOtherBuffer(&f, "y\\\nz\n", "IDENT(yz) $");
  PPLex_resumeBuffer(&f.lex, &pos);
  expectToken(&f, TOK_IDENT, "b", 3, 1);
  TEST_ASSERT(f.lex.tok.range.start == BufferZ_getStart(&f.sb->buffer) + 7, "in the source");
  Fixture_done(&f);

  // Before a spliced line, and in the middle of one: the other buffer lexes a spliced line too.
  Fixture_init(&f, "a\nb\\\nc d\ne\n");
  expectToken(&f, TOK_IDENT, "a", 1, 1);
  expectToken(&f, TOK_EOL, "\n", 1, 2);
  PPLex_suspendBuffer(&f.lex, &pos);
  lexOtherBuffer(&f, "y\\\nz\n", "IDENT(yz) $");
  PPLex_resumeBuffer(&f.lex, &pos);
  expectToken(&f, TOK_IDENT, "bc", 2, 1);
  PPLex_suspendBuffer(&f.lex, &pos);
  lexOtherBuffer(&f, "y\\\nz\n", "IDENT(yz) $");
  PPLex_resumeBuffer(&f.lex, &pos);
  expectRest(&f, true, "_@4 IDENT(d)@5 $@6 IDENT(e)@9 $@10");
  expectEOFAt(&f, f.sb);
  Fixture_done(&f);

  // Nested: three buffers.
  Fixture_init(&f, "a\nb\n");
  PPLexPosition pos2;
  PPLex_skipPastEOL(&f.lex);
  PPLex_suspendBuffer(&f.lex, &pos);
  SourceBuffer *sb2 = addBuffer(&f, "b.h", "c\nd\n", 4);
  PPLex_startBuffer(&f.lex, sb2);
  PPLex_skipPastEOL(&f.lex);
  PPLex_suspendBuffer(&f.lex, &pos2);
  lexOtherBuffer(&f, "e", "IDENT(e)");
  PPLex_resumeBuffer(&f.lex, &pos2);
  expectRest(&f, false, "IDENT(d) $");
  expectEOFAt(&f, sb2);
  PPLex_stopBuffer(&f.lex);
  PPLex_resumeBuffer(&f.lex, &pos);
  expectRest(&f, true, "IDENT(b)@2 $@3");
  expectEOFAt(&f, f.sb);
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 0, "no diagnostics");
  Fixture_done(&f);
}

/// Check that after lexing one token of \p src, PPLex_skipToEnd() makes the lexer return TOK_EOF
/// at the end of the buffer, twice, with no diagnostic.
static void checkSkipToEnd(const char *src) {
  LexFixture f;
  Fixture_init(&f, src);
  PPLex_next(&f.lex);
  PPLex_skipToEnd(&f.lex);
  PPLex_next(&f.lex);
  expectEOFAt(&f, f.sb);
  PPLex_next(&f.lex);
  expectEOFAt(&f, f.sb);
  if (TestSourceMgr_getDiagnosticCount(&f.tsm) != 0) {
    printf("  source: '%s'\n", src);
    TestSourceMgr_dumpDiagnostics(&f.tsm);
    TEST_FAIL("PPLex_skipToEnd() reported a diagnostic");
  }
  Fixture_done(&f);
}

/// PPLex_skipToEnd() in the middle of a line and of a spliced line.
static void test_skip_to_end(void) {
  checkSkipToEnd("a b\nc\n");
  checkSkipToEnd("a \\\n b\nc\n");
  checkSkipToEnd("a /* x\n");
  checkSkipToEnd("a\\\n /* x\n");
  checkSkipToEnd("a");
}

/// PPLex_peekChar() returns the next unread character.
static void test_peek_char(void) {
  LexFixture f;
  Fixture_init(&f, "a<b");
  PPLex_next(&f.lex);
  TEST_ASSERT(PPLex_peekChar(&f.lex) == '<', "the character after a");
  PPLex_next(&f.lex);
  PPLex_next(&f.lex);
  TEST_ASSERT(PPLex_peekChar(&f.lex) == 0, "0 at the end of the buffer");
  Fixture_done(&f);

  Fixture_init(&f, "a\\\n<b");
  PPLex_next(&f.lex);
  TEST_ASSERT(PPLex_peekChar(&f.lex) == '<', "the character after the splice");
  Fixture_done(&f);
}

/// Check that after lexing the identifier at the start of the \p len bytes of \p src,
/// PPLex_skipWhitespace() lexes white space spelled as the \p expectedLen bytes of \p expected,
/// after which the next character is \p next, with \p warnings warnings; or, if \p expected is
/// NULL, that it returns false and leaves the identifier in plex->tok and the position unchanged,
/// and the next token is of kind \p next.
static void checkSkipWhitespace(
    const char *src,
    size_t len,
    const char *expected,
    size_t expectedLen,
    int next,
    unsigned warnings) {
  LexFixture f;
  Fixture_initLen(&f, src, len);
  PPLex_next(&f.lex);
  Token ident = f.lex.tok;
  TEST_ASSERT(ident.kind == TOK_IDENT, "an identifier first");
  bool skipped = PPLex_skipWhitespace(&f.lex);
  if (expected) {
    if (!skipped || f.lex.tok.kind != TOK_WHITESPACE ||
        SMRange_size(f.lex.tok.range) != expectedLen ||
        memcmp(f.lex.tok.range.start, expected, expectedLen) != 0 ||
        PPLex_peekChar(&f.lex) != next) {
      printf("  source: '%s'\n", src);
      TEST_FAIL("unexpected white space");
    }
  } else {
    TEST_ASSERT(!skipped, "no white space");
    TEST_ASSERT(
        f.lex.tok.kind == ident.kind && f.lex.tok.range.start == ident.range.start &&
            f.lex.tok.range.end == ident.range.end,
        "the token is unchanged");
    PPLex_next(&f.lex);
    TEST_ASSERT(f.lex.tok.kind == (TokenKind)next, "the next token");
  }
  TEST_ASSERT(TestSourceMgr_hasExactlyNErrors(&f.tsm, 0), "no errors");
  TEST_ASSERT(TestSourceMgr_hasExactlyNWarnings(&f.tsm, warnings), "warnings");
  Fixture_done(&f);
}

/// PPLex_skipWhitespace() lexes only white space and comments.
static void test_skip_whitespace(void) {
  checkSkipWhitespace(LIT("x  /* c */ // d\ny"), LIT("  /* c */ // d"), '\n', 0);
  checkSkipWhitespace(LIT("x/**/<x>"), LIT("/**/"), '<', 0);
  checkSkipWhitespace(LIT("x\v\f<x>"), LIT("\v\f"), '<', 0);
  // Only the carriage return of a CR LF.
  checkSkipWhitespace(LIT("x\r\n"), LIT("\r"), '\n', 0);
  checkSkipWhitespace(LIT("x\0<"), LIT("\0"), '<', 1);
  checkSkipWhitespace(LIT("x/ x"), NULL, 0, TOK_DIV, 0);
  checkSkipWhitespace(LIT("x<x>"), NULL, 0, TOK_LT, 0);
  checkSkipWhitespace(LIT("x\n"), NULL, 0, TOK_EOL, 0);
  checkSkipWhitespace(LIT("x"), NULL, 0, TOK_EOF, 0);
}

/// Lex \p f to the end, calling PPLex_scanIncludeName() first if \p includeName, and describe
/// the tokens before TOK_EOF in \p out, separated by spaces, with the offsets of the tokens in the
/// buffer (see describeToken()).
///
/// \param f The fixture.
/// \param includeName Whether the buffer starts with a header name.
/// \param out Receives the description (initialized).
static void lexAll(LexFixture *f, bool includeName, StringBuffer *out) {
  if (includeName) {
    PPLex_scanIncludeName(&f->lex);
    describeToken(&f->lex.tok, f, out);
  }
  lexRest(f, true, out);
}

/// Check that the captured diagnostics of \p f are \p count diagnostics, the first of kind
/// \p kind at \p line and \p column with the message \p message; otherwise fail the test with
/// \p what.
///
/// \param f The fixture.
/// \param src The source, for the message.
/// \param kind The kind of the diagnostic.
/// \param line Its line.
/// \param column Its 1-based column.
/// \param message Its message.
/// \param count The number of captured diagnostics, notes included.
/// \param what The failure message.
static void checkFirstDiag(
    LexFixture *f,
    const char *src,
    DiagnosticKind kind,
    size_t line,
    size_t column,
    const char *message,
    unsigned count,
    const char *what) {
  const CapturedDiagnostic *d = TestSourceMgr_getDiagnostic(&f->tsm, 0);
  if (TestSourceMgr_getDiagnosticCount(&f->tsm) != count || d == NULL || d->kind != kind ||
      d->line != line || d->column != column || strcmp(d->message, message) != 0) {
    printf("  source: '%s'\n  expected %u:%zu:%zu %s\n", src, kind, line, column, message);
    TestSourceMgr_dumpDiagnostics(&f->tsm);
    TEST_FAIL(what);
  }
}

/// Check that \p len bytes of \p src lex to the same tokens, with the same kinds and flags, with
/// a quiet lexer, with a lexer with quiet literals, and with neither; that the quiet lexer
/// reports nothing; that the lexer that is not quiet reports \p count diagnostics, the first of
/// kind \p kind at \p line and \p column with the message \p message; and that the lexer with
/// quiet literals reports nothing if \p literal, otherwise the same diagnostics.
///
/// \param src The source.
/// \param len Its length.
/// \param includeName Whether to lex the start of the buffer as a header name.
/// \param literal Whether the diagnostic is about a malformed literal.
/// \param kind The kind of the diagnostic.
/// \param line Its line.
/// \param column Its 1-based column.
/// \param message Its message.
/// \param count The number of captured diagnostics, notes included.
static void checkQuiet(
    const char *src,
    size_t len,
    bool includeName,
    bool literal,
    DiagnosticKind kind,
    size_t line,
    size_t column,
    const char *message,
    unsigned count) {
  LexFixture f;
  Fixture_initLen(&f, src, len);
  StringBuffer loud;
  StringBuffer_init(&loud);
  lexAll(&f, includeName, &loud);
  checkFirstDiag(
      &f, src, kind, line, column, message, count, "unexpected diagnostics without quiet");
  Fixture_done(&f);

  Fixture_initLen(&f, src, len);
  PPLex_setQuietLiterals(&f.lex, true);
  StringBuffer quietLiterals;
  StringBuffer_init(&quietLiterals);
  lexAll(&f, includeName, &quietLiterals);
  if (literal) {
    if (TestSourceMgr_getDiagnosticCount(&f.tsm) != 0) {
      printf("  source: '%s'\n", src);
      TestSourceMgr_dumpDiagnostics(&f.tsm);
      TEST_FAIL("a lexer with quiet literals reported a malformed literal");
    }
  } else {
    checkFirstDiag(
        &f, src, kind, line, column, message, count, "quiet literals silenced another diagnostic");
  }
  if (strcmp(loud.data, quietLiterals.data) != 0) {
    printf(
        "  source: '%s'\n  loud:  '%s'\n  quiet literals: '%s'\n",
        src,
        loud.data,
        quietLiterals.data);
    TEST_FAIL("quiet literals changed the tokens");
  }
  StringBuffer_done(&quietLiterals);
  Fixture_done(&f);

  Fixture_initLen(&f, src, len);
  PPLex_setQuiet(&f.lex, true);
  StringBuffer quiet;
  StringBuffer_init(&quiet);
  lexAll(&f, includeName, &quiet);
  if (TestSourceMgr_getDiagnosticCount(&f.tsm) != 0) {
    printf("  source: '%s'\n", src);
    TestSourceMgr_dumpDiagnostics(&f.tsm);
    TEST_FAIL("a quiet lexer reported a diagnostic");
  }
  if (strcmp(loud.data, quiet.data) != 0) {
    printf("  source: '%s'\n  loud:  '%s'\n  quiet: '%s'\n", src, loud.data, quiet.data);
    TEST_FAIL("quiet changed the tokens");
  }
  if (kind == DIAG_KIND_ERROR)
    TEST_ASSERT(
        strstr(quiet.data, ")E") != NULL || strstr(quiet.data, "_E") != NULL,
        "a quiet lexer still sets the error flag");
  StringBuffer_done(&quiet);
  StringBuffer_done(&loud);
  Fixture_done(&f);
}

/// A quiet lexer reports no diagnostic, a lexer with quiet literals reports only the diagnostics
/// that are not about malformed literals, and both lex the same tokens.
static void test_quiet(void) {
  checkQuiet(LIT("''"), false, true, DIAG_KIND_ERROR, 1, 1, "empty character constant", 1);
  checkQuiet(LIT("\"abc"), false, true, DIAG_KIND_ERROR, 1, 5, "unterminated string literal", 1);
  checkQuiet(LIT("'a"), false, true, DIAG_KIND_ERROR, 1, 3, "unterminated character constant", 1);
  checkQuiet(
      LIT("\"a\\\\\n\nx"), false, true, DIAG_KIND_ERROR, 1, 3, "unterminated escape sequence", 1);
  // The error and the note at the start of the comment.
  checkQuiet(LIT("/* x"), false, false, DIAG_KIND_ERROR, 1, 5, "unterminated comment", 2);
  checkQuiet(LIT("a\0b"), false, false, DIAG_KIND_WARNING, 1, 2, "null character ignored", 1);
  checkQuiet(
      LIT("x"), true, false, DIAG_KIND_ERROR, 1, 1, "expected \"FILENAME\" or <FILENAME>", 1);
  // The error and the note at the '<'.
  checkQuiet(LIT("<d"), true, false, DIAG_KIND_ERROR, 1, 3, "expected '>'", 2);
  checkQuiet(
      LIT("\"d"), true, false, DIAG_KIND_ERROR, 1, 3, "missing terminating '\"' character", 1);
  checkQuiet(LIT("<>"), true, false, DIAG_KIND_ERROR, 1, 1, "empty filename", 1);

  // Quiet stays set across a new buffer, and can be turned off.
  LexFixture f;
  Fixture_init(&f, "'' ''");
  PPLex_setQuiet(&f.lex, true);
  PPLex_next(&f.lex);
  PPLex_stopBuffer(&f.lex);
  PPLex_startBuffer(&f.lex, f.sb);
  PPLex_next(&f.lex);
  TEST_ASSERT(f.lex.tok.flags & TOKEN_FLAG_ERROR, "the error flag");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 0, "still quiet after a restart");
  PPLex_setQuiet(&f.lex, false);
  PPLex_next(&f.lex);
  PPLex_next(&f.lex);
  TEST_ASSERT(TestSourceMgr_hasErrorAt(&f.tsm, 1, 4, "empty character constant"), "reports again");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 1, "one diagnostic");
  Fixture_done(&f);

  // Quiet literals stay set across a new buffer, and can be turned off.
  Fixture_init(&f, "'' ''");
  PPLex_setQuietLiterals(&f.lex, true);
  PPLex_next(&f.lex);
  PPLex_stopBuffer(&f.lex);
  PPLex_startBuffer(&f.lex, f.sb);
  PPLex_next(&f.lex);
  TEST_ASSERT(f.lex.tok.flags & TOKEN_FLAG_ERROR, "the error flag with quiet literals");
  TEST_ASSERT(
      TestSourceMgr_getDiagnosticCount(&f.tsm) == 0, "literals still quiet after a restart");
  PPLex_setQuietLiterals(&f.lex, false);
  PPLex_next(&f.lex);
  PPLex_next(&f.lex);
  TEST_ASSERT(
      TestSourceMgr_hasErrorAt(&f.tsm, 1, 4, "empty character constant"),
      "literals reported again");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 1, "one diagnostic after quiet literals");
  Fixture_done(&f);
}

/// Restarting, accessors and the lifecycle.
static void test_lifecycle(void) {
  TEST_ASSERT(strcmp(TokenKind_str(TOK_OTHER), "OTHER") == 0, "TokenKind_str");
  TEST_ASSERT(
      strcmp(TokenKind_str(TOK_NUM_KINDS - 1), "POUNDPOUND") == 0, "the last kind has a name");

  LexFixture f;
  Fixture_init(&f, "a\\\nb");
  TEST_ASSERT(PPLex_getSourceMgr(&f.lex) == &f.tsm.sm, "PPLex_getSourceMgr");
  PPLex_next(&f.lex);
  // Stop in the middle of a continuation buffer and start again.
  PPLex_stopBuffer(&f.lex);
  PPLex_startBuffer(&f.lex, f.sb);
  expectToken(&f, TOK_IDENT, "ab", 1, 1);
  Fixture_done(&f);
  // A second done is harmless.
  PPLex_done(&f.lex);

#ifndef NDEBUG
  // A buffer that was not added to the SourceMgr is rejected: the continuation buffers made from
  // it would outlive it there.
  Fixture_init(&f, "a");
  PPLex_stopBuffer(&f.lex);
  const char *text = "a\\\nb\n";
  BufferZ bz;
  BufferZ_init(&bz, text, text + strlen(text), NULL, NULL);
  SourceBuffer sb;
  SourceBuffer_init(&sb, &bz, NULL, NULL);
  TEST_ASSERT_ABORTS_WITH(
      PPLex_startBuffer(&f.lex, &sb),
      "sb must have been added to the SourceMgr",
      "a buffer not in the SourceMgr should be rejected");
  SourceBuffer_done(&sb);
  PPLex_startBuffer(&f.lex, f.sb);
  Fixture_done(&f);
#endif
}

/// Starting at a line other than the first one.
static void test_start_at_line(void) {
  LexFixture f;
  Fixture_init(&f, "a\nb c\\\nd\n\ne");
  PPLex_stopBuffer(&f.lex);
  const char *start = BufferZ_getStart(&f.sb->buffer);

  // The lines before the start are not lexed; splices after it are.
  PPLex_startBufferAt(&f.lex, f.sb, start + 2);
  StringBuffer out;
  StringBuffer_init(&out);
  lexRest(&f, false, &out);
  TEST_ASSERT(strcmp(out.data, "IDENT(b) _ IDENT(cd) $ $ IDENT(e)") == 0, "from line 2");
  PPLex_stopBuffer(&f.lex);

  // The last line.
  PPLex_startBufferAt(&f.lex, f.sb, start + 10);
  StringBuffer_clear(&out);
  lexRest(&f, false, &out);
  TEST_ASSERT(strcmp(out.data, "IDENT(e)") == 0, "the last line");
  PPLex_stopBuffer(&f.lex);

  // The first line, as PPLex_startBuffer().
  PPLex_startBufferAt(&f.lex, f.sb, start);
  expectToken(&f, TOK_IDENT, "a", 1, 1);
  PPLex_stopBuffer(&f.lex);

#ifndef NDEBUG
  TEST_ASSERT_ABORTS_WITH(
      PPLex_startBufferAt(&f.lex, f.sb, start + 3),
      "lineStart must be the start of a physical line",
      "a location inside a line should be rejected");
#endif
  StringBuffer_done(&out);
  PPLex_startBuffer(&f.lex, f.sb);
  Fixture_done(&f);
}

/// Check that \p src, started with PPLex_startBufferAt() at the line starting \p offset bytes
/// into it, lexes to \p expected without diagnostics.
static void checkLexAt(const char *src, size_t offset, const char *expected) {
  LexFixture f;
  Fixture_init(&f, src);
  PPLex_stopBuffer(&f.lex);
  PPLex_startBufferAt(&f.lex, f.sb, BufferZ_getStart(&f.sb->buffer) + offset);
  StringBuffer out;
  StringBuffer_init(&out);
  lexRest(&f, false, &out);
  if (strcmp(out.data, expected) != 0) {
    printf("  source:   '%s'\n  expected: '%s'\n  actual:   '%s'\n", src, expected, out.data);
    TEST_FAIL("unexpected tokens");
  }
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 0, "no diagnostics");
  StringBuffer_done(&out);
  Fixture_done(&f);
}

/// A byte-order mark at the start of a buffer given to PPLex_startBuffer() is skipped; anywhere
/// else, or with PPLex_startBufferAt(), it is an ordinary character.
static void test_byte_order_mark(void) {
  checkLex(BOM "int x;\n", "IDENT(int) _ IDENT(x) SEMI(;) $");
  LexFixture f;
  Fixture_init(&f, BOM "int x;\n");
  // Columns count the mark.
  expectToken(&f, TOK_IDENT, "int", 1, 4);
  expectToken(&f, TOK_WHITESPACE, " ", 1, 7);
  expectToken(&f, TOK_IDENT, "x", 1, 8);
  Fixture_done(&f);

  checkLex(BOM, "");
  checkLex(BOM "  \n", "_ $");

  // The first line is spliced: the mark is skipped in the continuation buffer.
  checkLex(
      BOM "#de\\\nfine X 1\nX\n", "POUND(#) IDENT(define) _ IDENT(X) _ NUMBER(1) $ IDENT(X) $");
  Fixture_init(&f, BOM "#de\\\nfine X 1\nX\n");
  expectToken(&f, TOK_POUND, "#", 1, 4);
  expectToken(&f, TOK_IDENT, "define", 1, 5);
  expectToken(&f, TOK_WHITESPACE, " ", 2, 5);
  expectToken(&f, TOK_IDENT, "X", 2, 6);
  expectToken(&f, TOK_WHITESPACE, " ", 2, 7);
  expectToken(&f, TOK_NUMBER, "1", 2, 8);
  expectToken(&f, TOK_EOL, "\n", 2, 9);
  expectToken(&f, TOK_IDENT, "X", 3, 1);
  Fixture_done(&f);

  checkLex(BOM "\\\nx\n", "IDENT(x) $");
  Fixture_init(&f, BOM "\\\nx\n");
  expectToken(&f, TOK_IDENT, "x", 2, 1);
  Fixture_done(&f);
  checkLex(BOM "\\\n", "$");

  // Not at the start of the buffer.
  checkLex("a\n" BOM "b\n", "IDENT(a) $ OTHER(" BOM ") IDENT(b) $");
  // At the start of the text after a splice, but not of the buffer.
  checkLex("\\\n" BOM "x\n", "OTHER(" BOM ") IDENT(x) $");

  // Too short, or not the whole mark.
  checkLex("", "");
  checkLex("\xEF", "OTHER(\xEF)");
  checkLex("\xEF\xBB", "OTHER(\xEF\xBB)");
  checkLex(
      "\xEF\xBB"
      "x\n",
      "OTHER(\xEF\xBB) IDENT(x) $");
  checkLex("\xEF\xBB\x41\n", "OTHER(\xEF\xBB) IDENT(A) $");

  // PPLex_startBufferAt() does not skip it.
  checkLexAt("a\n" BOM "b\n", 2, "OTHER(" BOM ") IDENT(b) $");
  checkLexAt(BOM "b\n", 0, "OTHER(" BOM ") IDENT(b) $");
}

int test_pplex_main(void) {
  printf("Running PPLex tests...\n");
  runIsolated(test_punctuators, "punctuators");
  runIsolated(test_identifiers_and_literals, "identifiers and literals");
  runIsolated(test_literal_errors, "literal errors");
  runIsolated(test_prefixed_literals, "prefixed literals");
  runIsolated(test_pp_numbers, "pp-numbers");
  runIsolated(test_whitespace, "white space");
  runIsolated(test_unterminated_comment, "unterminated comment");
  runIsolated(test_nul, "NUL characters");
  runIsolated(test_other, "other characters");
  runIsolated(test_splices, "line splices");
  runIsolated(test_locations, "locations");
  runIsolated(test_skip_past_eol, "skipPastEOL");
  runIsolated(test_skip_line_as_text, "skipLineAsText");
  runIsolated(test_line_mapping, "#line mappings");
  runIsolated(test_include_name, "header names");
  runIsolated(test_suspend_resume, "suspend and resume");
  runIsolated(test_skip_to_end, "skipToEnd");
  runIsolated(test_peek_char, "peekChar");
  runIsolated(test_skip_whitespace, "skipWhitespace");
  runIsolated(test_quiet, "quiet");
  runIsolated(test_start_at_line, "starting at a line");
  runIsolated(test_byte_order_mark, "byte-order mark");
  runIsolated(test_lifecycle, "lifecycle");
  TEST_PASS();
  return 0;
}
