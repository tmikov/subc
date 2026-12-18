# Preprocessor: the system headers of macOS, stage 3 of `#include`

Status: design, agreed with the owner in conversation on 2026-12-17. The decisions the owner
made and the ones the author made alone are listed at the end.

## Intent

Stage 2 made `subc -E` read the system headers of Linux with no options. Stage 3 does the same
on macOS: `subc -E file.c` on a Mac reads the headers of the macOS SDK that `cc` uses, for arm64
and for x86-64. The owner moved macOS ahead of GCC compatibility, which stage 2's design had
planned as stage 3; GCC compatibility for Linux is now stage 4.

Two facts about the SDK decide what subc has to be there, and both were measured:

- **The SDK refuses an unknown compiler.** Without `__GNUC__` of at least 4, `sys/cdefs.h` warns
  "Unsupported compiler detected" and `TargetConditionals.h` stops with `#error unknown
  compiler`. A plain C11 identity, as on Linux, is not possible. On macOS subc therefore says it
  is GCC 4.2.1, which is what Clang says there.
- **The SDK asks `__has_feature`, `__has_extension` and `__has_include` before it defines a
  fallback for them.** subc gets the three as built-in feature tests. `__has_include` answers
  truthfully. The other two answer "no" to every name in this stage; which features subc
  supports is decided case by case later.
- **Some of its headers ask `__has_builtin` and `__has_attribute` the same way.** This was
  found only when subc had macros of its own (see the last measurement below). The two are
  built in as well and answer "no" to every name.

The second point has a consequence that the owner accepted: subc's output for an SDK header is
not what Clang prints by default, since Clang answers "yes" to many features. It is what Clang
prints when it is told to answer "no" as well, which Clang allows. That is how the output is
checked.

## What was measured

On 2026-12-17, on the owner's Mac (arm64, macOS 27.2.1, Apple clang 21.0.0, the SDK of the
Command Line Tools, version 27.2) with subc at commit `4b166ba`, through the gist channel to
the agent on that machine. Clang's rules were also measured with Clang 18.1 on Linux, and the
two agree wherever both were asked.

**The compiler and the SDK.**

- `/usr/bin/cc` is a small program that asks `xcrun` for the SDK and passes it to the real
  Clang as `-isysroot`. `xcrun --show-sdk-path` takes 9 ms. The real Clang, started without the
  environment variable `SDKROOT`, finds no SDK. There is no `/usr/include`.
- Clang searches `<SDK>/usr/local/include`, its own header directory, `<SDK>/usr/include`, the
  toolchain's `usr/include`, and then the framework directories.
- Clang predefines 481 macros for arm64 and 444 for x86-64 (`cc -arch x86_64`). It says
  `__GNUC__` 4, `__GNUC_MINOR__` 2, `__GNUC_PATCHLEVEL__` 1.
- The SDK's `usr/include` holds 3,127 headers.

**The sweeps.** 549 headers (the top level and `sys`, `machine`, `arm`, `net`, `netinet`,
`arpa`, `xlocale`, `secure`), each included alone, `subc -E` against `cc -E` with the same
macros and directories, tokens compared as in stage 2:

| Configuration | Same | Different | Skipped |
|---|---|---|---|
| Clang's macros without a compiler's name, Clang's own headers | 238 | 256 | 55 |
| The same, subc's own headers | 255 | 239 | 55 |
| With `__GNUC__` 4.2.1, subc's own headers | 256 | 276 | 17 |
| The same, both sides answering "no" to the feature tests, arm64 | 521 | 8 | 20 |
| The same for x86-64 | 521 | 8 | 20 |

- Without `__GNUC__`, 37 of the skipped headers are `TargetConditionals.h` refusing the
  compiler.
- Clang's own headers ask for `__has_include_next` and `__building_module`; the SDK itself
  needs neither. With subc's seven headers in their place both are gone.
- With `__GNUC__`, every error left in subc is `__has_feature`, `__has_include` or
  `__has_extension` used in `#if` (`arm/_types.h:9`, `Availability.h:199`,
  `TargetConditionals.h:147`), one `#import`, and an `#error` in `os/overflow.h`, which needs
  `__has_builtin`. Clang reports an undefined function-like macro in `#if` even in the operand
  of `&&` or `||` that is not evaluated, as subc does, so `#if defined(__has_feature) &&
  __has_feature(modules)` cannot work without the built-in.
- `sys/cdefs.h` defines `__has_builtin`, `__has_include`, `__has_feature`, `__has_attribute`,
  `__has_cpp_attribute` and `__has_extension` as `(x) 0` when they are not defined. The headers
  that reach it first are read without an error, and lose everything a feature test guards:
  availability attributes, `_Nullable`, enumerations with a fixed type.
- Clang lets its built-in feature tests be redefined, with a warning; GCC does too. With both
  sides answering "no", 521 headers are the same on both architectures, header by header.
- The 8 that still differ: one header uses `#import` (six in the whole SDK do), and in seven
  subc prints a `#pragma mark` line that `clang -E` drops.
- The 20 skipped are headers that Clang cannot read alone either: they need another header
  first, say "never use directly", or need `__has_builtin`.

**Programs.** Three programs (one with `stdio.h`; one with 19 C headers, variable arguments,
`math.h` and `inttypes.h`; one with POSIX, threads and sockets) were preprocessed by subc with
its own headers and the SDK, both sides answering "no". Clang compiled subc's output without a
diagnostic, and each program printed what the same program printed when Clang compiled it from
source.

