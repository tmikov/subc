# Integer constant evaluation: Clang 18 as the reference, GCC 13 for contrast

Measured 2026-12-19 with Ubuntu clang 18.1.3 and gcc 13.3.0 (plus aarch64-linux-gnu-gcc 13).
Commands: `clang -std=c11 -fsyntax-only -fno-caret-diagnostics --target=T [-pedantic | -Wall |
-Weverything]` for T in x86_64-linux-gnu, aarch64-linux-gnu, arm64-apple-macos and x86_64-apple-macos;
`gcc -std=c11 -fsyntax-only [-pedantic]`. Values come from `clang -S -emit-llvm` of
`__typeof__(E) v = E;` (and of enumerators), types from a deliberate pointer-type mismatch or a
`_Generic` miss. Raw data: `/tmp/p4research/results.json`; harness: `/tmp/p4research/harness/`
(`cases.py`, `run.py`, `report2.py`). Unless a row says otherwise, all four targets give the same
result: all four are LP64 and have `__int128`. They differ in plain `char` (unsigned only on
aarch64-linux), `wchar_t` (`unsigned int` on aarch64-linux, `int` elsewhere) and `long double`.

## 0. Summary of Clang's rules (C mode)

Clang decides twice. First a structural ICE check (`CheckICE`) classifies the expression as ICE,
"ICE if unevaluated" or not-ICE. Then the constant evaluator computes a value; it keeps at most
one note. Of the problems that keep a value (overflow, a shift problem: `CCEDiag`) it keeps the
first. A fold failure (a division by zero, a non-constant operand: `FFDiag`) replaces such a note,
unless a fold failure was recorded before, whose note then stays (`hasPriorDiagnostic()`, in the
folding modes C uses). Measured with -pedantic: `enum { A = (1 << 32) + 1/0 };` notes `division
by zero`; `int x; enum { C = (1 << 32) + x };` has no note (C prints no note for a non-constant);
`enum { D = ci*0 + (1 << 32) + (2147483647 + 1) };` notes the shift.

1. **What makes an expression not an ICE:**
   - a reference to any object, even a `const int` with a constant initializer;
   - a function call (other than `__builtin_constant_p` and similar builtins), a compound literal,
     a string literal subscript or dereference;
   - any cast from a pointer (`(long)(char*)0`, `(long)&x`), and pointer comparisons or
     differences;
   - floating operands, except a floating *literal* (parentheses allowed) that is the immediate
     operand of a cast to an integer type. Even then the cast is not an ICE if the value is out of
     range (`(int)1e10`), and anything else floating is never one: `(int)-1.5`, `(int)+1.5`,
     `(int)(1.5+1.5)`, `(int)(float)1.5`, `1.5 > 1.0`, `(int)(1 ? 1.5 : 2)`;
   - a VLA type in `sizeof`, including `sizeof(int[ci])`;
   - a statement expression.

   "ICE if unevaluated": `/` and `%` whose right operand evaluates to 0, `INT_MIN / -1` and
   `INT_MIN % -1` (any signed type), and a comma whose operands are ICEs. These are fine where
   they are not evaluated: `0 && 1/0`, `1 || 1/0`, `1 ? 2 : 1/0`, `0 ? 1/0 : 2` and
   `0 ? (1,2) : 3` are ICEs. A not-ICE operand stays not-ICE even where it is unevaluated:
   `0 && x`, `1 ? 2 : x` and `0 && f()` are not ICEs, but they can be folded.
2. **Signed overflow (`+ - *`, unary `-`) and every shift problem (negative count, count >= width,
   negative left operand, shifting into or past the sign bit) do not affect ICE status.** In an
   ICE, overflow produces `warning: overflow in expression; result is V with type 'T'
   [-Winteger-overflow]` at the operator, once for each overflowing operation that is evaluated.
   Shift problems inside an ICE are silent in constant contexts. The only exception is
   `-Wshift-overflow` (bits lost beyond the sign bit), which is on by default and fires in every
   context. The values wrap modulo 2^N. A shift count that is too large is clamped to width-1
   (`1 << 32` gives `INT_MIN`, `1LL << 64` gives `LLONG_MIN`, `5 << 33` gives `INT_MIN`). A
   negative count shifts the other way (`1 << -1` gives 0, `1 >> -1` gives 2).
3. **Where an ICE is required but folding is allowed** (enumerator value, bit-field width,
   `_Static_assert`, `case`): a not-ICE that the evaluator folds is accepted. Its value is the
   evaluator's: wrapping overflow and saturating float-to-int, i.e. NaN becomes 0, out-of-range
   becomes INT_MIN/INT_MAX, and to unsigned, negative becomes 0. The diagnostic is
   `warning: expression is not an integer constant expression; folding it to a constant is a GNU
   extension [-Wgnu-folding-constant]`, followed by the evaluator's note.
   **This warning is off by default**; `-pedantic`, `-Wgnu` and `-Wgnu-folding-constant` turn it
   on. Inside a folded (not-ICE) expression, overflow and shift UB become *notes* under that
   warning rather than the `-Winteger-overflow` warning. With the default flags they are silent:
   `enum { E = ci * 2147483647 }` is accepted with no diagnostic and the value wraps. Only an
   integer division or remainder by zero, or a non-constant (an object, a call, or an address
   converted to an integer: `(long)&gx` gives ICEE + n-conv), makes folding fail:
   `error: expression is not an integer constant expression` (for `_Static_assert`:
   `error: static assertion expression is not an integral constant expression`), plus the
   evaluator's note if there is one. A plain non-constant (`x`, `f()`, `0*x`) gets **no note** in C.
4. **`_Alignas(e)` and `__attribute__((aligned(e)))` take no folding:** anything that is not an
   ICE gives `error: 'aligned' attribute requires integer constant` (same text for both), plus the
   evaluator's note if it has one. Overflow inside an ICE is still only the warning.
5. **Array sizes (file scope and struct members):** an ICE gives a constant array (overflow is
   only warned). A not-ICE size is a VLA, and Clang then tries to fold it:
   - The fold succeeds if the evaluation has no "undefined behaviour" and the result is not
     negative. The result is `warning: variable length array folded to constant array as an
     extension [-Wgnu-folding-constant]`, **on by default**, at the declarator name.
   - The fold fails on signed overflow (note "value ... outside the range"), on float-to-int out
     of range, on any division by zero (floating too), or on a negative result. It does not fail
     on shift problems: `int a[ci + (1 << -1)]` folds.
   - When the fold fails: `error: variable length array declaration not allowed at file scope`, or
     for a member `error: fields must have a constant size: 'variable length array in structure'
     extension will never be supported`. With the default flags there is **no note**; the notes
     hang off the off-by-default `warning: variable length array used [-Wvla]`.
