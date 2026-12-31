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
///
/// An address (CONST_VALUE_ADDRESS, see ConstAddress.h) is the value of a pointer, of an integer
/// a pointer was converted to (`(long)&g`), or, inside the evaluator, the object an lvalue
/// designates. Its operations (`&` of members and elements, pointer arithmetic, differences,
/// comparisons, conversions) are Clang's, with the problems Clang notes.

#include "BumpAlloc.h"
#include "ConstAddress.h"
#include "ConstFloat.h"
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
  /// An address: ConstValue::u.a. Of a pointer type, a pointer; of an integer type, a pointer
  /// converted to an integer of its width, which only `+`, `-` with an integer, conversions to
  /// integers of the same width and to pointers, and truth tests keep.
  CONST_VALUE_ADDRESS,
} ConstValueKind;

/// A constant value: of an arithmetic type, or an address.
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
    /// CONST_VALUE_ADDRESS: the address.
    ConstAddress a;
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
  /// A conversion between a pointer and an integer, or to another object pointer type, which a
  /// C++ constant expression does not allow: `this conversion is not allowed in a constant
  /// expression`; from `void *` (ConstDetail::castFrom), `cast from 'void *' is not allowed in a
  /// constant expression`, followed by ` in C++ standards before C++2c` when the address
  /// designates a subobject (ConstDetail::castFromValid). The value is kept.
  CONST_PROBLEM_INVALID_CAST,
  /// Pointer arithmetic out of the bounds of the array (or of the object, as an array of one
  /// element): `cannot refer to element 12 of array of 10 elements in a constant expression`
  /// (`of non-array object`); ConstDetail::operand is the element, ConstDetail::arraySize the
  /// bound, ConstDetail::nonArray whether the object is not an array element. The value is
  /// kept, its path unknown.
  CONST_PROBLEM_ARRAY_INDEX,
  /// Pointer arithmetic in an array of unknown bound: `indexing of array without known bound is
  /// not allowed in a constant expression`. The value is kept.
  CONST_PROBLEM_UNSIZED_ARRAY_INDEX,
  /// The decay of an array member of unknown bound (a flexible array member): `array-to-pointer
  /// decay of array member without known bound is not supported`. The value is kept, its path
  /// unknown.
  CONST_PROBLEM_UNSIZED_ARRAY_DECAY,
  /// A member, or pointer arithmetic, of a null pointer: `cannot access field of null pointer`
  /// (ConstDetail::subobjectKind CONST_SUBOBJECT_FIELD), `cannot perform pointer arithmetic on
  /// null pointer` (CONST_SUBOBJECT_ARITHMETIC). The value is kept, its path unknown.
  CONST_PROBLEM_NULL_SUBOBJECT,
  /// A member, or an array's decay, of an address one past an object: `cannot access field of
  /// pointer past the end of object` (ConstDetail::subobjectKind). The value is kept, its path
  /// unknown.
  CONST_PROBLEM_PAST_END_SUBOBJECT,
  /// The difference of two pointers into one object, not into the same array: `subtracted
  /// pointers are not elements of the same array`. The value is kept.
  CONST_PROBLEM_NOT_SAME_ARRAY,
  /// subc's name for Clang's note without a text of its own (its
  /// note_invalid_subexpr_in_const_expr) when a read of a constant object of another type than
  /// an integer type is not a C++ constant expression but folds: the value is kept, and a
  /// diagnostic whose only note it would be goes to its location instead, without it.
  CONST_PROBLEM_READ_CONST,
  /// An ordered comparison of pointers to different objects, or an equality between unrelated
  /// addresses Clang cannot decide: `comparison between '&g' and '&h' has unspecified value`;
  /// ConstDetail::addresses are the operands. No value.
  CONST_PROBLEM_COMPARE_UNSPECIFIED,
  /// An equality between an integer converted to a pointer and the address of an object:
  /// `comparison of numeric address '(int *)4' with pointer '&g' can only be performed at
  /// runtime`; ConstDetail::addresses are the numeric address and the other. No value.
  CONST_PROBLEM_COMPARE_NUMERIC,
  /// An equality between the addresses of different literals, one at least a string literal or
  /// a compound literal: `comparison of addresses of literals has unspecified value`. No value.
  CONST_PROBLEM_COMPARE_LITERALS,
  /// An equality with the address of a weak declaration: `comparison against address of weak
  /// declaration '&w' can only be performed at runtime`; ConstDetail::addresses[0] is the weak
  /// one. No value.
  CONST_PROBLEM_COMPARE_WEAK,
  /// An equality between the start of an object and an address one past another: `comparison
  /// against pointer '&arr[10]' that points past the end of a complete object has unspecified
  /// value`; ConstDetail::addresses[0] is the address past the end. No value.
  CONST_PROBLEM_COMPARE_PAST_END,
  /// An equality between addresses of different objects, one of size zero: `comparison of
  /// pointers '&a' and '&b' to unrelated zero-sized objects`. No value.
  CONST_PROBLEM_COMPARE_ZERO_SIZED,
  /// The difference of pointers to a type of size zero: `subtraction of pointers to type 'struct
  /// E' of zero size` (ConstDetail::type). No value.
  CONST_PROBLEM_SUBTRACT_ZERO_SIZE,
  /// A read through a null pointer: `read of dereferenced null pointer is not allowed in a
  /// constant expression`. No value.
  CONST_PROBLEM_READ_NULL,
  /// A read of a constant object without an initializer: `initializer of 'k' is unknown`, with
  /// the note `declared here` at ConstDetail::decl. No value.
  CONST_PROBLEM_VAR_INIT_UNKNOWN,
  /// A read of a constant object whose initializer is not a constant: `initializer of 'k' is not
  /// a constant expression`, with the note `declared here`. No value.
  CONST_PROBLEM_VAR_INIT_NOT_CONSTANT,
  /// A read of a constant object whose initializer has no value because of an error in it: `read of
  /// variable 'k' of non-integral, non-enumeration type 'const int' is not allowed in a constant
  /// expression` (ConstDetail::type, whatever it is), with the note `declared here`. No value.
  CONST_PROBLEM_VAR_INIT_ERROR,
  /// A read of a weak constant object: `initializer of weak variable 'k' is not considered
  /// constant because it may be different at runtime`, with the note `declared here`. No value.
  CONST_PROBLEM_VAR_INIT_WEAK,
  /// `__builtin_is_aligned` of an address whose alignment is not known to be enough: `cannot
  /// constant evaluate whether run-time alignment is at least 64`; ConstDetail::operand is the
  /// alignment. No value.
  CONST_PROBLEM_ALIGNMENT_COMPUTE,
  /// `__builtin_align_up` or `__builtin_align_down` of such an address: `cannot constant
  /// evaluate the result of adjusting alignment to 64`. No value.
  CONST_PROBLEM_ALIGNMENT_ADJUST,
  /// `__builtin_memcmp` of objects that are not of a one-byte character type: `constant
  /// evaluation of '__builtin_memcmp' between arrays of types 'const int' and 'const int' is not
  /// supported; only arrays of narrow character types can be compared` (the types are
  /// ConstDetail::addressTypes). No value.
  CONST_PROBLEM_MEMCMP_UNSUPPORTED,
  /// A read of an element of the array of a compound literal whose type is not constant
  /// (Clang's GCC rule): `subexpression not valid in a constant expression`, with the note
  /// `declared here` at the literal (ConstDetail::literal). No value.
  CONST_PROBLEM_READ_COMPOUND_LITERAL,
  /// A read of a member of a union that is not the one its initializer initialized: `read of
  /// member 'i' of union with active member 'c' is not allowed in a constant expression`
  /// (ConstDetail::members). No value.
  CONST_PROBLEM_READ_INACTIVE_MEMBER,
} ConstProblem;

