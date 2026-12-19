/// \file test_pp_pragma.c
/// Tests for the PP module: the #pragma directive (C11 6.10.6) and the _Pragma operator (C11
/// 6.10.9), delivered by PP_next() as a pragma run, TOK_PRAGMA, the tokens of the pragma and
/// TOK_PRAGMA_END, and #pragma once, which is executed instead.
///
/// Every test function runs in a forked child (see PPFixture_runIsolated()).

#include "PPFixture.h"
#include "test_common.h"

#include <string.h>

// clang-format off
/// #pragma in the source, with the output and the diagnostics.
static const PPRow s_rows[] = {
    {"a pragma and a line after it", "#pragma pack(push, 4)\nint a;\n", "",
     "#pragma[ pack ( push , 4 ) ] int a ; $"},
    {"not macro-expanded", "#define N 4\n#pragma pack(N)\n", "", "#pragma[ pack ( N ) ]"},
    {"empty", "#pragma\nx\n", "", "#pragma[ ] x $"},
    {"white space and comments", "# pragma   a   /* c */ b  // d\nx\n", "", "#pragma[ a b ] x $"},
    {"STDC", "#pragma STDC FP_CONTRACT ON\n", "", "#pragma[ STDC FP_CONTRACT ON ]"},
    {"two in a row", "#pragma a\n#pragma b\nx\n", "", "#pragma[ a ] #pragma[ b ] x $"},
    {"a malformed literal is quiet", "#pragma 'unterminated\n", "", "#pragma[ 'unterminated ]"},
    {"ignored in a skipped group", "#if 0\n#pragma x\n#endif\ny\n", "", "y $"},
    {"among macro arguments", "#define ID(x) x\nID(1\n#pragma inarg\n2)\n",
     "error 3:2 embedding a #pragma directive within macro arguments is not supported / "
     "note 2:1 expansion of macro 'ID' requested here",
     "1 2 $"},
    {"ends the search for '('", "#define F(x) [x]\nF\n#pragma p\n(1)\n", "",
     "F $ #pragma[ p ] ( 1 ) $"},
    {"no new-line at the end of the buffer", "#pragma last", "", "#pragma[ last ]"},
    {"mark with text", "#pragma mark foo\nx\n", "", "x $"},
    {"mark alone", "#pragma mark\nx\n", "", "x $"},
    {"mark with quotes", "#pragma mark - it's \"unterminated\nx\n", "", "x $"},
    {"mark with the start of a comment", "#pragma mark /* x\nint d;\n", "", "int d ; $"},
    {"mark after white space and comments", "# pragma /* c */ mark // d\nx\n", "", "x $"},
    {"mark continued by a backslash", "#pragma mark a \\\nb\nc __LINE__\n", "", "c 3 $"},
    {"mark without a new-line at the end of the buffer", "#pragma mark last", "", ""},
    {"marks around a pragma", "#pragma mark a\n#pragma pack(1)\n#pragma mark b\nx\n", "",
     "#pragma[ pack ( 1 ) ] x $"},
    {"names that only start like mark", "#pragma marker\n#pragma mark2\n#pragma MARK x\n", "",
     "#pragma[ marker ] #pragma[ mark2 ] #pragma[ MARK x ]"},
    {"a macro expanding to mark", "#define M mark\n#pragma M z\n", "", "#pragma[ M z ]"},
    {"mark defined as a macro", "#define mark other\n#pragma mark it's\nx\n", "", "x $"},
    {"mark in a skipped group", "#if 0\n#pragma mark it's /*\n#endif\nx\n", "", "x $"},
    {"mark among macro arguments", "#define ID(x) x\nID(1\n#pragma mark x\n2)\n",
     "error 3:2 embedding a #pragma directive within macro arguments is not supported / "
     "note 2:1 expansion of macro 'ID' requested here",
     "1 2 $"},
    {"mark with an apostrophe among macro arguments",
     "#define ID(x) x\nint v = ID(1 +\n#pragma mark - Don't\n2);\n",
     "error 3:2 embedding a #pragma directive within macro arguments is not supported / "
     "note 2:9 expansion of macro 'ID' requested here",
     "int v = 1 + 2 ; $"},
    {"an apostrophe among macro arguments",
     "#define ID(x) x\nint v = ID(1 +\n#pragma foo it's\n2);\n",
     "error 3:2 embedding a #pragma directive within macro arguments is not supported / "
     "note 2:9 expansion of macro 'ID' requested here",
     "int v = 1 + 2 ; $"},
    {"the line after mark", "#pragma mark x\n#error here\n", "error 2:2 here", ""},
    {"the line after a continued mark", "#pragma mark a \\\nb\n#error here\n",
     "error 3:2 here", ""},
};

