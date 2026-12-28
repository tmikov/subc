---
id: 01a2ba55-3b44-7f5b-aa98-3bda98dceeaf
title: "Sema: the type _Bool is not called 'bool' where <stdbool.h> defines the macro"
type: bug
status: open
resolution: null
component: project
assignee: null
created: 2026-12-28T01:47:57.637Z
creator: Tzvetan Mikov <tmikov@gmail.com>
---

Measured 2026-12-28 against Clang 18.1.3, x86-64 Linux. Where a macro `bool` that is `_Bool` is defined, Clang's diagnostics say `bool` for the type `_Bool`; subc always says `_Bool`:

```c
#include <stdbool.h>
bool b;
struct S { int x; } s;
void f(void) { b = s; }  // Clang: assigning to 'bool' from incompatible type 'struct S'
```

Clang asks for the macro at each diagnostic (Sema::getPrintingPolicy()): with `#undef bool` before the function it says `_Bool` again. Only the text differs.

## Log

- 2026-12-28T01:47:57.637Z  Tzvetan Mikov <tmikov@gmail.com>  created
