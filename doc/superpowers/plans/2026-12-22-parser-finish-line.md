# The finish line — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Close stage 1: the header sweep parses every header of the corpus with subc and has GCC and Clang check the layout, the bit-fields and the enumeration constants subc gives it, on the four targets, with every header the reference rejects recorded; and the parser's cost is reported against Clang's.

**Architecture:** subc gets one more hidden test output, the *bit-field objects*: for each named bit-field a group of initialized C objects (all ones, then each one-hot value) and, in a comment, the bits subc gave the field. The sweep (`utils/sweep-system-headers.py`) gets a `--parse` mode: for each header whose preprocessed text is `same`, subc parses the original inclusion once (diagnostics on stderr; assertions and objects on stdout), and each reference compiler compiles the preprocessed text followed by both to assembler. A failed `_Static_assert` is a layout or constant difference; the bytes of the objects give the bits of each field. The new code is a module of its own next to the script; what the sweep shares with `check_layout_assertions.py` moves to a third.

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
- **GCC's `_FloatN` keywords.** glibc's `bits/floatn-common.h` declares `typedef float _Float32;` for a compiler that is not GCC, which subc says it is not; the text is then not C to GCC, where `_Float32` is a keyword. For GCC only, each of `_Float32`, `_Float64`, `_Float128`, `_Float32x`, `_Float64x`, `_Float128x` **that the text declares as a typedef name** is renamed (`subc_renamed_Float32`) in the text and in what is appended to it, outside string and character literals. `_Float16` is never renamed: it is a keyword to subc too. Without this GCC would reject every header that includes them, which would leave the corpus for a reason that is not theirs. Clang gets the text unchanged.
- **A reference "rejects" a header** when, run on the preprocessed text alone with `-fsyntax-only`, it exits non-zero by itself after printing an error located in the text that is not a fatal one. A crash, a signal, a timeout, an exit without such an error is a failure of the oracle, never a rejection. The corpus is what every reference accepts (GCC and Clang on Linux, Apple clang on macOS).
- **Rejections are recorded** in `utils/sweep-rejected.txt` (Linux) and `utils/sweep-rejected-macos.txt`, per target and per compiler version. A run whose target and compiler have no recorded line fails, and says how to record them; it is not skipped in silence.
- **Clang-only differences on Linux.** An assertion or a bit-field that Clang refutes and GCC confirms is an oracle disagreement: printed and counted, not a failure (subc follows GCC there). What GCC refutes is a failure, and so is any failure of a line that only Clang checks: those whose message starts with `clang: `, `clang18: ` or `clang23: `, none of which ever goes to GCC. The filter of `check_layout_assertions.py` and its verdicts follow the same rule.
- **The values of a field**, as the design says: all ones, and each one-hot value. Only the bits subc says the field occupies are looked at: all ones sets every one of them, and the value `1 << i` sets the `i`-th of them and no other of them. Bits outside them (padding, other members) are not looked at, so nothing is assumed of padding. A field that is elsewhere, or in another order, fails one of these; its width is compared with the one in Clang's AST, since a width too small would only make fewer values.
- **Bit-fields in arrays of unnamed records** are measured in the element, named `__typeof__(((T *)0)->path[0])`, not in `T`: an initializer cannot designate an element of `a[0]` nor, for every compiler, of `a[]`. The element's place in `T` is what the `offsetof` assertions check.
- **An inventory that is not subc's.** What must have been asserted comes from Clang's own AST of the same text (`-Xclang -ast-dump=json`; 2 MB and 0.02 s for the header with the most assertions): the tags defined at file scope, the enumeration constants, the typedef names, the named bit-fields. Something of it that subc's output lacks fails the run.
- **Enumeration constants under C23's typing.** Apple clang 21 gives every constant of an enumeration that does not fit `int` the enumeration's compatible type, where Clang 18, and subc, give each constant its own (dz 01a29d32, open for the user). The part 7 check leaves all type assertions out for such a compiler; that is more than needed. The type assertion is now marked `clang: type` where the two rules agree (all enumerations whose constants fit `int`, and the constants whose own type is the compatible one), and `clang18: type` with a second assertion `clang23: type`, of the compatible type, where they differ. Each Clang gets the lines of its rule. So on the Mac every constant's type is checked: by the shared rule, or, for the constants of wide enumerations, as the compatible type subc gives the enumeration. That Clang 18's types for those are not Apple clang 21's is the recorded deviation; the document says how many constants of the SDK it touches.
- **All references or nothing.** `--parse` needs GCC and Clang for a Linux target and a Clang for a macOS one, else it stops before the first header. There is no partial mode.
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

