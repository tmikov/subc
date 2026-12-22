# The translation unit — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Close part 7 of stage 1: every GNU extension of goal 6 diagnosed exactly as Clang 18 diagnoses it (the extension table, by default, under `-pedantic`, `-pedantic-errors`, `__extension__` and in a system header), and the driver's two test outputs: a dump of the file-scope declarations, with their types, layouts and initializers, and the layout assertions the header sweep of part 8 will compile with GCC and Clang.

**Architecture:** The definitions, tentative definitions and their completion at the end of the translation unit are already in place (`Sema_actOnEndOfTranslationUnit`, `src/SemaDecl.c`). The dump makes them visible to FileCheck. Two new `c99core` modules read the finished `Sema` after `Parser_parseTranslationUnit()` and write into a `StringBuffer`, the sink `Expr_print()` uses: `DeclDump` (the dump) and `LayoutAssert` (the assertions). The driver prints that text on stdout, chosen by two hidden options modelled on `-Xsubc-token-stream`. The extension fixes go where each diagnostic lives (literal layer, preprocessor `#if`, declaration specifiers, the constant evaluator).

**Tech Stack:** C11 as the project builds it, CMake + Ninja, the unit tests in `tests/unit`, the FileCheck tests in `tests/filecheck`, Python 3 for the ctest script, Clang 18 and GCC 13 (`gcc`, `aarch64-linux-gnu-gcc`) as the oracles.

**Spec:** `doc/superpowers/specs/2026-12-19-parser-declarations-design.md`: goal 6 (the extension table), "The parser" (definitions and tentative definitions), "The driver" (the two test outputs), "Testing" (the layout path of the sweep, which part 8 builds on this part's assertions), "The build order" part 7. **The measured facts:** `doc/superpowers/research/2026-12-22-extensions-table.md` (319 cases, Clang 18 in five modes against subc at the start of this part, with the mismatches listed first: this is the table goal 6 asks the plan for) and `doc/superpowers/research/2026-12-22-dump-and-layout-assertions.md` (the APIs, and the assertion forms measured with GCC 13 and Clang 18 on x86-64 and AArch64).

**Decided before planning** (rulings, recorded in the ledger):
- **Scope of the extension fixes.** Part 7 fixes the table's mismatches on constructs subc accepts or that goal 6 names: binary constants under `-pedantic` (rows 80-84), the complex integer types warning (209, 211), `~` on a complex constant in a static initializer (213), `__builtin_offsetof` with a `static const` index (219), the `#pragma pack` warning around a system header (202). Constructs subc does not accept and the corpus does not reach (they sit behind `__has_feature` or in untaken branches: top-level `asm` and register variables 49-51, `__thread` 77, `__auto_type` 78, `__fp16`/`__float128`/`q` and `i` suffixes 188-191 and 215, `__complex__` 212, `__real__` 214 (dz 01a29be4-9880), `$` in identifiers 279, the nullability qualifiers 280-281 and 302, `__private_extern__` 301) are filed as one dz issue. Goal 6 lists what the headers need, and part 8's corpus reports anything that reaches the parser. Row 144 is dz 01a29c11-abf6, already filed.
- **Option names:** `-Xsubc-dump-decls` and `-Xsubc-layout-asserts`, hidden like `-Xsubc-token-stream`, valid with `-fsyntax-only` and `-c` (the spec leaves the names to the builder).
- **The dump is written even when the translation unit has errors**, with invalid declarations marked, so recovery tests can use it. **The assertions are written only when it has no error** (an invalid declaration would give assertions of a recovery, not of a layout); warnings do not stop them. In both cases the exit status is the compilation's.
- **Assertions for Clang only carry the message prefix `clang: `**, on lines of their own, so part 8 and the ctest can leave them out for GCC: every enumeration constant's type assertion (the spec: GCC types the constants differently; the assertion names the constant's builtin type, never the enumeration, facts B3), and the value assertions of the constants of an enumeration whose compatible type is wider than 64 bits (Linux `__int128` enumerations: subc truncates the values as Clang does, GCC keeps them, facts B4).
- **Members of an unnamed record type** reached through a named member (`struct S { struct { int a; } m; };`) are asserted through the path (`m.a`) as part of the enclosing type; they are not eligible on their own. Through arrays of such records too, at element 0 (`m[0].a`). Anonymous members are crossed by the inner name, as `__builtin_offsetof` allows.

