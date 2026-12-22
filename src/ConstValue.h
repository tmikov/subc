#ifndef CONSTVALUE_H
#define CONSTVALUE_H

/// \file ConstValue.h
/// Typed constant values and the operators of C on them, exact for the target: the values of
/// integer constant expressions and of the other constant expressions sema folds.
///
/// A ConstValue is a value with its QualType. An integer is an Int128 holding the value in the
/// type's width, sign-extended for a signed type and zero-extended for an unsigned one, so that
/// equal values of one type have equal bits.
///
/// Each operation takes operands that already have the operation's type: sema inserts the
/// conversions C requires (the integer promotions, the usual arithmetic conversions) as
/// ConstValue_convert() calls before it asks for the operation. An operation always gives a
/// result of the right type and reports at most one problem, the one Clang 18's constant
/// evaluator notes for it, in a ConstDetail with the data the problem's
/// texts need. What the problem means (a warning, an error, nothing) depends on the context, and
/// is sema's to decide; ConstEvalState gathers the problems of the operations of one expression
/// the way Clang does: of the problems that keep a value the first, unless the evaluation then
/// fails.
///
/// A complex value has two parts of its element type. The parts of a GNU complex integer wrap in
/// the element's width, as Clang's do; those of a complex floating value are computed by Clang's
/// algorithms (ConstFloat_complexMul(), ConstFloat_complexDiv()), without the problems of the real
/// operations, as Clang computes them.
///
/// A floating value is a ConstFloat, decoded into integers, independent of the host's floating
/// types. It is computed only where the host has a type of exactly its format, or for binary16
/// (`_Float16`) where the host has binary32, which computes it (see ConstFloat_canFold());
/// elsewhere it is unknown: valid, but not computed (ConstValue::known
/// false), and so is every result of an operation on it. The host's floating arithmetic runs in
/// `ConstFloatHost.c` alone, under a floating-point environment of subc's own (see FloatEnv.h),
/// and subc decides itself what the host would not give as Clang does: the NaN results, and the
/// saturation of a conversion to an integer type.

#include "Int128.h"
#include "SourceMgr.h"
#include "StringBuffer.h"
#include "Target.h"
#include "Type.h"

#include <stdbool.h>
#include <stdint.h>

/// What a ConstValue holds.
typedef enum ConstValueKind {
  /// An integer: ConstValue::u.i.
  CONST_VALUE_INT,
  /// A real floating value: ConstValue::u.f.
  CONST_VALUE_FLOAT,
  /// A GNU complex integer value: ConstValue::u.ci, the real part first.
  CONST_VALUE_COMPLEX_INT,
  /// A complex floating value: ConstValue::u.cf, the real part first.
  CONST_VALUE_COMPLEX_FLOAT,
} ConstValueKind;

/// The class of a floating value.
typedef enum ConstFloatClass {
  /// Zero, of either sign.
  CONST_FLOAT_ZERO,
  /// A finite value other than zero, normal or subnormal.
  CONST_FLOAT_FINITE,
  /// An infinity.
  CONST_FLOAT_INF,
  /// A NaN.
  CONST_FLOAT_NAN,
  /// A valid value that this host cannot compute: its format is not one of the host's (see
  /// ConstFloat_canFold()), or it came from such a value.
  CONST_FLOAT_UNKNOWN,
} ConstFloatClass;

/// A floating value in a target's format, decoded into integers, independent of the host's
/// floating types. The fields a class does not use are zero.
typedef struct ConstFloat {
  /// The format of the value.
  TargetFloatFormat format;
  /// The class of the value.
  ConstFloatClass cls;
  /// The sign.
  bool negative;
  /// For CONST_FLOAT_FINITE: the significand, odd, so that the magnitude is
  /// significand * 2^exponent.
  Int128 significand;
  /// For CONST_FLOAT_FINITE: the exponent of the least significant bit of the significand.
  int32_t exponent;
  /// For CONST_FLOAT_NAN: the payload, the bits of the significand below the quiet bit (bit
  /// precision - 2, where precision counts the integer bit: x87's explicit one is not part of
  /// the payload).
  Int128 payload;
  /// For CONST_FLOAT_NAN: whether it is a quiet NaN.
  bool quiet;
} ConstFloat;

/// A constant value of an arithmetic type.
typedef struct ConstValue {
  /// The type of the value, its typedef sugar kept for diagnostics.
  QualType type;
  /// What the value holds.
  ConstValueKind kind;
  /// Whether the value is known. An unknown value is valid, but this host cannot compute it: a
  /// floating value in a format the host does not have, and every result of an operation on
  /// such a value, of whatever type. The fields of \c u mean nothing then, but that a floating
  /// part has the class CONST_FLOAT_UNKNOWN and the format of its type.
  bool known;
  /// For an unknown value: the floating type whose format this host lacks, which made it
  /// unknown, for the texts of CONST_PROBLEM_NOT_EVALUABLE.
  QualType unknownCause;
  /// The value, per \c kind.
  union {
    /// CONST_VALUE_INT: the value, in the type's width, sign- or zero-extended to 128 bits.
    Int128 i;
    /// CONST_VALUE_FLOAT: the value.
    ConstFloat f;
    /// CONST_VALUE_COMPLEX_INT: the real and the imaginary part, each as in \c i for the
    /// element type.
    Int128 ci[2];
    /// CONST_VALUE_COMPLEX_FLOAT: the real and the imaginary part.
    ConstFloat cf[2];
  } u;
} ConstValue;