/// #pragma in included files.
static const IncludeRow s_includeRows[] = {
    {"in a header without a final new-line",
     FILES(FILE_("p.h", "#pragma in header")),
     "#include \"p.h\"\nm\n", "", "#pragma[ in header ] m $", NULL},
    {"delivered whole before a fatal error", NULL,
     "#pragma a\n#include \"nope.h\"\nx\n", "fatal 2:10 'nope.h' file not found",
     "#pragma[ a ]", NULL},
    {"mark in a header without a final new-line",
     FILES(FILE_("p.h", "#pragma mark end")),
     "#include \"p.h\"\nm\n", "", "m $", NULL},
};

/// A #pragma and the detection of include guards.
static const IncludeLoadsRow s_guardRows[] = {
    {{"before the #ifndef",
      FILES(FILE_("g.h", "#pragma x\n#ifndef G\n#define G\ng\n#endif\n")),
      "#include \"g.h\"\n#include \"g.h\"\n", "", "#pragma[ x ] g $ #pragma[ x ]", NULL}, 2},
    {{"after the #endif",
      FILES(FILE_("g.h", "#ifndef G\n#define G\ng\n#endif\n#pragma x\n")),
      "#include \"g.h\"\n#include \"g.h\"\n", "", "g $ #pragma[ x ] #pragma[ x ]", NULL}, 2},
    {{"inside the conditional",
      FILES(FILE_("g.h", "#ifndef G\n#define G\n#pragma x\ng\n#endif\n")),
      "#include \"g.h\"\n#include \"g.h\"\n", "", "#pragma[ x ] g $", NULL}, 1},
    {{"mark before the #ifndef",
      FILES(FILE_("g.h", "#pragma mark x\n#ifndef G\n#define G\ng\n#endif\n")),
      "#include \"g.h\"\n#include \"g.h\"\n", "", "g $", NULL}, 2},
    {{"mark after the #endif",
      FILES(FILE_("g.h", "#ifndef G\n#define G\ng\n#endif\n#pragma mark x\n")),
      "#include \"g.h\"\n#include \"g.h\"\n", "", "g $", NULL}, 2},
    {{"mark inside the conditional",
      FILES(FILE_("g.h", "#ifndef G\n#define G\n#pragma mark x\ng\n#endif\n")),
      "#include \"g.h\"\n#include \"g.h\"\n", "", "g $", NULL}, 1},
};
/// The macros shared by the cases of the _Pragma operator.
static const char s_opDefs[] = "#define S \"pack(1)\"\n"
                               "#define P(x) _Pragma(#x)\n"
                               "#define ID(x) x\n"
                               "#define PRAGMA _Pragma\n";