6. **File-scope initializers** need no ICE. Anything the evaluator can fold to a number or an
   address constant is accepted, silently, including `(int)1e10`, `(1, 2)`, `"abc"[1]`, `ci`,
   `(long)&gx`, `&gx - &gx`, out-of-range pointer arithmetic and `(int)NaN`. Failure (a division
   by zero, a non-constant, an address truncated to a narrower type, address arithmetic other
   than `+`/`-` of an integer) gives `error: initializer element is not a compile-time constant`.
   Its location is the "culprit": the operator of the outermost subexpression that is not
   constant, or the cast or name. Two kinds of warning appear here but are suppressed in constant
   contexts:
   - The runtime warnings `-Wdivision-by-zero`, `-Wshift-count-negative`,
     `-Wshift-count-overflow` and `-Wshift-negative-value`. They appear even for operands that are
     not evaluated, such as `0 && (1/0)`.
   - The `-Winteger-overflow` check, which walks the full expression but skips `?:` (both the
     condition and the arms).
7. **System headers:** every warning above, including the `-Wgnu-folding-constant` ExtWarn, the
   pedantic ones and the warnings without a flag, is suppressed in a declaration in a system
   header. Errors are not. A macro defined in a system header and expanded in the user's file
   still warns at the expansion, with `note: expanded from macro 'M'`.
8. **Types in messages** are printed with the typedef sugar Clang keeps: `(I)2147483647 + (I)1`
   gives `with type 'I' (aka 'int')`, but `(I)2147483647 + 1` gives `'int'`. The same holds for
   the range note's `type 'I' (aka 'int')`.

GCC 13 (`-std=c11`) differs throughout:
- Overflow, `INT_MIN/-1` and shifts that are UB in C11 (`1 << 31`, `-1 << 1`, a count >= width,
  a negative count) make the expression non-constant. Arrays then become VLAs: `warning: variably
  modified 'a' at file scope` if GCC can fold, otherwise `error: variably modified 'a' at file
  scope`. `-pedantic` adds `overflow in constant expression [-Woverflow]` or `... is not an integer
  constant expression [-Wpedantic]`.
- GCC folds `x*0` and `x && 0` but not `ci`, comma, `"abc"[1]` or `(int){1}`.
- GCC always warns `division by zero [-Wdiv-by-zero]`.

## 1. Notation

Contexts (one declaration per file; `{E}` is the expression; **W** = `!(E)+1`, always 1 or 2,
which tests constancy without tripping value checks):

| key | declaration |
|---|---|
| arr | `int a[W];` (file scope) — arrRaw: `int a[E];` |
| mem | `struct T { int m[W]; };` |
| enum | `enum { X = E };` |
| bf | `struct B { unsigned f : W; };` |
| sa | `_Static_assert(W, "");` |
| alignas | `_Alignas(W) char v;` |
| aligned | `int v __attribute__((aligned(W)));` |
| init | `__typeof__(E) i = E;` (file scope) |
| pinit | `char *p = buf + !(E);` (file scope, `char buf[10]`) |
| case | `void g(void) { switch (x) { case W: break; } }` |

Prelude: `extern int x; int gx; const int ci = 5; char buf[10]; struct S { int a; int m; };
enum E1 { A1 = 5 }; int f(void);`

Groups: **FOLD** = enum, bf, sa, case. **ARR** = arr, mem. **AL** = alignas, aligned.
**INIT** = init, pinit.

Artifacts to ignore: in `init`, a non-runtime warning (`-Wshift-overflow`, `-Wmultichar`,
`-Wgnu-alignof-expression`, ...) appears twice because `__typeof__(E)` parses E again. With W,
`warning: converting the result of '<<' to a boolean always evaluates to true|false
[-Wtautological-constant-compare]` (default on) appears in sa, pinit and case for shift
expressions, and `-Wint-in-bool-context` with `-Wall` (`converting the result of '<<' to a
boolean; did you mean '(E) != 0'?`).

Abbreviations for the recurring diagnostics (verbatim texts; the location is in brackets):

| abbr | text | flag / default | location |
|---|---|---|---|
| OVF(v,T) | `warning: overflow in expression; result is v with type 'T'` | -Winteger-overflow, on | operator (unary `-`: the `-`) |
| GF | `warning: expression is not an integer constant expression; folding it to a constant is a GNU extension` | -Wgnu-folding-constant, **off** (on with -pedantic / -Wgnu) | expression start |
| VLAF | `warning: variable length array folded to constant array as an extension` | -Wgnu-folding-constant, **on** | declarator name |
| VLAE | `error: variable length array declaration not allowed at file scope` | — | declarator name |
| FLDE | `error: fields must have a constant size: 'variable length array in structure' extension will never be supported` | — | member name |
| VLAW | `warning: variable length array used` (carries the notes for VLAE/FLDE/VLAF) | -Wvla, off | `[` |
| ICEE | `error: expression is not an integer constant expression` (enum, bit-field, case) | — | expression start |
| SAE | `error: static assertion expression is not an integral constant expression` | — | expression start |
| ALE | `error: 'aligned' attribute requires integer constant` (`_Alignas` too) | — | expression start |
| INITE | `error: initializer element is not a compile-time constant` | — | culprit |
| ITYPE(T) | `error: integer constant expression must have integer type, not 'T'` (enum, bf, case) | — | expression start |
| n-div0 | `note: division by zero` (integer or floating) | | operator |
| n-range(v,T) | `note: value v is outside the range of representable values of type 'T'` (v: exact integer, or float as `1.0E+10`, `9.999999999999999E+38`, `+Inf`, `NaN`) | | operator, or the cast for conversions |
| n-conv | `note: this conversion is not allowed in a constant expression` (pointer to integer; the C++ text "reinterpret_cast" never appears in C) | | cast |
| n-shbig(n,T,w) | `note: shift count n >= width of type 'T' (w bits)` | | operator |
| n-shneg(n) | `note: negative shift count n` | | operator |
| n-negval(v) | `note: left shift of negative value v` | | operator |
| n-discard | `note: signed left shift discards bits` | | operator |
| DIV0W / REM0W | `warning: division by zero is undefined` / `warning: remainder by zero is undefined` | -Wdivision-by-zero, on; runtime-only | operator |
| SHNEG | `warning: shift count is negative` | -Wshift-count-negative, on; runtime-only | operator |
| SHBIG | `warning: shift count >= width of type` | -Wshift-count-overflow, on; runtime-only | operator |
| SHNV | `warning: shifting a negative signed value is undefined` | -Wshift-negative-value, on; runtime-only | operator |
| SHOVF(h,b,T,w) | `warning: signed shift result (0xh) requires b bits to represent, but 'T' only has w bits` | -Wshift-overflow, on; **every context** | operator |
| SSO(h,T) | `warning: signed shift result (0xh) sets the sign bit of the shift expression's type ('T') and becomes negative` | -Wshift-sign-overflow, **off** (-Weverything) | operator |
| ENUMR(v) | `warning: ISO C restricts enumerator values to range of 'int' (v is too large)` / `(v is too small)` | -Wpedantic | enumerator name |

"Runtime-only": emitted through Clang's runtime-behaviour path. It is silent in ICE and constant
contexts (array bounds, enum, bit-field, `_Static_assert`, `case`, alignment) and active in
file-scope initializers, even for operands that are not evaluated.

