# The finish line — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Close stage 1: the header sweep parses every header of the corpus with subc and has GCC and Clang check the layout, the bit-fields and the enumeration constants subc gives it, on the four targets, with every header the reference rejects recorded; and the parser's cost is reported against Clang's.

**Architecture:** subc gets one more hidden test output, the *bit-field objects*: for each named bit-field two initialized C objects and, in a comment, the bits subc gave the field. The sweep (`utils/sweep-system-headers.py`) gets a `--parse` mode: for each header whose preprocessed text is `same`, subc parses the original inclusion once (diagnostics on stderr; assertions and objects on stdout), and each reference compiler compiles the preprocessed text followed by both to assembler. A failed `_Static_assert` is a layout or constant difference; the bytes of the objects give the bits of each field. The new code is a module of its own next to the script; what the sweep shares with `check_layout_assertions.py` moves to a third.

**Tech Stack:** C11 as the project builds it; Python 3.8 or later; GCC 13 (`gcc`, `aarch64-linux-gnu-gcc`) and Clang 18 on Linux; Apple clang 21 on the Mac.

**Spec:** `doc/superpowers/specs/2026-12-19-parser-declarations-design.md`: goal 8, "What the finish line on Linux includes", "The driver", "Testing" (the header sweep, bit-fields, benchmarks), "The build order" part 8.

**Measured before planning** (a scratch prototype of the two paths over the whole Linux sweep, at the tip of part 7):

| | x86-64 | AArch64 |
|---|---|---|
| headers `same` in the preprocessor sweep | 1212 | 1181 |
| accepted by GCC 13 and by Clang 18 | 1180 | 1148 |
| of these, subc: no error, no warning | 1180 | 1148 |
| headers with a failed assertion, either compiler | 0 | 0 |
| assertions compiled | 308,045 | 304,361 |
| rejected by both compilers (none by only one) | 32 | 33 |
| headers with bit-fields / named bit-fields in them | 74 / 790 | 67 / 748 |

On the Mac, with subc and Apple clang through the channel: arm64 1226 headers and x86-64 1221 parse clean, 181 and 183 are rejected by Apple clang too; the assertions of the first 150 of each hold, and the run over all of them is on its way. So the parser is not expected to need work; the bit-fields of headers are unmeasured. If Task 3 finds a difference, it is fixed in subc, in a commit of its own, with a test that does not need the header.

**Decided before planning** (rulings):
- **GCC's `_FloatN` keywords.** glibc's `bits/floatn-common.h` declares `typedef float _Float32;` for a compiler that is not GCC, which subc says it is not; the text is then not C to GCC, where `_Float32` is a keyword. For GCC only, the identifiers `_Float16`, `_Float32`, `_Float64`, `_Float128`, `_Float32x`, `_Float64x`, `_Float128x` are renamed (prefix `subc_`) in the text and in what is appended to it, outside string and character literals. Without this GCC would reject every header that includes them, which would leave the corpus for a reason that is not theirs. The prototype did this; Clang gets the text unchanged.
- **A reference "rejects" a header** when it fails on the preprocessed text alone. The corpus is what every reference accepts (GCC and Clang on Linux, Apple clang on macOS).
- **Rejections are recorded** in `utils/sweep-rejected.txt` (Linux) and `utils/sweep-rejected-macos.txt`, per target and per compiler version. A run whose target and compiler have no recorded line fails, and says how to record them; it is not skipped in silence.
- **Clang-only differences on Linux.** An assertion or a bit-field that Clang refutes and GCC confirms is an oracle disagreement: printed and counted, not a failure (subc follows GCC there). What GCC refutes is a failure, and so is what only Clang checks (`clang: ` messages).
- **The two values of a field.** All ones, and 1. The bits of all ones must be contiguous and as many as the width; 1 must set the lowest of them. That is what `utils/measure-layout.py` measures for the fixtures.
- **The benchmarks' inputs stay outside the repository**, as those of the preprocessor; the numbers go into the research document.

## Global Constraints

