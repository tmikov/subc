#ifndef EXPR_H
#define EXPR_H

/// \file Expr.h
/// Expr - the typed expression trees of the compiler proper.
///
/// Sema builds every expression the parser meets as a tree of Expr nodes, allocated in one arena:
/// the compilation's if a type, a declaration or an attribute keeps the expression, else one that
/// is given back after the external declaration (see Sema_setArena()). Every node has its kind, its
/// type, its value category, its range in the source and the location of its operator, and its
/// children. C's implicit conversions are nodes of their own (EXPR_IMPLICIT_CAST, with the CastKind
/// of the conversion), so nothing that reads a tree has to redo the conversion rules: the type of a
/// node is the type of its value.
///
/// A node is allocated with the room its kind needs and no more (see Expr_create()), so only the
/// member of Expr::u that belongs to its kind may be touched.
///
/// A tree may hold an error, already reported: EXPR_RECOVERY stands for the expression that has it,
/// and three marks (EXPR_ERROR_MARKS in Expr::flags) say of every node above what depends on it:
/// its type, so that the operators over it are not checked (EXPR_FLAG_UNCHECKED), its value, so
/// that it is no constant and nobody says so (EXPR_FLAG_VALUE_UNKNOWN), or maybe neither
/// (EXPR_FLAG_HAS_ERROR). Whatever reads the value of a tree must ask for the first two first; the
/// third alone changes nothing of the value. An error of which nothing is left makes no node: sema
/// returns NULL (see SemaExpr.h).

#include "BumpAlloc.h"
#include "ConstValue.h"
#include "IdentTable.h"
#include "ParseString.h"
#include "RecordLayout.h"
#include "SourceBuffer.h"
#include "StringBuffer.h"
#include "Type.h"

#include <stdbool.h>
#include <stddef.h>

struct Decl;
struct Init;
struct InitList;
struct ConstCompoundLiteral;

/// The kind of an expression node.
typedef enum ExprKind {
  /// An integer constant (C11 6.4.4.1): Expr::u.intLiteral.
  EXPR_INT_LITERAL,
  /// A floating constant (C11 6.4.4.2): Expr::u.floatLiteral.
  EXPR_FLOAT_LITERAL,
  /// A character constant (C11 6.4.4.4): Expr::u.intLiteral.
  EXPR_CHAR_LITERAL,
  /// A reference to an enumeration constant: Expr::u.enumConst.
  EXPR_ENUM_CONST,
  /// A parenthesized expression, kept: Expr::u.paren.
  EXPR_PAREN,
  /// A unary operator: Expr::u.unary.
  EXPR_UNARY,
  /// A binary operator, the comma included: Expr::u.binary.
  EXPR_BINARY,
  /// The conditional operator: Expr::u.conditional.
  EXPR_CONDITIONAL,
  /// The value of another expression, computed once and used here again: the second operand of GNU
  /// `a ?: b` (Clang's OpaqueValueExpr). Its type is that of the value: Expr::u.opaque.
  EXPR_OPAQUE_VALUE,
  /// A cast written in the source, `(T)e`: Expr::u.cast.
  EXPR_CAST,
  /// A conversion C performs without a cast: Expr::u.cast.
  EXPR_IMPLICIT_CAST,
  /// `sizeof` of a type or of an expression: Expr::u.trait.
  EXPR_SIZEOF,
  /// `_Alignof`, `__alignof` or `__alignof__` of a type or of an expression: Expr::u.trait.
  EXPR_ALIGNOF,
  /// A reference to an object, a function or a parameter: Expr::u.declRef.
  EXPR_DECL_REF,
  /// A reference to an overload set (functions with the `overloadable` attribute), which a call
  /// or a target type must resolve to one of them: Expr::u.declRef, the member of the set the
  /// name finds; NULL for the empty set Clang's recovery makes of an identifier whose typo
  /// correction is a keyword, which nothing resolves.
  EXPR_OVERLOAD_REF,
  /// A string literal, adjacent ones joined (C11 6.4.5): Expr::u.string.
  EXPR_STRING_LITERAL,
  /// A subscript, `a[i]` or `i[a]`: Expr::u.subscript.
  EXPR_SUBSCRIPT,
  /// A function call: Expr::u.call.
  EXPR_CALL,
  /// A member access, `.` or `->`: Expr::u.member.
  EXPR_MEMBER,
  /// An assignment, simple or compound: Expr::u.assign.
  EXPR_ASSIGN,
  /// A generic selection, `_Generic`: Expr::u.generic.
  EXPR_GENERIC,
  /// `__builtin_choose_expr`: Expr::u.choose.
  EXPR_CHOOSE,
  /// `__builtin_offsetof`: Expr::u.offsetOf.
  EXPR_OFFSETOF,
  /// `__builtin_types_compatible_p`: Expr::u.typesCompatible.
  EXPR_TYPES_COMPATIBLE,
  /// `__builtin_va_arg`: Expr::u.vaArg.
  EXPR_VA_ARG,
  /// The predefined identifier `__func__`, or GNU `__FUNCTION__` or `__PRETTY_FUNCTION__`:
  /// Expr::u.predefined.
  EXPR_PREDEFINED,
  /// An argument converted to a parameter of a transparent union type (GNU): the union whose
  /// member the argument initializes, as Clang's compound literal of the union is:
  /// Expr::u.unionArg.
  EXPR_TRANSPARENT_UNION,
  /// A compound literal (C11 6.5.2.5), `(T){...}`, an lvalue: Expr::u.compound.
  EXPR_COMPOUND_LITERAL,
  /// What is left of an expression with an error: its operands (Clang's RecoveryExpr), an lvalue
  /// of the type TY_UNKNOWN: Expr::u.recovery. See Sema_recoveryExpr().
  EXPR_RECOVERY,
} ExprKind;