`-Wall` adds nothing to constant evaluation (only `-Wint-in-bool-context` and `-Wunused-variable`
in these tests). `-Weverything` adds VLAW (with the notes), SSO, `-Wsign-conversion`,
`-Wcomma` (`possible misuse of comma operator here`), `-Wfloat-zero-conversion` (`implicit
conversion from 'double' to '_Bool' changes non-zero value from NaN to true`),
`-Wnull-pointer-subtraction` (`performing pointer subtraction with a null pointer has undefined
behavior`) and `-Warray-bounds-pointer-arithmetic` (`the pointer incremented by 11 refers past the
end of the array (that has type 'char[10]')`, `the pointer decremented by 1 refers before the
beginning of the array`). Clang never warns about `__int128` under `-pedantic`; GCC does:
`ISO C does not support '__int128' types [-Wpedantic]`.

## 2. Signed overflow

All of these are ICEs: they are accepted in **every** context (FOLD, ARR, AL, INIT, case) with
OVF and the wrapped value. arrRaw rejects a negative wrapped value with
`error: 'a' declared as an array with a negative size` at the name. A zero value is accepted;
`-pedantic` adds `warning: zero size arrays are an extension [-Wzero-length-array]`.

| E | value : type | Clang (all contexts) | -pedantic adds | GCC 13 |
|---|---|---|---|---|
| `2147483647 + 1` | -2147483648 : int | OVF(-2147483648,int) @`+` | — | `warning: integer overflow in expression of type 'int' results in '-2147483648' [-Woverflow]`; not an ICE: arr gives `warning: variably modified 'a' at file scope`; AL `error: requested alignment is not an integer constant`; -pedantic `overflow in constant expression [-Woverflow]` (enum, init, arrRaw), `bit-field 'f' width not an integer constant expression`, `expression in static assertion is not an integer constant expression`, `case label is not an integer constant expression` [-Wpedantic] |
| `-2147483647 - 2` | 2147483647 : int | OVF(2147483647,int) | — | same pattern |
| `-(-2147483647-1)` | -2147483648 : int | OVF(-2147483648,int) @ unary `-` | — | `integer overflow in expression '-2147483648' of type 'int' results in '-2147483648'` |
| `65536 * 65536` | 0 : int | OVF(0,int) | arrRaw: zero-size | same pattern |
| `2147483647 * 2` | -2 : int | OVF(-2,int) | — | same |
| `(-2147483647-1) * -1` | -2147483648 : int | OVF(-2147483648,int) | — | same |
| `2147483647u + 1`, `0u - 1`, `-1u` | 2147483648 / 4294967295 / 4294967295 : unsigned int | nothing | enum: ENUMR(2147483648 / 4294967295) too large | nothing |
| `18446744073709551615ULL + 1` | 0 : unsigned long long | nothing | — | nothing |
| `9223372036854775807LL + 1` | LLONG_MIN : long long | OVF(-9223372036854775808,long long) | enum: ENUMR(-9223372036854775808 too small) | `... of type 'long long int' ...` |
| `9223372036854775807LL * 2` | -2 : long long | OVF(-2,long long) | — | same |
| `-(-9223372036854775807LL-1)` | LLONG_MIN | OVF(...,long long) | enum ENUMR | same |
| `9223372036854775807L + 1` | LONG_MIN : long | OVF(-9223372036854775808,long) | enum ENUMR | `'long int'` |
| `((__int128)1 << 126) * 2` | -2^127 : __int128 | OVF(-170141183460469231731687303715884105728,__int128); enum also `warning: enumeration values exceed range of largest integer [-Wenum-too-large]` | enum ENUMR | `results in '-0x80000000000000000000000000000000'` (GCC prints __int128 values in hex) |
| `((__int128)1 << 127) * 2` | 0 : __int128 | OVF(0,__int128) | arrRaw zero-size; -Weverything SSO(80000000000000000000000000000000,__int128) | arr/mem **error** variably modified; AL error; enum etc. OK + -Woverflow |
| `(__int128)(~(unsigned __int128)0 >> 1) + 1` | -2^127 | OVF; enum + -Wenum-too-large | enum ENUMR | -Woverflow |
| `-((__int128)1 << 127)` | -2^127 | OVF; enum + -Wenum-too-large | -Weverything SSO | -Woverflow |
| `((unsigned __int128)1 << 127) * 2` | 0 | nothing | — | -pedantic: __int128 |
| `(signed char)127 + 1` | 128 : int | nothing (promotion) | | |
| `(short)32767 * (short)32767` | 1073676289 : int | nothing | | |
| `(unsigned short)65535 * (unsigned short)65535` | -131071 : int | OVF(-131071,int): promotes to signed int | — | -Woverflow |
| `(unsigned char)255 << 24` | -16777216 : int | nothing (shift into sign bit) | -Weverything SSO(FF000000,int) | arr: **error** variably modified; -pedantic enum `enumerator value for 'X' is not an integer constant expression` |
| `sizeof(2147483647 + 1)` | 4 : unsigned long | nothing (unevaluated) | | nothing |
| `0 && (2147483647 + 1)` | 0 | nothing (not evaluated) | | nothing |
| `(2147483647 + 1) * 0` | 0 | OVF(-2147483648,int): the subexpression is evaluated | | -Woverflow |
| `(2147483647 + 1) + (2147483647 + 1)` | 0 | three warnings, in order: OVF(-2147483648) @ first `+`, OVF(-2147483648) @ second, OVF(0) @ middle `+` | | two -Woverflow |
| `(long long)(2147483647 + 1)` | -2147483648 : long long | OVF(-2147483648,int) | | |
| `(2147483647 + 1) ? 1 : 2` | 1 | arr, enum, sa: OVF. **init: nothing** (the initializer overflow check skips `?:`) | | -Woverflow everywhere |
| `-2147483648` | -2147483648 : **long** | nothing (literal 2147483648 is `long`) | | |
| `(1 << 30) * 2` | INT_MIN | OVF(-2147483648,int) | | |

Overflow in initializers (`int y = ...;` at file scope): OVF for `-(-2147483647-1)`,
`(int)(2147483647 + 1)`, `!(...)`, `~(...)`, `+(...)`, `(...) == 0`, `_Bool b = 2147483647 + 1`,
`{ 2147483647 + 1 }` in an array or struct initializer, `buf + (2147483647 + 1)`, `(x, 0)` (with
`-Wunused-value`) and `sizeof(int[2147483647 + 1])`; the last then gives `error: array size is
negative`. **No warning** for `1 ? 2147483647 + 1 : 0`, `(2147483647 + 1) ? 1 : 0`,
`1 ? 0 : 2147483647 + 1` or `0 && (2147483647 + 1)`. In enums the evaluator warns only on the
side it evaluates: `enum { Y = 1 ? 0 : 2147483647 + 1 }` is silent, while
`enum { Y = (2147483647 + 1) ? 1 : 0 }` and `enum { Y = 1 ? 2147483647 + 1 : 0 }` warn.

Overflow inside a **not-ICE** expression (the operand `ci` makes it one):
- `enum { E = ci + 2147483647 - 2147483647 }`: accepted silently with the default flags. With
  `-pedantic`: GF + n-range(2147483652,int) @ first `+`.
