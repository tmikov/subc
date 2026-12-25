---
id: 01a29ce1-c1b7-7ed7-bbb6-6a6fe7e75bdb
title: "Sema: no 'expression evaluates to' note for a failed static assertion on
  complex values"
type: bug
status: open
resolution: null
component: project
assignee: null
created: 2026-12-22T08:32:50.615Z
creator: Tzvetan Mikov <tmikov@gmail.com>
---

Found in part 7 (the translation unit), 2026-12-22. After a failed `_Static_assert` whose condition compares complex values, Clang adds the note `expression evaluates to '(1 + 2i) == (1 + 3i)'`; subc gives no note (SemaStaticAssert.c noteDetails() takes only integer and real floating values). x86-64 Linux:

- `_Static_assert((_Complex double){1, 2} == (_Complex double){1, 3}, "");` Clang: `1:16: error: static assertion failed due to requirement '(_Complex double){1, 2} == (_Complex double){1, 3}': ` + `1:40: note: expression evaluates to '(1 + 2i) == (1 + 3i)'`; subc: the error only.
- `static const _Complex double c = 1; _Static_assert(c == 2, "");` Clang: the error + `note: expression evaluates to '(1 + 0i) == 2'`; subc: the error only.

## Log

- 2026-12-22T08:32:50.615Z  Tzvetan Mikov <tmikov@gmail.com>  created
- 2026-12-25T03:52:29.467Z  Tzvetan Mikov <tmikov@gmail.com>  comment
    Measured 2026-12-25 at 88772db against Clang 18, x86-64 Linux. Still so, also after a cast: `_Static_assert(((_Complex double)1) == 2, "");`.