/// The operator of an EXPR_UNARY or EXPR_BINARY node.
typedef enum ExprOp {
  /// Unary `+`.
  EXPR_OP_PLUS,
  /// Unary `-`.
  EXPR_OP_MINUS,
  /// `~`.
  EXPR_OP_NOT,
  /// `!`.
  EXPR_OP_LNOT,
  /// GNU `__extension__` in an expression: the operand's value, its extensions silenced.
  EXPR_OP_EXTENSION,
  /// Unary `&`.
  EXPR_OP_ADDR,
  /// Unary `*`.
  EXPR_OP_DEREF,
  /// Prefix `++`.
  EXPR_OP_PRE_INC,
  /// Prefix `--`.
  EXPR_OP_PRE_DEC,
  /// Postfix `++`.
  EXPR_OP_POST_INC,
  /// Postfix `--`.
  EXPR_OP_POST_DEC,
  /// `*`.
  EXPR_OP_MUL,
  /// `/`.
  EXPR_OP_DIV,
  /// `%`.
  EXPR_OP_REM,
  /// Binary `+`.
  EXPR_OP_ADD,
  /// Binary `-`.
  EXPR_OP_SUB,
  /// `<<`.
  EXPR_OP_SHL,
  /// `>>`.
  EXPR_OP_SHR,
  /// `<`.
  EXPR_OP_LT,
  /// `>`.
  EXPR_OP_GT,
  /// `<=`.
  EXPR_OP_LE,
  /// `>=`.
  EXPR_OP_GE,
  /// `==`.
  EXPR_OP_EQ,
  /// `!=`.
  EXPR_OP_NE,
  /// Binary `&`.
  EXPR_OP_AND,
  /// `^`.
  EXPR_OP_XOR,
  /// `|`.
  EXPR_OP_OR,
  /// `&&`.
  EXPR_OP_LAND,
  /// `||`.
  EXPR_OP_LOR,
  /// `,`.
  EXPR_OP_COMMA,
  /// `=`.
  EXPR_OP_ASSIGN,
  /// `*=`.
  EXPR_OP_MUL_ASSIGN,
  /// `/=`.
  EXPR_OP_DIV_ASSIGN,
  /// `%=`.
  EXPR_OP_REM_ASSIGN,
  /// `+=`.
  EXPR_OP_ADD_ASSIGN,
  /// `-=`.
  EXPR_OP_SUB_ASSIGN,
  /// `<<=`.
  EXPR_OP_SHL_ASSIGN,
  /// `>>=`.
  EXPR_OP_SHR_ASSIGN,
  /// `&=`.
  EXPR_OP_AND_ASSIGN,
  /// `^=`.
  EXPR_OP_XOR_ASSIGN,
  /// `|=`.
  EXPR_OP_OR_ASSIGN,
} ExprOp;

