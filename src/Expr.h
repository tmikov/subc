#ifndef EXPR_H
#define EXPR_H

/// \file Expr.h
/// Expr - the typed expression trees of the compiler proper.
///
/// Sema builds every expression the parser meets as a tree of Expr nodes, allocated in the
/// compilation's arena. Every node has its kind, its type, its value category, its range in the
/// source and the location of its operator, and its children. C's implicit conversions are
/// nodes of their own (EXPR_IMPLICIT_CAST, with the CastKind of the conversion), so nothing that
/// reads a tree has to redo the conversion rules: the type of a node is the type of its value.
///
/// A node is allocated with the room its kind needs and no more (see Expr_create()), so only the
/// member of Expr::u that belongs to its kind may be touched.

#include "BumpAlloc.h"
#include "ConstValue.h"
#include "IdentTable.h"
#include "SourceBuffer.h"
#include "Type.h"

#include <stdbool.h>
#include <stddef.h>

struct Decl;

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
  /// A cast written in the source, `(T)e`: Expr::u.cast.
  EXPR_CAST,
  /// A conversion C performs without a cast: Expr::u.cast.
  EXPR_IMPLICIT_CAST,
  /// `sizeof` of a type or of an expression: Expr::u.trait.
  EXPR_SIZEOF,
  /// `_Alignof`, `__alignof` or `__alignof__` of a type or of an expression: Expr::u.trait.
  EXPR_ALIGNOF,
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
} CastKind;

/// Bits of Expr::flags: properties of a node that Clang's warnings ask about, computed from its
/// children when it is made, so that no warning walks a tree.
enum {
  /// The value is known to be 0 or 1 (Clang's isKnownToHaveBooleanValue()): `_Bool`, `!`, a
  /// comparison, `&&`, `||`, or `&`, `^`, `|` and `?:` whose operands are, a comma or unary `+`
  /// whose operand is, through parentheses and implicit conversions.
  EXPR_FLAG_BOOLEAN = 1,
  /// Clang's isUnusedResultAWarning() is false for it: an unused value of the expression draws
  /// no warning (a comma whose right operand is a literal 0, the idiom that hides a value, or an
  /// operator whose operands have such a part).
  EXPR_FLAG_UNUSED_QUIET = 2,
};

/// The value category of an expression (C11 6.3.2.1).
typedef enum ValueCategory {
  /// The value of an expression, not designating an object.
  VALUE_RVALUE,
  /// An lvalue: it designates an object.
  VALUE_LVALUE,
} ValueCategory;

/// An expression node. Only the member of \c u that belongs to \c kind exists.
typedef struct Expr {
  /// The kind; selects the member of \c u.
  ExprKind kind;
  /// The value category.
  ValueCategory category;
  /// EXPR_FLAG_* bits.
  unsigned char flags;
  /// The type of the value, its typedef sugar kept for diagnostics.
  QualType type;
  /// The range of the whole expression in the source. That of an implicit conversion is the
  /// range of its operand.
  SMRange range;
  /// Where diagnostics about the expression point: the operator of an operator, the `?` of a
  /// conditional, the `(` of a cast, the keyword of `sizeof` and `_Alignof`, the start of any
  /// other node.
  SMLoc loc;
  /// What the kind needs.
  union {
    /// EXPR_INT_LITERAL, EXPR_CHAR_LITERAL.
    struct {
      /// The value, of the literal's type (Expr::type), as ConstValue_int() gives it (see
      /// Expr_constValue()).
      Int128 value;
    } intLiteral;
    /// EXPR_FLOAT_LITERAL.
    struct {
      /// The value, of the literal's type, in the compilation's arena.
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
      /// The operator: EXPR_OP_PLUS, EXPR_OP_MINUS, EXPR_OP_NOT, EXPR_OP_LNOT or
      /// EXPR_OP_EXTENSION.
      ExprOp op;
      /// The operand, converted as the operator requires.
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
      /// The second operand, converted to the result type; NULL for GNU `a ?: b`, whose second
      /// operand is the value of the condition (before the condition's own conversion to a
      /// truth value), converted to the result type.
      struct Expr *lhs;
      /// The third operand, converted to the result type.
      struct Expr *rhs;
      /// The `:`.
      SMLoc colonLoc;
    } conditional;
    /// EXPR_CAST and EXPR_IMPLICIT_CAST.
    struct {
      /// What the conversion does.
      CastKind castKind;
      /// The operand.
      struct Expr *operand;
    } cast;
    /// EXPR_SIZEOF and EXPR_ALIGNOF.
    struct {
      /// The keyword as written: KW_sizeof, KW__Alignof, KW___alignof or KW___alignof__.
      Keyword spelling;
      /// Whether the operand is a type name rather than an expression.
      bool isType;
      /// The type the operator measures: the type name, or the type of the expression.
      QualType argType;
      /// The operand expression, not converted; NULL for a type name.
      struct Expr *argExpr;
    } trait;
  } u;
} Expr;

/// \param e An expression, or NULL.
/// \param flag An EXPR_FLAG_* bit.
/// \return whether \p e has \p flag.
static inline bool Expr_hasFlag(const Expr *e, unsigned flag) {
  return e && (e->flags & flag);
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

/// Allocate a node of kind \p kind in \p alloc with the room its member of Expr::u needs, its
/// kind, type, category (VALUE_RVALUE), range and location set. The member of Expr::u is left
/// for the caller to set.
///
/// \param alloc The compilation's arena (must not be NULL).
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
/// \return its name, as Clang names it: "NoOp", "IntegralCast", "IntegralToBoolean",
///   "IntegralToFloating", "FloatingToIntegral", "FloatingToBoolean", "FloatingCast".
const char *CastKind_name(CastKind kind);

/// Look through the parentheses around \p e.
///
/// \param e An expression (must not be NULL).
/// \return the first node under \p e, \p e included, that is not EXPR_PAREN.
const Expr *Expr_ignoreParens(const Expr *e);

#endif // EXPR_H
