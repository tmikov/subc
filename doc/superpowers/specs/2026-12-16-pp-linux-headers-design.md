# Preprocessor: the system headers of Linux, stage 2 of `#include`

Status: design, agreed with the owner in conversation on 2026-12-16. The decisions the owner
made and the ones the author made alone are listed at the end.

## Intent

Stage 1 gave subc the whole mechanism of `#include` and tested it on header trees constructed
for it. Stage 2 makes `subc -E` read the system headers that exist on a Linux machine, with no
options: `#include <stdio.h>` has to work.

In this stage subc presents itself as a plain C11 compiler. It defines the macros that describe
the target, and it does not define `__GNUC__`. The headers of glibc and of the Linux kernel then
remove most of their own uses of compiler extensions, so their output is close to plain C11.
Close, not equal: a few of glibc's fallbacks for an unknown compiler are not C11 either (the
list found at the end of the stage is in the tracker, dz 01a25896-9379), so Clang compiles the
output of ordinary programs and GCC stops at glibc's `typedef float _Float32;`. This is a
step that is useful on its own and small enough to test completely. Two stages follow, each
with its own design: stage 3 adds GCC compatibility (`__GNUC__` and what it implies), which the
owner considers necessary because it is a de facto standard, and stage 4 adds macOS, tested on
a remote Mac.

## What was measured

All measurements were made on 2026-12-16 on x86-64 Ubuntu 24.04 (glibc 2.39, GCC 13.3, Clang
18.1) with subc at commit `41ebf34`.

- With GCC's predefined macros given as a header and GCC's own header directory, `subc -E`
  already produces the same tokens as `gcc -E` for the 12 headers compared (`stdio.h`,
  `stdlib.h`, `string.h`, `math.h`, `unistd.h`, `pthread.h`, `signal.h`, `wchar.h`, `tgmath.h`,
  `stdatomic.h`, `complex.h`, `float.h`). The mechanism of stage 1 holds.
- Without any target macro, glibc takes its 32-bit path and stops at `gnu/stubs-32.h`.
- Sweep of 1,062 headers (`/usr/include/*.h`, `sys/`, `net/`, `netinet/`, `arpa/`, `linux/`,
  and `sys/`, `bits/`, `asm/` of the multiarch directory), each included alone after GCC's
  predefined macros without the `__GNUC__` family, compared with
  `gcc -std=gnu11 -undef -nostdinc -E` on the same input and directories:

  | Result | Headers |
  |---|---|
  | GCC itself fails (the header needs another one first, or is not C) | 159 |
  | subc's tokens equal GCC's | 407 |
  | subc fails | 495 |
  | Tokens differ (`stdbit.h`: GCC answers `__has_builtin` even under `-undef`) | 1 |

  The 495 failures have four causes: a named variadic parameter (`MEMBERS...`, 440 headers, 439
  of them through `linux/stddef.h`), `#include_next` (44), `#pragma` (10) and `#warning` (1).
- The Linux headers contain 222 uses of the GNU comma rule (`, ## args)`) in macro definitions.
  subc reports "pasting formed ',1', an invalid preprocessing token" when such a macro is
  invoked with variable arguments.
- Of GCC's 380 predefined macros, 54 are enough: with only the architecture, the OS, the data
  model and the macros that describe the integer types, GCC's output for the 903 usable headers
  is the same as with all of them, except that the kernel's typedefs `__s128` and `__u128`
  disappear when `__SIZEOF_INT128__` is not defined. They need `__int128`, so a plain compiler
  wants them gone.
- glibc has no file for eight standard headers: `stddef.h`, `stdarg.h`, `float.h`, `stdbool.h`,
  `stdalign.h`, `stdnoreturn.h`, `iso646.h` and `stdatomic.h`. It expects the compiler to
  provide them: `stdio.h` includes `<stddef.h>` and `<stdarg.h>`.

## Goals

- `subc -E file.c` on Linux finds the system's headers and subc's own with no options.
- For every header that GCC and Clang can preprocess alone in the same configuration (no
  `__GNUC__`, subc's macros, subc's directories), subc produces the same tokens. The exceptions
  are listed by name with their reason.
- The target is data chosen at run time, so every target is testable on any machine. Stage 2
  describes x86-64 Linux and AArch64 Linux.
- The preprocessor gains what the headers need and nothing that only makes sense with
  `__GNUC__`: named variadic parameters with the comma rule, `#warning`, `#include_next`, and
  all of C11's pragma handling (`#pragma`, `_Pragma`), with `#pragma once`.
- `c99core` still never touches the file system or process-wide state. The description of the
  target is plain data that the embedder passes in.
- Where the standard leaves a choice, behave like Clang 18. The exceptions are named in the
  decisions at the end.
- No measurable slowdown: the existing benchmarks stay within 1% of their instruction counts.

## Non-goals

These belong to stage 3 (GCC compatibility) unless another place is named:

- `__GNUC__` and the macros and extensions it implies; using GCC's own headers (dz
  01a280c8-2574).
- `__has_include`, `__has_include_next`, `__has_attribute`, `__has_builtin`, `__has_feature`,
  `__COUNTER__`, `__INCLUDE_LEVEL__`, `__BASE_FILE__`, `__TIMESTAMP__`, `__VA_OPT__`. No header
  asked for them in the sweep.
- The pragmas `GCC system_header`, `GCC diagnostic`, `push_macro`, `pop_macro`, `GCC poison`,
  `GCC dependency`. They pass through like any unknown pragma.