/// What CONST_PROBLEM_NULL_SUBOBJECT and CONST_PROBLEM_PAST_END_SUBOBJECT were doing (Clang's
/// CheckSubobjectKind, in the order of its texts).
typedef enum ConstSubobjectKind {
  /// `access field of`.
  CONST_SUBOBJECT_FIELD = 2,
  /// `access array element of`.
  CONST_SUBOBJECT_ARRAY_ELEMENT = 3,
  /// `perform pointer arithmetic on`.
  CONST_SUBOBJECT_ARITHMETIC = 4,
} ConstSubobjectKind;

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
  /// which Clang names. For CONST_PROBLEM_SUBTRACT_ZERO_SIZE, the pointed-to type.
  QualType type;
  /// CONST_PROBLEM_ARRAY_INDEX: the bound of the array.
  uint64_t arraySize;
  /// CONST_PROBLEM_ARRAY_INDEX: whether the object is not an array element.
  bool nonArray;
  /// CONST_PROBLEM_NULL_SUBOBJECT, CONST_PROBLEM_PAST_END_SUBOBJECT: a ConstSubobjectKind.
  unsigned subobjectKind;
  /// CONST_PROBLEM_INVALID_CAST: the type of the operand of a conversion from `void *`; a NULL
  /// type for any other conversion.
  QualType castFrom;
  /// CONST_PROBLEM_INVALID_CAST from `void *`: whether the address designates a subobject.
  bool castFromValid;
  /// The comparisons' problems: the addresses their texts print, as pointers of
  /// \c addressTypes.
  ConstAddress addresses[2];
  /// The types of \c addresses.
  QualType addressTypes[2];
  /// The table the texts of the comparisons' problems print with (must not be NULL for them).
  TypeTable *types;
  /// CONST_PROBLEM_VAR_INIT_UNKNOWN, CONST_PROBLEM_VAR_INIT_NOT_CONSTANT,
  /// CONST_PROBLEM_VAR_INIT_ERROR, CONST_PROBLEM_VAR_INIT_WEAK: the declaration read, whose name
  /// the texts give and where the note `declared here` goes; for CONST_PROBLEM_COMPARE_WEAK, the
  /// weak declaration.
  const struct Decl *decl;
  /// CONST_PROBLEM_READ_COMPOUND_LITERAL: the compound literal, where the note `declared here`
  /// goes.
  const struct Expr *literal;
  /// CONST_PROBLEM_READ_INACTIVE_MEMBER: the names of the member read and of the active member.
  const char *members[2];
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

