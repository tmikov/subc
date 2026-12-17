/// \file test_pp_macros.c
/// Tests for the PP module: macro definition and invocation, rescanning, diagnostics, #line and
/// the lifecycle. The # and ## operators and __VA_ARGS__ are tested in test_pp_ops.c.
///
/// Every test function runs in a forked child (see PPFixture_runIsolated()), because several of
/// the bugs these tests guard against crashed the preprocessor.

#include "PPFixture.h"
#include "test_common.h"

#include <string.h>

/// Object-like and function-like macros, and identifiers that are not invocations.
static void test_basic(void) {
  checkPP("#define N 10\nint a[N];\n", "int a [ 10 ] ; $");
  checkPP("#define E\nE x E\n", "x $");
  checkPP("#define F(x) [x]\nF(1) F (2) F\t( 3 )\n", "[ 1 ] [ 2 ] [ 3 ] $");
  checkPP("#define F() 1\nF() F( )\n", "1 1 $");
  // Nested parentheses and commas inside them.
  checkPP("#define F(a, b) <a|b>\nF((1, 2), [3])\n", "< ( 1 , 2 ) | [ 3 ] > $");
  // Empty arguments.
  checkPP("#define F(a, b) <a|b>\nF(,) F(1,) F(,2)\n", "< | > < 1 | > < | 2 > $");
  checkPP("#define F(x) [x]\nF()\n", "[ ] $");
  // Directive lines and blank lines produce no tokens.
  checkPP("\n  \n#define X 1\n  X\n\n", "1 $");
  checkPP("a\n#\nb\n", "a $ b $");
}

/// A function-like macro name not followed by '(' is an ordinary identifier. This used to fail
/// an assertion in the lookahead.
static void test_name_without_lparen(void) {
  checkPP("#define F(x) x\nF + 1\n", "F + 1 $");
  checkPP("#define F(x) x\nF\n", "F $");
  checkPP("#define F(x) x\nF", "F");
  checkPP("#define F(x) x\nF F F(1) F\n", "F F 1 F $");
  checkPP("#define F(x) x\n#define G F\nG + G(2)\n", "F + 2 $");
}

/// An empty replacement list of a function-like macro used to fail an assertion.
static void test_empty_function_like(void) {
  checkPP("#define UNUSED(x)\nUNUSED(1) a UNUSED(b c)\n", "a $");
  checkPP("#define V(...)\nV() V(1, 2)\n", "$");
}

/// Long arguments used to be copied from a vector into itself while it was reallocated. That
/// use-after-free went unnoticed without ASan: this test detects the old bug only in a sanitizer
/// build.
static void test_long_arguments(void) {
  checkPP(
      "#define F(x) x\nF(a b c d e f g h i j k l m n o p q r s t u v w x y z)\n",
      "a b c d e f g h i j k l m n o p q r s t u v w x y z $");
  checkPP(
      "#define F(x, y) y x y\nF(a b c d e f g h, 1 2 3 4 5 6 7 8 9)\n",
      "1 2 3 4 5 6 7 8 9 a b c d e f g h 1 2 3 4 5 6 7 8 9 $");
}

/// The arguments are expanded before the macro is disabled (C11 6.10.3.1).
static void test_nested_invocations(void) {
  checkPP("#define F(x) [x]\nF(F(1))\n", "[ [ 1 ] ] $");
  checkPP("#define F(x) [x]\nF(F(F(1)) F(2))\n", "[ [ [ 1 ] ] [ 2 ] ] $");
  checkPP("#define F(x) [x]\n#define G(x) F(x)\nG(G(1))\n", "[ [ 1 ] ] $");
  // But not when the invocation is in the replacement list.
  checkPP("#define F(x) F(x)\nF(F(1))\n", "F ( F ( 1 ) ) $");
}

