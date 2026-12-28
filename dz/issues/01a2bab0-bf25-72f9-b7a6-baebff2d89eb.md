---
id: 01a2bab0-bf25-72f9-b7a6-baebff2d89eb
title: enable_if and diagnose_if are dropped
type: feature
status: open
resolution: null
component: project
assignee: null
created: 2026-12-28T03:27:55.174Z
creator: Tzvetan Mikov <tmikov@gmail.com>
---

Measured 2026-12-28 against Clang 18.1.3, x86-64 Linux. subc knows both names and drops them, their conditions not read:

- `int f(int a) __attribute__((enable_if(a > 0, "no")));`: with `-pedantic` `'enable_if' is a clang extension`; then `f(0)` is `no matching function for call to 'f'` with the note `candidate disabled: no`. In subc nothing, and the call is accepted.
- `int g(int a) __attribute__((diagnose_if(a > 5, "big", "warning")));`: `'diagnose_if' is a clang extension` with `-pedantic`, `g(6)` is the warning `big` with the note `from 'diagnose_if' attribute on 'g':`, an error with `"error"`.
- `int h(int a) __attribute__((enable_if(nope, "no")));`: `use of undeclared identifier 'nope'`.

With `overloadable`, `enable_if` also makes two functions of the same type different ones.

## Log

- 2026-12-28T03:27:55.174Z  Tzvetan Mikov <tmikov@gmail.com>  created
- 2026-12-28T04:42:32.521Z  Tzvetan Mikov <tmikov@gmail.com>  comment
    Their arguments are parsed now, with the parameters in scope: `enable_if(nope, "no")` is `use of undeclared identifier 'nope'`. Neither the condition nor the kind of `diagnose_if` is acted on yet: `invalid diagnostic type for 'diagnose_if'` and `is a clang extension` are still missing.
