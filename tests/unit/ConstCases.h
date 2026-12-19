#ifndef CONSTCASES_H
#define CONSTCASES_H

/// \file ConstCases.h
/// A reader of the constant cases measured with Clang 18, the format of
/// `tests/consteval/expected.txt` (described in `utils/measure-consteval.py`): each case is an
/// operator on operands of one type, followed by its expectations on the four targets, the
/// value (an integer, the bits of a floating value, or a complex pair of either), or none, the
/// problem Clang notes and whether it treats the operation as undefined behaviour.
///
/// The reader parses every case, integer, floating and complex; it checks the text of each
/// operand and value, the names of the types, operators, targets and problems, and that every
/// case has exactly one expectation for each target. It counts the `case` lines of the text
/// independently of the parse, so that a case the parser skipped shows up as a difference.

#include "ConstValue.h"
#include "Int128.h"
#include "StringBuffer.h"
#include "Type.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/// The number of targets the cases are measured on.
#define CONST_CASE_TARGET_COUNT 4

/// The names of the targets, in the order of ConstCase::expect.
extern const char *const kConstCaseTargets[CONST_CASE_TARGET_COUNT];

/// A type of the case format: a built-in arithmetic type.
typedef struct ConstCaseType {
  /// The kind of the type; for a complex type, the kind of its element type.
  TypeKind kind;
  /// Whether the type is complex.
  bool complex;
} ConstCaseType;

/// What a floating operand is.
typedef enum ConstCaseFloatKind {
  /// A number written as a hexadecimal literal: significand * 2^exponent.
  CONST_CASE_FLOAT_NUMBER,
  /// `inf`.
  CONST_CASE_FLOAT_INF,
  /// `nan` or `nan:0xPAYLOAD`: a quiet NaN.
  CONST_CASE_FLOAT_NAN,
  /// `max`: the largest finite value of the type on the target.
  CONST_CASE_FLOAT_MAX,
  /// `min`: the smallest normal value of the type on the target.
  CONST_CASE_FLOAT_MIN,
  /// `true_min`: the smallest subnormal value of the type on the target.
  CONST_CASE_FLOAT_TRUE_MIN,
} ConstCaseFloatKind;

/// A real part or a real operand.
typedef struct ConstCaseScalar {
  /// Whether it is floating (else an integer).
  bool isFloat;
  /// An integer: its value.
  Int128 i;
  /// A floating operand: what it is.
  ConstCaseFloatKind floatKind;
  /// A floating operand: its sign (`-` written before it).
  bool negative;
  /// CONST_CASE_FLOAT_NUMBER: the significand, without trailing zero bits; 0 for a zero.
  Int128 significand;
  /// CONST_CASE_FLOAT_NUMBER: the power of two of the significand's least significant bit.
  int32_t exponent;
  /// CONST_CASE_FLOAT_NAN: the payload; 0 for `nan`.
  uint64_t payload;
} ConstCaseScalar;

/// An operand.
typedef struct ConstCaseOperand {
  /// Its type: the case's type, the type written before the count of a shift, or the real type
  /// written before a real operand of a complex floating operator (the element type of the
  /// case's type).
  ConstCaseType type;
  /// Whether it is a complex value (re, im).
  bool complex;
  /// The value, or for a complex value the real and the imaginary part.
  ConstCaseScalar part[2];
} ConstCaseOperand;

/// A part of an expected value.
typedef struct ConstCaseValuePart {
  /// Whether it is the bits of a floating value (`f:HEX`), else an integer.
  bool isFloat;
  /// An integer's value, or a floating value's bits.
  Int128 bits;
} ConstCaseValuePart;

/// What Clang gives for a case on one target.
typedef struct ConstCaseExpect {
  /// Whether the case has an expectation for the target.
  bool present;
  /// Whether there is a value (else `novalue`).
  bool hasValue;
  /// Whether the value is complex.
  bool complex;
  /// The value, or the real and the imaginary part of a complex one.
  ConstCaseValuePart part[2];
  /// The name of the problem (`overflow`, `float-nan`, ...), one of the known names; NULL for
  /// none.
  const char *problem;
  /// Whether Clang treats the operation as undefined behaviour (`ub`).
  bool undefined;
} ConstCaseExpect;