/// What a cast or an implicit conversion does (C11 6.3), named as Clang names its cast kinds.
typedef enum CastKind {
  /// Nothing: the type is the same apart from qualifiers or typedefs.
  CAST_NOOP,
  /// An integer to another integer type (not `_Bool`).
  CAST_INTEGRAL,
  /// An integer to `_Bool`.
  CAST_INTEGRAL_TO_BOOLEAN,
  /// An integer to a real floating type.
  CAST_INTEGRAL_TO_FLOATING,
  /// A real floating value to an integer type (not `_Bool`).
  CAST_FLOATING_TO_INTEGRAL,
  /// A real floating value to `_Bool`.
  CAST_FLOATING_TO_BOOLEAN,
  /// A real floating value to another real floating type.
  CAST_FLOATING,
  /// The value of an lvalue (C11 6.3.2.1p2), its qualifiers dropped. The value read from an atomic
  /// object keeps the atomic type, which a CAST_ATOMIC_TO_NON_ATOMIC over it drops.
  CAST_LVALUE_TO_RVALUE,
  /// A value of atomic type to the type it holds. Also, for a member access, an atomic structure
  /// or union as an lvalue to an lvalue of the type it holds, and a pointer to one to a pointer
  /// to that type.
  CAST_ATOMIC_TO_NON_ATOMIC,
  /// A value to the atomic version of its type, to be stored in an object of that type.
  CAST_NON_ATOMIC_TO_ATOMIC,
  /// An array to a pointer to its first element (C11 6.3.2.1p3).
  CAST_ARRAY_TO_POINTER_DECAY,
  /// A function designator to a pointer to the function (C11 6.3.2.1p4).
  CAST_FUNCTION_TO_POINTER_DECAY,
  /// A builtin function, which must be called, to a pointer to it for the call.
  CAST_BUILTIN_FN_TO_FN_PTR,
  /// A null pointer constant to a pointer type (C11 6.3.2.3p3).
  CAST_NULL_TO_POINTER,
  /// A pointer to another pointer type, not only adding qualifiers to the pointee.
  CAST_BITCAST,
  /// A pointer to `_Bool`.
  CAST_POINTER_TO_BOOLEAN,
  /// A pointer to an integer type (not `_Bool`).
  CAST_POINTER_TO_INTEGRAL,
  /// An integer that is not a null pointer constant to a pointer type.
  CAST_INTEGRAL_TO_POINTER,
  /// Any value to `void`, discarded.
  CAST_TO_VOID,
  /// A value to a union type that has a member of its type (GNU).
  CAST_TO_UNION,
  /// A real floating value to a complex type: the real part.
  CAST_FLOATING_REAL_TO_COMPLEX,
  /// A complex floating value to a real floating type: its real part.
  CAST_FLOATING_COMPLEX_TO_REAL,
  /// A complex floating value to `_Bool`.
  CAST_FLOATING_COMPLEX_TO_BOOLEAN,
  /// A complex floating value to another complex floating type.
  CAST_FLOATING_COMPLEX,
  /// A complex floating value to a complex integer type.
  CAST_FLOATING_COMPLEX_TO_INTEGRAL_COMPLEX,
  /// An integer to a complex integer type: the real part.
  CAST_INTEGRAL_REAL_TO_COMPLEX,
  /// A complex integer value to an integer type: its real part.
  CAST_INTEGRAL_COMPLEX_TO_REAL,
  /// A complex integer value to `_Bool`.
  CAST_INTEGRAL_COMPLEX_TO_BOOLEAN,
  /// A complex integer value to another complex integer type.
  CAST_INTEGRAL_COMPLEX,
  /// A complex integer value to a complex floating type.
  CAST_INTEGRAL_COMPLEX_TO_FLOATING_COMPLEX,
} CastKind;

