# Origin Entries Across a One-Byte Gap Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** An argument that comes out of another expansion line takes one origin entry instead of one per run of tokens, which cuts the memory of the expansion buffers by about a fifth.

**Architecture:** One more case in writing rule 3 of the expansion line: a token whose origin is one byte past where the current entry maps the write position continues that entry after one filler byte. Nothing else changes: the lookup is untouched, and every byte of a token that is not white space, and the end of every such token, resolve as before. Only a byte between two tokens can resolve differently, when white space precedes a filler. A counter of origin entries makes the effect observable to tests.

**Tech Stack:** C11, CMake + Ninja, the unit-test harness in `tests/unit` and the FileCheck tests.

**Spec:** `doc/superpowers/specs/2026-12-12-macro-expansion-diagnostics-design.md`, section "What the buffer records" (rule 3 and the paragraph after rule 4), "Costs" and "Testing". The spec wins over this plan; report any disagreement.

## Global Constraints

- **Never `cd`.** Stay in the project root; use relative paths.
- Follow `doc/CodingStyle.md` and `CLAUDE.md`: plain C, doc-comments on every function and field, allocate with the `xmalloc` family, no state outside `SourceMgr` and `PP`.
- The build uses `-Wall -Wextra -Werror`: zero warnings, with gcc and clang.
- Run `./utils/format.sh` before each commit.
- Comments describe the code. They do not refer to a plan, a task, a review or a section of a design document.
- Prove that each new test can fail: break the code it tests, see it fail, restore the code. Say in the task report what you broke.
- Commit messages: `Area: Summary`, ending with `Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>`.
- No location of a byte of a token that is not white space, no location of the end of such a token, no diagnostic the compiler produces today and no byte of `-E` output may change. What changes: the number of origin entries, the bytes between tokens in an expansion line, and where a byte between two tokens maps when white space precedes a filler (spec: "What the one-byte case changes").

Commands:

```bash
cmake --build cmake-build-debug
./cmake-build-debug/tests/unit/all_tests <pattern>
python3 utils/run-filecheck-tests.py --build-dir cmake-build-debug --source-dir . tests/filecheck
/tmp/dz-audit/verify.sh                                      # gcc+clang, Debug+Release, ctest, FileCheck (about 15 min)
cmake --build /tmp/dz-audit/build-san && /tmp/dz-audit/build-san/tests/unit/all_tests <pattern>   # ASan+UBSan
```

## Review Focus

1. The size limit must count the filler byte, in both passes of the writer. `test_expansion_too_large` has a case that fails if it is not counted (see Step 1).
2. A location at the end of a token must still map to the end of its spelling when the next byte is a filler. The checks inside `checkLocs()` cover every output token of every case.
3. A token whose origin is two or more bytes past the address the entry gives the write position must start a new entry. Step 1, `test_entry_sharing`, fourth and fifth source.
4. Arithmetic on addresses of different buffers stays on `uintptr_t`; a difference that wraps around must not be taken for a gap of one. Step 1, case 9 of the existing table (16 spaces) and the sanitizer run.
5. The filler maps to the byte before the token's origin, not to the end of the token before the white space. Step 1, `test_entry_sharing`, the assertions on the third source.

---

### Task 1: Continue an entry across a one-byte gap

**Files:**
- Modify: `src/PPBuffers.c`, `src/PPInternal.h` (the doc of `PP_writeExpansionLine()`), `src/SourceBuffer.h`, `src/SourceBuffer.c`
- Test: `tests/unit/test_pp_locations.c`, `tests/unit/test_sourcebuffer.c`
- Tracker: `dz` issue `01a26cc9-5ad1`

**Interfaces:**
- Consumes: the writer in `src/PPBuffers.c` (`placeToken()`, `applyPlacement()`, `PP_writeExpansionLine()`).
- Produces, in `src/SourceBuffer.h`:

```c
/// \param sb The SourceBuffer (must not be NULL)
/// \return the number of origin entries of \p sb; 0 if it is not an expansion buffer.
size_t SourceBuffer_getOriginEntryCount(const SourceBuffer *sb);
```

Decisions:
- The gap is the token's origin minus the address the current entry gives the write position, computed on `uintptr_t`. A gap of 0 continues the entry as today. A gap of exactly 1 continues it after one filler byte. Any other value, including the huge values a wrapped subtraction gives, starts a new entry as today.
- The filler is a space, stored by the writer like the separator. No test checks the stored byte: the buffer is created full of spaces, so reading it back proves nothing, and nothing reads the bytes between tokens. The filler is counted by the first pass, so the size limit and the reservation include it.
- After a token continues an entry, the entry's length is the offset of the token's end from the entry's start, as today.

- [ ] **Step 1: Write the failing tests.**

