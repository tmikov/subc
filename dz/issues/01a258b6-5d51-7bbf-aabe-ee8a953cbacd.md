---
id: 01a258b6-5d51-7bbf-aabe-ee8a953cbacd
title: "driver: -E ignores write errors, truncates literals at NUL, emits lines
  that re-read as directives"
type: bug
status: closed
resolution: fixed
component: driver
assignee: null
created: 2026-12-09T02:51:16.177Z
creator: Tzvetan Mikov <tmikov@gmail.com>
---

1. [bug] (X, reproduced) Output errors are ignored: `subc -E a.c 1>&-` and `subc -E a.c > /dev/full` exit 0 (src/subc.c:297 ignores printf results; the exit status at :376 comes only from diagnostics; stdout is never flushed and checked). Check ferror/fflush(stdout) at the end and fail with a message.
2. [bug] (X, reproduced) -E prints tokens with `%.*s` (:297), which stops at an embedded NUL: the bytes `"a\0b";` come out as `"a;`. Use fwrite with the token length.
3. [bug] (C, reproduced) -E can print a macro-produced `#` or `%:` first on a line, and reading the output back treats it as a directive (C11 6.10.3.4p3 says it isn't one): `#define obj # x ## y #` then `obj` prints `# xy #`, which re-reads as an invalid directive; `#define H #` then `H` alone prints `#`, which re-reads as a null directive and vanishes. Leading white space doesn't help, so don't break the output line before a line whose first token is a `#`/`##` (any spelling); let the next line marker restore numbering.
4. [bug, minor] (C+X, reproduced) A stray `\` token printed last on a line becomes a line splice when re-read (`#define F(x) x`, `F(\)`, `next` prints `\` then `next`); GCC does the same. Print a space after it.
5. [bug, minor] (C, reproduced) -D values are joined into one buffer as `#define NAME VALUE\n` (:415-439), so a value ending in `\` splices the next -D: `-DA=x\ -DB=2` defines A as `x#define B 2` and leaves B undefined. Use one buffer per -D, or append a space.
6. [doc] (C, reproduced) --debug prints the physical file name with the logical line number (:41-56): after `#line 10 "foo.c"` it prints `dbg.c: 10: 1`. In -E mode it also prints white space and EOL tokens (:237), in -c mode it skips them; -h says "Print every token".
7. [tests] (C) Untested: an empty -D, an unknown option, several source files, -h, a malformed -D (`-D'G('`, error at `<command-line>:N`), and items 1-5.

Found by the second library audit (2026-12-09). (C) = Claude audit, (X) = Codex review, (C+X) = both.

## Log

- 2026-12-09T02:51:16.177Z  Tzvetan Mikov <tmikov@gmail.com>  created
- 2026-12-09T08:33:26.199Z  Tzvetan Mikov <tmikov@gmail.com>  status: open -> closed (fixed)
    1. main flushes stdout at exit and checks ferror; a failed write prints 'Error: cannot write the output: <errno>' and exits 1 (closed stdout, /dev/full, also for -h). 2. -E (and --debug) print token spellings with fwrite, so embedded NULs survive. 3. A '#'/'%:' (TOK_POUND) that would be first on an output line stays on the previous line; the rest of its source line starts a new output line after a line marker (with the file name), so re-reading gives the same tokens on the same lines without directives. '##' first on a line is not a directive and is left alone; a '#' that is the very first output token cannot be helped. Leading white space of a line is now printed with the line's first token. 4. A line ending in a backslash token gets a space before the new-line. 5. Each -D is its own '<command-line>' buffer and its value is followed by a space, so neither a final backslash nor an unterminated comment reaches the next -D. 6. --debug prints the logical file name with the logical line, and skips white space and new-lines in -E mode as in -c; -h describes it. 7. FileCheck tests: driver-options (empty -D, unknown option, two files, no file, -h, malformed -D at <command-line>:1:12), driver-output-error, driver-nul, driver-defines-separate, driver-debug, pp-output-pound (re-reads its output), pp-output-pound-lines, and a backslash case in pp-avoid-paste.
