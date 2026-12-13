# Preprocessor: conditional inclusion

Status: design. Written without a design conversation, at the owner's request; the decisions
are listed at the end.

## Intent

`#if`, `#ifdef`, `#ifndef`, `#elif`, `#else` and `#endif` (C11 6.10.1) are "invalid
preprocessing directive" today. This work implements them, with the `defined` operator and the
evaluation of `#if` expressions.

## Goals

- The six directives, with nesting, as C11 6.10.1 describes them.
- `#if` and `#elif` expressions: macro expansion of the directive, `defined`, integer and
  character constants, all the operators of a constant expression, evaluated in
  `intmax_t`/`uintmax_t` (64 bits).
- Skipped groups tolerate text that would not lex cleanly.
- Diagnostics located at the offending token, with the macro-expansion notes when the token
  comes from a macro. Wording and behaviour follow Clang where C11 leaves a choice.

## Non-goals

- `#include`, `#pragma`, the predefined macros and `__has_include`: later work. `#include` and
  `#pragma` stay "invalid preprocessing directive" (and are ignored in a skipped group).
- Wide and Unicode character constants (`L'a'`, `u'a'`, `U'a'`) in `#if`. They are standard
  C11, and support for them is deferred with the rest of the wide and Unicode literals: the
  lexer knows `L'a'` as one token but the literal parser rejects it, and `u` and `U` prefixes
  are not lexed yet. `L'a'` in a `#if` is that parser's error.
- Expanding the operands of `#line`: the next piece of work reuses the mechanism built here.

## Design

### The directives

The preprocessor keeps a stack of the conditionals that are open. Each entry has the location
of the directive name that opened it (`if`, `ifdef` or `ifndef`), whether one of its groups
has been taken, whether its `#else` has been seen, and whether the whole conditional is nested
in a skipped group (then none of its groups may be taken).

- `#if expression`: the expression is evaluated (below). Not zero: the group is processed.
  Zero, or an error in the expression: the group is skipped.
- `#ifdef name`, `#ifndef name`: as `#if defined name` and `#if !defined name`.
  - No name: error `macro name missing` at the end of the directive. Not an identifier: error
    `macro name must be an identifier` at the token. In both cases the group is skipped, as
    for a false condition.
  - Tokens after the name: warning `extra tokens at end of #ifdef directive` (or `#ifndef`),
    `WARN_EXTRA_TOKENS`, at the first of them.
  - Any identifier is accepted as the name, also `defined` and the reserved names.
    `__VA_ARGS__` gets the warning it gets everywhere outside a variadic macro (C11 6.10.3p5),
    here and in the expression of `#if`, also as the operand of `defined`; it is then looked
    up like any other name (a `#define __VA_ARGS__`, which gets the same warning, takes
    effect).
- `#elif expression`: if no group of the conditional has been taken, the expression is
  evaluated like that of `#if`. Otherwise its tokens are ignored: not expanded, not evaluated,
  not checked.
- `#else`: the group is processed if no group of the conditional has been taken. Tokens after
  it: warning `extra tokens at end of #else directive`.
- `#endif`: closes the conditional. Tokens after it: warning
  `extra tokens at end of #endif directive`.
- Errors of structure, all located at the directive name:
  - `#else without #if`, `#elif without #if`, `#endif without #if`: no conditional is open (in
    this buffer). The directive is ignored, and the rest of its line with it.
  - `#else after #else`, `#elif after #else`: the group that follows is skipped.
  - `unterminated conditional directive`: at the end of a buffer, one error for each
    conditional that was opened in it and is still open, the innermost first, located at the
    directive name that opened it. `PP_stop()` discards the open conditionals without
    reporting.
- A conditional belongs to the buffer it was opened in. (There is one buffer at a time until
  `#include` exists; the rule is stated so that `#include` does not have to change it.)

The directives work among the arguments of a macro invocation as they do elsewhere: the
preprocessor already executes directives there (C11 6.10.3p11 makes it undefined behaviour).

### Skipped groups

In a skipped group (C11 6.10.1p6):

