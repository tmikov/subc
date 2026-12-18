/// \file test_pp_locations.c
/// Tests for the PP module: the locations of the tokens of macro expansions, which are written
/// as lines of expansion buffers.

#include "PPFixture.h"
#include "PPInternal.h"
#include "test_common.h"

#include <string.h>

/// Append "L:C" for \p loc to \p out: its logical line and 1-based column, prefixed with the
/// file name and a colon when the file is not "test.c".
///
/// \param sm The source manager.
/// \param loc The location (not in an expansion buffer).
/// \param out Receives the text.
static void appendLineCol(SourceMgr *sm, SMLoc loc, StringBuffer *out) {
  SourceBufferLineInfo info;
  if (!SourceMgr_getLineInfo(sm, loc, &info)) {
    StringBuffer_append(out, "?");
    return;
  }
  UniqString *file = info.logicalFileName ? info.logicalFileName : info.physicalFileName;
  if (file && strcmp(file->data, "test.c") != 0)
    StringBuffer_appendSprintf(out, "%s:", file->data);
  StringBuffer_appendSprintf(
      out, "%zu:%td", info.logicalLineNo, info.loc - info.lineContents.data + 1);
}

/// Check the spelling of the token \p tok: every location in its range, and the end of the
/// range, maps to the same offset of its spelling, the spelling has the token's text, and the
/// token does not carry TOKEN_FLAG_PP_ARGUMENT.
///
/// \param sm The source manager.
/// \param tok The token (not white space or a new-line).
static void checkSpelling(SourceMgr *sm, const Token *tok) {
  SMLoc s = SourceMgr_getSpellingLoc(sm, tok->range.start);
  size_t n = SMRange_size(tok->range);
  for (size_t i = 0; i <= n; ++i) {
    if (SourceMgr_getSpellingLoc(sm, tok->range.start + i) != s + i) {
      printf("  token '%.*s', offset %zu\n", (int)n, tok->range.start, i);
      TEST_FAIL("a location in the token does not map to its spelling");
    }
  }
  TEST_ASSERT(memcmp(s, tok->range.start, n) == 0, "the spelling has the token's text");
  TEST_ASSERT((tok->flags & TOKEN_FLAG_PP_ARGUMENT) == 0, "no argument flag is returned");
}

/// Preprocess \p src and compare the description of its tokens up to TOK_EOF with \p expected.
/// The tokens are separated by single spaces: a TOK_EOL is "$", white space is
/// "_W=S,F,E" where W is the size of its range, any other token is "TEXT=S,F,E", where S, F and
/// E are the spelling, file and expansion locations of the start of the token (see
/// appendLineCol()). Also check that exactly \p errors errors are reported.
///
/// \param src The source.
/// \param expected The expected description.
/// \param errors The expected number of errors.
static void checkLocsErrors(const char *src, const char *expected, unsigned errors) {
  PPFixture f;
  PPFixture_init(&f, src);
  SourceMgr *sm = &f.tsm.sm;
  StringBuffer out;
  StringBuffer_init(&out);
  for (const Token *tok; (tok = PP_next(&f.pp))->kind != TOK_EOF;) {
    if (out.length)
      StringBuffer_pushBack(&out, ' ');
    if (tok->kind == TOK_EOL) {
      StringBuffer_pushBack(&out, '$');
      continue;
    }
    if (tok->kind == TOK_WHITESPACE) {
      StringBuffer_appendSprintf(&out, "_%zu", SMRange_size(tok->range));
    } else {
      StringBuffer_appendSequence(&out, tok->range.start, tok->range.end);
      checkSpelling(sm, tok);
    }
    StringBuffer_pushBack(&out, '=');
    appendLineCol(sm, SourceMgr_getSpellingLoc(sm, tok->range.start), &out);
    StringBuffer_pushBack(&out, ',');
    appendLineCol(sm, SourceMgr_getFileLoc(sm, tok->range.start), &out);
    StringBuffer_pushBack(&out, ',');
    appendLineCol(sm, SourceMgr_getExpansionLoc(sm, tok->range.start), &out);
  }
  if (strcmp(out.data, expected) != 0) {
    printf("  source:\n%s\n  expected: '%s'\n  actual:   '%s'\n", src, expected, out.data);
    TestSourceMgr_dumpDiagnostics(&f.tsm);
    TEST_FAIL("unexpected locations");
  }
  if (!TestSourceMgr_hasExactlyNErrors(&f.tsm, errors)) {
    printf("  source:\n%s\n", src);
    TestSourceMgr_dumpDiagnostics(&f.tsm);
    TEST_FAIL("unexpected number of errors");
  }
  StringBuffer_done(&out);
  PPFixture_done(&f);
}

/// checkLocsErrors() with no errors.
static void checkLocs(const char *src, const char *expected) {
  checkLocsErrors(src, expected, 0);
}

/// The spelling, file and expansion locations of every token.
static void test_locations(void) {
  checkLocs("#define M x\n M\n", "_1=2:1,2:1,2:1 x=1:11,2:2,2:2 $");
  checkLocs("#define ID(a) a\nID(y)\n", "y=2:4,2:4,2:1 $");
  checkLocs(
      "#define ADD(a, b) (a + b)\n#define FOO(a) ADD(a, 7)\nFOO(5)\n",
      "(=1:19,3:1,3:1 5=3:5,3:5,3:1 _1=3:6,3:6,3:1 +=1:22,3:1,3:1 _1=1:23,3:1,3:1 "
      "7=2:23,3:1,3:1 )=1:25,3:1,3:1 $");
  // A token produced by one macro and passed to another.
  checkLocs("#define A 1\n#define ID(x) x\nID(A)\n", "1=1:11,3:4,3:1 $");
  // A macro name produced by another macro.
  checkLocs("#define A B\n#define B 1\nA\n", "1=2:11,3:1,3:1 $");
  // A macro name followed by arguments from the source.
  checkLocs("#define G F\n#define F(a) a\nG(9)\n", "9=3:3,3:3,3:1 $");
  // A pasted token.
  checkLocs("#define NUM(s) 12 ## s\nNUM(zz)\n", "12zz=<scratch space>:2:1,2:1,2:1 $");
  // An invocation spread over several lines.
  checkLocs(
      "#define F(a, b) a b\nF(1,\n  2) x\n",
      "1=2:3,2:3,2:1 _1=2:4,2:4,2:1 2=3:3,3:3,2:1 _1=3:5,3:5,3:5 x=3:6,3:6,3:6 $");
  // White space of the definition wider than the text between the arguments.
  checkLocs(
      "#define F(x,y) x                y\nF(a,b)\n",
      "a=2:3,2:3,2:1 _16=2:4,2:4,2:1 b=2:5,2:5,2:1 $");
  // The two arguments share an entry: the white space maps to the comma.
  checkLocs("#define F(x,y) x y\nF(a,b)\n", "a=2:3,2:3,2:1 _1=2:4,2:4,2:1 b=2:5,2:5,2:1 $");
  // Tokens pushed back when no '(' follows a function-like macro name.
  checkLocs("#define F(a) a\n#define G F\nG x\n", "F=2:11,3:1,3:1 _1=3:2,3:2,3:2 x=3:3,3:3,3:3 $");
  // A painted identifier.
  checkLocs(
      "#define A A + 1\nA\n",
      "A=1:11,2:1,2:1 _1=1:12,2:1,2:1 +=1:13,2:1,2:1 _1=1:14,2:1,2:1 1=1:15,2:1,2:1 $");
  // One operand of ## is kept because the other is empty.
  checkLocs("#define C(a, b) a ## b\nC(, z)\n", "z=2:5,2:5,2:1 $");
  // Both operands are kept after an invalid paste.
  checkLocsErrors("#define C(a, b) a ## b\nC(-, +)\n", "-=2:3,2:3,2:1 +=2:6,2:6,2:1 $", 1);
  // The name of the macro comes from a replacement list.
  checkLocs(
      "#define F(a) [a]\n#define G F\n G(1)\n",
      "_1=3:1,3:1,3:1 [=1:14,3:2,3:2 1=3:4,3:4,3:2 ]=1:16,3:2,3:2 $");
  // A pasted token passed to another macro.
  checkLocs(
      "#define NUM(s) 12 ## s\n#define WRAP(x) x\nWRAP(NUM(zz))\n",
      "12zz=<scratch space>:2:1,3:6,3:1 $");
  checkLocs("#define G F\n#define F(a) a\n#define A 1\nG(A)\n", "1=3:11,4:3,4:1 $");
  // The tokens after the first of a multi-token right operand of ## are argument tokens.
  checkLocs(
      "#define C(a, b) a ## b\nC(x, y z)\n",
      "xy=<scratch space>:2:1,2:1,2:1 _1=<scratch space>:2:3,2:1,2:1 z=2:8,2:8,2:1 $");
  // A token made by # is a body token.
  checkLocs("#define S(x) #x\nS(a)\n", "\"a\"=<scratch space>:2:1,2:1,2:1 $");
  // A line that starts with white space.
  checkLocs(
      "#define EMPTY\n#define F(x) x\nF(EMPTY y)\n",
      "_1=<scratch space>:1:1,<scratch space>:1:1,3:1 y=3:9,3:9,3:1 $");
  // An argument that comes out of another expansion line, with separators.
  checkLocs(
      "#define ADD(a, b) ((a) + (b))\n#define ID(x) x\nID(ADD(1, 2))\n",
      "(=1:19,3:4,3:1 (=1:20,3:4,3:1 1=3:8,3:8,3:1 )=1:22,3:4,3:1 _1=1:23,3:4,3:1 "
      "+=1:24,3:4,3:1 _1=1:25,3:4,3:1 (=1:26,3:4,3:1 2=3:11,3:11,3:1 )=1:28,3:4,3:1 "
      ")=1:29,3:4,3:1 $");
}

