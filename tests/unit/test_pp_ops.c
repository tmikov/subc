/// \file test_pp_ops.c
/// Tests for the PP module: the # and ## operators, __VA_ARGS__, and the examples of C11
/// 6.10.3.3 and 6.10.3.5.

#include "PPFixture.h"
#include "test_common.h"

#include <string.h>

/// The # operator (C11 6.10.3.2).
static void test_stringify(void) {
  checkPP("#define S(x) #x\nS(abc)\n", "\"abc\" $");
  checkPP("#define S(x) # x\nS(  a  +  b  )\n", "\"a + b\" $");
  checkPP("#define S(x) #x\nS(a/* c */b // d\n)\n", "\"a b\" $");
  checkPP("#define S(x) #x\nS()\n", "\"\" $");
  // '"' and '\' are escaped in string literals and character constants only.
  checkPP(
      "#define S(x) #x\nS(\"a\\n\" '\\\\' '\"' \\n L\"w\")\n",
      "\"\\\"a\\\\n\\\" '\\\\\\\\' '\\\"' \\n L\\\"w\\\"\" $");
  checkPP(
      "#define S(x) #x\nS(u\"a\\n\" u8\"b\" L'c' U'\\'')\n",
      "\"u\\\"a\\\\n\\\" u8\\\"b\\\" L'c' U'\\\\''\" $");
  // The argument is not macro-expanded.
  checkPP("#define S(x) #x\n#define X 1\nS(X)\n", "\"X\" $");
  checkPP("#define S(x) #x\n#define XS(x) S(x)\n#define X 1\nXS(X)\n", "\"1\" $");
  // White space comes from the invocation, not from the parameter list.
  checkPP("#define S(x) #x\n#define XS(x) S(x   +   x)\nXS(1)\n", "\"1 + 1\" $");
  // A final backslash would escape the closing quote: it is dropped with a warning.
  checkPPDiags("#define S(x) #x\nS(\\) S(a \\\\)\n", "\"\" \"a \\\\\" $", 0, 1);

  // The result is a string literal token.
  PPFixture f;
  PPFixture_init(&f, "#define S(x) #x\nS(a) S('\\0')\n");
  const Token *tok = PP_next(&f.pp);
  TEST_ASSERT(tok->kind == TOK_STRING && tok->flags == 0, "a string literal");
  SourceExpansionInfo expansion;
  TEST_ASSERT(
      SourceMgr_getExpansionInfo(&f.tsm.sm, tok->range.start, &expansion),
      "from a macro expansion");
  SourceBufferLineInfo info;
  TEST_ASSERT(
      SourceMgr_getLineInfo(
          &f.tsm.sm, SourceMgr_getSpellingLoc(&f.tsm.sm, tok->range.start), &info),
      "located");
  TEST_ASSERT(strcmp(info.physicalFileName->data, "<scratch space>") == 0, "in scratch space");
  PP_next(&f.pp);
  tok = PP_next(&f.pp);
  TEST_ASSERT(tok->kind == TOK_STRING, "a string literal");
  TEST_ASSERT(tok->flags == TOKEN_FLAG_HAS_ESCAPE, "with escapes");
  PPFixture_done(&f);
}