- Lines are still lexed, so that comments, line splices and string literals keep their
  meaning: a `#endif` inside a comment or a string literal is not a directive.
- Malformed character constants and string literals are not reported
  (`PPLex_setQuietLiterals()`): an apostrophe in text that is not C must not be an error.
  The lexer's other diagnostics (an unterminated comment, a NUL character) are reported.
  The parts of a skipped group that are read as directives are not quiet: the expression of
  an `#elif` that is evaluated, and the rest of the line of an `#else` or `#endif` of a
  conditional that is not nested in a skipped group, report what they would report in a
  processed group.
- Only the conditional directives are looked at, and, except as said above, only as far as
  their name: `#if`, `#ifdef` and `#ifndef` open a nested conditional whose groups are all
  skipped; `#elif`, `#else` and `#endif` are matched against the stack. The names and expressions of the
  nested conditionals are not evaluated or checked; the `#elif` of the conditional whose
  group is being skipped is evaluated if none of its groups has been taken (above). The
  structure errors `#else after #else` and `#elif after #else` are
  still reported, also for a conditional nested in the skipped group. The extra-tokens
  warnings of `#else` and `#endif` are reported only for a conditional that is not itself
  nested in a skipped group.
- Every other directive, known or unknown, is ignored: `#define`, `#undef`, `#error`,
  `#line` and the invalid ones do nothing and report nothing.
- No token of a skipped group reaches the output.

### The expression

The expression of `#if` and `#elif` is evaluated as C11 6.10.1p4 says.

1. **Expansion.** The tokens of the directive are read through the normal macro expansion,
   with the end of the directive as the end of the input.
   - A function-like macro name that is the last token of the directive is not an invocation:
     its `(` cannot come from the next line.
   - An invocation whose `)` is not on the directive's line is the existing error
     `unterminated function-like macro invocation`.
   - Whatever the expression leaves on the expansion stack (after an error) is discarded at
     the end of the directive, and the rest of the line is skipped.
2. **`defined`.** When the evaluator meets the identifier `defined`, it reads the operand
   without macro expansion: `defined name` or `defined ( name )`. The value is 1 if the name
   is defined as a macro, 0 otherwise.
   - Errors: `macro name missing` where the name should be; `macro name must be an identifier`
     at a token that is not one; `missing ')' after 'defined'` at the token where the `)`
     should be, with the note `to match this '('` at the `(`.
   - If the `defined` token comes out of a macro expansion, the behaviour is undefined in C11.
     It is evaluated the same way, with the warning
     `macro expansion producing 'defined' has undefined behavior`
     (`WARN_EXPANSION_TO_DEFINED`) at the token, reported once the operand has been read
     without an error.
3. **Identifiers.** Every identifier that remains, keywords included, is 0. If it is directly
   followed by `(` (after optional white space), the error is
   `function-like macro 'NAME' is not defined`, at the identifier.