- **Never `cd`.** Stay in the project root; use relative paths.
- Follow `doc/CodingStyle.md` and `CLAUDE.md`: plain C, doc-comments on every function, field and type, private fields end in `_`, the `xmalloc` family or the compilation's arena. `CLAUDE.md`'s Commands and Layout sections are updated in the task that adds an option, a file or a mode.
- `c99core`: no mutable global state, no process-wide state, no host `__int128`; the new output goes into a caller's `StringBuffer`, never to a `FILE *`.
- The build uses `-Wall -Wextra -Werror`: zero warnings with gcc, clang and Apple clang 21.
- **The preprocessor sweep without `--parse` does not change**: same options, same output, same exit status. `tests/sweep/test_sweep.py`'s existing cases pass unedited.
- Python: 3.8 or later, standard library only, no bytecode written into the tree (`-B`); the scripts run on Linux and on macOS.
- **Memory and time:** every compiler run a script makes has a timeout and, on Linux, `RLIMIT_AS` of 4,000,000,000 bytes (not a sanitized subc: `check_layout_assertions.py` has the test for one); every run by hand on generated or large input is `timeout 60 prlimit --as=4000000000 ...`.
- **FileCheck tests pin `--target=`** whenever their output depends on it, and check the exit status where they expect no diagnostic.
- Run `./utils/format.sh` before each commit. No line over 100 columns, except RUN and CHECK lines.
- Comments and the names of tests describe the code; they do not refer to a plan, task, review, part, stage or section.
- Prove that each new test can fail: break the code, see it fail, restore. Say what you broke in the report.
- After every commit: the gcc build and the clang build have no warning and all tests pass with both; the ASan+UBSan suite is clean before each task's last commit (configure a build of your own under `/tmp` with `-DCMAKE_C_FLAGS="-fsanitize=address,undefined -fno-sanitize-recover=all"`).
- Commit only your task's files with `git add <paths>`. Commit messages: `Area: Summary`, ending with `Co-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>`.

Commands:

```bash
cmake --build cmake-build-debug
ctest --test-dir cmake-build-debug --output-on-failure
python3 utils/run-filecheck-tests.py --build-dir cmake-build-debug --source-dir . tests/filecheck
python3 -B tests/sweep/test_sweep.py          # see tests/CMakeLists.txt for its arguments
```

## Review Focus

- **A check that passes because it checked nothing:** no assertion or object written, the wrong section of the output parsed, the reference stopping before the appended text, an object missing from the assembler output, a reference that is not for the target. Each must be a failure, and the totals (headers, assertions, bit-fields) are printed.
- **A header that changes how the appended text compiles:** a `#pragma GCC poison` of a name the appended text uses, `#pragma GCC diagnostic error`, a deprecated or unavailable type (`__attribute__((unavailable))` makes a use an error), a declaration named like an appended object. An error that is not a failed assertion, in the appended text, is an *oracle failure* reported apart, never taken for a layout difference nor for a rejection.
- **Bit-fields the objects must reach or leave out:** in anonymous members, in members of unnamed record type and arrays of them, `_Bool`, enumeration-typed, `__int128`, one bit wide and signed, in packed records, in unions, in a record with a flexible array member, in an over-aligned one; unnamed and zero-width ones left out.
- **Versions:** a recorded rejection for another compiler version is ignored; for this one it must still be rejected (a stale line fails); a promised header that is rejected fails even if it is recorded.
- **Failure of subc on a header** (an error, a warning, a crash, a timeout, both streams used at once) is a failure of the run with subc's first diagnostic, even where the reference's own run would have been fine or slow.

---

### Task 1: The bit-field objects

**Files:**
- Modify: `src/LayoutAssert.h`, `src/LayoutAssert.c`, `src/DriverOptions.h`, `src/DriverOptions.c`, `src/subc.c`, `CLAUDE.md` (the test-only options)
- Test: `tests/filecheck/bit-field-objects.check.c`, rows in the unit test of the driver options if there is one for `-Xsubc-layout-asserts`

**Interfaces:**
- Consumes: the walk of `LayoutAssert.c` (`assertDecl()`, `assertMembers()`: names, paths, each record once).
- Produces: `void LayoutAssert_printBitFields(Sema *s, StringBuffer *out);` and the hidden driver option `-Xsubc-bit-field-objects`, valid where `-Xsubc-layout-asserts` is, and together with it (the assertions first). The text, nothing at all after an error:

```
# 1 "subc-bit-fields"
const struct S subc_ones_0 = {.a.b = -1}; /* 35 3 struct S a.b */
const struct S subc_one_0 = {.a.b = 1};
```

  One pair of lines per named bit-field, numbered from 0; in the comment the offset of its lowest bit from the start of the type named, in bits, its width, then the type's name and the path, as the assertions spell them. The bit-fields are those of the records whose members the assertions reach, by the same names and paths (through anonymous members by their own names; `m[0].a` through arrays of unnamed records), in the same order. Unnamed bit-fields have none. The marker line is written even when there is no bit-field, so that a reader can tell an empty output from a missing one.

