/// \file test_token_stream.c
/// Unit tests for the token stream: keywords, converted constants and their diagnostics, the
/// concatenation of string literals, the tokens that are dropped, pragma runs and #pragma pack,
/// the lookahead and the bracket depths.
///
/// Every test function runs in a forked child (see PPFixture_runIsolated()).

#include "TokenStream.h"

#include "PPFixture.h"
#include "test_common.h"

#include <float.h>
#include <inttypes.h>
#include <string.h>

/// A token stream over a preprocessor fixture.
typedef struct StreamFixture {
  /// The preprocessor, started on "test.c".
  PPFixture pp;
  /// The identifier table over the preprocessor's identifiers.
  IdentTable idents;
  /// The stream.
  TokenStream ts;
} StreamFixture;

/// Start a stream on \p src, with \p files for its #include directives.
///
/// \param f The fixture to initialize.
/// \param targetName The name of the target given to the preprocessor and to the stream, or NULL
///   for none.
/// \param files The files (see PPFixture_setFiles()), or NULL for no handler.
/// \param fileCount The number of \p files.
/// \param expandPack Whether to have the preprocessor expand the operand of #pragma pack (see
///   TokenStream_registerPragmas()), as the driver does.
/// \param src The NUL-terminated source.
static void StreamFixture_initWithFiles(
    StreamFixture *f,
    const char *targetName,
    const PPTestFile *files,
    size_t fileCount,
    bool expandPack,
    const char *src) {
  const Target *target = targetName ? Target_find(StringRef_fromCString(targetName)) : NULL;
  TEST_ASSERT(!targetName || target, "the target is known");
  PPFixture_initUnstarted(&f->pp);
  if (files)
    PPFixture_setFiles(&f->pp, files, fileCount);
  if (target)
    PP_setTarget(&f->pp.pp, target);
  if (expandPack)
    TokenStream_registerPragmas(&f->pp.pp);
  PPFixture_startBuffer(&f->pp, src, strlen(src), "test.c");
  IdentTable_init(&f->idents, &f->pp.idents, &f->pp.alloc);
  TokenStream_init(&f->ts, &f->pp.pp, &f->idents, target);
}

/// Start a stream on \p src, the operand of #pragma pack expanded.
///
/// \param f The fixture to initialize.
/// \param targetName The name of the target given to the preprocessor and to the stream, or NULL
///   for none.
/// \param src The NUL-terminated source.
static void StreamFixture_init(StreamFixture *f, const char *targetName, const char *src) {
  StreamFixture_initWithFiles(f, targetName, NULL, 0, true, src);
}

/// Release everything in \p f.
///
/// \param f The fixture.
static void StreamFixture_done(StreamFixture *f) {
  TokenStream_done(&f->ts);
  IdentTable_done(&f->idents);
  PPFixture_done(&f->pp);
}

/// \param kind A CToken::kind.
/// \return its name: that of a CTokenKind without CTOK_, or TokenKind_str().
static const char *kindName(int kind) {
  switch (kind) {
  case CTOK_KEYWORD:
    return "KEYWORD";
  case CTOK_INT_CONST:
    return "INT_CONST";
  case CTOK_FLOAT_CONST:
    return "FLOAT_CONST";
  case CTOK_PRAGMA_PACK:
    return "PRAGMA_PACK";
  default:
    return TokenKind_str((TokenKind)kind);
  }
}

/// \param encoding An encoding.
/// \return its name in the descriptions of tokens, " utf8", " wide" ..., empty for ordinary.
static const char *encodingName(LiteralEncoding encoding) {
  switch (encoding) {
  case LITERAL_ENCODING_ORDINARY:
    return "";
  case LITERAL_ENCODING_UTF8:
    return " utf8";
  case LITERAL_ENCODING_WIDE:
    return " wide";
  case LITERAL_ENCODING_UTF16:
    return " utf16";
  case LITERAL_ENCODING_UTF32:
    return " utf32";
  }
  return " ?";
}