/// Read the next token that is not a new-line.
///
/// \param pp The preprocessor.
/// \return a copy of the token.
static Token nextToken(PP *pp) {
  const Token *tok;
  while ((tok = PP_next(pp))->kind == TOK_EOL) {
  }
  return *tok;
}

/// \param sm The source manager.
/// \param loc A location.
/// \param line The expected logical line.
/// \param column The expected 1-based column.
/// \return true if \p loc is at \p line and \p column.
static bool isAt(SourceMgr *sm, SMLoc loc, size_t line, size_t column) {
  SourceBufferLineInfo info;
  return SourceMgr_getLineInfo(sm, loc, &info) && info.logicalLineNo == line &&
      (size_t)(info.loc - info.lineContents.data) + 1 == column;
}

/// The layout of an expansion line: tokens next to each other in their origin share an entry.
static void test_shared_entry(void) {
  PPFixture f;
  // One entry: no separator.
  PPFixture_init(&f, "#define F(x,y) x y\nF(a,b)\n");
  Token a = nextToken(&f.pp), ws = nextToken(&f.pp), b = nextToken(&f.pp);
  TEST_ASSERT(a.kind == TOK_IDENT && ws.kind == TOK_WHITESPACE && b.kind == TOK_IDENT, "a b");
  TEST_ASSERT(b.range.start == a.range.start + 2, "no separator");
  PPFixture_done(&f);

  // Wider white space: a separator before b, and the white space after the mapped byte maps to
  // the end of a's spelling.
  PPFixture_init(&f, "#define F(x,y) x                y\nF(a,b)\n");
  a = nextToken(&f.pp), ws = nextToken(&f.pp), b = nextToken(&f.pp);
  TEST_ASSERT(SMRange_size(ws.range) == 16, "16 spaces");
  TEST_ASSERT(b.range.start == a.range.start + 18, "a separator");
  TEST_ASSERT(
      isAt(&f.tsm.sm, SourceMgr_getSpellingLoc(&f.tsm.sm, ws.range.start + 5), 2, 4),
      "limited to the length");
  PPFixture_done(&f);

  // White space inside the length maps byte by byte.
  PPFixture_init(&f, "#define F(x,y) x  y\nF(a, b)\n");
  a = nextToken(&f.pp), ws = nextToken(&f.pp), b = nextToken(&f.pp);
  TEST_ASSERT(b.range.start == a.range.start + 3, "one entry");
  TEST_ASSERT(
      isAt(&f.tsm.sm, SourceMgr_getSpellingLoc(&f.tsm.sm, ws.range.start), 2, 4), "the comma");
  TEST_ASSERT(
      isAt(&f.tsm.sm, SourceMgr_getSpellingLoc(&f.tsm.sm, ws.range.start + 1), 2, 5), "the space");
  PPFixture_done(&f);

  // White space that starts a line maps no byte: its end, the separator before y, maps to the
  // start of its spelling.
  PPFixture_init(&f, "#define EMPTY\n#define F(x) x\nF(EMPTY y)\n");
  ws = nextToken(&f.pp), b = nextToken(&f.pp);
  TEST_ASSERT(ws.kind == TOK_WHITESPACE && b.kind == TOK_IDENT, "white space, then y");
  TEST_ASSERT(b.range.start == ws.range.end + 1, "a separator before y");
  TEST_ASSERT(
      SourceMgr_getSpellingLoc(&f.tsm.sm, ws.range.end) ==
          SourceMgr_getSpellingLoc(&f.tsm.sm, ws.range.start),
      "leading white space has length 0");
  PPFixture_done(&f);
}

/// The most tokens checkEntries() reads.
#define MAX_ENTRY_TOKENS 16

/// Preprocess \p src, which must produce at most MAX_ENTRY_TOKENS tokens that are not new-lines,
/// all in one expansion buffer, and check that the buffer has \p entries origin entries and that
/// the token at index \p last starts \p distance bytes after the token at index \p first (the
/// indexes count white space and not new-lines).
///
/// \param f Receives the preprocessor, still initialized on return, so that the caller can check
///   more and must call PPFixture_done().
/// \param src The source.
/// \param toks Receives the tokens, at least MAX_ENTRY_TOKENS of them.
/// \param entries The expected number of origin entries.
/// \param first The index of the first token.
/// \param last The index of the last token.
/// \param distance The expected distance in bytes.
static void checkEntries(
    PPFixture *f,
    const char *src,
    Token *toks,
    size_t entries,
    size_t first,
    size_t last,
    ptrdiff_t distance) {
  PPFixture_init(f, src);
  size_t n = 0;
  for (const Token *tok; (tok = PP_next(&f->pp))->kind != TOK_EOF;) {
    if (tok->kind == TOK_EOL)
      continue;
    TEST_ASSERT(n < MAX_ENTRY_TOKENS, "too many tokens");
    toks[n++] = *tok;
  }
  TEST_ASSERT(first < n && last < n, "enough tokens");
  SourceMgr *sm = &f->tsm.sm;
  BufferID id = SourceMgr_findBufferContainingLoc(sm, toks[first].range.start);
  TEST_ASSERT(
      id != INVALID_BUFFER_ID &&
          SourceMgr_findBufferContainingLoc(sm, toks[last].range.start) == id,
      "one buffer");
  size_t count = SourceBuffer_getOriginEntryCount(SourceMgr_getBuffer(sm, id));
  ptrdiff_t actual = toks[last].range.start - toks[first].range.start;
  if (count != entries || actual != distance) {
    printf(
        "  source:\n%s\n  expected %zu entries, distance %td; actual %zu entries, distance %td\n",
        src,
        entries,
        distance,
        count,
        actual);
    TEST_FAIL("unexpected entries");
  }
}

