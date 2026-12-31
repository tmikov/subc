---
id: 01a29ce1-c111-7cde-bf6c-b997adf4fc9a
title: "PP: #pragma GCC system_header is not implemented"
type: feature
status: open
resolution: null
component: project
assignee: null
created: 2026-12-22T08:32:50.449Z
creator: Tzvetan Mikov <tmikov@gmail.com>
---

Found in part 7 (the translation unit), 2026-12-22. subc ignores `#pragma GCC system_header`: the rest of the file is not a system header, so its warnings are not silenced. `sh/h.h` = `#pragma GCC system_header` / `int x = 0b1;`, main file `#include "sh/h.h"` / `int y;`, `-fsyntax-only -pedantic`. Clang: silent. subc: `sh/h.h:2:9: warning: binary integer literals are a GNU extension`. (Clang also warns `#pragma system_header ignored in main file` when the main file uses it.)

## Log

- 2026-12-22T08:32:50.449Z  Tzvetan Mikov <tmikov@gmail.com>  created
- 2026-12-31T00:45:56.537Z  Tzvetan Mikov <tmikov@gmail.com>  comment
    Measured 2026-12-31 against Clang 18.1.3, x86-64 Linux: it is not only about `-pedantic`. The warnings about the flow of a function, on by default, are given in such a header too. `sh/h.h` = `#pragma GCC system_header` / `int f(int a) { }`, main file `#include "sh/h.h"` / `int y;`, `-fsyntax-only`. Clang: silent. subc: `sh/h.h:2:16: warning: non-void function does not return a value`. Flag 3 of a line marker is ignored in the same way: 01a2c965-1c9e.