/// The _Pragma operator, after the definitions of s_opDefs.
static const PPRow s_opRows[] = {
    {"a string literal", "_Pragma(\"omp for\") int a;\n", "", "#pragma[ omp for ] int a ; $"},
    {"the operand is macro-expanded", "_Pragma(S) int a;\n", "",
     "#pragma[ pack ( 1 ) ] int a ; $"},
    {"made by #", "P(omp for) int b;\n", "", "#pragma[ omp for ] int b ; $"},
    {"among macro arguments", "ID(1 _Pragma(\"in arg\") 2) int c;\n", "",
     "1 #pragma[ in arg ] 2 int c ; $"},
    {"two string literals", "_Pragma(\"a\" \"b\") int d;\n",
     "error 1:1 _Pragma takes a parenthesized string literal", "\"b\" ) int d ; $"},
    {"the L prefix is dropped", "_Pragma(L\"wide\") int e;\n", "", "#pragma[ wide ] int e ; $"},
    {"the u8 prefix is dropped", "_Pragma(u8\"u\") int e;\n", "", "#pragma[ u ] int e ; $"},
    {"the u prefix is dropped", "_Pragma(u\"x \\\"y\\\"\") int e;\n", "",
     "#pragma[ x \"y\" ] int e ; $"},
    {"the U prefix is dropped", "_Pragma(U\"z\") int e;\n", "", "#pragma[ z ] int e ; $"},
    {"a prefix apart from the literal", "_Pragma(u \"v\") int e;\n",
     "error 1:1 _Pragma takes a parenthesized string literal", "u \"v\" ) int e ; $"},
    {"destringized", "_Pragma(\"say \\\"hi\\\" \\\\ there\") int f;\n", "",
     "#pragma[ say \"hi\" \\ there ] int f ; $"},
    {"no parenthesis", "_Pragma \"noparen\" int g;\n",
     "error 1:1 _Pragma takes a parenthesized string literal", "\"noparen\" int g ; $"},
    {"made by a macro", "PRAGMA(\"via macro\") int h;\n", "", "#pragma[ via macro ] int h ; $"},
    {"empty", "_Pragma(\"\") int i;\n", "", "#pragma[ ] int i ; $"},
    {"at the end of the buffer", "_Pragma",
     "error 1:1 _Pragma takes a parenthesized string literal", ""},
    {"over several lines", "_Pragma(\n\"split\"\n)\nx\n", "", "#pragma[ split ] $ x $"},
    {"followed by another _Pragma", "_Pragma _Pragma(\"x\") y\n",
     "error 1:1 _Pragma takes a parenthesized string literal", "#pragma[ x ] y $"},
    {"a #pragma in the operand", "_Pragma(\n#pragma keep\n\"x\") y\n",
     "error 1:1 _Pragma takes a parenthesized string literal", "#pragma[ keep ] \"x\" ) y $"},
    {"a #define in the operand", "_Pragma(\n#define H \"hello\"\nH) x\n", "",
     "#pragma[ hello ] x $"},
    {"a #pragma once in the operand", "_Pragma(\n#pragma once\n\"hello\") x\n",
     "warning 2:9 #pragma once in main file", "#pragma[ hello ] x $"},
    {"an unterminated literal", "_Pragma(\"\n) y\n",
     "error 1:10 unterminated string literal / "
     "error 1:1 _Pragma takes a parenthesized string literal",
     "\" $ ) y $"},
    {"an unterminated literal with text", "_Pragma(\"abc\n) y\n",
     "error 1:13 unterminated string literal / "
     "error 1:1 _Pragma takes a parenthesized string literal",
     "\"abc $ ) y $"},
    {"an identifier in #if", "#if _Pragma(\"x\") 1\n#endif\n",
     "error 1:5 function-like macro '_Pragma' is not defined", ""},
    {"a macro named _Pragma", "#define _Pragma(x)\n_Pragma(\"x\") a\n", "", "a $"},
    {"painted by a macro named _Pragma", "#define _Pragma(x) _Pragma(x)\n_Pragma(\"hello\") y\n",
     "", "_Pragma ( \"hello\" ) y $"},
    {"stringified", "#define STR(x) #x\n#define XSTR(x) STR(x)\nXSTR(_Pragma(\"p\"))\n", "",
     "\"_Pragma(\\\"p\\\")\" $"},
    {"a function-like macro named _Pragma without '('",
     "#define _Pragma(x) F x\n_Pragma k _Pragma(1)\n", "", "_Pragma k F 1 $"},
    {"an object-like macro named _Pragma", "#define _Pragma 1\n_Pragma(\"x\") k\n", "",
     "1 ( \"x\" ) k $"},
    {"_Pragma defined and undefined", "#define _Pragma 1\n#undef _Pragma\n_Pragma(\"x\") k\n", "",
     "_Pragma ( \"x\" ) k $"},
    {"_Pragma undefined", "#undef _Pragma\n_Pragma(\"x\") k\n", "", "_Pragma ( \"x\" ) k $"},
    {"_Pragma defined after the operator", "_Pragma\n#define _Pragma(x) [x]\n_Pragma k\n",
     "error 1:1 _Pragma takes a parenthesized string literal", "_Pragma k $"},
    {"_Pragma undefined after the operator", "_Pragma\n#undef _Pragma\n_Pragma(\"x\") k\n",
     "error 1:1 _Pragma takes a parenthesized string literal", "_Pragma ( \"x\" ) k $"},
    {"an unterminated comment", "_Pragma(\"a /* b\") x\n", "error 1:1 unterminated comment",
     "#pragma[ a ] x $"},
    // The destringized text `a\` is lexed as `a` and a stray backslash. (GCC delivers
    // `#pragma a\`; Clang drops the backslash.)
    {"a final backslash", "_Pragma(\"a\\\\\") x\n", "", "#pragma[ a \\ ] x $"},
    {"once, a pragma and once again at the end of the main file",
     "_Pragma(\"once\") _Pragma(\"x\") _Pragma(\"once\")",
     "warning 1:1 #pragma once in main file / warning 1:30 #pragma once in main file",
     "#pragma[ x ]"},
    {"mark", "a _Pragma(\"mark x\") b\n", "", "a b $"},
    {"mark with the start of a comment and mark alone",
     "a _Pragma(\"mark /* open\") b _Pragma(\"mark\") c\n", "", "a b c $"},
    {"mark with a quote", "a _Pragma(\"mark \\\"\") b\n", "", "a b $"},
    {"marker with the start of a comment", "_Pragma(\"marker /* open\")\n",
     "error 1:1 unterminated comment", "#pragma[ marker ] $"},
    {"in a macro with a named variadic parameter",
     "#define W(name, args...) _Pragma(#name) f(args)\nW(p, 1, 2) a\nW(q) b\n",
     "warning 3:4 ISO C requires at least one argument for the \"...\" in a variadic macro",
     "#pragma[ p ] f ( 1 , 2 ) a $ #pragma[ q ] f ( ) b $"},
    // In the operand of a directive, _Pragma is an ordinary identifier. (Clang runs it.)
    {"an identifier in #include", "#include _Pragma(\"x\") <a.h>\nk\n",
     "error 1:10 expected \"FILENAME\" or <FILENAME>", "k $"},
    {"an identifier as the line of #line", "#line _Pragma(\"x\") 5\nk __LINE__\n",
     "error 1:7 invalid line directive: expected integer", "k 2 $"},
    {"an identifier as the file name of #line", "#line 7 _Pragma(\"x\")\nk __LINE__\n",
     "error 1:9 invalid filename in line directive", "k 2 $"},
};

