---
id: 01a2b65c-70b8-7ecc-b2c1-ebded43ecd30
title: "Sema: an undeclared identifier is reported where it stands, and
  corrected without a look at the expression around it"
type: bug
status: open
resolution: null
component: project
assignee: null
created: 2026-12-27T07:17:21.209Z
creator: Tzvetan Mikov <tmikov@gmail.com>
---

Measured 2026-12-27 against Clang 18.1.3, x86-64 Linux, `-fsyntax-only -ferror-limit=0`. A named deviation (doc/superpowers/specs/2026-12-26-parser-bodies-design.md, "Recovery"); what Clang does is in doc/superpowers/research/2026-12-26-recovery.md, 1.4. Clang keeps a placeholder in the tree and reports the identifier at the end of the full expression, or at the `)`, `]` or element around it; it offers a correction only if the expression is valid with it, and builds the expression again with the correction. subc has no way to build a tree again.

1. **Order.** `int f(int); int x = f(nope, 1 = 2);`: Clang `expression is not assignable`, then `use of undeclared identifier 'nope'`; subc the reverse. With an error limit other errors are the ones seen.
2. **A correction the expression does not fit.** `struct S { int a; } s; int cig; int x = cih + s;`: Clang `1:41: error: use of undeclared identifier 'cih'` alone; subc adds `; did you mean 'cig'?`, the note `'cig' declared here` and `1:45: error: invalid operands to binary expression ('int' and 'struct S')`. So for `int x[] = cih;` (`array initializer must be ...`), a designator's index and the condition of `__builtin_choose_expr` that are no constants, an argument of a wrong type. The same for the name of a member: `struct T { int arr[2]; } t; struct S { int a; } s; int x = t.arrr + s;`: Clang `no member named 'arrr' in 'struct T'` alone.
3. **What Clang loses after a correction:**
   - `int arr[3], f(int); int x = f(arrr);`: `incompatible pointer to integer conversion passing ...` and its note are subc's only;
   - `int cig; int x = (1, cih);`: `left operand of comma operator has no effect` is subc's only;
   - `int f(int), cig; int x = f(cih;`: `expected ')'` and its note are subc's only. In a list, `int x[] = {f(cih};`, Clang then gives up the rest of the file (`expected '}'` at its end); subc goes on with the next declaration.
4. **What it adds:** `struct S { int b[3]; }; int arr[3]; int x = __builtin_offsetof(struct S, b[arrr[0]]);`: after the correction Clang has `1:45: error: initializer element is not a compile-time constant`; without the misspelling neither has it. 01a29ce1-c1d3 is another case in `__builtin_offsetof`.

In the 9614 generated inputs described in doc/superpowers/research/2026-12-26-recovery.md, 3, this is 49 (order) and 63 (corrections) of the 321 that differ.

## Log

- 2026-12-27T07:17:21.209Z  Tzvetan Mikov <tmikov@gmail.com>  created
- 2026-12-27T15:23:47.521Z  Tzvetan Mikov <tmikov@gmail.com>  comment
    More of 1, measured 2026-12-27 against Clang 18.1.3, x86-64 Linux, `-fsyntax-only -ferror-limit=0`, with `struct S { int a; } s; int i, arr[3];`.

    - In a function body, before a missing `;`: `i = und 1;` Clang: `expected ';' after expression`, then `use of undeclared identifier 'und'`; subc the reverse. At file scope (`int x = und 1;`) the two agree.
    - `int x = und + s.nope;`: Clang `no member named 'nope' in 'struct S'`, then `use of undeclared identifier 'und'`; subc the reverse. So for `und + (i = s)`.
    - `int x = arr ? nope : 1;`: Clang has the warning `address of array 'arr' will always evaluate to 'true'` twice, before the error and after it; subc once, after it. So for `2.5 ? nope : 1` (`implicit conversion from 'double' to '_Bool' changes value from 2.5 to true`).
- 2026-12-27T18:02:53.353Z  Tzvetan Mikov <tmikov@gmail.com>  comment
    The expression built again for the identifier also has its warnings again, or for the first time (01a2b851-9086, a): `i = _Alignof(int[arr[5]]) + nope;` has `array index 5 is past the end of the array` twice in Clang, never in subc.
- 2026-12-27T21:53:05.845Z  Tzvetan Mikov <tmikov@gmail.com>  comment
    More of 3, 2026-12-27: the outermost assignment. 'void f(void) { char *cp; int a58; cp = &a55; }' (and '= a55', '= a55 + 1', '= *a55'): after the correction to a58 Clang says nothing of the types, subc has 'incompatible pointer types assigning to ...'. As an initializer, or with a55 in parentheses or subscripted, both have it.
- 2026-12-28T00:47:07.109Z  Tzvetan Mikov <tmikov@gmail.com>  comment
    More of 1, measured 2026-12-28: a name with two corrections equally near is one without a correction, `use of undeclared identifier 'aad'` alone (`int aab, aac;`). At the start of a statement too the missing `;` comes first in Clang: `aad 1;`, `aad = 1 2;`, `aad++ 1;` and `aad }` have `expected ';' after expression`, then the undeclared name. subc reports the name, and for `aad 1;`, `aad++ 1;` and `aad }` nothing of the `;`. A name without any near one (`zzzz 1;`, `zzzz }`, `zzzz++ 1;`) is reported at once in Clang as well, and the `;` is not.
- 2026-12-31T08:08:02.413Z  Tzvetan Mikov <tmikov@gmail.com>  comment
    More of 1, measured 2026-12-31: conditions. `if (und = 1) { }`, `if (i = und) { }`, `while (und |= 1) { }`: Clang gives `using the result of an assignment as a condition without parentheses` with its two notes, then `use of undeclared identifier 'und'`; subc the reverse. The texts and the places are the same (tests/filecheck/condition-warnings-errors.check.c).

    After 50 undeclared names Clang tries no correction any more and drops the expression with such a name at once: with `-ferror-limit=0` it does not give the warning then; subc does.
- 2026-12-31T23:29:56.964Z  Tzvetan Mikov <tmikov@gmail.com>  comment
    The expression built again, measured 2026-12-31: with `void all(int *) __attribute__((nonnull));` and `some` not declared, `__builtin_choose_expr(1, all, some)(0);` has `null passed to a callee that requires a non-null argument` twice in Clang, once in subc; so has `all(0), some;`, and `array argument is too small` of a `[static 3]` parameter. `not enough variable arguments in 'f' declaration to fit a sentinel` and `missing sentinel in function call` come the second time at the name of the function and no more at its `(`. With another error in the place of the undeclared name (`s.nope`) both compilers give each once.
- 2027-01-01T03:22:10.039Z  Tzvetan Mikov <tmikov@gmail.com>  comment
    2027-01-01, measured again with Clang 18.1.3, x86-64 Linux, `-fsyntax-only -ferror-limit=0`. Of item 3, `(1, cih)` has no warning in subc any more, as in Clang; the error of the conversion in `f(arrr)` is left. Items 1, 2 and 4 and the comments are as described.
