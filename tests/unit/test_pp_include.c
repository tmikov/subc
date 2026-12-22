/// \file test_pp_include.c
/// Tests for the PP module: #include through the embedder's handler, the stack of open files,
/// the end of an included file, the system mark and include location of an included buffer,
/// stopping after a fatal error, include guards, the rule that stops a file that includes itself,
/// and #import.
///
/// Every test function runs in a forked child (see PPFixture_runIsolated()).

#include "PPFixture.h"
#include "test_common.h"
#include "xmalloc.h"

#include <string.h>

// clang-format off
/// Entering and leaving a file, and the forms of the operand and their diagnostics.
static const IncludeRow s_rows[] = {
    {"I1", FILES(FILE_("b.h", "int b;\n")), "#include \"b.h\"\nx\n", "", "int b ; $ x $",
     "F\"b.h\"@0 L1"},
    {"I2", FILES(FILE_("b.h", "b\n")), "#include <b.h>\n", "", "b $", "F<b.h>@0 L1"},
    {"I3", FILES(FILE_("a.h", "#include \"b.h\"\na\n"), FILE_("b.h", "b\n")),
     "#include \"a.h\"\nx\n", "", "b $ a $ x $", "F\"a.h\"@0 L1 F\"b.h\"@1 L2"},
    {"I4", FILES(FILE_("b.h", "int b")), "#include \"b.h\"\n;\n", "", "int b $ ; $", NULL},
    {"I5", FILES(FILE_("b.h", "")), "#include \"b.h\"\nx\n", "", "x $", NULL},
    {"I6", FILES(FILE_("b.h", "b\n")), "#include \"b.h\"\n#include \"b.h\"\n", "", "b $ b $",
     "F\"b.h\"@0 L1 F\"b.h\"@0 L1"},
    {"I7", FILES(FILE_("b.h", "#if 1\nb\n")), "#include \"b.h\"\nx\n",
     "error b.h:1:2 unterminated conditional directive", "b $ x $", NULL},
    {"I8", FILES(FILE_("b.h", "#endif\n")), "#if 1\n#include \"b.h\"\nx\n#endif\n",
     "error b.h:1:2 #endif without #if", "x $", NULL},
    {"I9", FILES(FILE_("b.h", "#define F(x) [x]\nF\n")), "#include \"b.h\"\n(1)\n", "",
     "F $ ( 1 ) $", NULL},
    {"I10", FILES(FILE_("b.h", "#define G(x) [x]\nG(1,\n")), "#include \"b.h\"\n2) e\n",
     "error b.h:2:1 unterminated function-like macro invocation / "
     "note b.h:1:9 macro 'G' defined here",
     "2 ) e $", NULL},
    {"I11", FILES(FILE_("b.h", "__FILE__ __LINE__\n")), "#include \"b.h\"\n__FILE__ __LINE__\n",
     "", "\"b.h\" 1 $ \"test.c\" 2 $", NULL},
    {"I12", FILES(FILE_("b.h", "#line 10 \"z.h\"\n__FILE__ __LINE__\n")),
     "#include \"b.h\"\n__LINE__\n", "", "\"z.h\" 10 $ 2 $", NULL},
    {"I13", FILES(FILE_("b.h", "#define M 7\n")), "#include \"b.h\"\nM\n", "", "7 $", NULL},
    {"I14", NULL, "a\n#include \"b.h\"\nb\n", "fatal 2:10 'b.h' file not found", "a $", NULL},
    {"I15", FILES(FILE_("b.h", "b\n")), "a\n#include \"nope.h\"\nb\n#error c\n",
     "fatal 2:10 'nope.h' file not found", "a $", "F\"nope.h\"@0"},
    {"I16", FILES({"u.h", "u\n", 0, false, true, "Permission denied"}), "#include <u.h>\nb\n",
     "fatal 1:10 cannot open file 'u.h': Permission denied", "", "F<u.h>@0 L1"},
    {"I17", FILES(FILE_("a.h", "#if 1\n#include \"nope.h\"\ny\n")), "#if 1\n#include \"a.h\"\nx\n",
     "fatal a.h:2:10 'nope.h' file not found", "", NULL},
    {"I21", FILES(FILE_("b.h", "b\n")), "#if 0\n#include \"nope.h\"\n#endif\nx\n", "", "x $", ""},
    {"I22", FILES(FILE_("b.h", "b\n")), "#include \\\n\"b.h\"\n__LINE__\n", "", "b $ 3 $",
     "F\"b.h\"@0 L1"},
    {"I23", FILES(FILE_("b.h", "/* open")), "#include \"b.h\"\nx\n",
     "error b.h:1:8 unterminated comment / note b.h:1:1 start of comment", "x $", NULL},
    {"I24", FILES(FILE_("b.h", "b\n")), "x #include \"b.h\"\n", "", "x # include \"b.h\" $", ""},
    {"I9b", FILES(FILE_("b.h", "#define F(x) [x]\nF")), "#include \"b.h\"\n(1)\n", "",
     "F $ ( 1 ) $", NULL},
    {"I7b", FILES(FILE_("b.h", "#if 1\nb\n")), "#if 1\n#include \"b.h\"\nx\n",
     "error b.h:1:2 unterminated conditional directive / "
     "error 1:2 unterminated conditional directive",
     "b $ x $", NULL},

    // The operand from macro expansion; #include among macro arguments.
    {"D1", FILES(FILE_("b.h", "b\n")), "#define Q \"b.h\"\n#include Q\n", "", "b $",
     "F\"b.h\"@0 L1"},
    {"D2", FILES(FILE_("b.h", "b\n")), "#define S <b.h>\n#include S\n", "", "b $", "F<b.h>@0 L1"},
    {"D3", FILES(FILE_("b.h", "b\n")), "#define N b\n#define A <N.h>\n#include A\n", "", "b $",
     "F<b.h>@0 L1"},
    {"D3b", FILES(FILE_("N.h", "n\n"), FILE_("b.h", "b\n")), "#define N b\n#include <N.h>\n", "",
     "n $", "F<N.h>@0 L1"},
    {"D4", FILES(FILE_("a / b.h", "s\n"), FILE_("b.h", "b\n")),
     "#define SP <a  /  b.h>\n#include SP\n", "", "s $", "F<a / b.h>@0 L1"},
    {"D4b", FILES(FILE_(" a.h ", "s\n"), FILE_("b.h", "b\n")), "#define SP < a.h >\n#include SP\n",
     "", "s $", "F< a.h >@0 L1"},
    {"D5", FILES(FILE_("b.h", "b\n")), "#include<b.h>\n#include\"b.h\"\n", "", "b $ b $",
     "F<b.h>@0 L1 F\"b.h\"@0 L1"},
    {"D6", FILES(FILE_("b.h", "b\n")), "#include /* c */ <b.h>\n#include/* c */<b.h>\n", "",
     "b $ b $", "F<b.h>@0 L1 F<b.h>@0 L1"},
    {"D7", FILES(FILE_("b.h", "b\n")), "#include \"b.h\" x\n",
     "warning 1:16 extra tokens at end of #include directive", "b $", NULL},
    {"D8", FILES(FILE_("b.h", "b\n")), "#define Q \"b.h\"\n#include Q x y\n",
     "warning 2:12 extra tokens at end of #include directive", "b $", NULL},
    {"D9", FILES(FILE_("b.h", "b\n")), "#include\n",
     "error 1:9 expected \"FILENAME\" or <FILENAME>", "", ""},
    {"D9b", FILES(FILE_("b.h", "b\n")), "#include foo\n",
     "error 1:10 expected \"FILENAME\" or <FILENAME>", "", ""},
    {"D9c", FILES(FILE_("b.h", "b\n")), "#define E\n#include E\n",
     "error 2:11 expected \"FILENAME\" or <FILENAME>", "", ""},
    {"D10", FILES(FILE_("b.h", "b\n")), "#include <b.h\n",
     "error 1:14 expected '>' / note 1:10 to match this '<'", "", ""},
    {"D10b", FILES(FILE_("b.h", "b\n")), "#define U <b.h\n#include U\n",
     "error 2:11 expected '>' / note 2:10 to match this '<' / note 1:11 expanded from macro 'U'",
     "", ""},
    {"D11", FILES(FILE_("b.h", "b\n")), "#include \"b.h\n",
     "error 1:14 missing terminating '\"' character", "", ""},
    {"D12", FILES(FILE_("b.h", "b\n")), "#include \"\"\n#include <>\n",
     "error 1:10 empty filename / error 2:10 empty filename", "", ""},
    {"D12b", FILES(FILE_("b.h", "b\n")), "#define Z <>\n#include Z\n",
     "error 2:10 empty filename / note 1:11 expanded from macro 'Z'", "", ""},
    {"D13", FILES(FILE_("b.h", "b\n")), "#include L\"b.h\"\n",
     "error 1:10 expected \"FILENAME\" or <FILENAME>", "", ""},
    {"D13b", FILES(FILE_("b.h", "b\n")),
     "#include u\"b.h\"\n#include U\"b.h\"\n#include u8\"b.h\"\n",
     "error 1:10 expected \"FILENAME\" or <FILENAME> / "
     "error 2:10 expected \"FILENAME\" or <FILENAME> / "
     "error 3:10 expected \"FILENAME\" or <FILENAME>", "", ""},
    {"D13c", FILES(FILE_("x.h", "x\n")), "#define H u\"x.h\"\n#include H\n",
     "error 2:10 expected \"FILENAME\" or <FILENAME> / note 1:11 expanded from macro 'H'", "",
     ""},
    {"D14", FILES(FILE_("b.h", "b\n")), "#include \"b.h\" \"c.h\"\n",
     "warning 1:16 extra tokens at end of #include directive", "b $", "F\"b.h\"@0 L1"},
    {"D15", FILES(FILE_("b.h", "b\n")), "#define Q \"b.h\" \"c.h\"\n#include Q\n",
     "warning 2:10 extra tokens at end of #include directive / "
     "note 1:17 expanded from macro 'Q'",
     "b $", "F\"b.h\"@0 L1"},
    {"D18", FILES(FILE_("b.h", "b\n")), "#define F(x) [x]\nF(1\n#include \"b.h\"\n)\n",
     "error 3:2 embedding a #include directive within macro arguments is not supported / "
     "note 2:1 expansion of macro 'F' requested here",
     "[ 1 ] $", ""},
    {"D18b", FILES(FILE_("b.h", "b\n")), "#define F(x) [x]\n#define H \"b.h\"\n#include H F(1)\n",
     "warning 3:12 extra tokens at end of #include directive / "
     "note 1:14 expanded from macro 'F'",
     "b $", "F\"b.h\"@0 L1"},
    {"D18c", FILES(FILE_("b.h", "b\n")), "#define F(x) [x]\nF(1\n#include \"nope.h\"\n2)\n",
     "error 3:2 embedding a #include directive within macro arguments is not supported / "
     "note 2:1 expansion of macro 'F' requested here",
     "[ 1 2 ] $", ""},
    {"D22", FILES(FILE_("b.h", "b\n")), "#define Q \"nope.h\"\n#include Q\n",
     "fatal 2:10 'nope.h' file not found / note 1:11 expanded from macro 'Q'", "",
     "F\"nope.h\"@0"},
    {"D23", FILES(FILE_("N.h", "n\n"), FILE_("b.h", "b\n")), "#define N x\n#include/**/<N.h>\n",
     "", "n $", "F<N.h>@0 L1"},
    {"D23b", FILES(FILE_("N.h", "n\n"), FILE_("b.h", "b\n")), "#define N x\n#include\v\f<N.h>\n",
     "", "n $", "F<N.h>@0 L1"},
    {"D1b", FILES(FILE_("b.h", "b\n")), "#define S(x) #x\n#include S(b.h)\n", "", "b $",
     "F\"b.h\"@0 L1"},
    {"D9d", FILES(FILE_("b.h", "b\n")), "#define E foo\n#include E\n",
     "error 2:10 expected \"FILENAME\" or <FILENAME> / note 1:11 expanded from macro 'E'", "",
     ""},
    {"D11b", FILES(FILE_("b.h", "b\n")), "#include \"a\\b.h\"\n",
     "fatal 1:10 'a\\b.h' file not found", "", "F\"a\\b.h\"@0"},
    {"D11c", FILES(FILE_("a\\b.h", "s\n")), "#include \"a\\b.h\"\n", "", "s $",
     "F\"a\\b.h\"@0 L1"},
    {"D11d", FILES(FILE_("a\\\\b.h", "s\n")), "#define Q \"a\\\\b.h\"\n#include Q\n", "",
     "s $", "F\"a\\\\b.h\"@0 L1"},
};

