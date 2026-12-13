# Preprocessor: `#undef`, `#error` and reserved macro names

Status: design. Written without a design conversation, at the owner's request; the decisions
are listed at the end.

## Intent

The preprocessor knows `#define`, `#line` and line markers. Every other directive is
"invalid preprocessing directive". This work adds the two small directives that need nothing
else, `#undef` and `#error`, and the rule of C11 6.10.8p2 that some names may not be defined
or undefined as macros.

## Goals

- `#undef` (C11 6.10.3.5) and `#error` (C11 6.10.5).
- Diagnose `#define` and `#undef` of `defined` and of the predefined macro names
  (C11 6.10.8p2).
- The white space diagnostic of `#define` stops citing C99.
- Where the standard leaves a choice, behave like Clang.

## Non-goals

- The other directives (`#if` family, `#include`, `#pragma`): later work. They stay "invalid
  preprocessing directive".
- Defining the predefined macros. This work only reserves their names.
- A driver option `-U`.
- `_Pragma` as a reserved name: it belongs with `#pragma`.

## Design

### `#undef`

`# undef identifier new-line` removes the definition of the macro. If the name is not defined
as a macro, nothing happens and nothing is reported (6.10.3.5p2).

- No name: error `macro name missing`, at the end of the directive (the new-line).
- Something that is not an identifier: error `macro name must be an identifier` at that token,
  the message `#define` already uses. The rest of the line is skipped.
- Tokens after the name: warning `extra tokens at end of #undef directive`
  (`WARN_EXTRA_TOKENS`) at the first of them. The macro is still undefined.
- `#undef __VA_ARGS__` gets the warning that `#define __VA_ARGS__` already gets.

A directive can run while an invocation is being collected: C11 6.10.3p11 makes a directive
among the arguments of a function-like macro undefined behaviour, and the preprocessor
executes it. `#undef` of the macro being invoked must therefore be safe:

- The invocation in progress finishes with the definition it started with. (It already works
  on a copy of the definition, so that a redefinition among the arguments is safe.)
- The record of an undefined macro is not freed and not reused before `PP_done()`. The
  expansion that is pushed after the arguments marks that record as disabled and enables it
  again later; with a reused record that would hit another macro. The cost is what the
  undefined macro held: its record, its replacement list and its parameter names stay
  allocated (about 200 bytes for a macro with a two-token body).
- A `#define` that changes an existing definition gets a new record in the same way, and the
  old one is kept. Before, the new definition overwrote the record in place, so an expansion
  of the old definition that was still in progress disabled the new one: with
  `#define F(x) F(x)`, the lines `F(1`, `#define F(x) <x>`, `) F(2)` gave `F(1) <2>`, while
  the same lines with `#undef F` before the `#define` gave `<1> <2>`. Both now give
  `<1> <2>`, as in Clang. A `#define` that repeats the existing definition keeps the record;
  only the location recorded for the definition moves to the latest one, as before.

### `#error`

`# error pp-tokens(opt) new-line` reports an error whose message is the preprocessing tokens
of the directive (C11 6.10.5).

- The message is the spelling of each token after `error`, in order, with one space between
  two tokens wherever white space or a comment separated them in the source, and nothing where
  they were adjacent. `#error   spaced   out   /* c */ text` gives `spaced out text`, and
  `#error a+b  -  c` gives `a+b - c`. The message may be empty.
- Comments are comments (translation phase 3 comes before directives): a `/*` comment that
  continues on the following lines is skipped as a whole, and the directive ends at the first
  new-line after it. `#error before /* comment` followed by `*/ after` gives `before after`.
- Malformed character constants and string literals in the directive are not reported. C11
  6.4p3 makes an unmatched `'` or `"` undefined behaviour; here it becomes a token that runs
  to the end of the line, as it does everywhere, but silently: `#error this is "an error 'x`
  gives `this is "an error 'x` and nothing else. (English text in a `#error` often has an
  apostrophe.) The same goes for an empty character constant and an unterminated escape
  sequence. In a file with CR LF line endings the carriage return is not part of such a
  token: the lexer ends an unterminated literal before the CR of a CR LF line ending, in
  `#error` and everywhere else. (A lone CR at the end of the last line of a spliced group is
  not a line ending and stays in the token.) The lexer's other diagnostics are reported as
  usual: an unterminated comment, and the warning about a NUL character.
- Macros are not expanded. Lines spliced with a backslash are joined first, as everywhere
  (translation phase 2).
- A NUL character between tokens is white space, as everywhere, with the usual warning. One
  inside a token (a string literal can hold one) is written to the message as a space,
  because a message is a C string. Other control characters inside a token are copied as they
  are.
- The error is located at the `error` identifier. It is an ordinary error: it is counted, and
  preprocessing continues with the next line. Among the arguments of a macro invocation it is
  reported and the collection of the arguments goes on.

GCC builds the message the same way (and prefixes it with `#error`). Clang prints the rest of
the physical line as written instead: it keeps the spacing and the text of comments, and does
not treat a `/*` in the line as the start of a comment that continues. This design follows
C11's tokenization, which is the owner's first priority, and so differs from Clang here.