/// How an expression is evaluated, as far as its value may depend on it (see SemaConst_mode()): a
/// number of these bits. 0 is where a constant is required.
///
/// Clang evaluates the initializer of a compound literal each time the literal is read, as part of
/// what reads it. Here it is evaluated in each mode once, when the literal is made.
typedef enum ConstMode {
  /// Where a constant is required.
  CONST_MODE_REQUIRED = 0,
  /// A `__builtin_constant_p` of what is not constant is not 0 but has no value, unless its operand
  /// may have side effects (Clang's InConstantContext is false).
  CONST_MODE_WARNING = 1,
  /// Side effects are passed over, but not in the operators of integers: in
  /// `__builtin_constant_p(x) ? a : b` (Clang's EM_ConstantFold).
  CONST_MODE_FOLDS = 2,
  /// Side effects are passed over (Clang's EM_IgnoreSideEffects).
  CONST_MODE_IGNORES = 4,
  /// With one of these two: some were passed over before, after which a `__builtin_constant_p` is
  /// never 1.
  CONST_MODE_LATER = 8,
} ConstMode;

/// The number of modes, those that do not occur included.
#define CONST_MODE_COUNT 14

/// What the evaluation of the initializer of a compound literal in one mode gives.
typedef struct ConstInitOutcome {
  /// Whether each expression has a value.
  bool hasValues;
  /// Whether something in it failed, be it passed over.
  bool failed;
  /// Whether something in it is undefined behaviour.
  bool undefined;
  /// Whether it passes over side effects, or some were passed over before it.
  bool sideEffects;
  /// Whether one of them is a value that subc does not compute, and Clang may have.
  bool passedNotComputed;
  /// Without values: whether that is only because subc does not compute what Clang does (see
  /// NodeResult::notComputed).
  bool notComputed;
  /// The mode under which the values are kept (see Init::readings), one with the same ones.
  unsigned char values;
} ConstInitOutcome;