/// A file with a name, an identity and a text.
#define FILE_ID(name, identity, text) \
  { name, text, identity, false, false, NULL }

/// The text of a file guarded by B_H.
#define G1_TEXT "#ifndef B_H\n#define B_H\nb\n#endif\n"

/// The source of most cases of include guards.
#define TWICE "#include \"b.h\"\n#include \"b.h\"\n"

/// The source of the cases of include guards where B_H is defined before b.h is first read.
#define DEFINED_TWICE "#define B_H\n" TWICE

/// The files of a case of include guards with only b.h, whose identity is 1.
#define B_FILE(text) FILES(FILE_ID("b.h", 1, text))

/// Include guards: the number of loads is checked instead of the log.
static const IncludeLoadsRow s_guardRows[] = {
    {{"G1", B_FILE(G1_TEXT), TWICE, "", "b $", NULL}, 1},
    {{"G2", B_FILE("/* c */\n\n # ifndef B_H // x\n#define B_H\nb\n# endif /* y */\n// tail\n\n"),
      TWICE, "", "b $", NULL}, 1},
    {{"G3", B_FILE(G1_TEXT), "#include \"b.h\"\n#undef B_H\n#include \"b.h\"\n", "", "b $ b $",
      NULL}, 2},
    // Read again after the #undef, b.h keeps its guard: its #include of itself loads nothing.
    {{"G3b", B_FILE("#ifndef B_H\n#define B_H\n#include \"b.h\"\nb\n#endif\n"),
      "#include \"b.h\"\n#undef B_H\n#include \"b.h\"\n", "", "b $ b $", NULL}, 3},
    {{"G4", B_FILE("x\n" G1_TEXT), TWICE, "", "x $ b $ x $", NULL}, 2},
    {{"G5", B_FILE("#define X\n" G1_TEXT), TWICE, "", "b $", NULL}, 2},
    {{"G6", B_FILE("#\n" G1_TEXT), TWICE, "", "b $", NULL}, 2},
    {{"G6b", B_FILE("# 1 \"q.h\"\n" G1_TEXT), TWICE, "", "b $", NULL}, 2},
    {{"G7", B_FILE(G1_TEXT "x\n"), TWICE, "", "b $ x $ x $", NULL}, 2},
    {{"G8", B_FILE(G1_TEXT "#define Y\n"), TWICE, "", "b $", NULL}, 2},
    {{"G9", B_FILE("#ifndef B_H\n#define B_H\nb\n#else\nc\n#endif\n"), TWICE, "", "b $ c $",
      NULL}, 2},
    {{"G9b", B_FILE("#ifndef B_H\n#define B_H\nb\n#elif 1\nc\n#endif\n"), TWICE, "", "b $ c $",
      NULL}, 2},
    {{"G10", B_FILE("#ifdef B_H\n#else\n#define B_H\nb\n#endif\n"), TWICE, "", "b $", NULL}, 2},
    {{"G10b", B_FILE("#if !defined(B_H)\n#define B_H\nb\n#endif\n"), TWICE, "", "b $", NULL}, 2},
    {{"G11", B_FILE("#ifndef B_H\n#define B_H\n#if 0\np\n#else\nq\n#endif\n#endif\n"), TWICE, "",
      "q $", NULL}, 1},
    {{"G12", B_FILE("#ifndef B_H\nb\n#endif\n"), TWICE, "", "b $ b $", NULL}, 2},
    {{"G13", B_FILE(G1_TEXT), DEFINED_TWICE, "", "", NULL}, 1},
    {{"G13b", B_FILE("#ifndef B_H\n#if 1\n#else\n#endif\nb\n#endif\n"), DEFINED_TWICE, "", "",
      NULL}, 1},
    {{"G14", FILES(FILE_ID("b.h", 1, G1_TEXT), FILE_ID("c.h", 1, G1_TEXT)),
      "#include \"b.h\"\n#include \"c.h\"\n", "", "b $", NULL}, 1},
    {{"G15", FILES(FILE_ID("b.h", 1, G1_TEXT), FILE_ID("d.h", 2, G1_TEXT)),
      "#include \"b.h\"\n#include \"d.h\"\n", "", "b $", NULL}, 2},
    {{"G16", B_FILE("#ifndef\nb\n#endif\n"), TWICE,
      "error b.h:1:8 macro name missing / error b.h:1:8 macro name missing", "", NULL}, 2},
    // A malformed #ifndef is the first directive: the guard after it does not count.
    {{"G16b", B_FILE("#ifndef\n#endif\n" G1_TEXT), TWICE,
      "error b.h:1:8 macro name missing / error b.h:1:8 macro name missing", "b $", NULL}, 2},
    {{"G17", B_FILE("#ifndef B_H x\n#define B_H\nb\n#endif\n"), TWICE,
      "warning b.h:1:13 extra tokens at end of #ifndef directive", "b $", NULL}, 1},
    {{"G18", B_FILE("#ifndef B_H\n#define B_H\nb\n"), TWICE,
      "error b.h:1:2 unterminated conditional directive / "
      "error b.h:1:2 unterminated conditional directive",
      "b $", NULL}, 2},
    {{"G19", B_FILE("#ifndef B_H\n#define B_H\n#include \"b.h\"\nb\n#endif\n"), TWICE, "", "b $",
      NULL}, 2},
    {{"G20", FILES(FILE_ID("b.h", 1, "#ifndef B_H\n#define B_H\n#include \"e.h\"\nb\n#endif\n"),
                   FILE_ID("e.h", 3, "e\n")),
      TWICE, "", "e $ b $", NULL}, 2},
    {{"G21", FILES(FILE_ID("b.h", 1, G1_TEXT "#include \"e.h\"\n"), FILE_ID("e.h", 3, "e\n")),
      TWICE, "", "b $ e $ e $", NULL}, 4},
};

