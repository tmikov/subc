# Preprocessor: predefined macros, and macro expansion in `#line`

Status: design. Written without a design conversation, at the owner's request; the decisions
are listed at the end.

## Intent

The preprocessor reserves the predefined macro names of C11 6.10.8 but defines none of them,
and `#line` takes its operands as written. This work defines the predefined macros that do
not depend on the rest of the compiler, among them `__LINE__`, `__FILE__`, `__DATE__` and
`__TIME__`, and makes `#line` expand macros in its operands as C11 6.10.4p5 requires.

## Goals

- `__LINE__`, `__FILE__`, `__DATE__`, `__TIME__`, `__STDC__`, `__STDC_HOSTED__`,
  `__STDC_VERSION__`, `__STDC_UTF_16__` and `__STDC_UTF_32__` (C11 6.10.8.1 and 6.10.8.2).
- `#line` whose operands come from macro expansion (C11 6.10.4p5).
- The library never reads the clock, the time zone or the environment: the embedder supplies
  the date and time of translation. The driver does it for `subc`.
- Where the standard leaves a choice, behave like Clang 18.

## Non-goals

- `#include` and `#pragma`: later work.
- The conditional feature macros (`__STDC_NO_ATOMICS__`, `__STDC_NO_COMPLEX__`,
  `__STDC_NO_THREADS__`, `__STDC_NO_VLA__`, `__STDC_IEC_559__`, `__STDC_ISO_10646__` and the
  rest of C11 6.10.8.3) and target macros (`__x86_64__`, `__linux__`): they describe a
  compiler and a library that do not exist yet. Their names stay reserved and undefined.
- GNU extensions: `__COUNTER__`, `__TIMESTAMP__`, `__BASE_FILE__`, `__INCLUDE_LEVEL__`.
- Driver options `-U`, `-undef`, or one to set the date.

## Design

### The predefined macros

A new preprocessor has nine macros. Each is an object-like macro whose expansion is one
token:

| Macro | Expansion |
|---|---|
| `__STDC__` | `1` |
| `__STDC_HOSTED__` | `1` |
| `__STDC_VERSION__` | `201112L` |
| `__STDC_UTF_16__` | `1` |
| `__STDC_UTF_32__` | `1` |
| `__LINE__` | the presumed line number, a decimal integer constant |
| `__FILE__` | the presumed file name, a character string literal |
| `__DATE__` | the date of translation, `"Mmm dd yyyy"` |
| `__TIME__` | the time of translation, `"hh:mm:ss"` |

They are macros in every respect: `defined` and `#ifdef` see them, an argument that names
one is expanded before substitution, `#` stringifies the name unexpanded, `##` can form the
name, and `__LINE__ (1)` is the number followed by `(1)`. They have no definition in any
buffer and no location of definition.

Each is a record in the macro table like any macro, with a mark that says which predefined
macro it is. The records are made once, when the preprocessor is initialized; starting or
stopping a buffer does not touch them. Expansion looks the name up as for any macro (the
check for a painted token comes first, as for any macro) and, for a marked record, makes the
token as described below instead of substituting a replacement list. No identifier is
compared with the predefined names when tokens are read.

`#define` and `#undef` of them keep the warning they have (`redefining builtin macro`,
`undefining builtin macro`, given for every `#define` and `#undef` of a reserved name,
whatever it is defined as at that moment) and take effect:

- `#undef` removes the record: the name is an ordinary identifier from then on, in every
  buffer. Nothing brings the predefined macro back.
- `#define` replaces the record with an ordinary macro (object-like or function-like). It
  gets the builtin warning only, not `macro redefined` as well.
- A later `#define` of the same name with another replacement list gets the builtin warning
  and, since it now replaces a user's macro, `macro redefined` with its note.

**`__LINE__`** (C11 6.10.8.1: "the presumed line number of the current source line").

- For a token written in a source file: the presumed line of its first character, with the
  `#line` directives applied. A name split by a line splice counts from its first line.
