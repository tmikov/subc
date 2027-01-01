#ifndef CONSTADDRESS_H
#define CONSTADDRESS_H

/// \file ConstAddress.h
/// The address constants of the constant evaluator: what a pointer constant, an integer made of
/// one (`(long)&g + 1`) or an lvalue designates, as Clang 18's evaluator represents it (its
/// LValue): a base, the complete object or function the address is relative to, a byte offset
/// from it, and the path of members and array elements that leads from the base to the
/// subobject designated (Clang's SubobjectDesignator), which decides what pointer arithmetic,
/// comparisons and reads may do and how Clang's notes print the address.
///
/// The operations on addresses, which report Clang's problems in a ConstDetail, are declared in
/// ConstValue.h (where a ConstValue of kind CONST_VALUE_ADDRESS holds an address) and implemented
/// in `ConstAddress.c`.

#include "Int128.h"
#include "SourceBuffer.h"
#include "Type.h"

#include <stdbool.h>
#include <stdint.h>

struct Decl;
struct Expr;

/// What the base of an address is.
typedef enum ConstBaseKind {
  /// None: a null pointer, or an integer converted to a pointer; ConstAddress::offset is the
  /// value.
  CONST_BASE_NONE,
  /// An object or a function: ConstAddress::base.decl.
  CONST_BASE_DECL,
  /// A string literal, or the string a predefined identifier (`__func__`) stands for:
  /// ConstAddress::base.string. Each occurrence is an object of its own.
  CONST_BASE_STRING,
  /// The object of a compound literal: ConstAddress::base.literal.
  CONST_BASE_COMPOUND_LITERAL,
  /// A member of an object nothing is known of (`p->a`): ConstAddress::base.member. Only within the
  /// first argument of `__builtin_object_size`, which asks for the size of the member; the address
  /// is no constant.
  CONST_BASE_MEMBER,
} ConstBaseKind;

/// The object of a compound literal (C11 6.5.2.5), as an address designates it. Each occurrence of
/// a compound literal in the source is one object, whatever the number of evaluations of its
/// expression, so the identity of the object is the identity of the expression. Its storage
/// duration is static outside a function body (C11 6.5.2.5p5) and automatic within one; only a
/// static one has an address constant. Allocated by whoever makes the compound literal, in the
/// arena of its expression.
typedef struct ConstCompoundLiteral {
  /// The compound literal expression: the identity of the object.
  const struct Expr *expr;
  /// The type of the object (for an array of unknown bound, completed by its initializer).
  QualType type;
  /// Whether its storage duration is static: it is outside a function body.
  bool isStatic;
  /// The declaration it belongs to: the object whose initializer it is part of (its storage is
  /// emitted with that object's) or, for an automatic one, the function whose body holds it;
  /// NULL where there is none (an array bound, the operand of `sizeof`).
  const struct Decl *owner;
  /// The start of the first update in its initializer, in the order of the initializer (an
  /// expression of a whole aggregate that designators then change, `.s = cs, .s.b = 7`), where
  /// a read of the object fails without a note (Clang's evaluator does not take a
  /// DesignatedInitUpdateExpr); NULL if there is none.
  SMLoc updateLoc;
  /// What the evaluation of its initializer reported, which a read of the object reports (Clang's
  /// evaluator evaluates the whole initializer), and whether it has values in each mode; NULL if
  /// there is nothing and the values are the same in all. The initializer of a static one is
  /// constant: only its values in the other modes may differ.
  const struct ConstInitProblem *problem;
} ConstCompoundLiteral;

/// An entry of the path of an address, from its base to the subobject it designates: a member of
/// a structure or union, or an element of an array. Entries are immutable and shared: each refers
/// to the entry before it, and an operation that changes a path makes new entries (in the arena
/// given to it) on the unchanged part of the old one; but for the last entry of an address a walk
/// over an array moves in place, in an entry the walk owns (ConstAddress_step()).
typedef struct ConstPathEntry {
  /// The entry before this one; NULL for the first.
  const struct ConstPathEntry *parent;
  /// For a member, the structure or union type it belongs to; a NULL type for an array element.
  QualType record;
  /// The index of the member in \c record (see RecordType_member()), or of the element.
  uint64_t index;
  /// The number of entries up to this one, this one included.
  uint32_t length;
} ConstPathEntry;

/// An address constant (Clang's LValue).
///
/// A copy of it shares the entries of its path, and what its base points to: an address that is
/// kept (the value of a constant object, Init::source) was made with the arena of what keeps it,
/// and one read from it refers only to what lives as long. Sema has no other (see Sema_setArena()):
/// the constant objects an evaluation reads have their initializers in the compilation's arena.
typedef struct ConstAddress {
  /// What the base is; selects the member of \c base.
  ConstBaseKind baseKind;
  /// The base: its first declaration for an object or a function (the identity of the entity),
  /// the string literal node (EXPR_STRING_LITERAL), the compound literal's object, or the member
  /// access.
  union {
    /// CONST_BASE_DECL: the first declaration of the object or function.
    const struct Decl *decl;
    /// CONST_BASE_STRING: the string literal.
    const struct Expr *string;
    /// CONST_BASE_COMPOUND_LITERAL: the object.
    const ConstCompoundLiteral *literal;
    /// CONST_BASE_MEMBER: the member access (EXPR_MEMBER).
    const struct Expr *member;
  } base;
  /// The type of the base object: of a declaration, the type of the declaration the reference
  /// named (complete if any declaration completed it); of a string literal, its array type; of
  /// a compound literal, its object's type; of a member access, its type. A NULL type for
  /// CONST_BASE_NONE.
  QualType baseType;
  /// The offset in bytes from the base, wrapping at 64 bits as Clang's does; for
  /// CONST_BASE_NONE the value of the pointer.
  uint64_t offset;
  /// Whether it is a null pointer (Clang's IsNullPtr): a null pointer constant converted, until
  /// a non-zero offset is added to it.
  bool isNull;
  /// Whether the path is unknown (Clang's invalid designator): after a conversion to another
  /// pointer type or to an integer, or pointer arithmetic out of the bounds of the array, or
  /// for CONST_BASE_NONE from an integer. A read through it fails; the offset still counts.
  bool invalid;
  /// For a path that designates an object that is not an array element: whether the address is
  /// one past it (`&g + 1`).
  bool onePastTheEnd;
  /// Whether the first entry of the path is an element of an array of unknown bound (`extern
  /// int a[];`), whose bounds are not checked.
  bool firstEntryIsUnsizedArray;
  /// Whether it is of an element of an array that is a member of a value, not of an object (`s->b`,
  /// taken as `s.b`, has it): what is read through it is the object's, but it is no constant.
  bool isOfValue;
  /// For a value of a structure, union or array type, which is the address of the object it was
  /// read from, and what is in it: 1 and the mode in which it was read (ConstMode). What is in it
  /// is read as it was then, whatever has been passed over since. 0 for any other address.
  unsigned char readMode;
  /// Whether the subobject the path designates is an array element. (Every entry of a path in C
  /// designates a most derived object, as Clang calls it: C has no base classes.)
  bool mostDerivedIsArrayElement;
  /// The bound of the array of the subobject designated, when it is an array element.
  uint64_t mostDerivedArraySize;
  /// The type of the subobject designated: the base's type for an empty path.
  QualType mostDerivedType;
  /// The last entry of the path; NULL for an empty one (the base itself) and an unknown one.
  const ConstPathEntry *path;
} ConstAddress;

#endif // CONSTADDRESS_H