- `enum { E = ci * 2147483647 }`: value 2147483643 (wraps).
- `enum { E = ci + (2147483647 + 1) * 0 }`: GF + n-range(2147483648,int), with no OVF warning.
- `int a[ci + 2147483647 - 2147483647];` and `int a[ci - 4 + (2147483647 + 1) * 0];`: VLAE.
- `int y = ci + 2147483647;`: OVF(-2147483644,int), accepted.
- `_Alignas(ci + 2147483647) char a;`: ALE + n-range(2147483652,int).

## 3. Division and remainder

| E | value | FOLD | ARR | AL | INIT | GCC 13 |
|---|---|---|---|---|---|---|
| `1 / 0`, `0 / 0`, `1u / 0u`, `(__int128)1 / 0` | — | ICEE + n-div0 (sa: SAE + n-div0) | VLAE / FLDE, no note (VLAW carries `note: division by zero`) | ALE + n-div0 | DIV0W + INITE | `division by zero [-Wdiv-by-zero]` + per-context error (`enumerator value for 'X' is not an integer constant`, `bit-field 'f' width not an integer constant`, `expression in static assertion is not constant`, `requested alignment is not an integer constant`, `initializer element is not constant`, `case label does not reduce to an integer constant`, `variably modified 'a' at file scope`) |
| `1 % 0` | — | same (note text is still `division by zero`) | same | same | REM0W + INITE | same |
| `(-2147483647-1) / -1` | INT_MIN : int (wrapped) | **accepted**; -pedantic: GF + n-range(2147483648,int) @ `/` | VLAE / FLDE | ALE + n-range(2147483648,int) | OK, no diagnostic | `integer overflow in expression of type 'int' results in '-2147483648' [-Woverflow]`, accepted (arr: VLA warning) |
| `(-2147483647-1) % -1` | 0 | same as above (note "value 2147483648 ...") | VLAE | ALE + note | OK | `... results in '0'` -Woverflow |
| `(-9223372036854775807LL-1) / -1`, `% -1` | LLONG_MIN / 0 | accepted; -pedantic GF + n-range(9223372036854775808,long long) | VLAE | | OK | -Woverflow |
| `((__int128)1 << 127) / -1` | -2^127 | accepted (enum: -Wenum-too-large); -pedantic GF + n-range(170141183460469231731687303715884105728,__int128) | VLAE | | OK | arr error |
| `-7 / 2`, `-7 % 2`, `7 % -2`, `-7 / 2u` | -3, -1, 1, 2147483644u | truncation toward zero | | | | |
| `(int)(1.0 / 0)` | 2147483647 (inf saturated) | accepted; -pedantic GF + n-div0 (floating division by zero is a note, not a failure, in FOLD) | VLAE | | OK silent | GCC: not constant in enum/sa/arr; init OK + -Wdiv-by-zero |
| `(1 / 0) * 0` | — | ICEE + n-div0 | VLAE | | DIV0W + INITE @ `*` | error |
| `0 && (1/0)`, `1 \|\| (1/0)`, `1 ? 2 : 1/0`, `0 ? 1/0 : 2` | 0, 1, 2, 2 | ICE, OK, silent | OK | OK | OK + DIV0W (runtime-only, still emitted at file scope) | OK, silent |
| `1 && (1/0)`, `0 \|\| (1/0)` | — | ICEE + n-div0 @ `/` | VLAE | | DIV0W + INITE | error |

Also: inside a function, `int v[1 / 0];` is a VLA and accepted with no warning at all;
`static int v[1 / 0];` gives `error: variable length array declaration cannot have 'static'
storage duration`. `double y = 1.0 / 0;`, `double y = 0.0 / 0.0;` and `double y = 1e308 * 10;`
at file scope are accepted silently (GCC warns on the first).

## 4. Shifts

In ICE contexts Clang never makes a shift non-constant and says nothing, except SHOVF.
Values: the count is clamped to width-1; a negative count reverses the direction; `>>` of a
negative value is arithmetic.

| E | value : type | FOLD / ARR / AL | INIT | -Weverything | GCC 13 |
|---|---|---|---|---|---|
| `1 << -1` | 0 : int (= 1>>1) | OK, silent | SHNEG @`<<` | | `left shift count is negative [-Wshift-count-negative]` + **error** in every context |
| `1 >> -1` | 2 | OK | SHNEG | | `right shift count is negative` + error |
| `1 << 32` | -2147483648 (= 1<<31) | OK (arrRaw: negative size) | SHBIG | | `left shift count >= width of type [-Wshift-count-overflow]`; enum etc. OK; arr **error** variably modified |
| `1 >> 32` | 0 | OK | SHBIG | | `right shift count >= width of type` |
| `1 << 31` | INT_MIN | OK | OK (no runtime warning) | SSO(80000000,int) | arr/mem/AL **error** (C11 UB); enum etc. OK |
| `3 << 30` | -1073741824 | OK | OK | SSO(C0000000,int) | arr error |
| `2 << 31` | 0 | **SHOVF(100000000,34,int,32)**, OK | SHOVF | | `result of '2 << 31' requires 34 bits to represent, but 'int' only has 32 bits [-Wshift-overflow=]`; arr error |
| `5 << 33` (enum) | INT_MIN (5<<31 truncated) | OK, silent | | | |
| `-1 << 1` | -2 | OK | SHNV | | arr error; enum OK |
| `-1 << 0` | -1 | OK | SHNV | | arr error |
| `-1 >> 1`, `-8 >> 1`, `-7 >> 1` | -1, -4, -4 | OK | OK | | |
| `1u << 32` | 2147483648u (= 1u<<31) | OK (-pedantic enum ENUMR) | SHBIG | | -Wshift-count-overflow |
| `1u << 31` | 2147483648u | OK | OK | | |
| `1LL << 63` / `1L << 63` | LLONG_MIN : long long / long | OK | OK | SSO(8000000000000000,long long/long) | arr error |
| `1LL << 64` | LLONG_MIN (clamped) | OK | SHBIG | | -Wshift-count-overflow |
| `1LL << 62 << 1` | LLONG_MIN | OK | OK | SSO | arr error |
| `(char)1 << 31`, `(unsigned char)1 << 31`, `(_Bool)1 << 31`, `1 << (char)31` | INT_MIN : int (promoted) | OK | OK | SSO(80000000,int) | arr error |
| `(char)1 << 32` | INT_MIN : int | OK | SHBIG | | |
| `(short)-1 << 1` | -2 : int | OK | SHNV | | |
| `(unsigned char)1 << 8` | 256 : int | OK | | | |
| `(__int128)1 << 127` | -2^127 : __int128 | OK (enum: -Wenum-too-large) | OK | SSO(80000000000000000000000000000000,__int128) | arr error |
| `(__int128)1 << 128` | -2^127 (clamped) | OK (enum: -Wenum-too-large) | SHBIG | | -Wshift-count-overflow |
| `(unsigned __int128)1 << 128` | 2^127 | OK | SHBIG | | |
| `(__int128)1 << 64`, `(__int128)-1 >> 127` | 2^64, -1 | OK | | | |
| `1 << (__int128)200` | INT_MIN : int (the result has the promoted *left* type) | OK | SHBIG | | |
| `1 << (__int128)3`, `1 << 1LL`, `(short)1 << 1L` | 8 / 2 / 2 : int | | | | |
| `0 << 32`, `0 << -1` | 0 | OK | SHBIG / SHNEG | | GCC accepts in enum |
| `1 << 4294967296LL` | INT_MIN | OK | SHBIG | | |
| `0 && (1 << 32)` | 0 | OK + `warning: use of logical '&&' with constant operand [-Wconstant-logical-operand]`, `note: use '&' for a bitwise operation`, `note: remove constant to silence this warning` | same + SHBIG (unevaluated, still warned) | | silent |

