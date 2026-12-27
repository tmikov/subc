---
id: 01a2b8b4-b2a6-79af-afcb-e0037e8a1faa
title: "Sema: what is left of an expression replaced in part in a compound
  literal is read as the program has it, not as 0"
type: bug
status: open
resolution: null
component: project
assignee: null
created: 2026-12-27T18:12:59.686Z
creator: Tzvetan Mikov <tmikov@gmail.com>
---

A difference on purpose, for the warnings alone. Measured 2026-12-27 against Clang 18.1.3, x86-64 Linux, in a function body (`-Xsubc-parse-bodies`), with `struct S { int a, b; }; struct T { struct S s; int c; }; extern int i, arr[4];`.

An item with elided braces replaces the first member of the expression before it: `i = 1 / (const struct T){.s = (struct S){1, 2}, .s = 77}.s.b;`. Clang keeps only the list `{77}` for `.s`, so its evaluator reads 0: `division by zero is undefined`. subc reads 2, which C11 6.7.9p19 gives the member, and says nothing; for `arr[(const struct T){.s = (struct S){1, 9}, .s = 77}.s.b]` subc has `array index 9 is past the end of the array`, Clang nothing. The other members are read as in Clang (body-literal-reads.check.c).

## Log

- 2026-12-27T18:12:59.686Z  Tzvetan Mikov <tmikov@gmail.com>  created