/// Bits of Expr::flags: properties of a node that Clang's warnings ask about, computed from its
/// children when it is made, so that no warning walks a tree.
enum {
  /// The value is known to be 0 or 1 (Clang's isKnownToHaveBooleanValue()): `_Bool`, `!`, a
  /// comparison, `&&`, `||`, or `&`, `^`, `|` and `?:` whose operands are, a comma or unary `+`
  /// whose operand is, through parentheses, `__extension__`, what `_Generic` and
  /// `__builtin_choose_expr` select, and implicit conversions.
  EXPR_FLAG_BOOLEAN = 1,
  /// Clang's isUnusedResultAWarning() is false for it: an unused value of the expression draws
  /// no warning (a comma whose right operand is a literal 0, the idiom that hides a value, or an
  /// operator whose operands have such a part).
  EXPR_FLAG_UNUSED_QUIET = 2,
  /// A part of it that is always evaluated never has a constant value, as the evaluation of
  /// constant expressions decides it (an assignment, an increment, a call to a function that is
  /// not a builtin, but for one that Clang computes and subc does not, `__builtin_va_arg`, a read
  /// of an object that is not of a constant type or is volatile, or of a parameter): it is neither
  /// an integer constant expression nor foldable, which the evaluation then need not walk. The
  /// operands of `&&`, `||` and `?:` that the first one selects are not looked at. Also an
  /// expression with EXPR_FLAG_VALUE_UNKNOWN.
  EXPR_FLAG_NEVER_CONSTANT = 4,
  /// It is not an integer constant expression (C11 6.6p6, Clang's CheckICE()), which looks into
  /// every operand but those of `sizeof` and `_Alignof`, the indexes of `__builtin_offsetof`
  /// (one of those is whenever it has a value), the associations or operands not selected and
  /// the operands of a choice by `__builtin_constant_p` (see Sema_isConstantPChoice()): a
  /// part of another type than an integer type (a floating literal cast directly
  /// to an integer type aside), a reference to an object, `&`, `*`, a subscript, a member
  /// access, a conversion other than between integers, or a call to a function that is not a
  /// builtin, but for one that Clang computes and subc does not. It may still fold (GNU folding);
  /// the evaluation of an integer constant expression need not walk it.
  EXPR_FLAG_NOT_ICE = 8,
  /// A quiet evaluation of it as a whole where a constant is required (Sema_foldConstant(),
  /// Sema_evaluateConstant()) failed: it has no value as a constant, which the quiet evaluations
  /// of the trees that hold it then need not compute again. Set by those evaluations, not when the
  /// node is made: a memo, so that folding the operands of each operator of a chain costs linear
  /// time. As a memo it is written through the `const Expr *` that the evaluations take
  /// (rememberFailure() in SemaConstCheck.c): the nodes are the arena's, never in read-only
  /// storage, and the flag changes no meaning of the node. The evaluations for warnings, for which
  /// it may have a value or none where here it has, have flags of their own.
  EXPR_FLAG_FOLD_FAILED = 16,
  /// Its type depends on an error (Clang's type-dependent expression): the operators over it are
  /// not checked (see Expr_isUnchecked()), but for a few that go by the type it shows, which is
  /// what is known of it, TY_UNKNOWN if nothing is. Always with EXPR_FLAG_VALUE_UNKNOWN.
  EXPR_FLAG_UNCHECKED = 32,
  /// Its value depends on an error (Clang's value-dependent expression): it is checked, by its
  /// type, but has no value as a constant, and nothing that needs one is said of it. Always with
  /// EXPR_FLAG_HAS_ERROR.
  EXPR_FLAG_VALUE_UNKNOWN = 64,
  /// It, or a part of it, has an error, maybe one that no value and no type depend on (an
  /// association of `_Generic` not selected). Alone it changes nothing of how the expression is
  /// checked and evaluated.
  EXPR_FLAG_HAS_ERROR = 128,
  /// An evaluation for a warning (Sema_foldForWarning()) found no value in it, no side effect
  /// passed over before it, whatever the warning allows. A memo of those evaluations, as
  /// EXPR_FLAG_FOLD_FAILED is of the others (SemaConst_keep()).
  EXPR_FLAG_NO_WARNED_VALUE = 256,
  /// An evaluation has kept a result of it (see Sema::warnedValues_); the table is asked for no
  /// other node.
  EXPR_FLAG_HAS_KEPT_VALUE = 512,
  /// With EXPR_FLAG_NO_WARNED_VALUE: it has none only because subc does not compute what Clang does
  /// (see NodeResult::notComputed).
  EXPR_FLAG_NOT_COMPUTED = 1024,
  /// It, or a part of it, modifies an object that it names directly: `=`, a compound assignment,
  /// `++` or `--` of an EXPR_DECL_REF, in parentheses perhaps. The part may be one that is never
  /// evaluated. An expression without it needs no Sema_checkSequence().
  EXPR_FLAG_MODIFIES = 2048,
  /// The three marks of an expression with an error.
  EXPR_ERROR_MARKS = EXPR_FLAG_UNCHECKED | EXPR_FLAG_VALUE_UNKNOWN | EXPR_FLAG_HAS_ERROR,
};

/// The value category of an expression (C11 6.3.2.1).
typedef enum ValueCategory {
  /// The value of an expression, not designating an object.
  VALUE_RVALUE,
  /// An lvalue: it designates an object.
  VALUE_LVALUE,
  /// A function designator (C11 6.3.2.1p4): a reference to a function, `*` of a pointer to a
  /// function, under parentheses or chosen by `_Generic` or `__builtin_choose_expr`.
  VALUE_FUNCTION,
} ValueCategory;

/// The predefined identifiers (C11 6.4.2.2 and GNU), names that are not keywords in subc.
typedef enum PredefinedKind {
  /// `__func__`.
  PREDEFINED_FUNC,
  /// `__FUNCTION__`.
  PREDEFINED_FUNCTION,
  /// `__PRETTY_FUNCTION__`.
  PREDEFINED_PRETTY_FUNCTION,
} PredefinedKind;

/// \param kind A predefined identifier.
/// \return its name.
const char *PredefinedKind_name(PredefinedKind kind);

/// An association of a generic selection (C11 6.5.1.1).
typedef struct GenericAssoc {
  /// The type name; a NULL type for `default`.
  QualType type;
  /// The range of the type name, from its type specifier (its qualifiers before it are not part
  /// of it, as of Clang's TypeLoc), or of `default`.
  SMRange typeRange;
  /// The expression, not converted.
  struct Expr *expr;
} GenericAssoc;

/// What a component of `__builtin_offsetof` designates.
typedef enum OffsetOfKind {
  /// A member: OffsetOfComponent::member.
  OFFSETOF_FIELD,
  /// An element of an array: OffsetOfComponent::index.
  OFFSETOF_ARRAY,
} OffsetOfKind;

