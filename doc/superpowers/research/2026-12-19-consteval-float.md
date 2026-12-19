# Floating constant folding on the host: environment, compilers, Clang 18 semantics

Research for subc's constant evaluator (design: `doc/superpowers/specs/2026-12-19-parser-declarations-design.md`,
"Constant evaluation"). Done 2026-12-19 on x86-64 Linux: GCC 13.3.0, Clang 18.1.3, glibc 2.39,
aarch64-linux-gnu-gcc 13.3 + qemu-aarch64 8.2.2 (user mode) for the AArch64 glibc measurements.
Sources fetched: glibc tag `glibc-2.39` (github.com/bminor/glibc), Apple `Libm-2026`
(github.com/apple-oss-distributions/Libm), macOS 14.5 and 11.3 SDK `usr/include/fenv.h` (public SDK
mirrors), LLVM `llvmorg-18.1.3` (APFloat.cpp, ExprConstant.cpp, SemaExpr.cpp, SemaType.cpp,
ParsePragma.cpp, Diagnostic*.td). Copies are in `/tmp/p4research/src` and `/tmp/p4research/llvm`;
the test programs are in `/tmp/p4research/{m,b,v,r}` (listed at the end).

**Nothing here was measured on macOS.** The macOS statements come from headers and Apple's published
(partly legacy) Libm source. They are marked *unverified*. Programs to run on a Mac are listed in R6.

---------------------------------------------------------------------------------------------------

## Recommendations

### R1. Environment switch (one recipe for all four hosts)

```c
fenv_t saved;
fegetenv(&saved);          // whole environment (see A1): x87 CW+SW and MXCSR / FPCR+FPSR
fesetenv(FE_DFL_ENV);      // round-to-nearest, all exceptions masked, flags clear,
                           // x86: FTZ=DAZ=0 and x87 PC=64 bits; AArch64: FZ=0, traps off
... fold (an out-of-line call into another translation unit, see R2) ...
fesetenv(&saved);          // exact restore, flags included (do NOT use feupdateenv)
```

- `feholdexcept` is not needed and not enough on its own. It leaves the rounding mode, FTZ/DAZ and
  the x87 precision as they were (measured, A1). `ParseHostFloat.c` uses feholdexcept+fesetround.
  That is fine for glibc's strtod, which is integer-based (measured: same result under FTZ|DAZ with
  PC=53). The folder must use `fesetenv(FE_DFL_ENV)`.
- x86-64 glibc: `fesetenv(FE_DFL_ENV)` gives exactly the target state. Measured: MXCSR=0x1f80,
  x87 CW=0x037f. `fesetenv(&saved)` restores FTZ, DAZ, RC, the masks, the flags and x87 PC/RC/masks/SW
  flags bit for bit.
- AArch64 glibc: `FE_DFL_ENV` clears RMode, FZ, the trap enables (bits 8-12) and FIZ/AH/NEP (bits 0-2).
  It **keeps DN (bit 25), AHP (26), FZ16 (19) and IDE (15)**, which are in `_FPU_RESERVED`
  (measured: FPCR 0x07400000 -> 0x06000000). DN changes only the bits of a NaN result. subc must
  canonicalize NaNs anyway (R4), so DN does no harm. IDE (input-denormal trap) matters only on cores
  that implement trapping, and most don't. Options:
  - **A**: accept it (plain C, no per-host code). Recommended.
  - **B**: also clear DN and IDE with a 64-bit `mrs/msr fpcr` inline asm, under
    `#if defined(__aarch64__) && defined(__linux__)`. glibc's own `<fpu_control.h>` `_FPU_GETCW`
    does **not** compile with Clang 18 -Werror (`-Wasm-operand-widths`, measured). ACLE
    `__arm_rsr64` fails with GCC 13. `__builtin_aarch64_get_fpcr64` fails with Clang. Only a plain
    `unsigned long long` asm operand works with all three compilers (measured).
- macOS x86-64: `_FE_DFL_ENV = {0x037f, 0, 0x1F80}`. `fesetenv` loads the control word, the status
  word and MXCSR whole. So FE_DFL_ENV gives PC=64, nearest, masked, FTZ=DAZ=0 (Libm-2026
  `Source/Intel/fenv.c:15-17,82-85,287-295`, `xmmLibm_prefix.h:39`). *Unverified*: that code is
  under `BUILDING_FOR_CARBONCORE_LEGACY`, and the shipping libsystem_m implementation is not
  published. The SDK header documents `FE_DFL_DISABLE_SSE_DENORMS_ENV` as "the default state
  modified to set DAZ and FZ", which implies FE_DFL_ENV has them clear.
- macOS arm64: `fenv_t {unsigned long long __fpsr, __fpcr}`, and `FE_DFL_ENV = &_FE_DFL_ENV`, whose
  value is not published. The header says `FE_DFL_DISABLE_DENORMS_ENV` is the default "modified to
  set the FZ bit", so FE_DFL_ENV has FZ=0. For 32-bit ARM, Apple's `_FE_DFL_ENV` is all zeros and
  `fesetenv` writes FPSCR whole (`Source/ARM/fenv.c:36,235-238`). *Unverified* for arm64: whether
  `fesetenv(FE_DFL_ENV)` writes FPCR=0, which would also clear DN/AH/FIZ.
