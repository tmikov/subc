# The token stream — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A token stream between the preprocessor and the parser of later parts: it turns the preprocessor's tokens into C tokens (keywords, converted constants, concatenated string literals), consumes pragma runs (handing `#pragma pack` on as a token), offers a few tokens of lookahead and counts bracket depth; the driver's `-c` and a new `-fsyntax-only` run it to the end of the file.

**Architecture:** `UniqString` gets a second user slot, claimed by the compiler proper. An identifier table of the compiler proper (`IdentTable`) gives each identifier a record (`Ident`): the keyword it is and, for part 5, the heads of its declaration chains. `TokenStream` reads `PP_next()`, keeps a small ring of converted tokens (`CToken`) for lookahead, and reports through the `SourceMgr` as the preprocessor does. The driver's token check (`compile()`) becomes a loop over the stream.

**Tech Stack:** C11 as the project builds it, CMake + Ninja, the unit tests in `tests/unit`, the FileCheck tests, GCC 13 and Clang 18 as oracles.

**Spec:** `doc/superpowers/specs/2026-12-19-parser-declarations-design.md`: "The token stream", "Identifiers and the symbol table", "Where declarations hang", "The build order" (part 2), goal 6 (the keywords). The spec wins over this plan; report any disagreement.

## Global Constraints

- **Never `cd`.** Stay in the project root; use relative paths.
- Follow `doc/CodingStyle.md` and `CLAUDE.md`: plain C, doc-comments on every function, field and type, private fields end in `_`, allocate with the `xmalloc` family, `Type_init`/`Type_done` on storage the caller gives. A new module is added as `CLAUDE.md` ("Adding a module") says.
- `c99core` (all new code is in it) never touches the file system or process-wide state, and has no mutable global state: two compilations alive in one process must not interfere.
- The build uses `-Wall -Wextra -Werror`: zero warnings, with gcc and clang. The code is also built with Apple clang 21, which no one can run here: initialize every local whose address is passed to a function taking a pointer to const, and name nothing `TARGET_OS_*`.
- The tests also run on macOS: a RUN line of a FileCheck test uses only what BSD and GNU tools share.
- Run `./utils/format.sh` before each commit. No line over 100 columns and no trailing white space, except RUN and CHECK lines of FileCheck tests.
- Comments and the names of tests describe the code. They do not refer to a plan, a task, a table row, a review, a stage or a section of a design document.
- Prove that each new test can fail: break the code it tests, see it fail, restore the code. Say in the task report what you broke.
- After every commit, test-only ones included: the gcc build and the clang build (`CC=clang cmake -S . -B /tmp/sdd-clang-build -G Ninja -DCMAKE_BUILD_TYPE=Debug`) have no warning, and all tests pass with both.
- Commit only your task's files with `git add <paths>`. Commit messages: `Area: Summary`, ending with `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.
- Message texts are exact; they are in the tables below. Where a table says "Clang's text", it is the text Clang 18 prints for that input with `clang -std=c11 -fsyntax-only`, without the `[-W…]` flag name.
- Every existing test passes without being edited, except the tests a task names.
- **Clang 18 is the oracle** for diagnostics and values (wrap a construct in a valid declaration to ask it). If Clang's result contradicts a table, stop and report it.
- No measurable slowdown of `-E`: the benchmarks of the last task stay within 1% for `-E`; `-c` may change (it does more), and its numbers are reported.

Commands:

```bash
cmake --build cmake-build-debug
./cmake-build-debug/tests/unit/all_tests <pattern>
ctest --test-dir cmake-build-debug --output-on-failure
python3 utils/run-filecheck-tests.py --build-dir cmake-build-debug --source-dir . tests/filecheck
```

## Review Focus