/// A component of the member designator of `__builtin_offsetof`: a member (the members of
/// anonymous members a name reaches through are components of their own, unnamed), or a
/// subscript.
typedef struct OffsetOfComponent {
  /// What it designates.
  OffsetOfKind kind;
  /// OFFSETOF_FIELD: the structure or union type the member belongs to; a NULL type if it is not
  /// known, for a type name with an error in it.
  QualType record;
  /// OFFSETOF_FIELD: the index of the member in \c record (see RecordType_member()).
  size_t memberIndex;
  /// OFFSETOF_FIELD: the name as written; NULL for an anonymous member reached through.
  const UniqString *name;
  /// OFFSETOF_ARRAY: the index, converted to an integer type as written (promoted).
  struct Expr *index;
  /// The range of the component as written: the name, or the brackets.
  SMRange range;
} OffsetOfComponent;

/// An expression node. Only the member of \c u that belongs to \c kind exists.
typedef struct Expr {
  /// The kind; selects the member of \c u.
  ExprKind kind;
  /// The value category.
  ValueCategory category;
  /// EXPR_FLAG_* bits.
  unsigned short flags;
  /// The type of the value, its typedef sugar kept for diagnostics.
  QualType type;
  /// The range of the whole expression in the source. That of an implicit conversion is the
  /// range of its operand.
  SMRange range;
  /// Where diagnostics about the expression point (Clang's getExprLoc()): the operator of an
  /// operator (the `=` of an assignment, the `++` of a postfix one), the `?` of a conditional,
  /// the `(` of a cast, the keyword of `sizeof` and `_Alignof`, the member name of a member
  /// access, the start of any other node.
  SMLoc loc;
  /// What the kind needs.
  union {
    /// EXPR_INT_LITERAL, EXPR_CHAR_LITERAL.
    struct {
      /// The value, of the literal's type (Expr::type), as ConstValue_int() gives it (see
      /// Expr_constValue()).
      Int128 value;
      /// EXPR_CHAR_LITERAL: the encoding its prefix names (a LiteralEncoding).
      unsigned char encoding;
    } intLiteral;
    /// EXPR_FLOAT_LITERAL.
    struct {
      /// The value, of the literal's type, in the node's arena.
      const ConstValue *value;
    } floatLiteral;
    /// EXPR_ENUM_CONST.
    struct {
      /// The enumeration constant (DECL_ENUM_CONST).
      struct Decl *decl;
      /// Its value when the reference was made, of the type it had then (Expr::type): an
      /// expression keeps them, also after its enumeration is completed (see
      /// Expr_constValue()).
      Int128 value;
    } enumConst;
    /// EXPR_PAREN.
    struct {
      /// The expression between the parentheses.
      struct Expr *sub;
    } paren;
    /// EXPR_UNARY.
    struct {
      /// The operator: from EXPR_OP_PLUS to EXPR_OP_POST_DEC.
      ExprOp op;
      /// The operand, converted as the operator requires: an lvalue, not converted, for `&`,
      /// `++` and `--`.
      struct Expr *operand;
    } unary;
    /// EXPR_BINARY.
    struct {
      /// The operator, from EXPR_OP_MUL to EXPR_OP_COMMA.
      ExprOp op;
      /// The left operand, converted as the operator requires.
      struct Expr *lhs;
      /// The right operand, converted as the operator requires.
      struct Expr *rhs;
    } binary;
    /// EXPR_CONDITIONAL.
    struct {
      /// The condition.
      struct Expr *cond;
      /// The second operand, converted to the result type; for GNU `a ?: b` the conversions are
      /// over an EXPR_OPAQUE_VALUE, the value of \c cond.
      struct Expr *lhs;
      /// The third operand, converted to the result type.
      struct Expr *rhs;
      /// The `:`.
      SMLoc colonLoc;
      /// Whether the second operand is not written: GNU `a ?: b`.
      bool omitted;
    } conditional;
    /// EXPR_OPAQUE_VALUE.
    struct {
      /// The expression whose value it is: the condition of the EXPR_CONDITIONAL it is in. It is
      /// not a child: who walks the tree has met it already.
      struct Expr *source;
    } opaque;
    /// EXPR_CAST and EXPR_IMPLICIT_CAST.
    struct {
      /// What the conversion does.
      CastKind castKind;
      /// The operand.
      struct Expr *operand;
      /// EXPR_CAST: the type name as written. The node's type is that of the value, unqualified:
      /// of an atomic type the type it holds.
      QualType writtenType;
    } cast;
    /// EXPR_SIZEOF and EXPR_ALIGNOF. No field says whether the operand is evaluated where the
    /// operator is; its type does (C11 6.5.3.4p2, 6.7.6.2p5). EXPR_ALIGNOF evaluates none.
    /// EXPR_SIZEOF evaluates one for which QualType_isVariableArray(\c argType) holds: \c argExpr
    /// whole, or what the type name evaluates (see ArrayType_sizeExpr() and Type_typeofOperand()).
    /// It does not evaluate any other expression, not even one of another variably modified type;
    /// of any other type name it is unspecified whether a bound is evaluated (`int (*)[i++]`: not
    /// by Clang).
    struct {
      /// The keyword as written: KW_sizeof, KW__Alignof, KW___alignof or KW___alignof__.
      Keyword spelling;
      /// Whether the operand is a type name rather than an expression.
      bool isType;
      /// The type the operator measures: the type name, or the type of the expression.
      QualType argType;
      /// The operand expression, not converted; NULL for a type name.
      struct Expr *argExpr;
      /// For `_Alignof` of an expression that names an object or a member: the alignment Clang
      /// gives it, that of its declaration (`aligned`, `_Alignas`, `packed`, its place in its
      /// record) rather than of its type; 0 otherwise.
      unsigned declAlign;
    } trait;
    /// EXPR_DECL_REF and EXPR_OVERLOAD_REF.
    struct {
      /// The declaration: a DECL_VAR, DECL_FUNCTION or DECL_PARAM.
      struct Decl *decl;
    } declRef;
    /// EXPR_STRING_LITERAL.
    struct {
      /// The contents, in the node's arena, without the terminating NUL: for
      /// LITERAL_ENCODING_ORDINARY and LITERAL_ENCODING_UTF8 \c length bytes, for the others
      /// \c length code units, each a uint32_t (see CToken::u.string).
      const char *data;
      /// The number of bytes or code units of \c data.
      size_t length;
      /// The encoding.
      LiteralEncoding encoding;
    } string;
    /// EXPR_SUBSCRIPT.
    struct {
      /// The operand written first, converted (decayed, its value taken).
      struct Expr *lhs;
      /// The operand in the brackets, converted.
      struct Expr *rhs;
      /// Whether the pointer is \c rhs (`i[a]`): as in Clang, whenever \c rhs is no integer, so
      /// that after an error (see Expr_isUnchecked()) it may be no pointer either (`bad[bad]`).
      bool swapped;
      /// The `]`.
      SMLoc rbracketLoc;
    } subscript;
    /// EXPR_CALL. The node of an atomic builtin that adds to a pointer or subtracts from it does
    /// not say what its operand counts, which the name of the builtin decides (as in Clang and
    /// GCC): elements for `__c11_atomic_fetch_add` and `__c11_atomic_fetch_sub`, whose operand has
    /// the type `ptrdiff_t` and must be multiplied by the size of what is pointed to; bytes for
    /// the GNU `__atomic_fetch_add`, `__atomic_fetch_sub`, `__atomic_add_fetch` and
    /// `__atomic_sub_fetch`, whose operand is a `ptrdiff_t` as well, and for `__sync_*`, whose
    /// operand has the type of the pointer.
    struct {
      /// The called expression, converted to a pointer to a function.
      struct Expr *callee;
      /// The arguments, each converted as the call requires, in the node's arena; NULL
      /// if there are none.
      struct Expr **args;
      /// The number of arguments.
      unsigned argCount;
    } call;
    /// EXPR_MEMBER.
    struct {
      /// The structure or union, not converted for `.`; for `->`, the pointer to it, converted.
      struct Expr *base;
      /// The structure or union type whose member it is, as its definition completed it; a NULL
      /// type if none is known because of an error (see Sema_uncheckedMember()).
      QualType record;
      union {
        /// The index of the member in \c record (see RecordType_member()).
        size_t memberIndex;
        /// Without a \c record, the name as written.
        const UniqString *name;
      };
      /// Whether it is `->`.
      bool arrow;
      /// Whether it is the access to an anonymous member that a name reaches through, not
      /// written: `s.x` with `x` in an anonymous structure is the access to `x` in the access to
      /// the anonymous member of `s`.
      bool implicit;
    } member;
    /// EXPR_ASSIGN.
    struct {
      /// EXPR_OP_ASSIGN, or a compound assignment from EXPR_OP_MUL_ASSIGN to EXPR_OP_OR_ASSIGN.
      ExprOp op;
      /// The left operand, an lvalue, not converted.
      struct Expr *lhs;
      /// The right operand: of `=`, converted to the type of the left operand; of a compound
      /// assignment, converted as the binary operator converts its right operand.
      struct Expr *rhs;
      /// Of a compound assignment, the type the operation is done in (Clang's computation
      /// result type: the common type of the usual arithmetic conversions, the promoted type of
      /// the left operand of a shift, the pointer type for pointer arithmetic), to which the
      /// value of the left operand is converted, and whose result is converted back to its
      /// type; a NULL type for `=`.
      QualType computeType;
    } assign;
    /// EXPR_GENERIC.
    struct {
      /// The controlling expression, after its lvalue conversion; not evaluated. NULL when it is a
      /// type name (a Clang extension).
      struct Expr *control;
      /// The type matched against the associations: the controlling expression's, or the type
      /// name.
      QualType controlType;
      /// The associations, in order, in the node's arena.
      GenericAssoc *assocs;
      /// The number of associations.
      unsigned assocCount;
      /// The index of the selected association.
      unsigned selected;
    } generic;
    /// EXPR_CHOOSE.
    struct {
      /// The condition, an integer constant expression.
      struct Expr *cond;
      /// The second operand, not converted.
      struct Expr *lhs;
      /// The third operand, not converted.
      struct Expr *rhs;
      /// Whether the condition is not zero: the second operand is chosen.
      bool chooseLhs;
    } choose;
    /// EXPR_OFFSETOF.
    struct {
      /// The structure or union type, as written.
      QualType type;
      /// The components of the member designator, in order, in the node's arena.
      OffsetOfComponent *comps;
      /// The number of components.
      unsigned count;
    } offsetOf;
    /// EXPR_TYPES_COMPATIBLE.
    struct {
      /// The first type name.
      QualType a;
      /// The second type name.
      QualType b;
      /// Whether their unqualified types are compatible: the value, 1 or 0.
      bool value;
    } typesCompatible;
    /// EXPR_VA_ARG.
    struct {
      /// The `va_list` operand.
      struct Expr *list;
    } vaArg;
    /// EXPR_TRANSPARENT_UNION.
    struct {
      /// The argument, converted to the type of the member.
      struct Expr *operand;
      /// The index of the member in the union type (see RecordType_member()).
      size_t memberIndex;
    } unionArg;
    /// EXPR_COMPOUND_LITERAL. The node's type is the type name's, an array of unknown bound
    /// completed by the initializer.
    struct {
      /// The type name as written.
      QualType writtenType;
      /// The initializer as written, for printing.
      const struct InitList *syntax;
      /// The initializer, resolved (see Init.h).
      struct Init *init;
      /// The object it designates, for the constant evaluator (see ConstAddress.h).
      const struct ConstCompoundLiteral *object;
    } compound;
    /// EXPR_PREDEFINED.
    struct {
      /// Which one it is.
      PredefinedKind kind;
      /// The string literal it stands for, of the node's type.
      struct Expr *string;
    } predefined;
    /// EXPR_RECOVERY.
    struct {
      /// The operands as parsed, in the node's arena; NULL if there are none.
      struct Expr **subs;
      /// The number of operands.
      size_t count;
    } recovery;
  } u;
} Expr;