- Switch once per top-level floating evaluation, not once per operation. Restore before reporting
  any diagnostic (the design's "before any call back into the embedder").

### R2. Compiling the folding code

Put the arithmetic in its own translation unit (say `ConstFloat.c`). The code that switches the
environment calls it as an external function, with operands and results passed through memory.
That TU gets:

```cmake
# Host floating folding must round exactly like Clang's APFloat: no FMA contraction (GCC's default
# under -std=gnu11 is fast, Clang's is on), and GCC must not assume the default rounding mode.
set_source_files_properties(ConstFloat.c PROPERTIES COMPILE_OPTIONS
    "-ffp-contract=off;$<$<C_COMPILER_ID:GNU>:-frounding-math>")
```

and, in the file:

```c
#if !defined(__GNUC__) || defined(__clang__)   // GCC warns "ignoring #pragma STDC" (-Wunknown-pragmas)
#pragma STDC FENV_ACCESS ON
#pragma STDC FP_CONTRACT OFF
#endif
#include <float.h>
#if FLT_EVAL_METHOD != 0
#error "floating folding needs FLT_EVAL_METHOD == 0"
#endif
#if defined(__FAST_MATH__) || (defined(__FINITE_MATH_ONLY__) && __FINITE_MATH_ONLY__) || \
    defined(__ASSOCIATIVE_MATH__) || defined(__NO_SIGNED_ZEROS__)
#error "floating folding must not be compiled with fast-math options"
#endif
```

Why each piece (all measured, see A3):
- **-ffp-contract=off** is required. CMake passes `-std=gnu11` (CMAKE_C_EXTENSIONS defaults to ON;
  checked in `cmake-build-debug/build.ninja`). In gnu mode GCC contracts across statements on
  AArch64, and on x86-64 with `-march=haswell`. Clang contracts within an expression on every
  target that has FMA (default `on` since Clang 14). FENV_ACCESS ON does not stop it. Without the
  flag, aarch64-gcc reproduced Clang's complex division wrongly in 10 of 400 random cases (last
  bit, and the sign of zero). With it, 0 of 400.
- **The separate TU** is required for GCC, which has no FENV_ACCESS. GCC -O2 *with* -frounding-math
  sank `r = a / b` below the restoring `fesetenv(&s)`. It also merged two `a / b` evaluated under
  different rounding modes (the GCC PR 34678 class). A `noinline` static function in the same TU
  is no barrier either: GCC merged two calls of it made across a `fesetround`. Calls to an external
  function in another TU (no LTO) stay in order. Clang 18 with FENV_ACCESS ON (or -frounding-math)
  keeps the order even within one function. Clang ignores the pragma on AArch64 before Clang 16,
  with the warning "'#pragma FENV_ACCESS' is not supported on this target - ignored"
  [-Wignored-pragmas], which -Werror turns into an error. On x86 it is honoured since Clang 12.
- `-fexcess-precision=standard` is unnecessary: FLT_EVAL_METHOD is 0 on all four hosts. x87
  `long double` arithmetic with PC=64 rounds once into the 80-bit format, the same as APFloat
  (verified on random vectors, B7). The `#error` covers i386-like hosts (FLT_EVAL_METHOD=2).
- No LTO for this TU. It would remove the call barrier.

### R3. Detecting host formats (compile time; tested with GCC/Clang for the 4 targets + ppc64 + i386)

```c
#include <float.h>
#if FLT_RADIX == 2 && FLT_MANT_DIG == 24 && FLT_MAX_EXP == 128 && FLT_MIN_EXP == -125 && FLT_HAS_SUBNORM == 1
#define HOST_FLOAT_IS_BINARY32 1
#endif
#if FLT_RADIX == 2 && DBL_MANT_DIG == 53 && DBL_MAX_EXP == 1024 && DBL_MIN_EXP == -1021 && DBL_HAS_SUBNORM == 1
#define HOST_DOUBLE_IS_BINARY64 1
#endif
#if FLT_RADIX == 2 && LDBL_HAS_SUBNORM == 1 && LDBL_MAX_EXP == 16384 && LDBL_MIN_EXP == -16381 && \
    LDBL_MANT_DIG == 64 && (defined(__x86_64__) || defined(__i386__))
#define HOST_LDOUBLE_IS_X87 1
#elif FLT_RADIX == 2 && LDBL_HAS_SUBNORM == 1 && LDBL_MAX_EXP == 16384 && LDBL_MIN_EXP == -16381 && LDBL_MANT_DIG == 113
#define HOST_LDOUBLE_IS_BINARY128 1
#elif FLT_RADIX == 2 && LDBL_HAS_SUBNORM == 1 && LDBL_MAX_EXP == 1024 && LDBL_MIN_EXP == -1021 && LDBL_MANT_DIG == 53
#define HOST_LDOUBLE_IS_BINARY64 1
#endif
```

Results: x86_64-linux and x86_64-macos give x87; aarch64-linux gives binary128; arm64-macos gives
binary64. ppc64 (double-double: MANT_DIG 106, MAX_EXP 1024, MIN_EXP -968) gives none. i386 hits the
FLT_EVAL_METHOD `#error`. For a target format F, choose float (binary32), double (binary64), long
double when it matches F, else "not evaluable on this host". binary64 targets always fold with
`double`, including arm64-macos `long double`. Optional (B in C below): `__float128` on x86-64 Linux
(`defined(__SIZEOF_FLOAT128__) && defined(__x86_64__) && defined(__linux__)`) folds binary128.

### R4. Semantics the folder must implement itself (the host does not give them)

1. **NaN bits.** Clang (APFloat): an invalid operation (0/0, inf-inf, 0*inf) gives **+qNaN** with
   payload 0. With one NaN operand the result is that NaN, quieted, sign and payload kept, even
   for `x - NaN`. With two NaNs it is the left one. Negation flips the sign. Conversions keep the
   sign and the top payload bits. The x86 hosts produce **-qNaN** for invalid operations (SSE and
   x87 "indefinite"), x87 picks the larger-significand NaN of two, and compilers may legally
   rewrite `-a + b` as `b - a` (GCC does). Measured: 73-126 NaN sign differences in 400x12 random
   folds on x86-64, 0 on AArch64. So: decide NaN results in subc (if an operand is a NaN, take it
   by the APFloat rule; if the host result is a NaN, store +qNaN) and use the host only for
   non-NaN results.
