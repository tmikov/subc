---
id: 01a252f9-97fd-7edb-bb6e-aee8fef81a25
title: "SourceMgr: diagnostic rendering bugs"
type: bug
status: open
resolution: null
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