/// \param e An expression, or NULL.
/// \param flag An EXPR_FLAG_* bit.
/// \return whether \p e has \p flag.
static inline bool Expr_hasFlag(const Expr *e, unsigned flag) {
  return e && (e->flags & flag);
}

/// \param e An expression (must not be NULL).
/// \return whether the type of \p e depends on an error: what to ask before any question about
///   its type, which may be TY_UNKNOWN. The operators over it are not checked, but for those that
///   go by the type it shows (see SemaExprInternal.h).
static inline bool Expr_isUnchecked(const Expr *e) {
  return (e->flags & EXPR_FLAG_UNCHECKED) != 0;
}

/// \param e An integer or character literal, or a reference to an enumeration constant (must not
///   be NULL).
/// \return its value, of its type, as ConstValue_int() gives it.
static inline Int128 Expr_intValue(const Expr *e) {
  return e->kind == EXPR_ENUM_CONST ? e->u.enumConst.value : e->u.intLiteral.value;
}

/// The value of a literal or of a reference to an enumeration constant.
///
/// \param e An integer, floating or character literal, or a reference to an enumeration
///   constant (must not be NULL).
/// \param tt The compilation's types (must not be NULL).
/// \param out Receives the value, of the type of \p e (must not be NULL).
void Expr_constValue(const Expr *e, TypeTable *tt, ConstValue *out);