/// The _Pragma operator in included files.
static const IncludeRow s_opIncludeRows[] = {
    {"the operand in the includer", FILES(FILE_("h.h", "_Pragma")),
     "#include \"h.h\"\n(\"in main\") m\n", "", "#pragma[ in main ] m $", NULL},
    // The end of the input that follows a fatal error is not the user's.
    {"a fatal error in the operand", NULL, "_Pragma(\n#include \"nonexistent.h\"\nx\n",
     "fatal 2:10 'nonexistent.h' file not found", "", NULL},
};

/// #pragma once in the top-level buffer.
static const PPRow s_onceRows[] = {
    {"#pragma once in the main file", "#pragma once\nm\n",
     "warning 1:9 #pragma once in main file", "m $"},
    {"_Pragma(\"once\") in the main file", "_Pragma(\"once\") m\n",
     "warning 1:1 #pragma once in main file", "m $"},
    {"extra tokens in the main file", "#pragma once junk\nm\n",
     "warning 1:14 extra tokens at end of #pragma once directive / "
     "warning 1:9 #pragma once in main file",
     "m $"},
};

/// A header with #pragma once.
#define ONCE_H FILE_("o.h", "#pragma once\no\n")

/// #pragma once in included files.
static const IncludeLoadsRow s_onceIncludeRows[] = {
    {{"included three times", FILES(ONCE_H),
      "#include \"o.h\"\n#include \"o.h\"\n#include \"o.h\"\n", "", "o $",
      "F\"o.h\"@0 L1 F\"o.h\"@0 F\"o.h\"@0"}, 1},
    {{"a second name with the same identity",
      FILES(ONCE_H, {"p.h", "#pragma once\no\n", 1, false, false, NULL}),
      "#include \"o.h\"\n#include \"p.h\"\n", "", "o $", "F\"o.h\"@0 L1 F\"p.h\"@0"}, 1},
    {{"_Pragma(\"once\") in a header",
      FILES(FILE_("q.h", "q1\n_Pragma(\"once\")\nq2\n")),
      "#include \"q.h\"\n#include \"q.h\"\n", "", "q1 $ $ q2 $", NULL}, 1},
    {{"_Pragma(L\"once\") in a header",
      FILES(FILE_("q.h", "q1\n_Pragma(L\"once\")\nq2\n")),
      "#include \"q.h\"\n#include \"q.h\"\n", "", "q1 $ $ q2 $", NULL}, 1},
    {{"_Pragma(u\"once\") in a header",
      FILES(FILE_("q.h", "q1\n_Pragma(u\"once\")\nq2\n")),
      "#include \"q.h\"\n#include \"q.h\"\n", "", "q1 $ $ q2 $", NULL}, 1},
    {{"_Pragma(U\"once\") in a header",
      FILES(FILE_("q.h", "q1\n_Pragma(U\"once\")\nq2\n")),
      "#include \"q.h\"\n#include \"q.h\"\n", "", "q1 $ $ q2 $", NULL}, 1},
    {{"_Pragma(u8\"once\") in a header",
      FILES(FILE_("q.h", "q1\n_Pragma(u8\"once\")\nq2\n")),
      "#include \"q.h\"\n#include \"q.h\"\n", "", "q1 $ $ q2 $", NULL}, 1},
    {{"before an include guard",
      FILES(FILE_("g.h", "#pragma once\n#ifndef G\n#define G\ng\n#endif\n")),
      "#include \"g.h\"\n#include \"g.h\"\n", "", "g $", NULL}, 1},
    {{"inside an include guard whose macro is undefined",
      FILES(FILE_("g.h", "#ifndef G\n#define G\n#pragma once\ng\n#endif\n")),
      "#include \"g.h\"\n#undef G\n#include \"g.h\"\n", "", "g $", NULL}, 1},
    {{"extra tokens", FILES(FILE_("x.h", "#pragma once extra\nx\n")),
      "#include \"x.h\"\n#include \"x.h\"\n",
      "warning x.h:1:14 extra tokens at end of #pragma once directive", "x $", NULL}, 1},
    {{"extra tokens in _Pragma", FILES(FILE_("y.h", "_Pragma(\"once junk\")\ny\n")),
      "#include \"y.h\"\n#include \"y.h\"\n",
      "warning y.h:1:1 extra tokens at end of #pragma once directive", "$ y $", NULL}, 1},
    {{"extra tokens in _Pragma from a macro",
      FILES(FILE_("y.h", "#define ONCE _Pragma(\"once junk\")\nONCE\ny\n")),
      "#include \"y.h\"\n#include \"y.h\"\n",
      "warning y.h:2:1 extra tokens at end of #pragma once directive / "
      "note y.h:1:14 expanded from macro 'ONCE'",
      "$ y $", NULL}, 1},
    {{"in a skipped group", FILES(FILE_("s.h", "#if 0\n#pragma once\n#endif\ns\n")),
      "#include \"s.h\"\n#include \"s.h\"\n", "", "s $ s $", NULL}, 2},
    {{"_Pragma completed in the main file", FILES(FILE_("t.h", "_Pragma")),
      "#include \"t.h\"\n(\"once\") m\n#include \"t.h\"\n(\"x\") n\n",
      "warning t.h:1:1 #pragma once in main file", "m $ #pragma[ x ] n $", NULL}, 2},
    {{"_Pragma completed in the main file from a system header",
      FILES({"t.h", "_Pragma", 0, true, false, NULL}),
      "#include \"t.h\"\n(\"once\") m\n#include \"t.h\"\n(\"x\") n\n",
      "", "m $ #pragma[ x ] n $", NULL}, 2},
    {{"the main file included from itself",
      FILES(FILE_("main.c", "#pragma once\nm\n#include \"main.c\"\n")),
      "#pragma once\nm\n#include \"main.c\"\n", "warning 1:9 #pragma once in main file",
      "m $ m $", "F\"main.c\"@0 L1 F\"main.c\"@1"}, 1},
    {{"extra tokens in a system header",
      FILES({"sys.h", "#pragma once junk\ny\n", 0, true, false, NULL}),
      "#include \"sys.h\"\n#include \"sys.h\"\n", "", "y $", NULL}, 1},
    {{"onceX is not once", FILES(FILE_("a.h", "#pragma onceX\n")),
      "#include \"a.h\"\n#include \"a.h\"\n", "", "#pragma[ onceX ] #pragma[ onceX ]", NULL}, 2},
    {{"ONCE is not once", FILES(FILE_("b.h", "#pragma ONCE\n")),
      "#include \"b.h\"\n#include \"b.h\"\n", "", "#pragma[ ONCE ] #pragma[ ONCE ]", NULL}, 2},
    {{"once, a pragma and once again at the end of a header",
      FILES(FILE_("e.h", "_Pragma(\"once\") _Pragma(\"x\") _Pragma(\"once\")")),
      "#include \"e.h\"\n#include \"e.h\"\nm\n", "", "#pragma[ x ] $ m $", NULL}, 1},
    {{"after the nesting error",
      FILES(FILE_("r.h", "#include \"r.h\"\n"), ONCE_H),
      "#include \"r.h\"\n#include \"o.h\"\n#include \"r.h\"\n#include \"o.h\"\n",
      "error r.h:1:10 #include nested too deeply", "o $", NULL}, 200},
    // The next file of the same name has another identity: it is entered.
    {{"#include_next of its own name",
      FILES(FILE_("n.h", "#pragma once\n#include_next <n.h>\nn1\n"), FILE_("n.h", "n2\n")),
      "#include \"n.h\"\n#include \"n.h\"\n", "", "n2 $ n1 $",
      "F\"n.h\"@0 L1 N<n.h>@1 L2 F\"n.h\"@0"}, 2},
};