/// A case.
typedef struct ConstCase {
  /// The name, NUL-terminated; it points into the ConstCaseFile's copy of the text.
  const char *name;
  /// The line of the `case` line, from 1.
  unsigned line;
  /// The type of the operands.
  ConstCaseType type;
  /// Whether the operator is a conversion to \c convTo (else \c op).
  bool isConv;
  /// The operator, unless \c isConv.
  ConstOp op;
  /// The destination of a conversion.
  ConstCaseType convTo;
  /// The type of the result: `int` for a comparison and `!`, the element type for
  /// `__real__` and `__imag__`, \c convTo for a conversion, else \c type.
  ConstCaseType result;
  /// The number of operands, 1 or 2.
  unsigned operandCount;
  /// The operands.
  ConstCaseOperand operands[2];
  /// The expectations, one per target, in the order of kConstCaseTargets.
  ConstCaseExpect expect[CONST_CASE_TARGET_COUNT];
} ConstCase;

/// The cases of a text.
typedef struct ConstCaseFile {
  /// The cases, in the order of the text.
  ConstCase *cases;
  /// The number of cases.
  size_t count;
  /// The number of lines of the text that start with `case`, counted without parsing them.
  size_t caseLines;
  /// The number of lines of the text that start with `expect`, counted without parsing them.
  size_t expectLines;
  /// The number of errors: malformed lines, and cases without an expectation for a target.
  unsigned errorCount;
  /// One line per error, with its line number.
  StringBuffer errors;
  /// The allocated length of \c cases.
  size_t capacity_;
  /// A copy of the text, where the names of the cases are.
  char *text_;
} ConstCaseFile;

/// Initialize an empty file.
///
/// \param f The file (must not be NULL).
void ConstCaseFile_init(ConstCaseFile *f);

/// Free a file.
///
/// \param f The file (must not be NULL).
void ConstCaseFile_done(ConstCaseFile *f);

/// Parse the cases of \p text into \p f, which must be empty.
///
/// \param f The file (initialized, must not be NULL).
/// \param text The text, NUL-terminated (must not be NULL).
/// \return whether there was no error, and every `case` and `expect` line was parsed.
bool ConstCaseFile_parse(ConstCaseFile *f, const char *text);

/// Read the whole file \p path.
///
/// \param path The path (must not be NULL).
/// \param out Receives the contents (initialized, must not be NULL).
/// \return false if the file cannot be read.
bool ConstCaseFile_readFile(const char *path, StringBuffer *out);

/// Parse an integer written in decimal, with an optional `-`.
///
/// \param begin The first character.
/// \param end Past the last character.
/// \param out Receives the value, modulo 2^128 (must not be NULL).
/// \return false if the text is not a decimal integer or its magnitude is 2^128 or more.
bool ConstCase_parseInteger(const char *begin, const char *end, Int128 *out);

/// \param tt A table (must not be NULL).
/// \param t A type of the case format.
/// \return the built-in type it names in \p tt.
QualType ConstCaseType_get(TypeTable *tt, ConstCaseType t);

/// \param t A type of the case format.
/// \return whether it is a real integer type.
bool ConstCaseType_isInteger(ConstCaseType t);

/// The value of a floating operand in a format: a number rounded to nearest, ties to even (a
/// long double literal, exact in x87's format, is rounded on a target whose long double is
/// binary64, as Clang reads it); `max`, `min` and `true_min` the format's limits; a NaN quiet
/// with its payload.
///
/// \param s A floating operand.
/// \param format The format of its type on the target.
/// \param out Receives the value (must not be NULL).
void ConstCaseScalar_toFloat(const ConstCaseScalar *s, TargetFloatFormat format, ConstFloat *out);

#endif // CONSTCASES_H