/// \param op A binary operator.
/// \return whether it is a comparison: `<`, `>`, `<=`, `>=`, `==` or `!=`.
static inline bool ExprOp_isComparison(ExprOp op) {
  return op >= EXPR_OP_LT && op <= EXPR_OP_NE;
}

/// \param op A compound assignment operator, from EXPR_OP_MUL_ASSIGN to EXPR_OP_OR_ASSIGN.
/// \return the binary operator it applies: EXPR_OP_MUL for `*=`, ... EXPR_OP_OR for `|=`.
ExprOp ExprOp_compoundBinary(ExprOp op);

/// \param call A call (EXPR_CALL).
/// \return the declaration of what it calls, seen through `*`, `&`, parentheses, implicit
///   conversions and selections (Clang's getCalleeDecl()): a function, or the object, the parameter
///   or the member that has the pointer to it; NULL for any other callee.
const struct Decl *Expr_calleeDecl(const Expr *call);

/// \param e An expression (must not be NULL).
/// \return the declaration of the function a builtin call calls (`__builtin_expect(...)`), whose
///   callee is the builtin function's reference converted to a pointer; NULL for any other
///   expression.
struct Decl *Expr_builtinCallee(const Expr *e);

/// \param e An expression (must not be NULL).
/// \return whether \p e designates a bit-field (Clang's refersToBitField()): what `sizeof`,
///   `_Alignof`, `&` and `typeof` reject. Parentheses, `__extension__`, `_Generic` and
///   `__builtin_choose_expr` designate what is in them; a value computed from a bit-field (`(b.u
///   = 1)`, `(0, b.u)`) and the member of a structure that is a value (`f().u`) designate nothing.
bool Expr_refersToBitField(const Expr *e);