/// The files of most cases of #import: a.h alone.
#define A_FILE FILES(FILE_("a.h", "a\n"))

/// The files of the cases of #import of a guarded file: g.h, guarded by G.
#define G_FILE FILES(FILE_("g.h", "#ifndef G\n#define G\ng\n#endif\n"))

/// #import: the log and the number of loads are checked.
static const IncludeLoadsRow s_importRows[] = {
    {{"M1", A_FILE, "#import \"a.h\"\n#import \"a.h\"\nx\n", "", "a $ x $",
      "F\"a.h\"@0 L1 F\"a.h\"@0"}, 1},
    {{"M2", A_FILE, "#import <a.h>\nx\n", "", "a $ x $", "F<a.h>@0 L1"}, 1},
    {{"M3", A_FILE, "#include \"a.h\"\n#import \"a.h\"\n#include \"a.h\"\nx\n", "", "a $ x $",
      "F\"a.h\"@0 L1 F\"a.h\"@0 F\"a.h\"@0"}, 1},
    {{"M4", A_FILE, "#import \"a.h\"\n#include \"a.h\"\nx\n", "", "a $ x $",
      "F\"a.h\"@0 L1 F\"a.h\"@0"}, 1},
    {{"M5", A_FILE,
      "#include \"a.h\"\n#include \"a.h\"\n#import \"a.h\"\ns\n#include \"a.h\"\n", "",
      "a $ a $ s $", NULL}, 2},
    // The mark of #import is stronger than the guard.
    {{"M6", G_FILE, "#import \"g.h\"\n#undef G\n#import \"g.h\"\n#include \"g.h\"\nx\n", "",
      "g $ x $", NULL}, 1},
    // The entry holds the guard when the #import marks it.
    {{"M7", G_FILE, "#include \"g.h\"\n#import \"g.h\"\n#undef G\n#include \"g.h\"\nx\n", "",
      "g $ x $", NULL}, 1},
    // The mark survives the end of the guarded file.
    {{"M8", G_FILE, "#import \"g.h\"\n#undef G\n#include \"g.h\"\nx\n", "", "g $ x $", NULL}, 1},
    // The guard is no longer defined when the #import marks the entry.
    {{"M9", G_FILE, "#include \"g.h\"\n#undef G\n#import \"g.h\"\n#include \"g.h\"\nx\n", "",
      "g $ x $", NULL}, 1},
    // One file under two names.
    {{"M10", FILES(FILE_ID("a.h", 1, "a\n"), FILE_ID("b.h", 1, "b\n")),
      "#import \"a.h\"\n#import \"b.h\"\n#include \"b.h\"\nx\n", "", "a $ x $", NULL}, 1},
    {{"M11", A_FILE, "#define H \"a.h\"\n#import H\n#import H\nx\n", "", "a $ x $", NULL}, 1},
    // A file that imports itself.
    {{"M12", FILES(FILE_("s.h", "#import \"s.h\"\ns\n")), "#import \"s.h\"\nx\n", "", "s $ x $",
      "F\"s.h\"@0 L1 F\"s.h\"@1"}, 1},
    // The file is marked before its first line is read: its #include of itself does nothing.
    {{"M13", FILES(FILE_("s.h", "#include \"s.h\"\ns\n")), "#import \"s.h\"\nx\n", "", "s $ x $",
      "F\"s.h\"@0 L1 F\"s.h\"@1"}, 1},
    // The top-level buffer has no identity: the file of its name is entered once. self.h, which
    // is not marked, is read twice; its second #import does nothing.
    {{"M14", FILES(FILE_("self.c", "v\n#include \"self.h\"\n"),
                   FILE_("self.h", "#import \"self.c\"\n")),
      "v\n#include \"self.h\"\n", "", "v $ v $",
      "F\"self.h\"@0 L2 F\"self.c\"@2 L1 F\"self.h\"@1 L2 F\"self.c\"@2"}, 3},
    // Two files that import each other.
    {{"M15", FILES(FILE_("p.h", "#import \"q.h\"\np\n"), FILE_("q.h", "#import \"p.h\"\nq\n")),
      "#import \"p.h\"\nx\n", "", "q $ p $ x $", NULL}, 2},
    {{"M16", FILES(FILE_("o.h", "#pragma once\no\n")),
      "#import \"o.h\"\n#import \"o.h\"\n#include \"o.h\"\nx\n", "", "o $ x $", NULL}, 1},
    // An #import from an included file asks find() with that file's handle.
    {{"M17", FILES(FILE_("a.h", "a\n"), FILE_("inc.h", "#import \"a.h\"\ni\n")),
      "#include \"inc.h\"\n#import \"a.h\"\nx\n", "", "a $ i $ x $",
      "F\"inc.h\"@0 L2 F\"a.h\"@2 L1 F\"a.h\"@0"}, 2},
    {{"M18", A_FILE, "#import \"a.h\" extra\nx\n",
      "warning 1:15 extra tokens at end of #import directive", "a $ x $", "F\"a.h\"@0 L1"}, 1},
    {{"M19", A_FILE, "#import\nx\n", "error 1:8 expected \"FILENAME\" or <FILENAME>", "x $", ""},
     0},
    {{"M20", A_FILE, "#import \"nosuch.h\"\nx\n", "fatal 1:9 'nosuch.h' file not found", "",
      "F\"nosuch.h\"@0"}, 0},
    {{"M21", A_FILE, "#define ID(x) x\nID(1\n#import \"a.h\"\n2)\n",
      "error 3:2 embedding a #import directive within macro arguments is not supported / "
      "note 2:1 expansion of macro 'ID' requested here",
      "1 2 $", ""}, 0},
    {{"M22", A_FILE, "#if 0\n#import \"nosuch.h\"\n#import\n#endif\nx\n", "", "x $", ""}, 0},
    {{"M23", A_FILE, "#import_next \"a.h\"\nx\n", "error 1:2 invalid preprocessing directive",
      "x $", ""}, 0},
    {{"M24", A_FILE, "#import __has_include(\"a.h\")\nx\n",
      "error 1:9 '__has_include' must be used within a preprocessing directive", "x $", ""}, 0},
    // Asking __has_include about a file is not entering it.
    {{"M25", A_FILE, "#if __has_include(\"a.h\")\n#endif\n#import \"a.h\"\nx\n", "", "a $ x $",
      "F\"a.h\"@0 F\"a.h\"@0 L1"}, 1},
    // A file reached by #include_next and then imported is read once, and in the reverse order.
    {{"M26", FILES(FILE_("a.h", "#include_next <b.h>\na\n"), FILE_("b.h", "b\n")),
      "#include \"a.h\"\n#import \"b.h\"\nx\n", "", "b $ a $ x $",
      "F\"a.h\"@0 L1 N<b.h>@1 L2 F\"b.h\"@0"}, 2},
    {{"M27", FILES(FILE_("a.h", "#include_next <b.h>\na\n"), FILE_("b.h", "b\n")),
      "#import \"b.h\"\n#include \"a.h\"\nx\n", "", "b $ a $ x $",
      "F\"b.h\"@0 L2 F\"a.h\"@0 L1 N<b.h>@1"}, 2},
};
// clang-format on

