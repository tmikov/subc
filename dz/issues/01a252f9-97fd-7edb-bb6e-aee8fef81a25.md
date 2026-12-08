---
id: 01a252f9-97fd-7edb-bb6e-aee8fef81a25
title: "SourceMgr: diagnostic rendering bugs"
type: bug
status: closed
resolution: fixed
component: SourceMgr
assignee: null
created: 2026-12-08T00:06:58.813Z
creator: Tzvetan Mikov <tmikov@gmail.com>
---

- Range rendering ignores `range.start`.
- The multi-line range `>` marker can never print (dead code).
- `tabWidth = 0` divides by zero (SIGFPE).
- A diagnostic with no location prints `<unknown>:error:` with no space.
- A location at EOF or inside a CRLF gets a column past the line end.

## Log

- 2026-12-08T00:06:58.813Z  Tzvetan Mikov <tmikov@gmail.com>  created
- 2026-12-08T06:21:17.679Z  Tzvetan Mikov <tmikov@gmail.com>  status: open -> closed (fixed)
    Renderer rewritten: the marker line puts '~' under the part of primaryRange on the line (clipped to the line, only if the range is in the same buffer) and '^' at the location, so range.start is honoured; the dead multi-line '>' marker is deleted (a range spanning lines is clipped at the line end); setDiagnosticOptions asserts tabWidth >= 1; no-location diagnostics print '<unknown>: error: ...'; a location past the line end (EOF, CR or LF of a CRLF) is clamped to just past the last character for both the column and the caret. Each covered by test_diagnostic_render.c (all fail on the old code; tabWidth 0 died with SIGFPE instead of SIGABRT).
- 2026-12-08T06:53:10.956Z  Tzvetan Mikov <tmikov@gmail.com>  comment
    Review follow-up: the renderer now has one display-width policy shared by the text, the marker and the truncation window: tabs to the next stop, UTF-8 continuation bytes width 0 (a multi-byte character is one column), control bytes (< 0x20 except tab, and 0x7F) shown as '?' with width 1; the window is computed in columns and never splits a character. Terminals narrower than 7 columns (window + two ellipses) are not truncated. DiagnosticOptions/reportDiagnostic docs now describe maxDiagnostics exactly (it also applies with a custom handler; the limit note replaces the first diagnostic over the limit). Tests testMultiByte, testControlChars and the 7/6-column cases of testTruncationOnTTY fail on the previous code.
- 2026-12-08T07:00:04.311Z  Tzvetan Mikov <tmikov@gmail.com>  comment
    Review round 2: a UTF-8 continuation byte that does not continue a sequence started by a lead byte in the same line (e.g. at line start or after ASCII) is now shown as '?' with width 1, so continuation-only lines no longer print empty and the caret after such a byte is placed correctly (testStrayContinuationBytes, fails on the previous code). The control-char test now locates 'c' with strchr; offset 10 was already 'c' (the newline is at 11), so its expectation was correct.