- For a token that comes out of a macro expansion: the presumed line where that macro's
  invocation ends (its `)`; for an object-like macro, its name). If that token comes out of
  an expansion too, the rule repeats, until a token written in a source file is reached. So
  with `#define ASSERT(x) check(x, __LINE__)`, an invocation `ASSERT(` ... `)` spread over
  several lines gives the line of the `)`, also when `ASSERT` is invoked by another macro
  (then the `)` of that one).
- `__LINE__` written as a macro argument that is expanded before substitution is expanded
  where it is written, so it gives its own line, not the line of the `)`. An argument that
  is an operand of `##` is not expanded before substitution: if the name survives the paste
  (the other operand is empty: `CAT(__LINE__,)` or `CAT(,__LINE__)` with
  `#define CAT(a,b) a##b`), it is expanded when the result is rescanned, as a token of that
  expansion: the line of the `)`.
- In a directive (`#if __LINE__ == 3`, `#line __LINE__`) the same rule holds: the line of
  the token. In a directive continued with a line splice that is the physical line the token
  is on, not the first line of the directive (C11 6.10.4p2 counts the new-lines read in
  translation phase 1).
- The value is the full presumed line number, which can exceed 2147483647 (after
  `#line 2147483647` the second line that follows is 2147483648): it is kept and printed as
  a `size_t`,
  not limited to the range of `#line` operands.

**`__FILE__`**: the presumed file name of the place where the outermost macro invocation
starts (for a token written in a source file, its own place), as set by `#line`, written as
a string literal that decodes to exactly the bytes of the name:

- `\` and `"` are escaped with a backslash;
- a new-line is `\n`; every other byte below 0x20, and 0x7F, is an octal escape of exactly
  three digits (`\000` for a NUL, `\015` for a carriage return), so that a digit after it
  is not taken into the escape;
- every other byte is copied, the bytes above 0x7F included.

A name is a counted string: it can contain a NUL (from `#line 2 "a\000b"`) and is not cut
there. A buffer without a name gives `""`. The token has the flag of a string literal with
an escape sequence when its text has a backslash, so that `#line 10 __FILE__` decodes it
back to the same name (in a buffer without a name the name then becomes the empty string:
it is no longer absent).

**`__DATE__` and `__TIME__`**: the embedder gives the preprocessor the date and time of
translation as numbers:

```c
/// Set the date and time of translation: what __DATE__ and __TIME__ expand to.
void PP_setDateTime(PP *pp, int year, int month, int day, int hour, int minute, int second);
```

- It may be called only before the first `PP_start()` of the preprocessor (an assertion
  otherwise): C11 6.10.8p1 requires the two values to stay the same throughout the
  translation unit, and the texts, once spelled in scratch space, are never changed. A
  preprocessor is one translation unit, however many buffers it is given (the driver's
  `-D` definitions are buffers of their own, before the source file).
- `year` 0 to 9999, `month` 1 to 12, `day` from 1 to the length of that month in that year
  (Gregorian leap years), `hour` 0 to 23, `minute` 0 to 59, `second` 0 to 60; anything else
  is a programming error (an assertion).
- `__DATE__` is `"Mmm dd yyyy"`: the English month abbreviation of `asctime`, the day padded
  with a space to two characters, the year in four digits. `__TIME__` is `"hh:mm:ss"`. The
  preprocessor formats both itself; no locale is involved.