/// The operators of C on constants, besides the conversions (ConstValue_convert()) and the
/// operators sema evaluates itself because they do not evaluate all their operands (`&&`, `||`,
/// `?:`, the comma), with ConstValue_isTrue() for their conditions.
typedef enum ConstOp {
  /// Unary `-`.
  CONST_OP_NEG,
  /// `~` on an integer.
  CONST_OP_NOT,
  /// `!`; the result is an `int`.
  CONST_OP_LNOT,
  /// `+`.
  CONST_OP_ADD,
  /// Binary `-`.
  CONST_OP_SUB,
  /// `*`.
  CONST_OP_MUL,
  /// `/`.
  CONST_OP_DIV,
  /// `%`.
  CONST_OP_REM,
  /// `<<`.
  CONST_OP_SHL,
  /// `>>`.
  CONST_OP_SHR,
  /// `<`; the result is an `int`.
  CONST_OP_LT,
  /// `>`; the result is an `int`.
  CONST_OP_GT,
  /// `<=`; the result is an `int`.
  CONST_OP_LE,
  /// `>=`; the result is an `int`.
  CONST_OP_GE,
  /// `==`; the result is an `int`.
  CONST_OP_EQ,
  /// `!=`; the result is an `int`.
  CONST_OP_NE,
  /// Binary `&`.
  CONST_OP_AND,
  /// `|`.
  CONST_OP_OR,
  /// `^`.
  CONST_OP_XOR,
  /// GNU `__real__`.
  CONST_OP_REAL,
  /// GNU `__imag__`.
  CONST_OP_IMAG,
  /// GNU `~` on a complex value: the conjugate.
  CONST_OP_CONJ,
} ConstOp;

/// The problem an operation reports: the note Clang 18's constant evaluator attaches to its
/// diagnostic, one per operation.
typedef enum ConstProblem {
  /// None.
  CONST_PROBLEM_NONE,
  /// A signed `+`, `-`, `*` or unary `-` whose exact result the type cannot represent. The value
  /// wraps modulo 2^width; ConstDetail::exact is the exact result. Undefined behaviour.
  CONST_PROBLEM_OVERFLOW,
  /// The signed `MIN / -1` or `MIN % -1`. The value wraps: MIN for `/`, 0 for `%`;
  /// ConstDetail::exact is the exact quotient, -MIN. Undefined behaviour.
  CONST_PROBLEM_DIV_OVERFLOW,
  /// An integer `/` or `%` by zero. No value: the evaluation fails.
  CONST_PROBLEM_DIV_BY_ZERO,
  /// A shift by a negative count, which shifts the other way by its magnitude;
  /// ConstDetail::operand is the count.
  CONST_PROBLEM_SHIFT_NEGATIVE_COUNT,
  /// A shift by a count at or above the width of the left operand's type: the count is clamped
  /// to width - 1. ConstDetail::operand is the count, ConstDetail::width the width.
  CONST_PROBLEM_SHIFT_COUNT_TOO_LARGE,
  /// A left shift of a negative signed value (by a count in range). ConstDetail::operand is the
  /// left value.
  CONST_PROBLEM_SHIFT_NEGATIVE_VALUE,
  /// A left shift of a positive signed value that loses set bits above the sign bit; shifting a
  /// one into the sign bit is not a problem. The value keeps the low bits;
  /// ConstDetail::exact is the exact result, ConstDetail::exactBits the bits it needs and
  /// ConstDetail::width the width of the type.
  CONST_PROBLEM_SHIFT_DISCARDS_BITS,
  /// A conversion from a real floating type to an integer type (other than `_Bool`) of an
  /// infinity, a NaN, or a value whose truncation toward zero the integer type cannot
  /// represent. The value saturates as Clang's does: 0 for a NaN, the type's largest value for
  /// a value too large, its smallest (0 for an unsigned type) for one too small.
  /// ConstDetail::floatValue is the floating value. Undefined behaviour.
  CONST_PROBLEM_FLOAT_RANGE,
  /// A floating `/` by a zero of either sign. The value is the IEEE quotient: an infinity, or a
  /// NaN (`0.0 / 0.0`, `NaN / 0.0`), which alone is undefined behaviour.
  CONST_PROBLEM_FLOAT_DIV_BY_ZERO,
  /// A floating `+`, `-`, `*` or `/` (not by zero) whose result is a NaN: an invalid operation,
  /// or a NaN operand. Undefined behaviour. Negation and the conversions carry a NaN without
  /// a problem.
  CONST_PROBLEM_FLOAT_NAN,
  /// subc's own, not Clang's: the result is valid but unknown (ConstValue::known false),
  /// because this host lacks the format of a floating type it depends on, an operand's or the
  /// result's; ConstDetail::floatType is that type. The operation has a value, unknown, and is
  /// not undefined behaviour as far as this host can tell.
  CONST_PROBLEM_NOT_EVALUABLE,
} ConstProblem;

