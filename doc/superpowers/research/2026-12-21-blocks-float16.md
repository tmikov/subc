# Apple Blocks in declarations and `_Float16`: facts for stage 1

Measured 2026-12-20/21 with Ubuntu clang 18.1.3 (`-std=c11 -fsyntax-only`, `--target=` the four
subc targets, `-emit-llvm` to read sizes and folded values) and GCC 13.3 for comparison. Clang
sources: `/tmp/p4research/llvm/SemaExpr.cpp`, `ExprConstant.cpp`, `TargetInfo.cpp`. SDK: no Mac
here, so the macOS **26.5** SDK's `usr/include` from the public mirror
`github.com/alexey-lysiuk/macos-sdk` (sparse clone in `/tmp/p6research/dl/sdk`). It is close to
the Mac's SDK but not the same one: `__fabsf16` is at `math.h:645` in 26.5 against `math.h:655` in
the survey, and `es_handler_block_t` is at `ESClient.h:625` against `:698`. subc =
`cmake-build-debug/src/subc` at `da11123`, run with `-isysroot` on that SDK.
Test files: `/tmp/p6research/t/b*.c` (Blocks), `f*.c` (`_Float16`). Scripts:
`/tmp/p6research/scripts/`.

## Recommendations

**Blocks (A, recommended): block pointer types in declarations on the two Darwin targets.
Do not define `__BLOCKS__` or `__block`. Reject block literals.**
1. Parse `^` as a declarator operator wherever `*` is allowed: after it come qualifiers
   (`const`, `volatile`, `_Atomic`; nullability is macro-erased in the SDK) and attributes. It
   works in nested, abstract, parameter, cast, `sizeof` and member positions. Do this only on
   Darwin targets, where Apple clang's default is `-fblocks`. On Linux, report Clang's error once
   per `^`: `blocks support disabled - compile with -fblocks or pick a deployment target that
   supports them` (Clang goes on and builds the block pointer type anyway). A `-fblocks`/
   `-fno-blocks` driver flag is optional.
2. A new type kind, **block pointer** (`TY_BLOCK_POINTER`), whose pointee must be a function
   type. Otherwise the error is `block pointer to non-function type is invalid`. Its size and
   alignment are those of a data pointer on every target (8/8, and 4/4 on i386). Its spelling is
   `R (^)(P)`, with the same declarator printer as `*`.
3. Conversions and compatibility follow Clang (table in A.4). A block pointer converts to and
   from any `void *`, silently and with any qualifiers; it compares with a null pointer
   constant; two block pointers are compatible when their function types are compatible.
   Everything else is an error, function pointers included. stage 1 needs only compatibility,
   the composite type (redeclarations, `typedef` repeats) and the spelling. The rest is for
   stage 2.