4. **Constants.**
   - A pp-number must be an integer constant (`ParseHostInt_parse()`, with its diagnostics
     for a malformed or too large one). A floating constant is the error
     `floating point literal in preprocessor expression`; so is every other pp-number with a
     `.` or an exponent, malformed ones included (`1.2.3`, `1e`).
   - An integer constant is unsigned if it has a `u` suffix, or if its value does not fit
     `intmax_t`. In the second case a decimal constant without `u` gets the warning
     `integer literal is too large to be represented in a signed integer type, interpreting as unsigned`
     (`WARN_IMPLICITLY_UNSIGNED_LITERAL`); an octal or hexadecimal one is unsigned without a
     warning, as its C type would be.
   - In an unevaluated operand (below) the value of a constant does not matter: one that is
     too large for any type is accepted without a diagnostic, and the implicitly-unsigned
     warning is not given. A malformed constant (a bad digit or suffix) is an error there
     too. `ParseHostInt` gets a variant that reports everything except a value that is too
     large, for this.
   - A character constant has the value C gives it, as an `int` (signed in the expression).
     Its bytes come from `ParseString_parseLiteral()`, with that parser's diagnostics (an
     unknown escape sequence is an error there). `L'a'` is that parser's error for wide
     literals.
     - Each character of the constant must be one byte. A character that takes more (a
       multi-byte UTF-8 character in the source, or a universal character name such as
       `\u00e9`) is the error `character too large for enclosing character literal type`, as
       in Clang. It is detected by counting: the constant has more decoded bytes than it has
       characters, where an escape sequence and a multi-byte source character each count as
       one character.
     - One character: its value as a `char`, and `char` is signed, so `'\377'` is -1.
     - Several characters: the bytes taken as the digits of a base-256 number, most
       significant first, truncated to its last 32 bits and taken as an `int`: `'ab'` is
       24930. Two or three characters get the warning `multi-character character constant`
       (`WARN_MULTICHAR`); exactly four get none (the four-character-code idiom, as in
       Clang); five or more get that warning and
       `character constant too long for its type` (`WARN_MULTICHAR` too).
     - These warnings are about the form of the constant and are given in an unevaluated
       operand too.
   - A token that the lexer has already reported as malformed (an empty or unterminated
     character constant) makes the expression invalid without a second diagnostic, wherever
     it comes from (the directive's line or the replacement list of a macro) and also when
     macro expansion reads it and drops it (an argument the macro does not use).
   - Where a value is expected: the end of the directive or a `)` is
     `expected value in expression`, at that token; any other token that cannot start a value
     is `invalid token at start of a preprocessor expression`.
5. **Operators.** Unary `+ - ~ !`; binary `* / %`, `+ -`, `<< >>`, `< > <= >=`, `== !=`, `&`,
   `^`, `|`, `&&`, `||`; `? :`; parentheses; with C's precedence and associativity. The comma
   operator is accepted where Clang accepts it: inside parentheses and in the middle operand
   of `? :`. Its left operand is evaluated and discarded. At the top level of the expression
   a comma is an error.
   - Nesting is limited: every level of parentheses, every unary operator and each arm of a
     `? :` counts towards a depth of at most 256; beyond it the error is
     `expression nested too deeply` at the token that exceeds it. (C11 5.2.4.1 asks for 63
     levels of parentheses.) A chain of binary operators of any length is not nesting, and
     the evaluator does not recurse for it: the recursion of the evaluator is bounded by the
     256 levels.
   - `expected ')' in preprocessor expression` at the token where the `)` should be, with the
     note `to match this '('`.
   - `expected ':'` at the token where the `:` should be, with the note `to match this '?'`.
   - After a complete expression: a `)`, `:` or `,` is
     `expected end of line in preprocessor expression`; any other token is
     `token is not a valid binary operator in a preprocessor subexpression`.
6. **Arithmetic.** Every operand is 64 bits wide, signed (`intmax_t`) or unsigned
   (`uintmax_t`).
   - The usual arithmetic conversions: for `* / % + - < > <= >= == != & ^ |` and for the
     second and third operands of `?:`, if one operand is unsigned the other is converted to
     unsigned. Shifts take the type of their left operand. `! && || < > <= >= == !=` and
     `defined` give a signed 0 or 1.
   - When a negative operand is converted to unsigned for a binary operator (not for `?:`):
     warning `left side of operator converted from negative value to unsigned: A to B` (or
     `right side`), where A and B are the two values in decimal (`WARN_PP_SIGN_CONVERSION`),
     at the operator.
   - Signed overflow of `+`, `-`, `*`, unary `-` and `<<`, and `INTMAX_MIN / -1`: warning
     `integer overflow in preprocessor expression` (`WARN_PP_OVERFLOW`) at the operator; the
     result wraps (the division gives `INTMAX_MIN`). `INTMAX_MIN % -1` is 0 without a
     warning. Unsigned arithmetic wraps silently.
   - Division and remainder by zero: errors `division by zero in preprocessor expression` and
     `remainder by zero in preprocessor expression` at the operator. The expression is then
     invalid.
   - Shifts: the count is the right operand taken as an unsigned 64-bit number (so a negative
     count is a huge one). The overflow warning of a shift follows Clang, except for `>>`
     with a count of 2^32 or more (see the decisions):
     - `<<` with a count of 64 or more: the result is 0, with the warning.
     - `<<` of an unsigned operand: the warning if a 1 bit is shifted out. (This is the one
       unsigned operation that warns.)
     - `<<` of a signed operand: the warning if the mathematical result, the operand times 2
       to the count, does not fit `intmax_t`. So `1 << 63` and `-2 << 63` warn, `1 << 62`,
       `-1 << 1` and `-1 << 63` do not. The result is the shifted bit pattern.
     - `>>` with a count of 64 or more: the warning, and the shift is by 63. `>>` of a
       negative signed operand is an arithmetic shift.
   - Division truncates toward zero, and the remainder has the sign of the dividend.
7. **Unevaluated operands.** The right operand of `&&` when the left is zero, of `||` when
   the left is not zero, and the arm of `?:` that is not selected are parsed and
   macro-expanded like the others, and their syntax errors are reported. The diagnostics
   about values are not: division and remainder by zero, overflow, sign conversion. A
   division by zero there does not make the expression invalid.
8. **Result.** The condition is true if the value is not zero. An expression with an error is
   false. An error reported while the tokens of the directive are read counts too: an error
   of macro expansion (an unterminated invocation, a wrong number of arguments, arguments
   nested too deeply, an invalid paste, an expansion that is too large), or a malformed token
   that macro expansion read, whether or not it reached the evaluator. The preprocessor
   counts both kinds while the directive is read, and the evaluator compares the counts
   before and after. Warnings do not count, also when they are promoted to errors.

All the arithmetic is done on unsigned 64-bit integers, so that the compiler itself never
executes a signed overflow or an out-of-range shift.

### Where the code goes

- `src/PPCond.c`: the conditional directives, the stack and the skipping.
- `src/PPExpr.c`: the expression evaluator.
- `src/PPDirective.c` keeps `#define`, `#undef`, `#line`, `#error` and the dispatcher.
- Reading the rest of a directive through macro expansion is a mode of the preprocessor's
  token source: while it is on, the end of the line is the end of the input and the directive
  logic at the start of a line is off. It is general, so that `#line` and `#include` can use
  it later.

### Costs

- A file without conditionals pays nothing: the stack is empty and no line is skipped.
- Skipped lines are lexed like others (identifiers are interned); nothing is expanded or
  written.

## Testing

- Unit tests of the evaluator through the preprocessor, one `#if` per case with a marker
  line in each branch, checking the branch taken and the exact diagnostics:
  - every operator, with precedence and associativity (`2 + 3 * 4`, `10 - 4 - 3`,
    `1 ? 2 : 0 ? 3 : 4`, `-2 * -3`, `!0 == 1`, `~0 == -1`, `1 << 2 + 1`, `7 & 3 == 3`);
  - signed and unsigned arithmetic at the limits; each overflow, shift and conversion rule of
    "Arithmetic", with its warning and its wrapped result; division truncating toward zero;
  - division and remainder by zero, evaluated and in each kind of unevaluated operand;
  - integer constants in each radix and with each suffix; a constant that needs unsigned,
    decimal (warning) and hexadecimal (none); a floating constant; a malformed number;
  - character constants: plain, escapes, `'\377'` negative, several characters, a bad escape,
    `L'a'`;
  - identifiers: undefined (0), a keyword, `true`, followed by `(`;
  - `defined` in both forms, of a defined and an undefined name, of a function-like macro,
    of the macro being defined later; its three errors; `defined` produced by a macro;
  - macro expansion in the expression: object-like and function-like macros, an empty
    macro, a function-like name at the end of the line, an unterminated invocation, a macro
    that expands to another conditional operator;
  - each syntax error of "Operators" and "Constants", with location and note.
- Unit tests of the directives: each of the six, nesting three deep, `#elif` chains (first
  true wins, the rest are not evaluated), `#else` and `#endif` extra tokens, each structure
  error, the unterminated conditional (one and two open, innermost first), an erroneous
  `#if` followed by `#elif` and `#else`, `#ifdef`/`#ifndef` errors and extra tokens.
- Unit tests of skipped groups: malformed literals, an unterminated comment (reported), a
  `#endif` inside a comment and inside a string literal, nested conditionals with garbage
  expressions, `#define`/`#undef`/`#error`/unknown directives ignored, a skipped `#elif` with
  a garbage expression after a taken group, spliced directive lines, a conditional among the
  arguments of a macro invocation (opened and closed inside it).
- FileCheck tests: `-E` output of a file with conditionals (the lines printed and the line
  markers), and the rendered form of a diagnostic in an expression that comes from a macro
  (first line at the use, note at the definition).
- The existing tests pass; the full matrix (gcc and clang, Debug and Release, sanitizers).

## Decisions made by the author of this document

- Diagnostic wording, severities and locations follow Clang 18, checked by running it.
- `char` is signed in character constants, as on x86-64 Linux. There is no target
  description yet to ask.
- The value of a character constant with several characters follows GCC and Clang.
- The comma operator is accepted inside parentheses and in the middle of `? :`, silently, as
  Clang and GCC do by default. C11 6.6p3 allows it only in an unevaluated subexpression.
- An expression that ends with a stray `)`, `:` or `,` is an error and false. Clang reports
  the same error but still uses the value computed so far.
- Character constants of exactly four characters get no warning, as in Clang. A character
  that needs more than one byte is an error, as in Clang; GCC makes it a multi-character
  constant.
- An unknown escape sequence in a character constant is an error (the literal parser's), and
  the condition is then false. Clang warns and uses the character.
- Binary integer constants (`0b10`), a Clang and GCC extension, are not accepted: they are
  not C11.
- A macro invocation with the wrong number of arguments, or any other error while the
  directive's tokens are read, makes the condition false. Clang reports the error and goes on
  with the tokens that remain.
- The limit of 256 on the nesting of an expression.
- `>>` with a count of 64 or more always warns and shifts by 63. Clang 18 truncates the count
  of `>>` to 32 bits first, so `7 >> 4294967296` is 7 there, without a warning.
- The extra-tokens warning of `#else` and `#endif` is given for every conditional that is not
  nested in a skipped group, also for an `#else` met while skipping because an earlier group
  was taken (as GCC; Clang is silent there), and after the error `#else after #else` (as GCC;
  Clang gives only the error there).
- `__VA_ARGS__` outside a variadic macro is diagnosed in `#ifdef`, `#ifndef` and `#if` as
  everywhere else, by default. Clang gives this warning only with `-pedantic`.
- `1 ? (2 : 3)` is `expected ')' in preprocessor expression`; Clang says
  `':' without preceding '?'`.
- A pp-number that is not an integer constant is reported as a floating literal even when
  it is malformed (`1.2.3`); Clang reports the malformation. The parser of floating constants
  is not consulted: its other diagnostics (a value too large for its type) do not belong in
  an `#if`.
- A malformed token makes the condition false also when it comes from a macro's replacement
  list and is dropped by the expansion (`#define X F('')` with `F` ignoring its argument).
  Clang takes the group.
- In a skipped group an unterminated comment is reported; Clang reports only the
  unterminated conditional.
- `#else`, `#elif` or `#endif` without an open conditional reports that error only; Clang
  also warns about extra tokens on such a line.
- `function-like macro 'NAME' is not defined` for an identifier followed by `(`, as Clang
  reports, instead of the generic "not a valid binary operator".
- `defined` produced by a macro expansion is evaluated, with a warning, as Clang does.
- In skipped groups the lexer still reports an unterminated comment and NUL characters; only
  malformed literals are silent.
- `#ifdef` and `#ifndef` accept any identifier, also `defined`, without a diagnostic.
- An expression with an error makes the condition false, and a following `#elif` or `#else`
  is then considered, as in Clang.
- The warnings of the evaluator have their own warning IDs: `WARN_PP_OVERFLOW`,
  `WARN_PP_SIGN_CONVERSION`, `WARN_IMPLICITLY_UNSIGNED_LITERAL`, `WARN_MULTICHAR`,
  `WARN_EXPANSION_TO_DEFINED`.