/// What an operation reports besides its value.
typedef struct ConstDetail {
  /// The problem, or CONST_PROBLEM_NONE; the same as the operation returns.
  ConstProblem problem;
  /// Whether the operation produced a value. If not, the evaluation of the expression fails
  /// and the result is meaningless.
  bool hasValue;
  /// Whether Clang treats the operation as undefined behaviour, which makes it refuse to fold
  /// a variable length array's size to a constant. Not implied by the problem: a signed
  /// overflow is undefined, a shift problem is not.
  bool undefined;
  /// CONST_PROBLEM_OVERFLOW, CONST_PROBLEM_DIV_OVERFLOW: the exact result, signed.
  /// CONST_PROBLEM_SHIFT_DISCARDS_BITS: the left value shifted without losing bits, positive.
  Int256 exact;
  /// CONST_PROBLEM_SHIFT_DISCARDS_BITS: the bits the exact result needs as a signed value.
  unsigned exactBits;
  /// CONST_PROBLEM_SHIFT_NEGATIVE_COUNT, CONST_PROBLEM_SHIFT_COUNT_TOO_LARGE: the count, as an
  /// Int128 of its type. CONST_PROBLEM_SHIFT_NEGATIVE_VALUE: the left value.
  Int128 operand;
  /// Whether \c operand is signed.
  bool operandSigned;
  /// CONST_PROBLEM_SHIFT_COUNT_TOO_LARGE, CONST_PROBLEM_SHIFT_DISCARDS_BITS: the width of the
  /// left operand's type.
  unsigned width;
  /// CONST_PROBLEM_FLOAT_RANGE: the floating value converted (of a complex value, the first part
  /// out of range).
  ConstFloat floatValue;
  /// CONST_PROBLEM_NOT_EVALUABLE: the floating type whose format this host lacks: the
  /// operand's (`(int)1.0L` names `long double`), or for a conversion of a known value the
  /// destination's.
  QualType floatType;
  /// The type of the operation's result, its typedef sugar kept: the type the texts name. For a
  /// CONST_PROBLEM_FLOAT_RANGE of a conversion to a complex integer type, its element type,
  /// which Clang names.
  QualType type;
} ConstDetail;

/// The problems of the operations of one expression, gathered as Clang 18's evaluator gathers
/// its notes when it folds (as C does in every context): it keeps one note. A problem that
/// keeps a value (an overflow, a shift problem) is kept if nothing was kept before. A failure
/// (a problem without a value, such as a division by zero, or an operand that is not a
/// constant, which has no note in C) replaces a kept problem that keeps a value, unless a
/// failure was already recorded; after a failure nothing else is kept. So `(1 << 32) + 1 / 0`
/// notes `division by zero`, `(1 << 32) + x` notes nothing, and `(1 << 32) + (2147483647 + 1)`
/// notes the shift.
///
/// CONST_PROBLEM_NOT_EVALUABLE, subc's own, ranks between the two: the first one replaces a
/// kept problem that keeps a value (the value is unknown, which is what sema must say where the
/// value is required), and a failure replaces it (the expression is not a constant whatever the
/// host).
typedef struct ConstEvalState {
  /// The problem kept, or CONST_PROBLEM_NONE.
  ConstProblem problem;
  /// The detail of \c problem; meaningless while it is CONST_PROBLEM_NONE.
  ConstDetail detail;
  /// Whether a failure was recorded: the evaluation has no value. \c problem is then the first
  /// failure's problem, or CONST_PROBLEM_NONE for an operand that is not a constant.
  bool failed;
  /// Whether any operation recorded was undefined behaviour.
  bool undefined;
} ConstEvalState;

/// The result of ConstFloat_compare().
typedef enum ConstFloatCmp {
  /// The left operand is less than the right one.
  CONST_FLOAT_LESS,
  /// The operands are equal (`-0.0 == 0.0`).
  CONST_FLOAT_EQUAL,
  /// The left operand is greater than the right one.
  CONST_FLOAT_GREATER,
  /// An operand is a NaN.
  CONST_FLOAT_UNORDERED,
  /// Not compared: an operand is of class CONST_FLOAT_UNKNOWN or of a format this host cannot
  /// fold.
  CONST_FLOAT_NOT_COMPARED,
} ConstFloatCmp;

/// \param format A format.
/// \return whether values in the format are computed (see ConstValue::known): this host has a
///   floating type of exactly that format, or the format is binary16 and this host has binary32,
///   in which binary16 values are computed and rounded once to binary16 in integer code.
bool ConstFloat_canFold(TargetFloatFormat format);

/// \param format A format.
/// \return the precision of the format: the bits of its significand, the integer bit included
///   (11, 24, 53, 64, 113).
unsigned ConstFloat_precision(TargetFloatFormat format);

/// Round a positive value once into a format, to nearest, ties to even, in integer code, for
/// every format whether this host has it or not: a value below the smallest subnormal one but
/// above half of it gives the smallest subnormal value, one no greater than half of it +0, and
/// one that rounds above the largest finite value +infinity.
///
/// \param format The format.
/// \param significand The significand of the value; 0 gives +0.
/// \param sticky Whether the value exceeds significand * 2^exponent by less than 2^exponent: it
///   breaks a tie. Only with a significand of more than 124 bits.
/// \param exponent The exponent of the least significant bit of \p significand.
/// \param out Receives the value (must not be NULL).
void ConstFloat_round(
    TargetFloatFormat format,
    Int128 significand,
    bool sticky,
    int64_t exponent,
    ConstFloat *out);

