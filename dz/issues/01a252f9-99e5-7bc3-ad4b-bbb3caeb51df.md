---
id: 01a252f9-99e5-7bc3-ad4b-bbb3caeb51df
title: "PP: macro disabled before its arguments are pre-expanded"
type: bug
status: open
resolution: null
component: PP
assignee: null
created: 2026-12-08T00:06:59.301Z
creator: Tzvetan Mikov <tmikov@gmail.com>
---

PP.c ~779 sets `beingExpanded` before argument pre-expansion, so `#define F(x) [x]`,
`F(F(1))` gives `[F(1)]` instead of `[[1]]`.

## Log

- 2026-12-08T00:06:59.301Z  Tzvetan Mikov <tmikov@gmail.com>  created