/// Describe \p tok in \p out (appended): its kind's name, its spelling and its value:
/// - a keyword: the canonical keyword of its record if it is another one, and `kw=SPELLING` if
///   the keyword of its record is not spelled as the token;
/// - an integer constant: the value, `rRADIX`, ` u` if unsigned, ` lN` for N `l`s;
/// - a floating constant: the suffix, `0` for none;
/// - a character constant: the value (that of an int if ordinary, of the code unit otherwise),
///   ` multi` for several characters, the encoding;
/// - a string: the encoding, the size of a unit unless it is 1, the units in hex, and
///   ` pieces=N` unless its one piece is its range;
/// - a #pragma pack: the action, the value if one was written, `id=NAME` for an identifier;
/// - ` error` with CTOKEN_FLAG_ERROR.
///
/// \param tok The token.
/// \param out Receives the description.
static void describeToken(const CToken *tok, StringBuffer *out) {
  StringBuffer_appendSprintf(
      out, "%s %.*s", kindName(tok->kind), (int)SMRange_size(tok->range), tok->range.start);
  switch (tok->kind) {
  case CTOK_KEYWORD: {
    Keyword kw = tok->u.ident->keyword;
    const char *spelling = Keyword_spelling(kw);
    if (strlen(spelling) != SMRange_size(tok->range) ||
        memcmp(spelling, tok->range.start, strlen(spelling)) != 0)
      StringBuffer_appendSprintf(out, " kw=%s", spelling);
    if (tok->u.ident->canonical != kw)
      StringBuffer_appendSprintf(out, " %s", Keyword_spelling(tok->u.ident->canonical));
    break;
  }
  case CTOK_INT_CONST:
    StringBuffer_appendSprintf(
        out,
        " %" PRIuMAX " r%u%s",
        hostmax_to_uintmax_t(tok->u.intConst.value),
        tok->u.intConst.radix,
        tok->u.intConst.u ? " u" : "");
    if (tok->u.intConst.lc)
      StringBuffer_appendSprintf(out, " l%u", tok->u.intConst.lc);
    break;
  case CTOK_FLOAT_CONST:
    if (tok->u.floatConst.suffix)
      StringBuffer_appendSprintf(out, " %c", tok->u.floatConst.suffix);
    else
      StringBuffer_append(out, " 0");
    break;
  case TOK_CHAR_CONST:
    if (tok->u.charConst.encoding == LITERAL_ENCODING_ORDINARY)
      StringBuffer_appendSprintf(out, " %" PRId32, (int32_t)tok->u.charConst.value);
    else
      StringBuffer_appendSprintf(out, " %" PRIu32, tok->u.charConst.value);
    StringBuffer_appendSprintf(
        out,
        "%s%s",
        tok->u.charConst.multiChar ? " multi" : "",
        encodingName(tok->u.charConst.encoding));
    break;
  case TOK_STRING:
    StringBuffer_append(out, encodingName(tok->u.string.encoding));
    if (tok->u.string.unitSize != 1)
      StringBuffer_appendSprintf(out, " x%u", tok->u.string.unitSize);
    for (size_t i = 0; i != tok->u.string.length; ++i) {
      uint32_t unit;
      if (tok->u.string.unitSize == 1) {
        unit = (unsigned char)tok->u.string.data[i];
      } else {
        memcpy(&unit, tok->u.string.data + i * sizeof(uint32_t), sizeof(unit));
      }
      StringBuffer_appendSprintf(out, " %02" PRIx32, unit);
    }
    if (tok->u.string.pieceCount != 1 || tok->u.string.pieces[0].start != tok->range.start ||
        tok->u.string.pieces[0].end != tok->range.end)
      StringBuffer_appendSprintf(out, " pieces=%zu", tok->u.string.pieceCount);
    break;
  case CTOK_PRAGMA_PACK: {
    static const char *const actions[] = {"SET", "RESET", "PUSH", "POP", "SHOW"};
    StringBuffer_appendSprintf(out, " %s", actions[tok->u.pragmaPack.action]);
    if (tok->u.pragmaPack.hasValue)
      StringBuffer_appendSprintf(out, " %u", tok->u.pragmaPack.value);
    if (tok->u.pragmaPack.ident)
      StringBuffer_appendSprintf(out, " id=%s", tok->u.pragmaPack.ident->name->data);
    break;
  }
  default:
    break;
  }
  if (tok->flags & CTOKEN_FLAG_ERROR)
    StringBuffer_append(out, " error");
}

/// A case of the stream: a source, the tokens and the diagnostics.
typedef struct StreamRow {
  /// The name of the case, for the messages.
  const char *name;
  /// The names of the targets to run it on, separated by single spaces, or NULL for no target.
  const char *targets;
  /// The NUL-terminated source.
  const char *src;
  /// The tokens up to TOK_EOF, each described by describeToken(), separated by " | ".
  const char *tokens;
  /// The expected diagnostics, described as PPFixture_describeDiags() does without ranges.
  const char *diags;
} StreamRow;

/// Run \p row on one target and compare.
///
/// \param row The case.
/// \param target The name of the target, or NULL.
/// \return true if the tokens and the diagnostics are the expected ones; otherwise the details
///   have been printed.
static bool checkRowOn(const StreamRow *row, const char *target) {
  StreamFixture f;
  StreamFixture_init(&f, target, row->src);
  StringBuffer tokens, diags;
  StringBuffer_init(&tokens);
  StringBuffer_init(&diags);
  const CToken *tok;
  while ((tok = TokenStream_next(&f.ts))->kind != TOK_EOF) {
    if (tokens.length)
      StringBuffer_append(&tokens, " | ");
    describeToken(tok, &tokens);
  }
  PPFixture_describeDiags(&f.pp, false, &diags);
  bool ok = strcmp(tokens.data, row->tokens) == 0 && strcmp(diags.data, row->diags) == 0;
  if (!ok) {
    printf("FAIL: %s (%s)\n", row->name, target ? target : "no target");
    printf("  tokens:   expected [%s]\n            got      [%s]\n", row->tokens, tokens.data);
    printf("  diags:    expected [%s]\n            got      [%s]\n", row->diags, diags.data);
  }
  StringBuffer_done(&diags);
  StringBuffer_done(&tokens);
  StreamFixture_done(&f);
  return ok;
}

/// Check every case of \p rows on each of its targets; fail the test after printing all the
/// failures.
///
/// \param rows The cases.
/// \param count Their number.
static void checkRows(const StreamRow *rows, size_t count) {
  size_t failures = 0;
  for (size_t i = 0; i != count; ++i) {
    const StreamRow *row = &rows[i];
    if (!row->targets) {
      failures += !checkRowOn(row, NULL);
      continue;
    }
    StringBuffer targets;
    StringBuffer_initFromCString(&targets, row->targets);
    for (char *name = strtok(targets.data, " "); name; name = strtok(NULL, " "))
      failures += !checkRowOn(row, name);
    StringBuffer_done(&targets);
  }
  TEST_ASSERT(failures == 0, "every case gives its tokens and diagnostics");
}

/// The two Linux targets: plain char signed, then unsigned.
#define LINUX_TARGETS "x86_64-linux-gnu aarch64-linux-gnu"