/// Tokens whose origin is one byte past where the current entry maps the write position
/// continue the entry after a filler byte.
static void test_entry_sharing(void) {
  PPFixture f;
  Token toks[MAX_ENTRY_TOKENS];
  // The argument of ID comes out of the line of ADD, with separators: one entry for it.
  checkEntries(
      &f, "#define ADD(a, b) ((a) + (b))\n#define ID(x) x\nID(ADD(1, 2))\n", toks, 6, 0, 10, 14);
  PPFixture_done(&f);
  checkEntries(&f, "#define F(x,y) x y\nF(a,b)\n", toks, 1, 0, 2, 2);
  PPFixture_done(&f);

  // A filler after white space maps to the byte before the origin of b, the space after the
  // comma; a separator would have mapped to the comma.
  checkEntries(&f, "#define F(x,y) x y\nF(a, b)\n", toks, 1, 0, 2, 3);
  SourceMgr *sm = &f.tsm.sm;
  SMLoc a = toks[0].range.start, b = toks[2].range.start;
  TEST_ASSERT(isAt(sm, SourceMgr_getSpellingLoc(sm, b - 1), 2, 5), "the filler");
  SMRange range = SourceMgr_getSpellingRange(sm, (SMRange){a, b});
  TEST_ASSERT(isAt(sm, range.start, 2, 3) && isAt(sm, range.end, 2, 6), "a range up to b");
  PPFixture_done(&f);

  // Two bytes past: a new entry.
  checkEntries(&f, "#define F(x,y) x y\nF(a,  b)\n", toks, 2, 0, 2, 3);
  PPFixture_done(&f);
  // One byte before: a new entry after a separator, not a wrapped gap of one.
  checkEntries(&f, "#define F(x,y) x  y\nF(a,b)\n", toks, 2, 0, 2, 4);
  PPFixture_done(&f);
  // Three bytes past, in the line of ID: a new entry.
  checkEntries(&f, "#define ID(x) x\n#define CALL ID(a    b)\nCALL\n", toks, 3, 0, 2, 3);
  PPFixture_done(&f);
}

/// Locations in expansion buffers stay usable after the preprocessor is gone.
static void test_location_after_done(void) {
  PPFixture f;
  PPFixture_init(&f, "#define ADD(a, b) (a + b)\n#define FOO(a) ADD(a, 7)\nFOO(5)\n");
  SMLoc seven = NULL;
  for (const Token *tok; (tok = PP_next(&f.pp))->kind != TOK_EOF;) {
    if (tok->kind == TOK_NUMBER && *tok->range.start == '7')
      seven = tok->range.start;
  }
  TEST_ASSERT(seven != NULL, "the 7");
  PP_stop(&f.pp);
  PP_done(&f.pp);

  SourceMgr *sm = &f.tsm.sm;
  TEST_ASSERT(isAt(sm, SourceMgr_getSpellingLoc(sm, seven), 2, 23), "the spelling");
  SourceExpansionInfo info;
  TEST_ASSERT(SourceMgr_getExpansionInfo(sm, seven, &info), "in an expansion");
  TEST_ASSERT(strcmp(info.macroName->data, "ADD") == 0, "of ADD");

  StringTable_done(&f.strings);
  StringTable_done(&f.idents);
  BumpAlloc_done(&f.alloc);
  TestSourceMgr_done(&f.tsm);
}

/// \param sm The source manager.
/// \param tok A token returned by the preprocessor.
/// \return the operator location of the spelling of \p tok.
static SMLoc opLoc(SourceMgr *sm, const Token *tok) {
  return SourceMgr_getOperatorLoc(sm, SourceMgr_getSpellingLoc(sm, tok->range.start));
}

/// The number of lines of the source of the several-buffers case of test_operator_locs().
#define OPERATOR_LOC_LINES 600

/// Check that the operator location of each of the \p n locations \p locs is at line 1, column
/// 14 for an even index and at line 2, column 14 for an odd index.
///
/// \param sm The source manager.
/// \param locs The spelling locations.
/// \param n Their number.
static void checkAlternatingOperatorLocs(SourceMgr *sm, const SMLoc *locs, size_t n) {
  for (size_t i = 0; i != n; ++i) {
    if (!isAt(sm, SourceMgr_getOperatorLoc(sm, locs[i]), 1 + i % 2, 14)) {
      printf("  string token %zu\n", i);
      TEST_FAIL("unexpected operator location");
    }
  }
}

/// The scratch line of a token made by # or ## records the location of the operator.
static void test_operator_locs(void) {
  PPFixture f;
  SourceMgr *sm = &f.tsm.sm;
  PPFixture_init(&f, "#define NUM(s) 12 ## s\nNUM(zz)\n");
  Token tok = nextToken(&f.pp);
  TEST_ASSERT(tok.kind == TOK_NUMBER, "12zz");
  TEST_ASSERT(isAt(sm, opLoc(sm, &tok), 1, 19), "the ##");
  PPFixture_done(&f);

  PPFixture_init(&f, "#define S(x) #x\nS(a)\n");
  tok = nextToken(&f.pp);
  TEST_ASSERT(tok.kind == TOK_STRING, "\"a\"");
  TEST_ASSERT(isAt(sm, opLoc(sm, &tok), 1, 14), "the #");
  PPFixture_done(&f);

  PPFixture_init(&f, "#define EMPTY\n#define F(x) x\nF(EMPTY y)\n");
  Token ws = nextToken(&f.pp), y = nextToken(&f.pp);
  TEST_ASSERT(ws.kind == TOK_WHITESPACE && y.kind == TOK_IDENT, "white space, then y");
  TEST_ASSERT(opLoc(sm, &ws) == NULL, "the single space has no operator");
  TEST_ASSERT(opLoc(sm, &y) == NULL, "a source token has no operator");
  PPFixture_done(&f);

  // Several scratch buffers, the first one exactly full: the locations are asked for after the
  // preprocessor has moved on, and after it is gone.
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "#define S(x) #x\n#define T(x) # x\n");
  for (int i = 0; i != OPERATOR_LOC_LINES; ++i)
    StringBuffer_append(&src, i % 2 ? "T(aaaaaaaaaaaaaaaaaaaa)\n" : "S(aaaaaaaaaaaaaaaaaaaa)\n");
  PPFixture_init(&f, src.data);
  SMLoc locs[OPERATOR_LOC_LINES];
  size_t n = 0;
  for (const Token *t; (t = PP_next(&f.pp))->kind != TOK_EOF;) {
    if (t->kind != TOK_STRING)
      continue;
    TEST_ASSERT(n < OPERATOR_LOC_LINES, "too many strings");
    locs[n++] = SourceMgr_getSpellingLoc(sm, t->range.start);
  }
  TEST_ASSERT(n == OPERATOR_LOC_LINES, "one string per line");
  TEST_ASSERT(
      SourceMgr_findBufferContainingLoc(sm, locs[0]) !=
          SourceMgr_findBufferContainingLoc(sm, locs[n - 1]),
      "several scratch buffers");
  // The case relies on the last line of the first buffer ending exactly at the end of the
  // buffer: its new-line is the last byte before the terminator.
  BufferID first = SourceMgr_findBufferContainingLoc(sm, locs[0]);
  size_t last = 0;
  while (last + 1 != n && SourceMgr_findBufferContainingLoc(sm, locs[last + 1]) == first)
    ++last;
  const SourceBuffer *firstBuf = SourceMgr_getBuffer(sm, first);
  TEST_ASSERT(
      locs[last] + strlen("\"aaaaaaaaaaaaaaaaaaaa\"") + 1 == BufferZ_getEnd(&firstBuf->buffer),
      "the first scratch buffer is exactly full");
  checkAlternatingOperatorLocs(sm, locs, n);
  PP_stop(&f.pp);
  checkAlternatingOperatorLocs(sm, locs, n);
  PP_done(&f.pp);
  checkAlternatingOperatorLocs(sm, locs, n);
  StringTable_done(&f.strings);
  StringTable_done(&f.idents);
  BumpAlloc_done(&f.alloc);
  TestSourceMgr_done(&f.tsm);
  StringBuffer_done(&src);
}