/// An identifier that is not replaced because its macro is being expanded is never replaced
/// again ("painted blue", C11 6.10.3.4p2).
static void test_blue_paint(void) {
  checkPP("#define foo a foo\n#define bar(x) x\nbar(foo)\n", "a foo $");
  checkPP("#define foo foo\nfoo\n", "foo $");
  checkPP("#define f(x) x f\nf(1)(2)\n", "1 f ( 2 ) $");
  checkPP("#define F(x) x f\n#define f(x) x F\nF(1)(2)(3)\n", "1 2 3 f $");
  // A painted name passed to another macro stays painted.
  checkPP("#define id(x) x\n#define a id(a)\na\nid(a)\n", "a $ a $");
  // C11 6.10.3.4p4: the expansion may end before the arguments of an invocation in it.
  checkPP("#define f(a) a*g\n#define g(a) f(a)\nf(2)(9)\n", "2 * 9 * g $");
}

/// The search for the '(' of an invocation must stop at the end of an argument being
/// pre-expanded.
static void test_lparen_at_argument_end(void) {
  checkPP("#define F(x) [x]\n#define G(y) <y>\nF(G)(1)\n", "[ G ] ( 1 ) $");
  checkPP("#define F(a,b) [a|b]\n#define G(y) <y>\nF(G,(3))\n", "[ G | ( 3 ) ] $");
  // An argument that expands to an unterminated invocation is an error.
  checkPPDiags("#define F(x) [x]\n#define G(y) <y>\n#define H G(\nF(H 1) )\n", "[ ] ) $", 1, 0);
  // Outside of arguments, the search may leave the replacement list.
  checkPP("#define F(x) [x]\n#define G F\nG(1)\n", "[ 1 ] $");
  checkPP("#define F(x) [x]\n#define G(x) x F\nG(1)(2)\n", "1 [ 2 ] $");
}

/// New-lines inside an invocation are white space (C11 6.10.3p10).
static void test_newlines_in_invocation(void) {
  checkPP("#define F(x) [x]\nF\n(7)\n", "[ 7 ] $");
  checkPP("#define F(x) [x]\nF\n\n  \n  (7) a\nb\n", "[ 7 ] a $ b $");
  checkPP("#define F(a, b) [a|b]\nF(1,\n2\n)\n", "[ 1 | 2 ] $");
  checkPP("#define S(x) #x\nS(a\nb) S(\na\n)\n", "\"a b\" \"a\" $");
  // Not an invocation: the new-line comes back.
  checkPP("#define F(x) [x]\nF\n+ 1\n", "F $ + 1 $");
  // A directive ends the search for '(', and is executed (like GCC and Clang).
  checkPP("#define F(x) [x]\nF\n#define Y 1\n(Y)\n", "F $ ( 1 ) $");
  // A directive inside the arguments is executed.
  checkPP("#define F(x) [x]\nF(1\n#define Y 2\nY)\nY\n", "[ 1 2 ] $ 2 $");
}

/// Check that the expansion of the source \p src starts with a token whose macro invocation
/// location is at \p line, \p column.
static void
checkInvocationLoc(const char *src, const char *spelling, unsigned line, unsigned column) {
  PPFixture f;
  PPFixture_init(&f, src);
  const Token *tok;
  while ((tok = PP_next(&f.pp))->kind == TOK_WHITESPACE || tok->kind == TOK_EOL) {
  }
  TEST_ASSERT(
      SMRange_size(tok->range) == strlen(spelling) &&
          memcmp(tok->range.start, spelling, strlen(spelling)) == 0,
      "unexpected first token");
  SourceExpansionInfo expansion;
  TEST_ASSERT(
      SourceMgr_getExpansionInfo(&f.tsm.sm, tok->range.start, &expansion),
      "the token must come from an expansion");
  SourceBufferLineInfo info;
  TEST_ASSERT(
      SourceMgr_getLineInfo(
          &f.tsm.sm, SourceMgr_getExpansionLoc(&f.tsm.sm, tok->range.start), &info),
      "the invocation must be located");
  unsigned actualColumn = (unsigned)(info.loc - info.lineContents.data) + 1;
  if (info.logicalLineNo != line || actualColumn != column) {
    printf("  expected %u:%u, got %zu:%u\n", line, column, info.logicalLineNo, actualColumn);
    TEST_FAIL("unexpected invocation location");
  }
  while (PP_next(&f.pp)->kind != TOK_EOF) {
  }
  PPFixture_done(&f);
}