Shifts inside a **not-ICE** expression (folded; `ci +` prefix; notes appear with -pedantic in
FOLD, with -Wvla in ARR). The fold still succeeds, ARR gives VLAF, and the values follow the same
clamping:
- `ci + (2 << 31)`: SHOVF (default) + GF + n-discard; value 5 (2<<31 truncates to 0).
- `ci + (1 << -1)`: GF + n-shneg(-1); value 5.
- `ci + (1 >> 32)`: GF + n-shbig(32,int,32); value 5.
- `ci + (1u << 32)`: GF + n-shbig(32,unsigned int,32); value 2147483653.
- `ci + ((__int128)1 << 128)`: n-shbig(128,__int128,128).
- `ci + (-1 << 1)` in an array: n-negval(-1) under VLAW, VLAF.
- `ci + (1 << 31)`, `ci + (3 << 30)`, `ci + (1LL << 63)`, `ci + (-1 >> 1)`: no note (shifting
  into the sign bit is not UB for Clang's C evaluator).

## 5. Conversions

### 5a. Explicit casts (FOLD/ARR/AL/INIT as in §0)

| E | value : type | ICE? | FOLD | ARR | AL | INIT | GCC 13 |
|---|---|---|---|---|---|---|---|
| `(int)2147483648LL` | -2147483648 | yes | OK, silent (implementation-defined, modulo 2^32) | OK | OK | OK | same |
| `(int)4294967296LL`, `(signed char)200`, `(short)65535`, `(unsigned)-1`, `(unsigned char)256`, `(_Bool)2` | 0, -56, -1, 4294967295, 0, 1 | yes | OK silent | | | | same |
| `(char)200`, `(char)-1` (+0) | -56, -1 (x86-64 Linux, both macOS); **200, 255** (aarch64-linux) | yes | OK | | | | |
| `(long long)((unsigned __int128)1 << 64)` | 0 | yes | | | | | |
| `(int)1.5`, `(int)(1.5)`, `(int)1.5L`, `(int)0x1p4`, `(int)2147483647.5`, `(_Bool)0.5`, `(_Bool)1.5 + 0`, `(unsigned long long)1e19`, `(__int128)1e38` | 1, 1, 1, 16, 2147483647, 1, 1, 10^19, 99999999999999997748809823456034029568 | **yes** (floating literal, immediate operand, in range) | OK silent | OK | OK | OK | same |
| `(int)1e10`, `(int)1e10f`, `(int)2147483648.0` | 2147483647 (saturated) | no | OK; -pedantic GF + n-range(1.0E+10 / 2147483648, int) @ cast | VLAE | ALE + n-range | OK silent | GCC accepts everywhere except alignas; arr: VLA warning |
| `(int)-1e10` (enum) | -2147483648 | no | as above | | | | |
| `(unsigned)-1.0`, `(unsigned long long)-1.0` | 0 | no | OK; -pedantic GF + n-range(-1,unsigned int / unsigned long long) | VLAE | ALE + note | OK | GCC accepts; arr VLA warning |
| `(unsigned)-0.5` | 0 | no (unary minus) | OK; -pedantic GF (no note: -0.5 truncates to 0, in range) | **VLAF** (folds) | ALE | OK | |
| `(long long)1e19`, `(__int128)1e39`, `(unsigned char)1e3` | LLONG_MAX, INT128_MAX, 255 | no | GF + n-range(1.0E+19 / 9.999999999999999E+38 / 1000) | VLAE | | OK | |
| `(int)(0.0/0.0)` | 0 | no | OK; -pedantic GF + n-div0 | VLAE | ALE + n-div0 | OK | GCC: **error** in enum/bf/sa/case/arr; init OK |
| `(int)__builtin_nan("")` (`ci +` …) | — | no | GF + n-range(NaN,int) | | | | |
| `(_Bool)(0.0/0.0)` | 1 | no | GF + n-div0 | VLAE | | OK | GCC error in enum/sa |
| `(int)(1.0/0.0)`, `(int)(1e308 * 10)`, `(int)__builtin_inf()` | 2147483647 | no | GF + n-div0 / n-range(+Inf,int) | VLAE | | OK | GCC error in ICE contexts |
| `(int)-1.5` | -1 | **no** (operand of unary minus) | OK; -pedantic GF | arr/mem with W: VLAF; arrRaw: VLAE (the result is negative) | ALE | OK | GCC OK (arr: VLA warning) |
| `(int)+1.5` | 1 | no | GF (pedantic) | VLAF | ALE | OK | |
| `(int)(1.5 + 1.5)` | 3 | **no**: folded | OK; -pedantic GF (no note) | **VLAF** (default warning) | ALE | OK | GCC OK; arr: `variably modified` warning |
| `(int)(float)1.5` | 1 | no | GF (pedantic) | VLAF | ALE | OK | same as above |
| `(int)(1 ? 1.5 : 2)` | 1 | no | GF (pedantic) | VLAF | | OK | |
| `1.5 > 1.0`, `(int)(1.5 > 1.0)` | 1 : int | no | GF (pedantic) | VLAF | ALE | OK | |
| `1.5` itself | — | — | `enum { E = 1.5 }`, `case 1.5:`, `int f : 1.5`: ITYPE(double) (with W, `!(1.5)+1` is an int: OK, -pedantic GF); sa: `warning: implicit conversion from 'double' to '_Bool' changes value from 1.5 to true [-Wliteral-conversion]` and accepted (-pedantic GF) | `int a[1.5]`: `error: size of array has non-integer type 'double'` | ALE (`_Alignas(4.0)` too) | | GCC rejects `_Static_assert(1.5,…)`: `expression in static assertion is not an integer` |

### 5b. Implicit conversions in file-scope initializers (all accepted)

| declaration | Clang 18 (default) | GCC 13 |
|---|---|---|
| `int i = 2147483648;` | `warning: implicit conversion from 'long' to 'int' changes value from 2147483648 to -2147483648 [-Wconstant-conversion]` @ initializer | silent |
| `int i = 4294967296LL;` | `... from 'long long' to 'int' changes value from 4294967296 to 0 [-Wconstant-conversion]` | `overflow in conversion from 'long long int' to 'int' changes value from '4294967296' to '0' [-Woverflow]` |
| `int i = -2147483649LL;` | `... changes value from -2147483649 to 2147483647` | -Woverflow |
| `unsigned u = -1;`, `unsigned char c = -1;`, `unsigned short s = -1;`, `unsigned long ul = -1;`, `char c = -1;` (any target), `_Bool b = 2;`, `struct { unsigned f : 3; } s = { -1 };` | silent | silent |
| `unsigned u = 4294967296LL;` | `... from 'long long' to 'unsigned int' changes value from 4294967296 to 0` | `unsigned conversion from ... [-Woverflow]` |
| `char c = 200;` / `char c = 255;` | signed-char targets: `... from 'int' to 'char' changes value from 200 to -56` / `255 to -1`; aarch64-linux: silent | silent |
| `signed char c = 200;` / `= 128;` | `... to 'signed char' changes value from 200 to -56` / `128 to -128` | silent |
| `unsigned char c = 256;` | `... to 'unsigned char' changes value from 256 to 0` | -Woverflow |
| `short s = 65536;` / `= 32768;` | `... to 'short' changes value from 65536 to 0` / `32768 to -32768` | -Woverflow / silent |
| `int i = sizeof(int) - 5;` | `... from 'unsigned long' to 'int' changes value from 18446744073709551615 to -1` | -Woverflow |
| `int i = (__int128)1 << 64;` | `... from '__int128' to 'int' changes value from 18446744073709551616 to 0` | -Woverflow (hex) |
| `int y = 9223372036854775808;` | `warning: integer literal is too large to be represented in a signed integer type, interpreting as unsigned [-Wimplicitly-unsigned-literal]` + `... from 'unsigned long long' to 'int' changes value from 9223372036854775808 to 0 [-Wconstant-conversion]` | |
| `_Bool b = 0.5;` | `warning: implicit conversion from 'double' to '_Bool' changes value from 0.5 to true [-Wliteral-conversion]` | silent |
| `int i = 1.5;` | `... from 'double' to 'int' changes value from 1.5 to 1 [-Wliteral-conversion]` | silent |
| `int i = 1e10;` / `unsigned u = -1.0;` / `long long ll = 1e19;` | `warning: implicit conversion of out of range value from 'double' to 'int' is undefined [-Wliteral-conversion]` ('unsigned int', 'long long') | `overflow in conversion from 'double' to 'int' changes value from '1.0e+10' to '2147483647' [-Woverflow]` |
| `float fl = 1e40;` | silent | silent |
| `struct { unsigned f : 3; } s = { 8 };` | `warning: implicit truncation from 'int' to bit-field changes value from 8 to 0 [-Wbitfield-constant-conversion]` | `unsigned conversion from 'int' to 'unsigned char:3' changes value from '8' to '0' [-Woverflow]` |
| `struct { int f : 3; } s = { 4 };` / `{ -5 }` | `... changes value from 4 to -4` / `-5 to 3` | silent / -Woverflow |
| `char *p = 1;` | **error**: `incompatible integer to pointer conversion initializing 'char *' with an expression of type 'int' [-Wint-conversion]` (an error by default in Clang 18) | warning `initialization of 'char *' from 'int' makes pointer from integer without a cast [-Wint-conversion]` |
| `char *p = 1 - 1;` | `warning: expression which evaluates to zero treated as a null pointer constant of type 'char *' [-Wnon-literal-null-conversion]` (an ICE of value 0 is a null pointer constant) | silent |
| `char *p = 0;`, `char *p = (char *)1;` | silent | |

## 6. Unevaluated operands, `&&`, `||`, `?:`, comma

| E | value | ICE? | FOLD | ARR | AL | INIT | GCC |
|---|---|---|---|---|---|---|---|
| `0 && (1/0)`, `1 \|\| (1/0)`, `1 ? 2 : 1/0`, `0 ? 1/0 : 2` | 0 / 1 / 2 / 2 | yes | OK silent | OK | OK | OK + DIV0W | OK silent |
| `0 ? (2147483647 + 1) : 2` | 2 | yes | silent | | | silent | |
| `1 ? 2 : (int)1e10` | 2 | no (the arm is not an ICE) | OK; -pedantic GF | VLAF | | OK | OK |
| `0 && x`, `1 \|\| x`, `1 ? 2 : x`, `0 ? x : 2`, `1 ? 1 : x`, `0 && f()` | 0/1/2/2/1/0 | **no** | OK; -pedantic GF (no note) | VLAF | ALE | OK | GCC: ICE, OK silently (arr: VLA warning) |
| `x && 0`, `0 * x`, `x * 0` | — | no, and not foldable | ICEE (SAE), no note | VLAE / FLDE | ALE | INITE @ `&&` / `*` | GCC folds `x*0` and `x && 0`: OK |
| `0 && (1 << -1)` | 0 | yes | silent | | | SHNEG | |
| `(1, 2)` | 2 | no (ICE only if unevaluated) | OK + `warning: left operand of comma operator has no effect [-Wunused-value]`; -pedantic GF | `-Wunused-value` + VLAF | `-Wunused-value` + ALE | `int y = (1, 2);` OK + -Wunused-value; `int y = (0, x);` INITE | **error** in every context, including initializers |
| `0 ? (1, 2) : 3`, `1 ? 1 : (1, 2)`, `0 && (1, 2)` | 3 / 1 / 0 | **yes** | OK + -Wunused-value (+ -Wconstant-logical-operand for `&&`); no GF | OK | | | OK |
| `sizeof((1, 2))` | 4 | yes (sizeof) | silent | | | | |
| `1 ? 1L : 1LL`, `1 ? 1u : -1`, `1 ? (char)1 : (short)1` | long long, unsigned int, int | | | | | | |

Assignment, `++` and `--` (C11 6.6p3) come later; they were not measured here.

## 7. `sizeof` and `_Alignof`

`size_t` is `unsigned long` on all four targets (so is the type of `__builtin_offsetof`);
`ptrdiff_t` is `long`.

| E | value | notes |
|---|---|---|
| `sizeof(int)`, `sizeof 'a'`, `sizeof(L'a')` | 4 | ICE |
| `sizeof(long double)` / `_Alignof(long double)` | 16/16 (x86-64 Linux, aarch64-linux, x86-64 macOS); **8/8** (arm64 macOS) | |
| `sizeof(__int128)`, `_Alignof(__int128)` | 16, 16 | |
| `sizeof(int) - 5`, `-sizeof(int)` | 18446744073709551615, 18446744073709551612 (unsigned long wrap, no warning) | -pedantic enum ENUMR(... too large); `int a[sizeof(int) - 5]` gives `error: array is too large (18446744073709551615 elements)` |
| `sizeof(int[x])` | — | not an ICE, not foldable: FOLD ICEE / SAE, ARR VLAE / FLDE, AL ALE, INIT INITE, all without a note |
| `sizeof(int[ci])` | — | same as above (**not folded**, unlike `int a[ci]`) |
| `void g(int n) { int v[n]; enum { E = sizeof v }; }` | — | ICEE; `int a[sizeof v];` in a function is a VLA (OK); `static int a[sizeof v];` gives `error: variable length array declaration cannot have 'static' storage duration` |
| `sizeof(1 / 0)` | 4 | silent (unevaluated; no -Wdivision-by-zero) |
| `_Alignof(x)` | 4 | `warning: '_Alignof' applied to an expression is a GNU extension [-Wgnu-alignof-expression]` (on by default) |
| `sizeof(f)`, `sizeof(void)`, `_Alignof(void)` | 1 | -pedantic: `warning: invalid application of 'sizeof' to a function type [-Wpointer-arith]`, `... 'sizeof' to a void type`, `... 'alignof' to a void type` |

## 8. Character constants, enumeration constants, pointers in ICE contexts

| E | value : type | notes |
|---|---|---|
| `'a'` | 97 : int | |
| `'\377'`, `'\xff'` | -1 (signed char targets); **255** (aarch64-linux) | so `int a['\377' + 1]` is a zero-size array on x86-64 |
| `'ab'` | 24930 : int | `warning: multi-character character constant [-Wmultichar]`; `'abcd'` = 1633837924, silent by default (`-Wfour-char-constants` gives the same text) |
| `'abcde'` | 1650680933 (the last four) | `-Wmultichar` + `warning: character constant too long for its type` (no flag) |
| `'ab\377'` | 6382335 | -Wmultichar |
| `L'a'` | 97 : int (aarch64-linux: `unsigned int`) | `L'\xffffffff'` = -1, but 4294967295 on aarch64-linux; `L'ab'`: `error: wide character literals may not contain multiple characters` |
| `u'a'` / `U'a'` | `unsigned short` / `unsigned int` | `u8'a'` is not C11: `error: use of undeclared identifier 'u8'` |
| `A1`, `A1 * 2` | 5, 10 : int | enumeration constants are ICEs |
| `__builtin_offsetof(struct S, m)` | 4 : unsigned long | ICE everywhere |
| `(long)&((struct S *)0)->m` | 4 : long | not an ICE (n-conv): FOLD OK, -pedantic GF + n-conv; ARR VLAF; AL ALE + n-conv |
| `(long)(char *)0`, `(long)(void *)16` | 0, 16 | not an ICE, folds: FOLD OK (-pedantic GF + n-conv @ outer cast); ARR VLAF; AL ALE + n-conv; INIT OK |
| `(long)&gx`, `(long)"abc"` | address | **not foldable to an integer**: raw enum ICEE + n-conv; arrRaw VLAE; AL ALE + n-conv. `long y = (long)&gx;` and `(long)&gx + 1`: OK (address constant). `(long)&gx * 2`, `(long)&gx == 0`: INITE @ operator. `int y = (int)(long)&gx;`, `char y = (char)(long)&gx;`, `unsigned y = (unsigned)(unsigned long)&gx;`, `__int128 y = (__int128)(long)&gx;`: INITE @ outer cast; `long long y = (long long)&gx;`, `int *y = (int *)(long)&gx;`: OK. With W, `!((long)&gx)` folds (address non-null): ARR VLAF, FOLD OK |
| `(char *)&gx - (char *)&gx`, `&gx - &gx`, `(char *)0 - (char *)0` | 0 : long | not an ICE, folds: FOLD GF (+ n-conv for the char* casts) |
| `(long)((char *)0 + 4)` | 4 | folds; -pedantic `warning: arithmetic on a null pointer treated as a cast from integer to pointer is a GNU extension [-Wgnu-null-pointer-arithmetic]` + GF + n-conv |
| `(_Bool)&gx`, `&gx == &gx`, `&gx != 0` | 1 | not ICEs; they fold. `&gx != 0`: `warning: comparison of address of 'gx' not equal to a null pointer is always true [-Wtautological-pointer-compare]`; `_Bool y = &gx;`: `warning: address of 'gx' will always evaluate to 'true' [-Wpointer-bool-conversion]` |
| `"abc"[1]`, `*"abc"` | 98, 97 : char | not ICEs, fold: FOLD GF (pedantic), ARR VLAF, AL ALE. GCC rejects them in ICE contexts and `*"abc"` even in initializers |
| `int y = (char *)&gx == (char *)&gx;`, `buf + 1 > buf`, `&gx - &gx` | 1, 1, 0 | OK in initializers |
| `char *y = buf + 11;`, `buf - 1`, `&gx + 2`, `buf + 2147483647 + 1` | | OK, silent by default (only `-Warray-bounds-pointer-arithmetic` under -Weverything) |

## 9. Non-constants per context (exact errors)

| E | arr (file scope) | mem | enum / bf / case | sa | alignas / aligned | init | GCC |
|---|---|---|---|---|---|---|---|
| `x` (extern int), `f()`, `x * 0`, `sizeof(int[x])` | VLAE | FLDE | ICEE | SAE | ALE | INITE @ name / call / operator | `variably modified 'a' at file scope` (error) etc.; GCC accepts `x * 0` |
| `ci` (const int = 5) | **VLAF** | **VLAF** | OK; -pedantic GF | OK; -pedantic GF | **ALE** | OK (`int y = ci;`, `ci + 1`) | GCC rejects `ci` in every ICE context, accepts it in initializers |
| `(int){1}` | VLAF | VLAF | OK (GF) | OK (GF) | ALE | OK | GCC rejects (except `int y = (int){5}`) |
| `({ 1; })` | `error: statement expression not allowed at file scope` everywhere (-pedantic also `warning: use of GNU statement expression extension [-Wgnu-statement-expression]`) | | | | | | `braced-group within expression allowed only inside a function` |
| `__builtin_constant_p(x)` / `(1)` | ICE, 0 / 1 | | | | | | |
| `static int v[ci];` in a function | VLAF | | | | | `int v[ci];` in a function: a VLA, silent | GCC: `storage size of 'v' isn't constant` |
| `static int v[x * 0];` in a function | `error: variable length array declaration cannot have 'static' storage duration` | | | | | | |

Value checks after evaluation, for reference:
- Arrays:
  - `int a[-1];` or `(long)(-1)`: `error: 'a' declared as an array with a negative size`.
  - `int a[2305843009213693952];`: `error: array is too large (2305843009213693952 elements)`.
  - `int a[4294967296];` and `int a[1u << 31];` are OK.
  - `int a[0];` is OK; -pedantic `warning: zero size arrays are an extension [-Wzero-length-array]`.
- Bit-fields:
  - `int f : 33`: `error: width of bit-field 'f' (33 bits) exceeds the width of its type (32 bits)`;
    `_Bool f : 2` gives `(2 bits) ... (1 bit)`.
  - `int f : -1`: `error: bit-field 'f' has negative width (-1)`.
  - `int f : 0`: `error: named bit-field 'f' has zero width`.
  - `int f : (__int128)1 << 64`: `error: bit-field 'f' is too wide (18446744073709551616 bits)`.
  - `int f : 2147483648`: the "exceeds" text with `(2147483648 bits)`.
  - `int f : 1 << 32` (clamped to INT_MIN): `error: bit-field 'f' has negative width (-2147483648)`.
- Alignment:
  - `_Alignas(3)`, `_Alignas(-1)`, `aligned(3)`, `aligned(0)`, `aligned(-1)`: `error: requested
    alignment is not a power of 2`.
  - `_Alignas(0)` is OK (ignored).
  - `_Alignas(1) int`: `error: requested alignment is less than minimum alignment of 4 for type
    'int'`.
  - `aligned(4294967296 * 2)`: `error: requested alignment must be 4294967296 bytes or smaller`.
  - 536870912 through 4294967296 are accepted; GCC: `requested alignment '536870912' exceeds
    maximum 268435456`.
- `_Static_assert`:
  - `0` or `""`: `error: static assertion failed: msg` (empty message: `static assertion failed: `
    with a trailing space).
  - A non-literal condition: `error: static assertion failed due to requirement '1 - 1': m`.
  - A comparison adds `note: expression evaluates to '4 == 8'` (for `sizeof(int) == 8`) at the
    operator; `ci - 5` gives `'5 - 5'`. There is no note when both sides are literals (`'a' == 98`,
    `1.5 == 2.5`).
  - `A > 4 && 1` reports only the failing conjunct, `'A > 4'`.
  - A `u8` or `L` prefix on the message: `warning: encoding prefix 'u8' on an unevaluated string
    literal has no effect [-Winvalid-unevaluated-string]`.
- Enumerators:
  - A value outside `int` is accepted, with ENUMR only under -pedantic (GCC: `ISO C restricts
    enumerator values to range of 'int' before C2X`).
  - The implicit increment past INT_MAX: `warning: overflow in enumeration value` (no flag; on by
    default), at the next enumerator; that enumerator gets value 2147483648 and type
    `unsigned int`.
  - Past LLONG_MAX: `warning: incremented enumerator value 9223372036854775808 is not
    representable in the largest integer type [-Wenum-too-large]`.
  - A negative `__int128` value: `warning: enumeration values exceed range of largest integer
    [-Wenum-too-large]`; `(__int128)1 << 64` becomes 0 silently.
  - Enumerator types when the value does not fit `int`:
    - `enum { BIG = 4294967296 }`: `unsigned long`, enum size 8.
    - `enum { NEG = -1, UBIG = 4294967295u }`: `long`.
    - `ULB = 2147483648u` (with `SMALL = 1`): `unsigned int`.
- `case` (as FOLD, then converted to the controlled type):
  - `case 2147483648:` with an `int` condition: `warning: overflow converting case value to switch
    condition type (2147483648 to -2147483648) [-Wswitch]`.
  - `case 256:` with an `unsigned char` condition: `(256 to 0)`.
  - A repeated `case 1:`: `error: duplicate case value '1'` + `note: previous case defined here`.
  - A constant condition: `warning: no case matching constant switch condition '0'`.

## 10. Promotions and the usual arithmetic conversions (identical on all four targets)

| E | type | E | type |
|---|---|---|---|
| `1L + 1LL`, `1L * 1LL` | long long (rank wins at equal width) | `1UL + 1LL` | **unsigned long long** |
| `1L + 1ULL` | unsigned long long | `1UL + 1L` | unsigned long |
| `1u + 1L` | long | `1u + 1LL` | long long |
| `1u + 1` | unsigned int | `(__int128)1 + 1ULL`, `+ 1UL` | __int128 |
| `1ULL + (__int128)1` | __int128 | `(unsigned __int128)1 + (__int128)1` | unsigned __int128 |
| `(char)1 + (char)1`, `(_Bool)1 + (_Bool)1`, `(unsigned short)1 + 1` | int | `-(unsigned char)1`, `~(unsigned short)0`, `(unsigned short)0 - 1` | int, value -1 |
| `(char)-1 >> 1` | int: -1; **127** on aarch64-linux | `(unsigned char)-1 >> 1` | int 127 |
| `1 << (__int128)3`, `(short)1 << 1L` | int (the left operand's promoted type) | `-(__int128)1`, `(__int128)1 << 64` | __int128 |
| `1 == 1`, `1.0 == 1.0`, `!1` | int | `sizeof(int)` | unsigned long |
| `2147483648`, `4294967296` | long | `0x80000000` | unsigned int |
| `0xFFFFFFFFFFFFFFFF` | unsigned long | `9223372036854775808` | unsigned long long + `-Wimplicitly-unsigned-literal` (see §5b) |
| `(char *)&gx - (char *)&gx` | long | `1 ? 1L : 1LL` | long long |

Types in diagnostics are spelled `'long'`, `'long long'`, `'unsigned long'`, `'__int128'` and
`'unsigned __int128'`; GCC says `'long int'`, `'long long int'`, `'long unsigned int'` and prints
`__int128` values in hex.

## 11. System headers (`-isystem`)

These declarations, put in a header found through `-isystem` (default and `-pedantic`), produced
**no** diagnostic, while the same header through `-I` warned on every line:
`enum { H1 = 2147483647 + 1 }` (OVF), `1 << -1` / `1 << 32` / `-1 << 1` / `2 << 31` (SHNEG,
SHBIG, SHNV, SHOVF), `0 && (1 / 0)` (DIV0W), `int h7[hc]` (VLAF, an on-by-default ExtWarn),
`int h8 = 2147483648` (-Wconstant-conversion), `int h9 = 1e10` (-Wliteral-conversion),
`enum { H10 = hc }` and `(int)1e10` (GF + note), ENUMR, `overflow in enumeration value`
(no flag), -Wmultichar, -Wbitfield-constant-conversion, -Wunused-value,
-Wimplicitly-unsigned-literal and -Wenum-too-large.

The errors stayed: `enum { H14 = 1 / 0 }` gave ICEE + n-div0 and `int h23[1 / 0]` gave VLAE, both
reported in the system header.

Macros from the system header expanded in the user's file warn at the expansion, followed by
`note: expanded from macro 'M_OVF'` (pointing into the header). This held for OVF, SHBIG, SHOVF,
DIV0W, SHNV, -Wconstant-conversion, VLAF and (with -pedantic) GF. For GF the evaluator's note
gets its own "expanded from macro" note.

## 12. Locations (1-based columns are the same as for Clang's caret)

- OVF, SHOVF, DIV0W, SHNEG/SHBIG/SHNV, n-div0, n-shbig, n-shneg, n-discard and n-range for an
  arithmetic operation point at the **operator**. Unary minus points at the `-`.
- n-range for a conversion and n-conv point at the **cast** (its `(`).
- ICEE, SAE, ALE, GF and ITYPE point at the **start of the expression**.
- VLAE, VLAF and FLDE point at the **declarator name**; VLAW points at the `[`.
- `static assertion failed` points at the condition's start; `due to requirement` at the
  narrowed subexpression.
- INITE points at the culprit's location. That is the operator for `(long)&gx * 2`, `x * 0`,
  `x && 0`, `2 + x`, `1 / 0 * 0` (the outer `*`), `0 * (1 / 0)` (the `*`) and `(long)&gx == 0`;
  the name for `x` and the call for `f()`; the outer cast for `(int)(long)&gx`. One exception:
  `1 + sizeof(int[x])` points at the expression's start (the `1`).
- -Wconstant-conversion and -Wliteral-conversion point at the initializer's start; ENUMR at the
  enumerator name; `overflow in enumeration value` at the following enumerator.