**Which predefined macros the SDK needs.** Clang's macros, less the names of Clang, were cut
into 15 groups, and Clang was compared with itself on the 549 headers, once with all of them
and once without one group. The SDK's headers mention 111 of the 504 names at all.

- Nine groups change no header: the processor's instruction sets (56 macros on arm64), the
  `printf` formats, widths and constant suffixes of the integer types (169), the further
  floating-point macros (36), the atomics (44), the nullability macros (3), the code
  generator's (11), the 25 `TARGET_OS_*` macros (`TargetConditionals.h` defines them itself
  when they are missing), the build number, and the second names of the architecture.
- `__APPLE_CC__` is required: without it `TargetConditionals.h` does not know the compiler (36
  headers stop). `__LITTLE_ENDIAN__` is required by `libkern/OSByteOrder.h`. `__MACH__`, the
  two deployment target macros and `__GNUC_STDC_INLINE__` each change declarations (2, 11 and
  160 headers).
- `__BLOCKS__` turns on the declarations that use Clang's blocks (`atexit_b`, `scandir_b`), in
  25 headers. It is the only macro subc leaves out that changes Clang's output.
- With the set of part 3 (109 of Clang's macros and three of subc's) on both sides, subc
  against Clang is again 521 same, 8 different and 20 skipped on both architectures, with the
  same verdict for every header, and Clang compiles and runs the three programs from subc's
  output as before.

**The whole SDK.** Every header under `usr/include` except the `c++` directory, 1,671 headers,
arm64, both sides answering "no": 1,325 the same, 75 different, 271 skipped; no crash, 16
seconds. All 75 are the two gaps: two headers with `#import`, and 73 with a `#pragma mark` line
(61 of them through `mach/vm_statistics.h`). The skipped ones cannot find a file they include
(88), say that they must not be included directly or need another header first (about 170),
or need `__has_builtin` (5).

**The deployment target in Apple clang.**

- Its value comes from, in this order: a version in `-target`; `-mmacosx-version-min=`;
  `MACOSX_DEPLOYMENT_TARGET`; the member `DefaultDeploymentTarget` of the SDK's
  `SDKSettings.json`, but no more than the version of macOS that Clang runs on; a version in
  the SDK directory's name (`MacOSX15.4.sdk`); the version of macOS that Clang runs on.
- With `-target` given without a version, Clang ignores the variable and the SDK and uses the
  version it runs on (Clang 18 on Linux says 10.4).
- A version has one to three numbers. The first is at least 10, the others at most 99. 10.0 to
  10.9 give a value of four digits (`1090`, `1095`); everything later gives six (`101500`,
  `270200`).
- `SDKSettings.json` has three members named `DefaultDeploymentTarget`, one of them in the
  top-level object.

**The SDK in Apple's tools.**

- `-isysroot` wins over `SDKROOT`. `--sysroot` loses to both, and even alone it does not
  replace the SDK, because `cc` always passes `-isysroot`.
- `xcrun --show-sdk-path` prints one line and exits with 0; when `SDKROOT` is an absolute path
  it prints that path, also when nothing is there (then with an error of its own on its error
  output, and still status 0). An empty `SDKROOT` and `SDKROOT=/` are as if the variable were
  not set: it prints the default SDK. With an unusable developer directory it prints an error
  and exits with 1.
- `cc` takes a `SDKROOT` that is not an absolute path for the name of an SDK, and fails when it
  knows none of that name.

**subc's own headers.** The compile check of stage 2, run with Apple clang, fails in one
place: `max_align_t`. Clang's on macOS is `long double` (8 bytes on arm64, 16 on x86-64);
subc's structure is 16 and 32 bytes there.

**Clang's rules.** Apple clang 21 and Clang 18 treat `#import`, `#pragma mark` and the feature
tests alike in every case tried. The SDK has no `threads.h`.

**subc with its own macros** (after part 3; before, a file of macros stood in for the target,
and it defined `__has_builtin` and `__has_attribute` as `(x) 0`). The 549 headers and the three
programs are as before. In the whole SDK, 72 headers differ on each architecture:

- 33 (`Spatial/`) are errors: `Spatial/Base.h:16` asks `#if __has_attribute(swift_name)`
  without `sys/cdefs.h`, whose fallback would have defined the test.
- 39 differ without any diagnostic. `AvailabilityInternal.h:34` defines
  `__MAC_OS_X_VERSION_MIN_REQUIRED` only inside `#if defined(__has_builtin)`. Where that header
  comes before `sys/cdefs.h`, the macro stays undefined, and `libxml/xmlversion.h` then leaves
  a member out of a structure of libxml2.
- With the two tests defined as "no" for subc, no header differs: 1,403 are the same for arm64
  and 1,400 for x86-64, as with the file of macros.

## Goals

- `subc -E file.c` on macOS finds the SDK that `cc` uses, and subc's own headers, with no
  options.
- For every header that Apple clang can preprocess alone in the same configuration (subc's
  macros and directories, and "no" from every feature test that subc answers "no" or does not
  have), subc produces the same tokens, for arm64 and for x86-64. The exceptions are listed by
  name with their reason.
- Clang compiles subc's output of ordinary programs.
- The macOS targets are data like the Linux ones, so everything except finding the SDK is
  tested on Linux as well, with `--target` and a constructed SDK tree.
- `c99core` still never touches the file system or process-wide state.
- Where there is a choice, behave like Clang. The exceptions are named in the decisions at the
  end.
- Nothing changes for Linux except the three additions to the preprocessor (the feature tests,
  `#import`, `#pragma mark`). Its sweep still passes for both targets with both references;
  its list of expected differences gets shorter (`sys/mount.h` in part 1).