/// The expansion location of a token is the location of the outermost invocation in the source.
static void test_invocation_location(void) {
  checkInvocationLoc("#define F(x) [x]\n  F(1)\n", "[", 2, 3);
  checkInvocationLoc("#define F(x) [x]\n#define G(x) F(x)\n G(1)\n", "[", 3, 2);
  // The name comes from a replacement list, the '(' from the source.
  checkInvocationLoc("#define F(x) [x]\n#define G F\n\n\n G(1)\n", "[", 5, 2);
  checkInvocationLoc("#define F(x) [x]\n#define G F\n\n\n G\n(1)\n", "[", 5, 2);
  checkInvocationLoc("#define F(x) [x]\n#define G() F\nG()(1)\n", "[", 3, 1);
}

/// The number of arguments.
static void test_argument_count(void) {
  // F(,) has two arguments.
  checkPPDiags("#define F(x) [x]\nF(,) a\n", "a $", 1, 0);
  checkPPDiags("#define F(x) [x]\nF(1, 2) a\n", "a $", 1, 0);
  checkPPDiags("#define F() 1\nF(x)\n", "$", 1, 0);
  checkPPDiags("#define F(a, b) 1\nF()\n", "$", 1, 0);
  checkPPDiags("#define F(a, b, c) 1\nF(1, 2)\n", "$", 1, 0);
  checkPP("#define F(a, b, c) <a|b|c>\nF(,,)\n", "< | | > $");

  PPFixture f;
  PPFixture_init(&f, "#define F(x) [x]\nF(1,\n  2, 3) a\n");
  StringBuffer out;
  StringBuffer_init(&out);
  PPFixture_run(&f, &out);
  TEST_ASSERT(
      TestSourceMgr_hasErrorAt(&f.tsm, 3, 3, "too many arguments"),
      "too many arguments: at the first extra argument");
  StringBuffer_done(&out);
  PPFixture_done(&f);

  PPFixture_init(&f, "#define F(a, b) 1\n F(1  )\n");
  StringBuffer_init(&out);
  PPFixture_run(&f, &out);
  TEST_ASSERT(TestSourceMgr_hasErrorAt(&f.tsm, 2, 7, "too few arguments"), "too few: at ')'");
  StringBuffer_done(&out);
  PPFixture_done(&f);
}

/// An unterminated invocation is reported at its macro name. When the name comes from a
/// replacement list, its file location is the outermost invocation.
static void test_unterminated_invocation(void) {
  PPFixture f;
  PPFixture_init(&f, "#define G F\n#define F(a) a\nint x;\n G(1\n");
  StringBuffer out;
  StringBuffer_init(&out);
  PPFixture_run(&f, &out);
  TEST_ASSERT(strcmp(out.data, "int x ; $") == 0, "the invocation is dropped");
  TEST_ASSERT(TestSourceMgr_hasExactlyNErrors(&f.tsm, 1), "one error");
  TEST_ASSERT(
      TestSourceMgr_hasErrorAt(&f.tsm, 4, 2, "unterminated function-like macro invocation"),
      "reported at the invocation");
  StringBuffer_done(&out);
  PPFixture_done(&f);

  checkPPDiags("#define F(x) x\nF(", "", 1, 0);
  checkPPDiags("#define F(x) x\nF((1)\n", "", 1, 0);
}