2. **Float to integer.** A host C cast of an out-of-range value is UB, and the results differ: x86
   gives INT_MIN for (int)1e10 and for NaN, and 4294967295 for (unsigned)-1.0; AArch64 saturates.
   Clang saturates (APFloat::convertToInteger, `APFloat.cpp`): NaN -> 0, too large -> max, too
   small -> min (0 for unsigned). Check the range first: `trunc(v)` against the exact powers of
   two (ldexp). Then convert only in-range values. Conversion to `_Bool` is `v != 0` (NaN -> 1,
   -0.0 -> 0).
3. **Complex `*` and `/`.** Use Clang's algorithms, written with real operations (quoted in B5).
   Do not use the host's `_Complex` operators: they call libgcc's `__muldc3`/`__divdc3`, and
   libgcc's division is a different algorithm. GCC itself folds with MPC and differs from Clang:
   `(1e300+1e300i)*(1e300+1e300i)` is (0, inf) in GCC and (NaN, inf) in Clang. The C rendering in
   `/tmp/p4research/v/fold.c` reproduces Clang bit for bit (NaN sign aside) for float, double,
   x87 and binary128: 3 seeds x 400 cases x 12 results on each, under both GCC and Clang.
4. **ICE rules and diagnostics** from B2/B4: a float in an ICE only as `(int-type)literal`, with the
   value in range.

### R5. Literal-range diagnostics: subc's texts differ from Clang's

Clang: `magnitude of floating-point constant too large for type 'double'; maximum is
1.7976931348623157E+308 [-Wliteral-range]` and `... too small for type 'double'; minimum is
4.9406564584124654E-324`. subc's ParseHostFloat says `floating-point constant is too large to be
represented in type 'double'`. Full texts per target are in B6.

### R6. To run on a Mac (not done here)

- `/tmp/p4research/m/env_a64.c` (arm64) and `/tmp/p4research/m/env_x86.c` (x86-64, native Intel *and*
  Rosetta) have `#ifdef __APPLE__` field names. They show what fegetenv/FE_DFL_ENV/fesetenv do to
  FPCR, or to MXCSR and the x87 CW. Under Rosetta, x87 precision control and DAZ emulation are unknown.
- `/tmp/p4research/v/run.sh cc clang` and `./run.sh "cc -arch x86_64" "clang -arch x86_64"`: the
  Clang-vs-host folding harness (needs python3).

---------------------------------------------------------------------------------------------------

## A. The floating-point environment per host

### A1. What `fenv_t` holds; what get/hold/set save and restore

| Host | `fenv_t` | fegetenv / fesetenv(&saved) | feholdexcept |
|---|---|---|---|
| x86-64 glibc | x87 env (CW, SW, tags, ip/dp: 28 bytes) + `__mxcsr` (`bits/fenv.h:75-93`) | fnstenv+fldenv+stmxcsr / x87 CW bits (exceptions, RC, PC) + SW flags from saved, **MXCSR whole** (`x86_64/fpu/fesetenv.c:87-104`) | masks all (x87 via fnstenv, MXCSR \|=0x1f80), clears flags; **keeps RC, FTZ, DAZ, PC** (`feholdexcpt.c:28-35`) |
| AArch64 glibc | `{unsigned __fpcr, __fpsr}` (`aarch64/bits/fenv.h:61-66`) | FPCR and FPSR whole (`aarch64/fpu/fegetenv.c`, `fesetenv.c:33-43`) | clears trap enables and flags; keeps the rest (`fenv_private.h:26-47`) |
| macOS x86-64 | `{u16 __control, u16 __status, u32 __mxcsr, char __reserved[8]}` (SDK fenv.h) | CW+SW whole, MXCSR whole (Libm legacy `Intel/fenv.c:209-295`; *unverified*) | masks + clears flags in both units (`fenv.c:237-258`) |
| macOS arm64 | `{u64 __fpsr, u64 __fpcr}` (SDK 14.5 fenv.h:129-131) | closed source; *unverified* (32-bit ARM: FPSCR whole) | *unverified* |

Measured on x86-64 glibc (`m/env_x86.c`). The test perturbs to FTZ=1, DAZ=1, RC=up, invalid
unmasked, inexact flag in MXCSR, and x87 PC=53, RC=up, invalid unmasked, ZE flag:

```
perturbed                   MXCSR=df60 (FTZ=1 DAZ=1 RC=2 masks=3e flags=20)  x87 CW=0a7e (PC=2 RC=2 masks=3e) SW flags=04
after fesetenv(FE_DFL_ENV)  MXCSR=1f80 (FTZ=0 DAZ=0 RC=0 masks=3f flags=00)  x87 CW=037f (PC=3 RC=0 masks=3f) SW flags=00
after fesetenv(&saved)      MXCSR=df60 (FTZ=1 DAZ=1 RC=2 masks=3e flags=20)  x87 CW=0a7e (PC=2 RC=2 masks=3e) SW flags=04
after feholdexcept          MXCSR=dfc0 (FTZ=1 DAZ=1 RC=2 masks=3f flags=00)  x87 CW=0a7f (PC=2 RC=2 masks=3f) SW flags=00
```

The effect on results (`m/pc.c`, volatile operands): under PC=53 and FTZ|DAZ, `1.0L/3` gives
`0xa.aaaaaaaaaaaa8p-5` instead of `0xa.aaaaaaaaaaaaaabp-5`, and `DBL_MIN/4` gives `0` instead of
`0x0.4p-1022`. After `fesetenv(FE_DFL_ENV)` both are correct. After the restore both are wrong
again, as they should be.

Measured on AArch64 glibc under qemu (`m/env_a64.c`). The test perturbs to FIZ|AH|NEP|FZ|DN|AHP,
RMode=up and IDE. qemu 8.2 implements neither FEAT_AFP nor trapping, so bits 0-2 and 15 read as 0:

```
perturbed                   FPCR=07400000 (RMode=1 FZ=1 DN=1 AHP=1) FPSR=00000010; DBL_MIN/4=0x0p+0
after fesetenv(FE_DFL_ENV)  FPCR=06000000 (RMode=0 FZ=0 DN=1 AHP=1) FPSR=00000000; DBL_MIN/4=0x0.4p-1022
after fesetenv(&saved)      FPCR=07400000 ...                        FPSR=00000018
after feholdexcept          FPCR=07400000 (RMode=1 FZ=1 ...)         FPSR=00000000; DBL_MIN/4=0x0p+0
```

FEAT_AFP bits (FIZ bit 0, AH bit 1, NEP bit 2) are not in `_FPU_RESERVED` (0xfe0fe0f8). So
FE_DFL_ENV clears them and fesetenv(&saved) writes them back (source; not measurable on qemu 8.2).

### A2. What `FE_DFL_ENV` sets

| Host | Rounding | Masks / traps | Flags | FTZ / DAZ | x87 PC | Left alone |
|---|---|---|---|---|---|---|
| x86-64 glibc | nearest (x87 and SSE) | all masked, incl. denormal (0x3f) | cleared | cleared (`&= ~0x8040`) | extended (`\|= _FPU_EXTENDED`) | x87 infinity-control bit (ignored by hardware) |
| AArch64 glibc | nearest | trap enables 8-12 cleared | cleared | FZ cleared; FIZ/AH/NEP cleared | n/a | **DN, AHP, FZ16, IDE**, Len/Stride (RES0) |
| macOS x86-64 | CW 0x037f: nearest, PC=64, masked; MXCSR 0x1F80 | masked | cleared | cleared | extended | (*unverified*) |
| macOS arm64 | presumably FPCR=0 | — | — | FZ=0 (header) | n/a | *unverified* |

So `fegetenv` + `fesetenv(FE_DFL_ENV)` gives round-to-nearest, gradual underflow, the format's
precision and everything masked on both glibc hosts. The AArch64 exceptions are DN (NaN bits only)
and IDE (optional hardware), see R1. On macOS it is believed but unverified.

### A3. Keeping the compilers in line (measured with GCC 13.3, Clang 18.1.3)

- **FENV_ACCESS**: GCC ignores it and warns "ignoring '#pragma STDC FENV_ACCESS' [-Wunknown-pragmas]"
  (an error under -Werror; hence the guard in ParseHostFloat.c). Clang honours it where the target
  sets `HasStrictFP` (`ParsePragma.cpp:111`, otherwise `warn_pragma_fp_ignored`). x86 has it since
  Clang 12 (llvmorg-12 `X86.h`). AArch64 has it only since Clang 16 (the line is absent from
  llvmorg-15 `AArch64.cpp`, present in 16). No warning from Clang 18 on any of the 4 triples.
- **-frounding-math (GCC)**: its documentation says "experimental and does not currently
  guarantee to disable all GCC optimizations that are affected by rounding mode". Measured
  (`m/motion.c`, x86-64 and aarch64 GCC, with or without -frounding-math):
  - `fegetenv; fesetenv(FE_DFL_ENV); r = a/b; fesetenv(&s); return r;` compiles to
    `call fesetenv; call fesetenv; divsd`: the division is sunk past the restore.
  - The fesetround-up / a/b / fesetround-nearest / a/b sequence compiles to one `divsd`.
  - Clang 18 without the pragma or -frounding-math keeps f correct but also merges g. With
    -frounding-math it keeps both.
- **Barrier**: a `noinline` static in the same TU is not one. GCC merged two calls across
  `fesetround` (`m/motion3.c`). Calls to an external function stay in order (`m/motion2.c`).
- **Contraction** (`v/fold_nopragma.c`: count of fma instructions in the complex code):

  | | -std=c11 | -std=gnu11 | + -ffp-contract=off |
  |---|---|---|---|
  | aarch64 GCC 13 | 0 | 9 | 0 |
  | x86-64 GCC -march=haswell | 0 | 9 | 0 |
  | x86-64 GCC baseline | 0 | 0 | 0 |
  | Clang 18 aarch64 / haswell (FENV_ACCESS ON) | 9 | 9 | 0 |
  | Clang 18 with `#pragma STDC FP_CONTRACT OFF` | 0 | 0 | — |

  GCC's ISO modes default to `off`, the GNU modes to `fast` (`gcc -Q --help=optimizers` prints
  "fast" either way; the C front end lowers it later). Clang 14 release notes: "The default
  setting of FP contraction (FMA) is now -ffp-contract=on". `on` contracts only within one
  expression (e.g. `INFINITY * (A*C - B*D)`, `C*C + D*D`), which is still enough to change
  results.
- **Excess precision**: `FLT_EVAL_METHOD` is 0 for x86_64-linux, aarch64-linux, arm64-macos and
  x86_64-macos (Clang `<float.h>` per target; GCC x86-64 too). It is 2 for i386.
  `-fexcess-precision=standard` is accepted by both compilers and has no effect here.
- **fast-math defaults**: none is on by default. GCC: `-fno-associative-math`, `-fsigned-zeros`,
  `-ftrapping-math`, `-fno-rounding-math` (`-Q --help=common`). Predefined macros: GCC
  `-ffast-math` gives `__FAST_MATH__`, `__FINITE_MATH_ONLY__=1`, `__ASSOCIATIVE_MATH__`,
  `__NO_SIGNED_ZEROS__`; `-frounding-math` gives `__ROUNDING_MATH__`; Clang `-ffast-math` gives
  `__FAST_MATH__` and `__FINITE_MATH_ONLY__=1` (no macro for `-fassociative-math` alone).