/// What the evaluations of the initializer of a compound literal reported (see
/// ConstCompoundLiteral::problem).
typedef struct ConstInitProblem {
  /// Where a constant is required: the problem of its expressions, or that one is not a constant.
  ConstEvalState state;
  /// Where the problem comes from, or the operand that is not a constant; NULL if Clang says
  /// nothing of that operand.
  SMLoc loc;
  /// Whether a value may depend on a `__builtin_constant_p` (see Evaluation::usesConstantP).
  bool usesConstantP;
  /// What each mode gives, by ConstMode.
  ConstInitOutcome outcomes[CONST_MODE_COUNT];
} ConstInitProblem;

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

/// Initialize \p v as the value of a whole structure, union or array that is a constant (an
/// object of a constant type with a constant initializer, a compound literal), whose members the
/// evaluator does not hold: valid, not computed (see ConstValue_isKnown()), without a cause.
///
/// \param v The value to initialize (must not be NULL).
/// \param tt The table that made \p type (must not be NULL).
/// \param type The structure, union or array type.
void ConstValue_initAggregate(ConstValue *v, TypeTable *tt, QualType type);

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
/// zero; an address, as ConstAddress_isTrue() decides it (the address of a weak declaration has
/// no truth: ConstDetail::hasValue false, without a problem). An unknown value gives
/// CONST_PROBLEM_NOT_EVALUABLE with a value, as the other operations do, so that
/// ConstEvalState_record() keeps it apart from a failure; the unknown result of the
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

// ---------------------------------------------------------------------------------------------
// Addresses (ConstAddress.c)

/// Initialize \p a as the address of an object or a function, with an empty path.
///
/// \param a The address to initialize (must not be NULL).
/// \param decl A declaration of the object or function (must not be NULL); its first declaration
///   is the base.
/// \param type The type of the object or function, as the reference to it has it.
void ConstAddress_initDecl(ConstAddress *a, const struct Decl *decl, QualType type);

/// Initialize \p a as the address of a string literal, with an empty path.
///
/// \param a The address to initialize (must not be NULL).
/// \param literal The string literal (EXPR_STRING_LITERAL) or the predefined identifier
///   (EXPR_PREDEFINED) that stands for one (must not be NULL): the base, an object of its own.
void ConstAddress_initString(ConstAddress *a, const struct Expr *literal);

/// Initialize \p a as the address of the object of a compound literal, with an empty path.
///
/// \param a The address to initialize (must not be NULL).
/// \param literal The object (must not be NULL; it must live as long as the compilation).
void ConstAddress_initCompoundLiteral(ConstAddress *a, const ConstCompoundLiteral *literal);

/// Initialize \p a as the address of a member of something nothing is known of, with an empty path
/// (see CONST_BASE_MEMBER).
///
/// \param a The address to initialize (must not be NULL).
/// \param member The member access (EXPR_MEMBER; must not be NULL).
void ConstAddress_initMember(ConstAddress *a, const struct Expr *member);

/// Initialize \p a as a null pointer to \p pointee (Clang's setNull()).
///
/// \param a The address to initialize (must not be NULL).
/// \param pointee The type pointed to.
void ConstAddress_initNull(ConstAddress *a, QualType pointee);

/// Initialize \p a as an integer converted to a pointer: no base, the value as its offset, its
/// path unknown.
///
/// \param a The address to initialize (must not be NULL).
/// \param value The value, in the width of a pointer.
void ConstAddress_initInteger(ConstAddress *a, uint64_t value);

/// Initialize \p v as an address.
///
/// \param v The value to initialize (must not be NULL).
/// \param type Its type: a pointer type, an integer type of the width of a pointer, or inside
///   the evaluator the type of the object an lvalue designates.
/// \param a The address (must not be NULL).
void ConstValue_initAddress(ConstValue *v, QualType type, const ConstAddress *a);

/// The address of the member \p index of a structure or union \p a designates (Clang's
/// HandleLValueMember()): its offset added and the member added to the path. On a null pointer
/// whose offset is still 0, CONST_PROBLEM_NULL_SUBOBJECT; past the end of an object,
/// CONST_PROBLEM_PAST_END_SUBOBJECT; both make the path unknown. A path already unknown, or
/// that ends in an element of an array of unknown bound, is left as it is.
///
/// \param alloc The arena new entries of the path go to (must not be NULL).
/// \param a The address, changed (must not be NULL).
/// \param record The complete structure or union type.
/// \param index The index of the member (see RecordType_member()); not a bit-field.
/// \param d Receives what the operation reports (must not be NULL).
/// \return the problem, as in ConstDetail::problem.
ConstProblem ConstAddress_member(
    BumpAlloc *alloc,
    ConstAddress *a,
    QualType record,
    size_t index,
    ConstDetail *d);