/// Preprocess \p src with the expansion line limit \p limit, and check its output (see
/// PPFixture_run()) and that it reports \p errors errors: if 1, "macro expansion is too large"
/// at line 2, column 1, highlighting 1 byte.
///
/// \param src The source.
/// \param limit The limit.
/// \param expected The expected output.
/// \param errors The expected number of errors (0 or 1).
static void checkLimit(const char *src, size_t limit, const char *expected, unsigned errors) {
  PPFixture f;
  PPFixture_init(&f, src);
  PP_setExpansionLineLimit(&f.pp, limit);
  StringBuffer out;
  StringBuffer_init(&out);
  PPFixture_run(&f, &out);
  if (strcmp(out.data, expected) != 0 || !TestSourceMgr_hasExactlyNErrors(&f.tsm, errors) ||
      TestSourceMgr_getDiagnosticCount(&f.tsm) != errors) {
    printf(
        "  source:\n%s\n  limit %zu, expected: '%s'\n  actual:   '%s'\n",
        src,
        limit,
        expected,
        out.data);
    TestSourceMgr_dumpDiagnostics(&f.tsm);
    TEST_FAIL("unexpected output or diagnostics");
  }
  if (errors) {
    CapturedDiagnostic *d = TestSourceMgr_getDiagnostic(&f.tsm, 0);
    TEST_ASSERT(strcmp(d->message, "macro expansion is too large") == 0, "the message");
    TEST_ASSERT(d->line == 2 && d->column == 1, "at the macro name");
    TEST_ASSERT(SMRange_size(d->primaryRange) == 1, "highlighting the macro name");
  }
  StringBuffer_done(&out);
  PPFixture_done(&f);
}

/// An expansion line longer than the limit is rejected.
static void test_expansion_too_large(void) {
  checkLimit("#define M abcdefghij\nM x\n", 9, "x $", 1);
  checkLimit("#define M abcdefghij\nM x\n", 10, "abcdefghij x $", 0);
  // One entry: no separators.
  checkLimit("#define M a+b+c\nM x\n", 5, "a + b + c x $", 0);
  checkLimit("#define M a+b+c\nM x\n", 4, "x $", 1);
  // A filler before b: it counts towards the limit.
  checkLimit("#define F(x,y) x y\nF(a, b) x\n", 4, "a b x $", 0);
  checkLimit("#define F(x,y) x y\nF(a, b) x\n", 3, "x $", 1);
}

/// The locations and notes of the diagnostics of the preprocessor about an invocation, with the
/// invocation in the source and inside another macro.
static void test_diagnostics(void) {
  checkDiags(
      "#define PASTE(a, b) a ## b\n#define INNER(x) PASTE(x, +)\nint v = INNER(-);\n",
      "error 3:9+5 pasting formed '-+', an invalid preprocessing token / "
      "note 2:18+5 expanded from macro 'INNER' / note 1:23 expanded from macro 'PASTE'");
  checkDiags(
      "#define PASTE(a, b) a ## b\nPASTE(-, +)\n",
      "error 2:1+5 pasting formed '-+', an invalid preprocessing token / "
      "note 1:23 expanded from macro 'PASTE'");
  checkDiags(
      "#define STR(x) # x\nSTR(\\)\n",
      "warning 2:1+3 invalid string literal, ignoring final '\\' / "
      "note 1:16 expanded from macro 'STR'");
  checkDiags(
      "#define G F\n#define F(a) a\n G(1\n",
      "error 3:2+1 unterminated function-like macro invocation / "
      "note 1:11+1 expanded from macro 'G' / note 2:9 macro 'F' defined here");
  checkDiags(
      "#define F(a) a\nF(1\n",
      "error 2:1+1 unterminated function-like macro invocation / "
      "note 1:9 macro 'F' defined here");
  checkDiags(
      "#define ID(x) x\n#define F(a) a\nID(F)(1\n",
      "error 3:4+1 unterminated function-like macro invocation / "
      "note 2:9 macro 'F' defined here");
  checkDiags(
      "#define F(a, b) a\n#define H F(1)\nH\n",
      "error 3:1+1 too few arguments provided to function-like macro invocation / "
      "note 2:14 expanded from macro 'H' / note 1:9 macro 'F' defined here");
  checkDiags(
      "#define V(a, ...) a\n#define H V(1)\nH\n",
      "warning 3:1+1 ISO C requires at least one argument for the \"...\" in a variadic macro / "
      "note 2:14 expanded from macro 'H'");
  checkDiags(
      "#define V(a, ...) a\nV(1)\n",
      "warning 2:4 ISO C requires at least one argument for the \"...\" in a variadic macro");
  checkDiags(
      "#define F(a, b) a\nF(1)\n",
      "error 2:4 too few arguments provided to function-like macro invocation / "
      "note 1:9 macro 'F' defined here");
  checkDiags(
      "#define F(a) a\nF(1, 2)\n",
      "error 2:6 too many arguments provided to function-like macro invocation / "
      "note 1:9 macro 'F' defined here");
  checkDiags(
      "#define F(a) a\n#define H F(1, 2)\nH\n",
      "error 3:1+1 too many arguments provided to function-like macro invocation / "
      "note 2:16 expanded from macro 'H' / note 1:9 macro 'F' defined here");
  checkDiags(
      "#define STR(x) # x\n#define H STR(\\)\nH\n",
      "warning 3:1+1 invalid string literal, ignoring final '\\' / "
      "note 2:11+3 expanded from macro 'H' / note 1:16 expanded from macro 'STR'");
  // The first line highlights the name of the last macro whose invocation the file location
  // followed (H), not the macro of the argument step after it (CALL).
  checkDiags(
      "#define CALL(f) f(1)\n#define H(x) F(x)\n#define F(a,b) a\nCALL(H)\n",
      "error 4:6+1 too few arguments provided to function-like macro invocation / "
      "note 2:17 expanded from macro 'H' / note 3:9 macro 'F' defined here");
}

/// A pasted text that the lexer finds malformed is an invalid paste, reported once at the macro
/// name, after the error the lexer reports at the operand in the source; both operands are kept.
static void test_diagnostics_malformed_paste(void) {
  checkDiagsOutput(
      "#define P(a, b) a ## b\nP(L, \"abc\n)\n",
      "error 2:10 unterminated string literal / "
      "error 2:1+1 pasting formed 'L\"abc', an invalid preprocessing token / "
      "note 1:19 expanded from macro 'P'",
      "L \"abc $");
  checkDiagsOutput(
      "#define P(a, b) a ## b\nP(L, '')\n",
      "error 2:6+2 empty character constant / "
      "error 2:1+1 pasting formed 'L''', an invalid preprocessing token / "
      "note 1:19 expanded from macro 'P'",
      "L '' $");
  checkDiagsOutput("#define P(a, b) a ## b\nP(L, 'x')\n", "", "L'x' $");
}

/// \param src A source whose first token that is not white space is made by #.
/// \return whether that token is marked as malformed.
static bool firstTokenIsMalformed(const char *src) {
  PPFixture f;
  PPFixture_init(&f, src);
  Token tok = nextToken(&f.pp);
  while (tok.kind == TOK_WHITESPACE || tok.kind == TOK_EOL)
    tok = nextToken(&f.pp);
  TEST_ASSERT(tok.kind == TOK_STRING, "a string literal");
  bool malformed = (tok.flags & TOKEN_FLAG_ERROR) != 0;
  PPFixture_done(&f);
  return malformed;
}