## Global Constraints

- **Never `cd`.** Stay in the project root; use relative paths.
- Follow `doc/CodingStyle.md` and `CLAUDE.md`: plain C, doc-comments on every function, field and type, private fields end in `_`, the `xmalloc` family or the compilation's arena, `Type_init`/`Type_done`. New modules as `CLAUDE.md` ("Adding a module") says, and `CLAUDE.md`'s Layout and Commands sections updated in the task that adds a module or an option.
- `c99core` rules: no mutable global state, no process-wide state, no host `__int128`, host floating arithmetic only in `ConstFloatHost.c`, the floating-point environment and `errno` only through `FloatEnv`. `DeclDump` and `LayoutAssert` write into a caller's `StringBuffer`, never to a `FILE *`.
- The build uses `-Wall -Wextra -Werror`: zero warnings with gcc, clang and Apple clang 21.
- **Diagnostics follow Clang 18 exactly** (text, severity, caret column, notes, kind under `-pedantic`/`-pedantic-errors`/`-w`/`__extension__`, silence in a system header): the table is the reference; a case it lacks is measured with Clang 18 and added to the FileCheck tests.
- **Memory:** every clang, gcc or subc run on generated, large or pathological input, and every timing script, runs as `timeout 60 prlimit --as=4000000000 ...` from the shell; the ctest's Python runner meets the same rule with its own timeout and, on Linux, `RLIMIT_AS` (Task 3, Step 6).
- **FileCheck tests pin `--target=`** whenever their output depends on the target.
- Run `./utils/format.sh` before each commit. No line over 100 columns, except RUN and CHECK lines.
- Comments and the names of tests describe the code; they do not refer to a plan, task, review, part, stage or section.
- Prove that each new test can fail: break the code, see it fail, restore. Say what you broke in the report.
- After every commit: the gcc build and the clang build have no warning and all tests pass with both; **the ASan+UBSan suite (`cmake --build /tmp/dz-audit/build-san && ctest --test-dir /tmp/dz-audit/build-san`) is clean** before each task's last commit.
- Commit only your task's files with `git add <paths>`. Commit messages: `Area: Summary`, ending with `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.
- Every existing test passes without being edited, except the tests a task names.
- **No quadratic paths**, and output proportional to the source: a GNU range or a sparse run of a 100 000-element initializer is one dump line, not one per element; thousands of declarations dump and assert in linear time (measure and report).

Commands:

```bash
cmake --build cmake-build-debug
./cmake-build-debug/tests/unit/all_tests <pattern>
ctest --test-dir cmake-build-debug --output-on-failure
python3 utils/run-filecheck-tests.py --build-dir cmake-build-debug --source-dir . tests/filecheck
```

## Review Focus

- **Assertions that the oracles reject or that fail on a correct layout:** records with anonymous members, members of unnamed record types, flexible array members, bit-fields (no offsetof), `packed` and `aligned` members, `#pragma pack`, zero-length arrays, empty records, typedefs of qualified or over-aligned types (never an array of an over-aligned typedef: both compilers reject it), typedef-named unnamed tags (`QualType_print` spells them as a tag that does not exist), `__builtin_va_list` typedefs. Each must compile clean with `gcc` and `clang` as `-x cpp-output -w`.
- **Enumeration values at the edges:** `INT64_MIN`, `UINT64_MAX`, `-1` in an enumeration whose constants are unsigned elsewhere, constants of type `long` in an `int`-sized enumeration, a packed enumeration, the Linux enumerations whose compatible type is `__int128` (values truncated as Clang does).
- **A translation unit with errors or only warnings:** the dump marks invalid declarations and still prints; assertions are absent on an error and present on warnings; the exit status is unchanged by either option.
- **Size of the output:** a `[0 ... 99999]` range, a sparse array initializer, a 10 000-declaration file: dump and assertions in linear time and in output proportional to the source.
- **Declarations that must not appear:** the built-in typedefs, implicit builtin and implicit function declarations, prototype-scope tags; redeclarations of one type asserted once; tentative definitions shown with their completed type (`int a[];` as `int[1]`).