- **A check that passes because it checked nothing:** no assertion or object written, the wrong section of the output parsed, the reference stopping before the appended text, one declaration or bit-field left out of one header, an object missing from the assembler output, a reference that is not for the target. Each must be a failure, and the totals (headers, assertions, bit-fields) are printed.
- **A header that changes how the appended text compiles:** a `#pragma GCC poison` of a name the appended text uses, `#pragma GCC diagnostic error`, a deprecated or unavailable type (`__attribute__((unavailable))` makes a use an error), a declaration named like an appended object. An error that is not a failed assertion, in the appended text, is an *oracle failure* reported apart, never taken for a layout difference nor for a rejection.
- **Bit-fields the objects must reach or leave out:** in anonymous members, in members of unnamed record type and arrays of them, `_Bool`, enumeration-typed, `__int128`, one bit wide and signed, in packed records, in unions, in a record with a flexible array member, in an over-aligned one, in the elements of a zero-length and of a flexible array of unnamed records; unnamed and zero-width ones left out.
- **Versions:** a recorded rejection for another compiler version is ignored; for this one it must still be rejected (a stale line fails); a promised header that is rejected fails even if it is recorded.
- **Failure of subc on a header** (an error, a warning, a crash, a timeout, both streams used at once) is a failure of the run with subc's first diagnostic, even where the reference's own run would have been fine or slow.

---

### Task 1: The bit-field objects, and the types of enumeration constants

**Files:**
- Modify: `src/LayoutAssert.h`, `src/LayoutAssert.c`, `src/DriverOptions.h`, `src/DriverOptions.c`, `src/subc.c`, `CLAUDE.md` (the test-only options)
- Modify: `tests/layout/check_layout_assertions.py`, `tests/layout/test_check_layout_assertions.py`, the `layout-asserts*` FileCheck tests (the marks of the type assertions)
- Test: `tests/filecheck/bit-field-objects.check.c`, rows in the unit test of the driver options if there is one for `-Xsubc-layout-asserts`

**Interfaces:**
- Consumes: the walk of `LayoutAssert.c` (`assertDecl()`, `assertMembers()`: names, paths, each record once).
- Produces: `void LayoutAssert_printBitFields(Sema *s, StringBuffer *out);` and the hidden driver option `-Xsubc-bit-field-objects`, valid where `-Xsubc-layout-asserts` is, and together with it (the assertions first). The text, nothing at all after an error:

```
# 1 "subc-bit-fields"
const struct S subc_ones_0 = {.a.b = -1}; /* 35 3 struct S a.b */
const struct S subc_bit_0_0 = {.a.b = (unsigned __int128)1 << 0};
const struct S subc_bit_0_1 = {.a.b = (unsigned __int128)1 << 1};
const struct S subc_bit_0_2 = {.a.b = (unsigned __int128)1 << 2};
const __typeof__(((struct S *)0)->m[0]) subc_ones_1 = {.c = -1}; /* 2 4 struct S m[0].c */
```

  One group per named bit-field, numbered from 0: all ones, then one line per bit of the width. In the comment: the offset of its lowest bit, in bits, from the start of **the object declared**, its width, then the type's name and the full path, as the assertions spell them. The type of the object is the type named; where the path goes through arrays of unnamed records, the element at the last `[0]` before the field, through `__typeof__`, and the designator is the rest of the path. The bit-fields are those of the records whose members the assertions reach, in the same order; unnamed bit-fields have none. The marker line is written even when there is no bit-field, so that an empty output differs from a missing one.
