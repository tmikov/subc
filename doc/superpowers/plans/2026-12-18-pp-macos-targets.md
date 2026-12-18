# The macOS Targets — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** subc knows the two macOS targets, `arm64-apple-macos` and `x86_64-apple-macos`: their descriptions, their names with an optional version, the deployment target, and their predefined macros, which say that subc is GCC 4.2.1 there.

**Architecture:** `Target` gets a second operating system and two more descriptions, which stay constant data. The deployment target is a version next to the description: the lookup reports the version written in a target name, and the function that writes the predefined macros takes one. The driver decides the deployment target from the target name, `-mmacosx-version-min=`, `MACOSX_DEPLOYMENT_TARGET` and a fallback, with a pure function in a module of its own that is unit-tested like `ResourceDir`. The SDK (where it is, its directories, its default deployment target) is the next plan's; this one leaves a place for it.

**Tech Stack:** C11 as the project builds it, CMake + Ninja, the unit-test harness in `tests/unit`, the FileCheck tests, Python 3 for the test runner and the sweep, GCC 13 and Clang 18 as oracles (`clang --target=arm64-apple-macos -dM -E -x c /dev/null` works on Linux).

**Spec:** `doc/superpowers/specs/2026-12-17-pp-macos-headers-design.md`: "Part 3: the macOS targets", "Testing", "Decisions". The spec wins over this plan; report any disagreement.

## Global Constraints

- **Never `cd`.** Stay in the project root; use relative paths.
- Follow `doc/CodingStyle.md` and `CLAUDE.md`: plain C, doc-comments on every function, field and type, private fields end in `_`, allocate with the `xmalloc` family.
- `c99core` and `incsearch` never touch the file system or process-wide state: no `getenv()` outside the driver. The driver is `subc.c`, `DriverOptions.c`, `ResourceDir.c`, `PrintPreprocessed.c` and the module this plan adds.
- The build uses `-Wall -Wextra -Werror`: zero warnings, with gcc and clang. The code is also built with Apple clang 21, which no one can run here: initialize every local whose address is passed to a function taking a pointer to const, and name nothing `TARGET_OS_*` (Apple clang predefines macros with such names; the enumerators of `TargetOS` are `TARGET_SYS_*` for that reason).
- **Code that only a Mac compiles** (`#ifdef __APPLE__`) is written blind. Check its syntax with `clang -std=gnu11 -Wall -Wextra -Werror -fsyntax-only -D__APPLE__ -D__MACH__ -U__linux__ -D__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__=110000 -I src <file>` where that compiles, and say in the report what could not be checked.
- The tests also run on macOS, where the host target is then a macOS one: a test that depends on a target names it with `--target=`. A RUN line of a FileCheck test uses only what BSD and GNU tools share.
- Run `./utils/format.sh` before each commit. No line over 100 columns and no trailing white space, except RUN and CHECK lines of FileCheck tests.
- Comments and the names of tests describe the code. They do not refer to a plan, a task, a table row, a review, a stage or a section of a design document.
- Prove that each new test can fail: break the code it tests, see it fail, restore the code. Say in the task report what you broke.
- Commit only your task's files with `git add <paths>`. Commit messages: `Area: Summary`, ending with `Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>`.
- Message texts are exact; they are in the tables below.
- Every existing test passes without being edited, except the tests a task names.
- No measurable slowdown: Task 3 checks that the existing benchmarks stay within 1% of their instruction counts.

Commands:

```bash
cmake --build cmake-build-debug
./cmake-build-debug/tests/unit/all_tests <pattern>
ctest --test-dir cmake-build-debug --output-on-failure
python3 utils/run-filecheck-tests.py --build-dir cmake-build-debug --source-dir . tests/filecheck
```

## Review Focus

