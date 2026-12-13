# Diagnostics in macro expansions

Status: approved design.

## Intent

A diagnostic about a token that came out of a macro expansion must say where the user wrote
the code that led to it, and through which macro definitions the token got there. Today it
says neither reliably:

```
b.c:1:14: error: unknown escape sequence '\q' in string literal
#define BAD "\q"
             ^~
```

Nothing tells the user that the error is in the use of `BAD` on line 5. A token made by `##`
is worse: `<scratch space>:2:1: error: invalid integer constant`, and nothing else.

The consumers that matter most do not exist yet: the parser and the semantic checks, which
report long after the tokens are gone. So the design answers a more basic question: what is a
source location, once macros exist?

## Goals

- One `SMLoc` identifies a token produced by a macro expansion, and from it alone `SourceMgr`
  can find where the token was spelled and every macro expansion it passed through.
- Code above the preprocessor does not need to know that macros exist. An existing call such as
  `ParseString_parseLiteral(sm, tok->range, ...)`, which reports at a position inside the
  token, gets the full trace without being changed.
- Diagnostics are presented the way Clang presents them: the diagnostic itself is located in
  the code the user wrote, and notes lead from there into the macro definitions.
- The preprocessor's own errors raised during expansion use the same mechanism instead of
  hand-built locations.

## Non-goals

These are left out on purpose. Each becomes an entry in `dz` when the work is done.

- Highlighting the whole invocation, up to its `)`, on the first line. Only the macro name is
  highlighted.
- A driver option for the note limit.
- The "in file included from" chain of `#include`. It has the same shape and can reuse the
  resolution functions later.
- Showing the expanded text of a macro in a diagnostic.

## Anti-goals

- No cost in the preprocessor for a token that does not come from a macro, and no added
  buffer lookup for such a token in the `-E` printer.
- No change to the kind, flags or text of any token. The `-E` output stays byte-identical,
  except for the one white space case described under "The expansion line". A paste whose
  result is malformed is the other exception: it now keeps both operands instead of the
  malformed token (see "Tokens made by `#` and `##`").
- No state outside `SourceMgr` and `PP`.

## Approaches

Three ways of representing the location were considered.

1. **Expansion buffers (chosen).** The result of every macro expansion is written as a line of
   text in a buffer registered with `SourceMgr`, and the tokens' ranges point into that line.
   The buffer records where each token came from and which invocation produced the line.
   A location is still one pointer; stored locations stay 8 bytes; positions inside a token
   keep working. Cost: the text and a small map entry for the tokens of every expansion, kept
   for the whole compilation.
2. **Location pair.** A token carries its spelling plus a pointer to a record of the
   invocation. Cheapest in the preprocessor, but every diagnostic function and every stored
   location must carry two words, also in code without macros, and argument tokens need extra
   records.
3. **Invocation point only.** Report everything at the outermost invocation. Nearly free, but
   the error points at `FOO(x)` and says nothing about what is wrong inside.

The user picked approach 1. It extends what the code base already does: `PPLex` copies spliced
lines into a continuation buffer that knows its base location, and `PP` spells the results of
`#` and `##` in scratch buffers.

Two ways of presenting the trace were compared on real output of GCC 13 and Clang 18.

- **GCC:** the diagnostic is at the spelling, which may be in a macro definition, and notes
  `in expansion of macro 'X'` lead outward to the use.
- **Clang (chosen):** the diagnostic is in the code the user wrote, notes
  `expanded from macro 'X'` lead into the definitions, and an error in an argument the user
  wrote gets no notes.

The user picked Clang's presentation: the first line is always the user's own code, also when
the macro comes from a system header, and the common argument typo produces no noise.

## Design

### Terms

- **Expansion buffer:** a `SourceBuffer` named `<macro expansion>`, owned by `SourceMgr`, whose
  text is written by `PP`. Each physical line is the result of one macro expansion.