- **IPA constant folding**: with constant arguments, GCC -O2 folded `third(1,3)` (noinline) at
  compile time in the default mode (`m/pc.c` before the operands were made volatile). That is
  harmless for subc, whose operands come from parsed constants at run time.

### A4. Detecting exact formats

Use the `<float.h>` macros (R3). Pitfalls:
- PowerPC `long double` is double-double: MANT_DIG 106, MAX_EXP 1024, MIN_EXP -968. Clang reports
  that for powerpc64-linux-gnu.
- x87 and binary128 share MAX_EXP 16384 and MIN_EXP -16381. MANT_DIG (64 vs 113) tells them apart.
- m68k's 80-bit extended has MANT_DIG 64 but MIN_EXP -16382 and other denormal rules (not a host).
  The arch test in R3 keeps it out.
- Android x86-64 has binary128 `long double`; MANT_DIG 113 handles it.
- `__STDC_IEC_559__` comes from glibc's stdc-predef.h, not the compiler, so don't use it.
- `*_HAS_SUBNORM` are C11 macros, present in the GCC and Clang `<float.h>` under -std=c11/gnu11.

---------------------------------------------------------------------------------------------------

## B. Clang 18 floating folding (C mode), measured with `--target` for all four targets

How Clang folds (ExprConstant.cpp, llvmorg-18.1.3):
- Every operation is an APFloat in the target's format (`getFloatTypeSemantics`).
- The rounding mode is the one in effect, and `Dynamic` is treated as NearestTiesToEven
  (`getActiveRoundingMode`, 2653).