/// Pragmas named by PP_setExpandedPragma(): here `pack`.
static const PPRow s_expandedRows[] = {
    {"an object-like macro", "#define N 4\n#pragma pack(push, N)\n", "",
     "#pragma[ pack ( push , 4 ) ]"},
    {"a function-like macro", "#define P(x) x\n#pragma pack(P(2))\n", "",
     "#pragma[ pack ( 2 ) ]"},
    {"a macro giving the parentheses", "#define LP (\n#pragma pack LP 2)\nx\n", "",
     "#pragma[ pack ( 2 ) ] x $"},
    {"another pragma is not expanded", "#define N 4\n#pragma other(N)\n", "",
     "#pragma[ other ( N ) ]"},
    {"the name is not expanded", "#define pack other\n#define N 4\n#pragma pack(N)\n", "",
     "#pragma[ pack ( 4 ) ]"},
    {"a function-like macro name at the end of the line", "#define F(x) x\n#pragma pack F\n(1)\n",
     "", "#pragma[ pack F ] ( 1 ) $"},
    {"_Pragma is an identifier there", "#pragma pack(_Pragma(\"x\"))\n", "",
     "#pragma[ pack ( _Pragma ( \"x\" ) ) ]"},
    {"in a skipped group", "#define N 4\n#if 0\n#pragma pack(N)\n#endif\nx\n", "", "x $"},
    {"among macro arguments", "#define ID(x) x\nID(1\n#pragma pack(1)\n2)\n",
     "error 3:2 embedding a #pragma directive within macro arguments is not supported / "
     "note 2:1 expansion of macro 'ID' requested here",
     "1 2 $"},
    {"_Pragma", "#define N 4\n_Pragma(\"pack(push, N)\") x\n", "",
     "#pragma[ pack ( push , 4 ) ] x $"},
    {"_Pragma in a macro", "#define N 4\n#define M _Pragma(\"pack(push, N)\") int x;\nM y\n", "",
     "#pragma[ pack ( push , 4 ) ] int x ; y $"},
    {"_Pragma in a macro: an invocation does not reach past the run",
     "#define F(x) [x]\n#define M _Pragma(\"pack(F\") (1)\nM\n", "",
     "#pragma[ pack ( F ] ( 1 ) $"},
    {"_Pragma in a macro: the macro is disabled in the run",
     "#define M _Pragma(\"pack(M)\") M\nM\n", "", "#pragma[ pack ( M ) ] M $"},
    {"_Pragma as a macro argument", "#define N 4\n#define ID(x) x\nID(_Pragma(\"pack(N)\") a) b\n",
     "", "#pragma[ pack ( 4 ) ] a b $"},
    {"_Pragma with another pragma", "#define N 4\n_Pragma(\"other(N)\") x\n", "",
     "#pragma[ other ( N ) ] x $"},
    {"_Pragma of the name alone", "_Pragma(\"pack\") x\n", "", "#pragma[ pack ] x $"},
    {"_Pragma: __LINE__ is the line of _Pragma", "#line 3 \"t.c\"\n_Pragma(\"pack(__LINE__)\")\n",
     "", "#pragma[ pack ( 3 ) ] $"},
    {"_Pragma: __LINE__ is the line of its ')'", "#line 3\n_Pragma(\n\"pack(__LINE__)\"\n)\n", "",
     "#pragma[ pack ( 5 ) ] $"},
    {"_Pragma: __FILE__ is the file of _Pragma", "#line 3 \"t.c\"\n_Pragma(\"pack(__FILE__)\")\n",
     "", "#pragma[ pack ( \"t.c\" ) ] $"},
    {"_Pragma in a macro: __LINE__ is the line of the invocation",
     "#define G _Pragma(\"pack(__LINE__)\")\n\nG\n", "", "#pragma[ pack ( 3 ) ] $"},
    {"_Pragma: an unterminated invocation is reported at _Pragma",
     "#define F(x) x\n_Pragma(\"pack(F(\")\n",
     "error 2:1 unterminated function-like macro invocation / "
     "note <scratch space>F expanded from here / note 1:9 macro 'F' defined here",
     "#pragma[ pack ( ] $"},
    {"an unterminated invocation leaves nothing", "#define F(x) x\n#pragma pack(F(\n",
     "error 2:14 unterminated function-like macro invocation / note 1:9 macro 'F' defined here",
     "#pragma[ pack ( ]"},
    {"too many arguments leave the macro name", "#define F(x) x\n#pragma pack(F(1,2))\n",
     "error 2:18 too many arguments provided to function-like macro invocation / "
     "note 1:9 macro 'F' defined here",
     "#pragma[ pack ( F ) ]"},
    {"too few arguments leave the macro name", "#define G(x,y) x\n#pragma pack(push, G(1))\n",
     "error 2:23 too few arguments provided to function-like macro invocation / "
     "note 1:9 macro 'G' defined here",
     "#pragma[ pack ( push , G ) ]"},
    {"a failed invocation in a macro leaves the macro name",
     "#define F(x) x\n#define H F(1,2)\n#pragma pack(H)\n",
     "error 3:14 too many arguments provided to function-like macro invocation / "
     "note 2:15 expanded from macro 'H' / note 1:9 macro 'F' defined here",
     "#pragma[ pack ( F ) ]"},
    {"_Pragma: too many arguments leave the macro name", "#define F(x) x\n_Pragma(\"pack(F(1,2))\")\n",
     "error 2:1 too many arguments provided to function-like macro invocation / "
     "note <scratch space>2)) expanded from here / note 1:9 macro 'F' defined here",
     "#pragma[ pack ( F ) ] $"},
};
// clang-format on