- Produces: the marks `clang: type`, `clang18: type`, `clang23: type` of the rulings, documented in `LayoutAssert.h`. An enumeration with a fixed underlying type keeps `clang: type` if both rules give its constants that type (measure with Clang 18; the Mac round confirms for 21).

- [ ] **Step 1: Write the failing test** `bit-field-objects.check.c`, for `x86_64-linux-gnu` and `arm64-apple-macos`: a plain structure with `int a:3; unsigned b:5; int :4; int :0; _Bool c:1;`, an anonymous union member with bit-fields, a member of unnamed structure type, arrays of one (`[2]`, `[2][3]`, `[0]`, `[]`, and one inside another), a typedef-named structure, an enumeration-typed field, a packed record whose field crosses a byte, `unsigned __int128 w:70`, a union, a structure with a flexible array member, a record without bit-fields. CHECK-NEXT lines for the whole output. A second RUN with an error in the file (`-DBAD`) expects no output on stdout and the exit status 1. A third with both options expects the assertions, then the objects. Extend `layout-asserts.check.c` with an enumeration that has `0` and `0x80000000`, and one with `0` and `1L << 40`.
- [ ] **Step 2: Run it; it fails** (unknown option).
- [ ] **Step 3: Implement.** One walk serves both outputs; do not copy it. The doc-comment of `LayoutAssert.h` describes the format above.
- [ ] **Step 4: Compile the test's output by hand** with `gcc`, `aarch64-linux-gnu-gcc` and `clang` for the Linux targets, and `clang --target=` for the macOS ones (`subc -E` text, then the objects, `-x cpp-output -std=gnu11 -w -S -O0`): all must accept it. Report the bits measured for the `__int128`, the packed and the `[0]` fields against the comments.
- [ ] **Step 5: `check_layout_assertions.py`:** a Clang gets the lines of its typing rule, by the probe it already makes; its report says how many `clang23: type` lines a C23 Clang was given instead of `clang18: type` ones, where it said that none was checked. Its tests that pin the old message are the ones this task edits.
- [ ] **Step 6: Run all tests, update `CLAUDE.md`, commit** (`Sema, driver: Bit-field objects of the translation unit`; the types of the constants in a commit of their own).

### Task 2: The sweep's acceptance and layout paths

**Files:**
- Create: `utils/reference_compilers.py` (what the sweep and `check_layout_assertions.py` share), `utils/sweep_parse.py` (the new paths)
- Modify: `utils/sweep-system-headers.py` (options, the call, the summary), `tests/layout/check_layout_assertions.py` (imports the shared part; also checks the bit-fields of its inputs), `tests/layout/fake_layout_tools.py`, `tests/layout/test_check_layout_assertions.py`, `tests/sweep/fake_pp.py`, `CLAUDE.md`
- Create: `tests/sweep/test_sweep_parse.py`, registered in `tests/CMakeLists.txt` as `sweep_parse_script`

**Interfaces:**
- Consumes: `-Xsubc-layout-asserts -Xsubc-bit-field-objects` (Task 1); `read_symbols()` of `utils/measure-layout.py`, loaded as `check_layout_assertions.py` loads that file; `sweep_one()`'s `Result` (the reference's preprocessed text is `Result.ref.stdout`).
- Produces, for Task 3:
  - `--parse`: turn the two paths on, for every header that is `same`.
  - `--parse-cc COMMAND` (repeated): the reference compilers of the two paths; default for a Linux target: the one of `--cc`, and none for the other family, which stops the run (see the rulings); for a macOS target the one of `--cc`. Each is identified by its predefined macros (family, architecture, system, `__VERSION__` or the Clang version macros), must be for subc's target (`--subc-arg=--target=`, else the host's), and for a Clang is asked how it types enumeration constants, as `check_layout_assertions.py` does, and given the lines of its rule.
  - `--rejected FILE`: the recorded rejections, lines `TARGET<TAB>COMPILER<TAB>HEADER<TAB>REASON`, `#` comments; TARGET as subc names it, COMPILER `gcc 13.3.0` or `clang 18.1.3` or `apple-clang 21.0.0`, REASON the compiler's first error without the file's directory.
  - `--write-rejected FILE`: replace the lines of this run's target and compilers in FILE (created if missing) and keep all others, sorted; the run is then judged against the new lines. Nothing is written if anything else failed.