// clang-format off
/// Keywords, identifiers and the tokens that are dropped.
static const StreamRow s_wordRows[] = {
    {"a keyword, an identifier, a punctuator", NULL, "int x;",
     "KEYWORD int | IDENT x | SEMI ;", ""},
    {"alternative spellings", NULL, "__inline__ __signed__ x",
     "KEYWORD __inline__ inline | KEYWORD __signed__ signed | IDENT x", ""},
    {"a macro expanding to a keyword", NULL, "#define inline __inline__\ninline\n",
     "KEYWORD __inline__ inline", ""},
    {"a keyword made by ##", NULL, "#define CAT(a,b) a##b\nCAT(un,signed)\n",
     "KEYWORD unsigned", ""},
    {"a keyword is an identifier in #if", NULL, "#define int 1\n#if defined(int)\nyes\n#endif\n",
     "IDENT yes", ""},
    {"names that are not keywords", NULL, "typeof asm __func__",
     "IDENT typeof | IDENT asm | IDENT __func__", ""},
    {"white space, new-lines and comments", NULL, "  a /* c */\n\n  b // d\n",
     "IDENT a | IDENT b", ""},
    {"a stray character", NULL, "@", "", "error 1:1 stray '@' in program"},
    {"a stray character between tokens", NULL, "a ` b", "IDENT a | IDENT b",
     "error 1:3 stray '`' in program"},
    {"a pragma directive is dropped", NULL, "#pragma vendor }\nx\n", "IDENT x", ""},
    {"a _Pragma is dropped", NULL, "a _Pragma(\"vendor { 'q\") b", "IDENT a | IDENT b", ""},
    {"the end", NULL, "", "", ""},
};

/// Integer and floating constants.
static const StreamRow s_numberRows[] = {
    {"radixes and suffixes", NULL, "0x10 017 42u 42ull",
     "INT_CONST 0x10 16 r16 | INT_CONST 017 15 r8 | INT_CONST 42u 42 r10 u | "
     "INT_CONST 42ull 42 r10 u l2", ""},
    {"long", NULL, "7L 0", "INT_CONST 7L 7 r10 l1 | INT_CONST 0 0 r8", ""},
    {"too large for any type", NULL, "18446744073709551616",
     "INT_CONST 18446744073709551616 0 r0 error",
     "error 1:1 integer literal is too large to be represented in any integer type"},
    {"a malformed integer", NULL, "12a", "INT_CONST 12a 0 r0 error",
     "error 1:1 invalid integer constant"},
    {"decimal, only unsigned", "x86_64-linux-gnu", "9223372036854775808",
     "INT_CONST 9223372036854775808 9223372036854775808 r10",
     "warning 1:1 integer literal is too large to be represented in a signed integer type, "
     "interpreting as unsigned"},
    {"decimal, only unsigned, with l", "x86_64-linux-gnu", "9223372036854775808l",
     "INT_CONST 9223372036854775808l 9223372036854775808 r10 l1",
     "warning 1:1 integer literal is too large to be represented in a signed integer type, "
     "interpreting as unsigned"},
    {"the largest signed decimal", "x86_64-linux-gnu", "9223372036854775807",
     "INT_CONST 9223372036854775807 9223372036854775807 r10", ""},
    {"unsigned decimal", "x86_64-linux-gnu", "9223372036854775808u",
     "INT_CONST 9223372036854775808u 9223372036854775808 r10 u", ""},
    {"hexadecimal, only unsigned", "x86_64-linux-gnu", "0x8000000000000000",
     "INT_CONST 0x8000000000000000 9223372036854775808 r16", ""},
    {"binary constants", "x86_64-linux-gnu",
     "0b101 0B11u 0b1000000000000000000000000000000000000000000000000000000000000000",
     "INT_CONST 0b101 5 r2 | INT_CONST 0B11u 3 r2 u | "
     "INT_CONST 0b1000000000000000000000000000000000000000000000000000000000000000 "
     "9223372036854775808 r2", ""},
    {"a binary prefix without digits", NULL, "0b", "INT_CONST 0b 0 r0 error",
     "error 1:1 invalid binary constant"},
    {"a digit that is not binary", NULL, "0b12", "INT_CONST 0b12 0 r0 error",
     "error 1:1 invalid binary constant"},
    {"a binary constant with an e", NULL, "0b1e1", "INT_CONST 0b1e1 0 r0 error",
     "error 1:1 invalid binary constant"},
    {"floating suffixes", NULL, "1.5 1e10f 0x1p3L 2.F 3.l",
     "FLOAT_CONST 1.5 0 | FLOAT_CONST 1e10f f | FLOAT_CONST 0x1p3L L | FLOAT_CONST 2.F f | "
     "FLOAT_CONST 3.l L", ""},
    {"a malformed floating constant", NULL, "1e+", "FLOAT_CONST 1e+ 0 error",
     "error 1:1 invalid floating-point constant"},
    {"a floating constant out of range", NULL, "1e999", "FLOAT_CONST 1e999 0",
     "warning 1:1 magnitude of floating-point constant too large for type 'double'; maximum is "
     "1.7976931348623157E+308"},
};