/// Decode the encoding of a value. Any encoding is accepted, signaling NaNs included. x87's
/// pseudo-denormals are decoded by their value; its encodings that lack the integer bit outside
/// the zeros and subnormals are NaNs, as APFloat decodes them: the pseudo-infinity (the signaling
/// NaN of payload 0, which no IEEE format can encode), the pseudo-NaNs and the unnormals, their
/// quiet bit and payload those of the significand. Unlike APFloat, which keeps the integer bit
/// clear in the NaN an operation makes of them, subc does not keep it: the pseudo-infinity plus
/// 1 encodes as 7fffc000000000000000, where Clang gives 7fff4000000000000000 (only
/// `__builtin_bit_cast` makes such an encoding).
///
/// \param format The format.
/// \param bits The encoding, in the low bits (16, 32, 64, 80 or 128).
/// \param out Receives the value (must not be NULL).
void ConstFloat_fromBits(TargetFloatFormat format, Int128 bits, ConstFloat *out);

/// \param f A value, not of class CONST_FLOAT_UNKNOWN, representable in its format.
/// \return its encoding in its format, in the low bits; an x87 value has its integer bit set
///   when it is normal, infinite or a NaN, but for the signaling NaN of payload 0, which encodes
///   as the pseudo-infinity (exponent all ones, significand 0).
Int128 ConstFloat_toBits(const ConstFloat *f);

/// \param f A value.
/// \return whether it is a zero of either sign.
bool ConstFloat_isZero(const ConstFloat *f);

/// The arithmetic operations below round to nearest, ties to even, as Clang's do whatever the
/// caller's floating-point environment. Their NaN results are Clang's: an invalid operation
/// (`0.0 / 0.0`, `inf - inf`, `0.0 * inf`) gives a positive quiet NaN with payload 0, and a NaN
/// operand gives that NaN quieted, its sign and payload kept, the left one of two. An operand of
/// class CONST_FLOAT_UNKNOWN, or of a format this host cannot fold, gives a result of that
/// class. Operands of a binary operation have the same format, and the result has it.
///
/// \param a The left operand (must not be NULL).
/// \param b The right operand (must not be NULL).
/// \param out Receives the result (must not be NULL; may be \p a or \p b).
void ConstFloat_add(const ConstFloat *a, const ConstFloat *b, ConstFloat *out);

/// a - b; see ConstFloat_add().
///
/// \param a The left operand (must not be NULL).
/// \param b The right operand (must not be NULL).
/// \param out Receives the result (must not be NULL; may be \p a or \p b).
void ConstFloat_sub(const ConstFloat *a, const ConstFloat *b, ConstFloat *out);

/// a * b; see ConstFloat_add().
///
/// \param a The left operand (must not be NULL).
/// \param b The right operand (must not be NULL).
/// \param out Receives the result (must not be NULL; may be \p a or \p b).
void ConstFloat_mul(const ConstFloat *a, const ConstFloat *b, ConstFloat *out);

/// a / b; see ConstFloat_add().
///
/// \param a The left operand (must not be NULL).
/// \param b The right operand (must not be NULL).
/// \param out Receives the result (must not be NULL; may be \p a or \p b).
void ConstFloat_div(const ConstFloat *a, const ConstFloat *b, ConstFloat *out);

/// -a: the sign flipped, a NaN's too.
///
/// \param a The operand (must not be NULL).
/// \param out Receives the result (must not be NULL; may be \p a).
void ConstFloat_neg(const ConstFloat *a, ConstFloat *out);

/// \param a The left operand (must not be NULL).
/// \param b The right operand, of the same format (must not be NULL).
/// \return how \p a compares with \p b; CONST_FLOAT_NOT_COMPARED if an operand is of class
///   CONST_FLOAT_UNKNOWN or of a format this host cannot fold.
ConstFloatCmp ConstFloat_compare(const ConstFloat *a, const ConstFloat *b);

/// Convert \p a to the format \p to, rounding to nearest, ties to even. A NaN keeps its sign
/// and the top bits of its payload (shifted by the difference of the precisions), quieted. To
/// its own format \p a is unchanged, as Clang leaves it (even a signaling NaN, `long double` to
/// `double` on arm64 macOS). The result is of class CONST_FLOAT_UNKNOWN if \p a is, or if this
/// host cannot fold either format.
///
/// \param a The value (must not be NULL).
/// \param to The destination format.
/// \param out Receives the result (must not be NULL; may be \p a).
void ConstFloat_convert(const ConstFloat *a, TargetFloatFormat to, ConstFloat *out);

/// Convert an integer to the format \p to with one rounding, to nearest, ties to even, from all
/// its bits; a value beyond the format's range becomes an infinity. 0 gives +0. The result is
/// of class CONST_FLOAT_UNKNOWN if this host cannot fold \p to.
///
/// \param v The integer.
/// \param isSigned Whether \p v is signed (else unsigned).
/// \param to The destination format.
/// \param out Receives the result (must not be NULL).
void ConstFloat_fromInt(Int128 v, bool isSigned, TargetFloatFormat to, ConstFloat *out);

/// Convert \p a to an integer type, truncating toward zero, saturating as Clang does when the
/// result is out of the type's range (see CONST_PROBLEM_FLOAT_RANGE).
///
/// \param a The value, not of class CONST_FLOAT_UNKNOWN (must not be NULL).
/// \param width The width of the integer type, 1 to 128.
/// \param isSigned Whether the integer type is signed.
/// \param out Receives the result, sign- or zero-extended to 128 bits (must not be NULL).
/// \return whether the truncated value was in range (false for an infinity and a NaN).
bool ConstFloat_toInt(const ConstFloat *a, unsigned width, bool isSigned, Int128 *out);