/// The address of the first element of the array \p a designates (Clang's array-to-pointer
/// decay): its element 0 added to the path, its bound recorded for pointer arithmetic. An array
/// of unknown bound is not checked (CONST_PROBLEM_UNSIZED_ARRAY_DECAY, the path made unknown, if
/// it is not the base itself); past the end of an object, CONST_PROBLEM_PAST_END_SUBOBJECT.
///
/// \param alloc The arena of new entries of the path (must not be NULL).
/// \param a The address, changed (must not be NULL).
/// \param array The array type, of a constant or unknown bound.
/// \param d Receives what the operation reports (must not be NULL).
/// \return the problem.
ConstProblem ConstAddress_decay(BumpAlloc *alloc, ConstAddress *a, QualType array, ConstDetail *d);

/// \p a plus \p count elements of \p size bytes (Clang's adjustOffsetAndIndex()): the offset
/// moves, wrapping at 64 bits, and so does the index of the array element the path ends in (a
/// non-array object counting as an array of one element). Out of the array's bounds (but for
/// one past the last element), CONST_PROBLEM_ARRAY_INDEX and the path unknown; in an array of
/// unknown bound, CONST_PROBLEM_UNSIZED_ARRAY_INDEX; on a null pointer,
/// CONST_PROBLEM_NULL_SUBOBJECT. A count of 0 changes nothing.
///
/// \param alloc The arena of new entries of the path (must not be NULL).
/// \param a The address, changed (must not be NULL).
/// \param count The number of elements, negative to move back.
/// \param size The size of an element in bytes (1 for `void` and functions, as GNU C).
/// \param d Receives what the operation reports (must not be NULL).
/// \return the problem.
ConstProblem
ConstAddress_adjust(BumpAlloc *alloc, ConstAddress *a, Int128 count, uint64_t size, ConstDetail *d);

/// ConstAddress_adjust() without allocating: the new last entry of the path of \p a is written to
/// \p scratch, an entry its caller owns, so that a walk over the elements of an array costs no
/// memory per step. \p scratch may be the last entry of \p a already (its previous step); nothing
/// but \p a may refer to it (entries are otherwise immutable and shared), and \p a must not
/// outlive it.
///
/// \param a The address, changed (must not be NULL).
/// \param count The number of elements, negative to move back.
/// \param size The size of an element in bytes.
/// \param scratch The entry to write (must not be NULL).
/// \param d Receives what the operation reports (must not be NULL).
/// \return the problem.
ConstProblem ConstAddress_step(
    ConstAddress *a,
    Int128 count,
    uint64_t size,
    ConstPathEntry *scratch,
    ConstDetail *d);

/// The difference \p a - \p b of two pointers to elements of \p size bytes, in elements, as
/// Clang computes it: the difference of the offsets divided by the size, truncated toward zero.
/// The pointers must have the same base (the caller checks it with ConstAddress_sameBase());
/// into the same object but not into the same array, CONST_PROBLEM_NOT_SAME_ARRAY, with the
/// value; elements of size 0, CONST_PROBLEM_SUBTRACT_ZERO_SIZE, without one.
///
/// \param tt The table that made the types (must not be NULL).
/// \param a The left pointer (must not be NULL).
/// \param b The right pointer (must not be NULL).
/// \param pointee The type pointed to, for the text of CONST_PROBLEM_SUBTRACT_ZERO_SIZE.
/// \param size Its size in bytes.
/// \param type The type of the result, `ptrdiff_t`.
/// \param out Receives the result, an integer (must not be NULL).
/// \param d Receives what the operation reports (must not be NULL).
/// \return the problem.
ConstProblem ConstAddress_difference(
    TypeTable *tt,
    const ConstAddress *a,
    const ConstAddress *b,
    QualType pointee,
    uint64_t size,
    QualType type,
    ConstValue *out,
    ConstDetail *d);