/// Character constants and string literals.
static const StreamRow s_literalRows[] = {
    {"plain char signed", "x86_64-linux-gnu", "'a' 'ab' '\\377'",
     "CHAR_CONST 'a' 97 | CHAR_CONST 'ab' 24930 multi | CHAR_CONST '\\377' -1",
     "warning 1:5 multi-character character constant"},
    {"no target: plain char signed", NULL, "'\\377'", "CHAR_CONST '\\377' -1", ""},
    {"plain char unsigned", "aarch64-linux-gnu", "'\\377'", "CHAR_CONST '\\377' 255", ""},
    {"four characters", LINUX_TARGETS, "'abcd'", "CHAR_CONST 'abcd' 1633837924 multi", ""},
    {"four characters, an int on every target", LINUX_TARGETS, "'\\377\\377\\377\\377'",
     "CHAR_CONST '\\377\\377\\377\\377' -1 multi", ""},
    {"five characters", LINUX_TARGETS, "'abcde'", "CHAR_CONST 'abcde' 1650680933 multi",
     "warning 1:1 multi-character character constant / "
     "warning 1:1 character constant too long for its type"},
    {"a character of two bytes", NULL, "'\xc3\xa9'", "CHAR_CONST '\xc3\xa9' 0 error",
     "error 1:1 character too large for enclosing character literal type"},
    {"a universal character name of two bytes", NULL, "'\\u00e9'", "CHAR_CONST '\\u00e9' 0 error",
     "error 1:1 character too large for enclosing character literal type"},
    {"an invalid escape", NULL, "'\\xfff'", "CHAR_CONST '\\xfff' 0 error",
     "error 1:2 hex escape sequence out of range in character constant"},
    {"prefixed", NULL, "u'a' L'b' U'c'",
     "CHAR_CONST u'a' 97 utf16 | CHAR_CONST L'b' 98 wide | CHAR_CONST U'c' 99 utf32", ""},
    {"a wide code unit", "x86_64-linux-gnu", "L'\\xffffffff'",
     "CHAR_CONST L'\\xffffffff' 4294967295 wide", ""},
    {"malformed in the lexer", NULL, "'a", "CHAR_CONST 'a 0 error",
     "error 1:3 unterminated character constant"},
    {"a string", NULL, "\"x\\n\"", "STRING \"x\\n\" 78 0a", ""},
    {"an empty string", NULL, "\"\"", "STRING \"\"", ""},
    {"a UTF-8 string", NULL, "u8\"\xc3\xa9\"", "STRING u8\"\xc3\xa9\" utf8 c3 a9", ""},
    {"a wide string", "x86_64-linux-gnu", "L\"ab\"", "STRING L\"ab\" wide x4 61 62", ""},
    {"a UTF-16 string", NULL, "u\"\xf0\x9f\x98\x80\"",
     "STRING u\"\xf0\x9f\x98\x80\" utf16 x2 d83d de00", ""},
    {"a string with an invalid escape", NULL, "\"\\q\"", "STRING \"\\q\" error",
     "error 1:2 unknown escape sequence '\\q' in string literal"},
    {"a string malformed in the lexer", NULL, "\"abc", "STRING \"abc error",
     "error 1:5 unterminated string literal"},
};
/// Adjacent string literals.
static const StreamRow s_concatRows[] = {
    {"two ordinary pieces", NULL, "\"a\" \"b\"", "STRING \"a\" 61 62 pieces=2", ""},
    {"an ordinary piece and a UTF-8 one", NULL, "\"a\" u8\"b\"",
     "STRING \"a\" utf8 61 62 pieces=2", ""},
    {"a wide piece and an ordinary one", NULL, "L\"a\" \"b\"",
     "STRING L\"a\" wide x4 61 62 pieces=2", ""},
    {"the escapes of an ordinary piece give wide units", NULL, "\"\\xff\\x1234\" L\"b\"",
     "STRING \"\\xff\\x1234\" wide x4 ff 1234 62 pieces=2", ""},
    {"an ordinary piece before a wide one", NULL, "\"\\xff\" L\"x\"",
     "STRING \"\\xff\" wide x4 ff 78 pieces=2", ""},
    {"the characters of an ordinary piece are converted", NULL, "\"\xc3\xa9\" u\"x\"",
     "STRING \"\xc3\xa9\" utf16 x2 e9 78 pieces=2", ""},
    {"an ordinary piece converted to surrogates", NULL, "\"\xf0\x9f\x98\x80\" u\"\"",
     "STRING \"\xf0\x9f\x98\x80\" utf16 x2 d83d de00 pieces=2", ""},
    {"an ordinary piece that is not UTF-8 in a wide string", NULL, "\"\xff\" L\"x\"",
     "STRING \"\xff\" wide x4 pieces=2 error",
     "error 1:2 illegal character encoding in string literal"},
    {"UTF-16 and UTF-32 pieces", NULL, "u\"a\" U\"b\"", "STRING u\"a\" utf16 x2 61 pieces=2 error",
     "error 1:6 unsupported non-standard concatenation of string literals"},
    {"UTF-8 and wide pieces", NULL, "u8\"a\" L\"b\"", "STRING u8\"a\" utf8 61 pieces=2 error",
     "error 1:7 unsupported non-standard concatenation of string literals"},
    {"wide and UTF-16 pieces", NULL, "L\"a\" u\"b\"", "STRING L\"a\" wide x4 61 pieces=2 error",
     "error 1:6 unsupported non-standard concatenation of string literals"},
    {"every piece with another prefix is reported", NULL, "\"x\" u\"a\" U\"b\" L\"c\" u\"d\"",
     "STRING \"x\" utf16 x2 78 61 64 pieces=5 error",
     "error 1:10 unsupported non-standard concatenation of string literals / "
     "error 1:15 unsupported non-standard concatenation of string literals"},
    {"no escape spans two pieces", NULL, "\"a\" \"\\x4\" \"1\"",
     "STRING \"a\" 61 04 31 pieces=3", ""},
    {"a piece from a macro", NULL, "#define M \"m\"\n\"a\" M \"b\"\n",
     "STRING \"a\" 61 6d 62 pieces=3", ""},
    {"pieces on two lines with a directive between", NULL, "\"a\"\n#define X\n\"b\"\n",
     "STRING \"a\" 61 62 pieces=2", ""},
    {"an ignored pragma between two pieces", NULL, "\"a\" _Pragma(\"vendor }\") \"b\"",
     "STRING \"a\" 61 62 pieces=2", ""},
    {"a malformed pack between two pieces", NULL, "\"a\" _Pragma(\"pack(3)\") \"b\"",
     "STRING \"a\" 61 62 pieces=2",
     "warning 1:5 expected #pragma pack parameter to be '1', '2', '4', '8', or '16'"},
    {"an unsupported pragma between two pieces", NULL, "\"a\"\n#pragma ms_struct on\n\"b\"\n",
     "STRING \"a\" 61 62 pieces=2", "error 2:9 #pragma ms_struct is not supported"},
    {"a string and the next token", NULL, "\"a\" x \"b\"",
     "STRING \"a\" 61 | IDENT x | STRING \"b\" 62", ""},
    {"a stray character separates two strings", NULL, "\"a\" @ \"b\"",
     "STRING \"a\" 61 | STRING \"b\" 62", "error 1:5 stray '@' in program"},
    {"an invalid escape in the second piece", NULL, "\"a\" \"\\q\"",
     "STRING \"a\" pieces=2 error",
     "error 1:6 unknown escape sequence '\\q' in string literal"},
    // As in Clang, a hex escape out of range is not reported after an out-of-range hex escape,
    // an invalid universal character name, an invalid UTF-8 byte or an incompatible prefix in
    // the string; after any other error it is.
    {"a hex escape out of range after one", NULL, "\"\\xfff\" \"\\x1ff\"",
     "STRING \"\\xfff\" pieces=2 error", "error 1:2 hex escape sequence out of range in string literal"},
    {"\\x without digits after a hex escape out of range", NULL, "\"\\xfff\" \"\\x\"",
     "STRING \"\\xfff\" pieces=2 error", "error 1:2 hex escape sequence out of range in string literal / error 1:10 \\x used with no following hex digits in string literal"},
    {"a hex escape out of range after \\x without digits", NULL, "\"\\x\" \"\\xfff\"",
     "STRING \"\\x\" pieces=2 error", "error 1:2 \\x used with no following hex digits in string literal / error 1:7 hex escape sequence out of range in string literal"},
    {"a hex escape out of range after an octal one", NULL, "\"\\777\" \"\\xfff\"",
     "STRING \"\\777\" pieces=2 error",
     "error 1:2 octal escape sequence out of range in string literal / error 1:9 hex escape sequence out of range in string literal"},
    {"a hex escape out of range after an unknown escape", NULL, "\"\\q\" \"\\xfff\"",
     "STRING \"\\q\" pieces=2 error",
     "error 1:2 unknown escape sequence '\\q' in string literal / error 1:7 hex escape sequence out of range in string literal"},
    {"a hex escape out of range after a UCN below 0xA0", NULL, "\"\\u0041\" \"\\xfff\"",
     "STRING \"\\u0041\" pieces=2 error",
     "error 1:2 universal character name specifies invalid character in string literal"},
    {"\\x without digits after a UCN below 0xA0", NULL, "\"\\u0041\" \"\\x\"",
     "STRING \"\\u0041\" pieces=2 error",
     "error 1:2 universal character name specifies invalid character in string literal / "
     "error 1:11 \\x used with no following hex digits in string literal"},
    {"a hex escape out of range after a surrogate UCN", NULL, "\"\\ud800\" \"\\xfff\"",
     "STRING \"\\ud800\" pieces=2 error",
     "error 1:2 universal character name specifies invalid Unicode character in string "
     "literal"},
    {"a hex escape out of range after a UCN above 0x10FFFF", NULL,
     "\"\\U00110000\" \"\\xfff\"", "STRING \"\\U00110000\" pieces=2 error",
     "error 1:2 universal character name specifies invalid Unicode character in string "
     "literal"},
    {"a hex escape out of range after an incomplete UCN", NULL, "\"\\u12\" \"\\xfff\"",
     "STRING \"\\u12\" pieces=2 error",
     "error 1:2 incomplete universal character name in string literal"},
    {"a hex escape out of range after invalid UTF-8", NULL, "u8\"\xff\" u8\"\\xfff\"",
     "STRING u8\"\xff\" utf8 pieces=2 error",
     "error 1:4 illegal character encoding in string literal"},
    {"\\x without digits after invalid UTF-8", NULL, "u8\"\xff\" u8\"\\x\"",
     "STRING u8\"\xff\" utf8 pieces=2 error",
     "error 1:4 illegal character encoding in string literal / error 1:10 \\x used with no following hex digits in string literal"},
    {"a hex escape out of range after an incompatible prefix", NULL,
     "u\"a\" U\"b\" u\"\\x10000\"", "STRING u\"a\" utf16 x2 pieces=3 error",
     "error 1:6 unsupported non-standard concatenation of string literals"},
    {"\\x without digits after an incompatible prefix", NULL, "u\"a\" U\"b\" u\"\\x\"",
     "STRING u\"a\" utf16 x2 pieces=3 error",
     "error 1:6 unsupported non-standard concatenation of string literals / error 1:13 \\x used with no following hex digits in string literal"},
    {"a UTF-16 hex escape out of range after one", NULL, "u\"\\x10000\" u\"\\x10000\"",
     "STRING u\"\\x10000\" utf16 x2 pieces=2 error", "error 1:3 hex escape sequence out of range in string literal"},
    {"two pieces with the same error", NULL, "\"\\x\" \"\\x\"", "STRING \"\\x\" pieces=2 error",
     "error 1:2 \\x used with no following hex digits in string literal / "
     "error 1:7 \\x used with no following hex digits in string literal"},
    {"errors in the first and the third piece", NULL, "\"\\x\" \"a\" \"\\x\"",
     "STRING \"\\x\" pieces=3 error",
     "error 1:2 \\x used with no following hex digits in string literal / "
     "error 1:11 \\x used with no following hex digits in string literal"},
    {"a piece malformed in the lexer", NULL, "\"\\q\" \"b", "STRING \"\\q\" pieces=2 error",
     "error 1:8 unterminated string literal"},
};