/// Check the cases of s_expandedRows, with `pack` given to PP_setExpandedPragma().
///
/// \return the number of cases that failed; the details have been printed.
static size_t checkExpandedRows(void) {
  size_t failures = 0;
  for (size_t i = 0; i != COUNT_OF(s_expandedRows); ++i) {
    const PPRow *row = &s_expandedRows[i];
    PPFixture f;
    PPFixture_initUnstarted(&f);
    PP_setExpandedPragma(&f.pp, StringTable_getString(&f.idents, StringRef_fromCString("pack")));
    PPFixture_startBuffer(&f, row->src, strlen(row->src), "test.c");
    StringBuffer out, diags;
    StringBuffer_init(&out);
    StringBuffer_init(&diags);
    PPFixture_run(&f, &out);
    PPFixture_describeDiags(&f, false, &diags);
    if (strcmp(out.data, row->output) != 0 || strcmp(diags.data, row->diags) != 0) {
      printf(
          "  %s:\n  expected output: '%s'\n  actual:          '%s'\n"
          "  expected diagnostics: '%s'\n  actual:               '%s'\n",
          row->name,
          row->output,
          out.data,
          row->diags,
          diags.data);
      ++failures;
    }
    StringBuffer_done(&diags);
    StringBuffer_done(&out);
    PPFixture_done(&f);
  }
  return failures;
}