/// Redefinitions (C11 6.10.3p2), with the examples of C11 6.10.3.5p7.
static void test_redefinition(void) {
  checkPP(
      "#define OBJ_LIKE (1-1)\n"
      "#define OBJ_LIKE /* white space */ (1-1) /* other */\n"
      "#define FUNC_LIKE(a) ( a )\n"
      "#define FUNC_LIKE( a )( /* note the white space */ \\\n"
      "a /* other stuff on this line\n"
      "*/ )\n"
      "OBJ_LIKE FUNC_LIKE(2)\n",
      "( 1 - 1 ) ( 2 ) $");

  const char *base = "#define OBJ_LIKE (1-1)\n#define FUNC_LIKE(a) ( a )\n";
  const char *invalid[] = {
      "#define OBJ_LIKE (0)\n",
      "#define OBJ_LIKE (1 - 1)\n",
      "#define FUNC_LIKE(b) ( a )\n",
      "#define FUNC_LIKE(b) ( b )\n",
      "#define OBJ_LIKE() (1-1)\n",
      "#define FUNC_LIKE(a, ...) ( a )\n",
  };
  for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
    StringBuffer src;
    StringBuffer_initFromCString(&src, base);
    StringBuffer_append(&src, invalid[i]);
    checkPPDiags(src.data, "", 0, 1);
    StringBuffer_done(&src);
  }

  // Parameters spelled differently but unused in the replacement list.
  checkPPDiags("#define F(a) 1\n#define F(b) 1\n", "", 0, 1);
  // The new definition replaces the old one.
  checkPPDiags("#define X 1\n#define X 2\nX\n", "2 $", 0, 1);

  // Redefining the invoked macro inside its own arguments: the invocation keeps the old
  // definition, and the new one is used from then on, even in those arguments (as in GCC).
  PPFixture f;
  PPFixture_init(&f, "#define F(x) [x]\nF(1\n#define F(x) {x}\nF(2))\nF(3)\n");
  StringBuffer out;
  StringBuffer_init(&out);
  PPFixture_run(&f, &out);
  TEST_ASSERT(strcmp(out.data, "[ 1 { 2 } ] $ { 3 } $") == 0, "redefined inside its arguments");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 2, "a warning and a note");
  TEST_ASSERT(TestSourceMgr_hasWarningAt(&f.tsm, 3, 9, "'F' macro redefined"), "the warning");
  CapturedDiagnostic *note = TestSourceMgr_getDiagnostic(&f.tsm, 1);
  TEST_ASSERT(
      note->kind == DIAG_KIND_NOTE && note->line == 1 && note->column == 9 &&
          strcmp(note->message, "previous definition is here") == 0,
      "the note");
  StringBuffer_done(&out);
  PPFixture_done(&f);
}

/// Errors in #define.
static void test_define_errors(void) {
  checkPPDiags("#define\nx\n", "x $", 1, 0);
  checkPPDiags("#define 1\nx\n", "x $", 1, 0);
  checkDiagsOutput("#define\nx\n", "error 1:8 macro name missing", "x $");
  checkDiagsOutput("#define", "error 1:8 macro name missing", "");
  checkDiagsOutput("#define 1\nx\n", "error 1:9 macro name must be an identifier", "x $");
  checkPPDiags("#define F(x, x) x\nF(1)\n", "F ( 1 ) $", 1, 0);
  checkPPDiags("#define F(x\nF(1)\n", "F ( 1 ) $", 1, 0);
  checkPPDiags("#define F(1) x\nF(1)\n", "F ( 1 ) $", 1, 0);
  checkPPDiags("#define F(..., x) x\nF(1)\n", "F ( 1 ) $", 1, 0);
  checkPPDiags("#define F(x) #y\nF(1)\n", "F ( 1 ) $", 1, 0);
  checkPPDiags("#define X ## a\nX\n", "X $", 1, 0);
  checkPPDiags("#define X a ##\nX\n", "X $", 1, 0);
  checkPPDiags("#define X(a) a ##\nX(1)\n", "X ( 1 ) $", 1, 0);
  // A failed definition leaves the previous one alone.
  checkPPDiags("#define X 1\n#define X ## 2\nX\n", "1 $", 1, 0);
  // An object-like macro needs white space after the name.
  checkPPDiags("#define X+1\nX\n", "+ 1 $", 0, 1);
  checkPPDiags("#bad\n#frobnicate x\na\n", "a $", 2, 0);
}