- **Expansion:** one such line, with the name of the macro and its **invocation location**:
  the start of the macro name token of the invocation. That location may be in the source, or
  in another expansion buffer when the name itself came out of a macro.
- **Origin** of a token in an expansion: the location the token had before it was copied into
  the line.
- **Argument token:** a token of an expansion that came from an argument of the invocation.
  Its origin is in the source or in another expansion buffer. Every other token of an
  expansion is a **body token**: a token of the replacement list, whose origin is in the macro
  definition, or a token made by `#` or `##`, whose origin is in `<scratch space>`.
- **Spelling location** of a location: follow origins until the location is not in an
  expansion buffer. This is where the text of the token is.
- **File location** of a location: from an argument token go to its origin, from a body token
  go to the invocation location of its expansion, until the location is not in an expansion
  buffer. This is the place in the code the user wrote: the argument as written, or the name
  of the outermost macro. It is Clang's `getFileLoc()`.
- **Expansion location** of a location: follow invocation locations until the location is not
  in an expansion buffer. This is the outermost invocation. It is Clang's `getExpansionLoc()`.

For a location that is not in an expansion buffer, all three are the location itself. Origins
and invocation locations always refer to text that existed before the line was written, so
the chains are finite and have no cycles.

### The expansion line

`substitute()` in `PPExpand.c` builds the result tokens of an expansion in a vector. After the
placemarkers are removed, and if the vector is not empty, it writes the line:

- The spellings of the tokens are copied in order, followed by a new-line. Each token's `range`
  is changed to its copy. Kind, flags and the union are unchanged.
- A `TOK_WHITESPACE` token is written as spaces: as many as it has bytes before its first
  new-line or carriage return, and at least one. This is the width `-E` prints today. The only
  visible change is a white space token that starts with a carriage return, which `-E` printed
  as nothing and now prints as one space.
- Tokens are written back to back where the buffer's map allows it, and otherwise with one
  separator or filler byte, a space, between them. "What the buffer records" says when. The separator
  belongs to no token. It makes the address just past a token different from the start of the
  next one, so that a location at the end of a token resolves to the end of that token's
  spelling. The new-line does the same for the last token.
- The line is never lexed; it exists to give the tokens addresses and to hold their text.
- An expansion with no tokens writes nothing.
- An expansion whose line would be 2 GiB or longer is rejected, so that offsets and lengths
  fit in 32 bits: the error `macro expansion is too large` is reported at the macro name of
  the invocation, and the invocation produces no tokens. The limit can be lowered through a
  function private to the preprocessor, so that a test can reach it.

Lines are packed into large buffers (64 KiB each, or larger for a single line that needs it),
allocated from the preprocessor's `BumpAlloc` like the scratch buffers. The text-writing code of
the scratch buffers should be shared rather than duplicated.

### What the buffer records

A `SourceBuffer` gets optional expansion data (absent for every other buffer):

- Per physical line: the macro name (`UniqString *`) and the invocation location.
- A list of **origin entries** in address order. An entry has a start, a length, an origin
  and a flag saying whether its tokens are argument tokens. The `length` is the extent of the
  mapping: within it, every byte of a token that is not white space is a copy of the byte it
  maps to. The entry also owns the bytes after the mapped ones, up to the start of the next
  entry or the end of the line: white space and the separator.

A location `L` in an expansion line is mapped by the last entry whose start is not after `L`:
with `k = L - start`, limited to `length`, the result is `origin + k`. So every location in a
line has a defined result, and a location in the bytes after the mapped ones maps to the end
of the spelling of the token before them.

A token is written under these rules, in this order:

1. The first token of a line starts an entry at the start of the line. Its length is the
   token's length, or 0 if the token is white space.
2. A white space token is written right after the previous token. The entry is not changed,
   so its bytes are not mapped: nothing is reported inside white space.
