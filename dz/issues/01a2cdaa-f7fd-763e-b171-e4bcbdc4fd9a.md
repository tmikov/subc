---
id: 01a2cdaa-f7fd-763e-b171-e4bcbdc4fd9a
title: "Sema: an initializer list with an unavailable member is kept where Clang
  loses it"
type: bug
status: open
resolution: null
component: project
assignee: null
created: 2026-12-31T19:54:23.614Z
creator: Tzvetan Mikov <tmikov@gmail.com>
---

Measured 2026-12-31 with Clang 18.1.3 (C11). On purpose: subc keeps the list where the use of an unavailable member is allowed (Sema_isUnavailableRefused() in SemaAvailability.h). Clang looks at the innermost declaration alone when it checks the list (not at the function or the structure that this one is in) and takes the list for one with an error, but gives no error, as the use is allowed after all. So Clang accepts what subc refuses, and has other values:

    int g(void); struct S { int m __attribute__((unavailable)); int n; };
    __attribute__((unavailable)) int f(void) { enum { A = ((struct S){g()}).n }; return 0; }

Clang: nothing. subc: `error: initializer element is not a compile-time constant`, which Clang gives too if `m` is not marked.

    __attribute__((unavailable)) int h(void) { enum { A = sizeof(((struct S){1}).n + 1) }; return A; }

`A` is 0 in Clang, 4 in subc. `struct Q { int a[sizeof((struct S){1})]; }` in such a function has size 1 in Clang.

## Log

- 2026-12-31T19:54:23.614Z  Tzvetan Mikov <tmikov@gmail.com>  created