- `#ident`, `#assert`, `#import`, `-include`, `-imacros`, the implicit `stdc-predef.h` of GCC,
  the environment variables `CPATH` and `C_INCLUDE_PATH`, `-M`, `-H`.
- Making the warning about a variadic macro invoked without variable arguments depend on a
  pedantic mode. It stays as it is.
- The meaning of any pragma for the compiler proper (`pack`, `STDC FP_CONTRACT`, ...). Stage 2
  delivers pragmas; nothing acts on them except `once`.
- `stdatomic.h` and the built-in functions behind `stdarg.h` and `offsetof`: they need the
  compiler proper.
- `tgmath.h`. glibc's ends in `#error "Unsupported compiler; you cannot use <tgmath.h>"`
  without `__GNUC__`, and one written with `_Generic` cannot be tested before subc compiles.
  In stage 2 the header is known not to work; stage 3 makes glibc's usable.
- macOS (stage 4), other C libraries than glibc, other architectures. musl is expected to work,
  since it needs less than glibc, but it is not tested.

## The parts

The work is cut into four commits, each built with the full pipeline and each leaving subc
working:

1. **The byte-order mark** (dz 01a27d49-61d0), a fix of its own.
2. **The preprocessor extensions**, each from end to end: the core, the search library's half
   of `#include_next`, and the `-E` printer's half of the pragmas. Tested on constructed input.
   The sweep script is written in this part, so that each part is measured with it.
3. **The target**: its description, its predefined macros, `--target`, `-undef`, `-U`, `-dM`.
4. **The headers**: subc's own headers, the default directories and their options. The sweep
   passes at the end of this part.

Nothing is pushed between the parts. If a later part finds a defect in an earlier one, the fix
is folded into the earlier part's commit.

## Part 1: the byte-order mark

A UTF-8 byte-order mark (the bytes EF BB BF) at the very start of a buffer is skipped by the
lexer, in the main file and in every included file. It produces no token and no white space,
so a header that starts with one can still be recognized as guarded. Columns keep counting
bytes from the start of the buffer, so a token right after the mark is at column 4 of line 1,
as in Clang (GCC reports column 1). The source line shown with a diagnostic leaves the mark
out, so the caret stays under the text. A byte-order mark anywhere else stays what it is today,
and so does one in text the preprocessor lexes again (the result of `##`).

## Part 2: the preprocessor extensions

### Named variadic parameters

`#define f(a, args...)` declares a variadic macro whose variable arguments are named `args`
instead of `__VA_ARGS__` (a GNU extension that Clang also accepts without a diagnostic).

- The name must be the last parameter: `#define z(args..., b)` is the error subc already
  reports when something other than `)` follows a plain `...`, "expected ')' after '...' in
  macro parameter list", at the comma. (Clang words it "missing ')' in macro parameter list".)
- The name must differ from the other parameters (the existing duplicate error).
- In the replacement list of such a macro, `__VA_ARGS__` is not the variable arguments. It is an
  ordinary identifier and gets the warning subc already has for `__VA_ARGS__` outside a variadic
  macro.
- `#` and `##` treat the named parameter as they treat `__VA_ARGS__`.
- Two definitions are the same only if both name the variable arguments the same way
  (`#define f(x...)` followed by `#define f(...)` is a redefinition).

### The comma rule

In the replacement list of a variadic macro, the sequence `,` `##` variable-arguments (written
`__VA_ARGS__` or by name) is not a paste:

- If the variable arguments are **omitted**, the comma is removed.
- Otherwise the comma stays and the variable arguments follow it, and no paste is attempted.

The variable arguments are omitted when the invocation has no argument for them at all. For a
macro with named parameters before the `...`, that means the invocation stops after the last
named one: `f(1)`. For a macro whose only parameter is the variable one, it means there is
nothing but white space between the parentheses: `g()`. An argument that is present and empty
(`f(1,)`), or whose tokens expand to nothing (`f(1, EMPTY)`), is not omitted.

GCC and Clang agree on all of these in their default mode (run on 2026-12-16):

```c
#define f(a, args...) k(a, ## args)
#define g(...) x(a, ## __VA_ARGS__)
#define m(a, ...) q(a , ## __VA_ARGS__ , z)
f(1) f(1,) f(1, EMPTY) f(1, 2) f(1, 2, 3)   // k(1) k(1,) k(1, ) k(1, 2) k(1, 2, 3)
g() g( ) g(EMPTY) g(1) g(,)                 // x(a) x(a) x(a,) x(a,1) x(a,,)
m(1) m(1,) m(1,2)                           // q(1 , z) q(1 , , z) q(1 ,2 , z)
```

Two details, both as in GCC and Clang:

- **The arguments after a kept comma are an operand of `##`**, so they are inserted without
  being macro-expanded first, and are expanded only when the result is rescanned. With the `f`
  above, `f(1, f(2))` gives `k(1, f(2))`.
- **The rule needs the variable arguments to end the paste.** When another `##` follows them
  (`#define h(a, args...) k(a, ## args ## _t)`), omitted arguments do not remove the comma: the
  comma is pasted with what follows, which is the usual error for an invalid paste (`h(1)`
  reports pasting `,` and `_t` in both compilers). With arguments present, subc follows Clang:
  the comma stays, and the last token of the arguments is pasted with what follows, so
  `h(1,x y)` gives `k(1,x y_t)` without a diagnostic. GCC prints the same tokens and reports an
  invalid paste of `,` and `x`.