/// The # operator can form a text that is not a string literal (C11 6.10.3.2p2: undefined
/// behavior): a backslash outside a literal escapes the backslash that # puts before a quote.
static void test_diagnostics_malformed_stringify(void) {
  // A stray backslash before a string literal: the quote ends the literal early.
  checkDiagsOutput(
      "#define STR(x) # x\nSTR(\\\"x\")\n",
      "error 2:1+3 '#' formed an invalid string literal / note 1:16 expanded from macro 'STR'",
      "\"\\\\\"x\\\"\" $");
  TEST_ASSERT(firstTokenIsMalformed("#define STR(x) # x\nSTR(\\\"x\")\n"), "marked");
  checkDiagsOutput(
      "#define STR(x) # x\n#define H STR(a \\\"x\" b)\nH\n",
      "error 3:1+1 '#' formed an invalid string literal / "
      "note 2:11+3 expanded from macro 'H' / note 1:16 expanded from macro 'STR'",
      "\"a \\\\\"x\\\" b\" $");
  // The argument has a token the lexer reported: the result is marked, and nothing more is
  // reported, whether or not it is a string literal.
  checkDiagsOutput(
      "#define STR(x) # x\nSTR(\\\")\n)\n",
      "error 2:8 unterminated string literal",
      "\"\\\\\")\" $");
  TEST_ASSERT(firstTokenIsMalformed("#define STR(x) # x\nSTR(\\\")\n)\n"), "marked");
  checkDiagsOutput(
      "#define STR(x) # x\nSTR(\"abc\n)\n",
      "error 2:9 unterminated string literal",
      "\"\\\"abc\" $");
  TEST_ASSERT(firstTokenIsMalformed("#define STR(x) # x\nSTR(\"abc\n)\n"), "marked");
  // Well-formed results: two backslashes, a backslash before something else, a character
  // constant after a backslash.
  checkDiagsOutput("#define STR(x) # x\nSTR(\\\\\"y\")\n", "", "\"\\\\\\\"y\\\"\" $");
  TEST_ASSERT(!firstTokenIsMalformed("#define STR(x) # x\nSTR(\\\\\"y\")\n"), "not marked");
  checkDiagsOutput("#define STR(x) # x\nSTR(a \\ \"z\")\n", "", "\"a \\ \\\"z\\\"\" $");
  checkDiagsOutput("#define STR(x) # x\nSTR(\\'a')\n", "", "\"\\'a'\" $");
  TEST_ASSERT(!firstTokenIsMalformed("#define STR(x) # x\nSTR(\\'a')\n"), "not marked");
  // The final backslash is dropped first; what is left is checked.
  checkDiagsOutput(
      "#define STR(x) # x\nSTR(\\\"x\" \\)\n",
      "warning 2:1+3 invalid string literal, ignoring final '\\' / "
      "note 1:16 expanded from macro 'STR' / "
      "error 2:1+3 '#' formed an invalid string literal / note 1:16 expanded from macro 'STR'",
      "\"\\\\\"x\\\" \" $");
  // The error counts also when the malformed result is dropped before anything reads it.
  checkDiagsOutput(
      "#define S(x) #x\n#define DROP(x) 1\n#define OUT(x) DROP(x)\n"
      "#if OUT(S(\\\"x\"))\nyes\n#else\nno\n#endif\n",
      "error 4:9+1 '#' formed an invalid string literal / note 1:14 expanded from macro 'S'",
      "no $");
  // A malformed result is not used: a #line with it has no effect, and reports nothing more.
  checkDiagsOutput(
      "#define STR(x) # x\n#line 50 STR(\\\"f\")\n__LINE__\n",
      "error 2:10+3 '#' formed an invalid string literal / note 1:16 expanded from macro 'STR'",
      "3 $");
}

/// Append "F(" PP_MAX_ARG_DEPTH + 1 times, "1", then ")" as many times to \p out: the 1 is
/// expanded one level too deep.
///
/// \param out Receives the text.
static void appendTooDeep(StringBuffer *out) {
  for (int i = 0; i != 1025; ++i)
    StringBuffer_append(out, "F(");
  StringBuffer_pushBack(out, '1');
  for (int i = 0; i != 1025; ++i)
    StringBuffer_pushBack(out, ')');
}

/// The error about arguments nested too deeply, with the invocation in the source and inside
/// another macro.
static void test_diagnostics_too_deep(void) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "#define F(x) x\n");
  appendTooDeep(&src);
  StringBuffer_pushBack(&src, '\n');
  checkDiags(src.data, "error 2:2051 macro arguments nested too deeply (the limit is 1024)");

  StringBuffer_clear(&src);
  StringBuffer_append(&src, "#define F(x) x\n#define H ");
  appendTooDeep(&src);
  StringBuffer_append(&src, "\nH\n");
  checkDiags(
      src.data,
      "error 3:1+1 macro arguments nested too deeply (the limit is 1024) / "
      "note 2:2061 expanded from macro 'H'");
  StringBuffer_done(&src);
}

/// Store the address of a local variable of this function, as a number: where the stack is.
///
/// \param position Receives the address.
static COMPILER_NEVER_INLINE void stackPosition(uintptr_t *position) {
  volatile char here = 0;
  *position = (uintptr_t)&here;
}

/// What stackProbeHandler() records.
typedef struct StackProbe {
  /// Whether the error about arguments nested too deeply was reported.
  bool reported;
  /// The stack position of the handler when it was.
  uintptr_t position;
} StackProbe;

/// A diagnostic handler that records where the stack is when the error about arguments nested
/// too deeply is reported: at the deepest level of the expansion.
///
/// \param info The diagnostic.
/// \param context The StackProbe.
static void stackProbeHandler(const DiagnosticInfo *info, void *context) {
  StackProbe *probe = context;
  if (!probe->reported && strstr(info->message, "nested too deeply")) {
    probe->reported = true;
    stackPosition(&probe->position);
  }
}

/// The most stack, in bytes, that an optimized build may use for PP_MAX_ARG_DEPTH arguments
/// expanded one inside the other: the library may run on a thread with a small stack.
#define MAX_ARG_DEPTH_STACK (384u * 1024u)

/// Whether the build is held to MAX_ARG_DEPTH_STACK: only one that the compiler optimizes (gcc
/// and clang say so with __OPTIMIZE__; a compiler that does not say is not checked) and that
/// has no address sanitizer. Without optimization, and with a sanitizer, the frames are several
/// times larger.
#if defined(__OPTIMIZE__) && !defined(__SANITIZE_ADDRESS__)
#define CHECK_ARG_DEPTH_STACK 1
#else
#define CHECK_ARG_DEPTH_STACK 0
#endif
#if defined(__has_feature)
#if __has_feature(address_sanitizer)
#undef CHECK_ARG_DEPTH_STACK
#define CHECK_ARG_DEPTH_STACK 0
#endif
#endif

/// The stack used at the deepest level of argument expansion: what makes the limit on the depth
/// a protection of the stack.
static void test_arg_depth_stack(void) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "#define F(x) x\n");
  appendTooDeep(&src);
  StringBuffer_pushBack(&src, '\n');

  PPFixture f;
  PPFixture_init(&f, src.data);
  StackProbe probe = {0};
  SourceMgr_setDiagnosticHandler(&f.tsm.sm, stackProbeHandler, &probe);
  uintptr_t top;
  stackPosition(&top);
  while (PP_next(&f.pp)->kind != TOK_EOF) {
  }
  TEST_ASSERT(probe.reported, "the limit was reached");
  size_t used = (size_t)(top > probe.position ? top - probe.position : probe.position - top);
  printf("  stack used at the deepest level: %zu KB\n", used / 1024);
  if (CHECK_ARG_DEPTH_STACK) {
    TEST_ASSERT(
        used <= MAX_ARG_DEPTH_STACK, "the expansion of nested arguments fits a small stack");
  }
  PPFixture_done(&f);
  StringBuffer_done(&src);
}