/// Clang's multiplication of complex floating values (C11 Annex G): `(A+Bi)*(C+Di)` is
/// `(AC-BD, AD+BC)`, and if both parts are NaNs, an infinite operand part, or else an infinite
/// product, makes the NaN parts of the operands signed zeros and the infinite ones signed ones,
/// and the parts are computed again times infinity. Every real operation is ConstFloat_mul() and
/// the others', with their NaN rules, so the NaN parts are Clang's to the bit. Operands of a
/// format this host cannot fold, or of class CONST_FLOAT_UNKNOWN, give unknown parts.
///
/// \param a The left operand, its real and imaginary part (must not be NULL).
/// \param b The right operand, likewise, of the same format (must not be NULL).
/// \param out Receives the result's parts (must not be NULL; may be \p a or \p b).
void ConstFloat_complexMul(const ConstFloat *a, const ConstFloat *b, ConstFloat *out);

/// Clang's division of complex floating values (C11 Annex G): the divisor scaled by
/// 2^-ilogb(max(|C|,|D|)) when that is finite and not zero, the quotient `((AC+BD)/(CC+DD),
/// (BC-AD)/(CC+DD))` scaled back, and if both parts are NaNs, Clang's recoveries: a denominator
/// CC+DD of +0, with a dividend part that is not a NaN, gives the dividend times an infinity of
/// the sign of C; an infinite dividend by a finite divisor gives infinities, a finite dividend by
/// an infinite divisor zeros. A real dividend is the
/// complex value with an imaginary part of +0. See ConstFloat_complexMul().
///
/// \param a The dividend, its real and imaginary part (must not be NULL).
/// \param b The divisor, likewise, of the same format (must not be NULL).
/// \param out Receives the result's parts (must not be NULL; may be \p a or \p b).
void ConstFloat_complexDiv(const ConstFloat *a, const ConstFloat *b, ConstFloat *out);

/// a * 2^n, rounded to nearest, ties to even, as Clang's `scalbn`: a NaN is quieted.
///
/// \param a The value (must not be NULL).
/// \param n The power of two.
/// \param out Receives the result (must not be NULL; may be \p a).
void ConstFloat_scalbn(const ConstFloat *a, int n, ConstFloat *out);

/// The exponent of \p a as Clang's `ilogb` gives it: that of its most significant bit for a
/// finite non-zero value (subnormals included), INT_MIN + 1 for a zero, INT_MIN for a NaN,
/// INT_MAX for an infinity.
///
/// \param a The value, not of class CONST_FLOAT_UNKNOWN (must not be NULL).
/// \return the exponent.
int ConstFloat_ilogb(const ConstFloat *a);

/// \p a with the sign of \p sign, a NaN's included.
///
/// \param a The value, not of class CONST_FLOAT_UNKNOWN (must not be NULL).
/// \param sign The value whose sign is taken, of the same format, likewise (must not be NULL).
/// \param out Receives the result (must not be NULL; may be \p a or \p sign).
void ConstFloat_copySign(const ConstFloat *a, const ConstFloat *sign, ConstFloat *out);

/// |a|: \p a positive, a NaN's included.
///
/// \param a The value, not of class CONST_FLOAT_UNKNOWN (must not be NULL).
/// \param out Receives the result (must not be NULL; may be \p a).
void ConstFloat_abs(const ConstFloat *a, ConstFloat *out);

/// Clang's `maxnum`: the other operand if one is a NaN (\p b if both are), else \p b if
/// \p a < \p b, else \p a (of two zeros, \p a). As for ConstFloat_add(), an operand of class
/// CONST_FLOAT_UNKNOWN, or of a format this host cannot fold, gives a result of that class.
///
/// \param a The left operand (must not be NULL).
/// \param b The right operand, of the same format (must not be NULL).
/// \param out Receives the result (must not be NULL; may be \p a or \p b).
void ConstFloat_maxnum(const ConstFloat *a, const ConstFloat *b, ConstFloat *out);

/// Append \p f to \p out as Clang 18's `APFloat::toString` prints it with \p digits
/// significant digits (and its other arguments' defaults): rounded half up, trailing zeros
/// dropped, in scientific notation beyond three zeros of padding or when the zeros would show
/// more digits than \p digits: `1.0E+10`, `1.5`, `123456789012`, `0.001`, `1.0E-4`, `+Inf`,
/// `-Inf`, `NaN`, `-0`. Computed exactly, independently of the host's floating types and locale.
///
/// \param f A value, not of class CONST_FLOAT_UNKNOWN (must not be NULL).
/// \param digits The significant digits, up to 56; 0 for as many as the format needs to be read
///   back,
///   `2 + precision * 59 / 196` (17 for a double), as Clang prints the limits of a format in
///   its literal-range warnings (`1.7976931348623157E+308`). Clang's notes print a value with
///   ConstFloat_noteDigits() of its format (ConstValue_format() does).
/// \param out Receives the text (initialized, must not be NULL).
void ConstFloat_format(const ConstFloat *f, unsigned digits, StringBuffer *out);

/// \param format A format.
/// \return the significant digits of a value of the format in Clang's notes,
///   `(precision * 59 + 195) / 196` (16 for a double: `value 9.999999999999999E+38 is outside
///   the range of representable values of type 'int'`).
unsigned ConstFloat_noteDigits(TargetFloatFormat format);