4. **Why not define `__BLOCKS__`:** with it, preprocessing changes for **196 of the ~1390
   headers** subc preprocesses (both targets), and the block declarator positions grow from 4 in
   4 headers to **865 in 198 headers** (arm64, counted per header). The cause is `_stdlib.h` (6:
   `atexit_b`, `bsearch_b`, `qsort_b`, ...), `os/base.h`, `dispatch/*`, `xpc/*`, `dirent.h`,
   `glob.h`, `fts.h`, `err.h`, `malloc/malloc.h`, `objc/runtime.h` and the others: 26 headers
   test it, listed in `/tmp/p6research/blocks-headers.txt`. Clang still accepts all 190 changed
   headers that it accepted before; `notify.h` and `os/activity.h` become accepted (they need
   `dispatch_block_t`). But defining `__BLOCKS__` tells user code that it may write
   `dispatch_async(q, ^{...})`. That means block literals, captures, `__block` byref storage, the
   `Block_layout` ABI and copy/dispose helpers, all of it codegen subc does not plan. The
   alternatives the SDK uses without `__BLOCKS__` have the same layout (measured:
   `sizeof(glob_t)` 88, `sizeof(FTS)` 72, `sizeof(malloc_introspection_t)` 136 and
   `os_trace_payload_t` 8, the same with `-fblocks` and `-fno-blocks` on both Darwin targets).
   So leaving it undefined costs nothing in ABI. It also keeps the earlier decision ("deliberately
   not defined", `2026-12-17-pp-macos-headers-design.md:447`), and the sweep and the survey's
   corpus stay as they are (the sweep gives subc's macros to both sides).
   * B (rejected): define `__BLOCKS__ 1` and `__block` as `__attribute__((__blocks__(byref)))`,
     as Apple clang does, and support the 865 positions. That adds an anonymous union with an
     unprototyped block member (`fts.h:88` `int (^fts_compar_b)();`) and `const dispatch_block_t`
     objects. Choose B only if Blocks codegen is on the roadmap.
5. The SDK contains **no block literals and no `__block`** (grep for `^{`, `^(`-as-expression,
   `return ^`, `__block`: 0 hits). The only body that uses a block (`_dispatch_once` in
   `dispatch/once.h`) is under `__BLOCKS__`, and stage 1 skips bodies. A `^` in an expression
   can give a subc error, `block literals are not supported`.

**`_Float16`: minimal support (it is in 2 corpus headers, `math.h` and `tgmath.h`, and reaches
`AppleEXR.h` through `math.h`).**
1. `_Float16` becomes a keyword (`c-kw.def`) and a type specifier, combinable with `_Complex`.
   This replaces `isFloat16()` in `ParseDecl.c`. It is accepted on all four targets with **no
   `-pedantic` diagnostic** from Clang (GCC warns `ISO C does not support the '_Float16' type`;
   follow Clang). Clang rejects it only on targets without it (i386 Linux, x86-64 `-mno-sse2`:
   `_Float16 is not supported on this target`), and none of them is a subc target.
2. `TY_FLOAT16`: size 2, alignment 2 on all four targets. `_Complex _Float16` is 4/2. Its
   spelling is `_Float16`, or `_Complex _Float16`. A new `TargetFloatFormat`,
   `TARGET_FLOAT_IEEE_HALF` (binary16: p = 11, emin = -14, emax = 15).
3. Usual arithmetic conversions: `_Float16` ranks below `float`. `_Float16 op _Float16` and
   `_Float16 op int/long long` give `_Float16`, `op float` gives `float`, `op double` gives
   `double`, and with a complex operand `_Complex _Float16` or `_Complex float`. Unary `+`/`-`
   keep `_Float16`. **The default argument promotions leave `_Float16` alone**: Clang promotes
   only `float` and `__fp16` to double. The same on all four targets.
4. Constant folding: **binary16 for each operation, on every target**, as Clang's
   `ExprConstant` does (APFloat in IEEEhalf). Clang's excess precision on x86-64 is codegen
   only (see B.5). Implement it as: widen the operands to binary32 (exact), run the host `float`
   operation in `ConstFloatHost.c` under `FloatEnv`, then **round once to binary16 in integer
   code** (`ConstFloat.c`: ties to even, gradual underflow to 2^-24, overflow to infinity).
   This equals direct binary16 for + - * / (and sqrt) because 24 >= 2*11+2. No mismatch in
   1,122,825 random binary16 operations checked against exact rationals
   (`scripts/dr.py`). Measured halfway cases agree with Clang (B.6).
5. Conversions **into** `_Float16` must round once from the source value, in integer code.
   **Not** through binary32 from `double`/`long double`: `(_Float16)(1.0 + 0x1p-11 + 0x1p-40)`
   is `0x3C01` for Clang, `0x3C00` if it goes through `float`. From integers, either way is
   exact (every integer >= 65520 rounds to infinity). From `float`, one rounding.
6. Literals: accept the `f16`/`F16` suffix, silently in C11 on all four targets, and give it the
   type `_Float16`. A hexadecimal literal rounds exactly, as now. A **decimal** literal must not
   go through `strtof`/`strtod` and then to binary16, because that rounds twice: Clang gives
   `1.00048828125000001f16` = `0x3C01`, but the same digits through double or float give
   `0x3C00`. For stage 1, either (a) make decimal `f16` literals `CONST_FLOAT_UNKNOWN`, as the
   formats the host lacks already are (the SDK has no `f16` literal, so nothing in the corpus
   needs the value), or (b) parse with `strtod` and, when the double is exactly a binary16
   midpoint, compare the digits with the midpoint's exact decimal expansion (a midpoint is m*2^e
   with m <= 12 bits and e >= -25, so m*5^25 fits in `Int128`) to decide the direction. (b)
   gives Clang's values.
7. Range warnings with Clang's texts: `magnitude of floating-point constant too large for type
   '_Float16'; maximum is 65504`, `... too small ...; minimum is 5.9605E-8`, and
   `implicit conversion from 'int' to '_Float16' changes value from 70000 to +Inf`
   [-Wimplicit-const-int-float-conversion]. A `double` constant converted to `_Float16`
   (`_Float16 x = 1e10;`) gets **no** warning.
8. `__FLT16_*` macros: Clang defines 15 on all four targets (A.6 lists them). No header in the
   SDK's `usr/include` or in glibc tests them, and glibc's `_Float16` code is under
   `__HAVE_FLOAT16`, which is 0 on x86-64 and AArch64. Leave them out (the sweep gives subc's
   macros to both sides), or add them with TY_FLOAT16 for fidelity; either way no header's
   output changes. Keep `__FLT_EVAL_METHOD__` at 0: Clang has 0 on all four.
9. Target data for later codegen: `float16ExcessPrecision` is true on x86-64 Linux and macOS
   (Clang computes in `float` and truncates at the end; `-fexcess-precision=16` turns it off)
   and false on AArch64 Linux and arm64 macOS (native `half` operations).

---

## A. Blocks

### A.1 Where the SDK uses them

* Unguarded, so in the corpus today (26.5 numbers): `EndpointSecurity/ESClient.h:625`
  `typedef void (^es_handler_block_t)(es_client_t *_Nonnull, const es_message_t *_Nonnull);`,
  used as `es_handler_block_t _Nonnull handler` at `:672`; and `AppleEXR.h:733`
  `typedef void (^axr_data_destructor_t)( void * __nonnull fileData, size_t fileSize )
  AXR_AVAILABILITY_v1;`, used at `:769` as `__nullable axr_data_destructor_t dataDestructor`.
  `odmodule/odmoduleconfig.h` and `odmodule/odrequest.h` also show one position each, but Clang
  rejects odmodule for other reasons. The nullability spellings (`_Nonnull`, `__nullable`) are
  macros that expand to nothing under `__has_feature(nullability)` = 0 (`sys/cdefs.h:283-288`).
* Under `__BLOCKS__`: 26 headers (`/tmp/p6research/blocks-headers.txt`), about 47 source lines
  with `(^`. Four of them `#error` without it: `xpc/connection.h`, `listener.h`,
  `rich_error.h`, `session.h` (and they can only be included through `xpc/xpc.h`). Notable
  shapes:
  * `fts.h:83-90`: an anonymous union of `int (*fts_compar)();` and `int (^fts_compar_b)();`
    (an unprototyped block).
  * `glob.h:58-65`: a union of a function pointer and `int (^gl_errblk)(const char *, int)`;
    without blocks the second member is `void *`.
  * `malloc/malloc.h:567`: a function-pointer member with a block parameter; without blocks it
    is `void *enumerate_unavailable_without_blocks`.
  * `dispatch/object.h:237` `typedef void (^dispatch_block_t)(void);`, and
    `DISPATCH_NOESCAPE dispatch_block_t` parameters (`__attribute__((__noescape__))`, guarded by
    `__has_attribute`).
  * `os/trace.h:190`: the block typedef or `typedef void *os_trace_payload_t`.
* The effect of `-D__BLOCKS__=1` on subc's preprocessing of each header (`scripts/blocks_sweep.sh`,
  results in `out/<target>/result.txt`):

  | | arm64-apple-macos | x86_64-apple-macos |
  |---|---|---|
  | output unchanged | 1193 | 1190 |
  | output changed | 196 | 196 |
  | fail to preprocess either way | 273 | 276 |
  | changed, Clang accepts both outputs | 190 | 190 |
  | changed, Clang accepts it only with `__BLOCKS__` | 2 (`notify.h`, `os/activity.h`) | 2 |
  | changed, Clang rejects both (libxml, libxslt, odmodule) | 4 | 4 |

  The block declarator positions (`(^`, counted per header, arm64) go from 4 in 4 headers to 865
  in 198 headers. 86 headers get the 6 of `_stdlib.h`, and 84 get 1 (`os/base.h`'s `os_block_t`
  or `err.h`).

### A.2 Grammar (Clang 18, `b1.c`, `b6.c`, `b7.c`)

Accepted on Darwin targets by default, and on Linux with `-fblocks`:
```c
typedef void (^blk_t)(int);         void (^g1)(int);
int (^const g2)(void);              int (^volatile g3)(void);
int (^_Atomic a1)(void);            _Atomic(void (^)(void)) a2;
void take(void (^)(int), int (^[3])(void));      /* abstract, arrays of blocks */
void (^(^nested)(int))(double);     int (*(^bfp)(void))(int);   /* block returning fn ptr */
int (^*pb)(void);                   int (^arr[4])(void);
int (^ (e10))(void);                typedef int F(void); F ^e5;  /* typedef'd function type */
int (^__attribute__((aligned(16))) b3)(void);
int (^kr)();                         /* -pedantic: warning: a block declaration without a
                                        prototype is deprecated [-Wstrict-prototypes] */
struct S { int (^m)(int); };
```
Errors:
* `int (^restrict g4)(void);`: `restrict requires a pointer or reference ('int (^)(void)' is
  invalid)`.
* `int ^e1;`, `int (^e2)[3];`, `int (^e4(void))[2];`: `block pointer to non-function type is
  invalid`.
* `int (^e3)(void)(int);`: `function cannot return function type 'int (int)'`.
* `__block int e6;` at file scope, or `static __block` in a function: `__block attribute not
  allowed, only allowed on local variables`. `__block` is a predefined macro, not a keyword. It
  exists only with `-fblocks`, as `__attribute__((__blocks__(byref)))`.

With `-pedantic`, Blocks get no extension warning, only `-Wstrict-prototypes` for `()` and
`-Wnullability-extension` for `_Nonnull`.
`__attribute__((nonnull))` takes block pointer parameters as pointers (no warning;
`nonnull(1)` on an `int` parameter gives `'nonnull' attribute only applies to pointer
arguments`). `returns_nonnull` takes a block-returning function.

**Disabled** (Linux by default, or `-fno-blocks`): an error at every `^`, the same text in
declarators and literals:
`error: blocks support disabled - compile with -fblocks or pick a deployment target that
supports them`. Clang goes on with the block type, so other errors follow as usual, such as
the `restrict` one. Today subc reports "not supported" once.

### A.3 Size and alignment (`b4.c`, `-fblocks`)

| target | sizeof | _Alignof | offset after a `char` |
|---|---|---|---|
| x86_64-linux-gnu | 8 | 8 | 8 |
| aarch64-linux-gnu | 8 | 8 | 8 |
| arm64-apple-macos | 8 | 8 | 8 |
| x86_64-apple-macos | 8 | 8 | 8 |
| i386-linux-gnu | 4 | 4 | 4 |

A block pointer has the size and alignment of `void *`.

### A.4 Conversions, comparisons and composites (`b2.c`, `b3.c`, `b5.c`; Clang
`SemaExpr.cpp:9987-10035` `checkBlockPointerTypesForAssignment`, `:10314-10360`, `:13368-13404`)