In `tests/unit/test_sourcebuffer.c`: `SourceBuffer_getOriginEntryCount()` is 0 for a buffer without expansion data and for one with expansion data and no entries, and 3 after the three `SourceBuffer_addOriginEntry()` calls of `test_expansion_data`.

In `tests/unit/test_pp_locations.c`:

`test_entry_sharing`. A helper returns the number of origin entries of the expansion buffer that holds a given token (each source below fits in one buffer).

| Source | Entries | Layout |
|---|---|---|
| `#define ADD(a, b) ((a) + (b))` / `#define ID(x) x` / `ID(ADD(1, 2))` | 6 (5 for the line of `ADD`, 1 for the line of `ID`) | the last `)` starts 14 bytes after the first `(` |
| `#define F(x,y) x y` / `F(a,b)` | 1 | `b` starts 2 bytes after `a` |
| `#define F(x,y) x y` / `F(a, b)` | 1 | `b` starts 3 bytes after `a` |
| `#define F(x,y) x y` / `F(a,  b)` (two spaces: the origin of `b` is two bytes past where the entry maps the write position) | 2 | `b` starts 3 bytes after `a` |
| `#define ID(x) x` / `#define CALL ID(a    b)` (four spaces) / `CALL` | 3 (1 for the line of `CALL`, 2 for the line of `ID`: `b` is three bytes past where the entry maps the write position) | in the output, `b` starts 3 bytes after `a` |

For the third source also assert where the filler maps, which differs from where a separator would: `SourceMgr_getSpellingLoc(b.range.start - 1)` is line 2 column 5 (the space after the comma), and `SourceMgr_getSpellingRange()` of `{a.range.start, b.range.start}` is line 2 columns 3 to 6.


Add to the table of `test_locations` the first source above, with the expected string:

```
(=1:19,3:4,3:1 (=1:20,3:4,3:1 1=3:8,3:8,3:1 )=1:22,3:4,3:1 _1=1:23,3:4,3:1 +=1:24,3:4,3:1 _1=1:25,3:4,3:1 (=1:26,3:4,3:1 2=3:11,3:11,3:1 )=1:28,3:4,3:1 )=1:29,3:4,3:1 $
```

This string is the same before and after the change, as are all existing expectations of `test_locations`, `test_shared_entry` and `test_expansion_too_large`: do not edit any of them. The third source of `test_expansion_too_large` (`#define F(x,y) x y` / `F(a, b) x`, accepted at limit 4 and rejected at limit 3) now has a filler where it had a separator; it fails if the filler is not counted.

If a real result differs from these values, do not change the expectation to match: work out from the spec which is right, and report it.

- [ ] **Step 2: Run** the build and `all_tests pp_locations`, `all_tests sourcebuffer`. Expected: a compile error for `SourceBuffer_getOriginEntryCount`; once it exists, `test_entry_sharing` fails with 10 entries for the first source and 2 for the third, and the filler assertions of the third source fail (line 2 column 4, and columns 3 to 5).

- [ ] **Step 3: Implement** `SourceBuffer_getOriginEntryCount()`, and the gap of one in `src/PPBuffers.c` (the placement decision, the position in both passes, and the filler byte in the write pass). Update the doc-comment of `PP_writeExpansionLine()` in `src/PPInternal.h` and the file comment of `src/SourceBuffer.h` where they describe which bytes an entry holds.

- [ ] **Step 4: Run** `all_tests pp` and `all_tests sourcebuffer` in the debug and sanitizer builds, the FileCheck tests, and `/tmp/dz-audit/verify.sh`. Expected: all pass, `VERIFY: ALL OK`, no sanitizer report.

- [ ] **Step 5: Measure.** Build `/tmp/dz-audit/build-gcc-Release` (`--target subc`). On `/tmp/ppbench/macro.c` and `/tmp/ppbench/plain.c`, `-E` and `-c`, best of 7 for the time and max RSS (`/usr/bin/time -f "%e %M"`), against the numbers before this change: macro.c `-E` 1.53 s / 228 MiB, `-c` 1.19 s; plain.c `-E` 0.67 s, `-c` 0.16 s. Run from `/tmp/ppbench` and check that `-E` of both inputs is byte-identical to `macro.old` and `plain.old`. Expected: about 177 MiB on macro.c, no slowdown anywhere. Put the table in the report. More memory than before, or a slowdown beyond noise, is a finding: report it and stop.

- [ ] **Step 6: Close the tracker issue.** `dz close 01a26cc9-5ad1 --as fixed -m "..."` with one or two sentences and the measured numbers (run `dz help agents` first).

- [ ] **Step 7: Commit** `PP: Continue an origin entry across a one-byte gap`.