---

### Task 1: The extension table

**Files:**
- Modify: where each diagnostic lives (implementer locates): the literal layer for binary constants (`src/ParseNumber*`/`src/Literal*`, the token stream's conversion), the preprocessor's `#if` evaluation, `src/SemaType.c` (complex integer types), `src/SemaConst*.c` (`~` on a complex constant), `src/SemaBuiltin.c` or `src/SemaConst*.c` (`__builtin_offsetof`), the pragma pack stack (`src/PragmaPack.c` or `src/TokenStream.c`), `src/warnings.def`.
- Test: new `tests/filecheck/ext-*.check.c` files; unit rows where a module is tested directly.
- Commit with the task: `dz` issue for the unaccepted forms (see "Decided before planning").

**Interfaces:**
- Consumes: `SourceMgr`'s warning kinds (`warnings.def`), `__extension__` silencing, system-header silencing, as they exist.
- Produces: nothing new for later tasks.

- [ ] **Step 1: Write failing FileCheck tests** for rows 80-84, 202, 209, 211, 213, 219 of the table, each in the modes where Clang's output differs from subc's (the row gives Clang's text, column and flag in each mode): `binary integer literals are a GNU extension` under `-pedantic` at the constant, in `#if` (warned also under `__extension__`, as measured), through a macro with the `expanded from macro` note; `complex integer types are a GNU extension` with no location, also from a system header (measure exactly how Clang prints a diagnostic without a location, and with `-pedantic-errors`); `~` on a complex constant accepted in a static initializer with Clang's `-pedantic` warning; `__builtin_offsetof(struct T, a[i])` with `static const int i` silent as in Clang (measure whether Clang folds it as an integer constant expression or as GNU folding, and in which contexts: array size, enumerator, `_Static_assert`); the `#pragma pack` warning row as measured.
- [ ] **Step 2: Run them and see them fail.**
- [ ] **Step 3: Implement each fix where the diagnostic lives.** New warnings get a `warnings.def` entry with Clang's kind.
- [ ] **Step 4: Coverage of the matching rows.** For every goal-6 extension (attributes in each position, asm labels, the alternative keywords, binary constants, zero-length arrays, empty records, a flexible-array structure inside another (at the end, not at the end, as an array element), enumeration constants beyond `int`, GNU folding), check that a FileCheck test pins its output in the five modes of the table; add the missing ones to `ext-*.check.c` files, one file per extension group. List in the report which existing tests already covered which rows.
- [ ] **Step 5: File the dz issue** for the unaccepted forms (rows 49-51, 77, 78, 188-191, 212, 215, 279-281, 301, 302; 214 points at dz 01a29be4-9880), each with its one-line reproduction and Clang's output from the table (`dz help agents` for the command).
- [ ] **Step 6: Run all tests; commit** (`Lex, Sema: ...` per area; one commit per fix is fine).

### Task 2: The declaration dump

**Files:**
- Create: `src/DeclDump.h`, `src/DeclDump.c`, `tests/unit/test_decl_dump.c` (registered as "Adding a module" says).
- Modify: `src/DriverOptions.h`, `src/DriverOptions.c`, `src/subc.c` (call it between `Parser_parseTranslationUnit()` and `Sema_done()`; print to stdout), `src/CMakeLists.txt`, `CLAUDE.md`.
- Test: `tests/filecheck/dump-*.check.c`.

**Interfaces:**
- Consumes: `Scope_fileDeclCount`/`Scope_fileDecl`, `Decl` (kind, name, storage, linkage, definition, `invalid`, `implicit`, `prev`/`first`, `u.var.init`, `u.function.params`, `u.tag.definition`/`children`, `u.enumConst`), `RecordType_member*`, `QualType_sizeOf`/`alignOf`, `TypeTable_objectAlign`, `QualType_printQuoted`, `Init_entryCount`/`Init_entry`, `Expr_print` (facts, Part A).
- Produces: `void DeclDump_print(Sema *s, StringBuffer *out);` — the dump of the translation unit `s` has parsed, after `Sema_actOnEndOfTranslationUnit`.

**The format** (stable, line-based, two spaces of indentation per level, documented in `DeclDump.h`; Clang's `-ast-dump` is the model, not a format to copy). One line per file-scope declaration in source order, the implicit ones left out, redeclarations included:

```
<kind> <name|(unnamed)> '<type>' [<storage>] [<linkage>] [<definition>] [invalid] [<attributes>] [<line>:<col>]
```

- `<kind>`: `typedef`, `var`, `function`, `struct`, `union`, `enum`, `enum-const`, `static-assert`; `<type>` as `QualType_printQuoted` spells it (with Clang's `aka`); `<storage>` `extern`/`static`; `<linkage>` `external`/`internal`/`none`; `<definition>` `definition`/`tentative` (an object's last tentative definition completed at the end shows its completed type: `var a 'int[1]' ... tentative`); `<attributes>` what changes layout or the symbol: `packed`, `aligned=N`, `asm="name"`; the location of the name (line and column, no file name, so tests are stable).
- A record or enumeration definition: `size=N align=N` on its line (bytes), then its children indented: `member <name|(anonymous)|(unnamed bit-field)> '<type>' offset=N` (bytes), a bit-field `bit-offset=N width=W`; members of an anonymous member indented under it; enumeration constants as `enum-const <name> '<type>' = <value>`. An incomplete tag: `incomplete`.
- An object or typedef of complete type: `size=N align=N` (the object's alignment with its attributes).
- A function: its parameters indented under it, `param <name|(unnamed)> '<type>'`.
- **Shared initializer nodes** (`Init::refs > 1`: a GNU range's expression, a list kept by an override, `src/Init.h`): the first occurrence prints `#N` (N counting from 1 in the dump) after its kind and its contents; every later occurrence prints only `-> #N`. The output is then linear in the number of nodes, whatever the sharing.
- An initializer, indented under its object: `init <expr>` for a scalar (Expr_print, non-canonical types); a list as `init-list '<type>'` with one indented line per initialized subobject in layout order: `[i] ...` for array elements (`[i...j]` for a run or a GNU range, once; a range's expression evaluated once for all is a shared node, `#N`), `.name ...` for members; `zero` for an implicit zero-initialized hole only inside a run of explicit entries (consecutive holes collapse into one `[i...j] zero`); `string "<literal as written>" length=N`; `update` for a whole-aggregate initializer with partial overrides, its base then its overrides.

- [ ] **Step 1: Write the failing unit test** `test_decl_dump`: parse small sources through the test helpers parts 5-6 use (find the helper that runs `Parser` over a string) and compare `DeclDump_print` output exactly: a struct with an anonymous union and a bit-field; an enumeration with a constant of type `long`; `int a[]; int a[];` (one line per declaration, the last `'int[1]'` tentative); `extern int x; int x = 1;`; a function with two parameters; `int v[100000] = {[0 ... 99999] = 1};` (one `[0...99999]` line, measure the output size); a designated initializer with an override (`update`); a shared aggregate with repeated partial overrides (`struct T t[1000] = {[0 ... 999] = {1, 2}, [5].a = 3, [7].a = 4, ...}` with 500 overrides: the shared node printed once and referenced, output measured linear); a string into `char s[4]`; an invalid declaration marked `invalid`; no implicit declaration listed.
- [ ] **Step 2: Run it and see it fail** (missing module).
- [ ] **Step 3: Implement `DeclDump_print` in `src/DeclDump.c`** (iterative over the initializer tree, or recursion bounded by the initializer depth limit of 256 that sema already enforces; say which).
- [ ] **Step 4: The driver option** `-Xsubc-dump-decls` (hidden; with `-E` it is the same error as `-Xsubc-token-stream` with `-E`, or follow that option's existing handling), dump on stdout after the parse, written even when the translation unit has errors; the exit status unchanged.
- [ ] **Step 5: FileCheck tests** `dump-decls.check.c`, `dump-init.check.c`, `dump-tentative.check.c` (tentative completion, two definitions an error with the dump still printed, `static int x; int x;` with Clang's error), pinned to `--target=x86_64-linux-gnu`, and one on `--target=arm64-apple-macos` where layout differs (a bit-field or `long double`).
- [ ] **Step 6: Linear time:** a generated 10 000-declaration file and the range above, timed (`timeout 60 prlimit ...`); report the numbers.
- [ ] **Step 7: Run all tests; update `CLAUDE.md` (Layout: `DeclDump`; Commands: the hidden option next to `-Xsubc-token-stream`); commit** `Sema, driver: Dump the declarations of the translation unit`.

### Task 3: The layout assertions

**Files:**
- Create: `src/LayoutAssert.h`, `src/LayoutAssert.c`, `tests/unit/test_layout_assert.c`, `tests/layout/check_layout_assertions.py`.
- Modify: `src/DriverOptions.h`, `src/DriverOptions.c`, `src/subc.c`, `src/CMakeLists.txt`, `tests/CMakeLists.txt` (a ctest `layout_assertions_compiled`), `CLAUDE.md`.
- Test: `tests/filecheck/layout-asserts*.check.c`.

**Interfaces:**
- Consumes: Task 2's walk of the file-scope declarations (share the eligibility/dedup helpers if they fit; do not depend on the dump's text), `RecordType_member*`, `RecordType_memberBitOffset`, `Decl_enumValue`, `QualType_sizeOf`/`alignOf`.
- Produces: `void LayoutAssert_print(Sema *s, StringBuffer *out);` — the assertions for the translation unit `s` has parsed. Does nothing if the compilation reported an error (the caller checks `SourceMgr`'s error count, or the function does: say which).

**The forms** (facts, "Recommended emitted forms", measured warning-free on GCC 13 and Clang 18, both targets):

```
# 1 "subc-assertions"
_Static_assert(sizeof(struct S) == 48, "sizeof struct S");
_Static_assert(_Alignof(struct S) == 4, "_Alignof struct S");
_Static_assert(__builtin_offsetof(struct S, m.c) == 20, "offsetof struct S m.c");
_Static_assert((unsigned long long)(B) == 0xffffffffffffffffULL && ((B) <= 0) == 1, "value B");
_Static_assert(_Generic(B, int: 1, default: 0), "clang: type B");
```

- Enumeration constants are walked on their own: every valid file-scope `DECL_ENUM_CONST` gets its value and type assertions, whether or not its enumeration is named or typedef'd (`enum { A = 1 };` asserts `A`).
- Eligible types: each file-scope tag definition (`struct`/`union`/`enum` with a name) and each typedef, of complete object type, once per tag (the defining declaration) and once per typedef name (the first declaration); not `void`, function types, incomplete types, invalid declarations, implicit ones (the built-in typedefs included). A typedef-named unnamed tag through its typedef name (`sizeof(T)`, `__builtin_offsetof(T, a)`); `QualType_print` is not used for the type names (it spells such tags as tags that do not exist): the emitter spells `struct NAME`, `union NAME`, `enum NAME` or the typedef name.
- Per record: `sizeof`, `_Alignof`, and `__builtin_offsetof` of each named non-bit-field member in layout order, through anonymous members by the inner name, through named members of unnamed record type by the path `m.a`, and arrays of those at `[0]`; a flexible array member's offset, never its size. Per enumeration type: `sizeof`, `_Alignof`. Per constant: its value (the low 64 bits as `0x...ULL` and whether it is `<= 0`, the form above; `clang: ` for an enumeration wider than 64 bits) and its `clang: ` type line (the builtin type name of the constant's type: `int`, `unsigned int`, `long`, `unsigned long`, `long long`, `unsigned long long`). Per typedef of a non-record type: `sizeof`, `_Alignof`.
- Messages: `sizeof X`, `_Alignof X`, `offsetof X path`, `value C`, `clang: type C`, `clang: value C`.

- [ ] **Step 1: Write the failing unit test** `test_layout_assert`: exact output for a record with an anonymous union, a bit-field (no offsetof line), a member `struct { int a; } m;` and `struct { int a; } n[3];` (`m.a`, `n[0].a`), a flexible array member; `typedef struct { int a; } T;`; `typedef int A16 __attribute__((aligned(16)));`; an enumeration with `-1` and `0xffffffff` (Clang types: `int`, `long`); `INT64_MIN` and `UINT64_MAX` constants; an anonymous `enum { A = 1 };` with no typedef (its constant asserted); on `--target=x86_64-linux-gnu` an enumeration with a constant `(__int128)1 << 100` (`clang: value` lines); a translation unit with an error (empty output) and with a warning only (output present); the built-in typedefs and an incomplete `struct X;` absent; `struct S` redeclared after its definition asserted once.
- [ ] **Step 2: Run it and see it fail.**
- [ ] **Step 3: Implement `LayoutAssert_print`.**
- [ ] **Step 4: The driver option** `-Xsubc-layout-asserts` (hidden, handled as Task 2's), the text on stdout.
- [ ] **Step 5: FileCheck tests** of the text on `--target=x86_64-linux-gnu` and `--target=arm64-apple-macos`.
- [ ] **Step 6: The ctest `layout_assertions_compiled`** (`tests/layout/check_layout_assertions.py`, Python, its own `--help`, its own unit tests with a fake compiler in the style of `tests/measure/fake_cc.py`). Inputs: the fixtures of `tests/layout/fixtures.txt` (their C as `utils/measure-layout.py` writes it, `gen_c` up to `MEASURE_START`) and the inputs of the new FileCheck tests.
  - **Negative inputs** (a fixture whose expectation is an error, `tests/layout/expected.txt`; `check_parser_layouts.py` already tells them apart): subc must report the error and write no assertion; nothing is compiled.
  - **Positive inputs:** subc must exit 0 and write at least one assertion per eligible type the fixture names; then `subc -E` and `subc -fsyntax-only -Xsubc-layout-asserts` with the same `--target=`, the preprocessed text and the assertions concatenated and compiled by each reference compiler available for that target, as `-std=c11 -fsyntax-only -x cpp-output -w` (Clang also `-ferror-limit=0`); `clang: ` lines go to Clang-family compilers only.
  - **Compilers by capability, not by name:** candidates `gcc`, `cc`, `aarch64-linux-gnu-gcc`, `x86_64-linux-gnu-gcc`, `clang --target=<t>`, and on a Mac `cc -arch arm64`/`-arch x86_64`; each is probed once (`-dM -E` on an empty file: `__x86_64__`/`__aarch64__`, `__linux__`/`__APPLE__`, `__clang__`) and used for the target it actually serves. The report lists, per target, the compilers used and the authoritative one missing (GCC on Linux, Clang on macOS); no authoritative compiler for any target of the host is a failure.
  - **Disagreements per assertion:** a failed assertion is matched by its message against the differences `tests/layout/expected.txt` records for that fixture, target and compiler (the non-authoritative side only); a match is reported, any other failure (another assertion, a malformed line, an error before the assertions) fails the test.
  - **Limits, portable:** each subprocess gets a timeout of 60 s (`subprocess.run(timeout=60)`), and on Linux an address-space limit of 4 GB (`resource.setrlimit(RLIMIT_AS)` in the child); no `prlimit` or `timeout` command.
  - Registered in `tests/CMakeLists.txt` on Linux and on a Mac, like `own_headers_compile`.
- [ ] **Step 7: Linear time** on the 10 000-declaration file of Task 2; report.
- [ ] **Step 8: Run all tests; update `CLAUDE.md` (Layout: `LayoutAssert`, `tests/layout/check_layout_assertions.py`; Commands: the hidden option); commit** `Sema, driver: Layout assertions of the translation unit`.