- **Keywords that are macros or come from macros:** `#define inline __inline__` and then `inline` gives the keyword `__inline__` (macro expansion first, keyword after), a keyword spelled by `##` (`CAT(un,signed)`) is the keyword, and a keyword in a `#if` stays an identifier there (the preprocessor never sees keywords). Task 3.
- **String concatenation across macros, lines and files:** `"a" M "b"` with `M` expanding to a string, a first or last piece from a macro, pieces from two included files, pieces on several lines with directives between them, an ordinary piece before a prefixed one (`"\xff" L"x"` decodes the first piece as wide, Clang: units `ff 78`); an ignored pragma between two pieces does not separate them (Clang: `"a" _Pragma("vendor }") "b"` is `"ab"`), a `#pragma pack` does. Task 4.
- **A pragma inside a construct, and its macros:** `_Pragma("pack(1)")` in the middle of a declaration, between two string pieces, inside a function body; a pragma whose text has an unbalanced brace (`_Pragma("vendor }")`) never changes the bracket depth; a macro in a `pack` operand is expanded with the macros defined at the directive (Clang: `#define N 1` / `#pragma pack(push, N)` packs to 1), while `-E` prints the directive unexpanded. Task 5.
- **Lookahead and the end of the file:** peeking past `TOK_EOF` keeps returning it, the depth counters are those of consumed tokens only, and lookahead stops at an unconsumed `#pragma pack` token (nothing after it is read or converted until it is consumed). Tasks 3 and 5.
- **Two compilations at once:** two identifier tables over two string tables, alive together, and a second claim of a claimed slot asserting. Tasks 1 and 2.

---

### Task 1: A second user slot in the string table