/// The cases of the tables.
static void test_tables(void) {
  checkPPRows(s_rows, COUNT_OF(s_rows));
  checkPPRowsAfterDefs(s_opDefs, s_opRows, COUNT_OF(s_opRows));
  size_t failures = 0;
  for (size_t i = 0; i != COUNT_OF(s_includeRows); ++i)
    if (!checkIncludeRow(&s_includeRows[i], 0))
      ++failures;
  for (size_t i = 0; i != COUNT_OF(s_opIncludeRows); ++i)
    if (!checkIncludeRow(&s_opIncludeRows[i], 0))
      ++failures;
  failures += checkIncludeLoadsRows(s_guardRows, COUNT_OF(s_guardRows));
  failures += checkIncludeLoadsRows(s_onceIncludeRows, COUNT_OF(s_onceIncludeRows));
  checkPPRows(s_onceRows, COUNT_OF(s_onceRows));
  failures += checkExpandedRows();
  TEST_ASSERT(failures == 0, "unexpected results");
}

/// The mark of #pragma once stays across top-level buffers, also after a fatal error.
static void test_once_across_buffers(void) {
  static const char again[] = "#include \"o.h\"\n";
  PPFixture f;
  PPFixture_initWithFiles(&f, FILES(ONCE_H), "#include \"o.h\"\n");
  PPFixture_expectRest(&f, "o $", "", NULL);
  PPFixture_startBuffer(&f, again, strlen(again), "test2.c");
  PPFixture_expectRest(&f, "", "", NULL);
  TEST_ASSERT(f.loads == 1, "one load");
  PPFixture_done(&f);

  PPFixture_initWithFiles(&f, FILES(ONCE_H), "#include \"o.h\"\n#include \"nope.h\"\n");
  PPFixture_expectRest(&f, "o $", "fatal 2:10 'nope.h' file not found", NULL);
  PPFixture_startBuffer(&f, again, strlen(again), "test2.c");
  PPFixture_expectRest(&f, "", "", NULL);
  TEST_ASSERT(f.loads == 1, "one load");
  PPFixture_done(&f);
}

/// Check that the next token of \p f has the kind \p kind.
///
/// \param f The fixture.
/// \param kind The expected kind.
/// \return the token.
static const Token *expectKind(PPFixture *f, TokenKind kind) {
  const Token *tok = PP_next(&f->pp);
  if (tok->kind != kind) {
    printf("  expected %s, got %s\n", TokenKind_str(kind), TokenKind_str(tok->kind));
    TEST_FAIL("unexpected token kind");
  }
  return tok;
}

/// The tokens of a run, their kinds and the ranges of the two boundary tokens.
static void test_run_tokens(void) {
  PPFixture f;
  PPFixture_init(&f, "#pragma  a  (b)\n");
  const char *src = f.sb->buffer.start;
  const Token *tok = expectKind(&f, TOK_PRAGMA);
  TEST_ASSERT(tok->range.start == src + 1 && tok->range.end == src + 7, "the word pragma");
  expectKind(&f, TOK_IDENT);
  expectKind(&f, TOK_WHITESPACE);
  expectKind(&f, TOK_LPAREN);
  expectKind(&f, TOK_IDENT);
  expectKind(&f, TOK_RPAREN);
  tok = expectKind(&f, TOK_PRAGMA_END);
  TEST_ASSERT(
      tok->range.start == tok->range.end && tok->range.start == src + 15 &&
          *tok->range.start == '\n',
      "an empty range at the new-line");
  expectKind(&f, TOK_EOF);
  expectKind(&f, TOK_EOF);
  PPFixture_done(&f);

  // A malformed literal keeps its error flag.
  PPFixture_init(&f, "#pragma 'x\n");
  expectKind(&f, TOK_PRAGMA);
  tok = expectKind(&f, TOK_CHAR_CONST);
  TEST_ASSERT(tok->flags & TOKEN_FLAG_ERROR, "the error flag");
  expectKind(&f, TOK_PRAGMA_END);
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 0, "no diagnostic");
  PPFixture_done(&f);
}