**Judgement, per header that is `same`:**

| result | when | the run |
|---|---|---|
| `rejected` | a reference rejects the text alone (see the rulings) | fails if the header is promised, or not recorded for that target and compiler |
| `refused` | subc exits non-zero, writes to stderr, crashes or times out, or its output lacks one of the two marker lines | fails |
| `layout` | the family that decides refutes an assertion or a bit-field | fails |
| `oracle` | a reference crashes, is killed, times out or fails without an error in the text, at any step; or accepts the text alone, but with the appended text reports an error that is not a failed assertion of a line of `subc-assertions`, or an object is missing or malformed in its output | fails |
| `omitted` | subc's output lacks an assertion or a group of objects the inventory requires, or gives a bit-field another width | fails |
| `disagreement` | Clang refutes what GCC confirms, on Linux, in a line that both get | printed, counted |
| `clean` | none of these | |

A recorded rejection that no longer happens fails the run (a stale line). `oracle` is judged first and always: a reference that crashes on a header another one rejects fails the run. Then `rejected`; the other rows are judged only for headers that every reference accepts, and what subc says about a rejected header is not judged. After the existing summary line, one more:

```
parsed: 1180 clean, 32 rejected, 0 refused, 0 layout, 0 oracle, 0 omitted, 0 disagreements; 308045 assertions, 790 bit-fields
```

A run in which no header was clean, or with 0 assertions, fails.

**How a header is compiled,** by each reference, all with `-x cpp-output -std=gnu11 -w` and no limit on the number of errors (`-fmax-errors=0`, `-ferror-limit=0`):
1. the text alone (renamed for GCC, see the rulings), `-fsyntax-only`: accepted, rejected, or a failure of the oracle;
2. if every reference accepts it, the text, a new-line and the assertions for that compiler, `-fsyntax-only`: the failed assertions are the errors located in `subc-assertions`, by line;
3. if there are bit-fields, the text, a new-line and the objects, `-O0 -S -o FILE`: the bits. Code generation of the header's own functions happens only here, so it can never put a header outside the corpus.

**The inventory,** from Clang's JSON AST of the text alone (for a macOS target Apple clang's), its declarations at file scope and the ones inside their records:
- every `struct`, `union` and `enum` tag with a complete definition: a `sizeof` and an `_Alignof` assertion;
- every typedef name: the same two, or `sizeof` of it is an error to Clang under `-pedantic-errors` (a function type, `void`, an incomplete type): the ones without assertions are asked in one more run;
- every enumeration constant: a value assertion, and a type assertion for each typing rule (`clang: type`, or `clang18: type` and `clang23: type`);
- every named member that is not a bit-field, of a record that a tag, a typedef name or a path of members reaches: an `offsetof` assertion of it, compared by record and path;
- every named bit-field of such a record: its group of objects, by record and path, with the width of the AST (the value of the `ConstantExpr` under the `FieldDecl`) in the comment and that many one-hot values.
The members and bit-fields of records that nothing names (the exceptions `LayoutAssert.h` documents) are counted and printed as `unnameable`, not failed.
Declarations in prototypes and function bodies are not in it, nor the ones Clang makes itself (`isImplicit`).