/// Preprocess \p src and check the stack used where the first error about a nesting too deep is
/// reported, as test_arg_depth_stack() does: the levels of the nesting there share the limit of
/// the arguments, and their stack must fit the same budget.
///
/// \param what The nesting, for the messages.
/// \param src The NUL-terminated source; it must reach the limit.
static void checkStackAtDepthLimit(const char *what, const char *src) {
  PPFixture f;
  PPFixture_init(&f, src);
  StackProbe probe = {0};
  SourceMgr_setDiagnosticHandler(&f.tsm.sm, stackProbeHandler, &probe);
  uintptr_t top;
  stackPosition(&top);
  while (PP_next(&f.pp)->kind != TOK_EOF) {
  }
  TEST_ASSERT(probe.reported, "the limit was reached");
  size_t used = (size_t)(top > probe.position ? top - probe.position : probe.position - top);
  printf("  %s: stack used at the deepest level: %zu bytes\n", what, used);
  if (CHECK_ARG_DEPTH_STACK)
    TEST_ASSERT(used <= MAX_ARG_DEPTH_STACK, "the nesting fits a small stack");
  PPFixture_done(&f);
}

/// Append the definitions of a chain of invocations of __has_include, each in the header name of
/// the next: `N0` is `<first>` and `Nk` is `<__has_include(Nk-1)>` for k = 1 .. \p count.
///
/// \param out Receives the definitions.
/// \param count The number of invocations defined.
/// \param first The NUL-terminated header name of `N0`, between its delimiters.
static void appendHasIncludeChain(StringBuffer *out, unsigned count, const char *first) {
  StringBuffer_appendSprintf(out, "#define N0 <%s>\n", first);
  for (unsigned k = 1; k <= count; ++k)
    StringBuffer_appendSprintf(out, "#define N%u <__has_include(N%u)>\n", k, k - 1);
}

/// The stack used at the deepest level of invocations of __has_include nested in the operands of
/// each other, through macro-expanded header names and through header names as written: they
/// count in the limit of the arguments, so they must fit its budget.
static void test_has_include_depth_stack(void) {
  StringBuffer src;
  StringBuffer_init(&src);
  appendHasIncludeChain(&src, PP_MAX_ARG_DEPTH + 1, "a.h");
  StringBuffer_appendSprintf(&src, "#if __has_include(N%u)\n#endif\n", PP_MAX_ARG_DEPTH + 1);
  checkStackAtDepthLimit("macro-expanded header names", src.data);

  // The ')' after a header name as written is read with macro expansion.
  StringBuffer_clear(&src);
  StringBuffer_append(&src, "#if ");
  for (unsigned i = 0; i != PP_MAX_ARG_DEPTH + 1; ++i)
    StringBuffer_append(&src, "__has_include(<a.h> ");
  for (unsigned i = 0; i != PP_MAX_ARG_DEPTH + 1; ++i)
    StringBuffer_pushBack(&src, ')');
  StringBuffer_append(&src, "\n#endif\n");
  checkStackAtDepthLimit("header names as written", src.data);
  StringBuffer_done(&src);
}

/// Check the stack at the limit (see checkStackAtDepthLimit()) for \p outer macro arguments
/// nested one inside the other, around invocations of __has_include nested in the operands of
/// each other up to the limit.
///
/// \param what The nesting, for the messages.
/// \param outer The number of arguments outside.
static void checkArgsAroundHasInclude(const char *what, unsigned outer) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "#define F(x) x\n");
  appendHasIncludeChain(&src, PP_MAX_ARG_DEPTH, "a.h");
  StringBuffer_append(&src, "#if ");
  for (unsigned i = 0; i != outer; ++i)
    StringBuffer_append(&src, "F(");
  StringBuffer_appendSprintf(&src, "__has_include(N%u)", PP_MAX_ARG_DEPTH);
  for (unsigned i = 0; i != outer; ++i)
    StringBuffer_pushBack(&src, ')');
  StringBuffer_append(&src, "\n#endif\n");
  checkStackAtDepthLimit(what, src.data);
  StringBuffer_done(&src);
}

/// Check the stack at the limit (see checkStackAtDepthLimit()) for \p outer + 1 invocations of
/// __has_include nested in the operands of each other, around macro arguments nested one inside
/// the other up to the limit.
///
/// \param what The nesting, for the messages.
/// \param outer The number of invocations outside, besides the one in the expression.
static void checkHasIncludeAroundArgs(const char *what, unsigned outer) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "#define F(x) x\n#define N0 <");
  for (unsigned i = 0; i != PP_MAX_ARG_DEPTH; ++i)
    StringBuffer_append(&src, "F(");
  StringBuffer_append(&src, "a.h");
  for (unsigned i = 0; i != PP_MAX_ARG_DEPTH; ++i)
    StringBuffer_pushBack(&src, ')');
  StringBuffer_append(&src, ">\n");
  for (unsigned k = 1; k <= outer; ++k)
    StringBuffer_appendSprintf(&src, "#define N%u <__has_include(N%u)>\n", k, k - 1);
  StringBuffer_appendSprintf(&src, "#if __has_include(N%u)\n#endif\n", outer);
  checkStackAtDepthLimit(what, src.data);
  StringBuffer_done(&src);
}

/// The stack used at the deepest level of a nesting of macro arguments and operands of
/// __has_include, which share the limit: arguments outside and operands inside, the reverse, each
/// half and half and with a single level outside, and the two alternating.
static void test_mixed_depth_stack(void) {
  const unsigned half = PP_MAX_ARG_DEPTH / 2;
  checkArgsAroundHasInclude("arguments outside, operands of __has_include inside", half);
  checkArgsAroundHasInclude("one argument outside, operands of __has_include inside", 1);
  checkHasIncludeAroundArgs("operands of __has_include outside, arguments inside", half);
  checkHasIncludeAroundArgs("one operand of __has_include outside, arguments inside", 0);

  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "#define F(x) x\n#define N0 <a.h>\n");
  for (unsigned k = 1; k <= half + 1; ++k)
    StringBuffer_appendSprintf(&src, "#define N%u <__has_include(F(N%u))>\n", k, k - 1);
  StringBuffer_appendSprintf(&src, "#if __has_include(F(N%u))\n#endif\n", half + 1);
  checkStackAtDepthLimit("alternating", src.data);
  StringBuffer_done(&src);
}

/// Append the definitions of a chain of invocations of __has_attribute, each in the operand of the
/// next: `A0` is `noreturn` and `Ak` is `__has_attribute(<prefix>Ak-1)` for k = 1 .. \p count.
///
/// \param out Receives the definitions.
/// \param count The number of invocations defined.
/// \param prefix The NUL-terminated text written in each operand before the next invocation:
///   empty for valid operands, or tokens that make each operand invalid, so that the next
///   invocation is reached while the rest of the operand is skipped.
static void appendHasAttributeChain(StringBuffer *out, unsigned count, const char *prefix) {
  StringBuffer_append(out, "#define A0 noreturn\n");
  for (unsigned k = 1; k <= count; ++k)
    StringBuffer_appendSprintf(out, "#define A%u __has_attribute(%sA%u)\n", k, prefix, k - 1);
}

/// Measure the stack used at the deepest level of a chain of invocations of __has_attribute as
/// deep as the limit allows, each in the operand of the next through a macro (see
/// appendHasAttributeChain()).
///
/// \param what What is nested, for the messages.
/// \param prefix The NUL-terminated text written in each operand before the next invocation.
static void checkHasAttributeChainStack(const char *what, const char *prefix) {
  StringBuffer src;
  StringBuffer_init(&src);
  appendHasAttributeChain(&src, PP_MAX_ARG_DEPTH, prefix);
  StringBuffer_appendSprintf(&src, "__has_attribute(%sA%u)\n", prefix, PP_MAX_ARG_DEPTH);
  checkStackAtDepthLimit(what, src.data);
  StringBuffer_done(&src);
}