- Without a call, the date is `"Jan  1 1970"` and the time `"00:00:00"` (C11 6.10.8.1: "If
  the date of translation is not available, an implementation-defined valid date shall be
  supplied").

The driver calls it before preprocessing:

- If the environment variable `SOURCE_DATE_EPOCH` is set, it must be a decimal number of
  seconds from 0 to 253402300799, and the date and time are that moment in UTC. Otherwise
  the driver reports
  `Error: environment variable 'SOURCE_DATE_EPOCH' ('VALUE') must be a non-negative decimal integer <= 253402300799`
  (the form of its other errors) and exits with status 1 without compiling. The conversion to a calendar date is the
  driver's own arithmetic.
- Otherwise the current local time (`time()` and `localtime()`; the driver owns its
  process). If the time is not available, or its year is outside 0 to 9999, the default
  stays.

### How an expansion is made

When the name of a predefined macro is read where macros are expanded, the preprocessor:

1. Makes the text of the token on a line of the scratch buffers (`<scratch space>`), like
   the tokens made by `#` and `##`. The texts that do not change are written once per
   preprocessor and reused (the five constants, the date, the time); so is a file name or a
   line number that is the same as the last one made.
2. Writes an expansion line (`<macro expansion>`) for the macro, with the name token as the
   invocation and the scratch text as the origin of its one token.
3. Returns that token, with the flags a lexed token of its kind would have. It is a number
   or a string literal, so nothing is rescanned, and no context is pushed: this works the
   same when the name is read for the output, while an argument is expanded before
   substitution, and in a directive.

If the expansion line cannot be written because it would be longer than the limit on an
expansion line (a very long file name), the existing error `macro expansion is too large` is
reported at the name and counted as an error of macro expansion; no token is produced, and
expansion goes on with the next token, as for an ordinary macro whose expansion is too
large.

A diagnostic at such a token is therefore reported like any diagnostic in a macro expansion:
the first line is at the name (`__FILE__`) where it was written, highlighted as a macro name,
with the notes of the macros that contain it. The token itself adds one note,
`expanded from here`, at the scratch text, as Clang gives:

```
x.c:1:7: error: size of array has non-integer type
int a[__FILE__];
      ^~~~~~~~
<scratch space>:2:1: note: expanded from here
"x.c"
^~~~~
```

For this, a scratch line can be recorded as made by a predefined macro: its note is
`expanded from here` alone, where a line made by `#` or `##` gets that note and the note of
the macro at the operator. The record is the existing per-line operator location of scratch
buffers: a line made by a predefined macro has the start of the line itself as its operator
location. The function that adds a scratch text gets a way to ask for that (it registers
the operator location while it allocates the line), and the collection of notes compares the
operator location with the start of the line that contains the spelling, not with the
spelling (a diagnostic may point inside the token).

A predefined token that reaches a diagnostic as a macro argument (`F(__FILE__)`) follows
the existing rule for arguments: no note for the step through `F`.

### The end of an invocation

`__LINE__` needs, for an expansion, the place where its invocation ends. The expansion
buffers get one more datum per expansion line: the location of the last token of the
invocation (the start of the `)` of a function-like macro; the start of the name of an
object-like macro or of a predefined one). The location is kept as it is (it may itself be
in an expansion buffer or in an argument); it is not resolved when it is stored.

- The argument collector records the location of the `)` when it reads it, and it is
  carried with the arguments to the function that writes the expansion line. (It cannot be
  looked up later: expanding the arguments reads more tokens and may pop the context the
  `)` came from.)
- Representation: a vector of `uint32_t` parallel to the per-line records, holding
  `(uintptr_t)end - (uintptr_t)invocation`, computed on integers, never by subtracting
  pointers of different buffers. Values 0 to 0xFFFFFFFE are the difference itself.
  0xFFFFFFFF means that the difference does not fit (it is greater than 0xFFFFFFFE: the `)`
  is far after the name, or anywhere before it): the location is then in a side table of the buffer, entries
  of line index and location, in line order (lines are only appended), found by binary
  search. Both vectors belong to the expansion data: moved, freed and shrunk with it.
- Lookup is a function of its own, `SourceBuffer_getExpansionEnd()`, and `SourceMgr` gets
  `SourceMgr_getExpansionEndLoc()`, which follows the ends from a location until it is not
  in an expansion (as `SourceMgr_getExpansionLoc()` follows the starts).
  `SourceBuffer_getExpansionInfo()` and the resolutions that diagnostics and `-E` use do not
  read the new data.
- Cost: 4 bytes per expansion line and one more append when a line is written. Measured on
  the macro benchmark (`/tmp/ppbench/macro.c`, 1.32 million expansion lines): 177.8 to
  180.9 MiB (+3.1 MiB, 1.7%), with no more instructions than before; the conditional
  benchmark (about 130,000 expansion lines) grows by 0.5 MiB.

### `#line`

C11 6.10.4p5: if the directive is not `# line digit-sequence` or
`# line digit-sequence "s-char-sequence"` as written, its tokens are macro-expanded, and the
result must have one of the two forms. Expanding always is equivalent (a digit sequence and
a string literal are not macros), so:

The directive is executed in this order:

1. All the tokens after `line` are read through macro expansion, with the end of the line
   as the end of the input (the mode the expression of `#if` uses), to the end of the
   directive, and kept; white space is dropped. `defined` has no special meaning here. The
   dispatcher leaves `line` as the lexer's current token for this, as it does for `if`.
2. The mode is left: the lexer's current token is now the end of the directive's line.
3. If macro expansion reported an error meanwhile (an unterminated invocation, a wrong
   number of arguments, an invalid paste, ...), or a malformed token was read, anywhere on
   the line, the directive has no effect and reports nothing more. The preprocessor's two
   counters that `#if` uses decide it.
4. Otherwise the existing rules apply to the tokens kept, with the existing messages: the
   first must be a digit sequence from 1 to 2147483647; an optional second must be a
   character string literal; anything after it is the extra-tokens warning, at the first
   such token. A directive with no tokens (`#define E` / `#line E`) is the existing error
   for a missing number, at the end of the directive.
5. If there was no error, the mapping is installed, for the lines after the directive.

A diagnostic at a token that came out of a macro gets the notes of the expansion, like any
other (`#define BAD x` / `#line BAD`: the error at `BAD`, with
`expanded from macro 'BAD'`).

A directive continued with a line splice sets the number of the line after its last line
(C11 6.10.4p3, and GCC). `#line \` / `__LINE__` / `__LINE__` therefore gives 2 for the last
line: the operand is 2, the line it is on.

A buffer without a name can have a `#line` with only a number: the presumed file name stays
absent (`__FILE__` is `""`). That used to be an assertion failure; it was fixed first, as a
change of its own.
- The extra-tokens warning is reworded from `extra tokens at end of line directive` to
  `extra tokens at end of #line directive`, the form of the other directives and of Clang.

A GNU line marker (`# 33 "file" 1`) is recognised by its first token, a number written in
the source. The tokens after the number are read through macro expansion in the same way,
as Clang does (GCC expands the file name but not the flags); the rules for the file name
and the flags are unchanged, and so is the error for extra tokens.

`#line __LINE__` and `#line 10 __FILE__` work as a consequence.

## Testing

- Unit tests of the expansion data: the end of an invocation stored and returned for a
  difference of 0, a small one, 0xFFFFFFFE (the largest stored inline), 0xFFFFFFFF (the
  first that goes to the side table), a negative one, a location in another buffer; several
  lines with side-table entries among lines without, looked up in any order; a moved
  buffer; `shrinkToFit`; the function that follows the ends through nested expansions (with
  the test writer `ExpansionWriter`); that `SourceBuffer_getExpansionInfo()` is unchanged.
- Unit tests of the notes: a scratch line that is its own operator location gives one
  `expanded from here` note, for a diagnostic at the start of the token and inside it, with
  the range; with the note limit reached; next to a line made by `#`.
- Unit tests of the preprocessor, each with the exact output tokens and diagnostics:
  - Every predefined macro: its expansion, `defined` and `#ifdef`, `#undef` then use,
    `#define` then use (with the warning and no `macro redefined`), a redefinition of that
    (the builtin warning and `macro redefined`), an identical redefinition, a second
    `#undef`; a replacement that is function-like; one that refers to itself
    (`#define __LINE__ __LINE__ + 1`); that an undefined or redefined predefined macro stays
    so in a second buffer; a painted predefined name is not expanded.
  - `__LINE__`: plain; after `#line`; split by a line splice; in an object-like macro; in a
    function-like macro invoked on one line, over several lines, through another macro
    (the cases `a`, `c`, `d`, `e`, `f` of the probe below with Clang's values); as an
    argument on its own line; stringified and stringified after expansion; pasted from two
    halves; as an operand of `##` whose other operand is empty, on either side
    (`CAT(__LINE__,` / `)` and `CAT(,` / `__LINE__` / `)` give the line of the `)`: 3 and 6
    when they start on lines 2 and 4); followed by `(`; in `#if` and in `#line`, also on the
    second line of a spliced directive and after two splices; the name and the `)` of an invocation coming from different expansions, the
    `)` being an argument token, and an invocation nested in an argument that is expanded
    before substitution; after `#line 2147483647` (2147483647, then 2147483648, in the
    output and in `#if`), and that `#line 2147483648` is still an error.
  - `__FILE__`: plain; after `#line 5 "name"`; a name with `"`, `\`, a new-line, a carriage
    return, a NUL, a byte above 0x7F, and a control character followed by a digit; each of
    those through `#line 10 __FILE__` and back (the same name); in a macro; a buffer without
    a name, before and after a `#line` with only a number; a name too long for an expansion
    line (the error, no token, expansion goes on), in ordinary text, in an argument and in
    `#line`.
  - `__DATE__`, `__TIME__`: the default; after `PP_setDateTime()` with a one-digit day, a
    two-digit day, each month, February 29 of a leap year, year 0 and 9999, second 60; the
    same text in a second buffer of the same preprocessor; the assertions (a call after
    `PP_start()`, February 30, month 13) as death tests.
  - Reuse: the same text is spelled at the same scratch location for two uses of a constant,
    of `__DATE__`, of `__FILE__` in one file, of `__LINE__` twice on one line; a different
    line or file gets a new text.
  - Diagnostics at a predefined token, with ranges and notes: written in a file, in a macro
    body (the note of the macro, then `expanded from here`), as an argument.
  - `#line`: the number from a macro, the name from a macro, both from one macro, a
    function-like macro with arguments, a stringified name, `__LINE__` and `__FILE__` as
    operands; each error with a macro involved (not a number, not a string, a wide string,
    extra tokens, an empty expansion, a number out of range, an unterminated invocation, a
    wrong argument count, a malformed token used and one dropped, an expansion error in the
    tokens after a valid number and name), with the location and the notes; that the
    directive has no effect after an error and that the line after it is lexed normally,
    also for a spliced directive; the reworded warning.
  - Line markers: the file name from a macro, a flag from a macro, extra tokens from a
    macro (the error); the number is not expanded (`# N "f"` stays an invalid directive).
  - A source that uses every predefined macro inside the arguments of a function-like macro
    and inside a skipped group (no expansion, no diagnostic).
- Driver: FileCheck tests with `SOURCE_DATE_EPOCH=0` (`"Jan  1 1970"`, `"00:00:00"`),
  `86399`, `253402300799` (`"Dec 31 9999"`, `"23:59:59"`), a leap day; the error for a value
  that is not a number, is negative, is too large, is empty; without the variable the date
  matches the pattern of a date of this millennium (so not the default). A FileCheck test of
  a rendered diagnostic at a predefined token (`#line __FILE__`: the driver has no parser
  yet to report `int a[__FILE__]`), and one of `-E` output with `__LINE__`, `__FILE__` and
  `#line` through macros.
- The existing tests pass; the full matrix (gcc and clang, Debug and Release, sanitizers).
- Measurement: the three benchmark inputs before and after (time and memory); a new input
  that uses `__LINE__` and `__FILE__` heavily (an assertion macro invoked 200,000 times,
  some over several lines), compared with Clang and GCC for time, memory and output.

Measured (gcc 13 Release build; the figures before this work in parentheses):

| Input | Mode | Time | Memory | Instructions |
|---|---|---|---|---|
| macro.c | `-E` | 1.49 s (1.51) | 181.0 MiB (177.8) | 16.56 G (16.62) |
| macro.c | `-c` | 1.17 s (1.18) | 180.8 MiB (177.6) | 13.29 G (13.37) |
| plain.c | `-E` | 0.68 s (0.67) | 38.9 MiB (38.8) | 7.779 G (7.779) |
| plain.c | `-c` | 0.17 s (0.17) | 38.8 MiB (38.5) | 1.616 G (1.615) |
| cond.c | `-E` | 0.17 s (0.17) | 28.3 MiB (27.7) | 1.728 G (1.722) |
| cond.c | `-c` | 0.09 s (0.09) | 28.2 MiB (27.5) | 0.855 G (0.850) |

`macro.c` and `cond.c` grow by the 4 bytes per expansion line; `plain.c`, which expands
nothing, by a fixed 0.2 MiB or so that does not depend on the size of the input.

The assertion input (`assert.c`: 200,000 uses of
`#define ASSERT(c) ((c) ? (void)0 : fail(#c, __FILE__, __LINE__))`, a quarter of them over
three lines), `-E`: subc 0.87 s, 85.9 MiB, 9.45 G instructions; Clang 18 0.76 s, 111.9 MiB,
9.07 G; GCC 13 0.65 s, 130.0 MiB, 7.38 G. The output has the same tokens on the same lines
as `clang -std=c11 -E -P`, except for the layout named in the decisions. One use of a
predefined macro costs about 2,600 instructions in `-c`. (The `-E` printer keeps the line
information of the last expansion line it saw; the one-token line of a predefined macro
invoked from that line reuses it without replacing it. Before that, `-E` of this input took
10.88 G instructions.)

The probe, with Clang 18's output (GCC 13 differs in `a` and `c`: 8 and 12, the line of the
macro name):

```c
#define F(x) x __LINE__
#define G(y) F y
#define ID(x) x
#define CHECK(x) F(x)
#define S(x) #x
#define XS(x) S(x)
#define CAT(a,b) a##b
a G((        // line 8; the output is: a 1 11
1
)
)
c CHECK(     // line 12; c 4 14
4
)
d S(__LINE__) XS(__LINE__) CAT(__LI,NE__) __LINE__(1)   // d "__LINE__" "15" 15 15(1)
e ID(        // line 16; e 18 5 18
ID(
__LINE__ F(5)
)
)
f __LI\
NE__ __LINE__   // f 21 22
```

## Decisions made by the author of this document

- The conditional feature macros of C11 6.10.8.3 are not defined in this work. Which of
  `__STDC_NO_ATOMICS__`, `__STDC_NO_COMPLEX__`, `__STDC_NO_THREADS__` and `__STDC_NO_VLA__`
  subc defines is a decision about the language subset it compiles, for its owner.
- `__STDC_HOSTED__` is 1, and `__STDC_UTF_16__` and `__STDC_UTF_32__` are 1, as in Clang and
  GCC on Linux.
- `__LINE__` in a macro gives the line where the outermost invocation ends, as Clang does.
  GCC 13 gives the line of the macro name. C11 does not say.
- The end of an invocation costs 4 bytes per expansion line, in a vector of its own. The
  alternatives were: 8 bytes (a plain location in the per-line record); a sorted table of
  only the function-like expansions (8 bytes each and a binary search per lookup: smaller
  only when fewer than half of the expansions are function-like); and a table of only the
  invocations that end on another line or in another buffer, which needs fragile
  bookkeeping in the argument collector to decide which those are.
- `__FILE__` uses the place where the outermost invocation starts, and `__LINE__` the place
  where it ends, as Clang does. They differ only if a `#line` with a file name stands
  between the two, among the arguments of the invocation.
- The default date is January 1, 1970, a valid date as C11 requires. GCC gives
  `"??? ?? ????"` when it has no date.
- The date is given as numbers and formatted by the preprocessor, so that an embedder cannot
  supply a malformed string and no locale is involved.
- `SOURCE_DATE_EPOCH` is honoured by the driver, in UTC, with Clang's error for a bad value.
- All nine macros are made by the same mechanism (a text in scratch space). Clang and GCC
  make the four that change this way and define the five constants by preprocessing a
  `<built-in>` buffer of `#define` lines. A diagnostic at `__STDC_VERSION__` therefore has
  the note `expanded from here` at the text `201112L`, where Clang has
  `expanded from macro '__STDC_VERSION__'` at `<built-in>`.
- The notes above the `expanded from here` note of a predefined token carry no range; Clang
  underlines the predefined name in the macro body. A predefined name passed as a macro
  argument gets no note for the macro it is passed to; Clang adds one at the parameter. Both
  come from the existing rules for notes.
- `#define` and `#undef` of a reserved name warn every time (C11 6.10.8p2 is about the
  names), as decided when the names were reserved. Clang warns only while the name is still
  its builtin: not for a second `#undef`, nor for a `#define` after one.
- Replacing a predefined macro gives the builtin warning only, as Clang; GCC adds
  `redefined`, with a note at `<built-in>` for the five constants.
- `PP_setDateTime()` is allowed only before the first buffer, and checks the calendar.
- `__FILE__` spells every byte of the name so that the literal decodes back to it, with
  octal escapes for control characters. Clang cuts the name at a NUL and writes a carriage
  return as `\n`.
- In a spliced `#line` directive, `__LINE__` is the line the token is on and the directive
  numbers the line after its last line, as C11 says and GCC does. Clang numbers the lines
  after a spliced `#line` too high, by the number of splices (`#line \` / `7` makes the
  next line 8; with two splices, 9).
- After a line splice, `__LINE__` is the physical line its token is on (or, in a macro, the
  line of the token that ends the invocation), by the rule above. Clang gives the line
  before for a token that ends a macro invocation after a splice (with
  `#define X __LINE__` on line 1, `X \` / `X` on lines 2 and 3 gives `2 3` in subc and GCC
  and `2 2` in Clang), though not for `__LINE__` written directly.
- Line markers expand macros after their number, as Clang does; GCC expands the file name
  but not the flags.
- An error of macro expansion or a malformed token in `#line` makes the directive do
  nothing, without a second diagnostic. Clang goes on with the tokens that remain and
  usually reports a second error.
- The checks that subc's `#line` already makes stay: a line number of 0 or above 2147483647
  is an error (Clang accepts both silently), and a number with leading zeros is decimal
  without a warning (Clang warns that it is not octal).
- `extra tokens at end of line directive` becomes `extra tokens at end of #line directive`.
- The macro table starts with 256 slots instead of 32 (4 KiB per preprocessor): every
  identifier of the source is looked up in it, and with nine more records in a small table
  the lookups of identifiers that are not macros took measurably longer.
- A `#line` or a line marker among the arguments of a macro invocation expands macros in its
  operands like anywhere else (directives work among arguments as they do elsewhere; C11
  6.10.3p11 leaves it undefined). GCC does the same. Clang does not expand macros in a
  directive while it collects arguments, and reports `#line N` there as an error. In
  `#line __LINE__` among arguments, `__LINE__` is the directive's own line; GCC agrees,
  except when the name of the invocation itself comes from a macro expansion
  (`#define CALL F` / `CALL(`), where it gives the line of that name.
- A directive that contains a comment spanning lines numbers the line after its last line,
  like a spliced one (GCC agrees; Clang numbers it higher).
- In `-E` output, a token of the source that follows a macro invocation spread over several
  lines is printed on its own source line (the `;` after `ASSERT(` ... `)`), where
  `clang -E -P` keeps it on the line of the expansion. This is the existing layout of the
  driver's `-E` and was not changed.