- [ ] **Step 1: Move the shared part** (the identification of a compiler by its macros, the enumeration probe, the run with a timeout and a memory limit) into `utils/reference_compilers.py`; `check_layout_assertions.py` uses it; its tests pass unedited. Commit.
- [ ] **Step 2: Write `tests/sweep/test_sweep_parse.py`**, with `fake_pp.py` extended to play the references' `-S` and subc's two outputs, driven by the environment as in the existing tests. Cases, each asserting the status and the printed lines: clean with the totals; each row of the judgement table; both references on Linux and Apple clang alone; rejected and recorded, not recorded, recorded for another version only, recorded but accepted, recorded and promised; `--write-rejected` creating, replacing its own lines and keeping the others, and writing nothing after another failure; a `clang: ` assertion refuted by Clang (fails) and not sent to GCC; a plain one refuted by Clang alone (disagreement) and by GCC (fails); the `clang: type`, `clang18: type` and `clang23: type` lines with each kind of Clang; a bit-field at a wrong offset, its bits reversed, set bits outside the field (accepted: padding), a missing object; no assertions at all; each marker line missing; each kind of line omitted alone (`sizeof`, `_Alignof`, `offsetof`, a value, a `clang: type`, a `clang18: type`, a `clang23: type`, a typedef name's, a bit-field's group, its last one-hot value); a width smaller and one larger than the AST's; a reference that crashes on a header the other rejects (`oracle`); a typedef of an incomplete type (accepted); a reference that crashes, is killed, times out, prints a fatal error or exits 1 silently on the text alone (`oracle`, and nothing written to the rejections); a failing `_Static_assert` of the header's own (`rejected`); only one family for a Linux target; a reference for another target; `_Float32` renamed for GCC where the text declares it, in the text and in the assertions, not inside a string literal, not for Clang, and not where the text does not declare it; `_Float16` never; without `--parse` nothing of this runs.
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
- [ ] **Step 3: Prove the sweep sees a difference:** with a scratch subc that leaves out the last bit-field of each record, with a scratch subc whose bit-field allocation is wrong by one bit for fields after an unnamed one, and with one whose alignment of `long long` is 4, the sweep fails each time and names the header and the field. Report the lines; commit nothing of it.
- [ ] **Step 4: Any difference found is fixed in subc**, each in a commit of its own with a unit, layout or FileCheck test that does not need the header.
- [ ] **Step 5: Write the document:** the table of goal 8 per target (headers swept, same, rejected with the reasons grouped, clean, assertions, bit-fields, unnameable ones, constants under `clang18: type`, versions of the compilers and of glibc and the kernel headers), the macOS columns left for the Mac round's numbers. Commit (`utils, doc: The corpus of the parser on Linux`).

### Task 4: The benchmarks

**Files:**
- Modify: `doc/superpowers/research/2026-12-22-finish-line.md`