A `##` after a comma that is followed by anything else, an ordinary parameter included, is an
ordinary paste. The plan fixes every such case against Clang's output, diagnostics and exit
status included.

### `#warning`

`#warning` followed by the rest of the line reports a warning whose text is that rest as
written, like `#error` does for an error. It is located at the directive name. In a system
header it is dropped like every warning, and in a skipped group it is ignored.

### `#include_next`

`#include_next` has the operand forms of `#include` and shares all of its rules. The
difference is where the search starts: after the place where the including file was found.

- **In the core.** The directive calls `find` with a new bit in `flags`,
  `PP_INCLUDE_FLAG_NEXT`. The including file's handle is already passed. In the top-level
  buffer the directive gets the warning "#include_next in primary source file; will search from
  start of include path" and is an ordinary `#include`, without the flag.
- **In the search library.** The record behind the including file's handle holds its place: the
  group and the position in the list. With the flag, the search covers the places after that
  one in the whole order (quote, angled, system, after): the rest of its group, then the later
  groups. This is the same for both forms of the operand, so `#include_next <x.h>` in a file
  found in the first `-iquote` directory finds `x.h` in the second one, as in GCC and Clang.
  With the flag, the lookup in the directory of the including file, which the quoted form
  otherwise starts with, is left out. If the including file has no place (it was found next to
  its own includer, or by an absolute name), the whole order is searched from its start. The
  same directory, and so the same file, can still be reached when it is also an entry of a
  list; nothing excludes a file by its identity. GCC does this for a file found next to its
  includer, and an ordinary `#include` for one found by an absolute name; Clang does an
  ordinary `#include` in both cases, which finds the same file again through its directory.
- An absolute name is looked up directly, as for `#include`.

### Pragmas

C11 has two ways to write a pragma: the directive `#pragma` (6.10.6) and the operator
`_Pragma("...")` (6.10.9). The preprocessor turns both into the same thing, a **pragma run** in
the token stream that `PP_next()` returns:

```
TOK_PRAGMA   token token ...   TOK_PRAGMA_END
```

- `TOK_PRAGMA` is located at the word `pragma` of the directive or at `_Pragma`.
- The tokens between are the preprocessing tokens of the pragma, **not macro-expanded**, with a
  `TOK_WHITESPACE` wherever white space separated two of them. There is none at the start or the
  end. An empty pragma is a run with no tokens.
- `TOK_PRAGMA_END` is empty and located at the end of the pragma. A directive's line produces
  no `TOK_EOL`; the run stands for the whole line.
- A consumer that does not care about pragmas skips from `TOK_PRAGMA` to `TOK_PRAGMA_END`.
  Later the compiler proper reads the pragmas it knows (`pack`, the `STDC` ones) from the run.

**`#pragma`.** The rest of the line becomes the run. In a skipped group the directive is
ignored, as today. Among the arguments of a macro invocation it is the error "embedding a
#pragma directive within macro arguments is not supported", and the line is dropped.