/// Variable arguments named by a parameter written `name...` (a GNU extension).
static void test_named_variadic(void) {
  static const PPRow rows[] = {
      {"named and stringified",
       "#define f(a, args...) g(a, args) h(#args)\nf(1) f(1, 2, 3) f(1,)\n",
       "warning 2:4 ISO C requires at least one argument for the \"...\" in a variadic macro",
       "g ( 1 , ) h ( \"\" ) g ( 1 , 2 , 3 ) h ( \"2, 3\" ) g ( 1 , ) h ( \"\" ) $"},
      {"the only parameter",
       "#define v(args...) args\nv() v(1,2) v((a,b),c)\n",
       "",
       "1 , 2 ( a , b ) , c $"},
      {"white space before '...'", "#define w(args ...) [args]\nw(x)\n", "", "[ x ] $"},
      {"__VA_ARGS__ is an ordinary identifier",
       "#define v(args...) __VA_ARGS__ args\nv(1)\n",
       "warning 1:20 __VA_ARGS__ can only appear in the expansion of a variadic macro",
       "__VA_ARGS__ 1 $"},
      {"not the last parameter",
       "#define z(args..., b) args\n",
       "error 1:18 expected ')' after '...' in macro parameter list",
       ""},
      {"duplicated name",
       "#define r(a, a...) 1\n",
       "error 1:14 duplicated macro parameter name 'a'",
       ""},
      {"the same definition", "#define s(x...) x\n#define s(x...) x\n", "", ""},
      {"another name",
       "#define s(x...) x\n#define s(y...) y\n",
       "warning 2:9 's' macro redefined / note 1:9 previous definition is here",
       ""},
      {"another name, unused",
       "#define s(x...) 1\n#define s(y...) 1\n",
       "warning 2:9 's' macro redefined / note 1:9 previous definition is here",
       ""},
      {"named, then __VA_ARGS__",
       "#define s(x...) 1\n#define s(...) 1\n",
       "warning 2:9 's' macro redefined / note 1:9 previous definition is here",
       ""},
      {"__VA_ARGS__, then named",
       "#define s(...) 1\n#define s(x...) 1\n",
       "warning 2:9 's' macro redefined / note 1:9 previous definition is here",
       ""},
      {"named __VA_ARGS__",
       "#define m(__VA_ARGS__...) [__VA_ARGS__]\nm(1, 2)\n",
       "warning 1:11 __VA_ARGS__ can only appear in the expansion of a variadic macro",
       "[ 1 , 2 ] $"},
      {"pasted", "#define n(a, b...) a ## b\nn(x, y z)\n", "", "xy z $"},
      {"stringified with a string",
       "#define c(x...) #x\nc( a , \"b\" )\n",
       "",
       "\"a , \\\"b\\\"\" $"},
  };
  checkPPRows(rows, COUNT_OF(rows));
}