- [ ] **Step 1: Write the failing test** `bit-field-objects.check.c`, for `x86_64-linux-gnu` and `arm64-apple-macos`: a plain structure with `int a:3; unsigned b:5; int :4; int :0; _Bool c:1;`, an anonymous union member with bit-fields, a member of unnamed structure type and an array of one, a typedef-named structure, an enumeration-typed field, a packed record whose field crosses a byte, `unsigned __int128 w:70`, a union, a structure with a flexible array member, a record without bit-fields. CHECK-NEXT lines for the whole output. A second RUN with an error in the file (`-DBAD`) expects no output on stdout and the exit status 1. A third with both options expects the assertions, then the objects.
- [ ] **Step 2: Run it; it fails** (unknown option).
- [ ] **Step 3: Implement.** One walk serves both outputs; do not copy it. The doc-comment of `LayoutAssert.h` describes the format above.
- [ ] **Step 4: Compile the test's output by hand** with `gcc`, `aarch64-linux-gnu-gcc` and `clang` for the Linux targets, and `clang --target=` for the macOS ones (`subc -E` text, then the objects, `-x cpp-output -std=gnu11 -w -S -O0`): all must accept it. Report the bits measured for the `__int128` and the packed field against the comments.
- [ ] **Step 5: Run all tests, update `CLAUDE.md`, commit** (`Sema, driver: Bit-field objects of the translation unit`).

### Task 2: The sweep's acceptance and layout paths

**Files:**
- Create: `utils/reference_compilers.py` (what the sweep and `check_layout_assertions.py` share), `utils/sweep_parse.py` (the new paths)
- Modify: `utils/sweep-system-headers.py` (options, the call, the summary), `tests/layout/check_layout_assertions.py` (imports the shared part; also checks the bit-fields of its inputs), `tests/layout/fake_layout_tools.py`, `tests/layout/test_check_layout_assertions.py`, `tests/sweep/fake_pp.py`, `CLAUDE.md`
- Create: `tests/sweep/test_sweep_parse.py`, registered in `tests/CMakeLists.txt` as `sweep_parse_script`

**Interfaces:**
- Consumes: `-Xsubc-layout-asserts -Xsubc-bit-field-objects` (Task 1); `read_symbols()` and `bits_of()` of `utils/measure-layout.py`, loaded as `check_layout_assertions.py` loads that file; `sweep_one()`'s `Result` (the reference's preprocessed text is `Result.ref.stdout`).
- Produces, for Task 3:
  - `--parse`: turn the two paths on, for every header that is `same`.
  - `--parse-cc COMMAND` (repeated): the reference compilers of the two paths; default the one of `--cc`. Each is identified by its predefined macros (family, architecture, system, `__VERSION__` or the Clang version macros), must be for subc's target (`--subc-arg=--target=`, else the host's), and for a Clang is asked how it types enumeration constants, as `check_layout_assertions.py` does; a `clang: type` line does not go to a Clang with C23's typing.
  - `--rejected FILE`: the recorded rejections, lines `TARGET<TAB>COMPILER<TAB>HEADER<TAB>REASON`, `#` comments; TARGET as subc names it, COMPILER `gcc 13.3.0` or `clang 18.1.3` or `apple-clang 21.0.0`, REASON the compiler's first error without the file's directory.
  - `--write-rejected FILE`: replace the lines of this run's target and compilers in FILE (created if missing) and keep all others, sorted; the run is then judged against the new lines. Nothing is written if anything else failed.

**Judgement, per header that is `same`:**

| result | when | the run |
|---|---|---|
| `rejected` | a reference exits non-zero on the text alone | fails if the header is promised, or not recorded for that target and compiler |
| `refused` | subc exits non-zero, writes to stderr, crashes or times out | fails |
| `layout` | the family that decides refutes an assertion or a bit-field | fails |
| `oracle` | the text alone is accepted, but with the appended text the compiler reports an error that is not a failed assertion, dies, times out, or an object is missing or malformed | fails |
| `disagreement` | Clang refutes what GCC confirms, on Linux, not a `clang: ` line | printed, counted |
| `clean` | none of these | |

A recorded rejection that no longer happens fails the run (a stale line). The other rows are judged only for headers that every reference accepts; what subc says about a rejected header is not judged. After the existing summary line, one more:

```
parsed: 1180 clean, 32 rejected, 0 refused, 0 layout, 0 oracle, 0 disagreements; 308045 assertions, 790 bit-fields
```

A run in which no header was clean, or with 0 assertions, fails.

**How a header is compiled:** the text (renamed for GCC, see the rulings), a new-line, the assertions for that compiler, the objects, as one file, `-x cpp-output -std=gnu11 -w -O0 -S -o FILE`, with no limit on the number of errors (`-fmax-errors=0`, `-ferror-limit=0`); on success the assembler output gives the bits. A failed assertion stops the assembler output, so after a failure whose errors are all failed assertions the objects are compiled without the assertions. Only when the first compilation fails with another error is the text compiled alone, to tell `rejected` from `oracle`.