/// The stack used at the deepest level of a nesting of operands of __has_attribute, each invalid
/// because a number comes first: the next invocation is reached while the rest of the operand is
/// skipped. Every level reports an error with a note for each level outside it, which takes
/// long in a build with sanitizers: each kind of invalid operand has its own time limit.
static void test_has_attribute_number_depth_stack(void) {
  checkHasAttributeChainStack("invalid operands of __has_attribute, a number first", "1 ");
}

/// The same with operands that are invalid because a second identifier follows the first.
static void test_has_attribute_identifiers_depth_stack(void) {
  checkHasAttributeChainStack("invalid operands of __has_attribute, two identifiers", "x y ");
}

/// The stack used at the deepest level of a nesting of operands of __has_attribute, which share
/// the limit of the arguments: alone, through macros or written in the text.
static void test_has_attribute_depth_stack(void) {
  checkHasAttributeChainStack("operands of __has_attribute", "");

  // The invocations written in the text, one per line.
  StringBuffer src;
  StringBuffer_init(&src);
  for (unsigned i = 0; i != PP_MAX_ARG_DEPTH + 1; ++i)
    StringBuffer_append(&src, "__has_attribute(\n");
  StringBuffer_append(&src, "noreturn\n");
  for (unsigned i = 0; i != PP_MAX_ARG_DEPTH + 1; ++i)
    StringBuffer_append(&src, ")\n");
  checkStackAtDepthLimit("operands of __has_attribute written in the text", src.data);
  StringBuffer_done(&src);
}

/// The stack used at the deepest level of a nesting of operands of __has_attribute with one macro
/// argument or one operand of __has_include outside or inside all the others.
static void test_has_attribute_mixed_depth_stack(void) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "#define F(x) x\n");
  appendHasAttributeChain(&src, PP_MAX_ARG_DEPTH, "");
  StringBuffer_appendSprintf(&src, "F(A%u)\n", PP_MAX_ARG_DEPTH);
  checkStackAtDepthLimit("one argument outside, operands of __has_attribute inside", src.data);

  StringBuffer_clear(&src);
  StringBuffer_append(&src, "#define F(x) x\n__has_attribute(");
  for (unsigned i = 0; i != PP_MAX_ARG_DEPTH; ++i)
    StringBuffer_append(&src, "F(");
  StringBuffer_append(&src, "noreturn");
  for (unsigned i = 0; i != PP_MAX_ARG_DEPTH; ++i)
    StringBuffer_pushBack(&src, ')');
  StringBuffer_append(&src, ")\n");
  checkStackAtDepthLimit("one operand of __has_attribute outside, arguments inside", src.data);

  StringBuffer_clear(&src);
  appendHasAttributeChain(&src, PP_MAX_ARG_DEPTH, "");
  StringBuffer_appendSprintf(
      &src, "#define H <A%u>\n#if __has_include(H)\n#endif\n", PP_MAX_ARG_DEPTH);
  checkStackAtDepthLimit(
      "one operand of __has_include outside, operands of __has_attribute inside", src.data);

  StringBuffer_clear(&src);
  appendHasIncludeChain(&src, PP_MAX_ARG_DEPTH, "a.h");
  StringBuffer_appendSprintf(
      &src, "#if __has_attribute(__has_include(N%u))\n#endif\n", PP_MAX_ARG_DEPTH);
  checkStackAtDepthLimit(
      "one operand of __has_attribute outside, operands of __has_include inside", src.data);
  StringBuffer_done(&src);
}

/// \param pp The preprocessor.
/// \return the number of invocation records waiting to be reused.
static size_t freeInvocationCount(const PP *pp) {
  size_t n = 0;
  for (const PPInvocation *inv = pp->freeInvocations_; inv; inv = inv->next)
    ++n;
  return n;
}

/// The records of invocations are reused, with the storage of their arguments, by the next
/// invocation: whatever the earlier one left must not show.
static void test_invocation_reuse(void) {
  // After an invocation with more arguments, with fewer, with an error, and nested ones.
  checkDiagsOutput(
      "#define F(a, b) [a|b]\n#define ID(x) x\n"
      "F(1 2 3, 4 5 6) F(x, y) ID(F(p, q)) F(,) ID(ID(ID(z))) F(ID(m), ID(n))\n",
      "",
      "[ 1 2 3 | 4 5 6 ] [ x | y ] [ p | q ] [ | ] z [ m | n ] $");
  checkDiagsOutput(
      "#define F(a, b) [a|b]\nF(1)\nF(7, 8)\nF(1, 2, 3)\nF(9, 0)\n",
      "error 2:4 too few arguments provided to function-like macro invocation / "
      "note 1:9 macro 'F' defined here / "
      "error 4:9 too many arguments provided to function-like macro invocation / "
      "note 1:9 macro 'F' defined here",
      "$ [ 7 | 8 ] $ $ [ 9 | 0 ] $");
  // The ')' of an earlier invocation is not the end of a later one that has none of its own.
  checkDiagsOutput(
      "#define F(x) x\nF(a)\nF(b\n",
      "error 3:1+1 unterminated function-like macro invocation / "
      "note 1:9 macro 'F' defined here",
      "a $");

  // One record per level of nesting, kept after use; a small invocation keeps its storage.
  PPFixture f;
  PPFixture_init(&f, "#define ID(x) x\nID(ID(ID(a))) ID(b)\n");
  TEST_ASSERT(freeInvocationCount(&f.pp) == 0, "none before the first invocation");
  while (PP_next(&f.pp)->kind != TOK_EOF) {
  }
  TEST_ASSERT(freeInvocationCount(&f.pp) == 3, "three levels were open at once");
  TEST_ASSERT(f.pp.freeInvocations_->args.toks.capacity != 0, "the storage is kept");
  for (const PPInvocation *inv = f.pp.freeInvocations_; inv; inv = inv->next) {
    TEST_ASSERT(
        inv->args.toks.size == 0 && inv->args.ends.size == 0 && inv->args.expToks.size == 0 &&
            inv->args.expRanges.size == 0,
        "a record that waits is empty");
  }
  PPFixture_done(&f);

  // An invocation with very many tokens does not keep its storage.
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "#define DROP(x) done\nDROP(");
  for (int i = 0; i != 3000; ++i)
    StringBuffer_append(&src, "a ");
  StringBuffer_append(&src, ")\n");
  PPFixture_init(&f, src.data);
  while (PP_next(&f.pp)->kind != TOK_EOF) {
  }
  TEST_ASSERT(freeInvocationCount(&f.pp) == 1, "one record");
  TEST_ASSERT(f.pp.freeInvocations_->args.toks.capacity == 0, "the large storage was freed");
  TEST_ASSERT(f.pp.freeInvocations_->args.ends.capacity != 0, "the small one is kept");
  PPFixture_done(&f);
  StringBuffer_done(&src);
}

/// \param sm The source manager.
/// \param loc A location.
/// \return the invocation end recorded for the expansion line that contains \p loc, or NULL.
static SMLoc endOf(SourceMgr *sm, SMLoc loc) {
  BufferID id = SourceMgr_findBufferContainingLoc(sm, loc);
  return id == INVALID_BUFFER_ID ? NULL
                                 : SourceBuffer_getExpansionEnd(SourceMgr_getBuffer(sm, id), loc);
}

/// \return whether \p loc is in an expansion buffer of \p sm.
static bool inExpansionBuffer(SourceMgr *sm, SMLoc loc) {
  BufferID id = SourceMgr_findBufferContainingLoc(sm, loc);
  return id != INVALID_BUFFER_ID && SourceBuffer_hasExpansions(SourceMgr_getBuffer(sm, id));
}