/// The texts of Clang's warnings about a malformed #pragma pack.
#define NO_LPAREN "missing '(' after '#pragma pack' - ignoring"
#define NO_RPAREN "missing ')' after '#pragma pack' - ignoring"
#define BAD_ACTION "unknown action for '#pragma pack' - ignored"
#define MALFORMED "expected integer or identifier in '#pragma pack' - ignored"
#define EXTRA "extra tokens at end of '#pragma pack' - ignored"
#define BAD_VALUE "expected #pragma pack parameter to be '1', '2', '4', '8', or '16'"

/// Pragma runs: #pragma pack, #pragma ms_struct and the others.
static const StreamRow s_pragmaRows[] = {
    {"push with a value", NULL, "#pragma pack(push, 4)\n", "PRAGMA_PACK pack PUSH 4", ""},
    {"push alone", NULL, "#pragma pack(push)\n", "PRAGMA_PACK pack PUSH", ""},
    {"push with an identifier", NULL, "#pragma pack(push, x)\n", "PRAGMA_PACK pack PUSH id=x",
     ""},
    {"push with an identifier and a value", NULL, "#pragma pack(push, x, 8)\n",
     "PRAGMA_PACK pack PUSH 8 id=x", ""},
    {"pop alone", NULL, "#pragma pack(pop)\n", "PRAGMA_PACK pack POP", ""},
    {"pop with an identifier", NULL, "#pragma pack(pop, x)\n", "PRAGMA_PACK pack POP id=x", ""},
    {"pop with a value", NULL, "#pragma pack(pop, 2)\n", "PRAGMA_PACK pack POP 2", ""},
    // Clang warns that this is undefined when it acts on it, not when it reads it.
    {"pop with an identifier and a value", NULL, "#pragma pack(pop, x, 4)\n",
     "PRAGMA_PACK pack POP 4 id=x", ""},
    {"a value", NULL, "#pragma pack(2)\n", "PRAGMA_PACK pack SET 2", ""},
    {"no value", NULL, "#pragma pack()\n", "PRAGMA_PACK pack RESET", ""},
    {"the value 0", NULL, "#pragma pack(0)\n", "PRAGMA_PACK pack SET 0", ""},
    {"push with the value 0", NULL, "#pragma pack(push, 0)\n", "PRAGMA_PACK pack PUSH 0", ""},
    {"pop with the value 0", NULL, "#pragma pack(pop, 0)\n", "PRAGMA_PACK pack POP 0", ""},
    {"the values of integer constants", NULL,
     "#pragma pack(1)\n#pragma pack(4u)\n#pragma pack(0x8)\n#pragma pack(16)\n",
     "PRAGMA_PACK pack SET 1 | PRAGMA_PACK pack SET 4 | PRAGMA_PACK pack SET 8 | "
     "PRAGMA_PACK pack SET 16", ""},
    {"show", NULL, "#pragma pack(show)\n", "PRAGMA_PACK pack SHOW", ""},
    {"a macro in the operand", NULL, "#define N 1\n#pragma pack(push, N)\n",
     "PRAGMA_PACK pack PUSH 1", ""},
    {"a function-like macro in the operand", NULL, "#define P(x) x\n#pragma pack(P(2))\n",
     "PRAGMA_PACK pack SET 2", ""},
    {"a _Pragma in a macro", NULL,
     "#define N 1\n#define M _Pragma(\"pack(push, N)\") int x;\nM\n#pragma pack(pop)\n",
     "PRAGMA_PACK _Pragma PUSH 1 | KEYWORD int | IDENT x | SEMI ; | PRAGMA_PACK pack POP", ""},
    {"between two declarations", NULL, "int a; _Pragma(\"pack(1)\") int b;",
     "KEYWORD int | IDENT a | SEMI ; | PRAGMA_PACK _Pragma SET 1 | KEYWORD int | IDENT b | "
     "SEMI ;", ""},
    {"in the middle of a declaration", NULL, "int _Pragma(\"pack(1)\") x;",
     "KEYWORD int | PRAGMA_PACK _Pragma SET 1 | IDENT x | SEMI ;", ""},
    {"between two string pieces", NULL, "\"a\" _Pragma(\"pack(1)\") \"b\"",
     "STRING \"a\" 61 | PRAGMA_PACK _Pragma SET 1 | STRING \"b\" 62", ""},
    {"a directive between two string pieces", NULL, "\"a\"\n#pragma pack(1)\n\"b\"\n",
     "STRING \"a\" 61 | PRAGMA_PACK pack SET 1 | STRING \"b\" 62", ""},
    {"no '('", NULL, "#pragma pack 4\n", "", "warning 1:14 " NO_LPAREN},
    {"nothing after pack", NULL, "#pragma pack\nx\n", "IDENT x", "warning 1:13 " NO_LPAREN},
    {"an invalid value", NULL, "#pragma pack(3)\n", "", "warning 1:9 " BAD_VALUE},
    {"a value too large", NULL, "#pragma pack(32)\n", "", "warning 1:9 " BAD_VALUE},
    {"a floating value", NULL, "#pragma pack(4.0)\n", "", "warning 1:9 " BAD_VALUE},
    {"an invalid value with push", NULL, "#pragma pack(push, x, 3)\n", "",
     "warning 1:9 " BAD_VALUE},
    {"an invalid value with pop", NULL, "#pragma pack(pop, 0x3)\n", "", "warning 1:9 " BAD_VALUE},
    {"a malformed value", NULL, "#pragma pack(12a)\n", "", "error 1:14 invalid integer constant"},
    {"a malformed hexadecimal value", NULL, "#pragma pack(0x)\n", "",
     "error 1:14 invalid hex constant"},
    {"a malformed floating value", NULL, "#pragma pack(1e)\n", "",
     "error 1:14 invalid floating-point constant"},
    {"a malformed floating value in a _Pragma", NULL, "_Pragma(\"pack(1e)\")", "",
     "error 1:1 invalid floating-point constant / note <scratch space>1e expanded from here"},
    {"a malformed floating value with push", NULL, "#pragma pack(push, 1e)\n", "",
     "error 1:20 invalid floating-point constant"},
    {"a malformed floating value with pop and an identifier", NULL,
     "#pragma pack(pop, x, 1e)\n", "", "error 1:22 invalid floating-point constant"},
    {"a value too large for any type", NULL, "#pragma pack(18446744073709551616)\n", "",
     "error 1:14 integer literal is too large to be represented in any integer type"},
    {"a value only unsigned", NULL, "#pragma pack(9223372036854775808)\n", "",
     "warning 1:14 integer literal is too large to be represented in a signed integer type, "
     "interpreting as unsigned / warning 1:9 " BAD_VALUE},
    {"a floating value out of range", NULL, "#pragma pack(1e999)\n", "",
     "warning 1:14 magnitude of floating-point constant too large for type 'double'; maximum is "
     "1.7976931348623157E+308 / warning 1:9 " BAD_VALUE},
    {"no ')' after a value", NULL, "#pragma pack(push, 4\n", "", "warning 1:21 " NO_RPAREN},
    {"no ',' after push", NULL, "#pragma pack(push 4)\n", "", "warning 1:19 " NO_RPAREN},
    {"nothing after the second ','", NULL, "#pragma pack(push, x, )\n", "",
     "warning 1:23 " MALFORMED},
    {"an identifier after the second ','", NULL, "#pragma pack(push, x, y)\n", "",
     "warning 1:23 " MALFORMED},
    {"nothing after the first ','", NULL, "#pragma pack(push, )\n", "", "warning 1:20 " MALFORMED},
    {"a value after a value", NULL, "#pragma pack(push, 4, 8)\n", "", "warning 1:21 " NO_RPAREN},
    {"an unknown action", NULL, "#pragma pack(foo)\n", "", "warning 1:14 " BAD_ACTION},
    {"extra tokens", NULL, "#pragma pack(2) x\n", "", "warning 1:17 " EXTRA},
    {"no ')' after a single value", NULL, "#pragma pack(2\n", "", "warning 1:15 " NO_RPAREN},
    {"nothing after '('", NULL, "#pragma pack(\n", "", "warning 1:14 " NO_RPAREN},
    {"no ')' after show", NULL, "#pragma pack(show\n", "", "warning 1:18 " NO_RPAREN},
    {"a value after show", NULL, "#pragma pack(show, 4)\n", "", "warning 1:18 " NO_RPAREN},
    {"a negative value", NULL, "#pragma pack(-1)\n", "", "warning 1:14 " NO_RPAREN},
    {"a keyword as the action", NULL, "#pragma pack(int)\n", "", "warning 1:14 " NO_RPAREN},
    {"a keyword as the identifier", NULL, "#pragma pack(push, int)\n", "",
     "warning 1:20 " MALFORMED},
    {"a malformed _Pragma is reported at _Pragma", NULL, "x _Pragma(\"pack(3)\") y",
     "IDENT x | IDENT y", "warning 1:3 " BAD_VALUE},
    {"a malformed _Pragma without '('", NULL, "_Pragma(\"pack\")", "",
     "warning 1:1 " NO_LPAREN},
    {"__LINE__ in a _Pragma is the line of _Pragma", NULL,
     "#line 3\n_Pragma(\"pack(__LINE__)\")\n#line 2\n_Pragma(\"pack(__LINE__)\")\n",
     "PRAGMA_PACK _Pragma SET 2", "warning 3:1 " BAD_VALUE},
    {"__FILE__ in a _Pragma is a string", NULL, "#line 3 \"t.c\"\n_Pragma(\"pack(__FILE__)\")\n",
     "", "warning 3:1 " NO_RPAREN},
    {"an unterminated invocation in a _Pragma", NULL, "#define F(x) x\n_Pragma(\"pack(F(\")\n", "",
     "error 2:1 unterminated function-like macro invocation / "
     "note <scratch space>F expanded from here / note 1:9 macro 'F' defined here / "
     "warning 2:1 " NO_RPAREN},
    {"a failed invocation in the operand", NULL,
     "#define F(x) x\n#pragma pack(1)\n#pragma pack(F(1,2))\n#pragma pack(show)\n",
     "PRAGMA_PACK pack SET 1 | PRAGMA_PACK pack SHOW",
     "error 3:18 too many arguments provided to function-like macro invocation / "
     "note 1:9 macro 'F' defined here / warning 3:14 " BAD_ACTION},
    {"a failed invocation in a _Pragma", NULL,
     "#define F(x) x\n#pragma pack(1)\n_Pragma(\"pack(F(1,2))\")\n#pragma pack(show)\n",
     "PRAGMA_PACK pack SET 1 | PRAGMA_PACK pack SHOW",
     "error 3:1 too many arguments provided to function-like macro invocation / "
     "note <scratch space>2)) expanded from here / note 1:9 macro 'F' defined here / "
     "warning 3:1 " BAD_ACTION},
    {"ms_struct on", NULL, "#pragma ms_struct on\nx\n", "IDENT x",
     "error 1:9 #pragma ms_struct is not supported"},
    {"ms_struct off and reset", NULL, "#pragma ms_struct off\n#pragma ms_struct reset\n", "",
     "error 1:9 #pragma ms_struct is not supported / "
     "error 2:9 #pragma ms_struct is not supported"},
    {"ms_struct in a _Pragma", NULL, "a _Pragma(\"ms_struct on\")", "IDENT a",
     "error 1:3 #pragma ms_struct is not supported"},
    {"options align=packed", NULL, "#pragma options align=packed\nx\n", "IDENT x",
     "error 1:9 #pragma options align is not supported"},
    {"options align=natural, mac68k and reset", NULL,
     "#pragma options align=natural\n#pragma options align=mac68k\n"
     "#pragma options align=reset\n", "",
     "error 1:9 #pragma options align is not supported / "
     "error 2:9 #pragma options align is not supported / "
     "error 3:9 #pragma options align is not supported"},
    {"options align in a _Pragma", NULL, "a _Pragma(\"options align=packed\")", "IDENT a",
     "error 1:3 #pragma options align is not supported"},
    {"other options are dropped", NULL, "#pragma options\n#pragma options foo\n"
     "#pragma options alignment=packed\nx\n", "IDENT x", ""},
    {"GCC system_header is dropped", NULL, "#pragma GCC system_header\nx\n", "IDENT x", ""},
    {"clang diagnostic push is dropped", NULL, "#pragma clang diagnostic push\nx\n", "IDENT x",
     ""},
    {"an empty pragma is dropped", NULL, "#pragma\nx\n", "IDENT x", ""},
};