/// Compare two pointers as Clang's evaluator does (its EvaluateComparisonBinaryOperator()):
/// with the same base, by their offsets, unsigned in the width of a pointer, a relational
/// comparison past the end of the base object failing without a note; with different bases,
/// an equality is false unless Clang cannot decide it (an integer converted to a pointer,
/// different literals, a weak declaration, the start of one object and the end of another, an
/// object of size zero: the problems CONST_PROBLEM_COMPARE_*, without a value), and a relational
/// comparison is CONST_PROBLEM_COMPARE_UNSPECIFIED. A relational comparison of unequal `void *`
/// is not a problem in C.
///
/// \param tt The table that made the types (must not be NULL).
/// \param op A comparison: CONST_OP_LT to CONST_OP_NE.
/// \param a The left operand, an address of a pointer type.
/// \param b The right operand, an address of a pointer type.
/// \param type The type of the result, `int`.
/// \param out Receives the result (must not be NULL).
/// \param d Receives what the operation reports (must not be NULL).
/// \return the problem; CONST_PROBLEM_NONE with ConstDetail::hasValue false for a failure
///   without a note.
ConstProblem ConstAddress_compare(
    TypeTable *tt,
    ConstOp op,
    const ConstValue *a,
    const ConstValue *b,
    QualType type,
    ConstValue *out,
    ConstDetail *d);

/// Whether \p a is true as a condition (Clang's EvalPointerValueAsBool()): an address without a
/// base is true if its value is not zero; one with a base is true, unless the base is a weak
/// declaration, which may be null.
///
/// \param a The address (must not be NULL).
/// \param result Receives whether it is true (must not be NULL).
/// \return whether the truth is known: false for a weak base.
bool ConstAddress_isTrue(const ConstAddress *a, bool *result);

/// Make the path of \p a unknown, as a conversion to another pointer type or to an integer does.
///
/// \param a The address (must not be NULL).
void ConstAddress_invalidate(ConstAddress *a);

/// \param a An address (must not be NULL).
/// \param b Another (must not be NULL).
/// \return whether they have the same base (Clang's HasSameBase()): both none, or the same
///   object, function, string literal occurrence or compound literal.
bool ConstAddress_sameBase(const ConstAddress *a, const ConstAddress *b);

/// \param a An address (must not be NULL).
/// \return whether it may be the value of an address constant (Clang's IsGlobalLValue() and the
///   checks of CheckLValueConstantExpression()): no base, a function, an object with static
///   storage duration that is not thread-local, a string literal, or a compound literal with
///   static storage duration; not of a part of a value (see ConstAddress::isOfValue).
bool ConstAddress_isGlobal(const ConstAddress *a);

/// \param a An address whose path is known (must not be NULL).
/// \return whether it points one past the end of the object or array element it designates
///   (Clang's isOnePastTheEnd()).
bool ConstAddress_isOnePastTheEnd(const ConstAddress *a);

/// \param a An address whose path is known (must not be NULL).
/// \return whether the subobject it designates is at the end of the base, in what the declarations
///   say: each member of its path is the last of its structure, or one of a union, and each element
///   the last of its array, but for the last entry of the path, any element of an array (Clang's
///   isDesignatorAtObjectEnd(), but for the base itself).
bool ConstAddress_isAtEnd(const ConstAddress *a);

/// \param a An address whose path is known (must not be NULL).
/// \return the type of the subobject it designates (Clang's designator getType()).
QualType ConstAddress_subobjectType(const ConstAddress *a);

/// Append \p a to \p out as Clang's notes print a pointer of type \p type (its APValue
/// printPretty()): `0` for a null pointer, `(int *)4` for an integer converted to a pointer,
/// `&arr[3]`, `&s.b[1]`, `&g + 1` past an object, `&"abc"[1]`, and for an unknown path the
/// offset in elements of the type pointed to, `&g + 1`, or in bytes, `(char*)&g + 3`.
///
/// \param tt The table that made the types (must not be NULL).
/// \param a The address (must not be NULL).
/// \param type The pointer type.
/// \param out Receives the text (initialized, must not be NULL).
void ConstAddress_format(TypeTable *tt, const ConstAddress *a, QualType type, StringBuffer *out);

#endif // CONSTVALUE_H