/// Fail the test if any case of a table failed.
///
/// \param failures The number of cases that failed; their details have been printed.
/// \param count The number of cases.
static void checkFailures(size_t failures, size_t count) {
  if (failures) {
    printf("  %zu of %zu cases failed\n", failures, count);
    TEST_FAIL("unexpected results");
  }
}

/// The cases of s_rows: entering and leaving a file, the forms of the operand and their
/// diagnostics.
static void test_table(void) {
  size_t failures = 0;
  for (size_t i = 0; i != COUNT_OF(s_rows); ++i)
    if (!checkIncludeRow(&s_rows[i], 0))
      ++failures;
  checkFailures(failures, COUNT_OF(s_rows));
}

/// The cases of s_guardRows: include guards.
static void test_guard_table(void) {
  checkFailures(checkIncludeLoadsRows(s_guardRows, COUNT_OF(s_guardRows)), COUNT_OF(s_guardRows));
}

/// The cases of s_importRows: #import.
static void test_import_table(void) {
  checkFailures(
      checkIncludeLoadsRows(s_importRows, COUNT_OF(s_importRows)), COUNT_OF(s_importRows));
}

/// Check that \p src preprocesses with \p files to \p output with the diagnostics \p diags.
///
/// \param files The files, ending with an entry whose name is NULL.
/// \param src The source of "test.c".
/// \param diags The expected diagnostics, without ranges.
/// \param output The expected output.
static void
checkInclude(const PPTestFile *files, const char *src, const char *diags, const char *output) {
  IncludeRow row = {"direct", files, src, diags, output, NULL};
  TEST_ASSERT(checkIncludeRow(&row, 0), "unexpected results");
}

/// \param f The fixture.
/// \return the next token of the preprocessor that is not white space.
static Token nextToken(PPFixture *f) {
  const Token *tok;
  do
    tok = PP_next(&f->pp);
  while (tok->kind == TOK_WHITESPACE);
  return *tok;
}

/// \param f The fixture.
/// \return the number of buffers in the SourceMgr.
static size_t bufferCount(PPFixture *f) {
  return SourceBufferVector_size(&f->tsm.sm.buffers_);
}

/// A diagnostic in a continuation buffer of an earlier test buffer: the fatal error of a spliced
/// #include, described after the next buffer was started.
static void test_describe_earlier_continuation(void) {
  PPFixture f;
  PPFixture_initWithFiles(&f, FILES(FILE_("b.h", "b\n")), "#include \\\n\"nope.h\"\n");
  StringBuffer out, diags;
  StringBuffer_init(&out);
  StringBuffer_init(&diags);
  PPFixture_run(&f, &out);
  const char *src = "z\n";
  PPFixture_startBuffer(&f, src, strlen(src), "next.c");
  PPFixture_describeDiags(&f, false, &diags);
  if (strcmp(diags.data, "fatal test.c\"nope.h\" 'nope.h' file not found") != 0)
    printf("  actual: '%s'\n", diags.data);
  TEST_ASSERT(
      strcmp(diags.data, "fatal test.c\"nope.h\" 'nope.h' file not found") == 0,
      "the diagnostic is described with the name of its file");
  StringBuffer_done(&diags);
  StringBuffer_done(&out);
  PPFixture_done(&f);
}

/// An unreadable file without a reason.
static void test_no_reason(void) {
  checkInclude(
      FILES({"u.h", "u\n", 0, false, true, NULL}),
      "#include <u.h>\nb\n",
      "fatal 1:10 cannot open file 'u.h'",
      "");
}

/// After a fatal error the end of the input repeats, and a new buffer is preprocessed
/// normally; PP_stop() with two files open.
static void test_after_stop(void) {
  PPFixture f;
  PPFixture_initWithFiles(&f, FILES(FILE_("b.h", "b\n")), "a\n#include \"nope.h\"\nb\n#error c\n");
  StringBuffer out;
  StringBuffer_init(&out);
  PPFixture_run(&f, &out);
  TEST_ASSERT(strcmp(out.data, "a $") == 0, "the output stops at the fatal error");
  for (int i = 0; i != 5; ++i)
    TEST_ASSERT(PP_next(&f.pp)->kind == TOK_EOF, "the end of the input repeats");
  const char *src = "#if 1\n#include \"b.h\"\n#endif\nz\n";
  PPFixture_startBuffer(&f, src, strlen(src), "next.c");
  StringBuffer_clear(&out);
  PPFixture_run(&f, &out);
  TEST_ASSERT(strcmp(out.data, "b $ z $") == 0, "a new buffer after the fatal error");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 1, "only the fatal error");
  PPFixture_done(&f);

  // Stop while a.h and b.h are open, inside conditionals of each.
  PPFixture_initWithFiles(
      &f,
      FILES(FILE_("a.h", "#if 1\n#include \"b.h\"\n#endif\n"), FILE_("b.h", "#if 1\nb c\n")),
      "#if 1\n#include \"a.h\"\n#endif\n");
  Token tok = nextToken(&f);
  TEST_ASSERT(tok.kind == TOK_IDENT && *tok.range.start == 'b', "the first token of b.h");
  src = "z\n";
  PPFixture_startBuffer(&f, src, strlen(src), "next.c");
  StringBuffer_clear(&out);
  PPFixture_run(&f, &out);
  TEST_ASSERT(strcmp(out.data, "z $") == 0, "a new buffer after PP_stop()");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 0, "PP_stop() reports nothing");
  StringBuffer_done(&out);
  PPFixture_done(&f);
}

/// A #warning in a system header is dropped; one in another header is reported.
static void test_system_warning(void) {
  static const PPTestFile files[] = {
      {"s.h", "#warning sys\ns\n", 0, true, false, NULL},
      {"m.h", "#warning mine\nm\n", 0, false, false, NULL},
      {NULL, NULL, 0, false, false, NULL},
  };
  PPFixture f;
  PPFixture_initWithFiles(&f, files, "#include \"s.h\"\n#include \"m.h\"\n");
  StringBuffer out, diags;
  StringBuffer_init(&out);
  StringBuffer_init(&diags);
  PPFixture_run(&f, &out);
  PPFixture_describeDiags(&f, false, &diags);
  TEST_ASSERT(strcmp(out.data, "s $ m $") == 0, "the tokens of both files");
  TEST_ASSERT(strcmp(diags.data, "warning m.h:1:2 mine") == 0, "only the other header's warning");
  StringBuffer_done(&diags);
  StringBuffer_done(&out);
  PPFixture_done(&f);
}

/// The system mark of included files, and warnings in a system header.
static void test_system(void) {
  static const PPTestFile files[] = {
      {"s.h", "#include \"u.h\"\n#define A 1\n#define A 2\ns\n", 0, true, false, NULL},
      {"u.h", "u\n", 0, false, false, NULL},
      {"m.h", "#define B 1\n#define B 2\nm\n", 0, false, false, NULL},
      {NULL, NULL, 0, false, false, NULL},
  };
  PPFixture f;
  PPFixture_initWithFiles(&f, files, "#include \"s.h\"\n#include \"u.h\"\n#include \"m.h\"\nt\n");
  SourceMgr *sm = &f.tsm.sm;
  static const struct {
    char text;
    bool isSystem;
  } expected[] = {{'u', true}, {'s', true}, {'u', false}, {'m', false}, {'t', false}};
  for (size_t i = 0; i != COUNT_OF(expected); ++i) {
    Token tok = nextToken(&f);
    TEST_ASSERT(tok.kind == TOK_IDENT && *tok.range.start == expected[i].text, "the next token");
    TEST_ASSERT(
        SourceMgr_isInSystemHeader(sm, tok.range.start) == expected[i].isSystem, "the system mark");
    TEST_ASSERT(nextToken(&f).kind == TOK_EOL, "one token per line");
  }
  TEST_ASSERT(nextToken(&f).kind == TOK_EOF, "the end");
  StringBuffer diags;
  StringBuffer_init(&diags);
  PPFixture_describeDiags(&f, false, &diags);
  TEST_ASSERT(
      strcmp(
          diags.data,
          "warning m.h:2:9 'B' macro redefined / note m.h:1:9 previous definition is here") == 0,
      "only the redefinition outside the system header is reported");
  StringBuffer_done(&diags);
  PPFixture_done(&f);
}