#undef NO_LPAREN
#undef NO_RPAREN
#undef BAD_ACTION
#undef MALFORMED
#undef EXTRA
#undef BAD_VALUE
// clang-format on

/// Test the tables.
static void test_tables(void) {
  checkRows(s_wordRows, sizeof(s_wordRows) / sizeof(s_wordRows[0]));
  checkRows(s_numberRows, sizeof(s_numberRows) / sizeof(s_numberRows[0]));
  checkRows(s_literalRows, sizeof(s_literalRows) / sizeof(s_literalRows[0]));
  checkRows(s_concatRows, sizeof(s_concatRows) / sizeof(s_concatRows[0]));
  checkRows(s_pragmaRows, sizeof(s_pragmaRows) / sizeof(s_pragmaRows[0]));
  TEST_PASS();
}

/// \param format A floating-point format.
/// \return the largest finite value of the format, as Clang prints it in its range warnings.
static const char *largestValue(TargetFloatFormat format) {
  switch (format) {
  case TARGET_FLOAT_IEEE_SINGLE:
    return "3.40282347E+38";
  case TARGET_FLOAT_IEEE_DOUBLE:
    return "1.7976931348623157E+308";
  case TARGET_FLOAT_X87_EXTENDED:
    return "1.18973149535723176502E+4932";
  case TARGET_FLOAT_IEEE_QUAD:
    return "1.18973149535723176508575932662800702E+4932";
  }
  return "";
}

