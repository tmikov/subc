#ifndef CONSTVALUEINTERNAL_H
#define CONSTVALUEINTERNAL_H

/// \file ConstValueInternal.h
/// What the files that implement ConstValue.h share: `ConstValue.c` (the integer and real
/// floating values), `ConstComplex.c` (the complex values), `ConstAddress.c` (the addresses) and
/// `ConstFormat.c` (the texts). Nothing else may include it.

#include "ConstValue.h"

/// The width and signedness of an integer type.
typedef struct IntInfo {
  /// The width in bits, 1 to 128.
  unsigned width;
  /// Whether the type is signed.
  bool isSigned;
} IntInfo;

/// \param tt The table that made \p t.
/// \param t An integer type or a complete enumeration type.
/// \return its width and signedness.
IntInfo ConstValue_intInfo(TypeTable *tt, QualType t);

/// \param v A value.
/// \return whether it is complex.
bool ConstValue_isComplex(const ConstValue *v);

/// Set \p out to an integer.
///
/// \param out The value to set.
/// \param tt The table that made \p type.
/// \param type An integer type.
/// \param value The value, wrapped to the type.
void ConstValue_setInt(ConstValue *out, TypeTable *tt, QualType type, Int128 value);

/// Set \p out to the integer result of an operation, and the type in its detail.
///
/// \param out The value to set.
/// \param d The operation's detail.
/// \param tt The table that made \p type.
/// \param type An integer type, the type of the result.
/// \param value The value, wrapped to the type.
void ConstValue_setResult(
    ConstValue *out,
    ConstDetail *d,
    TypeTable *tt,
    QualType type,
    Int128 value);

/// Start the detail of an operation: no problem, a value, not undefined.
///
/// \param d The detail.
void ConstValue_detailInit(ConstDetail *d);

/// Record a problem in \p d.
///
/// \param d The detail.
/// \param p The problem.
/// \param undefined Whether Clang treats it as undefined behaviour.
/// \return \p p.
ConstProblem ConstValue_setProblem(ConstDetail *d, ConstProblem p, bool undefined);

/// Give the unknown result of an operation that depends on a floating type whose format this
/// host lacks.
///
/// \param out Receives the result.
/// \param d The operation's detail.
/// \param tt The table that made \p type.
/// \param type The type of the result.
/// \param cause The floating type whose format this host lacks.
/// \return CONST_PROBLEM_NOT_EVALUABLE.
ConstProblem ConstValue_notEvaluable(
    ConstValue *out,
    ConstDetail *d,
    TypeTable *tt,
    QualType type,
    QualType cause);

/// Convert a known real value to a real type (see ConstValue_convert()).
///
/// \param tt The table that made the types.
/// \param v The value, known, real.
/// \param to The destination, an integer or real floating type.
/// \param out Receives the result (may be \p v).
/// \param detail Receives what the conversion reports, initialized.
/// \return the problem.
ConstProblem ConstValue_convertReal(
    TypeTable *tt,
    const ConstValue *v,
    QualType to,
    ConstValue *out,
    ConstDetail *detail);

/// Set \p out to a part of a known complex value, a real value of the element type.
///
/// \param out The value to set (may be \p v).
/// \param tt The table that made the type of \p v.
/// \param v A known complex value.
/// \param part 0 for the real part, 1 for the imaginary part.
void ConstValue_complexPart(ConstValue *out, TypeTable *tt, const ConstValue *v, unsigned part);

/// \param v A known complex value.
/// \return whether either part is not zero (a NaN is not zero).
bool ConstValue_complexIsTrue(const ConstValue *v);

/// Apply a unary operator to a known complex value, as Clang's complex evaluator does: a
/// complex integer's negation wraps without a problem.
///
/// \param tt The table that made the operand's type.
/// \param op The operator.
/// \param a The operand.
/// \param out Receives the result (may be \p a).
/// \param detail Receives what the operation reports.
/// \return the problem: none.
ConstProblem ConstValue_complexUnary(
    TypeTable *tt,
    ConstOp op,
    const ConstValue *a,
    ConstValue *out,
    ConstDetail *detail);

/// Apply an arithmetic or equality operator to known operands, one complex at least (see
/// ConstValue_binary()).
///
/// \param tt The table that made the operands' types.
/// \param op The operator.
/// \param a The left operand.
/// \param b The right operand.
/// \param out Receives the result (may be \p a or \p b).
/// \param detail Receives what the operation reports.
/// \return the problem.
ConstProblem ConstValue_complexBinary(
    TypeTable *tt,
    ConstOp op,
    const ConstValue *a,
    const ConstValue *b,
    ConstValue *out,
    ConstDetail *detail);

/// Convert a known value to a complex type: each part of a complex value, or a real value with
/// an imaginary part of zero, converted to the element type as Clang's casts do; of two problems
/// the real part's is noted.
///
/// \param tt The table that made the types.
/// \param v The value, known.
/// \param to The destination, a complex type.
/// \param out Receives the result (may be \p v).
/// \param detail Receives what the conversion reports, initialized.
/// \return the problem.
ConstProblem ConstValue_convertToComplex(
    TypeTable *tt,
    const ConstValue *v,
    QualType to,
    ConstValue *out,
    ConstDetail *detail);

/// Append the text of Clang's note for a problem of the operations on addresses (from
/// CONST_PROBLEM_INVALID_CAST on) to \p out (see ConstProblem_formatNote()).
///
/// \param p The problem.
/// \param d The detail the operation gave with \p p.
/// \param out Receives the text.
void ConstAddress_formatProblem(ConstProblem p, const ConstDetail *d, StringBuffer *out);

#endif // CONSTVALUEINTERNAL_H
