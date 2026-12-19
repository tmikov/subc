# Literal tokens — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** C11's prefixed literals (`u8"…"`, `u"…"`, `U"…"`, `L"…"`, `u'…'`, `U'…'`, `L'…'`) are single preprocessing tokens, so no macro can split them, and the literal layer decodes them into the code units of their encoding, for the target's `wchar_t`, `char16_t` and `char32_t`.

**Architecture:** The lexer recognizes a prefix immediately followed by a quote and makes one `TOK_STRING` or `TOK_CHAR_CONST` of the whole; everything built on the lexer (pasting, stringizing, `-E`) then handles them as Clang does. `ParseString` learns the prefix (`ParseString_getEncoding()`) and gets a second decoder for the wide encodings, which produces code units (UTF-16 with surrogate pairs, UTF-32, or `wchar_t` units). `#if` evaluates the new character constants with the target's types; the driver's token check decodes every literal.

**Tech Stack:** C11 as the project builds it, CMake + Ninja, the unit tests in `tests/unit`, the FileCheck tests, GCC 13 and Clang 18 as oracles.

**Spec:** `doc/superpowers/specs/2026-12-19-parser-declarations-design.md`: "Constraints" (the lexer's split of prefixed literals), "The token stream" (wide and UTF literals), "The build order" (part 1). The spec wins over this plan; report any disagreement.

## Global Constraints

- **Never `cd`.** Stay in the project root; use relative paths.
- Follow `doc/CodingStyle.md` and `CLAUDE.md`: plain C, doc-comments on every function, field and type, private fields end in `_`, allocate with the `xmalloc` family.
- `c99core` never touches the file system or process-wide state, and has no mutable global state.
- The build uses `-Wall -Wextra -Werror`: zero warnings, with gcc and clang. The code is also built with Apple clang 21, which no one can run here: initialize every local whose address is passed to a function taking a pointer to const, and name nothing `TARGET_OS_*`.
- The tests also run on macOS: a RUN line of a FileCheck test uses only what BSD and GNU tools share.
- Run `./utils/format.sh` before each commit. No line over 100 columns and no trailing white space, except RUN and CHECK lines of FileCheck tests.
- Comments and the names of tests describe the code. They do not refer to a plan, a task, a table row, a review, a stage or a section of a design document.
- Prove that each new test can fail: break the code it tests, see it fail, restore the code. Say in the task report what you broke.
- After every commit, test-only ones included: the gcc build and the clang build (`CC=clang cmake -S . -B /tmp/sdd-clang-build -G Ninja -DCMAKE_BUILD_TYPE=Debug`) have no warning, and all tests pass with both.
- Commit only your task's files with `git add <paths>`. Commit messages: `Area: Summary`, ending with `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.
- Message texts are exact; they are in the tables below.
- Every existing test passes without being edited, except the tests a task names.
- **Clang 18 is the oracle** (`clang -std=c11`), for `-E` output (`-E -P`) and for the diagnostics and values of literals. To ask Clang about a literal, wrap it in a valid declaration (`const unsigned short s[] = u"…";`, `int c = u'…';`) and read its diagnostics (`-fsyntax-only`) or its data (`-S -o -`); for a 2-byte `wchar_t` add `-fshort-wchar`. Rows that give subc bare tokens (the driver's token check) are subc's own: compare only the literal's diagnostics, not the file's status, with Clang. subc's existing texts for escape errors, unterminated and empty literals stay as they are. If Clang's result for an input contradicts a table otherwise, stop and report it.
- C11, not C23: `u8'a'` is not a token. It is the identifier `u8` followed by the character constant `'a'`, as Clang gives it with `-std=c11`.

Commands:

```bash
cmake --build cmake-build-debug
./cmake-build-debug/tests/unit/all_tests <pattern>
ctest --test-dir cmake-build-debug --output-on-failure
python3 utils/run-filecheck-tests.py --build-dir cmake-build-debug --source-dir . tests/filecheck
```

## Review Focus

- **`-E` must not merge what was apart.** An identifier `u`, `U`, `L` or `u8` printed right before a string literal that was a separate token, or `u`, `U`, `L` right before a character constant, keeps a space, so the output re-lexes to the same tokens (`u "x"`; `#define E` then `u E"x"` gives `u "x"`). `u8` before a character constant needs no space, since C11 has no `u8` character constant (Clang prints `#define P u8` / `P'a'` as `u8'a'`). Task 2.
- **Pasting and stringizing of prefixed literals behave as in Clang:** `u ## "x"` is the token `u"x"`, `L ## 'z'` is `L'z'`, `#x` of `u"a\n"` is `"u\"a\\n\""`. Task 2.
- **Every place that took a `TOK_STRING` or `TOK_CHAR_CONST` and now meets a prefixed one decides on purpose:** `#line` (an error), an `#include` operand produced by macros (an error), `__has_include` (an error), `_Pragma` (accepted with every prefix, as Clang), `#if` (character constants evaluated; strings an error as before), the driver (every literal decoded). Task 2.
- **A code point beyond the BMP:** in `u"…"` it becomes a surrogate pair, in `u'…'` it is an error, in `U'…'` and in `L'…'` with 4-byte `wchar_t` it is one unit, in `L"…"` with 2-byte `wchar_t` a surrogate pair. The same through a universal character name and through raw UTF-8 in the source. Task 1.
- **Signedness of character constants in `#if`:** `L'\xffffffff' < 0` is true where `wchar_t` is signed (x86-64 Linux, both macOS targets) and false on Linux AArch64 (unsigned `wchar_t`); `u` and `U` constants are unsigned operands (`u'\0' - 1 < 0` is false on every target, Clang 18). Task 2.

---

### Task 1: Decoding the prefixed literals

**Files:**
- Modify: `src/ParseString.h`, `src/ParseString.c`
- Test: `tests/unit/test_parsestring.c`

**Interfaces:**
- Produces, in `src/ParseString.h`:

```c
/// The encoding of a string literal or character constant, from its prefix.
typedef enum LiteralEncoding {
  /// No prefix.
  LITERAL_ENCODING_ORDINARY,
  /// `u8` (string literals only).
  LITERAL_ENCODING_UTF8,
  /// `L`: wchar_t.
  LITERAL_ENCODING_WIDE,
  /// `u`: char16_t, UTF-16.
  LITERAL_ENCODING_UTF16,
  /// `U`: char32_t, UTF-32.
  LITERAL_ENCODING_UTF32,
} LiteralEncoding;

/// \param range A whole literal token (must start with a prefix or a quote).
/// \param prefixLength Receives the number of characters before the opening quote (0, 1 or 2);
///   may be NULL.
/// \return the encoding its prefix names.
LiteralEncoding ParseString_getEncoding(SMRange range, size_t *prefixLength);

/// Decode a string literal or character constant of encoding LITERAL_ENCODING_WIDE,
/// LITERAL_ENCODING_UTF16 or LITERAL_ENCODING_UTF32 into its code units.
/// \param unitSize The size of a code unit in bytes: 2 for UTF-16, 4 for UTF-32, the target's
///   sizeof(wchar_t) for wide (2 or 4).
/// \param units Receives the code units, each stored as one uint32_t in host byte order (the
///   buffer's length is 4 times their number); cleared first.
/// \return false if an error was reported (units then holds a best-effort decoding, as for
///   ParseString_parseLiteral()).
bool ParseString_parseWideLiteral(
    SourceMgr *sm, SMRange range, bool isChar, unsigned unitSize, StringBuffer *units);
```

- `ParseString_parseLiteral()` keeps its signature and its behaviour for unprefixed literals, and decodes `u8` string literals: their bytes are those of the ordinary literal (escapes give bytes), and raw source bytes that are not valid UTF-8 are an error (`illegal character encoding in string literal`, at the first invalid byte; Clang makes it an error for `u8`). Given an `L`, `u` or `U` literal it reports the existing error `wide … are not supported` (today's behaviour for `L`, extended to `u` and `U`) **until Task 2 migrates its callers**; Task 2 replaces that with an assertion. No caller changes in this task, and no lexer change: the tests give the decoder ranges directly, so every existing test keeps passing.

**The decoding of the wide encodings.** The characters of the source between the quotes are UTF-8; each code point is encoded in the literal's encoding: UTF-16 with a surrogate pair beyond U+FFFF, one unit for UTF-32, and for wide one unit if `unitSize` is 4 and UTF-16 if it is 2. A universal character name gives a code point, encoded the same way (with the existing checks on which code points may be named). An octal or hexadecimal escape gives one code unit directly, not a code point (so `u"\xD800"` is valid); a value above `0xFFFF` for 2-byte units, or above `0xFFFFFFFF` for 4-byte units, is the existing error `hex escape sequence out of range in string literal` (or `octal …`, or `… in character constant`, subc's texts in `src/ParseString.c`), at the backslash. Simple escapes give their character's code. Raw source bytes that are not valid UTF-8 are an error: in a string literal `illegal character encoding in string literal` at the first invalid byte; in a character constant `illegal character encoding in character literal` at the start of the token (the prefix), as Clang locates them.

**Character constants.** One code unit. More than one character is an error at the start of the token (the prefix): for `u` and `U`, `Unicode character literals may not contain multiple characters`; for `L`, `wide character literals may not contain multiple characters` (Clang 18's texts and locations; Clang errs on both). One character that needs two UTF-16 units in a `u` constant is an error at the start of the token: `character too large for enclosing character literal type`. An empty constant and an unterminated literal are the existing errors at their existing locations.

**The test helper.** The file's helper checks the number of diagnostics and a message substring, not locations. Add one that also checks the line and column of the one diagnostic, with `TestSourceMgr_hasErrorAt()`, and use it for every row below that has a diagnostic. Fixtures are C string literals in the test source: every backslash of the literal under test is written `\\` there, and a raw byte (`ff`, the UTF-8 of `é` or of `😀`) is written as a `\x..` escape of the fixture string, so that subc, not the host compiler, decodes the escapes under test.

**Rows** (units in hex, separated by spaces; columns are 1-based in the literal as written, prefix included):

| Literal, unitSize | Units | Diagnostic, column |
|---|---|---|
| `u"ab"`, 2 | `61 62` | |
| `U"ab"`, 4 | `61 62` | |
| `L"ab"`, 4 | `61 62` | |
| `L"ab"`, 2 | `61 62` | |
| `u"é"` (raw bytes `c3 a9`), 2 | `e9` | |
| `u"\u00e9"`, 2 | `e9` | |
| `u"😀"` (raw bytes `f0 9f 98 80`), 2 | `d83d de00` | |
| `u"\U0001F600"`, 2 | `d83d de00` | |
| `U"😀"` raw, 4; `U"\U0001F600"`, 4 | `1f600` | |
| `L"😀"` raw, 2; `L"\U0001F600"`, 2 | `d83d de00` | |
| `L"😀"` raw, 4; `L"\U0001F600"`, 4 | `1f600` | |
| `u"\xD800"`, 2 | `d800` | |
| `u"\xffff"`, 2 | `ffff` | |
| `u"\x10000"`, 2 | | `hex escape sequence out of range in string literal`, 3 |
| `U"\xffffffff"`, 4 | `ffffffff` | |
| `L"\x100000000"`, 4 | | the hex error, 3 |
| `u"\777"`, 2 | `1ff` | |
| `u"a\nb\0"`, 2 | `61 a 62 0` | |
| `u"A"`, 2 | `41` | |
| `u"\u0041"`, 2 | | the existing error for a universal character name below U+00A0, at its column |
| `u"` raw `ff` `"`, 2 | | `illegal character encoding in string literal`, 3 |
| `u'a'`, 2 | `61` | |
| `u'ab'`, 2 | | `Unicode character literals may not contain multiple characters`, 1 |
| `U'ab'`, 4 | | the same text, 1 |
| `L'ab'`, 4 | | `wide character literals may not contain multiple characters`, 1 |
| `u'😀'` raw, 2; `u'\U0001F600'`, 2 | | `character too large for enclosing character literal type`, 1 |
| `U'😀'` raw, 4; `U'\U0001F600'`, 4 | `1f600` | |
| `L'😀'` raw, 4; `L'\U0001F600'`, 4 | `1f600` | |
| `L'` raw `ff` `'`, 4 | | `illegal character encoding in character literal`, 1 |
| `u''`, 2 | | the existing empty-constant error, at its existing column |
| `u"abc` (unterminated), 2 | | the existing unterminated error, at its existing column |
| `u8"é\xff"` (`é` raw) via `ParseString_parseLiteral()` | bytes `c3 a9 ff` | |
| `u8"` raw `ff` `"` via `ParseString_parseLiteral()` | | `illegal character encoding in string literal`, 4 |
| `u"x"`, `U"x"`, `u'x'` via `ParseString_parseLiteral()` | | `wide … are not supported` (transitional) |
| `ParseString_getEncoding()` on `"x"`, `u8"x"`, `L"x"`, `u"x"`, `U"x"`, `'x'`, `L'x'`, `u'x'`, `U'x'` | the encoding, and prefix lengths 0, 2, 1, 1, 1, 0, 1, 1, 1 | |

- [ ] **Step 1:** Write the helper and the rows; see them fail.
- [ ] **Step 2:** Implement. Share the escape decoding with the ordinary decoder rather than copying it.
- [ ] **Step 3:** Run the unit tests, `ctest`, the FileCheck tests and the clang build.
- [ ] **Step 4:** Commit — `ParseString: Decode the prefixed literals`.

### Task 2: Prefixed literals are single tokens, and every consumer handles them

**Files:**
- Modify: `src/PPLex.c` (`scanCharOrStrConstant()` and the dispatch on the first character), `src/PPLex.h` (the file comment that says the prefixes are not supported), `src/PrintPreprocessed.c` (`wouldPaste()`), `src/PPDirective.c` (`#line`), `src/PPInclude.c` and `src/PPFeatureTest.c` (an `#include` or `__has_include` operand that is a prefixed string after macro expansion), `src/PPPragma.c` (`_Pragma`'s destringizing: drop the prefix), `src/PPExpr.c` (`parseChar()`), `src/PP.h`, `src/PP.c` and `src/PPInternal.h` if the field lives there (`PP_setTarget()` keeps the signedness and size of `wchar_t`), `src/subc.c` (`compile()`), `src/ParseString.c` and `.h` (the transitional rejection of Task 1 becomes an assertion)
- Test: `tests/unit/test_parsestring.c` (its rows that give `ParseString_parseLiteral()` an `L`, `u` or `U` literal and expect the `wide … are not supported` error, the existing `L'a'` row and Task 1's three transitional rows, are retired: those inputs keep their coverage through `ParseString_parseWideLiteral()`), `tests/unit/test_pplex.c`, the unit test file that holds `_Pragma` rows, `tests/unit/test_pp_expr.c` (the row `E126`, `L'a' == 97`, which expects `wide character constants are not supported`, changes: it is now true with no diagnostic), `tests/filecheck/pp-avoid-paste.check.c` (add rows), new `tests/filecheck/literal-prefixes.check.c` and `tests/filecheck/literal-decode.check.c`

Everything here is one commit: the lexer change makes prefixed tokens reach every consumer, so all consumers change with it, and no commit can leave a prefixed token reaching the ordinary decoder.

**The lexer rule.** At the start of a token, `u8`, `u`, `U` or `L` immediately followed by `"` makes one `TOK_STRING` that includes the prefix. `u`, `U` or `L` immediately followed by `'` makes one `TOK_CHAR_CONST`. `u8'` does not: it is `u8` and `'…'`. Anything else (`u8x"`, a prefix with a space before the quote, `U8"`, `l"`) is an identifier followed by whatever follows. The flags (`TOKEN_FLAG_HAS_ESCAPE`, an unterminated literal's error) are what they are for the unprefixed literal. A splice between the prefix and the quote (`u\` new-line `"x"`) still gives one token, as for any other token.

**Lexer rows** (`tests/unit/test_pplex.c`, in its style: kind and spelling of each token):

| Input | Tokens |
|---|---|
| `u8"a" u"b" U"c" L"d"` | four `STRING`, spellings with their prefixes |
| `u'a' U'b' L'c'` | three `CHAR_CONST` |
| `u8'a'` | `IDENT u8`, `CHAR_CONST 'a'` |
| `u "a"`, `U8"a"`, `l"a"`, `uu"a"`, `Lu"a"` | `IDENT`, then `STRING "a"` (and white space where written) |
| `u8x"a"` | `IDENT u8x`, `STRING "a"` |
| `L"abc` (unterminated, at the end of a line) | one `STRING` token with the error the unprefixed one gets, at the same column relative to the quote |
| `u\` new-line `"x"` | one `STRING` |
| `u` | `IDENT u` (a prefix at the end of the buffer) |

**Preprocessor rows** (unit tests with the preprocessor fixture, or FileCheck with `-E`; Clang's `-E -P` output is the expected output):

| Input | Output |
|---|---|
| `#define u 7` / `#define U 8` / `#define u8 9` / `#define L 10`, then `u"x" U"x" u8"x" L"x" u'x' U'x' L'x' u8'a'` | `u"x" U"x" u8"x" L"x" u'x' U'x' L'x' 9'a'` |
| `#define S(x) #x` then `S(u"a\n") S(u8"b") S(L'c') S(U"d")` | `"u\"a\\n\"" "u8\"b\"" "L'c'" "U\"d\""` |
| `#define CAT(a,b) a##b` then `CAT(u,"x") CAT(u8,"y") CAT(L,'z')` | `u"x" u8"y" L'z'` (each one token) |
| `u "x" U "y" L "z" u8 "w"` | `u "x" U "y" L "z" u8 "w"` |
| `#define E` then `u E"x"` | `u "x"` |
| `#define P L` then `P'a'` | `L 'a'` (two tokens kept apart; confirm with Clang and use its output) |
| `#define Q u8` then `Q'a'` | `u8'a'` (no space: not a token prefix in C11) |
| `#line 5 u"x.c"` (and `L"…"`, `u8"…"`) | the existing error `invalid filename in line directive` at the operand, as for any invalid operand |
| `#define H u"x.h"` then `#include H` | the error subc gives for an operand that is not a header name (its text is in `src/PPInclude.c`; Clang says `expected "FILENAME" or <FILENAME>`) |
| `#define H u"x.h"` then `#if __has_include(H)` | the error subc gives there for an operand that is not a header name (the shared header-name reader; Clang: `expected "FILENAME" or <FILENAME>`); the directive is false |
| `_Pragma(L"once")`, `_Pragma(u"once")`, `_Pragma(U"once")`, `_Pragma(u8"once")` in an included file | each is `#pragma once` (the prefix is dropped with the quotes; C11 6.10.9 for `L`; Clang accepts all four) |

**`#if`.** `PP_setTarget()` also reads `wchar_t`'s type from `Target::wcharType` (`TARGET_INT_INT` signed, `TARGET_INT_UINT` unsigned) and its size; without a target `wchar_t` is a signed 4-byte type. Update its doc-comment and the file comment of `PP.h` ("the one thing the preprocessor takes from the target" becomes the two). `L'c'` has the value of its code unit as a `wchar_t` of the target: sign-extended from its width when signed, and the operand is signed; zero-extended when unsigned, and the operand is unsigned. `u'c'` and `U'c'` are zero-extended and **unsigned operands**. Ordinary character constants are unchanged. The errors of Task 1 are errors of the expression. In `tests/unit/test_pp_expr.c`, rows that need a target initialize an unstarted fixture, call `PP_setTarget()`, then start the buffer (`PP_setTarget()` asserts that the preprocessor has not started; `runExpr()` starts it in `PPFixture_init()`, so add a target parameter or a second helper).

| Target | Expression | Result |
|---|---|---|
| none, and each of the four | `L'a' == 97 && u'b' == 98 && U'c' == 99` | true |
| x86_64-linux-gnu, arm64-apple-macos, x86_64-apple-macos | `L'\xffffffff' < 0` | true |
| aarch64-linux-gnu | `L'\xffffffff' < 0` | false |
| aarch64-linux-gnu | `L'\0' - 1 < 0` | false |
| x86_64-linux-gnu | `L'\0' - 1 < 0` | true |
| each of the four | `u'\0' - 1 < 0`, `U'\0' - 1 < 0` | false |
| each of the four | `U'\xffffffff' == 0xffffffff` | true |
| any | `u'ab'` | the error of Task 1, at the prefix; the directive is false |
| any | `u8"x"` | the existing error for a string in `#if` (Clang: `invalid token at start of a preprocessor expression`; keep subc's text) |

Measure each with `clang --target=<t> -E -P` first and say so in the report.

**The driver.** `compile()` decodes every string literal and character constant that is not already marked with `TOKEN_FLAG_ERROR`: ordinary and `u8` with `ParseString_parseLiteral()`, the others with `ParseString_parseWideLiteral()` and the unit size (`wchar_t`'s size from the target, 4 without one; 2 for `u`, 4 for `U`). Today it decodes only string literals; ordinary character constants are now decoded too (a multi-character ordinary constant stays without a diagnostic here, as today). FileCheck `tests/filecheck/literal-decode.check.c`, `-c`, one line each, stderr and status pinned, for `--target=x86_64-linux-gnu` and `--target=arm64-apple-macos` (with `-nostdinc -isysroot %S/Inputs/macos-bare-sdk` for the macOS one, as every macOS RUN line has):

| Source | Result |
|---|---|
| `u"a" U"b" L"c" u8"d" u'e' U'f' L'g' 'h'` | nothing, status 0 |
| `u'ab'` | `error: Unicode character literals may not contain multiple characters` at the prefix, status 1 |
| `L"\x100000000"` | the hex error, status 1 |
| `u"\x10000"` | the hex error, status 1 |
| `u'😀'` | `error: character too large for enclosing character literal type`, status 1 |
| `'\q'` | the existing unknown-escape error, status 1 (ordinary character constants are now decoded) |
| `u"abc` (unterminated) | the lexer's error once, status 1 (the token is marked and not decoded again) |

- [ ] **Step 1:** Write all rows; see them fail.
- [ ] **Step 2:** Implement the lexer rule; teach `wouldPaste()` that an identifier spelled exactly `u`, `U`, `L` or `u8` followed by a string literal, or `u`, `U`, `L` followed by a character constant, would paste; adjust `#line`, the `#include` and `__has_include` operands, `_Pragma`, `#if` and the driver so each row holds; make the decoder's transitional rejection an assertion.
- [ ] **Step 3:** Search the preprocessor and the driver for every other use of `TOK_STRING` and `TOK_CHAR_CONST` (`grep -n "TOK_STRING\|TOK_CHAR_CONST" src/*.c`), and for each say in the report what a prefixed token now does there and why that is right. Add a row for any whose behaviour changes.
- [ ] **Step 4:** Run `ctest`, the FileCheck tests and the clang build.
- [ ] **Step 5: Sweeps and benchmarks.** With Release builds under `/tmp` of the commit before this plan's first commit and of the tip: the four native sweeps of `CLAUDE.md` (x86-64 and AArch64, each with GCC and Clang) must say `SWEEP: OK` with today's counts (x86-64 1212 / 0 / 173, AArch64 1181 / 0 / 168); `/tmp/ppbench/measure.sh <binary>` for both, from inside `/tmp/ppbench` in a subshell, every instruction count within 1% of the baseline. Report all numbers.
- [ ] **Step 6:** Commit — `PPLex: C11's prefixed literals are single tokens`.