/// \param format A floating-point format.
/// \return whether the machine subc runs on has a floating type of exactly that format.
static bool isHostFormat(TargetFloatFormat format) {
  switch (format) {
  case TARGET_FLOAT_IEEE_SINGLE:
    return FLT_MANT_DIG == 24;
  case TARGET_FLOAT_IEEE_DOUBLE:
    return DBL_MANT_DIG == 53 || LDBL_MANT_DIG == 53;
  case TARGET_FLOAT_X87_EXTENDED:
    return LDBL_MANT_DIG == 64;
  case TARGET_FLOAT_IEEE_QUAD:
    return LDBL_MANT_DIG == 113;
  }
  return false;
}

/// The range of a long double constant is checked, with the limit of the target's format, only
/// for a target whose long double has a format of one of the host's types (binary64 is the
/// host's double); for the others, only its form is.
static void test_long_double_range(void) {
  static const char *const names[] = {
      "x86_64-linux-gnu", "aarch64-linux-gnu", "arm64-apple-macos", "x86_64-apple-macos"};
  size_t failures = 0, same = 0, other = 0;
  for (size_t i = 0; i != sizeof(names) / sizeof(names[0]); ++i) {
    const Target *target = Target_find(StringRef_fromCString(names[i]));
    TEST_ASSERT(target, "the target is known");
    bool hostFormat = isHostFormat(target->longDoubleFormat);
    ++*(hostFormat ? &same : &other);
    char diags[300];
    snprintf(
        diags,
        sizeof(diags),
        "%s%s%serror 1:10 invalid floating-point constant",
        hostFormat ? "warning 1:1 magnitude of floating-point constant too large for type "
                     "'long double'; maximum is "
                   : "",
        hostFormat ? largestValue(target->longDoubleFormat) : "",
        hostFormat ? " / " : "");
    StreamRow row = {
        "a long double constant out of range",
        NULL,
        "1e99999L 1e+L",
        "FLOAT_CONST 1e99999L L | FLOAT_CONST 1e+L 0 error",
        diags};
    failures += !checkRowOn(&row, names[i]);
  }
  TEST_ASSERT(failures == 0, "the range is checked for the host's formats only");
  TEST_ASSERT(same && other, "both kinds of targets are seen");
  TEST_PASS();
}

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

int test_token_stream_main(void) {
  printf("Running token stream tests...\n");
  PPFixture_runIsolated(test_tables, "the tables");
  PPFixture_runIsolated(test_long_double_range, "the range of long double constants");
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
  printf("All token stream tests passed!\n");
  return 0;
}