/// The tokens created by # and ## share scratch buffers, each on its own line.
static void test_scratch_buffers(void) {
  PPFixture f;
  // Long enough to need several scratch buffers.
  StringBuffer src;
  StringBuffer_initFromCString(&src, "#define S(x) #x\n#define C(a, b) a ## b\n");
  for (unsigned i = 0; i < 2000; ++i)
    StringBuffer_appendSprintf(&src, "S(s%u) C(c, %u)\n", i, i);
  StringBuffer_append(&src, "S(");
  for (unsigned i = 0; i < 5000; ++i)
    StringBuffer_pushBack(&src, 'x');
  StringBuffer_append(&src, ") S(y)\n");
  PPFixture_init(&f, src.data);

  SourceMgr *sm = &f.tsm.sm;
  unsigned buffers = 0;
  BufferID prevBuf = INVALID_BUFFER_ID;
  size_t prevLine = 0;
  char expected[16];
  for (unsigned i = 0; i < 2002; ++i) {
    for (unsigned j = 0; j < (i < 2000 ? 2 : 1); ++j) {
      const Token *tok;
      while ((tok = PP_next(&f.pp))->kind == TOK_WHITESPACE || tok->kind == TOK_EOL) {
      }
      if (i < 2000) {
        snprintf(expected, sizeof(expected), j ? "c%u" : "\"s%u\"", i);
        TEST_ASSERT(
            SMRange_size(tok->range) == strlen(expected) &&
                memcmp(tok->range.start, expected, strlen(expected)) == 0,
            "the spelling");
      }
      SMLoc spelling = SourceMgr_getSpellingLoc(sm, tok->range.start);
      SourceBufferLineInfo info;
      TEST_ASSERT(SourceMgr_getLineInfo(sm, spelling, &info), "located");
      TEST_ASSERT(strcmp(info.physicalFileName->data, "<scratch space>") == 0, "scratch space");
      // Each token is a whole line of its buffer.
      TEST_ASSERT(
          info.lineContents.data == spelling &&
              info.lineContents.length == SMRange_size(tok->range),
          "a line of its own");
      BufferID buf = SourceMgr_findBufferContainingLoc(sm, spelling);
      if (buf != prevBuf) {
        ++buffers;
        prevBuf = buf;
      } else {
        TEST_ASSERT(info.physicalLineNo == prevLine + 1, "the next line of the buffer");
      }
      prevLine = info.physicalLineNo;
    }
  }
  // About 26000 bytes of text in 4096-byte buffers, plus one for the long string literal.
  if (buffers < 3 || buffers > 12)
    printf("  %u scratch buffers\n", buffers);
  TEST_ASSERT(buffers >= 3 && buffers <= 12, "few buffers");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 0, "no diagnostics");
  StringBuffer_done(&src);
  PPFixture_done(&f);
}

/// The ## operator (C11 6.10.3.3).
static void test_paste(void) {
  const char *cat = "#define CAT(a, b) a ## b\n";
  const char *cases[][2] = {
      {"CAT(x, y)", "xy"},
      {"CAT(1, 2)", "12"},
      {"CAT(1, e) CAT(1e, +) CAT(0x, 1p)", "1e 1e+ 0x1p"},
      {"CAT(x,) CAT(, y) CAT(,)", "x y"},
      {"CAT(+, +) CAT(<, <=) CAT(-, >) CAT(%:, %:)", "++ <<= -> %:%:"},
      {"CAT(L, 'a') CAT(L, \"s\")", "L'a' L\"s\""},
      {"CAT(u, 'a') CAT(U, 'b') CAT(u, \"s\") CAT(U, \"t\") CAT(u8, \"v\")",
       "u'a' U'b' u\"s\" U\"t\" u8\"v\""},
      {"CAT(a b, c d) CAT(1 2,) CAT(, 3 4)", "a bc d 1 2 3 4"},
      // An argument is not macro-expanded as an operand.
      {"CAT(ONE, 2) XCAT(ONE, 2)", "ONE2 12"},
      // The result is rescanned.
      {"CAT(O, NE) CAT(X, CAT)(1, 2)", "1 12"},
      // A ## in an argument is not an operator.
      {"ID(a ## b)", "a ## b"},
  };
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
    StringBuffer src;
    StringBuffer_initFromCString(&src, cat);
    StringBuffer_append(&src, "#define XCAT(a, b) CAT(a, b)\n#define ONE 1\n#define ID(x) x\n");
    StringBuffer_append(&src, cases[i][0]);
    StringBuffer_append(&src, "\n");
    StringBuffer expected;
    StringBuffer_initFromCString(&expected, cases[i][1]);
    StringBuffer_append(&expected, expected.length ? " $" : "$");
    checkPP(src.data, expected.data);
    StringBuffer_done(&expected);
    StringBuffer_done(&src);
  }

  // Object-like macros.
  checkPP("#define AB a ## b\n#define HH # ## #\nAB HH\n", "ab ## $");
  checkPP("#define A x ## y ## z\nA\n", "xyz $");
  // The pasted name of the macro being expanded is painted.
  checkPP("#define F(x) F ## x\nF()\n", "F $");
  // With # operands.
  checkPP("#define W(x) L ## #x\nW(a b)\n", "L\"a b\" $");
}