/// #line and line markers (C11 6.10.4).
static void test_line_directive(void) {
  PPFixture f;
  PPFixture_init(&f, "#line 010\na\n# 09 \"x.c\"\nb\n#line 0\nc\n#line 0x10\nd\n");
  const Token *tok;
  unsigned lines[4];
  unsigned n = 0;
  while ((tok = PP_next(&f.pp))->kind != TOK_EOF) {
    if (tok->kind != TOK_IDENT)
      continue;
    SourceBufferLineInfo info;
    TEST_ASSERT(SourceMgr_getLineInfo(&f.tsm.sm, tok->range.start, &info), "located");
    TEST_ASSERT(n < 4, "four identifiers");
    lines[n++] = (unsigned)info.logicalLineNo;
  }
  TEST_ASSERT(n == 4, "four identifiers");
  TEST_ASSERT(lines[0] == 10, "010 is decimal");
  TEST_ASSERT(lines[1] == 9, "09 is valid");
  TEST_ASSERT(lines[2] == 11 && lines[3] == 13, "invalid directives are ignored");
  TEST_ASSERT(TestSourceMgr_hasErrorAt(&f.tsm, 10, 7, "between 1 and 2147483647"), "#line 0");
  TEST_ASSERT(TestSourceMgr_hasErrorAt(&f.tsm, 12, 7, "simple digit sequence"), "#line 0x10");
  PPFixture_done(&f);

  checkPPDiags("#line 10u\n#line 2147483648\n#line 1.0\n#line x\n", "", 4, 0);
  // 4294967300 wraps to 4 in 32 bits; it must be rejected whatever the width of size_t.
  checkPPDiags("#line 4294967300\n#line 18446744073709551620\n", "", 2, 0);
  checkPPDiags("#line 2147483647\n#line 1 \"a.c\"\n#line 5 \"a\\x41.c\"\n", "", 0, 0);
  checkPPDiags("#line 1 L\"a.c\"\n#line 1 a.c\n#line 1 \"a.c\" x\n", "", 2, 1);
  // Line markers may have flags after the file name (as in GCC and Clang output).
  checkPPDiags(
      "# 1 \"<built-in>\" 1\n# 1 \"<built-in>\" 3\n# 1 \"a.c\" 2\n# 1 \"a.c\" 1 3 4\n"
      "# 1 \"a.c\" 2 3\n# 1 \"a.c\" 4\n# 1 \"a.c\"\t3  /* c */ 4 // c\n",
      "",
      0,
      0);
  const char *badFlags[] = {
      "# 1 \"a.c\" 5\n",
      "# 1 \"a.c\" 0\n",
      "# 1 \"a.c\" 01\n",
      "# 1 \"a.c\" 1 2\n",
      "# 1 \"a.c\" 3 1\n",
      "# 1 \"a.c\" 3 3\n",
      "# 1 \"a.c\" x\n",
      "# 1 \"a.c\" 1x\n",
      "# 1 2\n",
  };
  for (size_t i = 0; i < sizeof(badFlags) / sizeof(badFlags[0]); ++i)
    checkPPDiags(badFlags[i], "", 1, 0);
  // #line takes no flags.
  checkPPDiags("#line 1 \"a.c\" 1\n", "", 0, 1);

  // The mapping of a line marker with flags is applied, and that of an invalid one is dropped.
  PPFixture_init(&f, "# 7 \"f.c\" 1 3 4\na\n# 20 \"g.c\" 5\nb\n");
  while ((tok = PP_next(&f.pp))->kind != TOK_IDENT) {
  }
  SourceBufferLineInfo info;
  TEST_ASSERT(SourceMgr_getLineInfo(&f.tsm.sm, tok->range.start, &info), "located");
  TEST_ASSERT(info.logicalLineNo == 7, "line 7");
  TEST_ASSERT(strcmp(info.logicalFileName->data, "f.c") == 0, "in f.c");
  while ((tok = PP_next(&f.pp))->kind != TOK_IDENT) {
  }
  TEST_ASSERT(SourceMgr_getLineInfo(&f.tsm.sm, tok->range.start, &info), "located");
  TEST_ASSERT(info.logicalLineNo == 9, "the invalid line marker is ignored");
  TEST_ASSERT(strcmp(info.logicalFileName->data, "f.c") == 0, "still in f.c");
  TEST_ASSERT(TestSourceMgr_hasErrorAt(&f.tsm, 8, 12, "invalid flag"), "the bad flag");
  PPFixture_done(&f);
}