**`_Pragma`.** The operator is recognized on tokens as they leave the preprocessor, after macro
expansion, so `_Pragma` may come from a macro (`#define P _Pragma`), its operand may be made by
`#` (`#define DO(x) _Pragma(#x)`), and it may sit among the arguments of a macro, where it
takes effect at its place in the expansion's result. The preprocessor reads `(`, one string
literal and `)` from the expanded stream, skipping white space and new-lines. The string may
have an encoding prefix, which is dropped (the lexer makes one token only of the `L` prefix so
far; `u8`, `u` and `U` follow with the Unicode literals, and until then they are an identifier
before the string, which is the error below). A `_Pragma` that a macro of that name produces
from itself is painted like any such identifier, and is not the operator. Its contents are destringized (`\"` becomes `"` and
`\\` becomes `\`), written to a scratch buffer and lexed; those tokens are the run. Anything
else after `_Pragma`, the end of the input included, is the error "_Pragma takes a
parenthesized string literal" at `_Pragma`, and the tokens read so far are dropped. In the
operand of a directive (`#if`, `#include`, `#line`), `_Pragma` is an ordinary identifier and
nothing is executed.

Two points about places:

- **The operand may be in another file than `_Pragma`.** The end of an included file is not
  visible in the stream, so a header may end with `_Pragma` and its includer continue with
  `("once")`. The pragma takes effect where its `)` is read: `once` then applies to the
  includer. GCC and Clang do the same.
- **A run made by `_Pragma` is located at `_Pragma`.** `TOK_PRAGMA` and `TOK_PRAGMA_END` have the
  location of the `_Pragma` token. The tokens between are spelled in a scratch buffer, lexed
  quietly, except that a comment left open in the operand is reported at `_Pragma`. Nothing is
  reported at the tokens themselves in this stage: the preprocessor's own diagnostics about
  such a run (tokens after `once`, `once` in the main file) are located at `_Pragma`, so they
  render in the user's code and are dropped in a system header like any other. A location in
  such a scratch line does not resolve to the string literal. A consumer that wants to report
  an error inside a pragma's operands will need that, and it is left to the compiler proper,
  with the source manager.

**`#pragma once`.** A run whose first token is the identifier `once` is consumed by the
preprocessor and not delivered:

- In an included file, the file's identity is recorded in the table of entered files as "read
  once". A later `#include` whose `find` reports that identity does nothing, without a `load`.
  This is the same table and the same test that include guards use.
- In the top-level buffer it is the warning "#pragma once in main file" and has no other
  effect. The top-level buffer has no identity, so if it is included again from one of its own
  headers it is entered that one time, and its `#pragma once` then counts. Clang does the same.
- Tokens after `once` get the existing warning for extra tokens.
- `_Pragma("once")` is the same.

**In the `-E` output.** A pragma run is printed on a line of its own as `#pragma`, a space, and
the tokens with one space wherever the run has white space. If the output line already has
tokens, it is ended first. For the file and line the output is at, the whole run counts as
being at the location of its `TOK_PRAGMA`; the tokens in the scratch buffer change nothing.
Tokens that follow on the same source line start a new output line, brought to the right line
number by the mechanism the printer already has. This is the shape both compilers print:

```c
#define P(x) _Pragma(#x)
#pragma   pack(push,   N)     // #pragma pack(push, N)
P(omp for) int b;             // #pragma omp for
                              // # 3 "t.c"
                              //  int b;
```

A `#` made by a macro is normally kept on the previous output line, so that it cannot be
read back as a directive. Right after a pragma run there is no such line: in
`x _Pragma("p") HASH y`, with `HASH` defined as `#`, the `#` starts the output line after
`#pragma p`. There the printer puts a space before it, as GCC and Clang do. A reader of
preprocessed text takes only a `#` in the first column for a directive, so the guarantee
holds: no `#` token of the stream is ever in the first column, also not as the very first
token of the output.

**In compile mode** the driver skips pragma runs. With `--debug` their tokens are printed like
the others.

## Part 3: the target

### The description

A new module `Target` in `c99core` describes what the preprocessor, and later the compiler
proper, must know about the machine the code is for. It is plain constant data plus functions
without state:

- the architecture (x86-64, AArch64) and the operating system (Linux);
- the canonical name, `x86_64-linux-gnu` or `aarch64-linux-gnu`, which is also the name of the
  multiarch directory;
- whether plain `char` is signed (x86-64: yes, AArch64: no);
- the sizes of `short`, `int`, `long`, `long long`, pointers, `float`, `double` and
  `long double`;
- the types behind `size_t`, `ptrdiff_t`, `wchar_t`, `wint_t`, `intmax_t`, `uintmax_t`,
  `intptr_t`, `uintptr_t`, `char16_t`, `char32_t` and the exact-width integer types;
- the format of each floating type (`long double` is x87 extended on x86-64 and IEEE binary128
  on AArch64 Linux);
- the byte order.

Functions (the names are for the plan to settle):

- **Look up by name.** `x86_64-linux-gnu` and `aarch64-linux-gnu`, also with a vendor field
  (`x86_64-pc-linux-gnu`, `x86_64-unknown-linux-gnu`) and with `amd64` or `arm64` for the
  architecture. An unknown name is reported to the caller, which makes it an error of the
  command line.
- **The host.** The target for the machine subc itself was compiled for, decided at compile
  time by the macros of the compiler that builds subc. This reads no state of the process. If
  subc is built for a machine it has no description of, there is no host target (see "A host
  without a description" below).
- **Write the predefined macros** as `#define` lines into a text buffer.

### How the macros enter

The driver preprocesses the text of the predefined macros as a buffer named `<built-in>`,
before the `<command-line>` buffers of the `-D` and `-U` options, the way `-D` works today.
They are ordinary macros: redefining one is the usual warning with a note that points into
`<built-in>`, and `-dM` lists them. The preprocessor itself does not know them.

The one fact the preprocessor needs from the target is whether `char` is signed, for character
constants in `#if`. It gets the target through a setter that may be called only before the
first buffer; without a call it behaves as today (signed). When `char` is unsigned, a plain
character constant is an unsigned operand of `#if`, not only a non-negative one: on AArch64
`#if 'a' - 'b' < 0` is false in GCC and Clang, and in subc. A multi-character constant is
then unsigned too and keeps its 32-bit value, as in Clang; GCC keeps those signed. Wide and Unicode character
constants in `#if` stay the error they are today; they wait for the wide literals. glibc
evaluates one (`L'\0' - 1 > 0` in `bits/wchar.h`) only when `__WCHAR_MAX__` or `__WCHAR_MIN__`
is not defined, which is why subc defines both.

**A host without a description.** If subc is built for a machine it does not describe (macOS,
until stage 4) and no `--target` is given, it runs without a target, as it did before this
stage: `<built-in>` defines only `__subc__`, `char` is signed, and the only default directory
is subc's own. The test suite therefore stays green on such a host; a test that depends on a
target names it with `--target`.

### The predefined macros

For `x86_64-linux-gnu`. The values are spelled as Clang spells them (`2147483647`, `long
unsigned int`, `1.7976931348623157e+308`, `__DECIMAL_DIG__` as `__LDBL_DECIMAL_DIG__`), and the
plan takes them from `clang -dM -E` for each target. Clang does not define `__WCHAR_MIN__` and
`__FLT_EVAL_METHOD__` as ordinary macros; these two take GCC's values.

| Group | Macros |
|---|---|
| subc | `__subc__` 1 |
| Operating system | `__linux__`, `__linux`, `__gnu_linux__`, `__unix__`, `__unix`, `__ELF__`, each 1 |
| Architecture | `__x86_64__`, `__x86_64`, `__amd64__`, `__amd64`, each 1 |
| Data model | `__LP64__`, `_LP64`, each 1; `__CHAR_BIT__` 8 |
| Byte order | `__ORDER_LITTLE_ENDIAN__` 1234, `__ORDER_BIG_ENDIAN__` 4321, `__ORDER_PDP_ENDIAN__` 3412, `__BYTE_ORDER__` `__ORDER_LITTLE_ENDIAN__` |
| Sizes | `__SIZEOF_SHORT__`, `_INT__`, `_LONG__`, `_LONG_LONG__`, `_POINTER__`, `_FLOAT__`, `_DOUBLE__`, `_LONG_DOUBLE__`, `_SIZE_T__`, `_PTRDIFF_T__`, `_WCHAR_T__`, `_WINT_T__` |
| Types | `__SIZE_TYPE__`, `__PTRDIFF_TYPE__`, `__WCHAR_TYPE__`, `__WINT_TYPE__`, `__INTMAX_TYPE__`, `__UINTMAX_TYPE__`, `__INTPTR_TYPE__`, `__UINTPTR_TYPE__`, `__CHAR16_TYPE__`, `__CHAR32_TYPE__`, `__INT8_TYPE__` to `__INT64_TYPE__`, `__UINT8_TYPE__` to `__UINT64_TYPE__` |
| Limits | `__SCHAR_MAX__`, `__SHRT_MAX__`, `__INT_MAX__`, `__LONG_MAX__`, `__LONG_LONG_MAX__`, `__WCHAR_MAX__`, `__WCHAR_MIN__`, `__SIZE_MAX__`, `__PTRDIFF_MAX__`, `__INTMAX_MAX__`, `__UINTMAX_MAX__`, `__INTPTR_MAX__`, `__UINTPTR_MAX__`, `__INT8_MAX__` to `__INT64_MAX__`, `__UINT8_MAX__` to `__UINT64_MAX__` |
| Floating point | `__FLT_RADIX__`, `__FLT_EVAL_METHOD__`, `__DECIMAL_DIG__`, and for each of `FLT`, `DBL`, `LDBL`: `__X_MANT_DIG__`, `__X_DIG__`, `__X_DECIMAL_DIG__`, `__X_MIN_EXP__`, `__X_MAX_EXP__`, `__X_MIN_10_EXP__`, `__X_MAX_10_EXP__`, `__X_MIN__`, `__X_MAX__`, `__X_EPSILON__`, `__X_DENORM_MIN__`, `__X_HAS_DENORM__` |

`aarch64-linux-gnu` differs in the architecture macros (`__aarch64__`, `__AARCH64EL__`), in
`__CHAR_UNSIGNED__` (defined as 1), in `__WCHAR_TYPE__` (`unsigned int`) with its limits, and in
the `LDBL` values.

Deliberately not defined: `__GNUC__` and its family, `__SIZEOF_INT128__`, `__VERSION__`, the
names `linux` and `unix` (they are not reserved), and every macro that describes a code
generator (`__SSE2__`, `__OPTIMIZE__`, `__PIC__`, ...).

One macro is added to the ones the preprocessor defines by itself, next to `__STDC__`:
`__STDC_NO_ATOMICS__` is 1 (C11 6.10.8.3), because subc ships no `stdatomic.h` yet. Like the
other standard macros it stays under `-undef`.

### Driver options

- `--target=<name>` selects the target. The default is the host.
- `-undef` skips the `<built-in>` buffer: none of the target's macros and not `__subc__`. The
  macros the standard requires stay. The target itself still applies to everything else (the
  signedness of `char`, the default directories).
- `-U<name>` or `-U <name>` undefines a macro. The `-D` and `-U` options take effect in the
  order of the command line, after `<built-in>`.
- `-dM`, together with `-E`, prints instead of the preprocessed text one `#define` line for
  every macro that is defined when the input ends, sorted by name, in the form Clang prints:
  `#define NAME(a,b...) replacement`, the replacement with one space wherever the definition
  has white space. `__FILE__`, `__LINE__`, `__DATE__` and `__TIME__` are not listed while they
  are the predefined ones; one that the input has redefined is an ordinary macro and is listed.
  The preprocessor gets a function that enumerates its macros for this.

## Part 4: the headers

### subc's own headers

Seven files, written for this project, in `lib/include/` of the repository:

| Header | Contents |
|---|---|
| `stddef.h` | `size_t`, `ptrdiff_t`, `wchar_t` from the type macros; `max_align_t`; `NULL` as `((void *)0)`; `offsetof` as `__builtin_offsetof(type, member)` |
| `stdarg.h` | `va_list` as `__builtin_va_list`; `va_start`, `va_arg`, `va_end`, `va_copy` as `__builtin_va_start` and so on |
| `float.h` | every macro of C11 5.2.4.2.2 from the floating-point macros of the target; `FLT_ROUNDS` is the constant 1 |
| `stdbool.h`, `stdalign.h`, `stdnoreturn.h`, `iso646.h` | the keyword macros of C11 |

- They contain no `#if` on the architecture: everything that varies comes from the predefined
  macros.
- **`max_align_t`** is `typedef struct { long long __max_align_ll; long double __max_align_ld; }
  max_align_t;`. On both targets its size is 32 and its alignment 16, the same as GCC's and
  Clang's type.
- **`FLT_ROUNDS` is 1** (to nearest), a constant as in GCC's header. Clang's expands to a
  built-in function that asks for the current mode. `FLT_EVAL_METHOD` is
  `__FLT_EVAL_METHOD__`, the `*_HAS_SUBNORM` macros are the `__*_HAS_DENORM__` ones and the
  `*_TRUE_MIN` macros the `__*_DENORM_MIN__` ones.
- **The requests of glibc are honoured.** glibc asks for single definitions by defining a
  macro before the include: `__need_size_t`, `__need_ptrdiff_t`, `__need_wchar_t`,
  `__need_NULL` and `__need_wint_t` for `stddef.h`, and `__need___va_list` for `stdarg.h`, after
  which it uses the type `__gnuc_va_list`. Such an include defines only what was asked for,
  undefines the request, and can be followed or preceded by a full include and by further
  requests. Whenever `stdarg.h` defines `__gnuc_va_list` it also defines the macro
  `__GNUC_VA_LIST`: glibc's `err.h` replaces the type with `void *` when that macro is missing.
- The built-in names (`__builtin_va_list`, `__builtin_offsetof`, ...) are the ones GCC and Clang
  use. subc cannot compile them yet; in this stage they only have to come out of `-E`
  unchanged. Using the common names keeps what subc's own headers contribute acceptable to
  the other compilers.
- `stddef.h` and `float.h` need the target's macros. Without them (`-undef`, or a host subc has
  no description of) each stops with an `#error` that says so, where it would otherwise print
  a type or a value with the macro's name left in it.
- `limits.h`, `stdint.h` and `inttypes.h` come from glibc, which has complete versions for a
  compiler without `__GNUC__`. `tgmath.h` and `stdatomic.h` are the two standard headers that
  do not work in this stage (see the non-goals).

### The resource directory

subc finds its headers in `<resource directory>/include`. The resource directory is
`../lib/subc` relative to the directory of the executable, so an installation looks like:

```
bin/subc
lib/subc/include/stddef.h
```

- The build copies `lib/include/` to `lib/subc/include/` in the build tree, next to `src/`
  where the executable is, so the same rule works there. Install rules put both in place.
- On Linux the driver reads the path of the executable from `/proc/self/exe`. If that fails,
  it uses `argv[0]` when it contains a `/`. If neither gives a path, there is no resource
  directory.
- `-resource-dir <dir>` names the resource directory explicitly (Clang's option).
- If the directory found from `/proc/self/exe` has no `include` in it, the one found from
  `argv[0]` is tried (subc started through the dynamic loader). `-v` names an own directory
  that does not exist: `ignoring nonexistent directory "..."`, as GCC and Clang do.
- This is driver code. Neither library looks at the process.

### The default directories

A function in the `incsearch` library adds the default directories for a target to an
`IncludeSearch`, given the resource directory and the sysroot. For Linux, at the end of the
system group, after the `-isystem` directories, in this order:

1. `<resource directory>/include`
2. `<sysroot>/usr/local/include`
3. `<sysroot>/usr/<target name>/include`
4. `<sysroot>/usr/include/<target name>`
5. `<sysroot>/usr/include`

A directory that does not exist is dropped, and duplicates are removed, by the rules of stage
1. The list is subc's own policy, taken from Clang: on the machine measured Clang searches the
directories of this list that exist, in this order, for both targets. The native GCC agrees;
the AArch64 cross GCC leaves out `/usr/local/include`. The third is where Debian and Ubuntu
install the C library of another architecture (`/usr/aarch64-linux-gnu/include`); for the
host's own target it normally does not exist. As in both compilers, `/usr/include` is searched
even when the target is not the host's. Being in the library, the function is tested with the
in-memory file system for every target.

Options:

- `-nostdinc`: none of the five.
- `-nostdlibinc`: only the first (Clang's option).
- `--sysroot=<dir>` and `-isysroot <dir>` set the sysroot, which is empty by default. If both
  are given, `-isysroot` wins, as in GCC.
- `-v` prints the search list to stderr in the form GCC and Clang use (`#include <...> search
  starts here:` ... `End of search list.`), after duplicates and missing directories were
  removed. The sweep reads subc's directories from it.

### The sweep

`utils/sweep-system-headers.py` checks subc against the real headers of the machine it runs on.
It is not part of `ctest`, because its input is not in the repository.

- It takes the headers of the C library and of the kernel under the default directories (or
  under directories given to it): the files at the top of each directory and, recursively,
  those under `sys/`, `bits/`, `gnu/`, `net/`, `netinet/`, `arpa/`, `linux/`, `asm/` and
  `asm-generic/`. Headers that other packages install in subdirectories of their own are not
  swept. For each header it preprocesses a file that includes just that header.
- The reference is Clang, and GCC as a second opinion, run with `-undef -nostdinc`, subc's
  macros (taken from `subc -E -dM`) and subc's directories, in C11 mode with GNU extensions so
  that `__STRICT_ANSI__` is not defined.
- Each header ends in one of three results. **Same:** the reference and subc both succeed and
  their tokens are equal, comparing spellings and ignoring white space and line markers.
  **Different:** both succeed with different tokens, or subc fails where the reference
  succeeds. **Skipped:** the reference fails, which is normal for a header that needs another
  one first or is not C. A skipped header is not a pass.
- **A list of promised headers** in the repository names the ones that must be *same*: the
  C11 standard headers except `tgmath.h` and `stdatomic.h`, and the common POSIX ones
  (`unistd.h`, `fcntl.h`, `pthread.h`, `dirent.h`, `sys/types.h`, `sys/stat.h`, `sys/socket.h`,
  `sys/mman.h`, `sys/time.h`, `sys/wait.h`, `netinet/in.h`, `arpa/inet.h`, and the like; the
  plan fixes the list). A promised header that is skipped or different fails the sweep, so a
  wrong directory or a broken macro cannot hide as a skip.
- **A list of expected differences** names the headers that may be *different*, each with its
  reason (`stdbit.h`: the reference answers `__has_builtin`). The script fails on a difference
  that is not listed, and on a listed header that is *same* or *skipped*. A listed header that
  the search path does not have at all is reported and does not fail: it belongs to another
  version of the C library.
- A header on which subc is killed by a signal or runs out of time fails the sweep whatever
  the reference did, and so does a reference that runs out of time.
- It prints the three counts. They go into the commit message of part 4.
- The macros and the directories can also be given to it explicitly, so that parts 2 and 3
  are measured before subc has its own: part 2 with the macros and the header directory of the
  reference compiler, part 3 with subc's macros.
- It is run for x86-64 on the default directories and for AArch64 with
  `--target=aarch64-linux-gnu`, whose default directories include
  `/usr/aarch64-linux-gnu/include`.

Stage 2 is done when the sweep passes for both targets with both references on the machine
measured, and its numbers go into the commit message. Part 4's plan starts by running it at
that point; what it still finds is fixed in the part it belongs to. An extension that only
makes sense for stage 3 is listed as an expected difference instead.

## Testing

**Unit tests** (in `tests/unit/`):

- *Lexer:* a byte-order mark at the start of a buffer and of an included file, the column of
  the first token, a guarded header that starts with one, a mark elsewhere.
- *Macros:* named variadic parameters in every position of a replacement list, the errors and
  the redefinition rule; the comma rule on the table above and the cases with further `##`.
- *Directives:* `#warning` with and without text, in a skipped group, in a system header;
  `#include_next` in the top-level buffer (warning, flag not set) and in an included file (flag
  set, with the right handle).
- *Pragmas:* the run for `#pragma` and for `_Pragma` in each of the cases named above; `#pragma
  once` in a header, in the main file, by `_Pragma`, with a guard as well, with the same file
  under two names; a `_Pragma` whose operand is in the including file; the location of the
  diagnostics about a `_Pragma` run, also in a system header.
- *Target:* lookup of every accepted name and of bad ones; the macro text of each target
  compared with a table in the test; `char` in `#if`, with `'\xff' < 0` and `'a' - 'b' < 0` for
  both kinds of target.
- *Search library:* `#include_next` from every group and position, from a file without a
  place (found next to its includer and by an absolute name, also when its directory is an
  entry of a list), with both operand forms, with duplicates removed; the default directories for each
  target with and without sysroot, resource directory and the two `-nostd` options.

**FileCheck tests** (constructed trees under `tests/filecheck/Inputs/`):

- a sysroot tree with the Linux layout, used through `--sysroot`, for both targets;
- subc's real headers through the default resource directory, with `-nostdlibinc`: for each
  of the seven, the expansion of every macro it must define, for both targets, compared with
  values written in the test; the `__need_*` requests alone, several at once, repeated, before
  a full include and after one; the `__GNUC_VA_LIST` contract;
- `-undef`, `-U`, `-dM`, `--target` with a bad name, `-resource-dir`, `-nostdinc`;
- the `-E` output of pragma runs, including a `_Pragma` in the middle of a line;
- `#include_next` through a chain of three directories.

**A compile check of subc's headers** with the compiler that builds subc, as a `ctest` test
when that compiler is GCC or Clang: a probe file includes the seven headers with `-nostdinc`
and only `lib/include` to search, and asserts with `_Static_assert` and `_Generic` what the
sweep cannot see, because there both sides read the same file: that `size_t`, `ptrdiff_t` and
`wchar_t` are the compiler's own types, the size and alignment of `max_align_t`, that
`offsetof` and the `va_*` macros compile, and that every `float.h` value equals the compiler's
own. `FLT_ROUNDS` is the exception: it is asserted to be 1, since Clang's own is not a
constant. The test exists only when the host is one of the targets subc describes and the
compiler is GCC or Clang; elsewhere (macOS until stage 4) it is not registered.

**The sweep**, as described, run by hand and by the full verification script.

**Benchmarks:** the existing ones, and the include benchmark of stage 1 with `#pragma once` in
place of the guards. `#pragma once` must cost no more than a guard.

## What stage 3 adds, and where

| Stage 3 need | Where it goes | What stage 2 provides |
|---|---|---|
| `__GNUC__` and its family | the target's macro text, chosen by a mode | the `<built-in>` buffer |
| `__has_include`, `__has_include_next` | the `#if` evaluator calls `find` | `find` with the flag |
| `#pragma GCC system_header`, `push_macro`, `GCC diagnostic` | the preprocessor consumes more runs | the pragma run and where `once` is consumed |
| Pragmas the compiler acts on | the consumer of `PP_next()` | the pragma run |
| GCC's own headers (dz 01a280c8-2574) | one more way to fill the first default directory | the function that adds the defaults |
| `stdatomic.h`, the `va_*` built-ins | the compiler proper, then `lib/include/` | the resource directory |
| macOS (stage 4) | a new operating system in `Target`, new default directories | both are data |

## Decisions

### Made by the owner

- The rest of `#include` is three stages in this order: Linux as a plain C11 compiler, GCC
  compatibility, macOS on a remote Mac.
- subc does not define `__GNUC__` in this stage.
- subc's own headers are files in a directory next to the installation. Using GCC's headers is
  a later option (dz 01a280c8-2574).
- The target is a description in data, chosen at run time with the host as default.
- An option skips all predefined macros of the target (`-undef`).
- All of C11's pragma handling is built now: `#pragma` and `_Pragma` are delivered to the
  consumer as a run of tokens.
- The work is cut into the four commits above.

### Made by the author

- **Macros enter as text.** The predefined macros are `#define` lines in a `<built-in>` buffer
  that the embedder runs. The preprocessor does not define them itself.
- **The description lives in `c99core`; the default directories live in `incsearch`.** The
  first because the compiler proper needs it, the second so that the list is unit-tested for
  every target.
- **The set of macros** is the table above: the 54 the headers were measured to need, the
  floating-point family for `float.h`, and the customary names of the OS and the architecture.
- **`__STDC_NO_ATOMICS__` is defined** and no `stdatomic.h` is shipped, until the compiler
  proper has atomics.
- **The comma rule is part of this stage**, although it is a GNU extension: the Linux headers
  define 222 macros with it, and named variadic parameters are rarely used without it.
- **Added options:** `-U`, `-dM`, `-nostdlibinc`, `-resource-dir`, `--sysroot`, `-isysroot` and
  `-v`.
- **On a host without a description subc runs without a target**, as before this stage, so
  the suite stays green on macOS until stage 4.
- **Five default directories**, the ones Clang searches on Debian and Ubuntu, including the
  one for another architecture's C library.
- **Macro values are spelled as in Clang.** `__FLT_EVAL_METHOD__` has GCC's value; Clang keeps
  that name built-in and warns when it is defined, which shows when subc's macros are handed to
  Clang as a reference.
- **Each identifier holds its macro definition**, so that looking up an identifier costs the
  same however many macros are defined (the target's macros made the hash lookup measurably
  slower). The consequence for an embedder: two preprocessors that are alive at the same time
  must not share one identifier table. A debug build asserts it.
- **Compile mode does not range-check a `long double` constant of a target whose `long double`
  has another format than the machine subc runs on.** There is no parser yet, and the check
  uses the host's types.
- **A floating constant too large for its type is a warning**, with the value infinity, as in
  Clang; one that underflows to zero is a warning too. Without `__GNUC__`, glibc defines
  `HUGE_VAL` as `1e10000`.
- **A reserved name that subc does not define itself may be defined in a system header without
  a warning**, also under `-Wsystem-headers`: glibc's `stdc-predef.h` defines
  `__STDC_IEC_559__`.
- **`-D <macro>` is accepted as two arguments**, like `-U` and `-I`.
- **A host that runs another C library than glibc gets the `-linux-gnu` description**; the
  building compiler's macros do not tell them apart. Android is excluded.
- **Wide character constants in `#if` stay an error** until the wide literals exist.
- **The sweep script is written in part 2**, and fixes found later are folded into the commit
  of the part they belong to.
- **No implicit `stdc-predef.h`.** GCC includes that glibc file before every source; Clang does
  not.
- **`_Pragma` in a directive is an ordinary identifier**, as in GCC. Clang executes the pragma
  from inside `#if`.
- **A `#pragma` line between `_Pragma` and the end of its operand ends the operator with an
  error**, because its run is the next token of the stream. GCC and Clang deliver that pragma
  and then go on with the operand. Every other directive written there is processed as usual,
  in subc as in both compilers: a `#define` takes effect, a `#pragma once` is consumed.
- **`#include_next` in a file found without a place searches every list from its start,
  without the lookup in the file's own directory**, and without a warning. GCC does so for a file found next to its
  includer. Clang warns and does an ordinary `#include`, which can find the same file again. A
  warning would need the handler to report back how it searched.
- **A chained paste after the variable arguments follows Clang**, where GCC reports an error.
- **`tgmath.h` does not work in this stage.**
- **`FLT_ROUNDS` is the constant 1**, as in GCC's header.
- **After a pragma line, a `#` made by a macro starts an output line after a space**, as in
  GCC and Clang, so that it is never in the first column.
- **White space of the comma rule follows both compilers**: the white space written before the
  variable arguments in the invocation is kept after a kept comma, and the white space before a
  removed comma goes with it. It is visible only through `#`.
- **`_Pragma` behaves like a predefined macro name.** While a macro of that name is defined it
  is not the operator, and after `#undef _Pragma` it is an ordinary identifier from then on.
  Unlike in GCC and Clang, `defined(_Pragma)` is false.
- **An unterminated comment inside the operand of `_Pragma`** is reported once, at `_Pragma`,
  and the run holds the tokens before it. Everything else in the scratch text is lexed quietly.
- **After a fatal error has stopped the preprocessor, `_Pragma` reports nothing** about the
  end of input it then sees.
- **`#define M(a, ...) (,a##__VA_ARGS__` with `M()` gives `(,`**, as in GCC. Clang removes that
  comma too, although the form is not the comma rule's (the `##` does not follow the comma).
- **`#pragma once` goes by the file's identity**, as in Clang. GCC also treats two files with
  equal contents as one.
- **`#pragma once` in the main file has no effect beyond the warning**, as in Clang.
- **A `#pragma` among macro arguments is an error.** C11 leaves a directive there undefined.
- **Pragmas are never macro-expanded by the preprocessor.** GCC and Clang print them unexpanded
  under `-E`; a consumer that wants a pragma's operands expanded will need a way to ask, which
  is left for the compiler proper.
- **The built-in names in subc's headers are GCC's and Clang's.**
- **Stage 2 changes nothing about the zero-argument warning** for variadic macros.
- **The headers' source directory is `lib/include/`**, copied to `lib/subc/include/` in the
  build tree.