Assignment and initialization (C, not C++):

| from \ to | block `B` | `void *` | `T *` (other) | function pointer | `_Bool` / integer |
|---|---|---|---|---|---|
| same or compatible block (`void (^)(const int)`, `void (^)()`) | ok | | | | |
| block of an incompatible type (`int (^)(int)`) | error: `incompatible block pointer types initializing 'B' (aka 'void (^)(int)') with an expression of type 'int (^)(int)'` | | | | |
| block | | **ok, silent** (even `const void *`) | error: `initializing 'int *' with an expression of incompatible type 'B'` | error: `... incompatible type 'void (^)(int)'` | `_Bool`: error `initializing '_Bool' with an expression of incompatible type ...`; `int`: error |
| `void *`, `const void *` | **ok, silent** (qualifiers ignored) | | | | |
| `T *` (other) | error: `initializing 'B' ... with an expression of incompatible type 'int *'` | | | | |
| function pointer | error: `initializing 'B' (aka 'void (^)(int)') with an expression of incompatible type 'void (*)(int)'` | | | | |
| `0`, `(void*)0` | ok | | | | |
| integer constant `1` | error: `invalid block pointer conversion initializing 'B' (aka 'void (^)(int)') with an expression of type 'int'` | | | | |

* Two block types match when the pointee function types are compatible
  (`typesAreBlockPointerCompatible`). Parameter qualifiers are ignored and `()` is compatible
  with a prototype, as for function pointers. If the pointees differ in qualifiers the result is
  `CompatiblePointerDiscardsQualifiers`.
