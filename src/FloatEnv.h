#ifndef FLOATENV_H
#define FLOATENV_H

/// \file FloatEnv.h
/// The floating-point environment subc computes in: the calling thread's environment saved,
/// replaced by IEEE 754's default, and restored. The caller's environment is the embedder's,
/// which may have set any rounding mode, flush-to-zero, an x87 precision or traps; subc's
/// floating computations must not depend on it and must leave it as it was.
///
/// The environment entered has every control at the IEEE default: round to nearest, ties to
/// even; every exception masked and every flag clear; gradual underflow: on x86 the SSE
/// control and status register MXCSR at 0x1f80 (FTZ and DAZ clear) and the x87 control word at
/// 0x037f (64-bit precision); on AArch64 FPCR 0 (DN, FZ, FZ16, AHP, IDE and the FEAT_AFP bits
/// clear too) and FPSR 0. It is set through the fields of a copy of the saved environment where
/// the layout of `fenv_t` is known (glibc on x86-64 and AArch64, macOS on arm64 and x86-64);
/// elsewhere it is FE_DFL_ENV. Leaving restores the saved environment whole, flags included.
///
/// The caller's `errno` is saved and restored with the environment: the host's `ldexp` and
/// `scalbn` set it when they overflow or underflow, and it is the embedder's too.
///
/// Between FloatEnv_enter() and FloatEnv_leave() the code must report nothing and call nothing
/// of the embedder's, and the floating computations themselves must be compiled so that the
/// compiler cannot move them across the two calls (see `ConstFloatHost.c`).

#include <fenv.h>

/// The caller's floating-point environment and `errno`, saved by FloatEnv_enter().
typedef struct FloatEnvSaved {
  /// The environment.
  fenv_t env_;
  /// The value of `errno`.
  int errno_;
} FloatEnvSaved;

/// Save the calling thread's floating-point environment and `errno` into \p saved and enter
/// subc's environment.
///
/// \param saved Receives the environment (must not be NULL).
void FloatEnv_enter(FloatEnvSaved *saved);

/// Restore the environment and the `errno` FloatEnv_enter() saved.
///
/// \param saved The environment (must not be NULL).
void FloatEnv_leave(const FloatEnvSaved *saved);

#endif // FLOATENV_H