/// Pasting that does not form a valid preprocessing token is an error; the operands are kept.
static void test_invalid_paste(void) {
  const char *cat = "#define CAT(a, b) a ## b\n";
  const char *cases[][2] = {
      {"CAT(+, -)", "+ -"},
      {"CAT(/, /)", "/ /"},
      {"CAT(/, *)", "/ *"},
      {"CAT(., .)", ". ."},
      {"CAT(x, \"s\")", "x \"s\""},
      {"CAT(a, \\)", "a \\"},
      {"CAT(\\, \\)", "\\ \\"},
      {"CAT(1, ##)", "1 ##"},
      // C11 has no u8 character constant, and a prefix is not an identifier.
      {"CAT(u8, 'a')", "u8 'a'"},
      {"CAT(u, u8\"x\")", "u u8\"x\""},
  };
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
    StringBuffer src;
    StringBuffer_initFromCString(&src, cat);
    StringBuffer_append(&src, cases[i][0]);
    StringBuffer_append(&src, "\n");
    StringBuffer expected;
    StringBuffer_initFromCString(&expected, cases[i][1]);
    StringBuffer_append(&expected, " $");
    checkPPDiags(src.data, expected.data, 1, 0);
    StringBuffer_done(&expected);
    StringBuffer_done(&src);
  }

  // A second ## is the right operand of the first one, like in Clang.
  checkPPDiags("#define A(x) x ## ## y\nA(1)\n", "1 ## y $", 1, 0);

  PPFixture f;
  PPFixture_init(&f, "#define CAT(a, b) a ## b\n  CAT(+, -)\n");
  StringBuffer out;
  StringBuffer_init(&out);
  PPFixture_run(&f, &out);
  TEST_ASSERT(
      TestSourceMgr_hasErrorAt(&f.tsm, 2, 3, "pasting formed '+-', an invalid preprocessing"),
      "reported at the invocation");
  StringBuffer_done(&out);
  PPFixture_done(&f);
}

/// \param f The fixture.
/// \return the next token of the preprocessor of \p f that is not white space or a new-line.
static const Token *nextSignificant(PPFixture *f) {
  const Token *tok;
  while ((tok = PP_next(&f->pp))->kind == TOK_WHITESPACE || tok->kind == TOK_EOL) {
  }
  return tok;
}

/// Check that the rest of the output of \p f is one TOK_OTHER token spelled as a byte-order mark.
///
/// \param f The fixture.
/// \return the start of the spelling of the token.
static SMLoc expectLastTokenBOM(PPFixture *f) {
  const Token *tok = nextSignificant(f);
  TEST_ASSERT(
      tok->kind == TOK_OTHER && SMRange_size(tok->range) == 3 &&
          memcmp(tok->range.start, BOM, 3) == 0,
      "one TOK_OTHER spelled as a byte-order mark");
  SMLoc spelling = SourceMgr_getSpellingLoc(&f->tsm.sm, tok->range.start);
  TEST_ASSERT(nextSignificant(f)->kind == TOK_EOF, "a single token");
  return spelling;
}

/// \param f The fixture.
/// \param loc A location in a buffer of the SourceMgr of \p f.
/// \return the buffer that contains \p loc.
static const SourceBuffer *bufferOf(PPFixture *f, SMLoc loc) {
  return SourceMgr_getBuffer(&f->tsm.sm, SourceMgr_findBufferContainingLoc(&f->tsm.sm, loc));
}

/// A byte-order mark made by ## is an ordinary character, also at the start of a scratch buffer.
static void test_paste_byte_order_mark(void) {
  const char *paste = "CAT(\xEF\xBB, \xBF)\n";
  StringBuffer src;
  StringBuffer_initFromCString(&src, "#define CAT(a, b) a ## b\n");
  StringBuffer_append(&src, paste);
  PPFixture f;
  PPFixture_init(&f, src.data);
  expectLastTokenBOM(&f);
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 0, "no diagnostics");
  PPFixture_done(&f);

  // Find the room left in the current scratch buffer after a first paste.
  PPFixture_init(&f, "#define CAT(a, b) a ## b\nCAT(a, b)\n");
  SMLoc first = SourceMgr_getSpellingLoc(&f.tsm.sm, nextSignificant(&f)->range.start);
  const SourceBuffer *scratch = bufferOf(&f, first);
  size_t left = (size_t)(BufferZ_getEnd(&scratch->buffer) - (first + 3)); // after "ab\n"
  TEST_ASSERT(left > 4, "room for a filler");

  // A paste of left - 3 characters and its new-line leave 2 bytes: the mark and its new-line
  // do not fit and go to the start of a new scratch buffer.
  StringBuffer_clear(&src);
  StringBuffer_append(&src, "CAT(a, ");
  for (size_t i = 1; i < left - 3; ++i)
    StringBuffer_pushBack(&src, 'b');
  StringBuffer_append(&src, ")\n");
  StringBuffer_append(&src, paste);
  PPFixture_startBuffer(&f, src.data, src.length, "test.c");
  const Token *filler = nextSignificant(&f);
  TEST_ASSERT(SMRange_size(filler->range) == left - 3, "the filler");
  TEST_ASSERT(
      bufferOf(&f, SourceMgr_getSpellingLoc(&f.tsm.sm, filler->range.start)) == scratch,
      "the filler fills the same scratch buffer");
  SMLoc bom = expectLastTokenBOM(&f);
  TEST_ASSERT(
      bom == BufferZ_getStart(&bufferOf(&f, bom)->buffer), "at the start of a scratch buffer");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 0, "no diagnostics");
  StringBuffer_done(&src);
  PPFixture_done(&f);
}

