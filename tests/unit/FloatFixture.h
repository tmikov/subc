#ifndef FLOATFIXTURE_H
#define FLOATFIXTURE_H

/// \file FloatFixture.h
/// What the tests of floating constants share: a type table over one target, floating values
/// written as the hexadecimal digits of their encodings, and the check of an unknown result.

#include "ConstValue.h"

#include <fenv.h>

/// A type table over one target.
typedef struct FloatFixture {
  /// Holds the strings and the types.
  BumpAlloc alloc;
  /// The names of typedefs.
  StringTable strings;
  /// The table of the values' types.
  TypeTable tt;
} FloatFixture;

/// Start a fixture on the target named \p targetName.
///
/// \param f The fixture to initialize (must not be NULL).
/// \param targetName The name of a known target.
void FloatFixture_init(FloatFixture *f, const char *targetName);

/// Free a fixture.
///
/// \param f The fixture (must not be NULL).
void FloatFixture_done(FloatFixture *f);

/// \param hex Hexadecimal digits, up to 32, without `0x`.
/// \return their value.
Int128 FloatFixture_hex(const char *hex);

/// \param format A format.
/// \param hex The encoding of a value in it, in hexadecimal.
/// \return the value.
ConstFloat FloatFixture_decode(TargetFloatFormat format, const char *hex);

/// \param f The fixture (must not be NULL).
/// \param kind A real floating kind.
/// \param hex The encoding of the value in the format of the kind on the fixture's target.
/// \return the value; unknown if this host cannot fold the format.
ConstValue FloatFixture_float(FloatFixture *f, TypeKind kind, const char *hex);

/// \param v A known real floating value.
/// \return its encoding.
Int128 FloatFixture_bitsOf(const ConstValue *v);

/// \param text A decimal integer, with an optional `-`.
/// \return its value modulo 2^128.
Int128 FloatFixture_dec(const char *text);

/// \param f The fixture (must not be NULL).
/// \param kind The kind of the value's type.
/// \param text An integer in decimal, or `f:` and a floating encoding in hexadecimal.
/// \return the value.
ConstValue FloatFixture_value(FloatFixture *f, TypeKind kind, const char *text);

/// \param v A bit pattern.
/// \param buf Receives it in hexadecimal, 32 digits.
void FloatFixture_writeHex(Int128 v, char buf[40]);

/// Check that a result is unknown because of a floating type whose format this host lacks:
/// CONST_PROBLEM_NOT_EVALUABLE, a value, not undefined, of the result type, naming the type.
///
/// \param p The problem the operation returned.
/// \param d Its detail (must not be NULL).
/// \param out Its result (must not be NULL).
/// \param resultKind The kind of the result type.
/// \param causeKind The kind of the floating type the detail must name.
/// \param what The operation, for the failure message.
void FloatFixture_expectUnknown(
    ConstProblem p,
    const ConstDetail *d,
    const ConstValue *out,
    TypeKind resultKind,
    TypeKind causeKind,
    const char *what);

/// \param f The fixture (must not be NULL).
/// \param p A problem.
/// \param d Its detail.
/// \return the text of the note, in a static buffer.
const char *FloatFixture_note(FloatFixture *f, ConstProblem p, const ConstDetail *d);

/// Save the calling thread's floating-point environment into \p saved and set a hostile one, as
/// an embedder might: rounding toward zero and, where this host's `fenv_t` layout is known,
/// subnormal inputs and results flushed to zero (FTZ and DAZ on x86, FZ on AArch64). Restore
/// the environment with `fesetenv(saved)`.
///
/// \param saved Receives the environment (must not be NULL).
/// \return whether subnormals are flushed: the environment read back has the bits set.
bool FloatFixture_enterFlushing(fenv_t *saved);

/// \param a An environment (must not be NULL).
/// \param b Another one (must not be NULL).
/// \return whether their controls and exception flags are the same, as far as this host's
///   `fenv_t` layout is known: on x86 MXCSR, the x87 control word and the exception flags of
///   the x87 status word; on AArch64 FPCR and FPSR. Elsewhere true.
bool FloatFixture_sameEnv(const fenv_t *a, const fenv_t *b);

#endif // FLOATFIXTURE_H