* Casts: block to and from any pointer, integer to block (`(B)1`) and block to integer
  (`(long)b`) are all silent. `(double)b` gives `pointer cannot be cast to type 'double'`, and
  `(B)1.0` gives `operand of type 'double' cannot be cast to a pointer type`.
* `==`/`!=`: block with a compatible block, with a null constant, or with `void *` is ok.
  Block with a function pointer, an incompatible block or `int *` is an error:
  `comparison of distinct block types ('void (^)(int)' and 'void (*)(int)')`.
  `<` and the other relational operators, `b + 1`, and `b == 1` give
  `invalid operands to binary expression ('B' (aka 'void (^)(int)') and 'int')`.
* `!b`, `if (b)` and `b && 1` are ok (scalar). `*b` gives `indirection requires pointer operand
  ('void (^)(int)' invalid)`. `b(1)` and `bi(2)` are calls.
* `?:`: block with a compatible block gives the composite block type. Block with an
  incompatible block gives `warning: pointer type mismatch ('void (^)(int)' and 'int (^)(int)')
  [-Wpointer-type-mismatch]` and the result type `void *`. Block with `void *` gives `void *`.
  Block with `0` gives the block. Block with `int *` is an error: `incompatible operand types`.
* Redeclarations: `void (^g)(int); void (^g)(const int);` is ok. `void (^k)(); void
  (^k)(int);` is ok (the composite). `B ff2(void);` after `void (^ff2(void))(int);` is ok.
  `void (^h)(int); int (^h)(int);` gives `redefinition of 'h' with a different type:
  'int (^)(int)' vs 'void (^)(int)'`.