- In a constant context any status is accepted (`checkFloatingPointResult`, 2662: "assume that
  any dynamic rounding mode or FP exception state matches the default floating-point
  environment").
- A NaN result produces the note `floating point arithmetic produces a NaN` as a CCEDiag (2918).
  Division by zero produces the note `division by zero` (2909). Neither is visible in C
  initializers.
- Float to int (2633) on opInvalidOp calls `HandleOverflow`: note `value %0 is outside the range of
  representable values of type %1` and `noteUndefinedBehavior`.

### B1. Static initializers (`b/b1.c`, `b/b1g.c`)

Clang 18 accepts all of these silently on all four targets, even with `-pedantic` and
`-Weverything` apart from -Wmissing-variable-declarations. Values from `-emit-llvm`:

| Initializer | Value (all targets) |
|---|---|
| `1.0/0.0`, `1e308*10`, `1e308+1e308` | +inf 0x7FF0000000000000 |
| `-1.0/0.0` | -inf |
| `0.0/0.0` | **+qNaN 0x7FF8000000000000** |
| `DBL_MIN/1e10` | subnormal 0x6DF38 |
| `(float)1e300`, `1e38f*10.0f` | +inf (float) |
| `(float)DBL_MIN` | 0.0f |
| `(double)1e4000L` | +inf |
| `(int)1e10` (explicit cast) | **2147483647** (saturated), no diagnostic |
| `1.0/3.0` | 0x3FD5555555555555 |

`long double` per target:

| Initializer | x86-64 Linux/macOS (x87) | aarch64 Linux (binary128) | arm64 macOS (binary64) |
|---|---|---|---|
| `1.0L/3` | 0xK3FFDAAAAAAAAAAAAAAAB | 0xL5555555555555555_3FFD555555555555 | 0x3FD5555555555555 |
| `LDBL_MAX*2`, `1.0L/0.0L` | 0xK7FFF8000000000000000 | 0xL0…_7FFF000000000000 | 0x7FF0000000000000 |

On arm64-macos, `1e4000L` gets `warning: magnitude of floating-point constant too large for type
'long double'; maximum is 1.7976931348623157E+308 [-Wliteral-range]`.

GCC 13 gives the same values, including +NaN. Its only diagnostic is on `int i1 = (int)1e10;`:
`b1g.c:15:1: warning: overflow in constant expression [-Woverflow]` (column 1, also without
-pedantic).

### B2. Float to integer in ICE contexts (`b/b2.c`, `b/b2b.c`, x86_64-linux-gnu)

Clang's ICE check (`CheckICE`, ExprConstant.cpp:16264-16280) accepts an **explicit cast whose operand,
ignoring parens and implicit casts, is a FloatingLiteral**, provided `convertToInteger(..., rmTowardZero)`
does not report opInvalidOp. Anything else with a float operand is `IK_NotICE`. That includes
`(int)-2.9` (unary minus), `(int)(1.5+1.5)`, `(int)(float)1.5`, `(int)+1.5`, `1.5 > 1.0`, `1.0 ? 1 : 2`
and `!0.0`. A quirk: `(_Bool)2.0` is not an ICE, because 2 does not fit in a 1-bit unsigned.
`(_Bool)0.5` is one, value 0 by truncation in the check. Its folded value is still 1.

What follows from a non-ICE depends on the context:
- **File-scope array size** (C99+ `VLAIsError=false`, no fold in `VerifyIntegerConstantExpression`).
  SemaDecl then tries to fold the VLA and refuses anything that is undefined behaviour:
  - `(int)(1.5+1.5)`, `(_Bool)2.0`, `(int)(float)1.5`, `(int)+1.5`, `1.5 > 1.0`, `1.0 ? 1 : 2`
    give `warning: variable length array folded to constant array as an extension
    [-Wgnu-folding-constant]` (default on).
  - `(int)1e10`, `(int)(0.0/0.0)`, `(unsigned)-1.0`, `(int)(1.0/0.0)`, `(unsigned char)300.0`,
    `(long long)9.3e18`, `(int)-2147483649.0` give `error: variable length array declaration not
    allowed at file scope`.
  - `(int)-2147483648.5` gives the same error. It is a non-ICE that folds, but negative.
  - In range and accepted silently: `(int)1.5`, `(char)1.5`, `(int)1.5f`, `(int)1.5L`,
    `(int)(1.5)`, `(int)2147483647.5`, `(unsigned long long)1.8e19`, `(int)(_Bool)1.5`,
    `1 ? 1 : (int)1.0`.
- **Enumerator** (`AllowFold`): always folded, even with UB. The only diagnostic is under
  -pedantic: `warning: expression is not an integer constant expression; folding it to a constant
  is a GNU extension [-Wgnu-folding-constant]`. Values (APFloat saturation):
  - `(int)1e10` = 2147483647, `(int)-1e10` = -2147483648, `(int)(0.0/0.0)` = 0.
  - `(unsigned)-1.0` = 0, `(_Bool)2.0` = 1, `(unsigned char)300.0` = 255.
  - Also folded: `0.5 && 1` = 1, `!0.0` = 1, `NaN != NaN` = 1, `1.0 < 2.0` = 1,
    `-0.0 == 0.0` = 1, `0.0 ? 1 : 2` = 2.
- **`_Static_assert`**: `(int)2.9 == 2` is an ICE. `(int)-2.9 == -2`, `(unsigned)-0.5 == 0`,
  `(_Bool)(0.0/0.0) == 1` and `(_Bool)-0.0 == 0` hold and give the same pedantic-only GNU-folding
  warning.
- **Implicit conversions in initializers** (Sema, default on):
  - `int f = 1e10;` gives `warning: implicit conversion of out of range value from 'double' to
    'int' is undefined [-Wliteral-conversion]` (value 2147483647). Likewise `char = 300.0` (127)
    and `unsigned = -1.0` (0).
  - `int e = 1.5;` gives `implicit conversion from 'double' to 'int' changes value from 1.5 to 1
    [-Wliteral-conversion]`.
  - An explicit cast is silent.

GCC 13 differs (`gcc -std=c11 -pedantic`):
- It warns `overflow in constant expression [-Woverflow]` for every saturating conversion.
- Enumerators: `(int)(0.0/0.0)` and `NaN != NaN` are an error, `enumerator value for 'E3' is not
  an integer constant`. Others get `enumerator value for 'E4' is not an integer constant
  expression [-Wpedantic]`.
- Arrays: `variably modified 'a4' at file scope` as a warning when it folds, an error when it
  doesn't. `(int)1e10` gives `size of array 'a2' exceeds maximum object size`, since GCC folds to
  INT_MAX. `(unsigned)-1.0` gives `ISO C forbids zero-size array`.
- `_Static_assert` with `(_Bool)(0.0/0.0)` is an error: `expression in static assertion is not
  constant`.

### B3. Integer to floating and float to float (`b/b3.c`)

The same on all targets except the long double column. The host agrees: `m/i2f.c` under gcc,
clang and aarch64-gcc gives identical bits, through libgcc `__floatuntisf` etc.

| Expression | Clang value |
|---|---|
| `(float)16777217` | 16777216 (ties to even); `(float)16777219` gives 16777220 |
| `(double)9007199254740993LL` | 2^53 |
| `(float)(unsigned __int128)-1` | **+inf**, silent (explicit); implicit: `warning: implicit conversion from 'unsigned __int128' to 'float' changes value from 340282366920938463463374607431768211455 to +Inf [-Wimplicit-const-int-float-conversion]` |
| `(double)(unsigned __int128)-1` | 2^128 |
| `(float)INT128_MAX`, `(double)INT128_MAX` | 2^127 |
| `(float)(0xFFFFFF7F…F u128)` | FLT_MAX (rounds down); `0xFFFFFF8 << 100` gives +inf |
| `(float)3.4028235677973366e38` | +inf; `…362e38` gives FLT_MAX |
| `(float)1.0000000596046448` (a tie) | 1.0 |
| `(float)7e-46` | 0; `(float)7.1e-46` and `1.4e-45` give the min subnormal |
| `(double)0x1.fffffffffffff8p1023L` | +inf on x87/binary128; `…7fp1023L` gives DBL_MAX |
| `(long double)0.1` | x87 0xK3FFBCCCCCCCCCCCCD000; b128 0xLA000000000000000_3FFB999999999999 (exact widening) |

Conversions between x87 and binary128 exist on the host only on x86-64 Linux through `__float128`
(libgcc `__extendxftf2`/`__trunctfxf2`). `m/q128.c`: `(__float128)0.1L` = 3ffb999999999999999a000…,
and `(long double)(1/3q)` = 3ffdaaaaaaaaaaaaaaab. libgcc soft-fp honours the dynamic rounding mode:
`1/3q` under FE_UPWARD ends in …556. Widening conversions are exact and could be done with integer
code where the host lacks the target format; narrowing needs rounding.

### B4. Comparisons, signed zero, logical operators (`b/b4.c`, `b/lc.c`)

- `NaN == NaN` 0, `!=` 1, `NaN < 1.0` 0, `NaN >= NaN` 0. `-0.0 == 0.0` 1.
- `1/-0.0` -inf. `-0.0`, `0.0*-1.0` and `-0.0-0.0` give -0. `-0.0+0.0` and `0.0-0.0` give +0.
  `(double)-0.0f` gives -0.
- `!0.0` 1, `!-0.0` 1, `!NaN` 0, `0.5 && 2` 1, `0.0 || -0.0` 0, `NaN && 1` 1, `(_Bool)NaN` 1.
- `NaN ? 1 : 2` gives 1. `0.0 ? 1.0 : -0.0` gives -0.0. `1 ? -0.0 : 0` gives -0.0 (the double
  operand keeps its sign).
- Sema warning (not the evaluator), default on: a floating literal (unary minus allowed) converted
  to `_Bool` (`!`, `&&`, `||`, `?:`, a `_Bool` initializer) whose value is not exactly 0.0 or 1.0
  gets `warning: implicit conversion from 'double' to '_Bool' changes value from 0.5 to true
  [-Wliteral-conversion]`. It fires for 0.5, 2.0 and 1.5, and also for `-0.0`: `changes value
  from -0 to false`. `1.0 && 1` and `0.0 || 1` are silent.
- None of these is an ICE (B2). In enumerators they are pedantic-only GNU folding.

### B5. `_Complex` (`b/b5.c`, ExprConstant.cpp:14847-15067)

Diagnostics:
- `2.0i` gives `warning: imaginary constants are a GNU extension [-Wgnu-imaginary-constant]`,
  only under -pedantic (an `Extension`).
- `int _Complex` gives `complex integer types are a GNU extension [-Wgnu-complex-integer]`
  (-pedantic).
- An initializer that reads another global (`(double _Complex)zi`) gives `error: initializer
  element is not a compile-time constant`.
- GCC words the first one `imaginary constants are a GCC extension`.

Algorithms (all APFloat ops round to nearest):
- **+ / -**: componentwise. With a real operand the imaginary part is copied (negated for
  `real - complex`) rather than computed as `0 ± d`. That keeps -0.0.
- **\***: `real*complex` gives `(A*C, A*D)`. `complex*real` gives `(C*A, C*B)`, with no NaN
  recovery. Complex*complex: `AC=A*C, BD=B*D, AD=A*D, BC=B*C; R=AC-BD; I=AD+BC`. If both R and I
  are NaN, apply the C11 Annex G recovery:
  - if A or B is inf: box A and B to `copysign(isinf?1:0, x)`, and NaN C/D to `copysign(0, x)`;
  - if C or D is inf: box C and D the same way, and NaN A/B to `copysign(0, x)`;
  - else if any of AC, BD, AD, BC is inf: NaN operands become `copysign(0, x)`;
  - then `R = inf*(A*C - B*D)`, `I = inf*(A*D + B*C)`.

  Note that the sign of a NaN operand feeds `copysign`.
- **/**: `complex/real` gives `(A/C, B/C)`. `real/complex` sets B=0 and takes the general path.
  General path:
  - `MaxCD = maxnum(|C|, |D|)`. If it is finite: `L = ilogb(MaxCD)`, `C = scalbn(C,-L)`,
    `D = scalbn(D,-L)`.
  - `Denom = C*C + D*D`, `R = scalbn((A*C+B*D)/Denom, -L)`, `I = scalbn((B*C-A*D)/Denom, -L)`.
  - If both are NaN:
    - if Denom is +0 and not both A and B are NaN: `R = copysign(inf, C)*A`,
      `I = copysign(inf, C)*B`;
    - else if A or B is inf and C, D are finite: box A and B, then `R = inf*(A*C+B*D)`,
      `I = inf*(B*C-A*D)`;
    - else if MaxCD is inf and A, B are finite: box C and D, then `R = 0*(A*C+B*D)`,
      `I = 0*(B*C-A*D)`.

  The C version needs one detail: APFloat's ilogb(0) is INT_MIN+1, while libm's is FP_ILOGB0
  (INT_MIN on glibc). Skip the scaling when MaxCD is 0; the results are then inf/NaN either way.
- Integer complex `/` by `0+0i` gives the note `division by zero`, so it is not a constant.

Values (x86-64; GCC values in brackets where they differ):

| Expression | Clang |
|---|---|
| `(1+2i)*(3-4i)` | (11, 2) |
| `(1+2i)/(3-4i)` | (-0.2, 0.4) = (bfc999999999999a, 3fd999999999999a) |
| `(INF+1i)*(1+1i)` | (inf, inf) |
| `(1+1i)/(0+0i)` | (inf, inf) |
| `(1+1i)/(INF+INF·i)` | (0, -0) |
| `__builtin_complex(INF,NaN)*__builtin_complex(1,0)` | (inf, NaN), by the recovery |
| `__builtin_complex(NaN,INF)*__builtin_complex(NaN,INF)` | (-inf, NaN) |
| `(1e300+1e300i)*(1e300+1e300i)` | (NaN, inf) **[GCC: (0, inf)]** |
| `(1e300+1e300i)/(1e-300+1e-300i)` | (inf, 0) |
| `1.0/(1e-310+1e-310i)` | (inf, -inf) |
| `(float _Complex)(1e300+1e-300i)` | (inf, 0) |
| `1.0L/(3.0L+1.0Li)` (x87) | (0xK3FFD999999999999999A, 0xKBFFBCCCCCCCCCCCCCCCD) |
| `(_Bool)(0+1i)`, `(1+2i)==(1+2i)`, `__real__(1+2i)` | 1, 1, 1.0 |

### B6. Out-of-range literals (`b/b6.c`)

The warnings Clang emits:
- `warning: magnitude of floating-point constant too large for type 'double'; maximum is
  1.7976931348623157E+308 [-Wliteral-range]`. The value is +inf.
- `warning: magnitude of floating-point constant too small for type 'double'; minimum is
  4.9406564584124654E-324 [-Wliteral-range]`. The value is 0. It fires only when the result is
  zero: `1e-310` (subnormal) and `2.4703282292062328e-324` (rounds to the min subnormal) are
  silent, while `2.4703282292062327e-324` and `0x1p-1080` warn.
- float: maximum `3.40282347E+38`, minimum `1.40129846E-45`.
- long double, x87: maximum `1.18973149535723176502E+4932`, minimum
  `3.64519953188247460253E-4951`.
- long double, binary128: maximum `1.18973149535723176508575932662800702E+4932`, minimum
  `6.47517511943802511092443895822764655E-4966`.
- long double, arm64-macos: the double texts, with type `'long double'`.

**Can host evaluation differ on our pairs?** With R1+R2 and the B7 harness, no difference was found
for +, -, *, / or complex * and / in float, double, x87 (x86-64 host) or binary128 (aarch64 host),
including subnormals, overflow, infinities and signed zeros, **except NaN sign/payload**. NaN
differences appear on the x86-64 host (R4.1). Also differing, but avoidable: out-of-range float to
int (UB on the host, R4.2), and FMA contraction or a perturbed caller environment (shown failing in
A1/A3/B7).

### B7. Verification harness (`v/`)

- `gen.py SEED TYPE` writes `data.c`: 400 random operand quadruples (normals, subnormals,
  extremes, ±0, ±inf, NaN) and Clang's folding of 12 results per quadruple as static
  initializers: + - * /, complex *, complex/complex, complex/real, real/complex.
- `fold.c` redoes them with host arithmetic using Clang's algorithms. `main.c` compares bit for
  bit, with NaN = NaN, and counts NaN sign differences.

Results:
- x86-64 host (GCC and Clang as host compiler): float, double and x87 long double, seeds 1-3:
  **0 mismatches**, 73-126 NaN sign differences per run.
- aarch64 host (qemu): double and binary128, seeds 1-3: **0 mismatches, 0 NaN sign differences**.
- aarch64-gcc `-std=gnu11` *without* `-ffp-contract=off`: 10 mismatches in 400 cases, e.g.
  `cdiv.re host=0x1.3c39af659964dp-13 clang=…4cp-13` and `r/c.re host=-0x0p+0 clang=0x0p+0`.

---------------------------------------------------------------------------------------------------

## C. Host/target matrix: native host type of exactly the target format

Targets' formats: float binary32 and double binary64 everywhere. `long double`: x86_64-linux and
x86_64-macos x87; aarch64-linux binary128; arm64-macos binary64.

| Host \ target | x86_64-linux | aarch64-linux | arm64-macos | x86_64-macos |
|---|---|---|---|---|
| **x86-64 Linux** (ld = x87) | f, d, ld | f, d, **ld: no** (A: `__float128` gives yes¹) | f, d, ld (via double) | f, d, ld |
| **aarch64 Linux** (ld = b128) | f, d, **ld: no** | f, d, ld | f, d, ld (via double) | f, d, **ld: no** |
| **arm64 macOS** (ld = b64) | f, d, **ld: no** | f, d, **ld: no** | f, d, ld | f, d, **ld: no** |
| **x86-64 macOS** (ld = x87) | f, d, ld | f, d, **ld: no** (no `__float128`²) | f, d, ld (via double) | f, d, ld |

¹ `__float128` is accepted on x86_64-linux by GCC 13 and Clang 18. It is soft-float through
libgcc, honours the rounding mode, and matches Clang's binary128 folding (`1/3q` =
3ffd5555…5555, the same bits as Clang's `1.0L/3` for aarch64). It is a GNU extension that subc
would itself have to accept in order to self-host. `_Float128` is accepted by GCC only (Clang 18:
"unknown type name '_Float128'"). `__float80` is GCC-only.
² Clang 18 for x86_64-apple-macos: `error: __float128 is not supported on this target`. The same
error appears for aarch64-linux and arm64-macos.

float and double fold on every pair. The cells marked "no" are exactly the design's "not evaluable
on this host" cases. Each host folds its own target fully, and x86-64 Linux and x86-64 macOS fold
each other.

---------------------------------------------------------------------------------------------------

## Files

- `/tmp/p4research/src/`: glibc 2.39 `sysdeps_x86_64_fpu_{fegetenv,fesetenv,feholdexcpt,feupdateenv}.c`,
  `sysdeps_aarch64_fpu_{fegetenv,fesetenv,feholdexcpt,feupdateenv}.c`, `aarch64_fenv_private.h`,
  `sysdeps_aarch64_fpu_fpu_control.h`, `sysdeps_{x86_fpu,aarch64}_bits_fenv.h`; Apple Libm-2026
  `apple_Source_{Intel,ARM}_fenv.{c,h}`, `apple_xmmLibm_prefix.h`; `sdk14.5_fenv.h`, `sdk11.3_fenv.h`.
- `/tmp/p4research/llvm/`: llvmorg-18.1.3 `APFloat.cpp`, `ExprConstant.cpp`, `SemaExpr.cpp`,
  `SemaType.cpp`, `TargetInfo.cpp`, `DiagnosticASTKinds.td`, `DiagnosticSemaKinds.td`.
- `/tmp/p4research/m/`: the environment probes:
  - `env_x86.c`, `env_a64.c`: fegetenv/FE_DFL_ENV/fesetenv/feholdexcept vs the registers;
    Mac-ready.
  - `pc.c`: effect of PC and FTZ on results. `strtod_ftz.c`: strtod under FTZ/PC.
  - `motion*.c`: code motion across fesetenv.
  - `nanrt.c`: host NaN bits. `i2f.c`: int128 to float. `f2i.c`: out-of-range float to int.
  - `q128.c`: `__float128`.
- `/tmp/p4research/b/`: Clang/GCC inputs:
  - `b1.c`, `b1g.c`: initializers. `b2.c`, `b2b.c`: ICE.
  - `b3.c`: conversions. `b4.c`, `lc.c`: logic and signed zero.
  - `b5.c`, `b5main.c`: complex. `b6.c`: literals. `ic.c`: implicit conversions.
  - `nan.c`: NaN folding. `q1-3.c`: `__float128`, `_Float128`, `__float80`.
- `/tmp/p4research/v/`: harness `gen.py`, `fold.c` (Clang's algorithms in C), `main.c`, `run.sh`.
- `/tmp/p4research/r/`: `FloatEnv.c` (enter/leave sketch with option B, the AArch64 DN/IDE clear by
  64-bit inline asm; builds -Werror with GCC and aarch64-GCC and with Clang for aarch64, runs on both Linux hosts), `detect.c` (R3, tested per target).