/// Initialize \p v as an integer of type \p type.
///
/// \param v The value to initialize (must not be NULL).
/// \param tt The table that made \p type (must not be NULL).
/// \param type An integer type or a complete enumeration type.
/// \param value The value, converted to \p type as an integer conversion does: its low
///   width bits kept, sign- or zero-extended (so a `_Bool` keeps bit 0; ConstValue_convert()
///   gives `!= 0`).
void ConstValue_initInt(ConstValue *v, TypeTable *tt, QualType type, Int128 value);

/// Initialize \p v as an unknown value of type \p type (see ConstValue::known): the result of
/// an expression that depends on a value this host cannot compute, such as a `?:` whose
/// condition is unknown.
///
/// \param v The value to initialize (must not be NULL).
/// \param tt The table that made \p type (must not be NULL).
/// \param type An arithmetic type.
/// \param cause The floating type whose format this host lacks, which made the value unknown
///   (see ConstValue::unknownCause).
void ConstValue_initUnknown(ConstValue *v, TypeTable *tt, QualType type, QualType cause);

/// \param v An integer value, known.
/// \return its value, sign- or zero-extended to 128 bits as its type is signed or not.
Int128 ConstValue_int(const ConstValue *v);

/// \param v A value.
/// \return its type.
QualType ConstValue_type(const ConstValue *v);

/// \param v A value.
/// \return whether this host could compute it (see ConstValue::known).
bool ConstValue_isKnown(const ConstValue *v);

/// Initialize \p v as a real floating value of type \p type. It is unknown (see
/// ConstValue::known), its cause \p type, if \p f is of class CONST_FLOAT_UNKNOWN or this host
/// cannot fold its format (see ConstFloat_canFold()).
///
/// \param v The value to initialize (must not be NULL).
/// \param tt The table that made \p type (must not be NULL).
/// \param type A real floating type.
/// \param f The value, in the format of \p type on the table's target (must not be NULL).
void ConstValue_initFloat(ConstValue *v, TypeTable *tt, QualType type, const ConstFloat *f);

/// \param v A real floating value, known.
/// \return its value.
const ConstFloat *ConstValue_float(const ConstValue *v);

/// Initialize \p out as the value of a floating literal of type \p type: the literal parsed
/// once into the target's format of \p type by ParseHostFloat_parseAs(), rounded to nearest, as
/// Clang computes it (an out-of-range value is an infinity or a zero), whatever the calling
/// thread's floating-point environment. It is unknown (see ConstValue::known), its cause
/// \p type, where this host has no type of that format (see ConstFloat_canFold()), as every
/// value of that format is, even that of a hexadecimal literal, which the parse computes.
///
/// It reports nothing: the token stream has checked the literal and reported its errors and
/// its range warnings already, with the same parse.
///
/// \param tt The table that made \p type (must not be NULL).
/// \param range The literal, a well-formed floating constant (a CTOK_FLOAT_CONST without
///   CTOKEN_FLAG_ERROR); a malformed one gives a zero.
/// \param type The type of the literal, `_Float16`, `float`, `double` or `long double`, as its
///   suffix gives it.
/// \param out Receives the value (must not be NULL).
void ConstValue_fromFloatLiteral(TypeTable *tt, SMRange range, QualType type, ConstValue *out);

/// \param tt The table that made \p type (must not be NULL).
/// \param type A real floating type.
/// \return the format of \p type on the table's target.
TargetFloatFormat ConstValue_floatFormat(TypeTable *tt, QualType type);

/// Initialize \p v as a GNU complex integer value of type \p type.
///
/// \param v The value to initialize (must not be NULL).
/// \param tt The table that made \p type (must not be NULL).
/// \param type A complex type of an integer element.
/// \param re The real part, converted to the element type as ConstValue_initInt() does.
/// \param im The imaginary part, likewise.
void ConstValue_initComplexInt(ConstValue *v, TypeTable *tt, QualType type, Int128 re, Int128 im);

/// \param v A complex integer value, known.
/// \param part 0 for the real part, 1 for the imaginary part.
/// \return the part, sign- or zero-extended to 128 bits as the element type is signed or not.
Int128 ConstValue_complexInt(const ConstValue *v, unsigned part);

/// Initialize \p v as a complex floating value of type \p type. It is unknown (see
/// ConstValue::known), its cause the element type, if a part is of class CONST_FLOAT_UNKNOWN or
/// this host cannot fold the element's format.
///
/// \param v The value to initialize (must not be NULL).
/// \param tt The table that made \p type (must not be NULL).
/// \param type A complex type of a real floating element.
/// \param re The real part, in the format of the element type (must not be NULL).
/// \param im The imaginary part, likewise (must not be NULL).
void ConstValue_initComplexFloat(
    ConstValue *v,
    TypeTable *tt,
    QualType type,
    const ConstFloat *re,
    const ConstFloat *im);

/// \param v A complex floating value, known.
/// \param part 0 for the real part, 1 for the imaginary part.
/// \return the part.
const ConstFloat *ConstValue_complexFloat(const ConstValue *v, unsigned part);

/// Whether a cast of a floating literal to an integer type is an integer constant expression
/// (C11 6.6p6), as Clang 18 decides it: whether the literal truncated toward zero lies in the
/// range of \p to, `_Bool` counting as an unsigned type of one bit. So `(_Bool)0.5` and
/// `(_Bool)1.5` are, `(_Bool)2.0` and `(int)1e10` are not, although the conversion folds them
/// all (to 1, 1, 1 and 2147483647). Sema decides with it, not with the conversion's result.
///
/// \param tt The table that made the types (must not be NULL).
/// \param literal The value of the literal, a known real floating value.
/// \param to An integer type.
/// \return whether the cast is an integer constant expression.
bool ConstValue_floatLiteralFitsInteger(TypeTable *tt, const ConstValue *literal, QualType to);