* `id`: Objective-C only. In C it is an ordinary identifier, so there is no `id` rule.

### A.5 Spelling (Clang's diagnostics)

`void (^)(int)`, `B (aka 'void (^)(int)')`, `int (^)(int, ...)`, `void (^(^)(int))(double)`,
`int (*(^)(void))(int)`, `int (^*)(void)`, `int (^const *)(int)`, `int (^[4])(void)`. This is the
`*` printer with `^`.

### A.6 Predefined macros

`clang -dM -E --target=arm64-apple-macos` (and x86_64) defines `__BLOCKS__ 1` and
`__block __attribute__((__blocks__(byref)))`. The Linux targets define neither (they would
with `-fblocks`). The `-dM` output also lists `__FLT16_DECIMAL_DIG__ 5`, `__FLT16_DENORM_MIN__
5.9604644775390625e-8F16`, `__FLT16_DIG__ 3`, `__FLT16_EPSILON__ 9.765625e-4F16`,
`__FLT16_HAS_DENORM__ 1`, `__FLT16_HAS_INFINITY__ 1`, `__FLT16_HAS_QUIET_NAN__ 1`,
`__FLT16_MANT_DIG__ 11`, `__FLT16_MAX_10_EXP__ 4`, `__FLT16_MAX_EXP__ 16`, `__FLT16_MAX__
6.5504e+4F16`, `__FLT16_MIN_10_EXP__ (-4)`, `__FLT16_MIN_EXP__ (-13)`, `__FLT16_MIN__
6.103515625e-5F16`, on **all four** targets. subc defines none of these today; its
`__FLT_EVAL_METHOD__` is 0.

## B. `_Float16`

### B.1 Where the SDK uses it

* `math.h:644-657` (26.5): 13 declarations, `/* half precision math functions */`
  `extern _Float16 __fabsf16(_Float16) __API_AVAILABLE(macos(15.0), ...);` through
  `__fmaf16`. They are **unconditional**: no `#if` on a macro or the architecture.
* `tgmath.h` (27 lines): `static _Float16 _TG_ATTRSp __tg_promote(_Float16);` (`:52`, among
  the `overloadable` declarations), and 13 `static _Float16 _TG_ATTRS __tg_xxx(_Float16 __x)
  {return __xxxf16(__x);}` **definitions** (bodies are skipped in stage 1). Also unconditional.
  `__tg_promote2(x,y)` is `__typeof__(__tg_promote(x) + __tg_promote(y))`, so the usual
  arithmetic conversions with `_Float16` matter only where `tgmath.h`'s macros are used.
* `AppleEXR.h` gets it through `#include <math.h>` (`:179`). Its own `half` and `__fp16` are
  comments.