/// Variadic macros (C11 6.10.3p12, 6.10.3.1p2).
static void test_va_args(void) {
  const char *defs =
      "#define V(...) [__VA_ARGS__]\n"
      "#define V2(x, ...) <x|__VA_ARGS__>\n"
      "#define SV(...) #__VA_ARGS__\n"
      "#define PV(x, ...) x ## __VA_ARGS__\n";
  const char *cases[][2] = {
      {"V() V(a) V(a, b) V((a, b), c)", "[ ] [ a ] [ a , b ] [ ( a , b ) , c ]"},
      {"V(,) V( , , )", "[ , ] [ , , ]"},
      {"V2(1, 2) V2(1, 2, 3) V2(, )", "< 1 | 2 > < 1 | 2 , 3 > < | >"},
      {"SV(a, b ,c) SV() SV( a , b )", "\"a, b ,c\" \"\" \"a , b\""},
      {"PV(a, b, c) PV(a) PV(, b)", "ab , c a b"},
      // The variable arguments are macro-expanded, commas included.
      {"#define C a, b\nV(C) V2(1, C)", "[ a , b ] < 1 | a , b >"},
  };
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
    StringBuffer src;
    StringBuffer_initFromCString(&src, defs);
    StringBuffer_append(&src, cases[i][0]);
    StringBuffer_append(&src, "\n");
    StringBuffer expected;
    StringBuffer_initFromCString(&expected, cases[i][1]);
    StringBuffer_append(&expected, " $");
    // PV(a) has no variable arguments, which C11 requires: a warning.
    checkPPDiags(src.data, expected.data, 0, strstr(cases[i][0], "PV(a)") ? 1 : 0);
    StringBuffer_done(&expected);
    StringBuffer_done(&src);
  }

  // At least one argument for '...' (C11 6.10.3p4): an empty one is supplied, with a warning.
  checkPPDiags("#define V2(x, ...) <x|__VA_ARGS__>\nV2(1) V2()\n", "< 1 | > < | > $", 0, 2);
  checkPPDiags("#define V3(a, b, ...) 1\nV3(1)\n", "$", 1, 0);
}

/// __VA_ARGS__ may only appear in the replacement list of a variadic macro (C11 6.10.3p5).
static void test_va_args_misuse(void) {
  checkPPDiags("#define X __VA_ARGS__\nX\n", "__VA_ARGS__ $", 0, 1);
  checkPPDiags("#define F(x) x __VA_ARGS__\n", "", 0, 1);
  checkPPDiags("int __VA_ARGS__;\n", "int __VA_ARGS__ ; $", 0, 1);
  checkPPDiags("#define __VA_ARGS__ 1\n", "", 0, 1);
  checkPPDiags("#define G(__VA_ARGS__) 1\n", "", 0, 1);
  // Allowed in a variadic macro, and in its arguments when they come from it.
  checkPPDiags("#define V(...) __VA_ARGS__\n#define W(...) V(__VA_ARGS__)\nW(1)\n", "1 $", 0, 0);
}

/// The warning for an invocation of a variadic macro without variable arguments.
#define NO_VA_ARGS "ISO C requires at least one argument for the \"...\" in a variadic macro"