/// Apply a unary operator. On an unknown operand the result is unknown, of the result type,
/// with CONST_PROBLEM_NOT_EVALUABLE; so for every operation below.
///
/// \param tt The table that made the operand's type (must not be NULL).
/// \param op CONST_OP_NEG (of a floating operand: the sign flipped, a NaN's too, without a
///   problem; of a complex operand both parts', a complex integer's wrapping without a problem),
///   CONST_OP_NOT (an integer operand), CONST_OP_LNOT (the result is an `int`: 1 for a zero of
///   either sign, 0 for a NaN; of a complex operand 1 if both parts are zero), CONST_OP_REAL,
///   CONST_OP_IMAG (of a real operand: the operand, and +0 of its type; of a complex one its
///   part, of the element type) or CONST_OP_CONJ (a complex operand: the imaginary part negated,
///   as CONST_OP_NEG does).
/// \param a The operand: for CONST_OP_NEG and CONST_OP_NOT, of a promoted or complex type.
/// \param out Receives the result (must not be NULL; may be \p a).
/// \param detail Receives what the operation reports (must not be NULL).
/// \return the problem, as in ConstDetail::problem.
ConstProblem ConstValue_unary(
    TypeTable *tt,
    ConstOp op,
    const ConstValue *a,
    ConstValue *out,
    ConstDetail *detail);

/// Apply a binary operator.
///
/// For the arithmetic, bitwise and comparison operators both operands have the same type (the
/// same canonical type; the caller converted them to their common type), and the result has the
/// type of \p a, its sugar kept, except that a comparison gives an `int`. For a shift each
/// operand has a promoted integer type of its own, and the result has the type of \p a. The
/// operands' types are unqualified: the caller drops the qualifiers (the lvalue conversion, C11
/// 6.3.2.1p2) before it promotes, which keeps them on a type it leaves unchanged (see
/// TypeTable_promote()); else a note would name `'const int'` where Clang names `'int'`.
///
/// On floating operands: `+`, `-`, `*` and `/` as ConstFloat_add() and the others do, with
/// CONST_PROBLEM_FLOAT_DIV_BY_ZERO for a division by zero and CONST_PROBLEM_FLOAT_NAN for any
/// other NaN result; a comparison with a NaN operand is false, but for `!=`.
///
/// On complex operands (`+`, `-`, `*`, `/`, `==`, `!=`): `+` and `-` part by part, `==` true if
/// both parts are equal. Complex integers wrap in the element's width without a problem; `*` and
/// `/` are Clang's, `(AC-BD, AD+BC)` and `((AC+BD)/(CC+DD), (BC-AD)/(CC+DD))`, each operation in
/// that width, a division by `0+0i`, or by a sum `CC+DD` that wraps to zero (which crashes Clang
/// 18), with CONST_PROBLEM_DIV_BY_ZERO and no value. Complex floating values report no problem,
/// NaN results and divisions by zero included: `*` and `/` are ConstFloat_complexMul() and
/// ConstFloat_complexDiv().
///
/// Clang keeps a real floating operand of a complex floating operator real: the usual arithmetic
/// conversions convert it to the element type, not to the complex type, and then the forms with
/// one real operand differ from the operation on the real operand made complex. So one operand of
/// these operators, either, may be a real value of the element type of the other, complex
/// floating, operand; the result has the type of the complex operand (`int` for a comparison).
/// `real + complex` and `complex + real` are (A+C, imaginary part of the complex operand),
/// `real - complex` (A-C, -D) and `complex - real` (A-C, B), the imaginary part copied or
/// negated, so `-0.0` and a NaN's sign and signaling bit survive; `real * complex` is (A*C,
/// A*D) and `complex * real` (C*A, C*B), C the real operand, without a recovery; `complex /
/// real` (A/C, B/C); `real / complex` the division of (A, +0); the comparisons compare (A, +0).
/// A real integer operand, and a real operand of a complex integer operator, are converted to
/// the complex type by the caller, as Clang converts them.
///
/// \param tt The table that made the operands' types (must not be NULL).
/// \param op Any operator but CONST_OP_NEG, CONST_OP_NOT, CONST_OP_LNOT, CONST_OP_REAL,
///   CONST_OP_IMAG and CONST_OP_CONJ; of complex operands, CONST_OP_ADD, CONST_OP_SUB,
///   CONST_OP_MUL, CONST_OP_DIV, CONST_OP_EQ and CONST_OP_NE.
/// \param a The left operand.
/// \param b The right operand.
/// \param out Receives the result (must not be NULL; may be \p a or \p b).
/// \param detail Receives what the operation reports (must not be NULL).
/// \return the problem, as in ConstDetail::problem.
ConstProblem ConstValue_binary(
    TypeTable *tt,
    ConstOp op,
    const ConstValue *a,
    const ConstValue *b,
    ConstValue *out,
    ConstDetail *detail);