- No measurable slowdown: the existing benchmarks stay within 1% of their instruction counts.

## Non-goals

- **Features.** Every `__has_feature` and `__has_extension` answers "no". The mechanism for
  answering "yes" exists; using it is a decision per feature, taken when subc supports one.
- **Built-in functions and attributes.** `__has_builtin` and `__has_attribute` answer "no" to
  every name, like the features. The five SDK headers that reach `os/overflow.h` (`dtrace.h`
  and `sys/fasttrap.h` among them) therefore stop at its `#error`, in Clang too when it answers
  "no".
- **The other feature tests:** `__has_c_attribute`, `__has_cpp_attribute`,
  `__has_include_next`, `__has_warning`, `__is_identifier`, `__is_target_os` and its family,
  `__building_module`. Nothing that subc reads needs them.
- **Frameworks:** `-F`, `-iframework`, and finding `<CoreFoundation/CoreFoundation.h>` in
  `CoreFoundation.framework/Headers`. Only the SDK's `usr/include` is read.
- **Clang's dialect:** blocks, nullability, availability attributes, Objective-C, modules. The
  macros that announce them (`__BLOCKS__`, `__nullable`, `__weak`, ...) are not defined.
- **GCC compatibility on Linux** (stage 4): the Linux targets still do not define `__GNUC__`.
  What `__GNUC__` on macOS means for the compiler proper (the SDK's declarations then use
  `__attribute__`, `__asm` and `__inline`) is recorded, not built: there is no parser yet.
- **Other Apple platforms and variants:** iOS, tvOS, watchOS, visionOS, Mac Catalyst, the
  simulators, `arm64e`, `x86_64h`, and Apple's `-arch` option.
- **A Darwin version in a target name** (`arm64-apple-darwin23`): the name is accepted only
  without a version.
- **Clang's own headers** on macOS, as GCC's on Linux (dz 01a280c8-2574).
- `CPATH`, `C_INCLUDE_PATH`, `-include`, `-M`: as in stage 2 (dz 01a2838d-f962). The same issue
  has `-target <name>` as two arguments, the spelling Xcode passes: only `--target=<name>` is
  accepted.

## The parts

The work is cut into four commits, each built with the full pipeline and each leaving subc
working on both systems:

1. **The feature tests:** `__has_feature`, `__has_extension` and `__has_include`, on every
   target.
2. **`#import` and `#pragma mark`**, on every target.
3. **The macOS targets:** their descriptions, their names, the deployment target and the
   predefined macros.
4. **The SDK:** finding it, the default directories, subc's own headers on macOS, and the
   sweep on macOS.

Parts 1 to 3 are complete on Linux: nothing in them needs a Mac to be tested. Each part is
also run on the Mac through the gist channel before it is finished, because the first build
there found four differences between the systems that no Linux run showed. Nothing is pushed
to `master` between the parts. If a later part finds a defect in an earlier one, the fix is
folded into the earlier part's commit.

## Part 1: the feature tests

Five names are built into the preprocessor, on every target and also under `-undef`:
`__has_feature`, `__has_extension`, `__has_builtin`, `__has_attribute` and `__has_include`.
They are not ordinary macros, but for `#ifdef`, `#ifndef` and `defined` each of them is
defined, as in Clang: the SDK and glibc both test `#ifdef __has_include` and its like before
they use one.

### `__has_feature`, `__has_extension`, `__has_builtin` and `__has_attribute`

`__has_feature(name)` expands to the preprocessing number `1` if subc supports the language
feature called `name`, and to `0` otherwise. `__has_extension(name)` expands to `1` if
`__has_feature(name)` does, or if `name` is an extension that subc offers in the current
language mode. `__has_builtin(name)` is `1` if `name` is a built-in function of subc, and
`__has_attribute(name)` if subc knows the attribute `name` of `__attribute__`. The names are
Clang's.

- **The embedder gives the preprocessor the four lists of names**, with a setter that may be
  called only before the first buffer, like the one for the target. Without a call all are
  empty. **The driver gives none in this stage**, so the four tests expand to `0` for every
  name. The unit tests give lists, which is how the rules below are tested. Supporting a
  feature later means adding its name to the driver's list.
- An attribute's name is looked up without two underscores in front and behind, like a
  feature's (`__noreturn__`); a built-in function's name is looked up as written.
- They are **built-in function-like macros with one parameter**, so they work wherever a macro
  works: in `#if`, and in ordinary text (`int x = __has_feature(a);` gives `int x = 0;`). Like
  any function-like macro they can be named by another macro (`#define F(x) __has_feature(x)`)
  and be an argument of one, and `#` in front of a parameter gives the argument as written.
- **The argument is one identifier and is not macro-expanded**, so a feature name that is also
  defined as a macro is still looked up under its own name. A name with two underscores in
  front and behind (`__nullability__`) is looked up without them. A keyword is an identifier
  here.
- **The operand of `__has_attribute` is the exception: it is macro-expanded first**, as in
  Clang and GCC, and must then be one identifier. After `#include <stdnoreturn.h>`,
  `__has_attribute(noreturn)` therefore asks about `_Noreturn`, which is why headers write
  `__has_attribute(__noreturn__)`. Since its operand can contain another feature test, their
  nesting shares the limit of nested macro arguments, as `__has_include` does.
- **Errors:** the name not followed by `(` ("missing '(' after '__has_feature'"; an ordinary
  function-like macro is left alone then, this name is not); no argument; an argument that is
  not an identifier ("builtin feature check macro requires a parenthesized identifier"); more
  tokens after the identifier; the end of the input before the `)`. The messages are Clang's
  for each case. After an error, what was read of the invocation expands to `0`: the name
  alone when no `(` follows, otherwise everything up to the `)`. (Clang also takes the token
  after a name that no `(` follows.)