- [ ] **Step 1: Move the shared part** (the identification of a compiler by its macros, the enumeration probe, the run with a timeout and a memory limit) into `utils/reference_compilers.py`; `check_layout_assertions.py` uses it; its tests pass unedited. Commit.
- [ ] **Step 2: Write `tests/sweep/test_sweep_parse.py`**, with `fake_pp.py` extended to play the references' `-S` and subc's two outputs, driven by the environment as in the existing tests. Cases, each asserting the status and the printed lines: clean with the totals; each row of the judgement table; both references on Linux and Apple clang alone; rejected and recorded, not recorded, recorded for another version only, recorded but accepted, recorded and promised; `--write-rejected` creating, replacing its own lines and keeping the others, and writing nothing after another failure; a `clang: ` assertion refuted by Clang (fails) and not sent to GCC; a plain one refuted by Clang alone (disagreement) and by GCC (fails); a `clang: type` line with a C23 Clang; wrong offset, wrong width, non-contiguous bits, a missing object; no assertions at all; a reference for another target; `_Float32` renamed for GCC, in the text and in the assertions, not inside a string literal, and not for Clang; without `--parse` nothing of this runs.
- [ ] **Step 3: Run it; it fails.**
- [ ] **Step 4: Implement `utils/sweep_parse.py`** and the options. subc runs once per header for both paths.
- [ ] **Step 5: Bit-fields in `check_layout_assertions.py`:** it also asks for the objects and checks the bits of every input with each compiler (the matrix of `tests/layout/fixtures.txt` with the host's compilers, Apple clang on the Mac included), with the recorded differences of `expected.txt` applied to bit-fields as to offsets. Its summary counts them.
- [ ] **Step 6: All tests, `CLAUDE.md` (the commands of the four sweeps with `--parse`, the files), commit** (`utils: Parse the system headers in the sweep`).

### Task 3: The corpus

**Files:**
- Create: `utils/sweep-rejected.txt`, `doc/superpowers/research/2026-12-22-finish-line.md`
- Modify: whatever a difference requires, with a test

**Interfaces:**
- Consumes: Task 2's options.
- Produces: the commands and the expected summaries the Mac round repeats.

- [ ] **Step 1: Run both Linux sweeps** with `--parse` and both references (`--parse-cc gcc --parse-cc clang`; AArch64: `--subc-arg=--target=aarch64-linux-gnu --cc aarch64-linux-gnu-gcc --parse-cc aarch64-linux-gnu-gcc --parse-cc "clang --target=aarch64-linux-gnu"`), a gcc Release subc, `--write-rejected utils/sweep-rejected.txt`. Expected: 1180 and 1148 clean, 32 and 33 rejected, nothing else.
- [ ] **Step 2: Look at every rejection.** Each must be the header's own (a fragment, a missing declaration); a rejection that the sweep's environment or subc's answers cause (a macro subc does not define, a feature it denies) is listed apart in the document with what it would take. A promised header among them is investigated and reported before anything else.
- [ ] **Step 3: Prove the sweep sees a difference:** with a scratch subc whose bit-field allocation is wrong by one bit for fields after an unnamed one, and another whose alignment of `long long` is 4, the sweep fails and names the header and the field. Report the lines; commit nothing of it.
- [ ] **Step 4: Any difference found is fixed in subc**, each in a commit of its own with a unit, layout or FileCheck test that does not need the header.
- [ ] **Step 5: Write the document:** the table of goal 8 per target (headers swept, same, rejected with the reasons grouped, clean, assertions, bit-fields, versions of the compilers and of glibc and the kernel headers), the macOS columns left for the Mac round's numbers. Commit (`utils, doc: The corpus of the parser on Linux`).

### Task 4: The benchmarks

**Files:**
- Modify: `doc/superpowers/research/2026-12-22-finish-line.md`

- [ ] **Step 1: Measure** with gcc Release builds of `master` (the preprocessor's baseline) and of the tip, and Clang 18: `/tmp/ppbench/inc/ifndef/m.c`, `plain.c`, `macro.c`, `cond.c` with `-E` and `-fsyntax-only` (user instructions with `perf stat -e instructions:u`, best wall time of 7, peak memory), and the time to parse the whole clean x86-64 corpus, one process per header, one at a time.
- [ ] **Step 2: Judge.** `-E` within 1% of `master`'s instructions; `-fsyntax-only` on the include benchmark no more instructions than Clang's. Over either: find the cause with `perf`, report, and fix it if the fix is local.
- [ ] **Step 3: Write the table and commit** (`doc: The parser's cost against Clang's`).

### After the tasks

The Mac round runs the two macOS sweeps with `--parse --cc cc` (arm64) and `--cc "cc -arch x86_64"`, writes `utils/sweep-rejected-macos.txt` and returns it; that file and the macOS columns of the document are committed here. The spec's goal 8 is met when all four sweeps end in `SWEEP: OK` with the rejections recorded.