* `simd/*.h` use `_Float16` heavily, but they are outside the corpus (vector types).
  `__fp16`, `__bf16`, `_FloatN`: none in the corpus. `f16` literals: none in the SDK outside
  `simd`. `__FLT16_*` tests: none in the SDK or glibc.
* glibc: `bits/floatn-common.h` mentions `_Float16` only under `__HAVE_FLOAT16`, which is 0.

### B.2 Targets, size, alignment, pedantic (`f1.c`)

| target | accepted | sizeof/_Alignof | `_Complex _Float16` | offset after `char` |
|---|---|---|---|---|
| arm64-apple-macos | yes | 2/2 | 4/2 | 2 |
| x86_64-apple-macos | yes | 2/2 | 4/2 | 2 |
| x86_64-linux-gnu | yes | 2/2 | 4/2 | 2 |
| aarch64-linux-gnu | yes | 2/2 | 4/2 | 2 |
| i386-linux-gnu, x86-64 `-mno-sse2` | `error: _Float16 is not supported on this target`, `error: invalid suffix 'f16' on floating constant` | | | |

With `-std=c11 -pedantic`, Clang says nothing about `_Float16` or `1.0f16`/`1.0F16`. GCC 13
warns `ISO C does not support the '_Float16' type [-Wpedantic]` and `non-standard suffix on
floating constant`.

### B.3 Usual arithmetic conversions (`f2.c`, `_Generic`, identical on the four targets)

| expression | type |
|---|---|
| `h + h`, `-h`, `+h`, `h + 1.0f16` | `_Float16` (`sizeof(h+h)` = 2) |
| `h + int`, `h + long long` | `_Float16` |
| `h + float`, `h + 1.0f`, `1 ? h : f` | `float` |
| `h + double` | `double` |
| `(_Complex _Float16)0 + h` | `_Complex _Float16` |
| `h + (_Complex float)0` | `_Complex float` |