### Reserved names

C11 6.10.8p2: none of the predefined macro names, nor the identifier `defined`, shall be the
subject of a `#define` or `#undef`. The rule is not a constraint, so breaking it is undefined
behaviour and no diagnostic is required; the diagnostics below are this compiler's policy.

- `defined`: error `'defined' cannot be used as a macro name` at the name, for `#define` and
  `#undef`. The directive does nothing else and the rest of the line is skipped.
- A predefined macro name: warning `redefining builtin macro` for `#define` and
  `undefining builtin macro` for `#undef`, at the name, with the new warning ID
  `WARN_BUILTIN_MACRO_REDEFINED`. The directive then takes effect as usual.
- The predefined macro names are those of C11 6.10.8.1 to 6.10.8.3: `__DATE__`, `__FILE__`,
  `__LINE__`, `__STDC__`, `__STDC_HOSTED__`, `__STDC_VERSION__`, `__TIME__`,
  `__STDC_ISO_10646__`, `__STDC_MB_MIGHT_NEQ_WC__`, `__STDC_UTF_16__`, `__STDC_UTF_32__`,
  `__STDC_ANALYZABLE__`, `__STDC_IEC_559__`, `__STDC_IEC_559_COMPLEX__`, `__STDC_LIB_EXT1__`,
  `__STDC_NO_ATOMICS__`, `__STDC_NO_COMPLEX__`, `__STDC_NO_THREADS__`, `__STDC_NO_VLA__`.
- A `-D` option of the driver goes through `#define`, so it gets the same diagnostics.

The wording and the severities are Clang's. The policy is not quite Clang's:

- Clang warns only for the names it predefines, and only while the builtin definition is
  still in place: after `#define __STDC__ 2`, its `#undef __STDC__` gets no warning. Here all
  19 spellings are reserved, on every `#define` and `#undef`, whether or not subc defines the
  macro and whatever was done to it before. That is simpler and does not depend on state.
- Clang does not warn about `#define __VA_ARGS__` or `#undef __VA_ARGS__`. The existing
  warning of this preprocessor stays.

### The white space diagnostic

`ISO C99 requires whitespace after the macro name` becomes
`ISO C requires whitespace after the macro name`, the form the other "ISO C requires"
diagnostic of the preprocessor already has. The rule is C11 6.10.3p3. (Clang's message still
says C99.)

## Testing

- Preprocessor unit tests, each with the exact diagnostics (kind, line, column, message) and
  the output tokens:
  - `#undef`: a defined object-like and function-like macro (the name is an ordinary
    identifier afterwards); a name that is not defined; no name; a number; extra tokens;
    `__VA_ARGS__`; define, undefine and define again with a different body (no redefinition
    warning); `#undef` of the macro among the arguments of its own invocation, and the same
    followed by a new `#define` of the name, run in the sanitizer build.
  - `#error`: odd spacing and adjacent tokens; a comment in the line and one that continues
    on the next line; unmatched quotes (no lexer diagnostic); an unterminated comment (still
    reported); a macro name (not expanded); an
    empty message; a spliced line, also as the last line of a buffer without a new-line; CR
    LF; a NUL character between tokens and one inside a string literal; among the arguments
    of a macro invocation; the lines after
    it are preprocessed normally and the lexer reports again.
  - Redefinition among the arguments of the macro's own invocation, with and without a
    `#undef` before it; a `#define` that repeats the definition.
  - An unterminated literal at the end of a CR LF line: the token and the `#error` message
    without the CR, and the lexer's own diagnostic for such a literal outside `#error`.
  - `#undef` and the record of the macro: the cases where reusing the record would show (the
    old expansion rescans to the same name, or to another macro defined after the `#undef`),
    and `PP_stop()` while an expansion of the undefined macro is in progress.
  - Reserved names: `#define` and `#undef` of `defined`; `#define` and `#undef` of a predefined
    name (the warning, and the definition taking effect); every name of the list is reserved
    and a name that only looks similar (`__STDC_FOO__`) is not; the warning disabled and
    promoted to an error through its warning ID.
  - The reworded white space diagnostic.
- FileCheck tests of the rendered output: `#error` (message, source line, marker), `#undef`
  errors, the reserved names, and a `-D` option with a reserved name.
- The existing tests pass; the full matrix (gcc and clang, Debug and Release, sanitizers).

## Decisions made by the author of this document

- The wording, severities and locations of the diagnostics follow Clang, with the differences
  listed under "Reserved names".
- The message of `#error` is built from the tokens of the directive, as C11 describes and GCC
  does, not from the raw line as Clang does. So spacing is normalized, a comment is not part
  of the message, and a comment may continue the directive onto following lines.
- All 19 names of C11 6.10.8.1 to 6.10.8.3 are reserved, on every occurrence.
- Redefining or undefining a predefined name is a warning and takes effect.
- `#error` does not stop preprocessing.
- The record of an undefined macro, and of a definition that is replaced, is kept until
  `PP_done()`.
- An unterminated literal no longer includes the CR of a CR LF line ending.
- The white space diagnostic says "ISO C", not "ISO C11".