3. Any other token continues the current entry when it has the entry's flag and its origin is
   the address the entry would give the write position, `origin + (write position - start)`,
   or the address one byte after that. In the second case one filler byte, a space, is
   written first, so that the token lands where the entry maps it. The token is then written
   and the length grows to its end. White space and a filler byte written since the last
   mapped byte are then inside the length. Their bytes map to whatever lies between the two
   tokens in their origin, which need not be white space: with `#define F(x,y) x y`, the
   result of `F(a,b)` is one entry of three bytes, `a b`, mapped to the `a,b` of the source.
4. Otherwise a separator byte is written, and the token starts a new entry after it.

The one-byte case of rule 3 is for an argument that comes out of another expansion line. Where
that line has a separator between two tokens, their origins here are one byte apart. Without
the filler each such token would start an entry of its own, again at every level the argument
is passed through. With it they continue one entry, and the filler takes the place the
separator would have taken, so the text does not grow. A filler byte belongs to no token, like
a separator.

What the one-byte case changes and what it does not:

- Every byte of a token that is not white space, and the location at the end of such a token,
  map exactly where they mapped before.
- The bytes between tokens can map differently. A separator maps to the end of the entry
  before it. A filler is inside the length, so it maps to the byte before the token's origin.
  The two are the same place when the filler follows a token directly, and differ when white
  space was written between. With `#define F(x,y) x y` and `F(a, b)`, the line is `a`, a
  space, a filler, `b`: the filler maps to the space after the comma, where a separator would
  have mapped to the comma. Only a location between two tokens can see this: the end of a
  range that ends there, or a location inside white space, such as the start of a white space
  token that follows another. Nothing reads those today; the `-E` printer uses the expansion
  location, which does not change.

Measured on the macro-heavy input of "Costs": 228 MiB without the filler, 177 MiB
with it; allowing a gap of up to 16 bytes saved nothing more.

All of this arithmetic is done on integers (`uintptr_t`), not on pointers: the test in rule 3
compares addresses that may belong to different buffers, and no pointer past the end of a
buffer may be formed. A mapped result is converted back to a pointer only after `k` has been
limited to the length.

Consequences:

- Tokens that were written next to each other in their origin, or one byte apart, share one
  entry. An argument takes one entry when it is passed through, if each white space in it is
  as wide in the source as it is written in the line (one space), or one byte wider. The
  tokens of an argument that comes out of another expansion line continue one entry across
  the separators of that line. They do not across a wider gap: with `#define ID(x) x` and
  `#define CALL ID(a    b)`, the line of `CALL` keeps the four spaces, the argument of `ID`
  has one, so `b` is three bytes past where the entry maps the write position and starts an
  entry of its own.
- A location at the end of a token (one past its last byte) is the separator byte, a filler
  byte, the new-line, white space or the start of a token in the same entry. In each case it
  maps to the end of the token's spelling. `ParseString.c` relies on this: it reports an unterminated
  literal at `range.end`. So will the parser, for "expected ';' after ...".
- An entry should take 16 bytes: the start as a 32-bit offset in the buffer, the length and
  the flag in another 32 bits, and the origin. The writer must make it impossible for an
  offset or a length to overflow silently. A filler byte counts towards the length of the
  line like any other byte.
- `SourceBuffer_getOriginEntryCount()` returns the number of origin entries of a buffer, for
  statistics and so that a test can see whether tokens share an entry: the mapping cannot
  show it when a filler follows a token directly, because it then maps where a separator
  would.

Ownership and lifetime:

- The expansion data belongs to the `SourceBuffer`. `SourceBuffer_moveInit()` moves it and
  leaves the source without any; `SourceBuffer_done()` frees it and can be called again. The
  text of the buffer is not owned by it, as for the scratch buffers.
- `PP_stop()` and `PP_done()` leave the expansion buffers and their data alone: they belong
  to the `SourceMgr`, and locations in them stay usable after the preprocessor is gone.
- The macro names are borrowed from the identifier table given to `PP_init()`. That table,
  like the preprocessor's `BumpAlloc`, must outlive every use of a location in an expansion
  buffer, such as a diagnostic reported at one. `PP.h` states this.