/// Arguments nested too deeply are reported instead of overflowing the stack.
static void test_nesting_limit(void) {
  for (unsigned depth = 1000; depth <= 3000; depth += 2000) {
    StringBuffer src;
    StringBuffer_initFromCString(&src, "#define F(x) x\n");
    for (unsigned i = 0; i < depth; ++i)
      StringBuffer_append(&src, "F(");
    StringBuffer_append(&src, "1");
    for (unsigned i = 0; i < depth; ++i)
      StringBuffer_append(&src, ")");
    StringBuffer_append(&src, "\n");
    // Beyond the limit, the innermost invocations are rescanned, where F is disabled.
    PPFixture f;
    PPFixture_init(&f, src.data);
    StringBuffer out;
    StringBuffer_init(&out);
    PPFixture_run(&f, &out);
    if (depth < 1024) {
      TEST_ASSERT(strcmp(out.data, "1 $") == 0, "fully expanded");
      TEST_ASSERT(!TestSourceMgr_hasErrors(&f.tsm), "no errors");
    } else {
      TEST_ASSERT(TestSourceMgr_hasExactlyNErrors(&f.tsm, 1), "one error");
      TEST_ASSERT(TestSourceMgr_hasErrorContaining(&f.tsm, "nested too deeply"), "the error");
    }
    StringBuffer_done(&out);
    PPFixture_done(&f);
    StringBuffer_done(&src);
  }
}

/// Stopping in the middle of an expansion, restarting, and the lifecycle.
static void test_lifecycle(void) {
  PPFixture f;
  PPFixture_init(&f, "#define F(x) x x x\n#define G F(a b c)\nG\n");
  TEST_ASSERT(PP_getSourceMgr(&f.pp) == &f.tsm.sm, "PP_getSourceMgr");
  TEST_ASSERT(PP_next(&f.pp)->kind == TOK_IDENT, "first token of the expansion");
  // Stop with contexts on the stack, then start again: the macros are enabled again.
  PP_stop(&f.pp);
  PP_start(&f.pp, f.sb);
  StringBuffer out;
  StringBuffer_init(&out);
  PPFixture_run(&f, &out);
  TEST_ASSERT(strcmp(out.data, "a b c a b c a b c $") == 0, "the macros are still defined");
  StringBuffer_done(&out);

  // done with contexts on the stack.
  PP_stop(&f.pp);
  PP_start(&f.pp, f.sb);
  PP_next(&f.pp);
  PPFixture_done(&f);
  // A second done is harmless.
  PP_done(&f.pp);
}

int test_pp_macros_main(void) {
  printf("Running PP macro tests...\n");
  PPFixture_runIsolated(test_basic, "basic expansion");
  PPFixture_runIsolated(test_name_without_lparen, "name without '('");
  PPFixture_runIsolated(test_empty_function_like, "empty function-like macro");
  PPFixture_runIsolated(test_long_arguments, "long arguments");
  PPFixture_runIsolated(test_nested_invocations, "nested invocations");
  PPFixture_runIsolated(test_blue_paint, "blue paint");
  PPFixture_runIsolated(test_lparen_at_argument_end, "'(' at the end of an argument");
  PPFixture_runIsolated(test_newlines_in_invocation, "new-lines in invocations");
  PPFixture_runIsolated(test_invocation_location, "invocation location");
  PPFixture_runIsolated(test_argument_count, "argument count");
  PPFixture_runIsolated(test_unterminated_invocation, "unterminated invocation");
  PPFixture_runIsolated(test_redefinition, "redefinition");
  PPFixture_runIsolated(test_define_errors, "#define errors");
  PPFixture_runIsolated(test_named_variadic, "named variadic parameters");
  PPFixture_runIsolated(test_line_directive, "#line");
  PPFixture_runIsolated(test_nesting_limit, "nesting limit");
  PPFixture_runIsolated(test_lifecycle, "lifecycle");
  TEST_PASS();
  return 0;
}