/// The include location of the tokens of included files.
static void test_include_loc(void) {
  PPFixture f;
  PPFixture_initWithFiles(
      &f, FILES(FILE_("b.h", "b\n#include \"c.h\"\n"), FILE_("c.h", "c\n")), "#include \"b.h\"\n");
  SourceMgr *sm = &f.tsm.sm;
  Token b = nextToken(&f);
  TEST_ASSERT(b.kind == TOK_IDENT && *b.range.start == 'b', "the token of b.h");
  TEST_ASSERT(
      SourceMgr_getIncludeLoc(sm, b.range.start) == f.sb->buffer.start + 9,
      "b.h is included at the '\"' in test.c");
  TEST_ASSERT(nextToken(&f).kind == TOK_EOL, "the end of the line of b.h");
  Token c = nextToken(&f);
  TEST_ASSERT(c.kind == TOK_IDENT && *c.range.start == 'c', "the token of c.h");
  TEST_ASSERT(
      SourceMgr_getIncludeLoc(sm, c.range.start) == b.range.start + 11,
      "c.h is included at the '\"' in b.h");
  TEST_ASSERT(SourceMgr_getIncludeLoc(sm, f.sb->buffer.start) == NULL, "test.c is not included");
  PPFixture_done(&f);
}

/// Where the observer of test_observer() logs its events.
typedef struct ObserverLog {
  /// The preprocessor's source manager.
  SourceMgr *sm;
  /// One "+" for each file entered, "-LINE:COLUMN" for each one left.
  StringBuffer text;
} ObserverLog;

/// PPIncludeObserver::entered of test_observer().
static void logEntered(void *context) {
  ObserverLog *log = context;
  StringBuffer_append(&log->text, "+");
}

/// PPIncludeObserver::left of test_observer().
static void logLeft(void *context, SMLoc includeLoc) {
  ObserverLog *log = context;
  SourceBufferLineInfo where;
  TEST_ASSERT(SourceMgr_getLineInfo(log->sm, includeLoc, &where), "the location is known");
  StringBuffer_appendSprintf(
      &log->text,
      "-%zu:%zu",
      where.logicalLineNo,
      (size_t)(includeLoc - where.lineContents.data) + 1);
}

/// The observer is told of each file entered and left, at the #include that names it; not of one
/// a guard keeps out.
static void test_observer(void) {
  PPFixture f;
  PPFixture_initWithFiles(
      &f,
      FILES(FILE_("b.h", "#ifndef B\n#define B\n#include \"c.h\"\n#endif\n"), FILE_("c.h", "c\n")),
      "#include \"b.h\"\n#define H \"c.h\"\n  #include H\n#include \"b.h\"\n");
  ObserverLog log = {.sm = &f.tsm.sm};
  StringBuffer_init(&log.text);
  PP_setIncludeObserver(
      &f.pp, &(PPIncludeObserver){.context = &log, .entered = logEntered, .left = logLeft});
  StringBuffer out;
  StringBuffer_init(&out);
  PPFixture_run(&f, &out);
  TEST_ASSERT(strcmp(log.text.data, "++-3:10-1:10+-3:12") == 0, "the events");
  StringBuffer_done(&out);
  StringBuffer_done(&log.text);
  PPFixture_done(&f);
}

/// The handle given to PP_startFile() is the includer of the buffer's directives.
static void test_start_file(void) {
  PPFixture f;
  PPFixture_initUnstarted(&f);
  const PPTestFile *files = FILES(FILE_("b.h", "b\n"));
  PPFixture_setFiles(&f, files, countTestFiles(files));
  const char *src = "#include \"b.h\"\n";
  size_t len = strlen(src);
  char *data = xmalloc(len + 1);
  memcpy(data, src, len + 1);
  BufferZ bufZ;
  BufferZ_init(&bufZ, data, data + len, BufferZ_standardMallocDestructor, NULL);
  f.sb = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(
      f.sb, &bufZ, StringTable_getString(&f.tsm.st, StringRef_fromCString("t.c")), NULL);
  SourceMgr_addBuffer(&f.tsm.sm, f.sb);
  PP_startFile(&f.pp, f.sb, 5);
  StringBuffer out;
  StringBuffer_init(&out);
  PPFixture_run(&f, &out);
  TEST_ASSERT(strcmp(out.data, "b $") == 0, "the output");
  TEST_ASSERT(strcmp(f.includeLog.data, "F\"b.h\"@5 L1") == 0, "the includer is the handle");
  StringBuffer_done(&out);
  PPFixture_done(&f);
}

/// The name the handler of test_handler_name() reports; overwritten during load() and by every
/// find().
static char s_handlerName[16];

/// A find() that reports "dir/NAME" for NAME, in s_handlerName, after overwriting it.
static bool renamingFind(
    void *context,
    StringRef name,
    PPIncludeForm form,
    uintptr_t includer,
    unsigned flags,
    PPIncludeFile *file) {
  (void)context;
  (void)form;
  (void)includer;
  (void)flags;
  memset(s_handlerName, 'X', sizeof(s_handlerName));
  int len = snprintf(s_handlerName, sizeof(s_handlerName), "dir/%.*s", (int)name.length, name.data);
  file->handle = 1;
  file->identity = (uintptr_t)name.data[0];
  file->name = StringRef_fromData(s_handlerName, (size_t)len);
  file->isSystem = false;
  return true;
}

/// A load() whose text is "__FILE__\n", overwriting s_handlerName.
static bool
renamingLoad(void *context, const PPIncludeFile *file, BufferZ *content, const char **error) {
  (void)context;
  (void)file;
  (void)error;
  memcpy(s_handlerName, "garbage-garbage", sizeof(s_handlerName));
  const char *text = "__FILE__\n";
  char *data = xstrdup(text);
  BufferZ_init(content, data, data + strlen(text), BufferZ_standardMallocDestructor, NULL);
  return true;
}

/// The name reported by the handler names the buffer, and is copied at once.
static void test_handler_name(void) {
  PPFixture f;
  PPFixture_initUnstarted(&f);
  PPIncludeHandler handler = {.context = NULL, .find = renamingFind, .load = renamingLoad};
  PP_setIncludeHandler(&f.pp, &handler);
  const char *src = "#include \"b.h\"\n#include \"c.h\"\n#include \"b.h\"\n";
  PPFixture_startBuffer(&f, src, strlen(src), "test.c");
  SourceMgr *sm = &f.tsm.sm;
  static const char *const expected[] = {"dir/b.h", "dir/c.h", "dir/b.h"};
  SMLoc locs[COUNT_OF(expected)];
  for (size_t i = 0; i != COUNT_OF(expected); ++i) {
    Token tok = nextToken(&f);
    TEST_ASSERT(tok.kind == TOK_STRING, "__FILE__");
    TEST_ASSERT(
        SMRange_size(tok.range) == strlen(expected[i]) + 2 &&
            memcmp(tok.range.start + 1, expected[i], strlen(expected[i])) == 0,
        "__FILE__ is the handler's name");
    locs[i] = SourceMgr_getExpansionLoc(sm, tok.range.start);
    TEST_ASSERT(nextToken(&f).kind == TOK_EOL, "one token per line");
  }
  TEST_ASSERT(nextToken(&f).kind == TOK_EOF, "the end");
  for (size_t i = 0; i != COUNT_OF(expected); ++i) {
    SourceBuffer *buf = SourceMgr_getFileBuffer(sm, locs[i]);
    TEST_ASSERT(
        buf && strcmp(buf->filename->data, expected[i]) == 0, "the buffer is named by the handler");
  }
  PPFixture_done(&f);
}

/// An unguarded file included 300 times is loaded 300 times, each time as a new buffer.
static void test_many_loads(void) {
  StringBuffer src;
  StringBuffer_init(&src);
  for (int i = 0; i != 300; ++i)
    StringBuffer_append(&src, "#include \"b.h\"\n");
  PPFixture f;
  PPFixture_initUnstarted(&f);
  const PPTestFile *files = FILES(FILE_("b.h", "b\n"));
  PPFixture_setFiles(&f, files, countTestFiles(files));
  PPFixture_startBuffer(&f, src.data, src.length, "test.c");
  size_t before = bufferCount(&f);
  StringBuffer out;
  StringBuffer_init(&out);
  PPFixture_run(&f, &out);
  TEST_ASSERT(f.loads == 300, "300 loads");
  TEST_ASSERT(bufferCount(&f) == before + 300, "300 new buffers");
  TEST_ASSERT(out.length == 300 * 4 - 1, "300 lines of output");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 0, "no diagnostics");
  StringBuffer_done(&out);
  StringBuffer_done(&src);
  PPFixture_done(&f);
}