`SourceBuffer` and `SourceMgr` stay independent of `PP`: they store names and locations, not
`PPMacro`.

### Resolution API

In `SourceMgr.h`:

- `SourceMgr_getExpansionInfo(sm, loc, &info)`: if `loc` is in an expansion, returns true and
  fills the macro name, the invocation location, the origin of `loc` and whether it is in an
  argument token. Otherwise false.
- `SourceMgr_getSpellingLoc(sm, loc)`, `SourceMgr_getFileLoc(sm, loc)` and
  `SourceMgr_getExpansionLoc(sm, loc)`: the three locations defined under "Terms".
- `SourceMgr_getSpellingRange(sm, range)`: the spelling range. The end of a range that is not
  empty is resolved as the location after the spelling of its last byte, so that a range
  ending at the start of the next token (as `SMRange_toHere()` can produce) does not jump to
  that token's origin. If the two ends do not resolve into the same buffer in order, the
  result is `{NULL, NULL}`.

`SourceMgr_getLineInfo()` and `SourceBuffer_getLineInfo()` stay literal: for a location in an
expansion buffer they describe the expansion buffer. Callers that want the source resolve
first.

Each step of a chain costs one buffer lookup. These functions are for diagnostics and for the
`-E` driver, not for per-token work in the compiler. The `-E` printer needs the line of the
expansion location of every token. For a token that is not in an expansion buffer that must
stay one buffer lookup, as today, so the API includes a way to get the expansion location
together with the buffer that contains it (its exact shape is left to the builder).

### Reporting

`SourceMgr_reportDiagnostic()` does the following for a diagnostic of any kind that passes
the warning filter and the diagnostic limit. It applies to the default rendering and to a
custom handler alike. Together with the rule for the limit note below, a handler never sees a
location in an expansion buffer.

1. The primary location is replaced by its file location.
   - If that is also its spelling location (the token is an argument the user wrote), the
     primary range is replaced by its spelling range.
   - Otherwise the first line is at a macro name, and the primary range becomes that name.
2. The secondary locations are replaced by their file locations. They get no notes.
3. The diagnostic is delivered.
4. The expansion notes follow, as diagnostics of kind `DIAG_KIND_NOTE` with the message
   `expanded from macro 'NAME'` (and `expanded from here` for a token made by `#` or `##`,
   see below). They are delivered directly, not processed again.
5. The diagnostic's own notes (`DiagnosticInfo::notes`) follow as before. Each goes through
   the same steps.

The `diagnostic limit reached` note, which replaces the first diagnostic over the limit, is
delivered at the file location of that diagnostic's primary location. It gets no expansion
notes.

The expansion notes are found by a walk from the original primary location `L`:

```
X = L
while X is in an expansion E:
    if X is in an argument token:
        Y = origin(X)
        X = Y if Y is in an expansion, otherwise invocation(E)
    else:
        add a note for E at the spelling location of X
        X = invocation(E)
deliver the notes in reverse order
```

- A step through an argument adds no note. So an error in an argument the user wrote has no
  notes for the macros the argument was passed to, and a token of one macro's body passed on
  to another macro has a note for the first macro only. This matches what Clang prints for
  errors found by its parser.
- The note of a body token is at its spelling location in the macro definition. A token made
  by `#` or `##` gets two notes; see "Tokens made by `#` and `##`".
- The note for the reported token itself, which is the last one delivered when there is one,
  carries the spelling range of the diagnostic's primary range. The other notes have no range.
- In one case this gives more than Clang. For a function-like macro whose name is passed as an
  argument and expanded later, `CALL(BADF)` with `#define CALL(f) f(1)`, Clang prints no note
  for an error in `BADF`'s body. This walk prints the note for `BADF`.

`DiagnosticOptions` gets `macroBacktraceLimit` (default 6, 0 for no limit). When the walk finds
more notes than that, the first half of the limit and the last half are delivered (the last
half gets the extra one when the limit is odd), with one note
`(skipping N macro expansions)` between them. That note has no location.

