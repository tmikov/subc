---
id: 01a2bef3-6bab-704b-94d8-4e00caceaae8
title: "Sema: five places take a value this host cannot compute for no constant"
type: bug
status: open
resolution: null
component: project
assignee: null
created: 2026-12-28T23:19:13.579Z
creator: Tzvetan Mikov <tmikov@gmail.com>
---

Found 2026-12-28 at db457a8. Five places of the constant evaluator refuse a value this host cannot compute (`ConstValue::known`) as if it were no constant. The rest of the evaluator keeps it as an unknown value: not evaluated, it is a constant expression as in Clang; evaluated, it is the error `constant expression cannot be evaluated on this host` where it is required, and a valid static initializer. All inputs with `--target=aarch64-linux-gnu` on x86-64; Clang 18 accepts each of them, with the warnings named, and evaluates each `__builtin_constant_p` below to 1.

1. Addresses (SemaConstAddress.c: `integerToPointer()`, `subscriptNode()`, the pointer and the address arithmetic): `int *q1 = &arr[(int)1.0L];`, `int *q2 = arr + (int)1.0L;`, `long q3 = (long)&arr + (int)1.0L;`, `int *q4 = (int *)(long)8.0L;` are `initializer element is not a compile-time constant`. An address has no form with an unknown offset. Wrong without a word: `__builtin_constant_p((int *)(long)1.0L)` and `__builtin_constant_p("abc" + (int)0.0L)` are 0.
2. `Sema_nullPointerKind()` (SemaConvert.c): `int *n1 = __builtin_isnan(1.0L);` and `int *n2 = 0 ? 1 : (int)0.5L;` are errors, `incompatible integer to pointer conversion` and `initializer element is not a compile-time constant`; Clang: `expression which evaluates to zero treated as a null pointer constant`, a warning. Whether it is one depends on the value, which cannot be told here: the error should say so.
3. `foldLockFree()` (SemaConstBuiltin.c), an unknown size: `enum { L1 = 0 && __atomic_always_lock_free((int)4.0L, 0) };` has the folding warning under -pedantic, Clang nothing; `enum { L2 = __atomic_always_lock_free((int)4.0L, 0) };` is `expression is not an integer constant expression`. Wrong without a word: `__builtin_constant_p(__atomic_always_lock_free((int)4.0L, 0))` is 0.
4. `foldFpclassify()` (SemaConstBuiltin.c), an unknown value of the argument selected: `enum { F1 = __builtin_fpclassify(0, 1, (int)2.0L, 3, 4, 1.0) };` is `expression is not an integer constant expression`, the same as a static initializer is not a compile-time constant, and `0 && ...` of it has the folding warning under -pedantic; Clang has none of these.
5. `readUnit()` (SemaConstBuiltin.c), an unknown character: with `static const char ks[2] = {(char)97.0L, 0};`, `enum { S1 = __builtin_strcmp(ks, "a") };` is `expression is not an integer constant expression` and `int s2 = __builtin_strcmp(ks, "a");` not a compile-time constant; Clang accepts both. Wrong without a word: `__builtin_constant_p(__builtin_strcmp(ks, "a"))` is 0.

3 to 5 want `unknownResult()`, and `SemaConst_undecidedCall()` for the sizes and characters that have no result; 1 a cause of its own in a result without a value, so that the error and `__builtin_constant_p` can tell it from an operand that is not a constant.

## Log

- 2026-12-28T23:19:13.579Z  Tzvetan Mikov <tmikov@gmail.com>  created
- 2026-12-30T04:09:53.813Z  Tzvetan Mikov <tmikov@gmail.com>  comment
    One more input of 2: `int *p = __builtin_constant_p(1.0L) ? (int)0.0L : 0;` has the errors `incompatible integer to pointer conversion` and `initializer element is not a compile-time constant`; Clang gives only the warning about the null pointer constant.