/// The bit-field the value of \p e comes from, whose width decides the integer promotion of the
/// value (Clang's getSourceBitField()): the bit-field \p e designates (see
/// Expr_refersToBitField()) or, looked for in turn, the one an assignment, simple or compound, or
/// a prefix `++` or `--` stores to, or the one of the right operand of `,`. The value of a postfix
/// `++` or `--` and that of `?:` come from no bit-field.
///
/// \param e An expression (must not be NULL).
/// \return the member; NULL if there is none.
const RecordMember *Expr_sourceBitField(const Expr *e);

/// Append \p e to \p out as Clang prints an expression (its StmtPrinter, in the spelling of a
/// type `typeof (e)` and the condition of a failed `_Static_assert`): the implicit conversions
/// left out, every other node as written (parentheses, operators with a space on each side,
/// `sizeof (x)`), its literals in Clang's spelling (`1.`, `1.F`, `1UL`, `'\x00'`, `"\001"`).
/// Iterative: a tree of any depth.
///
/// \param e An expression (must not be NULL).
/// \param tt The types of the compilation (must not be NULL).
/// \param canonicalTypes Whether the types written in it (casts, `sizeof`) are printed
///   canonical (Clang's PrintingPolicy::PrintCanonicalTypes).
/// \param out Receives the text (initialized, must not be NULL).
void Expr_print(const Expr *e, TypeTable *tt, bool canonicalTypes, StringBuffer *out);

/// Spell the bound of a variable length array as Clang spells it in a type (`n + 1` in
/// `int (*)[n + 1]`): its expression (see Expr_print()). A TypeSizeExprPrinter, given to the
/// compilation's types by Sema_init().
///
/// \param sizeExpr The size expression of the array (an Expr, must not be NULL).
/// \param tt The types of the compilation (a TypeTable, must not be NULL).
/// \param out Receives the text (initialized, must not be NULL).
void Expr_printArrayBound(const void *sizeExpr, void *tt, StringBuffer *out);

/// Allocate a node of kind \p kind in \p alloc with the room its member of Expr::u needs, its
/// kind, type, category (VALUE_RVALUE), range and location set. The member of Expr::u is left
/// for the caller to set.
///
/// \param alloc The arena, that of its operands or one given back before it (must not be NULL).
/// \param kind The kind.
/// \param type The type.
/// \param range The range.
/// \param loc The location (see Expr::loc).
/// \return the node, valid as long as \p alloc.
Expr *Expr_create(BumpAlloc *alloc, ExprKind kind, QualType type, SMRange range, SMLoc loc);

/// \param op An operator.
/// \return its spelling: "+", "-", "~", "!", "*", ... ",".
const char *ExprOp_spelling(ExprOp op);

/// \param kind A cast kind.
/// \return its name, as Clang names it: "NoOp", "IntegralCast", "LValueToRValue",
///   "ArrayToPointerDecay", "NullToPointer", "BitCast", "ToVoid", ...
const char *CastKind_name(CastKind kind);

/// Look through the parentheses around \p e.
///
/// \param e An expression (must not be NULL).
/// \return the first node under \p e, \p e included, that is not EXPR_PAREN.
const Expr *Expr_ignoreParens(const Expr *e);

/// \param e An expression (must not be NULL).
/// \return the first node under \p e, \p e included, that is neither a parenthesized expression
///   nor `__extension__`, a `_Generic` or a `__builtin_choose_expr`, which are what they select
///   (Clang's IgnoreParens()).
const Expr *Expr_ignoreParensAndSelections(const Expr *e);

/// \param e An expression (must not be NULL).
/// \return the first node under \p e, \p e included, that is not EXPR_IMPLICIT_CAST.
const Expr *Expr_ignoreImpCasts(const Expr *e);

/// Look through the parentheses and the implicit conversions around \p e, and through nothing else.
/// Clang's IgnoreParenImpCasts() looks through `__extension__` and what `_Generic` and
/// `__builtin_choose_expr` select too: that is Sema_ignoreParenImpCasts().
///
/// \param e An expression (must not be NULL).
/// \return the first node under \p e, \p e included, that is neither EXPR_PAREN nor
///   EXPR_IMPLICIT_CAST.
const Expr *Expr_ignoreParenImpCasts(const Expr *e);

#endif // EXPR_H