### `__has_include`

`__has_include("name")` and `__has_include(<name>)` are `1` if `#include` with the same operand
at that place would find a file, and `0` if not. Nothing is read and nothing is reported when
the file is missing.

- **It is a built-in function-like macro that works only while the expression of `#if` or
  `#elif` is read.** There it is expanded like any macro and gives the preprocessing number `0`
  or `1`: written in the expression, coming out of another macro (`#define HAS(h)
  __has_include(h)`, which is what glibc's `__glibc_has_include` is), or among the arguments of
  one, where it is expanded when the argument is. The result can be pasted like any number.
  This is how Clang and GCC do it.
- **The operand is read as `#include` reads its own.** When the `(` comes straight from the
  file and the next character after it, white space and comments aside, is `<` or `"`, the
  operand is a header name as written, in which nothing is expanded. In every other case
  (`__has_include(H)` with `H` a macro, or an invocation that comes out of a macro or is the
  argument of one) it is the tokens up to the `)`, macro-expanded and put together into a
  header name.
- The preprocessor asks its embedder with `find`, as `#include` does, with the handle of the
  file that contains the directive and without the `#include_next` flag. Without a handler the
  answer is `0`.
- **`find` is called whenever the macro is expanded**, also in an operand whose value is not
  used (`0 && __has_include(<x.h>)`): expansion comes before evaluation, as in Clang. In a
  group that is skipped, and in an `#elif` that is not evaluated, the expression is not read
  and nothing is asked.
- **Errors**, with Clang's wording: no `(`; an operand that is not a header name ("expected
  "FILENAME" or <FILENAME>"); an empty name ("empty filename"); no `)`. After an error the
  invocation, as far as it was read, expands to `0`, and the expression is in error.
- **Anywhere else** (ordinary text, the operand of `#include`, `#import` or `#line`) it is not
  expanded: it is the error "'__has_include' must be used within a preprocessing directive",
  and the identifier is left as it is. An argument that is stringized, or that the macro does
  not use, is never expanded and so is no error, as in Clang.

### What the five share

- `#define` and `#undef` of one of the names get the warning subc already gives for a
  predefined macro ("redefining builtin macro", "undefining builtin macro"), and then take
  effect: the name is an ordinary macro, or not defined at all. The sweep relies on this in the
  reference compilers, and a program written for a compiler without the tests may do it.
- `-dM` does not list them while they are the built-in ones, like `__FILE__`.
- **On Linux** glibc's `sys/mount.h` asks `#ifdef __has_include` and then for
  `"linux/mount.h"`. It is in the sweep's list of expected differences because the references
  answer and subc did not; part 1 takes it off the list.
- They are in the preprocessor itself and not in the `<built-in>` text, so `-undef` keeps them,
  as in Clang and GCC.

## Part 2: `#import` and `#pragma mark`

### `#import`

`#import` has the operand forms of `#include` and all of its rules. The difference: the file
is read at most once.

- If the file that `find` reports has been entered before in this translation unit, by any
  directive, `#import` does nothing. Otherwise it enters the file.
- Either way the file is then marked "read once", the mark that `#pragma once` sets: a later
  `#include` or `#import` of the same file does nothing. The test is the file's identity, as
  for `#pragma once`.
- There is no warning: Clang has none without `-pedantic` (GCC calls the directive deprecated).
- The handler is not told that the directive was `#import`. There is no `#import_next`.

### `#pragma mark`

Xcode shows the text after `#pragma mark` in its list of a file's sections; for the compiler
it is a comment, and the preprocessor treats it as one:

- **The directive.** When the first token after `#pragma` is the identifier `mark`, the rest of
  the line is skipped as text, not as tokens: a quote or the start of a comment in it means
  nothing. `#pragma mark - it's` is fine, and after `#pragma mark /* x` the next line is read
  normally, as in Clang (subc today, lexing the line like any pragma, takes the `/*` for a
  comment that runs on). No run is made and nothing is delivered. In a skipped group the line
  is ignored like any directive.
- **`_Pragma("mark ...")`.** The run whose first token is `mark` is consumed and not delivered,
  like `once`, and nothing about its text is reported, also not a comment left open in it.
- The name is not macro-expanded, as for every pragma: `#pragma M` with `M` defined as `mark`
  is an ordinary pragma.

## Part 3: the macOS targets

### The descriptions

`Target` gets a second operating system, macOS, and two descriptions:

| | `arm64-apple-macos` | `x86_64-apple-macos` |
|---|---|---|
| Architecture | AArch64 | x86-64 |
| Plain `char` | signed | signed |
| `long double` | IEEE binary64, 8 bytes | x87 extended, 16 bytes |
| `wchar_t`, `wint_t` | `int`, `int` | `int`, `int` |
| `int64_t` | `long long` | `long long` |
| `size_t`, `ptrdiff_t`, `intmax_t`, `intptr_t` | `unsigned long`, `long`, `long`, `long` | the same |

Everything not shown is as on Linux (LP64, little-endian, `char16_t` is `unsigned short`,
`char32_t` is `unsigned int`). Three values differ from the Linux target of the same
architecture: on AArch64, `char` is signed and `long double` is `double`'s format; on both,
`wint_t` is `int` and `int64_t` is `long long`.

macOS has no `<threads.h>`, so the macros of a macOS target include the standard macro
`__STDC_NO_THREADS__` as 1 (C11 6.10.8.3). As in Clang it is one of the target's macros, in
the `<built-in>` text, and `-undef` removes it. The preprocessor reserves that name and warns
when it is defined, except in a system header. The driver therefore marks the `<built-in>`
buffer a system header, as Clang does. Nothing else changes by that: a diagnostic about a
user's redefinition of a target macro is located in the user's file.

### The names

`--target=` accepts, for ARCH one of `arm64`, `aarch64`, `x86_64`, `amd64`:

- `ARCH-apple-macos` and `ARCH-apple-macosx`, each optionally followed by a version
  (`arm64-apple-macos14`, `x86_64-apple-macosx12.3`);
- `ARCH-apple-darwin`, without a version.

A name with anything else after `macos` or `macosx` than a well-formed version is not a known
target, which is an error of the command line. (Clang accepts `arm64-apple-macosfoo` and
ignores the rest.)

The version in a name is the deployment target (below). It is not part of the description,
which stays constant data: the lookup reports it next to the description it found.

**The host.** subc built for macOS on AArch64 or x86-64 has that target as its host target. It
is decided at compile time: the building compiler defines `__APPLE__` and
`__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__` (which only a macOS target has) and the
architecture's macro.

### The deployment target

The deployment target is the oldest version of macOS the code is for. Clang puts it into two
macros, and the SDK's availability headers read them. It is a version of one to three numbers
(`14`, `12.3`, `12.3.1`): the first is at least 10, the second and third at most 99. It comes
from the first of these that is present:

1. the version in the name given to `--target=`;
2. `-mmacosx-version-min=<version>` (also spelled `-mmacos-version-min=`);
3. the environment variable `MACOSX_DEPLOYMENT_TARGET`, unless it is empty;
4. the default deployment target of the SDK (part 4);
5. 11.0, the first version of macOS that runs on both architectures.

- A version in the target name and the option together: the name wins. When the option names
  another version, or is malformed, there is a warning; when both name the same version there
  is none, as in Clang.
- **A source is looked at only when the ones before it gave nothing**, as in Clang. A
  malformed version in the option is an error of the command line when the option is the
  source used; with a version in the target name it only gets the warning above. A malformed
  `MACOSX_DEPLOYMENT_TARGET` is an error when the variable is the source used.
- For a target that is not macOS the option is ignored with a warning, and the variable is not
  read.
- The driver reads the variable; the libraries get the version as a value.

### The predefined macros

For `arm64-apple-macos` with the deployment target 27.2. The values are spelled as Apple clang
spells them.

| Group | Macros |
|---|---|
| subc | `__subc__` 1 |
| The compiler subc stands for | `__GNUC__` 4, `__GNUC_MINOR__` 2, `__GNUC_PATCHLEVEL__` 1, `__GNUC_STDC_INLINE__` 1, `__APPLE_CC__` 6000 |
| Operating system | `__APPLE__`, `__MACH__`, each 1; `__STDC_NO_THREADS__` 1 |
| Deployment target | `__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__` 270200, `__ENVIRONMENT_OS_VERSION_MIN_REQUIRED__` 270200 |
| Architecture | `__arm64__`, `__arm64`, `__aarch64__`, `__AARCH64EL__`, each 1 |
| Data model, byte order, sizes, types, limits, floating point | the macros of stage 2's table, with this target's values; and `__LITTLE_ENDIAN__` 1 |

- `x86_64-apple-macos` has `__x86_64__`, `__x86_64`, `__amd64__` and `__amd64` for the
  architecture, and its own `LDBL` values and `__SIZEOF_LONG_DOUBLE__`.
- **The deployment target's value** is the first number times 10,000 plus the second times 100
  plus the third (`120300` for 12.3). For 10.0 to 10.9 Clang uses four digits (`1090` for
  10.9, `1095` for 10.9.5, a third number above 9 counting as 9), and so does subc.
- `__APPLE_CC__` and `__LITTLE_ENDIAN__` are required by the SDK (see the measurements).
- `__GNUC_STDC_INLINE__` says that `inline` has the meaning of C99, which is true of subc. With
  it the SDK declares its inline functions `extern __inline
  __attribute__((__gnu_inline__))`; without it `extern __inline`, which is right only where
  `inline` has GNU C89's meaning.
- `__WCHAR_MIN__` and `__FLT_EVAL_METHOD__` are defined as on Linux, although Clang does not
  define them as ordinary macros.
- **Deliberately not defined:** every name of Clang (`__clang__`, `__llvm__`,
  `__apple_build_version__`, `__VERSION__`), the macros of Clang's dialect (`__BLOCKS__`,
  `__block`, `__weak`, `__strong`, `__unsafe_unretained`, `__nullable`, `__nonnull`,
  `__null_unspecified`, `__OBJC_BOOL_IS_BOOL`, `__CONSTANT_CFSTRINGS__`), the 25 `TARGET_OS_*`
  macros (the SDK's `TargetConditionals.h` defines them itself when the compiler does not),
  `__SIZEOF_INT128__`, and the macros that describe a processor's instructions or a code
  generator (`__ARM_NEON`, `__SSE2__`, `__PIC__`, `__DYNAMIC__`, the atomics, ...). Of all of
  these only `__BLOCKS__` changes what Clang itself prints for the headers measured.

## Part 4: the SDK

### Finding the SDK

For a macOS target the sysroot is the SDK. The driver takes the first of:

1. `-isysroot <dir>`;
2. `--sysroot=<dir>`;
3. the environment variable `SDKROOT`, if it is an absolute path to a directory that exists and
   is not `/` (the conditions of Clang itself);
4. on a macOS host, the line that `/usr/bin/xcrun --show-sdk-path` prints, under the same
   conditions (`xcrun` repeats an absolute `SDKROOT` as it is, so a path where nothing is
   comes back and is refused here).

If none gives one, the sysroot is empty, as on Linux. The first three apply on every host, so
a macOS target is usable, and testable, on Linux; only the fourth needs a Mac. For a target
that is not macOS none of this happens: the sysroot is what the two options say.

- An option that is given is the choice even when its directory is empty (`--sysroot=`): the
  sysroot is then empty, and neither the variable nor `xcrun` is asked.
- The SDK is looked for only after the command line was parsed and the deployment target was
  decided from the target name, the option and `MACOSX_DEPLOYMENT_TARGET` by their precedence
  (part 3: only the source that decides is checked): an error there is reported without a
  process being started and without a warning about an SDK.

- A `SDKROOT` that is not such a path is not an error; step 4 follows. Apple's tools take a
  value that is not an absolute path for the name of an SDK (`macosx`), and `xcrun` reads the
  variable itself, so a name is resolved there. Measured: with `SDKROOT=macosx`, `xcrun
  --show-sdk-path` prints the SDK of the selected Xcode; with a name it does not know it fails,
  and there is then no SDK.
- **The fourth is what makes `subc -E file.c` work with no options**, and it gives the SDK that
  `/usr/bin/cc` uses on the same machine, whatever Xcode or Command Line Tools are selected.
  It costs one more process per run of subc (9 ms on the machine measured) and only when no
  option and no variable names the SDK; a build system that passes `-isysroot` never pays it.
- subc starts `xcrun` by its fixed path, not through `PATH`, with its error output discarded,
  and waits for it without a limit of time, as `cc` waits for it (a limit would turn a slow
  first run of `xcrun` into "no SDK"). If it cannot be started, fails, or prints something
  else than such a path, it gave nothing. The code that starts a program and collects its
  output is plain POSIX driver code, compiled and unit-tested on every host; only the call
  that names `xcrun` is compiled for macOS alone. Judging what it printed (one line, an
  absolute path, not `/`) is a pure function, also tested on every host.
- **A `-isysroot` at which nothing exists** gets the warning "no such sysroot directory:
  '<dir>'", as in Clang: for a macOS target only, also with `-nostdinc`, and not for
  `--sysroot` (measured with Clang 18; a path that is a file is not warned about there, nor
  here). The sysroot stays what the option says.
- The date (`SOURCE_DATE_EPOCH`) is checked before the SDK is looked for, like the rest of the
  command line and of the environment that can be wrong.
- **When no step gives a sysroot** and the default directories were asked for (neither
  `-nostdinc` nor `-nostdlibinc`), the driver warns once, on every host: "no macOS SDK found;
  use -isysroot or set SDKROOT". `#include <stdio.h>` would otherwise fail without a hint.
- Neither library starts a process or reads the environment.

### The default directories

For a macOS target, at the end of the system group:

1. `<sysroot>/usr/local/include`
2. `<resource directory>/include`
3. `<sysroot>/usr/include`

This is Clang's order on macOS, where the first comes before the compiler's own headers
(on Linux it comes after). Clang's two further entries are left out: the toolchain's
`usr/include`, since subc has no toolchain, and the framework directories. `-nostdinc`,
`-nostdlibinc` and `-v` work as on Linux.

### The SDK's default deployment target

`<sysroot>/SDKSettings.json` describes the SDK. The driver reads from it the default
deployment target (rule 4 of part 3): the value of the member `DefaultDeploymentTarget` of the
top-level object, when that is a string holding a version. That is the member Apple clang
uses. A sysroot without the file gives none, and rule 5 applies. So does a file that cannot be
read, is larger than 4 MiB, is not one JSON object from its first to its last character, or
has no such member, after the warning "SDK settings were ignored: '<file>' could not be
parsed" (Clang warns there too). The file is read only when rule 4 is reached.

The value is found by a small scanner that knows the structure of JSON (nesting, strings and
their escapes) and nothing else: the real file has three members of that name, two of them
inside other objects, so a search for the text would not do. It scans the whole object, so
that a file cut off after the member is not taken for a good one, and it decodes the escapes
of the names of the top-level object and of the member's value, since JSON allows any
character to be written as an escape; values are nested at most 64 deep. It is a pure function
from the file's text, and is unit-tested.

### subc's own headers

The seven headers of stage 2 serve macOS too; the sweeps above already used them. One
definition changes: on macOS `max_align_t` is `long double`, as in Clang (8 bytes on arm64, 16
on x86-64), where the Linux targets have a structure of 32 bytes. `stddef.h` chooses with
`#ifdef __APPLE__`. That is a test of the operating system, not of the architecture, so the
rule of stage 2 (no `#if` on the architecture) stands. Nothing else in the seven headers is
wrong for macOS: with Apple clang the compile check fails only there.

### The checks on a Mac

- **The compile check of subc's headers** (`own_headers_compile`) is registered on macOS as
  well, with Apple clang, once for each architecture (`-arch arm64`, `-arch x86_64`: Apple
  clang checks syntax for either). Its expectations for `max_align_t` become the platform's.
- **The sweep** runs natively on the Mac (`--native --cc cc`), and for x86-64 with
  `--subc-arg=--target=x86_64-apple-macos --cc "cc -arch x86_64"`. Three things are added to
  the script:
  - It tells the reference to answer "no" where subc does: before the header, the reference's
    input defines `__has_feature(x)`, `__has_extension(x)`, `__has_builtin(x)` and
    `__has_attribute(x)` as `0`, and likewise the tests for attributes that the reference has
    and subc does not (`__has_cpp_attribute`, `__has_c_attribute`).
    It does this on Linux too, where it removes the expected difference of `stdbit.h` if the
    measurement confirms it.
  - The lists of promised headers and of expected differences exist per operating system. The
    promised list for macOS has the C11 headers that the SDK has and the common POSIX ones;
    the plan fixes it.
  - On macOS it sweeps every header under the SDK's `usr/include` except the `c++` directory:
    1,671 headers in 16 seconds on the machine measured.
- **Programs:** the three programs named above are preprocessed by subc with no options,
  compiled from its output by Clang, and run.
- These run through the gist channel to the agent on the Mac, as the first build did. They are
  not part of the verification script on Linux.

Stage 3 is done when, on the Mac, the test suite passes in the Debug, Release and sanitizer
builds, the sweep passes for both architectures, and the three programs run; and on Linux the
verification script passes. The numbers go into the commit message of part 4.

## Testing

**Unit tests:**

- *Feature tests:* `__has_feature` and `__has_extension` with lists given by the test: a name
  in a list and one in none, a feature asked as an extension, the underscore form, a name that
  is also a macro; without lists; in `#if`, in text, through a macro, as an argument,
  stringized; each error and what it leaves behind. `__has_include` with both operand forms,
  with a macro as the whole operand (`__has_include(H)`), through another macro, as an
  argument, with a macro's name inside the header name in each of the two ways of reading it,
  with its result pasted (`CAT(__has_include(<a.h>), 0)`),
  found and not found, with the right includer handle and no flag, without a handler, with
  each error, outside a directive, stringized, in an operand that is not evaluated (`find` is
  called), in a skipped group and in an `#elif` that is not evaluated (it is not). `defined`,
  `#ifdef`, `#define` and `#undef` of each of the five; the enumeration of macros behind `-dM`
  leaving them out. `__has_builtin` and `__has_attribute` with their lists, the underscore
  form for an attribute and not for a built-in function.
- *`#import`:* a file imported twice; included then imported; imported then included; with a
  guard as well; the same file under two names; a macro as the operand; a file that imports
  itself; the main file imported from one of its headers.
- *`#pragma mark`:* by directive and by `_Pragma`, alone, with text, with a lone quote, with
  the start of a comment (the next line is read), in a skipped group, next to a pragma that is
  delivered.
- *Target:* the lookup of every accepted macOS name and of bad ones, with and without a
  version; the macro text of both macOS targets compared with a table in the test, for several
  deployment targets, the ones before 10.10 included; `__STDC_NO_THREADS__` by target.
- *What `xcrun` printed:* the function that judges it, on a path, on several lines, on a
  relative path, on `/` and on nothing.
- *Search library:* the default directories of a macOS target with and without sysroot,
  resource directory and the two `-nostd` options.
- *The SDK's settings:* the scanner on real and on malformed text.

**FileCheck tests**, on any host, with `--target=` and a constructed SDK tree under
`tests/filecheck/Inputs/` (a `SDKSettings.json` and a few headers). The runner removes
`MACOSX_DEPLOYMENT_TARGET` from the environment of every test and sets `SDKROOT` to a second
constructed SDK, one without settings and with a single header, so that the machine's settings
cannot change a result; a test that wants another value sets it in its `RUN` line. Removing
`SDKROOT` would not be enough: on a Mac the host target is a macOS one, so every test that
names no target would ask `xcrun` and search the machine's SDK. With the variable set, such a
test starts no process, gets 11.0 as its deployment target and one more system directory, the
same on every Mac. A test about having no SDK sets `SDKROOT` to nothing and `DEVELOPER_DIR` to
a directory that does not exist, which makes `xcrun` fail.

- the search list of `-v` for both targets; `-isysroot`, `--sysroot` and `SDKROOT` and their
  order; a `SDKROOT` that is relative or does not exist; the warning when nothing names an
  SDK, and its absence under `-nostdinc`;
- `-dM` for both targets, with nothing on stderr (the `<built-in>` text may define
  `__STDC_NO_THREADS__`); the five feature tests absent from `-dM` and present under `-undef`;
  the deployment target from each of its five sources and their order; a malformed option and
  a malformed variable, each when it is the source used and when it is not; a
  `SDKSettings.json` that is malformed; the errors and the warnings;
- subc's real headers for the macOS targets: the values `float.h` gives for `long double` on
  each, `max_align_t`;
- a header of the tree that uses `#import`, `#pragma mark` and the feature tests the way the
  SDK does (`#if defined(__has_feature) && __has_feature(modules)`).

**FileCheck tests that need a Mac** (a new `REQUIRES: macos` feature of the runner): with no
options, `#include <stdio.h>` is found, and the SDK in the search list is the one `xcrun
--show-sdk-path` names; with `DEVELOPER_DIR` set to a directory that does not exist, `xcrun`
fails, and subc gives the warning and searches no SDK; with `SDKROOT` naming a path where
nothing is, `xcrun` hands the path back, and subc refuses it with the same warning; the
default deployment target is the one the machine's SDK names in its settings.

**On the Mac:** the compile check of the headers, the sweep and the programs, as described in
part 4.

**Benchmarks:** the existing ones.

## What stage 4 adds, and where

| Stage 4 need | Where it goes | What stage 3 provides |
|---|---|---|
| `__GNUC__` on Linux | the Linux targets' macro text, chosen by a mode | the macOS targets, which are always in that mode |
| Features, built-in functions and attributes that answer "yes" | the four lists of part 1 | the lists and their tests |
| `__has_include_next` | next to `__has_include`, with the flag | `__has_include` |
| Frameworks | a new kind of directory in the search library | the default directories of macOS |

## Decisions

### Made by the owner

- macOS comes before GCC compatibility.
- The work has two steps: first subc builds and passes its tests on the Mac as it is (done,
  commits `c0f12a3` to `4b166ba`), then this design.
- subc has `__has_feature`, `__has_include` and `__has_extension` built in. Clang's dialect is
  not supported as a whole; which features subc supports is decided case by case later. Until
  then subc's output differs from Clang's default output, which is accepted.
- With no options subc finds the SDK as `cc` does: `-isysroot`, then `SDKROOT`, then `xcrun
  --show-sdk-path`.

### Made by the author

- **On macOS subc says it is GCC 4.2.1 and not Clang.** The SDK accepts nothing less, and
  `__clang__` would promise Clang's dialect. Measured: adding `__clang__` changes the verdict
  of no header.
- **The feature tests exist on every target**, Linux included. `__has_include` is in C23 and
  in both compilers; the other two are also in GCC since version 14.
- **`__has_feature` and `__has_extension` are function-like macros that work in ordinary text
  too**, as in Clang. `__has_include` works only in `#if` and `#elif`, as in Clang and GCC.
- **The override warning for `-mmacosx-version-min=` is given also when its value is
  malformed.** Clang says nothing then.
- **The lists of features and extensions come from the embedder**, and the driver's are empty.
  The preprocessor does not know what the compiler proper supports, and the rules of the two
  tests can be tested only with names that answer "yes".
- **`__has_include` is a macro of the expression of `#if` and `#elif`**, expanded before the
  expression is evaluated, as in Clang and GCC; so `find` is also called for an operand whose
  value is not used.
- **After a feature test not followed by `(`, only the name is replaced by `0`.** Clang also
  takes the next token.
- **`__has_builtin` and `__has_attribute` are built in too, and answer "no".** The owner named
  three tests, and the first design left these two to the SDK's own fallback. The measurement
  with subc's own macros showed that 72 headers of the SDK ask them before that fallback, 39
  of them with no diagnostic and one with a structure of another size as the result. Answering
  "no" to every built-in function and attribute is the owner's rule for features applied to
  them. `__has_include_next` and the other tests are still not built in.
- **`#import` and `#pragma mark` exist on every target**, as in Clang.
- **`#import` of the main file from one of its headers enters it once**, because the top-level
  buffer has no identity; Clang does not enter it. The same holds for `#pragma once` there
  since stage 2.
- **`#pragma mark` is consumed in the preprocessor**, not in the `-E` printer, so the compiler
  proper never sees it. The directive's line is skipped as text, as in Clang.
- **The `<built-in>` buffer is a system header**, as in Clang.
- **Two macOS targets, arm64 and x86-64.** Both can be checked on one Mac, since Apple clang
  preprocesses for either.
- **The canonical names are `arm64-apple-macos` and `x86_64-apple-macos`.** A Darwin version in
  a name is not accepted: mapping it to a macOS version needs a table that changes with every
  release.
- **The deployment target is not part of the target's description.** It is a value next to it,
  so the descriptions stay constant data.
- **The order of the deployment target's sources is Clang's**, with four differences. Clang
  ignores `MACOSX_DEPLOYMENT_TARGET` and the SDK when `-target` is given without a version;
  subc uses them. Clang limits the SDK's value to the version of macOS it runs on, takes a
  version from the SDK directory's name when there is no `SDKSettings.json`, and falls back on
  the version it runs on; subc looks at neither the host nor the directory's name, and falls
  back on 11.0. The output of subc then depends only on its options, its environment and the
  SDK, and can be tested on any machine. The limit matters once subc produces programs, which
  have to run on the machine that built them; it is to be decided again then.
- **A version is checked for its form only.** Apple clang also knows which versions of macOS
  exist (it rejects 25.3).
- **A target name with a malformed version is not a known target.** Clang accepts some.
- **The set of predefined macros** is the table of part 3.
- **`__STDC_NO_THREADS__` is one of the macOS targets' macros**, in the `<built-in>` text, as
  in Clang, although nothing in the SDK reads it: a program may.
- **`--sysroot` names the SDK, and comes before `SDKROOT`.** With Apple's `cc` it loses to the
  variable and does not replace the SDK even alone, because `cc` always passes `-isysroot`. An
  option of the command line should not lose to the environment, and on Linux the two options
  already mean the same.
- **A `SDKROOT` that is not an absolute path to a directory is left to `xcrun`**, which knows
  the names of SDKs. Apple's `cc` fails on one that does not exist.
- **`xcrun` is started by its fixed path, `/usr/bin/xcrun`,** so that what subc runs does not
  depend on `PATH`.
- **A warning when no SDK is found**, on every host, where Clang says nothing.
- **Three default directories**, in Clang's order for macOS.
- **The SDK's default deployment target is read from `SDKSettings.json` with a scanner written
  for it**, not with a JSON library.
- **The sweep on macOS covers the whole of `usr/include` except `c++`**, since it takes 16
  seconds.
- **`max_align_t` on macOS is `long double`**, chosen in `stddef.h` with `#ifdef __APPLE__`.
- **The sweep tells the reference to answer "no"** by redefining its built-in feature tests,
  which both Clang and GCC allow with a warning.
- **The lists of the sweep are per operating system.**
- **Four commits**, each also run on the Mac.
