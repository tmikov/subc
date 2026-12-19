/// \file FloatEnv.c
/// The switch into subc's floating-point environment and back, per host.

#include "FloatEnv.h"

#include <errno.h>

/// The x87 control word of the environment entered: every exception masked, round to nearest,
/// 64-bit precision.
#define FLOAT_ENV_X87_CONTROL 0x037f
/// The x87 status word bits cleared in the environment entered: the six exception flags, the
/// exception summary and the busy bit.
#define FLOAT_ENV_X87_STATUS_CLEARED 0x80bf
/// MXCSR in the environment entered: every exception masked, every flag clear, round to
/// nearest, FTZ and DAZ clear.
#define FLOAT_ENV_MXCSR 0x1f80

void FloatEnv_enter(FloatEnvSaved *saved) {
  saved->errno_ = errno;
  fegetenv(&saved->env_);
#if defined(__GLIBC__) && defined(__x86_64__)
  // glibc's fesetenv takes the x87 masks, rounding and precision and the status flags from
  // these fields, and MXCSR whole.
  fenv_t env = saved->env_;
  env.__control_word = FLOAT_ENV_X87_CONTROL;
  env.__status_word &= (unsigned short)~FLOAT_ENV_X87_STATUS_CLEARED;
  env.__mxcsr = FLOAT_ENV_MXCSR;
  fesetenv(&env);
#elif defined(__APPLE__) && defined(__x86_64__)
  fenv_t env = saved->env_;
  env.__control = FLOAT_ENV_X87_CONTROL;
  env.__status &= (unsigned short)~FLOAT_ENV_X87_STATUS_CLEARED;
  env.__mxcsr = FLOAT_ENV_MXCSR;
  fesetenv(&env);
#elif (defined(__GLIBC__) && defined(__aarch64__)) || (defined(__APPLE__) && defined(__arm64__))
  // FPCR and FPSR are written whole. glibc's FE_DFL_ENV would keep DN, AHP, FZ16 and IDE.
  fenv_t env = saved->env_;
  env.__fpcr = 0;
  env.__fpsr = 0;
  fesetenv(&env);
#else
  fesetenv(FE_DFL_ENV);
#endif
}

void FloatEnv_leave(const FloatEnvSaved *saved) {
  fesetenv(&saved->env_);
  errno = saved->errno_;
}
