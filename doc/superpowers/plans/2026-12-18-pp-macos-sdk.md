# The macOS SDK — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** `subc -E file.c` on a Mac reads the headers of the SDK that `cc` uses, with no options: subc finds the SDK, searches its directories in Clang's order, takes the default deployment target from it, and its own headers are right for macOS.

**Architecture:** The search library learns the default directories of a macOS target. A new driver module holds what can be tested on every host about the SDK (running a tool and collecting its output, judging what `xcrun` printed, reading the default deployment target out of `SDKSettings.json`); the only code a Mac alone compiles is the call that names `/usr/bin/xcrun`. The driver chooses the sysroot (`-isysroot`, `--sysroot`, `SDKROOT`, then `xcrun` on a Mac), warns when there is none, and asks the SDK for the deployment target only when nothing else names one. `stddef.h` gets macOS's `max_align_t`. The sweep script tells the reference compiler to answer "no" where subc does, and has lists for macOS; the sweep itself runs on a Mac.

**Tech Stack:** C11 as the project builds it, CMake + Ninja, the unit-test harness in `tests/unit`, the FileCheck tests, Python 3 for the test runner and the sweep, GCC 13 and Clang 18 as oracles. `posix_spawn()` (POSIX; used on every host by the unit tests, by the driver only on macOS).

**Spec:** `doc/superpowers/specs/2026-12-17-pp-macos-headers-design.md`: "Part 4: the SDK", "Testing", "Decisions". The spec wins over this plan; report any disagreement.

## Global Constraints

- **Never `cd`.** Stay in the project root; use relative paths.
- Follow `doc/CodingStyle.md` and `CLAUDE.md`: plain C, doc-comments on every function, field and type, private fields end in `_`, allocate with the `xmalloc` family.
- `c99core` and `incsearch` never touch process-wide state: no `getenv()`, no process started, outside the driver; `incsearch` reaches the file system only through its `FileAccess`. The driver is `subc.c`, `DriverOptions.c`, `ResourceDir.c`, `DeploymentTarget.c`, `PrintPreprocessed.c` and the module this plan adds.
- The build uses `-Wall -Wextra -Werror`: zero warnings, with gcc and clang. The code is also built with Apple clang 21, which no one can run here: initialize every local whose address is passed to a function taking a pointer to const, and name nothing `TARGET_OS_*`.
- **Code that only a Mac compiles** (`#ifdef __APPLE__`) is written blind. Keep it as small as it can be (everything else is compiled and tested everywhere, the code that starts a process too), check its syntax with `clang -std=gnu11 -Wall -Wextra -Werror -fsyntax-only -D__APPLE__ -D__MACH__ -U__linux__ -I src <file>` (for a file that includes `<mach-o/dyld.h>`, add `-I /tmp/xtest-subc/fake` if that directory exists, or say that the check could not be made), and say in the report what could not be checked. It is built and run on a Mac after the plan's last task.
- The tests also run on macOS, where the host target is a macOS one and `xcrun` would find the machine's SDK. The FileCheck runner gives every test `SDKROOT` set to a constructed SDK without settings and no `MACOSX_DEPLOYMENT_TARGET` (Task 3), so a test that names nothing gets the same result on every host; a test about having no SDK sets `SDKROOT=` and `DEVELOPER_DIR=/nonexistent` in its RUN line. **With no SDK the sysroot is empty, and the directories `/usr/local/include` and `/usr/include` of the machine are searched if they exist** (as for Linux, and as Clang does): a test of that case pins the warning, subc's own directory and the absence of every constructed SDK from the list, and must pass whether or not the machine has those two directories. A RUN line uses only what BSD and GNU tools share.
- Run `./utils/format.sh` before each commit. No line over 100 columns and no trailing white space, except RUN and CHECK lines of FileCheck tests.
- Comments and the names of tests describe the code. They do not refer to a plan, a task, a table row, a review, a stage or a section of a design document.
- Prove that each new test can fail: break the code it tests, see it fail, restore the code. Say in the task report what you broke.
- After every commit the tree builds without warnings with gcc and with clang, and all tests pass with both.
- Commit only your task's files with `git add <paths>`. Commit messages: `Area: Summary`, ending with `Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>`.
- Message texts are exact; they are in the tables below.
- Every existing test passes without being edited, except the tests a task names.
- Nothing changes for a Linux target: its directories, its macros, and the driver's output for it are what they were. Task 5 measures it.

Commands:

```bash
cmake --build cmake-build-debug
./cmake-build-debug/tests/unit/all_tests <pattern>
ctest --test-dir cmake-build-debug --output-on-failure
python3 utils/run-filecheck-tests.py --build-dir cmake-build-debug --source-dir . tests/filecheck
```

## Review Focus

- **A Mac whose developer tools are set up unusually:** `SDKROOT` set to a path that does not exist, to a relative path, to `/`, to the empty string, to the name of an SDK; `xcrun` missing, failing, printing nothing, printing two lines, printing a relative path or `/`. In each case subc either uses a directory that exists or goes on without an SDK after one warning; it never fails and never uses a path it did not check. A tool that writes more than is kept is read to its end, not left blocked; subc waits for the tool as `cc` waits for it, without a limit of time. Tasks 2 and 3.
- **An SDK without settings, or with settings subc cannot use** (no `SDKSettings.json`; a file that is not JSON, is cut off, has no `DefaultDeploymentTarget` at the top level, has it only nested, has it as a number): the deployment target falls back on 11.0, with one warning when the file exists and none when it does not, and never with an error. Tasks 2 and 3.
- **A build that names everything, and a command line that is wrong:** with `-isysroot` and a deployment target given (it is naming the SDK that saves the process: without `-isysroot`, `--sysroot` or a usable `SDKROOT`, `xcrun` is asked on a Mac whatever else is given, as `cc` asks it), subc starts no process, reads no settings file and no variable's value can change its output. A command line with an error (an unknown option, no source file, a malformed deployment target) is rejected before any SDK is looked for: no process, no warning about an SDK. Task 3.
- **`-nostdinc` and `-nostdlibinc` with a macOS target:** no SDK directory is searched; no warning about a missing SDK; the deployment target is still decided the same way. Task 3.
- **Linux is untouched:** `--sysroot`, `-isysroot`, the five default directories and the driver's messages for a Linux target are byte for byte what they were, and `SDKROOT` means nothing there. Tasks 1, 3 and 5.