/// Convert \p v to \p to, as a cast or an implicit conversion does. Between integer types the
/// value keeps its low bits, sign- or zero-extended (implementation-defined for a signed
/// destination, never a problem); to `_Bool` it is `v != 0` (true for a NaN). To a floating
/// type the value is rounded to nearest, ties to even (see ConstFloat_fromInt() and
/// ConstFloat_convert()), without a problem; from a floating type to an integer type other than
/// `_Bool` it is truncated toward zero, and saturated with CONST_PROBLEM_FLOAT_RANGE (see
/// ConstFloat_toInt()). A conversion to a floating type whose format this host cannot fold
/// gives an unknown value with CONST_PROBLEM_NOT_EVALUABLE.
///
/// As Clang converts complex values: a complex value to `_Bool` is true if either part is not
/// zero, to another real type its real part converted; a real value to a complex type is
/// converted to the element type, with an imaginary part of zero (+0); between complex types each
/// part is converted, and of two parts out of an integer element's range the real one is noted.
///
/// \param tt The table that made the types (must not be NULL).
/// \param v The value.
/// \param to The destination, an arithmetic type.
/// \param out Receives the result (must not be NULL; may be \p v).
/// \param detail Receives what the conversion reports (must not be NULL).
/// \return the problem, as in ConstDetail::problem.
ConstProblem ConstValue_convert(
    TypeTable *tt,
    const ConstValue *v,
    QualType to,
    ConstValue *out,
    ConstDetail *detail);

/// Whether \p v is true as a condition, an operand of `&&` or `||`, or the first operand of
/// `?:`: whether it is not zero (a NaN is true); a complex value, whether either part is not
/// zero. An unknown value gives CONST_PROBLEM_NOT_EVALUABLE with a value, as the other operations
/// do, so that ConstEvalState_record() keeps it apart from a failure; the unknown result of the
/// `?:`, `&&` or `||` it decides is made with ConstValue_initUnknown().
///
/// \param v The value.
/// \param result Receives whether \p v is true (must not be NULL); meaningless for an unknown
///   value.
/// \param detail Receives what the test reports (must not be NULL); its type is that of \p v.
/// \return the problem: CONST_PROBLEM_NOT_EVALUABLE for an unknown value, else none.
ConstProblem ConstValue_isTrue(const ConstValue *v, bool *result, ConstDetail *detail);

/// Append \p v to \p out as Clang prints a value in its diagnostics: an integer in decimal, a
/// floating value as ConstFloat_format() does with the digits of Clang's notes (see
/// ConstFloat_noteDigits()). Complex values are not formatted: none of the notes subc gives
/// names one (a debug build asserts).
///
/// \param tt The table that made the type of \p v (must not be NULL).
/// \param v The value, known, real.
/// \param out Receives the text (initialized, must not be NULL).
void ConstValue_format(TypeTable *tt, const ConstValue *v, StringBuffer *out);

/// Append the text of Clang's note for problem \p p to \p out, without the `note: `:
/// `value 2147483648 is outside the range of representable values of type 'int'`,
/// `division by zero`, `negative shift count -1`, `shift count 32 >= width of type 'int' (32
/// bits)`, `left shift of negative value -1`, `signed left shift discards bits`, `value 1.0E+10
/// is outside the range of representable values of type 'int'`, `floating point arithmetic
/// produces a NaN`, and subc's own `cannot compute a value of type 'long double' on this host,
/// whose format for it differs from the target's`.
///
/// \param p A problem other than CONST_PROBLEM_NONE.
/// \param d The detail the operation gave with \p p (must not be NULL); the type of the
///   operation's result in it is quoted as Clang quotes it, typedef sugar and all:
///   `'I' (aka 'int')`.
/// \param out Receives the text (initialized, must not be NULL).
void ConstProblem_formatNote(ConstProblem p, const ConstDetail *d, StringBuffer *out);

/// Append the text of Clang's warning for a left shift that discards bits to \p out, without
/// the `warning: ` and the flag: `signed shift result (0x100000000) requires 34 bits to
/// represent, but 'int' only has 32 bits`, naming the type of the shift (that of its left
/// operand). Clang gives it, on by default, in every context.
///
/// \param d The detail of a CONST_PROBLEM_SHIFT_DISCARDS_BITS (must not be NULL).
/// \param out Receives the text (initialized, must not be NULL).
void ConstProblem_formatShiftOverflowWarning(const ConstDetail *d, StringBuffer *out);

/// Initialize \p s with nothing recorded.
///
/// \param s The state (must not be NULL).
void ConstEvalState_init(ConstEvalState *s);

/// Record what an operation of the expression reported, as ConstEvalState describes: its
/// problem, kept if it keeps a value and nothing was kept before, if it is the first
/// CONST_PROBLEM_NOT_EVALUABLE and no failure was recorded before, or if it has no value and
/// no failure was recorded before; and whether it was undefined behaviour.
///
/// \param s The state (initialized, must not be NULL).
/// \param p The problem the operation returned.
/// \param d The detail it gave (must not be NULL).
void ConstEvalState_record(ConstEvalState *s, ConstProblem p, const ConstDetail *d);

/// Record an operand that is not a constant (an object, a call, an address converted to an
/// integer): a failure without a note. It drops a kept problem that keeps a value or
/// CONST_PROBLEM_NOT_EVALUABLE, unless a failure was recorded before, and nothing is kept after
/// it.
///
/// \param s The state (initialized, must not be NULL).
void ConstEvalState_recordFailure(ConstEvalState *s);

#endif // CONSTVALUE_H