### Tokens made by `#` and `##`

A token made by `#` or `##` is spelled on its own line of a `<scratch space>` buffer. The
buffer records, for each such line, the location of the operator in the macro definition that
made it: the `#`, or the `##`. The line that holds the preprocessor's single space has none.

- `SourceBuffer` stores the locations, one `SMLoc` per line, only for buffers that have any.
  `SourceMgr_getOperatorLoc(sm, loc)` returns the operator location of the line that contains
  `loc`, or `NULL`.
- When the walk adds the note for a body token whose spelling location is in such a line, it
  adds two. The first is `expanded from macro 'NAME'` at the operator, without a range. The
  second, delivered after it, is `expanded from here` at the spelling location, where the
  text of the token is shown. If the token is the reported one, the second carries the range.
  Each of the two counts as one note for `macroBacktraceLimit`.
- Clang prints the same two notes. It puts the first at the first operand of `##`, not at the
  operator.

The pasted text is re-lexed to see whether it is one token. That lexer now reports nothing:

- Today an operand that is already malformed, such as an unterminated literal or an empty
  character constant, can make the pasted text malformed too. The lexer then reports the
  error a second time, at a location in `<scratch space>` and with no context.
- A paste whose result has the lexer's error flag is an invalid paste. It is reported like
  any other, `pasting formed '...', an invalid preprocessing token` at the macro name with
  its notes, and both operands are kept. With `#define P(a, b) a ## b` and `P(L, '')`, the
  errors are `empty character constant` at the `''` in the source and the invalid paste of
  `L''`; today the second is `<scratch space>:2:2: error: empty character constant` and the
  output is the single malformed token `L''`.

### Examples

The numbers on the left are line numbers of the source.

A token of the replacement list:

```
1 #define BAD "\q"
5 char *a = BAD;

b.c:5:11: error: unknown escape sequence '\q' in string literal
char *a = BAD;
          ^~~
b.c:1:14: note: expanded from macro 'BAD'
#define BAD "\q"
             ^~
```

The existing `error-in-expansion` test has two errors:

```
3 #define ADD(a, b)  (a + b)
4 #define FOO(a)     ADD(a, "\xNN")
6 ;FOO("\xTT")

t.c:6:7: error: \x used with no following hex digits in string literal
;FOO("\xTT")
      ^~
t.c:6:2: error: \x used with no following hex digits in string literal
;FOO("\xTT")
 ^~~
t.c:4:28: note: expanded from macro 'FOO'
#define FOO(a)     ADD(a, "\xNN")
                           ^~
```

The first is in an argument the user wrote, so it has no notes. The second is in `FOO`'s body;
its step through `ADD` as an argument adds no note.

Other cases, in words:

- **A token produced by one macro and passed to another**, `ID(A)` with `#define A "\q"` and
  `#define ID(x) x`: the error is at the `A` in `ID(A)`, with one note at `A`'s definition.
- **A macro name produced by another macro**, `A` with `#define A B` and `#define B "\q"`: the
  error is at the use of `A`, followed by `expanded from macro 'A'` at the `B` in `A`'s
  definition and `expanded from macro 'B'` at the literal.
- **A macro name followed by arguments from the source**, `G(@)` with `#define G F` and
  `#define F(a) a`: the error is at the `@`, followed by `expanded from macro 'G'` at the `F`
  in `G`'s definition. With `G(A)` and `#define A "\q"` instead, the error is at the `A` and
  the only note is the one for `A`: the walk leaves `F`'s expansion through the argument's
  origin and never reaches `G`. Clang does the same.

A pasted token, with `#define NUM(s) 12 ## s` on line 2 and `#define WRAP(x) x`:

```
b.c:6:14: error: invalid integer constant
int n = WRAP(NUM(zz));
             ^~~
b.c:2:19: note: expanded from macro 'NUM'
#define NUM(s) 12 ## s
                  ^
<scratch space>:2:1: note: expanded from here
12zz
^~~
```