/// PP_stop() in the middle of a run discards the rest of it.
static void test_stop_in_run(void) {
  PPFixture f;
  PPFixture_init(&f, "#pragma a b c\n");
  expectKind(&f, TOK_PRAGMA);
  expectKind(&f, TOK_IDENT);
  // PP_stop() itself ends the run, before PP_startFile() could.
  PP_stop(&f.pp);
  TEST_ASSERT(!f.pp.pragmaActive_, "no run active after PP_stop()");
  f.sb = NULL; // Stopped already: PPFixture_startBuffer() must not stop it again.
  PPFixture_startBuffer(&f, "x\n", 2, "test2.c");
  StringBuffer out;
  StringBuffer_init(&out);
  PPFixture_run(&f, &out);
  TEST_ASSERT(strcmp(out.data, "x $") == 0, "nothing of the old run");
  StringBuffer_done(&out);
  PPFixture_done(&f);
}

/// Check that \p loc is at line 1, column 1 of the test buffer of \p f.
///
/// \param f The fixture.
/// \param loc The location.
/// \param what What is located, for the message.
static void expectAtStart(PPFixture *f, SMLoc loc, const char *what) {
  SourceBufferLineInfo info;
  TEST_ASSERT(SourceMgr_getLineInfo(&f->tsm.sm, loc, &info), "a location in a buffer");
  if (loc != f->sb->buffer.start || info.logicalLineNo != 1 || info.loc != info.lineContents.data) {
    printf("  %s: expected 1:1 of the test buffer\n", what);
    TEST_FAIL("unexpected location");
  }
}

/// The tokens and the locations of runs made by the _Pragma operator.
static void test_operator_tokens(void) {
  PPFixture f;
  PPFixture_initAfterDefs(&f, s_opDefs, "_Pragma(\"omp for\") int a;\n");
  const Token *tok = expectKind(&f, TOK_PRAGMA);
  TEST_ASSERT(SMRange_size(tok->range) == 7, "the range of _Pragma");
  expectAtStart(&f, tok->range.start, "TOK_PRAGMA");
  for (tok = PP_next(&f.pp); tok->kind != TOK_PRAGMA_END; tok = PP_next(&f.pp))
    TEST_ASSERT(tok->kind != TOK_EOF, "the run ends");
  TEST_ASSERT(tok->range.start == tok->range.end, "TOK_PRAGMA_END is empty");
  expectAtStart(&f, tok->range.start, "TOK_PRAGMA_END");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 0, "no diagnostic");
  PPFixture_done(&f);

  // Made by a macro: located in the expansion, which resolves to the invocation.
  PPFixture_initAfterDefs(&f, s_opDefs, "P(omp for) int b;\n");
  tok = expectKind(&f, TOK_PRAGMA);
  expectAtStart(&f, SourceMgr_getExpansionLoc(&f.tsm.sm, tok->range.start), "the expansion");
  PPFixture_done(&f);

  // White space as in the directive: one between tokens, none at the ends.
  PPFixture_init(&f, "_Pragma(\"  spaced   out  \")\n");
  expectKind(&f, TOK_PRAGMA);
  expectKind(&f, TOK_IDENT);
  expectKind(&f, TOK_WHITESPACE);
  expectKind(&f, TOK_IDENT);
  expectKind(&f, TOK_PRAGMA_END);
  expectKind(&f, TOK_EOL);
  expectKind(&f, TOK_EOF);
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 0, "no diagnostic");
  PPFixture_done(&f);
}

/// After #undef _Pragma the identifier is an ordinary one in the buffers that follow too.
static void test_undef_operator_across_buffers(void) {
  static const char second[] = "_Pragma(\"x\") k\n";
  PPFixture f;
  PPFixture_init(&f, "#undef _Pragma\n");
  PPFixture_expectRest(&f, "", "", NULL);
  PPFixture_startBuffer(&f, second, strlen(second), "test2.c");
  PPFixture_expectRest(&f, "_Pragma ( \"x\" ) k $", "", NULL);
  PPFixture_done(&f);
}

int test_pp_pragma_main(void) {
  printf("Running PP #pragma tests...\n");
  PPFixture_runIsolated(test_tables, "the tables");
  PPFixture_runIsolated(test_run_tokens, "the tokens of a run");
  PPFixture_runIsolated(test_stop_in_run, "PP_stop() in a run");
  PPFixture_runIsolated(test_operator_tokens, "the tokens of _Pragma runs");
  PPFixture_runIsolated(test_once_across_buffers, "#pragma once across buffers");
  PPFixture_runIsolated(test_undef_operator_across_buffers, "#undef _Pragma across buffers");
  TEST_PASS();
  return 0;
}