/// The GNU comma rule: in a variadic macro, `, ## __VA_ARGS__` (or the named variable
/// arguments) is not a paste. The comma is removed when the variable arguments are omitted, and
/// kept, followed by the unexpanded arguments, otherwise.
static void test_comma_paste(void) {
  const char *defs =
      "#define EMPTY\n"
      "#define f(a, args...) k(a, ## args)\n"
      "#define e(fmt, ...) p(fmt, ## __VA_ARGS__)\n"
      "#define g(...) x(a, ## __VA_ARGS__)\n"
      "#define h(args...) y(a,##args)\n"
      "#define m(a, ...) q(a , ## __VA_ARGS__ , z)\n"
      "#define n(a, b...) r(a ## b) s(b ## a) t(, ## a) u(a, ## b ## c)\n"
      "#define c(a, args...) k(a, ## args ## _t)\n"
      "#define R(...) __VA_ARGS__, ## __VA_ARGS__\n"
      "#define STR(x) #x\n"
      "#define XSTR(x) STR(x)\n"
      "#define ew(fmt, ...) p(fmt , ## __VA_ARGS__)\n"
      "#define gw(...) x(a , ## __VA_ARGS__)\n"
      "#define U(x, ...) u(x ## , ## __VA_ARGS__)\n"
      "#define N(x, args...) u(x ## , ## args)\n";
  static const PPRow rows[] = {
      {"named",
       "f(1) f(1,) f(1, EMPTY) f(1, 2) f(1, 2, 3)\n",
       "warning 1:4 " NO_VA_ARGS,
       "k ( 1 ) k ( 1 , ) k ( 1 , ) k ( 1 , 2 ) k ( 1 , 2 , 3 ) $"},
      {"__VA_ARGS__",
       "e(1) e(1,) e(1, EMPTY) e(1, 2)\n",
       "warning 1:4 " NO_VA_ARGS,
       "p ( 1 ) p ( 1 , ) p ( 1 , ) p ( 1 , 2 ) $"},
      {"only __VA_ARGS__",
       "g() g( ) g(EMPTY) g(1) g(,)\n",
       "",
       "x ( a ) x ( a ) x ( a , ) x ( a , 1 ) x ( a , , ) $"},
      {"only named", "h() h(EMPTY) h(1)\n", "", "y ( a ) y ( a , ) y ( a , 1 ) $"},
      {"followed by more",
       "m(1) m(1,) m(1,2)\n",
       "warning 1:4 " NO_VA_ARGS,
       "q ( 1 , z ) q ( 1 , , z ) q ( 1 , 2 , z ) $"},
      {"not expanded before the rescan", "f(1, f(2))\n", "", "k ( 1 , f ( 2 ) ) $"},
      {"expanded and unexpanded", "R(R(1))\n", "", "1 , 1 , R ( 1 ) $"},
      {"other pastes, omitted",
       "n(1)\n",
       "warning 1:4 " NO_VA_ARGS " / "
       "error 1:1 pasting formed ',1', an invalid preprocessing token / "
       "note defs.c## a) u(a, ## b ## c) expanded from macro 'n' / "
       "error 1:1 pasting formed ',c', an invalid preprocessing token / "
       "note defs.c## c) expanded from macro 'n'",
       "r ( 1 ) s ( 1 ) t ( , 1 ) u ( 1 , c ) $"},
      {"other pastes",
       "n(1,2)\n",
       "error 1:1 pasting formed ',1', an invalid preprocessing token / "
       "note defs.c## a) u(a, ## b ## c) expanded from macro 'n'",
       "r ( 12 ) s ( 21 ) t ( , 1 ) u ( 1 , 2c ) $"},
      {"other pastes, empty", "n(,2)\n", "", "r ( 2 ) s ( 2 ) t ( , ) u ( , 2c ) $"},
      {"another paste after", "c(1,x) c(1,x y)\n", "", "k ( 1 , x_t ) k ( 1 , x y_t ) $"},
      {"another paste after, omitted",
       "c(1)\n",
       "warning 1:4 " NO_VA_ARGS " / "
       "error 1:1 pasting formed ',_t', an invalid preprocessing token / "
       "note defs.c## _t) expanded from macro 'c'",
       "k ( 1 , _t ) $"},
      // The record of an invocation is reused: omission does not carry over to the next one.
      {"one invocation after another",
       "f(1) f(1,) f(1)\n",
       "warning 1:4 " NO_VA_ARGS " / warning 1:15 " NO_VA_ARGS,
       "k ( 1 ) k ( 1 , ) k ( 1 ) $"},
      // Stringified, so that the white space is visible. A kept comma is followed by white space
      // if the variable arguments were written after white space; a removed comma takes the
      // white space before it along.
      {"white space, __VA_ARGS__",
       "XSTR(ew(a)) XSTR(ew(a, b)) XSTR(ew(a,b))\n",
       "warning 1:10 " NO_VA_ARGS,
       "\"p(a)\" \"p(a , b)\" \"p(a ,b)\" $"},
      {"white space, named",
       "XSTR(f(1)) XSTR(f(1, 2)) XSTR(f(1,2)) XSTR(f(1 , 2))\n",
       "warning 1:9 " NO_VA_ARGS,
       "\"k(1)\" \"k(1, 2)\" \"k(1,2)\" \"k(1, 2)\" $"},
      {"white space, only __VA_ARGS__",
       "XSTR(gw()) XSTR(gw(1)) XSTR(gw( 1 ))\n",
       "",
       "\"x(a)\" \"x(a ,1)\" \"x(a , 1)\" $"},
      {"white space, another paste after", "XSTR(c(1, x y))\n", "", "\"k(1, x y_t)\" $"},
      // `x ## , ## __VA_ARGS__`: with the variable arguments omitted, the comma is removed before
      // it is pasted with x; otherwise x and the comma are pasted, which is invalid.
      {"pasted before, __VA_ARGS__",
       "U(b) U(b,c) U(,c) U() U(b,) U(,)\n",
       "warning 1:4 " NO_VA_ARGS " / "
       "error 1:6 pasting formed 'b,', an invalid preprocessing token / "
       "note defs.c## , ## __VA_ARGS__) expanded from macro 'U' / "
       "warning 1:21 " NO_VA_ARGS " / "
       "error 1:23 pasting formed 'b,', an invalid preprocessing token / "
       "note defs.c## , ## __VA_ARGS__) expanded from macro 'U'",
       "u ( b ) u ( b , c ) u ( , c ) u ( ) u ( b , ) u ( , ) $"},
      {"pasted before, named",
       "N(b) N(b,c) N(,c) N() N(b,) N(,)\n",
       "warning 1:4 " NO_VA_ARGS " / "
       "error 1:6 pasting formed 'b,', an invalid preprocessing token / "
       "note defs.c## , ## args) expanded from macro 'N' / "
       "warning 1:21 " NO_VA_ARGS " / "
       "error 1:23 pasting formed 'b,', an invalid preprocessing token / "
       "note defs.c## , ## args) expanded from macro 'N'",
       "u ( b ) u ( b , c ) u ( , c ) u ( ) u ( b , ) u ( , ) $"},
  };
  checkPPRowsAfterDefs(defs, rows, COUNT_OF(rows));
}