- **A build system that passes what it passes to `cc`:** `--target=arm64-apple-macos14 -mmacosx-version-min=12.3` together (one warning), the option with a Linux target (one warning), the option twice (no warning: the last one counts, and an earlier one is not even checked). None is an error. Task 2.
- **An environment that has `MACOSX_DEPLOYMENT_TARGET` set** (Xcode's build scripts export it): it is used for a macOS target only when neither the target name nor the option names a version, an empty value is ignored, and a malformed value is an error only when the variable is the source used. For a Linux target it is not looked at. Task 2.
- **Old and odd versions:** 10.4, 10.9.5 (four digits: `1095`), 10.9.12 (`1099`), 10.10 (`101000`), 11, 11.0.0, 27.2; and the malformed ones: `9.0`, `14.100`, `14.2.100`, `1.2.3.4`, `13.`, `.5`, `13.x`, the empty string, a version with a sign or a space, a number too long for an `unsigned`. Tasks 1 and 2.
- **Target names that are nearly right:** `arm64-apple-macos-`, `arm64-apple-macosx`, `arm64-apple-darwin23`, `arm64-apple-ios14`, `arm64-macos`, `aarch64-apple-macos14.0`, `ARM64-apple-macos`, a name with a NUL character. Task 1 says which are known.
- **A Linux target is exactly what it was:** its macro text and the driver's behaviour for it do not change by a byte, whatever the environment holds. Tasks 1, 2 and 3.

---

### Task 1: The descriptions, the names and the macros

**Files:**
- Modify: `src/Target.h`, `src/Target.c`, `src/subc.c` (one change: the `<built-in>` buffer is a system header)
- Test: `tests/unit/test_target.c`

**Interfaces:**
- Produces, in `src/Target.h`:

```c
/// A version of an operating system: one to three numbers (14, 12.3, 12.3.1). A part that is
/// not written is 0.
typedef struct TargetVersion {
  /// The first number.
  unsigned major;
  /// The second number.
  unsigned minor;
  /// The third number.
  unsigned patch;
} TargetVersion;

/// Parse a version of macOS: one to three decimal numbers separated by '.', the first at least
/// 10, the second and third at most 99, and nothing else.
/// \return false if \p text is not such a version; \p version is then unchanged.
bool TargetVersion_parse(StringRef text, TargetVersion *version);

/// Like Target_find(), and also report the version written in the name
/// (arm64-apple-macos14.2). \p hasVersion receives whether the name has one.
const Target *Target_findWithVersion(StringRef name, TargetVersion *version, bool *hasVersion);

/// Like Target_writePredefines(), with the deployment target of a macOS target: the oldest
/// version of the system the code is for. NULL means TARGET_MACOS_DEFAULT_VERSION. Ignored for
/// a target that is not macOS.
void Target_writePredefinesFor(
    const Target *target, const TargetVersion *deploymentTarget, StringBuffer *out);
```

  and the constant for the fallback, 11.0.0 (a macro or a `static const`, named `TARGET_MACOS_DEFAULT_VERSION`), the enumerator `TARGET_SYS_MACOS` of `TargetOS`, and `Target_find()` and `Target_writePredefines()` unchanged in signature: `Target_find()` accepts the new names and drops a version, `Target_writePredefines(target, out)` is `Target_writePredefinesFor(target, NULL, out)`.

**The descriptions** (spec, "The descriptions"). Canonical names `arm64-apple-macos` and `x86_64-apple-macos`. Both: LP64, little-endian, plain `char` signed, `wchar_t` is `int`, `wint_t` is `int`, `size_t` is `unsigned long`, `ptrdiff_t`, `intmax_t` and `intptr_t` are `long` (their unsigned counterparts `unsigned long`), `char16_t` is `unsigned short`, `char32_t` is `unsigned int`, `int8_t` to `int32_t` are `signed char`, `short`, `int`, and `int64_t` is `long long`. `long double` is IEEE binary64 in 8 bytes on arm64 and x87 extended in 16 bytes on x86-64.

**The names.** For ARCH one of `arm64`, `aarch64` (AArch64) and `x86_64`, `amd64` (x86-64), these and no others are macOS names:

| Name | Version reported |
|---|---|
| `ARCH-apple-macos`, `ARCH-apple-macosx`, `ARCH-apple-darwin` | none |
| `ARCH-apple-macosVERSION`, `ARCH-apple-macosxVERSION`, with VERSION accepted by `TargetVersion_parse()` | that version |

Everything else is not a known target: another vendor than `apple` or none (`arm64-macos`, `arm64-unknown-macos`), a version after `darwin`, a malformed version (`arm64-apple-macosfoo`, `arm64-apple-macos9`, `arm64-apple-macos14.100`), anything after the version (`arm64-apple-macos14-foo`, `arm64-apple-macos-`), another system (`arm64-apple-ios14`), other letter case, a NUL character. The Linux names are unchanged, and `hasVersion` is false for them.

**The `<built-in>` buffer is a system header.** The macros of a macOS target include `__STDC_NO_THREADS__`, a name the preprocessor reserves: defining it gets the warning `redefining builtin macro` except in a system header (`checkMacroName()` in `src/PPDirective.c`). So `runDirectives()` in `src/subc.c` marks the `<built-in>` buffer, and only it, with `SourceBuffer_setSystemHeader()`; the `<command-line>` buffers stay as they are. It belongs to this task because this task makes a macOS host preprocess that text on every run. A user's redefinition of a target macro still gets its warning in the user's file with the note in `<built-in>` (`tests/filecheck/target-macros.check.c` pins it and passes unedited). In the unit tests, the check that preprocesses a target's macro text runs that text as a buffer of its own marked a system header, and the `#if` checks as a second, ordinary buffer.

**The host.** `Target_getHost()` returns the macOS target of the architecture when the building compiler defines `__APPLE__`, `__LP64__` and `__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__` (which only a macOS target has) with `__aarch64__` or `__x86_64__`. The Linux branches are unchanged.

**The macros.** For `arm64-apple-macos` with the default deployment target, exactly these 113 lines after `#define ` (listed here with the two deployment target macros last; the helper of the test wants its expected lines sorted, so sort the table in the test whatever order the writer uses):

```
_LP64 1;__AARCH64EL__ 1;__APPLE_CC__ 6000;__APPLE__ 1;__BYTE_ORDER__ __ORDER_LITTLE_ENDIAN__;__CHAR16_TYPE__ unsigned short;__CHAR32_TYPE__ unsigned int;__CHAR_BIT__ 8;__DBL_DECIMAL_DIG__ 17;__DBL_DENORM_MIN__ 4.9406564584124654e-324;__DBL_DIG__ 15;__DBL_EPSILON__ 2.2204460492503131e-16;__DBL_HAS_DENORM__ 1;__DBL_MANT_DIG__ 53;__DBL_MAX_10_EXP__ 308;__DBL_MAX_EXP__ 1024;__DBL_MAX__ 1.7976931348623157e+308;__DBL_MIN_10_EXP__ (-307);__DBL_MIN_EXP__ (-1021);__DBL_MIN__ 2.2250738585072014e-308;__DECIMAL_DIG__ __LDBL_DECIMAL_DIG__;__FLT_DECIMAL_DIG__ 9;__FLT_DENORM_MIN__ 1.40129846e-45F;__FLT_DIG__ 6;__FLT_EPSILON__ 1.19209290e-7F;__FLT_EVAL_METHOD__ 0;__FLT_HAS_DENORM__ 1;__FLT_MANT_DIG__ 24;__FLT_MAX_10_EXP__ 38;__FLT_MAX_EXP__ 128;__FLT_MAX__ 3.40282347e+38F;__FLT_MIN_10_EXP__ (-37);__FLT_MIN_EXP__ (-125);__FLT_MIN__ 1.17549435e-38F;__FLT_RADIX__ 2;__GNUC_MINOR__ 2;__GNUC_PATCHLEVEL__ 1;__GNUC_STDC_INLINE__ 1;__GNUC__ 4;__INT16_MAX__ 32767;__INT16_TYPE__ short;__INT32_MAX__ 2147483647;__INT32_TYPE__ int;__INT64_MAX__ 9223372036854775807LL;__INT64_TYPE__ long long int;__INT8_MAX__ 127;__INT8_TYPE__ signed char;__INTMAX_MAX__ 9223372036854775807L;__INTMAX_TYPE__ long int;__INTPTR_MAX__ 9223372036854775807L;__INTPTR_TYPE__ long int;__INT_MAX__ 2147483647;__LDBL_DECIMAL_DIG__ 17;__LDBL_DENORM_MIN__ 4.9406564584124654e-324L;__LDBL_DIG__ 15;__LDBL_EPSILON__ 2.2204460492503131e-16L;__LDBL_HAS_DENORM__ 1;__LDBL_MANT_DIG__ 53;__LDBL_MAX_10_EXP__ 308;__LDBL_MAX_EXP__ 1024;__LDBL_MAX__ 1.7976931348623157e+308L;__LDBL_MIN_10_EXP__ (-307);__LDBL_MIN_EXP__ (-1021);__LDBL_MIN__ 2.2250738585072014e-308L;__LITTLE_ENDIAN__ 1;__LONG_LONG_MAX__ 9223372036854775807LL;__LONG_MAX__ 9223372036854775807L;__LP64__ 1;__MACH__ 1;__ORDER_BIG_ENDIAN__ 4321;__ORDER_LITTLE_ENDIAN__ 1234;__ORDER_PDP_ENDIAN__ 3412;__PTRDIFF_MAX__ 9223372036854775807L;__PTRDIFF_TYPE__ long int;__SCHAR_MAX__ 127;__SHRT_MAX__ 32767;__SIZEOF_DOUBLE__ 8;__SIZEOF_FLOAT__ 4;__SIZEOF_INT__ 4;__SIZEOF_LONG_DOUBLE__ 8;__SIZEOF_LONG_LONG__ 8;__SIZEOF_LONG__ 8;__SIZEOF_POINTER__ 8;__SIZEOF_PTRDIFF_T__ 8;__SIZEOF_SHORT__ 2;__SIZEOF_SIZE_T__ 8;__SIZEOF_WCHAR_T__ 4;__SIZEOF_WINT_T__ 4;__SIZE_MAX__ 18446744073709551615UL;__SIZE_TYPE__ long unsigned int;__STDC_NO_THREADS__ 1;__UINT16_MAX__ 65535;__UINT16_TYPE__ unsigned short;__UINT32_MAX__ 4294967295U;__UINT32_TYPE__ unsigned int;__UINT64_MAX__ 18446744073709551615ULL;__UINT64_TYPE__ long long unsigned int;__UINT8_MAX__ 255;__UINT8_TYPE__ unsigned char;__UINTMAX_MAX__ 18446744073709551615UL;__UINTMAX_TYPE__ long unsigned int;__UINTPTR_MAX__ 18446744073709551615UL;__UINTPTR_TYPE__ long unsigned int;__WCHAR_MAX__ 2147483647;__WCHAR_MIN__ (-__WCHAR_MAX__ - 1);__WCHAR_TYPE__ int;__WINT_TYPE__ int;__aarch64__ 1;__arm64 1;__arm64__ 1;__subc__ 1;__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ 110000;__ENVIRONMENT_OS_VERSION_MIN_REQUIRED__ 110000
```

For `x86_64-apple-macos` the same, except: `__x86_64__ 1`, `__x86_64 1`, `__amd64__ 1` and `__amd64 1` in place of `__aarch64__`, `__AARCH64EL__`, `__arm64__` and `__arm64` (113 lines again); `__SIZEOF_LONG_DOUBLE__ 16`; and the `LDBL` values of the x87 format, which are the ones the x86-64 Linux target already has. These lists are Apple clang 21's own spellings for the macros subc defines there, measured on a Mac, plus the four that are subc's own (`__subc__`, `__WCHAR_MIN__`, `__FLT_EVAL_METHOD__`, and `__STDC_NO_THREADS__` spelled as Clang spells it). Clang 18 on Linux prints the same values for the names it shares (`clang --target=arm64-apple-macos -dM -E -x c /dev/null`): use it to cross-check, not to add names.

**The value of the two deployment target macros** for a version a.b.c: `a * 10000 + b * 100 + c`, except for 10.0 to 10.9, where it has four digits: `1000 + b * 10 + min(c, 9)`. The first number has no upper limit but that of `unsigned`, so the value is computed and printed in 64 bits (widen before multiplying).

| Version | Value |
|---|---|
| 11.0.0 (the default) | `110000` |
| 27.2 | `270200` |
| 12.3.1 | `120301` |
| 10.15 | `101500` |
| 10.10 | `101000` |
| 10.9 | `1090` |
| 10.9.5 | `1095` |
| 10.9.12 | `1099` |
| 10.4 | `1040` |
| 429497 | `4294970000` |

**`TargetVersion_parse()`**: accepted `10`, `10.4`, `11`, `11.0`, `11.0.0`, `14.2`, `12.3.1`, `27.2`, `99.99.99`, `010.04` (leading zeros are digits: 10.4), `4294967295` (the largest `unsigned`); rejected: `4294967296` (one more: no wrap-around), the empty string, `9`, `9.0`, `14.100`, `14.2.100`, `1.2.3.4`, `13.`, `.5`, `13..1`, `13.x`, `+13`, ` 13`, `13 `, `14.-1`, a number of 12 digits (no wrap-around), a text with a NUL character.

- [ ] **Step 1: Write the tests** in `tests/unit/test_target.c`, in its style: the two tables of lines for the macOS targets, checked with the helper the Linux tables use, for the default version and through `Target_writePredefinesFor()` for each row of the value table (only the two macros differ); a Linux target's text is the same with any version passed; the names (known with and without a version, each ARCH spelling, each rejected kind above; `Target_find()` on a versioned name gives the same description as `Target_findWithVersion()`); `TargetVersion_parse()` on both lists; the sizes and types of the two descriptions the way the existing tests check the Linux ones (`checkIntSizes`, the preprocessed check with `#if`); the host test's branch for macOS (written blind).
- [ ] **Step 2: Run them and see them fail.**
- [ ] **Step 3: Implement.** The macros of the operating system and of the compiler subc stands for are written in the `switch` on the operating system; `__LITTLE_ENDIAN__` is macOS's only. Nothing that a Linux target writes changes: the Linux tables of the test pass unedited.
- [ ] **Step 4: Run** `./cmake-build-debug/tests/unit/all_tests target`, then `ctest`.
- [ ] **Step 5: Commit** — `Target: The macOS targets for arm64 and x86-64`.

### Task 2: The driver

**Files:**
- Create: `src/DeploymentTarget.h`, `src/DeploymentTarget.c` (driver code: add it to the `subc` executable in `src/CMakeLists.txt` and, like `ResourceDir.c`, to the unit tests in `tests/unit/CMakeLists.txt`), `tests/unit/test_deployment_target.c` exposing `int test_deployment_target_main(void)` (register it in the three places)
- Modify: `src/DriverOptions.h`, `src/DriverOptions.c`, `src/subc.c`, `utils/run-filecheck-tests.py`, `CLAUDE.md` (the driver's command line in the Commands block)
- Modify: `tests/filecheck/driver-options.check.c`, which pins the help text and the usage line: its checks follow the new text (the target names, the option, the variable)
- Create: `tests/filecheck/macos-target.check.c`, `tests/filecheck/macos-deployment-target.check.c`, and `tests/filecheck/Inputs/macos-bare-sdk/usr/include/bare.h` (one declaration): a constructed SDK without `SDKSettings.json`

**Interfaces:**
- Consumes: Task 1's `TargetVersion`, `TargetVersion_parse()`, `Target_findWithVersion()`, `Target_writePredefinesFor()`, `TARGET_SYS_MACOS`.
- Produces, in `src/DeploymentTarget.h`, a pure function (no `getenv()`, no file, no output: the driver passes what it read and prints what comes back), which the next plan extends with the SDK's default:

```c
/// What can name the deployment target of a macOS target, in the order of precedence.
typedef struct DeploymentTargetSources {
  /// The --target= argument as written (for the warning), or NULL if the target is the host's.
  const char *targetOption;
  /// Whether the target name has a version, and that version.
  bool hasNameVersion;
  TargetVersion nameVersion;
  /// The last -mmacosx-version-min= or -mmacos-version-min= argument as written, or NULL.
  const char *minVersionOption;
  /// The value of MACOSX_DEPLOYMENT_TARGET, or NULL if it is not set.
  const char *environment;
  /// Whether the SDK names a default deployment target, and that version.
  bool hasSdkVersion;
  TargetVersion sdkVersion;
} DeploymentTargetSources;

/// Decide the deployment target of a macOS target from \p sources.
/// \param version Receives the deployment target on success.
/// \param warning Receives a warning to print, or stays empty.
/// \param error Receives the error if the function returns false.
/// \return false if the source that decides is malformed.
bool DeploymentTarget_resolve(
    const DeploymentTargetSources *sources,
    TargetVersion *version,
    StringBuffer *warning,
    StringBuffer *error);

/// Write the warning for a deployment target option given for a target that is not macOS, or
/// for no target.
/// \param minVersionOption The option as written.
void DeploymentTarget_describeUnused(const char *minVersionOption, StringBuffer *warning);
```

**The rules** (spec, "The deployment target"). The first source that is present decides; the ones after it are not looked at:

1. the version in the target name;
2. the option (its last occurrence);
3. the variable, unless it is empty;
4. the SDK's default (`hasSdkVersion`; the driver passes false in this plan);
5. 11.0.0.

| Situation | Result |
|---|---|
| name with a version and the option, whatever the option's value | the name's version, and the warning `overriding '-mmacosx-version-min=12.3' option with '--target=arm64-apple-macos14'` (both as written) |
| the option decides and its value is not a version | error `invalid version number in '-mmacosx-version-min=bogus'` |
| the option decides and has no value | error `missing version number in '-mmacosx-version-min='` (Apple clang 21's text; Clang 18 says "invalid" here too) |
| the variable decides and is not a version | error `invalid version number in 'MACOSX_DEPLOYMENT_TARGET=bogus'` |
| the variable is malformed but the name or the option decides | no error, no warning about it |
| the variable is set to the empty string | as if it were not set |

**The driver:**

- `--target=<name>` uses `Target_findWithVersion()`; the last `--target=` decides the target, and with it whether there is a version from a name. An unknown name is the existing error `Error: unknown target '<name>'`.
- `-mmacosx-version-min=<v>` and `-mmacos-version-min=<v>` are accepted for every target; the last one counts.
- For a macOS target the driver reads `MACOSX_DEPLOYMENT_TARGET` with `getenv()` (in `subc.c`, where `SOURCE_DATE_EPOCH` is read), calls `DeploymentTarget_resolve()`, prints a warning as `Warning: <text>` and an error as `Error: <text>` on stderr, in the form of the driver's other messages, and stops with status 1 after an error. The version goes to `Target_writePredefinesFor()`.
- For a target that is not macOS, and for no target: the variable is not read, and the option's value is not checked; if the option was given, the driver prints `Warning: argument unused during compilation: '<the option as written>'` (Clang's words) and goes on.
- **When this happens:** once, in `main()`, after the command line has been parsed without an error and before the date is found and anything of the source is read. So after `-h`, and after an error of the command line (an unknown option, no source file), none of these messages is printed; and a warning of this kind comes before every diagnostic of the preprocessor, the ones about `-D` options included.
- Under `-undef` nothing of this changes: the deployment target is resolved (an error is an error) and the unused option is warned about, although no macro shows the result.
- **The `<built-in>` buffer is marked a system header** (`SourceBuffer_setSystemHeader()`), and only it, not the `<command-line>` buffers: the text of a macOS target defines `__STDC_NO_THREADS__`, a name the preprocessor reserves and warns about outside a system header.
- The help text of `-h` names the new target names, the option and the variable.
- `utils/run-filecheck-tests.py` removes `MACOSX_DEPLOYMENT_TARGET` and `SDKROOT` from the environment it gives every test (the second for the next plan), so that the machine's settings cannot change a result; a test that wants one sets it in its RUN line.

- [ ] **Step 1: Write the unit tests** of `DeploymentTarget_resolve()`: each of the five sources deciding alone; every pair in precedence order (the earlier one wins); each row of the table with its exact warning or error text; a malformed later source ignored; the `-mmacos-version-min=` spelling in the texts as written. And of `DeploymentTarget_describeUnused()`: the text above without the `Warning: ` prefix, for both spellings of the option.
- [ ] **Step 2: See them fail, implement the module, see them pass.**
**Every RUN line of the two FileCheck tests below that names a macOS target also has `-nostdinc -isysroot %S/Inputs/macos-bare-sdk`.** Nothing in this plan looks at the sysroot of a macOS target, but the next plan makes subc search for the SDK and take the default deployment target from it; with the SDK named and without settings, and with no default directories asked for, these tests then give the same results on every host. The tables leave the two options out.

- [ ] **Step 3: `tests/filecheck/macos-target.check.c`:** with `-E --target=arm64-apple-macos` and with `--target=x86_64-apple-macos` (whole-output bracket, stderr included, status 0): a line of macro names that expands to their values (`__APPLE__ __MACH__ __GNUC__ __GNUC_MINOR__ __GNUC_PATCHLEVEL__ __APPLE_CC__ __LP64__ __SIZEOF_LONG_DOUBLE__ __WINT_TYPE__ __INT64_TYPE__ __STDC_NO_THREADS__` and the architecture's names, the other architecture's staying unexpanded), `#if 'a' - 'b' < 0` taking the signed branch on both, `__linux__` and `__clang__` staying unexpanded, and nothing on stderr (no warning for `__STDC_NO_THREADS__`). A second RUN with `-dM`: the `#define` lines of the two deployment target macros with `110000`, `#define __STDC_NO_THREADS__ 1`, and nothing on stderr. A third: `--target=x86_64-linux-gnu -dM` has no line with `__APPLE__`, `__GNUC__` or `__STDC_NO_THREADS__`. A fourth: with `-undef --target=arm64-apple-macos`, `__APPLE__` and `__STDC_NO_THREADS__` stay unexpanded.
- [ ] **Step 4: `tests/filecheck/macos-deployment-target.check.c`:** one source line `__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__`, preprocessed with `-E` under each of these, each printing its two values, its stderr and its status. The variable is set in the RUN line (`MACOSX_DEPLOYMENT_TARGET=13.1 %subc ...`):

| Command line (after `-E`) and environment | Values | stderr | Status |
|---|---|---|---|
| `--target=arm64-apple-macos` | `110000 110000` | empty | 0 |
| `--target=arm64-apple-macos14.2` | `140200 140200` | empty | 0 |
| `--target=x86_64-apple-macosx10.9.5` | `1095 1095` | empty | 0 |
| `--target=arm64-apple-macos -mmacosx-version-min=12.3` | `120300 120300` | empty | 0 |
| `--target=arm64-apple-macos -mmacosx-version-min=12.3 -mmacos-version-min=13` | `130000 130000` | empty | 0 |
| `--target=arm64-apple-macos -mmacosx-version-min=bogus -mmacos-version-min=13` (the earlier one is not checked) | `130000 130000` | empty | 0 |
| `--target=arm64-apple-macos14 -mmacosx-version-min=12.3` | `140000 140000` | `Warning: overriding '-mmacosx-version-min=12.3' option with '--target=arm64-apple-macos14'` | 0 |
| `--target=arm64-apple-macos14 -mmacosx-version-min=bogus` | `140000 140000` | the same warning with `bogus` | 0 |
| variable `13.1`, `--target=arm64-apple-macos` | `130100 130100` | empty | 0 |
| variable `13.1`, `--target=arm64-apple-macos -mmacosx-version-min=12.3` | `120300 120300` | empty | 0 |
| variable `13.1`, `--target=arm64-apple-macos14` | `140000 140000` | empty | 0 |
| variable empty, `--target=arm64-apple-macos` | `110000 110000` | empty | 0 |
| variable `bogus`, `--target=arm64-apple-macos` | no output | `Error: invalid version number in 'MACOSX_DEPLOYMENT_TARGET=bogus'` | 1 |
| variable `bogus`, `--target=arm64-apple-macos -mmacosx-version-min=12` | `120000 120000` | empty | 0 |
| `--target=arm64-apple-macos -mmacosx-version-min=bogus` | no output | `Error: invalid version number in '-mmacosx-version-min=bogus'` | 1 |
| `--target=arm64-apple-macos -mmacosx-version-min=` | no output | `Error: missing version number in '-mmacosx-version-min='` | 1 |
| `--target=arm64-apple-macos -undef -mmacosx-version-min=bogus` | no output | the same error with `bogus` | 1 |
| variable `bogus`, `--target=x86_64-linux-gnu -mmacosx-version-min=12.3` | the two names unexpanded | `Warning: argument unused during compilation: '-mmacosx-version-min=12.3'` | 0 |
| `--target=x86_64-linux-gnu -mmacosx-version-min=bogus`, and the same with `-mmacosx-version-min=` | the two names unexpanded | the same warning with the option as written, and no error | 0 |
| `--target=aarch64-linux-gnu -undef -mmacosx-version-min=12.3` | the two names unexpanded | `Warning: argument unused during compilation: '-mmacosx-version-min=12.3'` | 0 |
| `--target=x86_64-linux-gnu -mmacosx-version-min=12.3` and no source file | no output | `Error: source file not specified` only | 1 |
| `--target=arm64-apple-macos14 -mmacosx-version-min=12.3 -D__STDC__=2` | `140000 140000` | first the `Warning: overriding ...` line, then the preprocessor's warning for the `-D` in `<command-line>` | 0 |
| `--target=arm64-apple-macosfoo`, and `--target=arm64-apple-darwin23`, and `--target=arm64-apple-macos9` | no output | `Error: unknown target '<the name>'` | 1 |
| `--target=arm64-apple-darwin` | `110000 110000` | empty | 0 |
| `--target=arm64-apple-macos14 --target=arm64-apple-macos -mmacosx-version-min=12.3` (the last `--target=` has no version) | `120300 120300` | empty | 0 |

- [ ] **Step 5: See both FileCheck tests fail** before the driver's change, **implement,** see them pass. Prove that the runner's change works: a test whose result would change with `MACOSX_DEPLOYMENT_TARGET=10.9` exported in the calling shell passes with it exported.
- [ ] **Step 6: Run** `ctest` and all FileCheck tests; also once with `MACOSX_DEPLOYMENT_TARGET=bogus SDKROOT=/nonexistent` exported in the calling shell: everything still passes.
- [ ] **Step 7: Update** the help text and `CLAUDE.md`'s command line of the driver (`[-mmacosx-version-min=<version>]`).
- [ ] **Step 8: Commit** — `driver: The macOS targets and their deployment target`.

### Task 3: subc's headers for the new targets, the sweep and the measurements

**Files:**
- Create: `tests/filecheck/macos-own-headers.check.c`

**Interfaces:**
- Consumes: the targets and the driver of Tasks 1 and 2. No code of the compiler changes.

- [ ] **Step 1: `tests/filecheck/macos-own-headers.check.c`:** subc's real headers through the default resource directory, with `-nostdlibinc`, as the existing test of the own headers does for the Linux targets (find it under `tests/filecheck/` and follow it), for `--target=arm64-apple-macos` and `--target=x86_64-apple-macos`: the expansion of every `LDBL_*` macro of `float.h` and of `FLT_EVAL_METHOD`, `DECIMAL_DIG`, and from `stddef.h` the types `size_t`, `ptrdiff_t`, `wchar_t` (through a line such as `typedef` lines in the output), compared with values written in the test: on arm64 the `long double` values are those of `double` with the suffix `L` (`LDBL_MANT_DIG` 53, `LDBL_MAX` `1.7976931348623157e+308L`, `LDBL_EPSILON` `2.2204460492503131e-16L`, `LDBL_DIG` 15, `LDBL_DECIMAL_DIG` 17), on x86-64 those of the x87 format (64, `1.18973149535723176502e+4932L`, `1.08420217248550443401e-19L`, 18, 21). `max_align_t` is not checked here: its definition for macOS comes with the next plan. Status 0 and nothing on stderr.
- [ ] **Step 2: Prove it can fail** (give the arm64 target the x87 format temporarily), and restore.
- [ ] **Step 3: The sweep.** Build a Release subc under `/tmp` and run the four native sweeps of `CLAUDE.md`, each with `--promised utils/sweep-promised.txt --expected utils/sweep-expected.txt`. Expected: unchanged, 1211 same / 1 different / 173 skipped for x86-64 and 1180 / 1 / 168 for AArch64, `SWEEP: OK` four times. Also compare `subc -E -dM` of an empty file for `--target=x86_64-linux-gnu` and `--target=aarch64-linux-gnu` between the commit before this plan's first commit and the tip: byte for byte the same. Report the four lines and the two comparisons.
- [ ] **Step 4: Benchmarks.** As in the earlier plans: Release builds of the commit before this plan's first commit and of the tip under `/tmp` (a worktree for the baseline, removed afterwards); `/tmp/ppbench/measure.sh <binary>` for both from inside `/tmp/ppbench` (in a subshell), and the include benchmark trees. Report every instruction count. Required: each within 1% of the baseline.
- [ ] **Step 5: Run everything** and **commit** — `tests: subc's own headers for the macOS targets`.