Default argument promotions: none for `_Float16` (`SemaExpr.cpp:881-884`: "default argument
promotion applies only to float (and half/fp16); it does not apply to _Float16").

### B.4 Spelling and diagnostics (`f4.c`, `f7.c`)

* Types: `'_Float16'`, `'_Complex _Float16'`, `'_Float16 *'`.
* A literal in Clang's expression printer: `1.5F16` (upper case). For example
  `static assertion failed due to requirement '1.5F16 == 2'`.
* A value: 5 significant digits, `expression evaluates to '0.099976 == 0.100000001'`. This is
  APFloat's default precision rule, p*59/196+2 digits: 9 for float, 17 for double.
* `-Wliteral-range`: `magnitude of floating-point constant too large for type '_Float16';
  maximum is 65504` (`1e5f16`), and `... too small for type '_Float16'; minimum is 5.9605E-8`
  (`1e-10f16`, `0x1p-25f16`). `(_Float16)0.1 == 0.1f` gives `floating-point comparison is always
  false; constant cannot be represented exactly in type '_Float16'`.
* `_Float16 x1 = 70000;` gives `implicit conversion from 'int' to '_Float16' changes value from
  70000 to +Inf [-Wimplicit-const-int-float-conversion]`. `_Float16 x2 = 1e10;` and `= 65520.0`
  give no warning (the value is +Inf).
* `_Float16` in integer constant expressions behaves like the other floating types
  (`-Wgnu-folding-constant`, `variable length array folded to constant array as an extension`).

### B.5 Evaluation: FLT_EVAL_METHOD and excess precision (`f3.c`)

* `__FLT_EVAL_METHOD__` is 0 on all four targets (`i386-linux-gnu`: 2). GCC 13 x86-64 also has
  `__FLT_EVAL_METHOD_TS_18661_3__ 0`.
* Runtime code (`-O1 -ffp-contract=off`), `a * b + c` on `_Float16`:
  * x86-64 Linux and macOS: `fpext half→float`, `fmul float`, `fadd float`, `fptrunc float→half`.
    This is excess precision in `float`, rounded once at the end. `-fexcess-precision=16` gives
    `fmul half`/`fadd half`, and `=fast` behaves like the default.
  * arm64-apple-macos and aarch64-linux-gnu (generic armv8-a too): `fmul half`, `fadd half`.
    `-fexcess-precision=16` there gives `unsupported argument '16'`.
* **Constant folding ignores excess precision on every target.** Excess precision is applied
  in CodeGen, not in Sema: the AST has plain `_Float16` `BinaryOperator`s with no casts to
  float. `ExprConstant` folds each operation in IEEEhalf. Example:
  `(_Float16)1.2685546875 * (_Float16)1.1259765625 + (_Float16)-1.509765625` folds to
  `0xHAD30` = -0x1.4cp-4 on all four targets. That is binary16 rounding after each operation;
  float excess precision would give -0x1.4d8p-4. So on x86-64 Clang's runtime and constant
  results can differ for compound expressions. subc follows the constant evaluator in stage 1.

### B.6 Folding and conversion cases (`f4.c`, `f5.c`, `f6.c`; identical on the four targets)

| expression | Clang | note |
|---|---|---|
| `(_Float16)1.0 + (_Float16)0x1p-11` | `0x3C00` | exact tie, to even (down) |
| `(_Float16)0x1.004p0 + (_Float16)0x1p-11` | `0x3C02` | tie, to even (up) |
| `1.0f16 / 3.0f16` | `0x3555` | |
| `(_Float16)0x1.ffcp15 * (_Float16)2` | `0x7C00` | overflow to +Inf, no diagnostic in a file-scope initializer |
| `(_Float16)0.0 / (_Float16)0.0` | `0x7E00` | default quiet NaN |
| `0x1p-24f16` / `0x1p-25f16` / `0x1.8p-25f16` | `0x0001` / `0x0000` (+ too-small warning) / `0x0001` | subnormal rounding |
| `_Float16 = 65519.0` / `65520.0` | `0x7BFF` / `0x7C00` | the overflow threshold is 65520 |
| `_Float16 = 70000` (int), `1e10` (double), `1e5f16` | `0x7C00` | |
| `(int)(_Float16)3.75` | 3 | |
| `1.00048828125000001f16` | `0x3C01` | decimal rounded once to binary16 |
| `1.00048828125000001` (double) to `_Float16` | `0x3C00` | double is exactly the tie |
| `1.00048828125000001f` (float) to `_Float16` | `0x3C00` | |
| `0x1.0020000001p0f16` / `...p0f` to `_Float16` | `0x3C01` / `0x3C00` | |
| `(_Float16)(1.0 + 0x1p-11 + 0x1p-40)` | `0x3C01` | double to half, one rounding |
| `(_Float16)(float)(same)` | `0x3C00` | through float: double rounding |
| `(_Float16)(1.0L + 0x1p-11L + 0x1p-60L)` | x86-64 `0x3C01`, arm64-apple-macos `0x3C00` | arm64 macOS `long double` = double |
| `(_Float16)16777217LL` | `0x7C00` | |

Double rounding through binary32 for arithmetic (p' = 24 = 2p+2, Figueroa's bound) gave **0
mismatches** in 1,122,825 random + - * / operations on binary16 operands, against correctly
rounded exact rationals (`scripts/dr.py`). Arithmetic results through binary32 are therefore
safe. Conversions from wider formats and decimal literals are not (rows above).

### B.7 What subc has to touch (for orientation)

* `c-kw.def`: the `_Float16` keyword. `ParseDecl.c`: drop `isFloat16()` and the "not supported"
  error.
* `SemaType.c`: the specifier combinations (`_Float16`, `_Complex _Float16`; `long _Float16`
  and the like are errors, as for `float`).
* `Type`/`TypeArith.c`/`TypePrint.c`/`TypeCompat.c`: TY_FLOAT16, its rank below float,
  `_Float16` spellings, compatible only with itself. Block pointers: a new kind next to
  pointers, printed with `^`, with composite and compatibility rules as for function pointers.
* `Target`: `TARGET_FLOAT_IEEE_HALF`, `_Float16` size and alignment 2/2, `float16ExcessPrecision`
  (codegen only), `blocksEnabled` (Darwin).
* `ConstFloat.c`: binary16 rounding in integer code; the conversions between binary16 and every
  format, rounding once. `ConstFloatHost.c`: binary16 operations as binary32 operations followed
  by that rounding. `ConstFloat_canFold()` true for binary16 on every host.
* `ParseHostFloat.c`: the `f16`/`F16` suffix (`PARSED_FLOAT16`); hexadecimal exact; decimal per
  recommendation 6 (UNKNOWN, or the midpoint check).
* `ConstFormat.c`: 5 significant digits for binary16 values; the `F16` suffix when printing a
  literal.