/// EXAMPLE 3 of C11 6.10.3.5, without the #undef (x is defined as 2 directly).
static void test_example3(void) {
  checkPP(
      "#define x 2\n"
      "#define f(a) f(x * (a))\n"
      "#define g f\n"
      "#define z z[0]\n"
      "#define h g(~\n"
      "#define m(a) a(w)\n"
      "#define w 0,1\n"
      "#define t(a) a\n"
      "#define p() int\n"
      "#define q(x) x\n"
      "#define r(x,y) x ## y\n"
      "#define str(x) # x\n"
      "f(y+1) + f(f(z)) % t(t(g)(0) + t)(1);\n"
      "g(x+(3,4)-w) | h 5) & m\n"
      "(f)^m(m);\n"
      "p() i[q()] = { q(1), r(2,3), r(4,), r(,5), r(,) };\n"
      "char c[2][6] = { str(hello), str() };\n",
      "f ( 2 * ( y + 1 ) ) + f ( 2 * ( f ( 2 * ( z [ 0 ] ) ) ) ) % f ( 2 * ( 0 ) ) + t ( 1 ) ; $ "
      "f ( 2 * ( 2 + ( 3 , 4 ) - 0 , 1 ) ) | f ( 2 * ( ~ 5 ) ) & f ( 2 * ( 0 , 1 ) ) ^ m ( 0 , "
      "1 ) ; $ "
      "int i [ ] = { 1 , 23 , 4 , 5 , } ; $ "
      "char c [ 2 ] [ 6 ] = { \"hello\" , \"\" } ; $");
}