---

### Task 1: The default directories of a macOS target

**Files:**
- Modify: `src/IncludeDefaults.h` (the file comment and the function's comment), `src/IncludeDefaults.c`
- Test: `tests/unit/test_include_defaults.c`

**Interfaces:**
- `IncludeDefaults_add()` keeps its signature.

**The rule** (spec, "The default directories"). For a target whose operating system is macOS (`TARGET_SYS_MACOS`), at the end of the system group, in this order:

1. `<sysroot>/usr/local/include`
2. `<resourceDir>/include`, if there is a resource directory
3. `<sysroot>/usr/include`

With `INCLUDE_DEFAULTS_OWN` only the second. An empty sysroot gives `/usr/local/include` and `/usr/include`, as for Linux. The paths are joined as for Linux (one `/`, not doubled). Directories that do not exist are dropped by `IncludeSearch`, as always. The Linux list and the list of a NULL target are unchanged.

- [ ] **Step 1: Write the tests** in `tests/unit/test_include_defaults.c`, in its style, for both macOS targets (`arm64-apple-macos`, `x86_64-apple-macos`; the lists are the same for both): with a sysroot and a resource directory, all three existing (the order above); only some existing; an empty sysroot; a sysroot that ends in `/`; no resource directory; `INCLUDE_DEFAULTS_OWN`; after directories of the command line (`-isystem` first, the defaults after); a macOS target does not get the Linux directories (`usr/include/<name>`, `usr/<name>/include`) even when they exist in the file system, and a Linux target does not get a different order.
- [ ] **Step 2: Run them and see them fail** (today a macOS target gets only the resource directory).
- [ ] **Step 3: Implement.**
- [ ] **Step 4: Run** `./cmake-build-debug/tests/unit/all_tests include_defaults`, then `ctest` and the FileCheck tests.
- [ ] **Step 5: Commit** — `incsearch: The default directories of a macOS target`.

### Task 2: What every host can test about the SDK

**Files:**
- Create: `src/MacosSdk.h`, `src/MacosSdk.c` (driver code: add it to the `subc` executable in `src/CMakeLists.txt` and, like `ResourceDir.c` and `DeploymentTarget.c`, to the unit tests in `tests/unit/CMakeLists.txt`), `tests/unit/test_macos_sdk.c` exposing `int test_macos_sdk_main(void)` (register it in the three places)

**Interfaces:**
- Produces, in `src/MacosSdk.h`, two pure functions (no file, no environment, no process, no output) and one that runs a program:

```c
/// Judge what `xcrun --show-sdk-path` printed: the path of the SDK is its first line, without
/// the new-line, if that line is an absolute path other than "/", nothing but an optional final
/// new-line follows it, and no character of it is a NUL.
/// \param output What was read from the standard output of xcrun.
/// \param path Receives the path on success (initialized; its contents are replaced).
/// \return false if the output is not such a path; \p path is then empty.
bool MacosSdk_parseXcrunOutput(StringRef output, StringBuffer *path);

/// Find the default deployment target in the text of an SDKSettings.json: the value of the
/// member "DefaultDeploymentTarget" of the top-level object, if it is a string that
/// TargetVersion_parse() accepts.
/// \param json The text of the file.
/// \param version Receives the version on success.
/// \return false if the text is not a JSON object, has no such member at its top level, or the
///   member's value is not such a string.
bool MacosSdk_parseSettings(StringRef json, TargetVersion *version);

/// The most bytes of a tool's output that MacosSdk_runTool() accepts.
#define MACOS_SDK_TOOL_OUTPUT_MAX (64 * 1024)

/// Run a program and collect what it writes to its standard output. The program is started by
/// its path (PATH is not searched) with the environment of this process, its standard input
/// and its standard error connected to /dev/null, and is waited for without a limit of time.
/// No signal handler is installed and no signal mask or disposition is changed.
/// \param path The path of the executable.
/// \param argv The arguments, argv[0] first, ended by NULL.
/// \param output Receives the output on success (initialized; its contents are replaced).
/// \return true if the program was started, wrote no more than MACOS_SDK_TOOL_OUTPUT_MAX
///   bytes, and exited normally with status 0; otherwise false, and \p output is empty.
bool MacosSdk_runTool(const char *path, char *const argv[], StringBuffer *output);
```

**`MacosSdk_parseXcrunOutput()`:**

| Output | Result |
|---|---|
| `/Library/Developer/CommandLineTools/SDKs/MacOSX.sdk` and a new-line | that path |
| the same without the new-line | that path |
| a path with spaces in it, and a new-line | that path, spaces kept |
| empty; only a new-line | false |
| `relative/path` and a new-line; `MacOSX.sdk` | false |
| `/` and a new-line | false |
| two lines (`/a` new-line `/b` new-line) | false |
| a line, a new-line, and more text without a new-line | false |
| a path that ends in a carriage return before the new-line | false (it is not a path of this system) |
| a path with a NUL character in it | false |

**`MacosSdk_parseSettings()`** is a scanner that knows the structure of JSON and nothing else: objects, arrays, strings with their escapes, and the other values, which must be `true`, `false`, `null` or a number in JSON's grammar. It finds the first member named `DefaultDeploymentTarget` directly in the top-level object. The real file has that name three times, twice inside other objects, so a search for the text would not do.

| Text | Result |
|---|---|
| `{"Version":"27.2","DefaultDeploymentTarget":"27.2","MaximumDeploymentTarget":"27.2.99"}` | 27.2.0 |
| the member after a nested object that has a member of the same name with `"13.1"`: `{"SupportedTargets":{"macosx":{"DefaultDeploymentTarget":"13.1"}},"DefaultDeploymentTarget":"27.2"}` | 27.2.0 |
| only nested: `{"SupportedTargets":{"DefaultDeploymentTarget":"13.1"}}` | false |
| inside an array of objects at the top level | false |
| white space and new-lines between all tokens | found |
| a string value before it that contains `"DefaultDeploymentTarget":"1.0"` with the quotes escaped (`\"`) | not fooled: the real member is found |
| a string value before the member that ends in an escaped backslash, (the JSON text `"x\\"`: quote, `x`, two backslashes, quote), and one with the escapes `\/` and `\u0041`: `{"a":"x\\","b":"\/\u0041","DefaultDeploymentTarget":"27.2"}` | 27.2.0 (the string ends at its real closing quote) |
| the member's name written with an escape, the JSON text `{"\u0044efaultDeploymentTarget":"27.2"}` (backslash, `u0044`, then `efaultDeploymentTarget`), and the value written so, `"14\u002e2"` | found: the escapes of the names of the top-level object and of the member's value are decoded; an escape that JSON does not have, or a raw control character in any string, makes the text malformed (false) |
| the value is a number (`27.2`), `null`, an object, or an array | false |
| the value is a string that is not a version (`"latest"`, `"9.0"`, `""`) | false |
| the member twice at the top level | the first |
| `{}`; the empty text; `not json`; `[1,2]`; `"string"` | false |
| the text cut off: in a string, after a name, after `:`, inside a nested object | false |
| text after the closing `}` of the top-level object | found if it is only JSON white space; false otherwise. The whole object is scanned: a text cut off after the member, a malformed member after it, or a bare value that is not `true`, `false`, `null` or a JSON number gives false |
| a UTF-8 byte-order mark before `{` | found |
| a document of the SDK's shape, built by the test: about 10 KB on one line, the top-level object with string, number, `true`/`false`/`null` members, an object `"SupportedTargets"` of two objects that each have `"DefaultDeploymentTarget":"13.1"`, arrays of strings and an array of objects in them, strings with `\"` and `\\` in them, and after all that the top-level `"DefaultDeploymentTarget":"27.2"` | 27.2.0 |
| values nested exactly `MACOS_SDK_JSON_MAX_DEPTH` (64) deep before the member, counting the top-level object as 1: `{"a":[[...]],"DefaultDeploymentTarget":"27.2"}` with 63 `[` | 27.2.0 |
| the same with 64 `[` (one level more than the limit) | false |
| the same with 10,000 `[`, closed or cut off | false, no crash: the scanner counts the nesting in a loop and does not recurse |
| a text of 1 MB (a long string member, then nested objects and arrays within the limit) with the member at the end | found |

The limit of nesting is the constant `MACOS_SDK_JSON_MAX_DEPTH` (64) in `src/MacosSdk.h`: a value nested deeper than that before the member is found makes the result false.

**`MacosSdk_runTool()`** is plain POSIX, compiled on every host:

- `pipe()`; an end whose descriptor is lower than 3 is moved up with `fcntl(fd, F_DUPFD_CLOEXEC, 3)` and the old one closed (subc may have been started with a standard descriptor closed, and a `dup2()` of a descriptor onto itself would leave it close-on-exec); both ends are close-on-exec (`fcntl(F_SETFD, FD_CLOEXEC)`: macOS has no `pipe2()`).
- File actions of `posix_spawn()` (not `posix_spawnp()`): open `/dev/null` for reading on 0 and for writing on 2, `dup2()` the write end onto 1. The environment is `environ`.
- The parent closes the write end right after the spawn, whether it succeeded or not, and reads the read end to its end: a read interrupted by a signal (`EINTR`) is repeated; any other read error ends the reading and makes the result false. It keeps at most `MACOS_SDK_TOOL_OUTPUT_MAX` bytes and reads and discards the rest, so that the program is never left blocked on a full pipe; more than the limit makes the result false.
- It then closes the read end and waits with `waitpid(pid, ...)`, repeated on `EINTR`. The result is true only if `waitpid()` returned that process, it exited normally (`WIFEXITED`) with status 0, and nothing above made it false. A `waitpid()` that fails otherwise (`ECHILD`, when the process that embeds or started subc ignores `SIGCHLD`) makes the result false; the dispositions of signals are not changed to avoid it.
- Every descriptor it opened is closed on every path, and a started program is always waited for (no zombie), also after a read error.

| Program (each run as `/bin/sh -c '<script>'` unless a path is given) | Result |
|---|---|
| `printf '/a/b\n'` (in the script: one backslash and `n`, which `printf` turns into a new-line) | true, output `/a/b` and a new-line |
| `exit 3`; `printf x; exit 1` | false, output empty |
| the path `/nonexistent/tool`; the path of a directory; the path of a file without execute permission | false |
| `kill -9 $$` (the program ends by a signal, not by an exit) | false |
| `echo e >&2` | true, output empty, and nothing reaches the standard error of the test (check with a pipe in place of descriptor 2 in a forked child) |
| `cat` (reads its standard input) | true, output empty: the input is `/dev/null`, so it does not wait |
| `exec 1>&-; exit 0` | true, output empty |
| `head -c 65536 /dev/zero` | true, 65,536 bytes |
| `head -c 65537 /dev/zero`; `head -c 1048576 /dev/zero` | false, and the call returns (the output is read to its end) |
| any of the first rows, called in a forked child of the test in which descriptors 0 and 1, then 0, 1 and 2, were closed first | the same result (the child reports it through its exit status) |
| `printf '/a/b\n'`, called in a forked child in which `SIGCHLD` is ignored (`signal(SIGCHLD, SIG_IGN)`) | false, and it returns: the system reaps the program itself, `waitpid()` fails with `ECHILD`, and a status that was never received must not count as an exit with 0 |
| 100 calls of the first row, then 100 calls with the path `/nonexistent/tool`, then 100 of `exit 3` | no descriptor is left open: the set of open descriptors among 0 to 255 (`fcntl(fd, F_GETFD)` succeeds) is the same before and after each hundred; and no child is left to wait for (`waitpid(-1, NULL, WNOHANG)` fails with `ECHILD`) |

- [ ] **Step 1: Write the unit tests** for the three tables.
- [ ] **Step 2: See them fail, implement, see them pass.** The scanner has no recursion: it counts the nesting in a loop.
- [ ] **Step 3: Run** `ctest`, the FileCheck tests, and the clang build with its unit tests.
- [ ] **Step 4: Commit** — `driver: MacosSdk: running a tool, the output of xcrun and the settings of an SDK`.

### Task 3: The driver finds and uses the SDK

**Files:**
- Modify: `src/MacosSdk.h`, `src/MacosSdk.c` (the part that starts `xcrun`), `src/subc.c`, `src/DriverOptions.h`, `src/DriverOptions.c` (the help text), `utils/run-filecheck-tests.py`
- Modify: `tests/filecheck/driver-options.check.c` (the help text)
- Create: `tests/filecheck/macos-sdk.check.c`, `tests/filecheck/macos-sdk-settings.check.c`, `tests/filecheck/macos-sdk-headers.check.c`, `tests/filecheck/macos-host.check.c`, and their inputs under `tests/filecheck/Inputs/macos-sdk/` (an SDK with settings and headers), `tests/filecheck/Inputs/macos-sdk-bad/`, `macos-sdk-malformed/` and `macos-sdk-unreadable/` (settings that are not usable)
- Existing tests that this task may have to touch, and why, are in Step 6

**Interfaces:**
- Consumes: Task 1's directories; Task 2's `MacosSdk_runTool()`, `MacosSdk_parseXcrunOutput()` and `MacosSdk_parseSettings()`; `DeploymentTarget_resolve()` with its `hasSdkVersion`/`sdkVersion` sources and the deciding source it reports (`src/DeploymentTarget.h`).
- Produces, in `src/MacosSdk.h`:

```c
/// Ask `/usr/bin/xcrun --show-sdk-path` for the SDK (see MacosSdk_runTool()). On a host that is
/// not macOS this does nothing and returns false.
/// \param path Receives the path (see MacosSdk_parseXcrunOutput()) on success.
/// \return false if xcrun could not be started, did not exit with status 0, or printed
///   something else than such a path.
bool MacosSdk_askXcrun(StringBuffer *path);
```

- Produces, in `IncludeOptions` (`src/DriverOptions.h`): `bool hasSysroot`, true if `--sysroot` or `-isysroot` was given, also with an empty directory (`--sysroot=`, `-isysroot ''`); `sysroot` keeps its meaning.

**Choosing the sysroot** (spec, "Finding the SDK"). For a macOS target, the first of:

1. `-isysroot <dir>`, as given, an empty directory too;
2. `--sysroot=<dir>`, as given, an empty directory too;
3. the value of `SDKROOT`, if it is an absolute path other than `/` to a directory that exists;
4. on a macOS host, `MacosSdk_askXcrun()`, if the path it gives is a directory that exists.

If none gives one, the sysroot is empty. An option that was given is the choice whatever its directory is (`IncludeOptions::hasSysroot`): after `--sysroot=` or `-isysroot ''` the sysroot is empty, `SDKROOT` is not looked at and `xcrun` is not asked. For a target that is not macOS, and for no target, nothing of this happens: the sysroot is what the two options say, as today, and `SDKROOT` is not read.

- A sysroot that does not exist simply contributes no directory. For a macOS target, a `-isysroot` at which nothing exists also gets `Warning: no such sysroot directory: '<dir>'`, as in Clang; `--sysroot` gets no warning.
- Whether a path is a directory that exists is asked of the file system by the driver (`stat()`), not of the search library.
- `MacosSdk_askXcrun()` under `#ifdef __APPLE__`: `MacosSdk_runTool()` with the path `/usr/bin/xcrun` and the arguments `xcrun` and `--show-sdk-path`, then `MacosSdk_parseXcrunOutput()` on what it collected; both must succeed. On other hosts the function body is `return false;`. These few lines are the only code of this plan that Linux does not compile.
- **The warning.** When no step gave a sysroot for a macOS target (no option was given, and neither the variable nor `xcrun` named a directory) and the default directories were asked for (neither `-nostdinc` nor `-nostdlibinc`), the driver prints once, on every host: `Warning: no macOS SDK found; use -isysroot or set SDKROOT`.

**The order in `main()`**, for a macOS target, after the command line was parsed without an error (so nothing of this happens for `-h`, an unknown option, a missing argument or no source file: `DriverOptions_init()` has ended the run), the same for `-c` and `-E`:

1. The deployment target is decided from the target name, the option and the variable, as today (`resolveDeploymentTarget()` in `src/subc.c`, `DeploymentTarget_resolve()` with `hasSdkVersion` false): only the source that decides is checked, so a malformed option under a target name with a version, or a malformed variable under either, is still not an error. Its warning is printed as today. **An error ends the run here**, before any SDK is looked for: no variable `SDKROOT` read, no process, no warning about an SDK.
2. The sysroot is chosen (above); the warning about no SDK is printed here.
3. If the source that decided in step 1 is the fallback and the sysroot is not empty, the settings of the SDK are read (below); their warning is printed here.
4. The source file, as today. (The date, `SOURCE_DATE_EPOCH`, is checked between steps 1 and 2: an error in it ends the run before any SDK is looked for.)

So the diagnostics come in this order: the deployment target's own warning, the warning about no SDK, the warning about the settings, then everything of the preprocessor.

**The SDK's default deployment target** (spec, "The SDK's default deployment target"). In step 3 the driver reads `<sysroot>/SDKSettings.json`:

| The file | Result |
|---|---|
| does not exist | the fallback 11.0.0, no message |
| `MacosSdk_parseSettings()` gives a version | that version (resolve again with `hasSdkVersion`, or use it directly) |
| exists (a file or anything else of that name) but cannot be read, or `MacosSdk_parseSettings()` fails | the fallback, after `Warning: SDK settings were ignored: '<path of the file>' could not be parsed` |

When the target name, the option or the variable decides, the file is not opened. The path in the warning is the sysroot as chosen, one `/`, and `SDKSettings.json`.

**The runner** (`utils/run-filecheck-tests.py`): it now sets `SDKROOT` for every test to the absolute path of `tests/filecheck/Inputs/macos-bare-sdk` under its `--source-dir` (the constructed SDK without settings), where it removed the variable before, and still removes `MACOSX_DEPLOYMENT_TARGET`. It also gets the feature `macos` for `REQUIRES:` when it runs on macOS (`sys.platform == "darwin"`).

**Inputs.** `tests/filecheck/Inputs/macos-sdk/`: `SDKSettings.json` with `"Version":"26.1"`, a nested `"DefaultDeploymentTarget":"13.1"` inside `"SupportedTargets"`, and the top-level `"DefaultDeploymentTarget":"25.3"` (distinct values, so a test shows which one was read); `usr/include/sdk.h` and `usr/local/include/local.h`, each declaring one variable; `usr/include/sys/like_sdk.h`, a header written the way the SDK writes its own:

```c
#ifndef LIKE_SDK_H
#define LIKE_SDK_H
#if !defined(__GNUC__) || __GNUC__ < 4
#error unsupported compiler
#endif
#if defined(__has_feature) && __has_feature(modules)
int uses_modules;
#endif
#if __has_attribute(swift_name)
int has_swift_name;
#endif
#ifndef MIN_REQUIRED
#if defined(__has_builtin)
#if __has_builtin(__is_target_os)
#define MIN_REQUIRED 1
#elif __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__
#define MIN_REQUIRED __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__
#endif
#endif
#endif
#ifndef __has_attribute
#define __has_attribute(x) 0
#endif
#if __has_include(<sdk.h>)
#import <sdk.h>
#endif
#import <sdk.h>
#pragma mark - Don't stop here
#if !defined(__has_extension) || !__has_extension(define_target_os_macros)
#if __APPLE__ && __MACH__
#define TARGET_OS_MAC 1
#endif
#endif
#if __has_attribute(availability)
int has_availability;
#endif
int min_required = MIN_REQUIRED, os_mac = TARGET_OS_MAC;
#endif
```

(The tests of `__has_attribute` before any fallback and of `defined(__has_builtin)` are the two forms that made 72 headers of the real SDK differ before subc had the two tests built in.)

`tests/filecheck/Inputs/macos-sdk-bad/SDKSettings.json`: `{"Version":"26.1","SupportedTargets":{"DefaultDeploymentTarget":"13.1"}}` (the member only nested), with an empty `usr/include/` made trackable by one header. `tests/filecheck/Inputs/macos-sdk-malformed/SDKSettings.json`: the text `{"Version":"26.1","DefaultDeploymentTarget":"25.` and nothing after it (cut off in a string; no final new-line). `tests/filecheck/Inputs/macos-sdk-unreadable/SDKSettings.json/keep.txt`: a directory where the file should be, kept in git by the file in it, so that the settings exist and cannot be read on every host and for every user.

- [ ] **Step 1: `tests/filecheck/macos-sdk.check.c`** — the search list of `-E -v` on an empty-enough source, stderr and stdout and the status pinned, for `--target=arm64-apple-macos` unless said otherwise. `SDK` is `%S/Inputs/macos-sdk`, `BARE` is `%S/Inputs/macos-bare-sdk`; the resource directory is the default one (its `include` is printed as a path ending in `/lib/subc/include`):

| Command line and environment | The `#include <...>` list, and stderr otherwise |
|---|---|
| `-isysroot SDK` | `SDK/usr/local/include`, the own directory, `SDK/usr/include`, in this order |
| `--target=x86_64-apple-macos -isysroot SDK` | the same |
| `--sysroot=SDK` | the same |
| `-isysroot SDK --sysroot=BARE`, and `--sysroot=BARE -isysroot SDK` | SDK's three (the `-isysroot` wins) |
| `SDKROOT=SDK` | SDK's three |
| `SDKROOT=SDK --sysroot=BARE` | the own directory and `BARE/usr/include` (an option wins over the variable) |
| `SDKROOT=SDK -isysroot BARE` | the same |
| nothing (the runner's `SDKROOT` is the bare SDK) | the own directory and `BARE/usr/include` |
| `-isysroot SDK -nostdlibinc` | only the own directory |
| `-isysroot SDK -nostdinc` | empty list |
| `-isysroot SDK -isystem %S/Inputs/macos-bare-sdk/usr/include` | that directory first, then SDK's three |
| `SDKROOT= DEVELOPER_DIR=/nonexistent` | **no SDK:** stderr starts with `Warning: no macOS SDK found; use -isysroot or set SDKROOT`; the list has the own directory, no line that contains `macos-sdk` or `macos-bare-sdk`, and otherwise only the machine's `/usr/local/include` and `/usr/include` where they exist (do not pin those two: `CHECK-NOT` for the constructed SDKs between the list's first and last line, `CHECK` for the own directory) |
| `SDKROOT=/nonexistent/sdk DEVELOPER_DIR=/nonexistent` | no SDK, as in the row above |
| `SDKROOT=Inputs DEVELOPER_DIR=/nonexistent` (a relative path that may or may not exist) | no SDK |
| `SDKROOT=/ DEVELOPER_DIR=/nonexistent` | no SDK: the warning is what shows that `/` was not taken for an SDK |
| `SDKROOT=%S/Inputs/macos-sdk/SDKSettings.json DEVELOPER_DIR=/nonexistent` (a file, not a directory) | no SDK |
| `SDKROOT= DEVELOPER_DIR=/nonexistent -nostdinc`, and the same with `-nostdlibinc` | no warning; the list is empty, or has only the own directory |
| `SDKROOT= DEVELOPER_DIR=/nonexistent -isysroot /nonexistent/sdk` | `Warning: no such sysroot directory: '/nonexistent/sdk'` (as Clang; for `-isysroot` only, not for `--sysroot`, not for a path that is a file, also with `-nostdinc`) and no warning about no SDK (the option names one); only the own directory |
| `SDKROOT=SDK --sysroot=`, `SDKROOT=SDK -isysroot ''`, and `SDKROOT=SDK --sysroot=BARE -isysroot ''` | nothing of `SDK` or `BARE` in the list, and no warning about no SDK: an option given with an empty directory is the choice; with `-isysroot ''` the warning `no such sysroot directory: ''`, as Clang gives it (the list is the own directory and what the machine has, as for no SDK) |
| `SDKROOT= DEVELOPER_DIR=/nonexistent -mmacosx-version-min=bogus` | exactly `Error: invalid version number in '-mmacosx-version-min=bogus'`, status 1: no warning about an SDK before a command line error |
| `SDKROOT= DEVELOPER_DIR=/nonexistent MACOSX_DEPLOYMENT_TARGET=bogus` | exactly the error of the variable that `tests/filecheck/macos-deployment-target.check.c` pins, status 1, no warning about an SDK |
| `SDKROOT= DEVELOPER_DIR=/nonexistent` with `-h`; with no source file; with an unknown option `-frobnicate` | what each prints today for a macOS target, with no warning about an SDK |
| `SDKROOT= DEVELOPER_DIR=/nonexistent --target=arm64-apple-macos14 -mmacosx-version-min=12.3` | the warning `overriding '-mmacosx-version-min=12.3' option with '--target=arm64-apple-macos14'` first, the warning about no SDK second |
| `--target=x86_64-linux-gnu`, with `SDKROOT=SDK` and `--sysroot=%S/Inputs/sysroot` | exactly what the existing Linux test of `--sysroot` pins for that tree (look at it under `tests/filecheck/`); nothing of `SDK` |

  A last run includes `<sdk.h>` and `<local.h>` with `-isysroot SDK` and prints both declarations, status 0.

- [ ] **Step 2: `tests/filecheck/macos-sdk-settings.check.c`** — one source line `__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__`, `-E -nostdinc --target=arm64-apple-macos`, values, stderr and status pinned (`BAD` is `%S/Inputs/macos-sdk-bad`):

| Command line and environment | Value | stderr |
|---|---|---|
| `-isysroot SDK` | `250300` | empty |
| `--sysroot=SDK`, and `SDKROOT=SDK` | `250300` | empty |
| `-isysroot BARE` (no settings file) | `110000` | empty |
| `-isysroot BAD` | `110000` | `Warning: SDK settings were ignored: '<BAD>/SDKSettings.json' could not be parsed` (match the path with a pattern that ends in `macos-sdk-bad/SDKSettings.json'`) |
| `-isysroot %S/Inputs/macos-sdk-malformed` | `110000` | the same warning, with that directory's path |
| `-isysroot %S/Inputs/macos-sdk-unreadable` (the settings are a directory) | `110000` | the same warning, with that directory's path |
| `-isysroot BAD -mmacosx-version-min=12.3` | `120300` | empty (the file is not read) |
| `MACOSX_DEPLOYMENT_TARGET=13.1 -isysroot SDK` | `130100` | empty |
| `MACOSX_DEPLOYMENT_TARGET=13.1 -isysroot BAD` | `130100` | empty (the file is not read) |
| `--target=arm64-apple-macos14 -isysroot BAD` | `140000` | empty (the file is not read) |
| `-isysroot SDK -undef` | the name unexpanded | empty |
| `-isysroot BAD -undef` | the name unexpanded | the warning about the settings (`-undef` does not keep the deployment target from being decided) |
| `-isysroot SDK`, with `-nostdlibinc` in place of `-nostdinc` | `250300` | empty |
| `SDKROOT= DEVELOPER_DIR=/nonexistent` | `110000` | empty (`-nostdinc`: no warning about the SDK) |
| `--target=x86_64-linux-gnu --sysroot=BAD` | the name unexpanded | empty |

- [ ] **Step 3: `tests/filecheck/macos-sdk-headers.check.c`** — `#include <sys/like_sdk.h>` with `-E -isysroot SDK`, for both macOS targets, the whole output pinned line by line with its markers: no `uses_modules`, no `has_swift_name`, no `has_availability`, no `#pragma` line, the text of `sdk.h` once, and the last line `int min_required = 250300, os_mac = 1;`; nothing on stderr, status 0. A second run with `--target=x86_64-linux-gnu --sysroot=SDK -I SDK/usr/include`: the `#error unsupported compiler` (Linux targets do not say they are GCC), status 1.
- [ ] **Step 4: `tests/filecheck/macos-host.check.c`**, with `// REQUIRES: macos` — on a Mac, with the variables set in the RUN lines:
  - The SDK is the one `xcrun` names. In one RUN line: `sdk=$(SDKROOT= /usr/bin/xcrun --show-sdk-path); echo "xcrun=$?"` (the variable emptied for `xcrun` too: with the runner's value it would only repeat it); then `out=$(SDKROOT= %subc -E -v %s 2>&1); echo "status=$?"` on a source that includes `<stdio.h>` and declares one variable after it; then `echo "$out" | grep -F -x " $sdk/usr/include"; echo "sdk-line=$?"` (the search list prints each directory after one space), `echo "$out" | grep -c 'Warning:'`, and `echo "$out" | grep` for the declaration. Pinned: `xcrun=0`, `status=0`, the line of the SDK's directory and `sdk-line=0`, the count `0`, the declaration.
  - `SDKROOT= DEVELOPER_DIR=/nonexistent %subc -E -v` on an empty source: the warning `Warning: no macOS SDK found; use -isysroot or set SDKROOT`, a search list without a `/usr/include` line of an SDK, status 0.
  - The default deployment target is the one the machine's SDK names. In one RUN line: the expected value computed from the SDK's own file, `python3 -c 'import json,sys; v=(json.load(open(sys.argv[1]))["DefaultDeploymentTarget"].split(".")+["0","0"])[:3]; print("want=%d%02d%02d" % tuple(map(int,v)))' "$sdk/SDKSettings.json"` with `sdk` as above (every SDK that a Mac of this decade has names 11.0 or later, so the six-digit form is the right one), then `SDKROOT= %subc -E -nostdinc` on the one line `got=__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__`, with `2>&1`. Compare in the shell (`[ "$want" = "$got" ]` on the two extracted numbers, then `echo "same=$?"`) and pin `same=0` and that subc printed no `Warning:`.
- [ ] **Step 5: See the new tests fail, implement, see them pass.** Then show by runs under `strace -f -e trace=execve,openat,stat,newfstatat` (Linux; put the outputs' relevant lines in the report) that with `--target=arm64-apple-macos -isysroot SDK` subc starts no process and, of the settings, opens exactly `SDK/SDKSettings.json`; that with each of `-mmacosx-version-min=12.3`, `MACOSX_DEPLOYMENT_TARGET=13.1` and `--target=arm64-apple-macos14` added it does not open or stat that file; and that with `-mmacosx-version-min=bogus` it touches nothing under `SDK` at all.
- [ ] **Step 6: The existing tests.** Run `ctest` and all FileCheck tests. Then think through, and where it can be simulated try, what a macOS host changes for the FileCheck tests that run `%subc` without `--target=`: there the host target is a macOS one, the runner's `SDKROOT` names the bare SDK, and the search list gets `<bare SDK>/usr/include` as one more system directory (its `usr/local/include` does not exist). A test that prints the search list of the host with `-v` and pins all of it (find them with `grep -l -- ' -v' tests/filecheck/*.check.c` and read each) must say `-nostdlibinc`, `-nostdinc` or `--target=` so that its list is the same on both hosts; change those RUN lines and say which. Simulate the Mac's host on Linux for this check with a build under `/tmp` whose `Target_getHost()` is forced to return the arm64 macOS target (a one-line change in a copy of the source tree, never in the repository), and run the whole FileCheck suite against it with the runner: report every test that fails there and why, and fix the ones that fail for the reason above.
- [ ] **Step 7: Update** the help text (`--sysroot`, `-isysroot`: for a macOS target they name the SDK; the environment section gets `SDKROOT`; the deployment target's option, which says "the default is 11.0" today: the default is the one the SDK names, and 11.0 without one), and `tests/filecheck/driver-options.check.c` with it.
- [ ] **Step 8: Commit** — `driver: subc finds the macOS SDK`.

### Task 4: subc's own headers on macOS

**Files:**
- Modify: `lib/include/stddef.h`, `tests/headers/probe.c`, `tests/CMakeLists.txt`, `tests/filecheck/macos-own-headers.check.c`

**The change** (spec, "subc's own headers"). In `stddef.h`, where `max_align_t` is defined: with `__APPLE__` defined it is `typedef long double max_align_t;`, as in Clang; otherwise the structure it is today. Nothing else in the seven headers changes.

- `tests/headers/probe.c`: under `__APPLE__` it asserts `_Generic` that `max_align_t` is `long double` (so the size and the alignment are the compiler's own on both architectures); otherwise the two assertions it has today (32 and 16).
- `tests/CMakeLists.txt`: the test `own_headers_compile` is registered on Linux as today. On macOS (`CMAKE_SYSTEM_NAME STREQUAL "Darwin"`, compiler `AppleClang` or `Clang`) two tests are registered, `own_headers_compile_arm64` and `own_headers_compile_x86_64`, the same command with `-arch arm64` and `-arch x86_64` (Apple clang checks syntax for either on any Mac). Written blind: keep it to what the Linux registration already does.
- `tests/filecheck/macos-own-headers.check.c`: the lines that skipped `max_align_t` now pin it: `typedef long double max_align_t;` for both macOS targets, with `CHECK-NEXT` through the whole block. Add a run for `--target=x86_64-linux-gnu` showing the structure is still there (or point to the existing Linux test if it pins it already; say which).

- [ ] **Step 1: Change the FileCheck test and the probe, see the FileCheck test fail.**
- [ ] **Step 2: Implement.** Check the probe on Linux with both compilers (the ctest test), and its macOS branch with `clang --target=arm64-apple-macos -std=c11 -fsyntax-only -nostdinc -isystem lib/include tests/headers/probe.c` and the same for `x86_64-apple-macos`: Clang 18 checks syntax for these targets on Linux without an SDK, since the probe includes only subc's headers. Report both runs.
- [ ] **Step 3: Run** `ctest` and the FileCheck tests.
- [ ] **Step 4: Commit** — `lib: max_align_t is long double on macOS`.

### Task 5: The sweep on macOS, the documentation and the measurements

**Files:**
- Modify: `utils/sweep-system-headers.py`, `tests/sweep/test_sweep.py`, `tests/sweep/fake_pp.py` if the tests need it, `utils/sweep-expected.txt`
- Create: `utils/sweep-promised-macos.txt`, `utils/sweep-expected-macos.txt`
- Modify: `CLAUDE.md`

**The script** (spec, "The checks on a Mac"):

1. **The reference answers "no" where subc does.** In every mode (`--native`, `--predef`, `--predef-from-cc`, `--predef-from-subc`), the reference's input includes a generated header, `no-features.h`, **first**, before `constants.h` and the predefined macros (it is the first entry of the reference's list in `Inputs`), and subc's input does not. For each of six names it has `#undef NAME` and `#define NAME(x) 0`: the feature tests that subc answers "no" to (`__has_feature`, `__has_extension`, `__has_builtin`, `__has_attribute`) and the ones the references have and subc does not (`__has_cpp_attribute`, `__has_c_attribute`). It gives the reference subc's defaults and nothing more: a `--predef` file that defines one of the names comes after it and reaches both sides, so both then answer what the file says. GCC 13 and Clang 18 both take these lines and only warn on stderr (measured: `undefining "__has_builtin"`, `undefining builtin macro`), which the script does not compare. The list of names is one constant of the script, documented in its header comment.
2. **`--exclude PATTERN`**, repeatable: a pattern in the syntax of `--glob`, relative to a scanned directory; a header that matches one is not swept, unless it is promised or expected. The macOS sweep leaves out `c++/**`.
3. **Lists per system.** The script does not choose lists; the command line names them. The two new files are the macOS ones.

`utils/sweep-promised-macos.txt` — the headers that must be the same on macOS, one per line with `#` comments as in the Linux file: the C11 headers that macOS has, `assert.h complex.h ctype.h errno.h fenv.h float.h inttypes.h iso646.h limits.h locale.h math.h setjmp.h signal.h stdalign.h stdarg.h stdbool.h stddef.h stdint.h stdio.h stdlib.h stdnoreturn.h string.h tgmath.h time.h wchar.h wctype.h` (not `threads.h`, `uchar.h`, `stdatomic.h`: the SDK has none), and the POSIX headers `unistd.h fcntl.h pthread.h dirent.h sched.h semaphore.h termios.h poll.h grp.h pwd.h glob.h regex.h dlfcn.h libgen.h strings.h syslog.h sys/types.h sys/stat.h sys/socket.h sys/mman.h sys/time.h sys/wait.h sys/select.h sys/ioctl.h sys/resource.h sys/uio.h sys/un.h sys/utsname.h netinet/in.h netinet/tcp.h arpa/inet.h netdb.h`. Every one of them was the same for arm64 and x86-64 in the last measurement on a Mac. `utils/sweep-expected-macos.txt` — the header comment of the Linux file and no entry: the measurement on a Mac after this task fills it if it has to.

- [ ] **Step 1: Write the tests** in `tests/sweep/test_sweep.py`, in its style, with the fake compilers:
  - in each of the four modes, the reference's input includes `no-features.h` before `constants.h` and before the predefined macros, and subc's does not; with a `--predef` file that defines `__has_feature(x)` as `1`, both sides answer 1 and the header is the same; a header that asks `#if __has_feature(x)` and one that asks `#if __has_builtin(x)` are the same when the fake reference would otherwise answer 1 (teach `fake_pp.py` what it needs for that: a built-in answer of 1 for these names unless they are defined);
  - `--exclude`: a header under an excluded directory is not swept; one that is also promised is, and so is one that is listed as expected; the pattern syntax (`c++/**`, `sys/*.h`); two `--exclude` options;
  - a list file with no entry but comments is read as empty.
- [ ] **Step 2: See them fail, implement, see them pass** (`ctest -R sweep_script`).
- [ ] **Step 3: The Linux sweeps.** First show with the real compilers that the definitions take effect: a header with `#if __has_builtin(__builtin_expect)` and `#if __has_attribute(noreturn)` swept with `--cc gcc` and with `--cc clang` is the same as subc's. Then build a Release subc under `/tmp` and run the four native sweeps of `CLAUDE.md`. With the reference answering "no" to `__has_builtin`, glibc's `stdbit.h` may now be the same: the script then fails because the header is listed as expected. If so, remove its line from `utils/sweep-expected.txt` (the file then has only its comment) and run again. Report the four lines of counts before and after, and every header whose verdict changed with the script's change: each must be explained by a feature test (show the line of the header that asks it). If a header becomes different, do not list it: report it.
- [ ] **Step 4: A dry run of the macOS command on Linux,** to show that the options work together (the result itself means nothing here): `python3 -B utils/sweep-system-headers.py --subc <release subc> --subc-arg=--target=arm64-apple-macos --subc-arg=-isysroot --subc-arg=tests/filecheck/Inputs/macos-sdk --native --cc "clang --target=arm64-apple-macos" --glob '**/*.h' --exclude 'c++/**' --promised /dev/null --expected utils/sweep-expected-macos.txt`. It sweeps the three headers of the constructed SDK and subc's own seven; report the output. If `--subc-arg` cannot carry an option and its separate argument this way, use the joined form (`--subc-arg=-isysroot<dir>`) and say so in `CLAUDE.md`.
- [ ] **Step 5: `CLAUDE.md`:** the first paragraph (subc's preprocessor reads the system headers of Linux and of macOS; on macOS it says it is GCC 4.2.1 and answers "no" to every `__has_feature`); the driver's command line (nothing new but what the earlier tasks added: check it against `subc -h`); a block for the macOS sweep, run on a Mac (`--native --cc cc --glob '**/*.h' --exclude 'c++/**' --promised utils/sweep-promised-macos.txt --expected utils/sweep-expected-macos.txt`, and for x86-64 `--subc-arg=--target=x86_64-apple-macos --cc "cc -arch x86_64"`), with one sentence on what the script tells the reference; the Layout section: `MacosSdk.c` among the driver's files, `IncludeDefaults` (the default directories of a target: Linux's and macOS's), `lib/include/` ("no `#if` on the architecture; one `#ifdef __APPLE__`"), the `utils/` lists, `tests/filecheck` (the runner sets `SDKROOT`, the `REQUIRES: macos` feature).
- [ ] **Step 6: Benchmarks.** As in the earlier plans: Release builds of the commit before this plan's first commit and of the tip under `/tmp` (a worktree for the baseline, removed afterwards); `/tmp/ppbench/measure.sh <binary>` for both from inside `/tmp/ppbench` (in a subshell), and the include benchmark trees. Report every instruction count. Required: each within 1% of the baseline. Also compare `subc -E -dM` and `subc -E -v` of an empty file for both Linux targets between the baseline and the tip: byte for byte the same (the paths of the two build trees aside).
- [ ] **Step 7: Run everything** and **commit** — `utils, doc: The sweep of the macOS SDK; subc reads the system headers of macOS`.

### After the last task: the round on the Mac

Not a task for an implementer: the controller of this plan runs it through the gist channel to the agent on the Mac, after the reviews of the code, and the part is not finished before it is green (spec, "The checks on a Mac" and the last paragraph of part 4). The request names the commit and asks for:

1. The Debug, Release and sanitizer builds without a warning, `ctest` in each (one more unit test program than before, `macos_sdk`, and the two new tests `own_headers_compile_arm64` and `own_headers_compile_x86_64`), the FileCheck tests with the four new files (`macos-host.check.c` runs only there), the templates.
2. The first build and run of the code written blind: `MacosSdk_askXcrun()`, the Darwin branch of `tests/CMakeLists.txt`, the `REQUIRES: macos` test.
3. With no options at all: `subc -E -v` on an empty file (the SDK is `xcrun`'s; of the three directories those that exist, in their order), `subc -E -dM` (the deployment target is the one the SDK's settings name, checked against the file and not against `cc`, whose default is capped at the host's version; and with both given the same deployment target, `-mmacosx-version-min=` with that value, every macro that subc defines has the value `cc` gives it, but for subc's own five lines, `__FLT_EVAL_METHOD__`, `__STDC_NO_ATOMICS__`, `__STDC_VERSION__`, `__WCHAR_MIN__` and `__subc__`: subc defines fewer macros than `cc`, by design), and the same with `MACOSX_DEPLOYMENT_TARGET` set in the environment, with `SDKROOT` set to the SDK, to a name (`macosx`), to a path that does not exist, and with `DEVELOPER_DIR=/nonexistent`.
4. The native sweep for arm64 (`--native --cc cc`) and for x86-64 (`--subc-arg=--target=x86_64-apple-macos --cc "cc -arch x86_64"`), each with `--glob '**/*.h' --exclude 'c++/**' --promised utils/sweep-promised-macos.txt --expected utils/sweep-expected-macos.txt`: `SWEEP: OK`, and the counts.
5. The three programs preprocessed by subc with no options, compiled from its output by `cc`, and run.

Failures are fixed here and the round repeated. The counts of the sweeps and of the tests on the Mac go into the commit message of the part.