**Files:**
- Modify: `src/StringTable.h`, `src/StringTable.c`, `src/PP.c` and `src/PP.h` (the preprocessor's claim and its uses of `userData`), `src/PPExpand.c` (the macro of an identifier), and any other file that reads or writes `userData` (`grep -rn userData src tests`)
- Test: `tests/unit/test_stringtable.c` (or the string table's test file; find it), the preprocessor's tests unchanged

**Interfaces:**
- Produces, in `src/StringTable.h`:

```c
/// The number of user slots of a UniqString.
#define STRING_TABLE_USER_SLOTS 2

/// In UniqStringM: replaces `void *userData`.
///   void *userData[STRING_TABLE_USER_SLOTS];

/// Record that \p client uses slot \p slot of UniqString::userData of the strings of \p table,
/// until StringTable_releaseUserData(). The slot must not be claimed already (a debug build
/// asserts it).
void StringTable_claimUserData(StringTable *table, unsigned slot, const void *client);
/// Release the claim of \p client on slot \p slot (a debug build asserts that it holds it).
void StringTable_releaseUserData(StringTable *table, unsigned slot, const void *client);
```

- In `src/PP.h`: `#define PP_IDENT_SLOT 0`, the slot the preprocessor claims (its macro definitions). In the header of Task 2's module: `#define IDENT_TABLE_SLOT 1`.
- The table creates every string with both slots NULL and never reads them. `userDataOwner_` becomes an array of the owners per slot.

**Rows:** a client claims slot 0 and another slot 1 of one table, each writes and reads its own slot of the same string without seeing the other's value; releasing one does not release the other; claiming a claimed slot asserts (`TEST_ASSERT_ABORTS_WITH` with the assertion's text); releasing with the wrong client asserts; a new string has both slots NULL.

- [ ] **Step 1:** Write the rows; see them fail.
- [ ] **Step 2:** Implement; update every user of `userData`.
- [ ] **Step 3:** Run `ctest`, the FileCheck tests and the clang build.
- [ ] **Step 4:** Commit — `StringTable: Two user slots`.

### Task 2: The identifier table and the keywords

**Files:**
- Create: `src/c-kw.def` (the keywords), `src/IdentTable.h`, `src/IdentTable.c`, `tests/unit/test_ident_table.c` (registered in the three places)

**Interfaces:**
- Produces, in `src/IdentTable.h`:

```c
/// A keyword of C11 or of the extensions subc accepts (see c-kw.def), or KW_NONE.
typedef enum Keyword {
  KW_NONE,
#define C_KW(name, spelling, canonical) KW_##name,
#include "c-kw.def"
  KW_NUM_KEYWORDS
} Keyword;

/// The record of the compiler proper for one identifier.
typedef struct Ident {
  /// The identifier.
  const UniqString *name;
  /// The keyword it is, or KW_NONE. An alternative spelling (`__inline__`) has its own value;
  /// Keyword_canonical() gives the keyword it stands for (KW_inline).
  Keyword keyword;
  /// The innermost visible declaration in the name space of ordinary identifiers, of tags and of
  /// labels; NULL until part 5 declares something (the type is only declared here).
  struct Decl *ordinary, *tag, *label;
} Ident;

/// The compiler proper's identifiers of one compilation. All fields private.
typedef struct IdentTable { /* the string table, the allocator */ } IdentTable;

/// Claim slot IDENT_TABLE_SLOT of \p strings, and record every keyword in it (interning the
/// spellings). \p alloc holds the records; it must outlive the table.
void IdentTable_init(IdentTable *table, StringTable *strings, BumpAlloc *alloc);
/// Clear the slot of every string that has a record and release the claim.
void IdentTable_done(IdentTable *table);
/// \return the record of \p name, created on first use.
Ident *IdentTable_get(IdentTable *table, const UniqString *name);
/// \return the keyword an alternative spelling stands for; \p kw itself otherwise.
Keyword Keyword_canonical(Keyword kw);
/// \return the spelling of \p kw.
const char *Keyword_spelling(Keyword kw);
```

**The keywords** (`src/c-kw.def`, one line each: name, spelling, canonical name):

- C11 (6.4.1): `auto break case char const continue default do double else enum extern float for goto if inline int long register restrict return short signed sizeof static struct switch typedef union unsigned void volatile while _Alignas _Alignof _Atomic _Bool _Complex _Generic _Imaginary _Noreturn _Static_assert _Thread_local`.
- Alternative spellings, each standing for the C11 keyword in parentheses: `__inline`, `__inline__` (inline); `__restrict`, `__restrict__` (restrict); `__const`, `__const__` (const); `__signed`, `__signed__` (signed); `__volatile`, `__volatile__` (volatile); `__alignof`, `__alignof__` (_Alignof).
- GNU keywords of their own: `__attribute`, `__attribute__` (one keyword), `__asm`, `__asm__` (one), `__extension__`, `__typeof`, `__typeof__` (one), `__int128`, `__builtin_va_arg`, `__builtin_offsetof`.
- Not keywords: `typeof`, `asm`, `__builtin_va_list` (a built-in typedef name, part 3), `__func__` (stage 2), `__int128_t` and `__uint128_t` (built-in typedef names, part 3).

**Rows:** every keyword's spelling gives its `Keyword` and `Keyword_canonical()`; an ordinary identifier gives `KW_NONE` and the same record on every call; two tables over two string tables alive at once give each identifier two distinct records and neither sees the other's (the Review Focus's two compilations); a table and a preprocessor over one string table coexist (slot 0 and slot 1); after `IdentTable_done()` the slot of every string that had a record is NULL and the claim is released (a new `IdentTable_init()` on the same strings succeeds).

- [ ] **Step 1:** Write the rows; see them fail.
- [ ] **Step 2:** Implement.
- [ ] **Step 3:** Run `ctest`, the FileCheck tests and the clang build.
- [ ] **Step 4:** Commit — `IdentTable: The compiler proper's identifiers and the keywords`.

### Task 3: The token stream: tokens, constants, lookahead, depth

**Files:**
- Create: `src/TokenStream.h`, `src/TokenStream.c` (split by concern if it passes about 1000 lines), `tests/unit/test_token_stream.c` (registered in the three places)
- Modify: `src/ParseString.h` and `src/ParseString.c` (a shared helper for character constants, below), `src/PPExpr.c` (`parseChar()`/`parseWideChar()` use the helper; `countChars()` moves into it), `src/subc.c` (`checkFloatingConstant()` and its helper move to the stream, keeping their behaviour; `compile()` keeps working until Task 6)

**Interfaces:**
- Consumes: Task 2's `IdentTable`; `PP_next()`; `ParseHostInt_parse()`, `ParseHostFloat` (as `compile()` uses it today in `src/subc.c`: `checkFloatingConstant()`), part 1's `ParseString_*`.
- Produces, in `src/TokenStream.h`:

```c
/// The kind of a C token: the punctuators of TokenKind (the same names, TOK_LBRACE...),
/// TOK_IDENT, TOK_CHAR_CONST, TOK_STRING, TOK_EOF, and kinds of the stream: CTOK_KEYWORD
/// (Ident::keyword tells which), CTOK_INT_CONST and CTOK_FLOAT_CONST (a pp-number, told apart
/// by the lexer's TOKEN_FLAG_FLOATING, also when malformed), CTOK_PRAGMA_PACK (Task 5). Use the
/// TokenKind values for the preprocessor's kinds; CTOK_* extend them.

/// A C token.
typedef struct CToken {
  TokenKind kind;           // or a CTOK_* value
  SMRange range;            // the spelling of the token; for a joined string, the first piece
                            // (the pieces may be in different buffers: no range spans them)
  union {
    Ident *ident;           // TOK_IDENT, CTOK_KEYWORD
    struct { hostmax_t value; uint8_t radix; bool u; uint8_t lc; } intConst;  // CTOK_INT_CONST
    struct { char suffix; } floatConst;   // CTOK_FLOAT_CONST: suffix 0, 'f' or 'L'; the value
                                          // is computed in part 4 from range
    struct { uint32_t value; LiteralEncoding encoding; bool multiChar; } charConst;
    struct { const char *data; size_t length; LiteralEncoding encoding; unsigned unitSize;
             const SMRange *pieces; size_t pieceCount; }
        string;             // the joined contents, owned by the stream, the terminating NUL not
                            // included: for ordinary and UTF-8, `length` bytes; for the wide
                            // encodings, `length` code units stored as uint32_t in host order
                            // (the decoder's representation, not repacked); `pieces` are the
                            // ranges of the joined tokens in order
    /* CTOK_PRAGMA_PACK: Task 5 */
  } u;
  uint8_t flags;            // CTOKEN_FLAG_ERROR when a diagnostic was reported for the token
} CToken;

void TokenStream_init(TokenStream *ts, PP *pp, IdentTable *idents, const Target *target);
void TokenStream_done(TokenStream *ts);
/// The next token, consumed: it stays valid until the next TokenStream_next().
const CToken *TokenStream_next(TokenStream *ts);
/// The token \p n positions ahead without consuming (0 is the next one); n < TOKEN_STREAM_LOOKAHEAD
/// (4, asserted). Past the end, TOK_EOF. Lookahead stops at an unconsumed CTOK_PRAGMA_PACK
/// (Task 5): a position past it gives that token again, and nothing after it is read.
const CToken *TokenStream_peek(TokenStream *ts, unsigned n);
/// The depth of `(`, `[` and `{` among the consumed tokens (closers not matched are counted as
/// they come: the depth may go below zero only by an unmatched closer, which the stream does not
/// diagnose; the parser does).
int TokenStream_depth(const TokenStream *ts, TokenKind opener);
/// Set the depths (error recovery restores them, part 5).
void TokenStream_setDepth(TokenStream *ts, TokenKind opener, int depth);
```

The exact field layout is the builder's call; the information each kind carries is not.

**The rules.**
- White space and new-lines are dropped. `TOK_OTHER` is the error `stray '%.*s' in program`, as `compile()` reports it today; the token is dropped.
- An identifier whose `Ident::keyword` is not `KW_NONE` is `CTOK_KEYWORD`; macro expansion is the preprocessor's, so a keyword from a macro or from `##` is a keyword.
- Integer constants: `ParseHostInt_parse()`, its errors reported; on error the token carries `CTOKEN_FLAG_ERROR` and value 0. A value too large for every type its suffix and radix allow is the error Clang gives: `integer literal is too large to be represented in any integer type` (the stream knows the target's sizes; C11 6.4.4.1p6); one that only fits an unsigned type where the rules give a signed one is Clang's warning `integer literal is too large to be represented in a signed integer type, interpreting as unsigned`. The type itself is chosen by sema in part 5.
- Floating constants: checked exactly as `compile()` does today, with `checkFloatingConstant()` moved into the stream (its range warnings and the long double check depending on the target's format included); the value is computed in part 4 from the spelling.
- Character constants. A shared helper in `ParseString` (your name and signature, documented) decodes an ordinary character constant and reports what `#if` reports today: the characters counted, `character too large for enclosing character literal type` for one source character of several bytes (`'é'`), `multi-character character constant` for two, three or more than four characters (not for exactly four, as Clang), and `character constant too long for its type` for more than four; it returns the bytes and the character count. `#if` (`src/PPExpr.c`) uses it and keeps its own arithmetic (its tests unchanged). The stream gives the C value, which is an `int` (C11 6.4.4.4p10): one character is that byte converted to the target's plain `char` and then to `int` (sign-extended where `char` is signed); several characters are the base-256 number of their bytes truncated to 32 bits and taken as a two's-complement `int` on every target (Clang: `'\377\377\377\377'` is -1 also on Linux AArch64, where `#if` sees it as unsigned). Prefixed constants are their code unit (part 1's decoder, unit size from `ParseString_getUnitSize()`).
- A token whose literal the lexer marked `TOKEN_FLAG_ERROR` is passed on with `CTOKEN_FLAG_ERROR` and not decoded again.
- Lookahead holds up to four tokens; a token is converted (and its diagnostics reported) when it enters the lookahead, never twice. The depths count consumed tokens only.

**Rows** (unit tests feed source through a preprocessor fixture, as `tests/unit/PPFixture.h` does, and describe each token as `KIND spelling [value]`):

| Source | Tokens |
|---|---|
| `int x;` | `KEYWORD int`, `IDENT x`, `SEMI` |
| `__inline__ __signed__ x` | `KEYWORD __inline__` (canonical `inline`), `KEYWORD __signed__` (canonical `signed`), `IDENT x` |
| `#define inline __inline__` / `inline` | `KEYWORD __inline__` |
| `#define CAT(a,b) a##b` / `CAT(un,signed)` | `KEYWORD unsigned` |
| `#define int 1` / `#if defined(int)` / `yes` / `#endif` | `IDENT yes` (the preprocessor treats `int` as an identifier) |
| `typeof asm __func__` | three `IDENT` |
| `0x10 017 42u 42ull` | four integer constants: 16 radix 16, 15 radix 8, 42 u, 42 u lc 2 |
| `18446744073709551616` | error `integer literal is too large to be represented in any integer type` (ParseHostInt's existing text, which is Clang's), the token flagged |
| `9223372036854775808` (x86-64) | Clang's warning `integer literal is too large to be represented in a signed integer type, interpreting as unsigned` |
| `1.5 1e10f 0x1p3L` | three `CTOK_FLOAT_CONST`, suffixes `\0`, `f`, `L` |
| `'a' 'ab' '\377'` (x86_64-linux-gnu, signed char) | char values 97, 24930 with the multi-character warning, -1 |
| `'\377'` (aarch64-linux-gnu, unsigned char) | 255 |
| `'abcd'` (both targets) | 1633837924, no warning |
| `'\377\377\377\377'` (both targets) | -1, no warning |
| `'abcde'` (both targets) | 1650680933, the multi-character warning and `character constant too long for its type` |
| `'é'` | Clang's error `character too large for enclosing character literal type` |
| `u'a' L'b' U'c'` | 97, 98, 99 with their encodings |
| `@` | error `stray '@' in program`; no token |
| peek(0..3) on `a b` | `a`, `b`, `EOF`, `EOF` |
| peek(4) | asserts (`TEST_ASSERT_ABORTS_WITH`) |
| `"x" a b c`: next() gives the string; then peek(3) | the string's contents are still valid after the peeks |
| `'ab' x` with peek(0) twice, then next() | the multi-character warning is reported once |
| `( [ { ) ] }` consumed one by one | depths after each: `(`1, `[`1, `{`1, then 0, 0, 0 |
| peek(2) on `( (`, without consuming | depth of `(` is 0 |

- [ ] **Step 1:** Write the rows; see them fail.
- [ ] **Step 2:** Implement.
- [ ] **Step 3:** Run `ctest`, the FileCheck tests and the clang build.
- [ ] **Step 4:** Commit — `TokenStream: C tokens, constants, lookahead and bracket depth`.

### Task 4: String literal concatenation

**Files:**
- Modify: `src/TokenStream.c`; `tests/unit/test_token_stream.c`

**The rule (C11 6.4.5p5, Clang's choices).** Adjacent string literal tokens (with nothing but white space, new-lines, directives and ignored pragma runs between them; a `#pragma pack` run, which becomes a token, separates them) form one `TOK_STRING`. The group's encoding: if every piece is ordinary, ordinary; otherwise the one prefix the prefixed pieces share; prefixed pieces with different prefixes are Clang's error `unsupported non-standard concatenation of string literals`, located at the first piece whose prefix differs from the first prefixed piece, and the group is then the first prefixed piece's encoding with the other pieces dropped from its units (the token is flagged). Each piece is decoded in the group's encoding (part 1's `ParseString_parseLiteral()` / `ParseString_parseWideLiteral()` with the group's encoding), so an escape never spans pieces and an ordinary piece is converted, not widened byte by byte. The units are the concatenation; the terminating NUL unit is not included (part 6 adds it to the array type). The units live as long as the token (until the next `TokenStream_next()` after it is consumed; the stream may keep a buffer per lookahead slot).

**Rows** (units in hex):

| Source | Result |
|---|---|
| `"a" "b"` | ordinary, `61 62` |
| `"a" u8"b"` | UTF-8, `61 62` |
| `L"a" "b"` | wide, `61 62` |
| `"\xff\x1234" L"b"` | wide, `ff 1234 62` |
| `"é" u"x"` (raw) | UTF-16, `e9 78` |
| `"😀" u""` | UTF-16, `d83d de00` |
| `"\xff" L"x"` with the raw byte | Clang's error `illegal character encoding in string literal` |
| `u"a" U"b"` | Clang's error `unsupported non-standard concatenation of string literals` at the `U` piece |
| `u8"a" L"b"`, `L"a" u"b"` | the same error, at the second piece |
| `"a" "\x4" "1"` | ordinary, `61 04 31` (no escape spans pieces) |
| `#define M "m"` / `"a" M "b"` | ordinary, `61 6d 62` |
| `"a"` new-line `#define X` new-line `"b"` | one token, `61 62` |
| `"a" _Pragma("pack(1)") "b"` | after Task 5: two `TOK_STRING` and a `CTOK_PRAGMA_PACK` between (Task 5 adds this row) |
| `"a" _Pragma("vendor }") "b"` | one string, `61 62`, depth unchanged (Clang: `"ab"`) |
| `#define F "f"` / `F "x"` and `"x" F` | one string each; its pieces' ranges are the macro's and the source's |
| a piece at the end of an included file and the next one after the `#include` line in the includer | one string; two pieces in two buffers |
| `"a" "b"` as `peek(0)` then `next()` | one token in both, its units the same |
| `"a"; "b";` with peek(0..3) holding `"a"`, `;`, `"b"`, `;`, then next() four times | both strings' contents intact while all four are in the lookahead and after each is consumed |

- [ ] **Step 1:** Write the rows; see them fail.
- [ ] **Step 2:** Implement.
- [ ] **Step 3:** Run `ctest`, the FileCheck tests and the clang build.
- [ ] **Step 4:** Commit — `TokenStream: String literal concatenation`.

### Task 5: Pragma runs

**Files:**
- Modify: `src/TokenStream.h`, `src/TokenStream.c`; `src/PP.h`, `src/PPPragma.c` and the other preprocessor files the expansion needs; `tests/unit/test_token_stream.c`, the preprocessor's pragma tests (new rows only)

**Macros in `pack` operands.** Clang expands macros in the operand of `#pragma pack` when it compiles (`#define N 1` / `#pragma pack(push, N)` / `#pragma pack(show)` reports 1; with `#define P(x) x`, `pack(P(2))` sets 2), while `-E` prints the directive unexpanded. The preprocessor gets `void PP_setExpandedPragma(PP *pp, const UniqString *name)`, callable only before the first `PP_start()`/`PP_startFile()` (any number of names): a run whose first token is such a name is delivered with the tokens after the name macro-expanded, with the macros defined at the directive. For a `#pragma` line this is the expansion the operand of `#line` gets. For a `_Pragma` run the destringized tokens are expanded in a bounded way that keeps any macro expansion the `_Pragma` sits in (`PP_beginDirectiveTokens()` asserts an empty expansion stack, so it cannot be used as is there): the run's tokens are expanded as a separate token list, and the outer expansion continues after the run. The driver registers `pack` before the first `PP_start()` when it will run the token stream (Task 6 does that; until then the stream's unit tests register it on their fixture before starting it); the `-E` printer registers nothing, so `-E` is unchanged. The stream interprets a run as soon as it receives it, before reading any token after it.

**The rules.** A pragma run (`TOK_PRAGMA` … `TOK_PRAGMA_END`, see `src/PP.h`) is consumed whole by the stream when it reaches it, before any of its tokens is converted (so its braces are never counted and its literals never decoded). Then:

- `pack` runs become one `CTOK_PRAGMA_PACK` token in the stream, at the place of the run, carrying the action:

```c
/// What a #pragma pack does.
typedef enum PragmaPackAction {
  PRAGMA_PACK_SET,    // pack(N): the current alignment is N
  PRAGMA_PACK_RESET,  // pack(): the default
  PRAGMA_PACK_PUSH,   // pack(push[, id][, N]): push the current one, then set N if given
  PRAGMA_PACK_POP,    // pack(pop[, id][, N]): pop (to id if given), then set N if given
  PRAGMA_PACK_SHOW,   // pack(show): report the current alignment (part 3 acts on it)
} PragmaPackAction;
/// CToken::u for CTOK_PRAGMA_PACK: the action, whether a value was written and the value N (an
/// explicit 0 is a value: pack(0) and pack(push, 0) reset to the default, as in Clang), and the
/// identifier (NULL if none).
```

  The forms and diagnostics follow Clang 18 (each a warning; the run then produces no token):

| Run | Result |
|---|---|
| `pack(push, 4)`, `pack(push)`, `pack(push, x)`, `pack(push, x, 8)` | PUSH with value and identifier as written |
| `pack(pop)`, `pack(pop, x)`, `pack(pop, 2)` | POP |
| `pack(2)`, `pack()` | SET 2, RESET |
| `pack(0)`, `pack(push, 0)`, `pack(pop, 0)` | SET with value 0, PUSH with value 0, POP with value 0 (the value present) |
| `#define N 1` / `pack(push, N)`; `#define P(x) x` / `pack(P(2))` | PUSH 1; SET 2 (expanded) |
| `#define N 1` / `#define M _Pragma("pack(push, N)") int x;` / `M` / `#pragma pack(pop)` | PUSH 1, then `KEYWORD int`, `IDENT x`, `SEMI` (the rest of `M`'s expansion), then POP |
| `pack(show)` | SHOW |
| `pack 4` | Clang's warning `missing '(' after '#pragma pack' - ignoring` |
| `pack(3)` | Clang's warning `expected #pragma pack parameter to be '1', '2', '4', '8', or '16'` |
| `pack(push, 4` (no `)`) and the other malformed forms | Clang's warning for each (measure them: `missing ')' after '#pragma pack' - ignoring` and the like), no token |

- `ms_struct` runs (`#pragma ms_struct on`, `off`, `reset`) are the error `#pragma ms_struct is not supported` (subc's text: Clang implements it; subc does not, and an ignored one would change layout silently).
- Every other run is dropped without a diagnostic.
- A run that `_Pragma` makes in the middle of a construct is treated the same: the token appears where the run was.
- The peek rule: lookahead stops at an unconsumed `CTOK_PRAGMA_PACK` (see `TokenStream_peek()`): nothing after it is read from the preprocessor, converted or reported until it is consumed; part 5 acts on it when it is consumed.

**Rows:** each row of the table above; with `pack(1)` followed by `'ab'`: peek(0) is the pack token, peek(1) and peek(3) are the pack token too, and the multi-character warning is not reported until the pack token is consumed; `"a" _Pragma("pack(1)") "b"` gives two strings with the pack token between; `-E` of `#define N 1` / `#pragma pack(push, N)` prints `#pragma pack(push, N)`; `_Pragma("pack(1)")` between two declarations and in the middle of one (`int _Pragma("pack(1)") x;` gives `KEYWORD int`, `PRAGMA_PACK SET 1`, `IDENT x`, `SEMI`); `{ _Pragma("vendor }") }` consumed one by one gives depth 1 after `{` and 0 after `}`, with no token for the vendor run; `#pragma once` in an included file (consumed by the preprocessor already: nothing reaches the stream); `#pragma GCC system_header` and `#pragma clang diagnostic push` (dropped); `#pragma ms_struct on` (the error).

- [ ] **Step 1:** Write the rows; see them fail (measure the malformed forms with Clang first and put Clang's texts in the rows).
- [ ] **Step 2:** Implement.
- [ ] **Step 3:** Run `ctest`, the FileCheck tests and the clang build.
- [ ] **Step 4:** Commit — `TokenStream: Pragma runs, and #pragma pack as a token`.

### Task 6: The driver runs the token stream

**Files:**
- Modify: `src/subc.c` (`compile()` becomes a loop over the stream; a new mode for `-fsyntax-only`; the registration of `pack` with `PP_setExpandedPragma()` before the first `PP_start()` in the compile modes), `src/DriverOptions.h`, `src/DriverOptions.c` (the option, its help text), `src/PrintPreprocessed.c` and `.h` or `src/TokenStream.c` (printing a `CToken` for `--debug`)
- Test: `tests/filecheck/driver-options.check.c` (the help text); `tests/filecheck/driver-debug.check.c`, `tests/filecheck/pp-pragma.check.c` and `tests/filecheck/pplex-linedir-splice-debug.check.c` where they pin `-c --debug` output (their locations kept, their `-E` lines unchanged); `tests/filecheck/literal-decode.check.c` (its first case puts incompatible prefixed strings side by side and expects nothing: separate them with `;` so they are not joined; its `'ab'` case now gets the multi-character warning); a new `tests/filecheck/token-stream.check.c`. Before editing, run the FileCheck suite on the new driver and list every test that fails; any failing test not named here is a question to report, not a test to change.

**The rules.**
- `-fsyntax-only` is a new option (Clang's name): like `-c`, it runs the compiler proper; today both run the token stream to `TOK_EOF` and print nothing but diagnostics; the status is 1 if an error was reported. With `-c`, `-fsyntax-only` wins silently, in either order. With `-E`, `-E` wins, in either order, and `-fsyntax-only` gets the warning `Warning: argument unused during compilation: '-fsyntax-only'` (Clang 18 does this; the text is the one subc already uses for an unused option).
- `--debug` in `-c` and `-fsyntax-only` prints each token the stream delivers to stderr, one line each: `ctok KIND at FILE:LINE:COL: 'SPELLING'` with KIND the token kind's name (`KEYWORD`, `IDENT`, `INT_CONST`, `FLOAT_CONST`, `CHAR_CONST`, `STRING`, `PRAGMA_PACK`, the punctuator names), the location as `PrintPreprocessed_debugToken()` prints it (with its `macro invocation at` line). A joined string prints its first piece's line and then one line `  piece at FILE:LINE:COL: 'SPELLING'` for each further piece. `-E --debug` is unchanged (preprocessor tokens).
- The token check's existing diagnostics (malformed numbers, escape errors, stray characters) are now the stream's, with the same texts and locations; concatenation adds its own.

**Rows** (`tests/filecheck/token-stream.check.c`, `-fsyntax-only` and `-c`, stderr and status pinned):

| Source | Result |
|---|---|
| `int x;` | nothing, status 0 |
| `"a" L"b" u"c"` | the concatenation error at `u"c"`, status 1 |
| `'ab'` | the multi-character warning, status 0 |
| `_Pragma("ms_struct on")` | the ms_struct error, status 1 |
| `#pragma pack(3)` | the pack warning, status 0 |
| `--debug` on `#define T int` / `T x = 1;` | five `ctok` lines (`KEYWORD int` with its invocation line, `IDENT x`, `EQ`, `INT_CONST 1`, `SEMI`) |
| `--debug` on `"a"` new-line `"b"` | one `ctok STRING` line and one `piece` line |

- [ ] **Step 1:** Write the rows; update the named tests where `-c --debug` output changes; see the new ones fail.
- [ ] **Step 2:** Implement.
- [ ] **Step 3:** Run `ctest`, the FileCheck tests and the clang build.
- [ ] **Step 4: Sweeps and benchmarks.** With Release builds under `/tmp` of the commit before this plan's first commit and of the tip: the four native sweeps of `CLAUDE.md` (x86-64 and AArch64, each with GCC and Clang) say `SWEEP: OK` with today's counts (x86-64 1212 / 0 / 173, AArch64 1181 / 0 / 168); `/tmp/ppbench/measure.sh <binary>` for both (from inside `/tmp/ppbench`, in a subshell): every `-E` instruction count within 1% of the baseline, every `-c` count reported with its change. And run `subc -fsyntax-only` on each header of the x86-64 sweep's `same` list (the sweep's controlled environment: `--keep` gives the inputs, or include each header from a one-line file with subc's default directories) and report how many give any diagnostic and which (none is expected: these are valid headers, and the stream only checks tokens).
- [ ] **Step 5:** Commit — `driver: -fsyntax-only, and -c runs the token stream`.