/// Preprocess \p src and compare the description of its tokens with \p expected. The tokens
/// that are not white space or new-lines are separated by single spaces, each "TEXT=E,R": E is
/// the location of the spelling of the invocation end recorded for the token's expansion line
/// (see appendLineCol()), followed by '*' if that end is itself in an expansion buffer, or "-"
/// if the token is not in an expansion; R is SourceMgr_getExpansionEndLoc() of the token.
///
/// \param src The source.
/// \param expected The expected description.
static void checkEnds(const char *src, const char *expected) {
  PPFixture f;
  PPFixture_init(&f, src);
  SourceMgr *sm = &f.tsm.sm;
  StringBuffer out;
  StringBuffer_init(&out);
  for (const Token *tok; (tok = PP_next(&f.pp))->kind != TOK_EOF;) {
    if (tok->kind == TOK_EOL || tok->kind == TOK_WHITESPACE)
      continue;
    if (out.length)
      StringBuffer_pushBack(&out, ' ');
    StringBuffer_appendSequence(&out, tok->range.start, tok->range.end);
    StringBuffer_pushBack(&out, '=');
    SMLoc end = endOf(sm, tok->range.start);
    if (end) {
      appendLineCol(sm, SourceMgr_getSpellingLoc(sm, end), &out);
      if (inExpansionBuffer(sm, end))
        StringBuffer_pushBack(&out, '*');
    } else {
      StringBuffer_pushBack(&out, '-');
    }
    StringBuffer_pushBack(&out, ',');
    appendLineCol(sm, SourceMgr_getExpansionEndLoc(sm, tok->range.start), &out);
  }
  if (strcmp(out.data, expected) != 0 || TestSourceMgr_getDiagnosticCount(&f.tsm) != 0) {
    printf("  source:\n%s\n  expected: '%s'\n  actual:   '%s'\n", src, expected, out.data);
    TestSourceMgr_dumpDiagnostics(&f.tsm);
    TEST_FAIL("unexpected invocation ends");
  }
  StringBuffer_done(&out);
  PPFixture_done(&f);
}

/// The end of each invocation, recorded when its expansion line is written.
static void test_invocation_ends(void) {
  checkEnds("x\n", "x=-,1:1");
  // An object-like macro ends at its name.
  checkEnds("#define M x\n M\n", "x=2:2,2:2");
  // A function-like macro ends at its ')'.
  checkEnds("#define F(x) x\nF(a)\n", "a=2:4,2:4");
  checkEnds("#define F(x) x\nF(\na\n)\n", "a=4:1,4:1");
  // The name and the '(' come from G, the ')' from the file.
  checkEnds("#define F(x) x\n#define G F(\nG 1\n)\n", "1=4:1,4:1");
  // The ')' of F is an argument token of G: the end is in the expansion of G, which ends at its
  // own ')'.
  checkEnds("#define F(x) x\n#define G(y) F y\nG((1))\n", "1=3:5*,3:6");
  // The name F comes from the expansion of OPEN, its ')' from the expansion of CALL, which was
  // written before the expansion of F.
  checkEnds(
      "#define F(x) z\n#define OPEN F(\n#define CALL(x,y) x##y 1)\nCALL(OPEN,\n)\n", "z=3:25*,5:1");

  // F(ID(x)): the ')' of ID is read while the argument of F is expanded.
  PPFixture f;
  PPFixture_init(&f, "#define F(a) a\n#define ID(x) x\nF(ID(x))\n");
  SourceMgr *sm = &f.tsm.sm;
  Token x = nextToken(&f.pp);
  TEST_ASSERT(x.kind == TOK_IDENT, "x");
  TEST_ASSERT(isAt(sm, endOf(sm, x.range.start), 3, 8), "F ends at its ')'");
  SourceExpansionInfo info;
  TEST_ASSERT(SourceMgr_getExpansionInfo(sm, x.range.start, &info), "x is in the line of F");
  TEST_ASSERT(info.isArgument && inExpansionBuffer(sm, info.originLoc), "from the line of ID");
  TEST_ASSERT(isAt(sm, endOf(sm, info.originLoc), 3, 7), "ID ends at its own ')'");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 0, "no diagnostics");
  PPFixture_done(&f);
}

/// A text added with PP_addPredefinedText() is a scratch line whose operator location is its start.
static void test_predefined_text(void) {
  PPFixture f;
  PPFixture_init(&f, "");
  SourceMgr *sm = &f.tsm.sm;
  SMLoc op = PP_addScratchText(&f.pp, "ab", 2, f.sb->buffer.start);
  SMLoc text = PP_addPredefinedText(&f.pp, "\"t.c\"", 5);
  SMLoc after = PP_addScratchText(&f.pp, "cd", 2, NULL);
  TEST_ASSERT(memcmp(text, "\"t.c\"\n", 6) == 0, "the text and its new-line");
  BufferID id = SourceMgr_findBufferContainingLoc(sm, text);
  TEST_ASSERT(id != INVALID_BUFFER_ID, "in a buffer");
  TEST_ASSERT(
      strcmp(SourceMgr_getBuffer(sm, id)->filename->data, "<scratch space>") == 0,
      "in a scratch buffer");
  TEST_ASSERT(SourceMgr_getOperatorLoc(sm, text) == text, "its own operator location");
  TEST_ASSERT(SourceMgr_getOperatorLoc(sm, text + 3) == text, "also inside");
  TEST_ASSERT(SourceMgr_getOperatorLoc(sm, op) == f.sb->buffer.start, "the line before");
  TEST_ASSERT(SourceMgr_getOperatorLoc(sm, after) == NULL, "the line after");
  PPFixture_done(&f);
}

int test_pp_locations_main(void) {
  printf("Running PP location tests...\n");
  PPFixture_runIsolated(test_locations, "locations");
  PPFixture_runIsolated(test_shared_entry, "shared entries");
  PPFixture_runIsolated(test_entry_sharing, "entries continued across a filler");
  PPFixture_runIsolated(test_location_after_done, "location after PP_done()");
  PPFixture_runIsolated(test_expansion_too_large, "expansion too large");
  PPFixture_runIsolated(test_diagnostics, "diagnostics");
  PPFixture_runIsolated(test_diagnostics_too_deep, "diagnostics: nested too deeply");
  PPFixture_runIsolated(test_arg_depth_stack, "the stack used by nested arguments");
  PPFixture_runIsolated(
      test_has_include_depth_stack, "the stack used by nested operands of __has_include");
  PPFixture_runIsolated(
      test_mixed_depth_stack, "the stack used by nested arguments and operands of __has_include");
  PPFixture_runIsolated(
      test_has_attribute_depth_stack, "the stack used by nested operands of __has_attribute");
  PPFixture_runIsolated(
      test_has_attribute_number_depth_stack,
      "the stack used by nested operands of __has_attribute, a number first");
  PPFixture_runIsolated(
      test_has_attribute_identifiers_depth_stack,
      "the stack used by nested operands of __has_attribute, two identifiers");
  PPFixture_runIsolated(
      test_has_attribute_mixed_depth_stack,
      "the stack used by nested arguments, operands of __has_include and of __has_attribute");
  PPFixture_runIsolated(test_invocation_reuse, "the reuse of invocation records");
  PPFixture_runIsolated(test_diagnostics_malformed_paste, "diagnostics: malformed paste");
  PPFixture_runIsolated(
      test_diagnostics_malformed_stringify, "diagnostics: malformed stringification");
  PPFixture_runIsolated(test_operator_locs, "operator locations");
  PPFixture_runIsolated(test_invocation_ends, "invocation ends");
  PPFixture_runIsolated(test_predefined_text, "scratch text of a predefined macro");
  TEST_PASS();
  return 0;
}