The ranges shown under the literals are what `ParseString` and `ParseHostInt` report today;
the tests are written against the real output.

### The preprocessor

- `Token::macroInvocation` is removed. A token comes from a macro expansion exactly when its
  range is in an expansion buffer.
- Errors about an invocation are reported at token locations, and when those tokens are in an
  expansion the first line and the notes follow by themselves.
  - Too few or too many arguments, arguments nested too deeply, and the warning about a
    missing argument for `...` are reported at the same tokens as today.
  - `unterminated function-like macro invocation` is reported at the macro name of the
    invocation, with the name as its range. When the name comes from a replacement list, its
    file location is the outermost invocation, where the error is reported today, so
    `test_unterminated_invocation` keeps its expected location and gains a note. When the name
    reached the invocation as an argument, as the `F` in `ID(F)(1`, the file location is the
    `F` the user wrote, not `ID` as today.
  - `macro 'X' defined here` changes from a secondary location to a note, so that it comes
    after the expansion notes, as in Clang.
- Errors found while building an expansion, before its line exists, are the invalid paste and
  the `#` warning about a final backslash. They are reported at the macro name of the
  invocation, with the name as their range, so that the name is highlighted also when the
  invocation is in the source. They have a note `expanded from macro 'X'` at the `#` or `##`
  operator in the definition. That note is one of the diagnostic's own notes, so it comes
  last:

```
1 #define PASTE(a, b) a ## b
2 #define INNER(x) PASTE(x, +)
8 int v = INNER(-);

a.c:8:9: error: pasting formed '-+', an invalid preprocessing token
int v = INNER(-);
        ^~~~~
a.c:2:18: note: expanded from macro 'INNER'
#define INNER(x) PASTE(x, +)
                 ^~~~~
a.c:1:23: note: expanded from macro 'PASTE'
#define PASTE(a, b) a ## b
                      ^
```

### The driver

- `-E` finds the output line of a token with `SourceMgr_getExpansionLoc()` instead of
  `Token::macroInvocation`.
- `--debug` prints the expansion location the same way, and prints the token's own location
  as its spelling location, so its output for existing tests does not change.

### Costs

- Per token of every expansion, kept until the end of the compilation: its text, one filler
  byte if it continues the entry of the token before it across a one-byte gap, and, if it does
  not continue that entry at all, a separator byte and a 16-byte origin entry.
- Per expansion: a small record, a line pointer and a new-line byte.
- Per token made by `#` or `##`: 8 bytes for the operator location.
- A token passed as an argument through several macros is copied once per level.
- A token that never passes through a macro costs nothing in the preprocessor, and `Token`
  shrinks from 40 to 32 bytes.

The builder measures `-E` on a macro-heavy input and on an input without macros, before and
after, and reports the numbers. There is no fixed threshold, but a large slowdown on the
first, or any slowdown beyond noise on the second, is a finding to bring back.

## Testing

- Unit tests of the resolution functions on a hand-built expansion buffer: sub-token offsets,
  shared entries, white space inside and after the mapped bytes of an entry, the end of a
  token before a separator, before the new-line and before a token of the same entry, range
  ends, chains across buffers, argument and body steps, locations that are not in an
  expansion. Moving a buffer with expansion data, and finalizing it twice.
- Unit tests of reporting: the first line for an argument and for a body token; the macro
  name as range; secondary locations; the notes and their order; no note for argument steps;
  the range on the last note; the limit with its skipping note, for even and odd limits; notes
  of a diagnostic; the custom handler path; the `diagnostic limit reached` note for a
  diagnostic in an expansion, rendered and through a handler, also when a warning promoted to
  an error reaches the limit.