/// EXAMPLE 4 of C11 6.10.3.5, without the #include.
static void test_example4(void) {
  checkPP(
      "#define str(s) # s\n"
      "#define xstr(s) str(s)\n"
      "#define debug(s, t) printf(\"x\" # s \"= %d, x\" # t \"= %s\", \\\n"
      "    x ## s, x ## t)\n"
      "#define INCFILE(n) vers ## n\n"
      "#define glue(a, b) a ## b\n"
      "#define xglue(a, b) glue(a, b)\n"
      "#define HIGHLOW \"hello\"\n"
      "#define LOW LOW \", world\"\n"
      "debug(1, 2);\n"
      "fputs(str(strncmp(\"abc\\0d\", \"abc\", '\\4') // this goes away\n"
      "    == 0) str(: @\\n), s);\n"
      "xstr(INCFILE(2).h)\n"
      "glue(HIGH, LOW);\n"
      "xglue(HIGH, LOW)\n",
      "printf ( \"x\" \"1\" \"= %d, x\" \"2\" \"= %s\" , x1 , x2 ) ; $ "
      "fputs ( \"strncmp(\\\"abc\\\\0d\\\", \\\"abc\\\", '\\\\4') == 0\" \": @\\n\" , s ) ; $ "
      "\"vers2.h\" $ "
      "\"hello\" ; $ "
      "\"hello\" \", world\" $");
}

/// EXAMPLE 5 of C11 6.10.3.5: placemarkers.
static void test_example5(void) {
  checkPP(
      "#define t(x,y,z) x ## y ## z\n"
      "int j[] = { t(1,2,3), t(,4,5), t(6,,7), t(8,9,),\n"
      "    t(10,,), t(,11,), t(,,12), t(,,) };\n",
      "int j [ ] = { 123 , 45 , 67 , 89 , $ 10 , 11 , 12 , } ; $");
}

/// EXAMPLE 7 of C11 6.10.3.5: variadic macros.
static void test_example7(void) {
  checkPP(
      "#define debug(...) fprintf(stderr, __VA_ARGS__)\n"
      "#define showlist(...) puts(#__VA_ARGS__)\n"
      "#define report(test, ...) ((test)?puts(#test):\\\n"
      "    printf(__VA_ARGS__))\n"
      "debug(\"Flag\");\n"
      "debug(\"X = %d\\n\", x);\n"
      "showlist(The first, second, and third items.);\n"
      "report(x>y, \"x is %d but y is %d\", x, y);\n",
      "fprintf ( stderr , \"Flag\" ) ; $ "
      "fprintf ( stderr , \"X = %d\\n\" , x ) ; $ "
      "puts ( \"The first, second, and third items.\" ) ; $ "
      "( ( x > y ) ? puts ( \"x>y\" ) : printf ( \"x is %d but y is %d\" , x , y ) ) ; $");
}

/// The EXAMPLE of C11 6.10.3.3p4: a ## produced by ## is not an operator.
static void test_hash_hash_example(void) {
  checkPP(
      "#define hash_hash # ## #\n"
      "#define mkstr(a) # a\n"
      "#define in_between(a) mkstr(a)\n"
      "#define join(c, d) in_between(c hash_hash d)\n"
      "char p[] = join(x, y);\n",
      "char p [ ] = \"x ## y\" ; $");
}

int test_pp_ops_main(void) {
  printf("Running PP operator tests...\n");
  PPFixture_runIsolated(test_stringify, "# operator");
  PPFixture_runIsolated(test_scratch_buffers, "scratch buffers");
  PPFixture_runIsolated(test_paste, "## operator");
  PPFixture_runIsolated(test_invalid_paste, "invalid ##");
  PPFixture_runIsolated(test_paste_byte_order_mark, "a byte-order mark made by ##");
  PPFixture_runIsolated(test_va_args, "__VA_ARGS__");
  PPFixture_runIsolated(test_va_args_misuse, "__VA_ARGS__ misuse");
  PPFixture_runIsolated(test_comma_paste, "the comma before ## __VA_ARGS__");
  PPFixture_runIsolated(test_example3, "C11 6.10.3.5 EXAMPLE 3");
  PPFixture_runIsolated(test_example4, "C11 6.10.3.5 EXAMPLE 4");
  PPFixture_runIsolated(test_example5, "C11 6.10.3.5 EXAMPLE 5");
  PPFixture_runIsolated(test_example7, "C11 6.10.3.5 EXAMPLE 7");
  PPFixture_runIsolated(test_hash_hash_example, "C11 6.10.3.3 EXAMPLE");
  TEST_PASS();
  return 0;
}