/// Preprocess \p src with b.h known and check that the only diagnostics are an error with the
/// message \p error, followed by \p notes notes, with no output and no call of the handler.
///
/// \param src The source of "test.c".
/// \param error The message of the error.
/// \param notes The number of notes after it.
static void checkOnlyError(const char *src, const char *error, unsigned notes) {
  PPFixture f;
  PPFixture_initWithFiles(&f, FILES(FILE_("b.h", "b\n")), src);
  StringBuffer out;
  StringBuffer_init(&out);
  PPFixture_run(&f, &out);
  TEST_ASSERT(out.length == 0, "no output");
  TEST_ASSERT(f.includeLog.length == 0, "the handler is not called");
  bool ok = TestSourceMgr_getDiagnosticCount(&f.tsm) == 1 + notes;
  for (unsigned i = 0; ok && i != 1 + notes; ++i) {
    CapturedDiagnostic *d = TestSourceMgr_getDiagnostic(&f.tsm, i);
    ok = d->kind == (i ? DIAG_KIND_NOTE : DIAG_KIND_ERROR) && (i || strcmp(d->message, error) == 0);
  }
  if (!ok)
    TestSourceMgr_dumpDiagnostics(&f.tsm);
  TEST_ASSERT(ok, "only the expected error and its notes");
  StringBuffer_done(&out);
  PPFixture_done(&f);
}

/// An expansion error or a malformed token in the operand cancels the directive
/// without a further diagnostic.
static void test_cancelled(void) {
  checkOnlyError("#define F(x) x\n#include F(\n", "unterminated function-like macro invocation", 1);
  checkOnlyError("#define Q \"b.h\"\n#include Q '\n", "unterminated character constant", 0);
  // A malformed comment before the operand. In the second case the comment runs to the end of
  // the buffer, so x is inside it.
  const IncludeRow rows[] = {
      {"comment",
       FILES(FILE_("b.h", "b\n")),
       "#include /*",
       "error 1:12 unterminated comment / note 1:10 start of comment",
       "",
       ""},
      {"comment",
       FILES(FILE_("b.h", "b\n")),
       "#include /* c\nx\n",
       "error 2:2 unterminated comment / note 1:10 start of comment",
       "",
       ""},
  };
  for (size_t i = 0; i != COUNT_OF(rows); ++i)
    TEST_ASSERT(checkIncludeRow(&rows[i], 0), "unexpected results");
}

/// Files c<FIRST>.h to c<LAST>.h, each but the last including the next one on its first line and
/// then holding the line tN; the last one holds just tLAST. Their names and texts are allocated.
typedef struct NestedFiles {
  /// The files, ending with an entry whose name is NULL.
  PPTestFile files[202];
  /// Their number.
  size_t count;
} NestedFiles;

/// Fill \p nf with c1.h to c<last>.h.
///
/// \param nf The files.
/// \param last The number of the last file (at most 200).
static void NestedFiles_init(NestedFiles *nf, int last) {
  memset(nf, 0, sizeof(*nf));
  char buf[64];
  for (int n = 1; n <= last; ++n) {
    PPTestFile *file = &nf->files[nf->count++];
    snprintf(buf, sizeof(buf), "c%d.h", n);
    file->name = xstrdup(buf);
    if (n == last)
      snprintf(buf, sizeof(buf), "t%d\n", n);
    else
      snprintf(buf, sizeof(buf), "#include \"c%d.h\"\nt%d\n", n + 1, n);
    file->text = xstrdup(buf);
  }
}

/// Free the names and texts of \p nf.
///
/// \param nf The files.
static void NestedFiles_done(NestedFiles *nf) {
  for (size_t i = 0; i != nf->count; ++i) {
    free((char *)nf->files[i].name);
    free((char *)nf->files[i].text);
  }
}

/// Preprocess "#include \"c<first>.h\"" with c1.h to c200.h and check the output: the lines
/// t<last> down to t<first>, and the diagnostics \p diags.
///
/// \param first The number of the file the source includes.
/// \param last The number of the deepest file whose line is in the output.
/// \param diags The expected diagnostics, without ranges.
static void checkNested(int first, int last, const char *diags) {
  NestedFiles nf;
  NestedFiles_init(&nf, 200);
  char src[32];
  snprintf(src, sizeof(src), "#include \"c%d.h\"\n", first);
  StringBuffer expected;
  StringBuffer_init(&expected);
  for (int n = last; n >= first; --n)
    StringBuffer_appendSprintf(&expected, "%st%d $", n == last ? "" : " ", n);
  IncludeRow row = {"nested", nf.files, src, diags, expected.data, NULL};
  TEST_ASSERT(checkIncludeRow(&row, 0), "unexpected results");
  StringBuffer_done(&expected);
  NestedFiles_done(&nf);
}

/// 199 files can be nested below the main one; the 200th is an error at its header name.
static void test_nesting_limit(void) {
  checkNested(2, 200, "");
  checkNested(1, 199, "error c199.h:1:10 #include nested too deeply");
}

/// Preprocess \p src with c1.h to c199.h, where c199.h holds `#import "e.h"` and then the line
/// t199, d.h (the line d) and e.h (the line e), and check the output, the diagnostics and the
/// number of loads. In "#include \"c1.h\"" the #import of c199.h runs at the deepest level allowed.
///
/// \param src The source of "test.c".
/// \param before The expected output before the lines of c1.h to c199.h.
/// \param after The expected output after them.
/// \param diags The expected diagnostics, without ranges.
/// \param loads The expected number of loads.
static void checkNestedImport(
    const char *src,
    const char *before,
    const char *after,
    const char *diags,
    size_t loads) {
  NestedFiles nf;
  NestedFiles_init(&nf, 199);
  PPTestFile *last = &nf.files[nf.count - 1];
  free((char *)last->text);
  last->text = xstrdup("#import \"e.h\"\nt199\n");
  // d.h, e.h and the terminating entry.
  TEST_ASSERT(nf.count + 2 < COUNT_OF(nf.files), "d.h and e.h fit before the terminator");
  nf.files[nf.count] = (PPTestFile)FILE_("d.h", "d\n");
  nf.files[nf.count + 1] = (PPTestFile)FILE_("e.h", "e\n");
  StringBuffer expected;
  StringBuffer_init(&expected);
  StringBuffer_append(&expected, before);
  for (int n = 199; n >= 1; --n)
    StringBuffer_appendSprintf(&expected, "%st%d $", expected.length ? " " : "", n);
  StringBuffer_append(&expected, after);
  IncludeRow row = {"nested #import", nf.files, src, diags, expected.data, NULL};
  TEST_ASSERT(checkIncludeRow(&row, loads), "unexpected results");
  StringBuffer_done(&expected);
  // d.h and e.h are not allocated.
  NestedFiles_done(&nf);
}

/// #import at the deepest level allowed: of a file entered before, it does nothing; of another
/// file, it is the nesting error, and the file is not recorded as entered. After the error, a file
/// entered before is entered neither by #include nor by #import.
static void test_nesting_limit_import(void) {
  checkNestedImport("#include \"e.h\"\n#include \"c1.h\"\n", "e $", "", "", 200);
  checkNestedImport(
      "#include \"c1.h\"\n#import \"e.h\"\n#include \"e.h\"\n",
      "",
      " e $",
      "error c199.h:1:9 #include nested too deeply",
      200);
  checkNestedImport(
      "#include \"d.h\"\n#include \"c1.h\"\n#include \"d.h\"\n#import \"d.h\"\n",
      "d $",
      "",
      "error c199.h:1:9 #include nested too deeply",
      200);
}

/// A file that includes itself twice reports the nesting error once and is not entered
/// again after it.
static void test_recursive_include(void) {
  PPFixture f;
  PPFixture_initWithFiles(
      &f,
      FILES(FILE_("r.h", "#include \"r.h\"\n#include \"r.h\"\nx\n"), FILE_("o.h", "o\n")),
      "#include \"r.h\"\n#include \"o.h\"\n");
  StringBuffer out, expected, diags;
  StringBuffer_init(&out);
  StringBuffer_init(&expected);
  StringBuffer_init(&diags);
  PPFixture_run(&f, &out);
  for (int i = 0; i != 199; ++i)
    StringBuffer_append(&expected, "x $ ");
  StringBuffer_append(&expected, "o $");
  PPFixture_describeDiags(&f, false, &diags);
  TEST_ASSERT(strcmp(diags.data, "error r.h:1:10 #include nested too deeply") == 0, "one error");
  TEST_ASSERT(strcmp(out.data, expected.data) == 0, "the output");
  TEST_ASSERT(f.loads == 200, "200 loads");
  StringBuffer_done(&diags);
  StringBuffer_done(&expected);
  StringBuffer_done(&out);
  PPFixture_done(&f);
}