- Preprocessor unit tests of locations, checked for every output token including white space
  (spelling, file and expansion location, by line and column):
  - the cases in "Examples";
  - an invocation spread over several lines, and one whose name comes from a replacement list;
  - `F(x,y)` with `#define F(x,y) x                y`, where the white space of the definition
    is wider than the text between the arguments in the source;
  - `F(a,b)` with `#define F(x,y) x y`, where the two arguments share an entry and the white
    space maps to the comma;
  - tokens pushed back when no `(` follows a function-like macro name;
  - a painted identifier; an expansion that keeps one operand of `##` because the other was
    empty; both operands kept after an invalid paste;
  - a location used after `PP_done()`.
  They replace the tests of `Token::macroInvocation`. Existing tests that look for a token's
  range in `<scratch space>` resolve its spelling location first.
- Preprocessor unit tests of the location and notes of each diagnostic named under "The
  preprocessor", with the invocation in the source and inside another macro.
- FileCheck tests of the rendered output: every case in "Examples", the paste error, the `#`
  warning, the unterminated invocation, and `CALL(BADF)`.
- A FileCheck test of `-E` for a macro whose replacement list has white space starting with a
  carriage return: the one case where the output changes.
- Preprocessor unit tests of the one-byte case of rule 3, by the number of origin entries: an
  argument that comes out of another expansion line with separators takes one entry; a token
  whose origin is two bytes past the address the entry gives the write position starts a new
  entry, also when white space was written before it; the `CALL ID(a    b)` case above takes
  two entries for the line of `ID`; the filler byte is counted by the size limit; the mapping
  of every token byte stays exact (the checks of `checkLocs()`); and the spelling of a filler
  byte written after white space, and of a range that ends at it, is the byte before the
  token's origin.
- Tokens made by `#` and `##`: unit tests of `SourceMgr_getOperatorLoc()` on a hand-built
  buffer (a line with an operator location, a line without, another buffer, `NULL`) and
  through the preprocessor (a pasted token, a stringified one, the single space); unit tests
  of the two notes, their order, the range on the second, a made token whose line has no
  operator location (one note, as before), and the limit counting both; a rendered test; the
  FileCheck tests of a pasted and of a stringified token.
- Re-lexing: preprocessor unit tests that a paste with a malformed operand (`P(L, '')`, and
  `P(L, "abc` continued on the next line) gives the source error and the invalid paste and
  nothing located in `<scratch space>`, and keeps both operands.
- The existing `-E` tests must pass unchanged.
- The full matrix as before: gcc and clang, Debug and Release, and the sanitizer build.

## Left to the builder

- The names and layout of the expansion data inside `SourceBuffer`, and the functions that
  write it.
- How `substitute()` keeps track of which result tokens are argument tokens until the line is
  written.
- How the text writer is shared between scratch and expansion buffers.
- The exact wording of doc-comments, and the updates to the file comments of `PP.h`,
  `PPLex.h` and `SourceMgr.h`.

## Decisions made by the author of this document

The user chose expansion buffers, Clang's presentation, and no notes for an error in an
argument the user wrote. These details were not discussed and are open to correction:

- A step through an argument never adds a note, so the place where a parameter is replaced is
  not recorded. Clang shows that place only in cases this design does not have.
- The note for the macro of a token made by `#` or `##` is at the operator, where Clang puts
  it at the first operand of `##`.
- A paste whose result is malformed is an invalid paste, also when an operand was already
  malformed and reported: one more error in code that already has one, in exchange for never
  reporting from `<scratch space>` without context.
- `CALL(BADF)` gets a note where Clang prints none.
- The first line highlights the macro name only.
- The note limit of 6 and its skipping note without a location, as in Clang.
- A location at the end of a token resolves to the end of its spelling, at the price of a
  separator byte between tokens that do not share an entry.
- A token continues an entry across a gap of exactly one byte, not more: a wider gap saved
  nothing on the measured input.
- White space in an expansion is written as spaces of the width `-E` printed before.
- Errors found while building an expansion are reported at the invocation's macro name.
- `macro 'X' defined here` becomes a note.
- The items under "Non-goals".