- [ ] **Step 1: Measure** with gcc Release builds of `master` (the preprocessor's baseline) and of the tip, and Clang 18: `/tmp/ppbench/inc/ifndef/m.c`, `plain.c`, `macro.c`, `cond.c` with `-E` and `-fsyntax-only` (user instructions with `perf stat -e instructions:u`, best wall time of 7, peak memory), and the time to parse the whole clean x86-64 corpus, one process per header, one at a time.
- [ ] **Step 2: Judge.** `-E` within 1% of `master`'s instructions; `-fsyntax-only` on the include benchmark no more instructions than Clang's. Over either: find the cause with `perf`, report, and fix it if the fix is local.
- [ ] **Step 3: Write the table and commit** (`doc: The parser's cost against Clang's`).

### Task 5: Declared types, and the records only `__typeof__` names

Both final reviews found the same gap: a declaration that subc drops, or gives another type of the same size, passes the sweep. The second: an unnamed record reached only through a typedef of an array or of a pointer, or as the type of an object, has no member checked, though `__typeof__` can name it.

**Files:**
- Modify: `src/LayoutAssert.{h,c}`, `utils/reference_compilers.py`, `utils/sweep_inventory.py`, `utils/sweep_parse.py`, `tests/layout/check_layout_assertions.py`, their tests and fakes, `utils/sweep-rejected.txt`, `CLAUDE.md`, `doc/superpowers/research/2026-12-22-finish-line.md`, dz 01a29f23-cfd6 (closed as fixed)

**Interfaces:** new lines among the assertions of `-Xsubc-layout-asserts`, compiled as GNU C (all measured with both GCCs, Clang 18 for Linux and macOS):

```
extern __typeof__(int (int, const char *restrict, ...)) f; /* type f */
_Static_assert(__builtin_types_compatible_p(size_t, unsigned long), "type size_t");
_Static_assert(__builtin_types_compatible_p(__typeof__(((struct S *)0)->g), int (*)(long)), "type struct S g");
_Static_assert(((enum E)-1 < 0) == 0, "signedness enum E");
_Static_assert(__builtin_offsetof(__typeof__((*(A *)0)[0]), k) == 4, "offsetof A [0].k");
```

- An object or a function is declared once more: C itself then requires a compatible type, qualifiers included, and the declaration is no use of the name, which an `unavailable` one does not allow. One line per name, with the type of its last declaration (composite, completed). Not for an `overloadable` function, whose every declaration needs the attribute.
- A typedef name and each named member (bit-fields too, by their declared type: `__typeof__` of a bit-field is not allowed, so those have no line and the inventory compares their spelled type with the AST's instead, if that is cheap; else say so in the document) get a `type` assertion.
- TYPE is the type as declared, spelled with the typedef names it was declared with: each of those is asserted itself, so the chain ends at built-in types and tags. A type whose spelling contains an unnamed structure, union or enumeration has no line.
- `signedness` for each enumeration with a tag.
- A record reached only through `typedef ... A[2][3];`, `typedef ... *P;` or an object is named `__typeof__((*(A *)0)[0][0])`, `__typeof__(*(P)0)`, `__typeof__(var)` (`var[0]` for an array), its members and bit-fields then treated like any other record's. The message names the path from the typedef or object name: `A [0].k`, `P *.q` is acceptable if one spelling serves both outputs and the inventory; choose it once and document it in `LayoutAssert.h`.
- In the inventory: every object and function at file scope that is not implicit has its line, or is `overloadable`, or has a type with an unnamed record; every typedef name and member likewise. After this `unnameable` is expected to be 0 in the Linux corpus (it is 1: `linux/cxl_mem.h`); what remains unnameable is documented.
- A failed declaration is an error at its line of `subc-assertions`, mapped to the message in its comment, with the same verdicts as a failed assertion (`layout`; a disagreement if only Clang refuses it on Linux).

- [ ] **Step 1: Failing tests first:** the FileCheck tests of the output (each form above, with a prototype-less function, a function pointer returning one, qualified arrays, `static inline`, a redeclaration that completes an array, a type through an unnamed record, `overloadable`, a block pointer for macOS), the unit rows, the script tests: an object, a function, a member's type and a typedef's type wrong or omitted, each alone; signedness wrong; a bit-field of `typedef struct { unsigned b:3; } A[2];` omitted.
- [ ] **Step 2: Implement in subc; compile the FileCheck tests' output by hand** with both GCCs and Clang for the four targets.
- [ ] **Step 3: Implement in the scripts.** A damaged subc that turns one `long` member into `unsigned long`, and one that drops the last function of the file, must fail the sweep, on a real header each.
- [ ] **Step 4: Run both Linux sweeps;** a difference is a bug of subc (fixed in its own commit with a test of its own) or of the check. `--write-rejected`, then `--rejected`.
- [ ] **Step 5: The document:** "Declared types" now says that the sweep checks them; the one-time comparison is dropped or reduced to a sentence; the totals. Commit.

### After the tasks

The Mac round, first run right after Task 2 so that Apple clang meets the objects and the inventory early, runs the two macOS sweeps with `--parse --cc cc` (arm64) and `--cc "cc -arch x86_64"`, writes `utils/sweep-rejected-macos.txt` and returns it; that file and the macOS columns of the document are committed here. The spec's goal 8 is met when all four sweeps end in `SWEEP: OK` with the rejections recorded, **with one exception the owner has to decide** (dz 01a29d32): on macOS, the types of the constants of enumerations that do not fit `int` are Clang 18's, not those of the platform's Apple clang 21. Until then the document and the final report state goal 8 as met except for those constants, with their number, and not as met.