/// Check that \p src preprocesses with \p files to \p output with the diagnostics \p diags and
/// \p loads loads.
///
/// \param files The files, ending with an entry whose name is NULL.
/// \param src The source of "test.c".
/// \param diags The expected diagnostics, without ranges.
/// \param output The expected output.
/// \param log The expected log of the handler, or NULL if it is not checked.
/// \param loads The expected number of loads.
static void checkLoads(
    const PPTestFile *files,
    const char *src,
    const char *diags,
    const char *output,
    const char *log,
    size_t loads) {
  IncludeRow row = {"direct", files, src, diags, output, log};
  TEST_ASSERT(checkIncludeRow(&row, loads), "unexpected results");
}

/// An unterminated string literal of one '"' as the first token of an operand that comes from
/// macro expansion cancels the directive: the lexer's error is the only diagnostic, nothing is
/// asked of the handler and the next line is preprocessed.
static void test_lone_quote_operand(void) {
  checkLoads(
      FILES(FILE_("b.h", "b\n")),
      "#define EMPTY\n#include EMPTY \"\nx\n",
      "error 2:17 unterminated string literal",
      "x $",
      "",
      0);
  checkLoads(
      FILES(FILE_("b.h", "b\n")),
      "#define Q \"\n#include Q\nx\n",
      "error 1:12 unterminated string literal",
      "x $",
      "",
      0);
}

/// The guard state of a file survives a file it includes, and the state of that file does
/// not leak into it.
static void test_guard_nested(void) {
  // b.h is guarded although e.h, read inside its guard, is not.
  checkLoads(
      FILES(
          FILE_("b.h", "#ifndef B_H\n#define B_H\n#include \"e.h\"\nb\n#endif\n"),
          FILE_("e.h", "e\n")),
      TWICE,
      "",
      "e $ b $",
      "F\"b.h\"@0 L1 F\"e.h\"@1 L2 F\"b.h\"@0",
      2);
  // b.h is not guarded although e.h, guarded, is the last thing it reads.
  checkLoads(
      FILES(
          FILE_("b.h", "x\n#include \"e.h\"\n"),
          FILE_("e.h", "#ifndef E_H\n#define E_H\ne\n#endif\n")),
      TWICE,
      "",
      "x $ e $ x $",
      "F\"b.h\"@0 L1 F\"e.h\"@1 L2 F\"b.h\"@0 L1 F\"e.h\"@1",
      3);
}

/// A guarded file whose #endif ends the file without a new-line.
static void test_guard_no_newline(void) {
  checkLoads(B_FILE("#ifndef B_H\n#define B_H\nb\n#endif"), TWICE, "", "b $", NULL, 1);
}

/// A guarded file that includes itself twice inside its guard is read twice, the second
/// time without effect, and the nesting limit is not reached.
static void test_guarded_recursive_include(void) {
  checkLoads(
      FILES(
          FILE_("r.h", "#ifndef R_H\n#define R_H\n#include \"r.h\"\n#include \"r.h\"\nx\n#endif\n"),
          FILE_("o.h", "o\n")),
      "#include \"r.h\"\n#include \"o.h\"\n",
      "",
      "x $ o $",
      "F\"r.h\"@0 L1 F\"r.h\"@1 L1 F\"r.h\"@1 F\"o.h\"@0 L2",
      3);
}

/// The rule that stops entering a file again after the nesting error ends with the
/// top-level buffer in which the error was reported.
static void test_limit_flag_reset(void) {
  NestedFiles nf;
  NestedFiles_init(&nf, 200);
  nf.files[nf.count].name = "r2.h";
  nf.files[nf.count].text = "t\n";
  PPFixture f;
  PPFixture_initUnstarted(&f);
  PPFixture_setFiles(&f, nf.files, nf.count + 1);
  const char *src = "#include \"r2.h\"\n#include \"c1.h\"\n";
  PPFixture_startBuffer(&f, src, strlen(src), "test.c");
  StringBuffer out;
  StringBuffer_init(&out);
  PPFixture_run(&f, &out);
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 1, "the nesting error");
  src = "#include \"r2.h\"\n#include \"r2.h\"\n";
  PPFixture_startBuffer(&f, src, strlen(src), "next.c");
  StringBuffer_clear(&out);
  PPFixture_run(&f, &out);
  TEST_ASSERT(strcmp(out.data, "t $ t $") == 0, "r2.h is entered twice in the second buffer");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 1, "no new diagnostic");
  StringBuffer_done(&out);
  PPFixture_done(&f);
  NestedFiles_done(&nf);
}

/// A file entered in one top-level buffer is not loaded again by an #import in the next one.
static void test_import_across_buffers(void) {
  static const char next[] = "#import \"a.h\"\nx\n";
  PPFixture f;
  PPFixture_initWithFiles(&f, A_FILE, "#include \"a.h\"\n");
  PPFixture_expectRest(&f, "a $", NULL, "F\"a.h\"@0 L1");
  PPFixture_startBuffer(&f, next, strlen(next), "next.c");
  PPFixture_expectRest(&f, "x $", NULL, "F\"a.h\"@0");
  TEST_ASSERT(f.loads == 1, "one load");
  PPFixture_done(&f);
}

/// An #import whose file is found but cannot be loaded records nothing: once the file can be
/// loaded, an #import of it in the next top-level buffer enters it, and an #include after that
/// does nothing.
static void test_failed_import_unrecorded(void) {
  static const char next[] = "#import \"u.h\"\n#include \"u.h\"\nx\n";
  // load() fails until the entry is made readable.
  PPTestFile files[] = {
      {"u.h", "u\n", 0, false, true, "Permission denied"}, {NULL, NULL, 0, false, false, NULL}};
  PPFixture f;
  PPFixture_initWithFiles(&f, files, "#import \"u.h\"\nx\n");
  PPFixture_expectRest(
      &f, "", "fatal 1:9 cannot open file 'u.h': Permission denied", "F\"u.h\"@0 L1");
  files[0].unreadable = false;
  PPFixture_startBuffer(&f, next, strlen(next), "next.c");
  PPFixture_expectRest(&f, "u $ x $", "", "F\"u.h\"@0 L1 F\"u.h\"@0");
  TEST_ASSERT(f.loads == 2, "one more load");
  PPFixture_done(&f);
}

/// A guarded file entered in one top-level buffer is not loaded again in the next ones, also
/// after a buffer that stopped at a fatal error.
static void test_guard_across_buffers(void) {
  static const char next1[] = "#include \"b.h\"\nx\n";
  static const char next2[] = "#include \"nope.h\"\n";
  static const char next3[] = "#include \"b.h\"\ny\n";
  PPFixture f;
  PPFixture_initWithFiles(&f, B_FILE(G1_TEXT), "#include \"b.h\"\n");
  // b.h is read and loaded in the first buffer.
  PPFixture_expectRest(&f, "b $", NULL, "F\"b.h\"@0 L1");
  PPFixture_startBuffer(&f, next1, strlen(next1), "next.c");
  PPFixture_expectRest(&f, "x $", NULL, "F\"b.h\"@0");
  PPFixture_startBuffer(&f, next2, strlen(next2), "next.c");
  PPFixture_expectRest(&f, "", NULL, "F\"nope.h\"@0");
  PPFixture_startBuffer(&f, next3, strlen(next3), "next.c");
  PPFixture_expectRest(&f, "y $", NULL, "F\"b.h\"@0");
  TEST_ASSERT(f.loads == 1, "one load");
  PPFixture_done(&f);
}

/// What the lexer reports around a guard and on the lines of its #ifndef and #endif is
/// reported once, when the file is read; also when the guard's group is skipped.
static void test_guard_diags_once(void) {
  static const char *const texts[] = {
      G1_TEXT "/* open",
      "#ifndef B_H\n#define B_H\nb\n#endif x\n",
      "#ifndef B_H x\n#define B_H\nb\n#endif\n",
  };
  static const char *const diags[] = {
      "error b.h:5:8 unterminated comment / note b.h:5:1 start of comment",
      "warning b.h:4:8 extra tokens at end of #endif directive",
      "warning b.h:1:13 extra tokens at end of #ifndef directive",
  };
  for (size_t i = 0; i != COUNT_OF(texts); ++i) {
    checkLoads(B_FILE(texts[i]), TWICE, diags[i], "b $", NULL, 1);
    checkLoads(B_FILE(texts[i]), DEFINED_TWICE, diags[i], "", NULL, 1);
  }
}

/// Check the include locations of a file entered by "#include Q" in \p src, where Q is "b.h":
/// Q as written in test.c (at \p qOffset in the test buffer unless it is SIZE_MAX), and the include
/// chain rendered before an error in a file b.h includes.
///
/// \param src The source of "test.c".
/// \param qOffset The offset of Q in the test buffer, or SIZE_MAX if Q is in a continuation buffer.
/// \param line The line of test.c that the chain names.
static void checkMacroIncludeLoc(const char *src, size_t qOffset, int line) {
  PPFixture f;
  PPFixture_initWithFiles(
      &f, FILES(FILE_("b.h", "#include \"c.h\"\nb\n"), FILE_("c.h", "#error x\n")), src);
  SourceMgr *sm = &f.tsm.sm;
  char *rendered = NULL;
  size_t renderedSize = 0;
  FILE *stream = open_memstream(&rendered, &renderedSize);
  TEST_ASSERT(stream != NULL, "open_memstream failed");
  SourceMgr_setDiagnosticHandler(sm, NULL, NULL);
  SourceMgr_setDiagnosticStream(sm, stream);
  DiagnosticOptions opts = *SourceMgr_getDiagnosticOptions(sm);
  opts.showSourceLine = false;
  opts.showCarets = false;
  SourceMgr_setDiagnosticOptions(sm, &opts);

  Token b = nextToken(&f);
  TEST_ASSERT(b.kind == TOK_IDENT && *b.range.start == 'b', "the token of b.h");
  SMLoc includeLoc = SourceMgr_getIncludeLoc(sm, b.range.start);
  TEST_ASSERT(
      includeLoc && SourceMgr_getSpellingLoc(sm, includeLoc) == includeLoc && *includeLoc == 'Q',
      "the include location is Q as written");
  TEST_ASSERT(SourceMgr_getFileBuffer(sm, includeLoc) == f.sb, "Q is in test.c");
  if (qOffset != SIZE_MAX)
    TEST_ASSERT(includeLoc == f.sb->buffer.start + qOffset, "b.h is included at Q in test.c");
  fflush(stream);
  char chain[128];
  snprintf(
      chain,
      sizeof(chain),
      "In file included from test.c:%d:\nIn file included from b.h:1:\nc.h:1:2: error: x\n",
      line);
  if (strcmp(rendered, chain) != 0)
    printf("Expected:\n[%s]\nActual:\n[%s]\n", chain, rendered);
  TEST_ASSERT(strcmp(rendered, chain) == 0, "the include chain");
  fclose(stream);
  free(rendered);
  PPFixture_done(&f);
}

/// The include location of a file entered by "#include Q" is Q in the including file, not
/// a location in an expansion buffer, also on a spliced line.
static void test_macro_include_loc(void) {
  checkMacroIncludeLoc("#define Q \"b.h\"\n#include Q\n", 25, 2);
  // On a spliced line Q is lexed in a continuation buffer; the chain names the physical line
  // where Q is.
  checkMacroIncludeLoc("#define Q \"b.h\"\n#include \\\nQ\n", SIZE_MAX, 3);
  checkMacroIncludeLoc("#define Q \"b.h\"\n#include Q \\\n\n", SIZE_MAX, 2);
}

/// A byte-order mark at the start of the main file and of an included file is skipped: a
/// guarded header that starts with one is recognized as guarded, and columns count the mark.
static void test_byte_order_mark(void) {
  checkInclude(NULL, BOM "#define A 1\nA\n", "", "1 $");

  IncludeRow guarded = {
      "guarded, with a mark",
      FILES(FILE_("g.h", BOM "#ifndef G_H\n#define G_H\n#define G 7\n#endif\n")),
      "#include \"g.h\"\n#include \"g.h\"\nG\n",
      "",
      "7 $",
      "F\"g.h\"@0 L1 F\"g.h\"@0"};
  TEST_ASSERT(checkIncludeRow(&guarded, 0), "the header is guarded");

  checkInclude(FILES(FILE_("e.h", BOM "@\n")), "#include \"e.h\"\nx\n", "", "@ $ x $");
  PPFixture f;
  PPFixture_initWithFiles(&f, FILES(FILE_("e.h", BOM "@\n")), "#include \"e.h\"\nx\n");
  Token tok = nextToken(&f);
  TEST_ASSERT(tok.kind == TOK_OTHER && *tok.range.start == '@', "the token of e.h");
  SourceBufferLineInfo info;
  TEST_ASSERT(SourceMgr_getLineInfo(&f.tsm.sm, tok.range.start, &info), "located");
  TEST_ASSERT(strcmp(info.physicalFileName->data, "e.h") == 0, "in e.h");
  TEST_ASSERT(info.physicalLineNo == 0, "line 1 (0-based)");
  TEST_ASSERT(info.loc - info.lineContents.data + 1 == 4, "column 4");
  PPFixture_done(&f);
}

#ifndef NDEBUG
/// Call PP_setIncludeHandler() after the first buffer was started.
static void setHandlerStarted(void) {
  PPFixture f;
  PPFixture_init(&f, "");
  PPIncludeHandler handler = {.context = NULL, .find = renamingFind, .load = renamingLoad};
  PP_setIncludeHandler(&f.pp, &handler);
  PPFixture_done(&f);
}
#endif

/// The handler can be set only before the first buffer. The death test forks a process of
/// its own, so this function is not run in a forked child with a time limit.
static void test_set_handler_checks(void) {
#ifndef NDEBUG
  TEST_ASSERT_ABORTS_WITH(
      setHandlerStarted(),
      "the include handler can be set only before the first buffer",
      "PP_setIncludeHandler() after PP_start()");
#endif
}

int test_pp_include_main(void) {
  printf("Running PP #include tests...\n");
  PPFixture_runIsolated(test_table, "entering files and the operand");
  PPFixture_runIsolated(test_no_reason, "an unreadable file without a reason");
  PPFixture_runIsolated(test_after_stop, "after a fatal error and PP_stop()");
  PPFixture_runIsolated(
      test_describe_earlier_continuation, "a diagnostic in an earlier continuation buffer");
  PPFixture_runIsolated(test_system, "system headers");
  PPFixture_runIsolated(test_system_warning, "#warning in a system header");
  PPFixture_runIsolated(test_include_loc, "include locations");
  PPFixture_runIsolated(test_observer, "the include observer");
  PPFixture_runIsolated(test_start_file, "PP_startFile()");
  PPFixture_runIsolated(test_handler_name, "the name reported by the handler");
  PPFixture_runIsolated(test_many_loads, "300 loads");
  PPFixture_runIsolated(test_cancelled, "a cancelled #include");
  PPFixture_runIsolated(test_lone_quote_operand, "a lone quote as the operand");
  PPFixture_runIsolated(test_nesting_limit, "the nesting limit");
  PPFixture_runIsolated(test_nesting_limit_import, "#import at the nesting limit");
  PPFixture_runIsolated(test_recursive_include, "a file that includes itself twice");
  PPFixture_runIsolated(test_guard_table, "include guards");
  PPFixture_runIsolated(test_import_table, "#import");
  PPFixture_runIsolated(test_guard_nested, "the guard state across a nested file");
  PPFixture_runIsolated(test_guard_no_newline, "a guard without a final new-line");
  PPFixture_runIsolated(test_guarded_recursive_include, "a guarded file that includes itself");
  PPFixture_runIsolated(test_limit_flag_reset, "the nesting flag ends with its buffer");
  PPFixture_runIsolated(test_guard_across_buffers, "a guarded file across top-level buffers");
  PPFixture_runIsolated(test_import_across_buffers, "#import across top-level buffers");
  PPFixture_runIsolated(test_failed_import_unrecorded, "a failed #import records nothing");
  PPFixture_runIsolated(test_guard_diags_once, "diagnostics around a guard");
  PPFixture_runIsolated(test_macro_include_loc, "the include location of a macro operand");
  PPFixture_runIsolated(test_byte_order_mark, "a byte-order mark");
  printf("Testing the checks of PP_setIncludeHandler()...\n");
  test_set_handler_checks();
  TEST_PASS();
  return 0;
}
