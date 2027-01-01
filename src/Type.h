#ifndef TYPE_H
#define TYPE_H

/// \file Type.h
/// The types of C11 and of the extensions subc accepts, with their sizes and alignments on a
/// target.
///
/// A TypeTable belongs to one compilation. It owns unique Type objects in an arena: every
/// distinct type structure exists once, so asking twice for "pointer to const int" gives the
/// same object. Structures, unions and enumerations are the exception: each is unique by
/// identity, not by structure. A variable length array is never shared either: each one holds
/// its own size expression.
///
/// A QualType is a type with its qualifiers, passed by value and accessed only through the
/// functions below. A typedef is sugar: a named alias over its underlying type, kept so that
/// diagnostics can name `size_t`; so is `__typeof__` of a type name, and the parameter types of
/// a function type as they are written (see TypeTable_function()). The canonical form of a QualType
/// removes that sugar, except what changes layout: a typedef with an `aligned` attribute has as
/// canonical type a TY_ALIGNED type over its underlying type, which keeps the alignment through
/// arrays, pointees, atomic types, qualifiers and members. Two QualTypes are the same type if their
/// canonical forms are equal, that alignment aside (see QualType_isSame()).
///
/// A qualifier on an array type belongs to its element type (C11 6.7.3p9): QualType_withQuals()
/// and QualType_canonical() move it there.
///
/// Types stay valid as long as the arena given to TypeTable_init(). The table itself must stay
/// where TypeTable_init() put it, neither moved nor copied: array and aligned types hold its
/// address. A function given a qualified array type (or an array type and qualifiers) may make
/// the array type of the qualified element with the table that made the array, so that table
/// must still be alive, and queries that look read-only (QualType_withQuals(),
/// QualType_canonical(), ArrayType_element(), ...) may allocate in its arena. The UniqString
/// names given to TypeTable_typedef(), TypeTable_newRecord(), TypeTable_newEnum() and in a
/// RecordMember (see RecordLayout.h) are kept by pointer: they must outlive the types.

#include "BumpAlloc.h"
#include "StringBuffer.h"
#include "StringTable.h"
#include "Target.h"
#include "UintptrVoidTable.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/// The kind of a type. The integer kinds are in rank order.
typedef enum TypeKind {
  /// void.
  TY_VOID,
  /// _Bool.
  TY_BOOL,
  /// char, a type of its own whether signed or not (Target::charSigned).
  TY_CHAR,
  /// signed char.
  TY_SCHAR,
  /// unsigned char.
  TY_UCHAR,
  /// short.
  TY_SHORT,
  /// unsigned short.
  TY_USHORT,
  /// int.
  TY_INT,
  /// unsigned int.
  TY_UINT,
  /// long.
  TY_LONG,
  /// unsigned long.
  TY_ULONG,
  /// long long.
  TY_LLONG,
  /// unsigned long long.
  TY_ULLONG,
  /// __int128.
  TY_INT128,
  /// unsigned __int128.
  TY_UINT128,
  /// _Float16, IEEE 754 binary16 on every target; the real floating kinds are in rank order.
  TY_FLOAT16,
  /// float.
  TY_FLOAT,
  /// double.
  TY_DOUBLE,
  /// long double.
  TY_LDOUBLE,
  /// _Complex of a real floating type, or (GNU) of an integer type.
  TY_COMPLEX,
  /// A pointer.
  TY_POINTER,
  /// An Apple block pointer (`R (^)(P)`): a handle to a block of a function type, with the size
  /// and alignment of a data pointer.
  TY_BLOCK_POINTER,
  /// An array, of any bound (ArrayBound).
  TY_ARRAY,
  /// A function, prototyped or not.
  TY_FUNCTION,
  /// A structure.
  TY_STRUCT,
  /// A union.
  TY_UNION,
  /// An enumeration.
  TY_ENUM,
  /// An atomic type, `_Atomic(T)`.
  TY_ATOMIC,
  /// Canonical: a type with the alignment an `aligned` attribute on a typedef gave it.
  TY_ALIGNED,
  /// The type of an expression whose error leaves none (Clang's `<dependent type>`): not
  /// complete, without a size, compatible with itself alone. No diagnostic prints it and no
  /// declaration has it.
  TY_UNKNOWN,
  /// Sugar: a named alias.
  TY_TYPEDEF,
  /// Sugar: `__typeof__` of a type name, which Clang spells `typeof(T)`.
  TY_TYPEOF,
} TypeKind;

/// The qualifier bits of a QualType.
enum {
  /// const.
  QUAL_CONST = 1,
  /// volatile.
  QUAL_VOLATILE = 2,
  /// restrict.
  QUAL_RESTRICT = 4,
};

struct Type;
struct Decl;
struct Expr;

/// A type with its qualifiers, passed by value. Accessed only through the functions below.
typedef struct QualType {
  /// The type, sugar included.
  const struct Type *type;
  /// The qualifiers written on it (QUAL_*), beside those a typedef in \c type may carry.
  unsigned quals;
} QualType;

/// The bound of an array type.
typedef enum ArrayBound {
  /// T[N].
  ARRAY_BOUND_CONSTANT,
  /// T[]: incomplete.
  ARRAY_BOUND_UNKNOWN,
  /// T[*]: a variable length array of unspecified size, in prototype scope only.
  ARRAY_BOUND_STAR,
  /// T[e], e not an integer constant expression: a variable length array.
  ARRAY_BOUND_VARIABLE,
  /// T[e], e not an integer constant expression for subc, which may be one for Clang: it has a part
  /// that subc does not compute, such as the `strlen()` of a literal. Everywhere a variable length
  /// array, but that it may have a constant size for Clang: no warning goes by its size being known
  /// only when the program runs (see QualType_isSizeNotComputed()).
  ARRAY_BOUND_NOT_COMPUTED,
  /// T[e], e an expression whose value an error leaves unknown; or T[], of an object whose
  /// initializer list would give the bound but for an error in it, without a size expression. The
  /// type stands for any array in what is checked after the error, and a declaration that has it
  /// is one with an error of its own (see QualType_hasError()). It is complete, but has no
  /// constant size.
  ARRAY_BOUND_ERROR,
} ArrayBound;

/// The largest alignment in bytes an attribute may give (`aligned(N)`, `_Alignas(N)`, on a
/// record, a member, a typedef, an enumeration or an object): 2^28. Layout holds alignments in
/// bits in an `unsigned`. GCC 13 rejects more (`requested alignment '536870912' exceeds object
/// file maximum 268435456`); Clang 18 accepts 2^29 without honouring it. Sema caps the values
/// it gives the table; the table asserts it.
#define TYPE_MAX_ALIGN (1u << 28)

/// The value of an enumeration constant: 128 bits in two's complement, and whether its type
/// is unsigned (the value of a signed type is negative if bit 127 is set).
typedef struct EnumValue {
  /// The low 64 bits.
  uint64_t lo;
  /// The high 64 bits.
  uint64_t hi;
  /// Whether the type of the value is unsigned.
  bool isUnsigned;
  /// Whether the value is Clang's wrap, at 64 bits, of an implicit increment past the largest
  /// type (`incremented enumerator value ... is not representable`): GCC's value is 2^64 more.
  bool wrapped;
} EnumValue;

/// Append the size expression of a variable length array to \p out, as Clang prints it in the
/// spelling of a type (`n + 1` in `int (*)[n + 1]`).
///
/// \param sizeExpr The size expression given to TypeTable_array() (never NULL).
/// \param ctx The context given to TypeTable_setSizeExprPrinter().
/// \param out Receives the text (initialized, never NULL).
typedef void (*TypeSizeExprPrinter)(const void *sizeExpr, void *ctx, StringBuffer *out);

/// The types of one compilation. All fields are private.
typedef struct TypeTable {
  /// The target whose sizes and alignments the types have.
  const Target *target_;
  /// The compilation's identifiers, where the names of the built-in records' members are.
  StringTable *strings_;
  /// Holds the types; owned by the caller.
  BumpAlloc *alloc_;
  /// The hash of a type's structure -> the last type made with that hash, whose
  /// Type::hashNext leads to the others: the unique types other than the built-in ones, the
  /// complex ones, records and enumerations.
  UintptrVoidTable unique_;
  /// The built-in types, indexed by kind, TY_VOID to TY_LDOUBLE.
  const struct Type *builtin_[TY_LDOUBLE + 1];
  /// The complex types made so far, indexed by the kind of their element; NULL for none yet.
  const struct Type *complex_[TY_LDOUBLE + 1];
  /// The type of kind TY_UNKNOWN.
  const struct Type *unknown_;
  /// The typedef __builtin_va_list; its type is NULL until it is first asked for.
  QualType vaList_;
  /// The typedefs __int128_t and __uint128_t; NULL types until first asked for.
  QualType int128T_, uint128T_;
  /// For tests: whether every structure hash is the same key of \c unique_ (see
  /// TypeTable_setDegenerateHash()).
  bool degenerateHash_;
  /// Spells the bound of a variable length array (see TypeTable_setSizeExprPrinter()), or NULL.
  TypeSizeExprPrinter sizeExprPrinter_;
  /// The context given to \c sizeExprPrinter_.
  void *sizeExprPrinterCtx_;
} TypeTable;

/// Initialize a table with the built-in types of \p target.
///
/// \param tt The table to initialize (must not be NULL).
/// \param target The target (must not be NULL); it must outlive the table.
/// \param alloc Holds the types (must not be NULL); it must outlive the types.
/// \param strings The compilation's identifiers (must not be NULL), where the table puts the
///   names of the members of the built-in records (see TypeTable_vaList()); it must outlive the
///   table.
void TypeTable_init(TypeTable *tt, const Target *target, BumpAlloc *alloc, StringTable *strings);

/// Free the table's own memory. The types stay valid as long as the arena, but no function may
/// make a type with the table any more.
///
/// \param tt The table (must not be NULL).
void TypeTable_done(TypeTable *tt);

/// \param tt The table (must not be NULL).
/// \return the target of the table.
const Target *TypeTable_target(const TypeTable *tt);

/// Give the table what spells the size expressions of its variable length arrays, which it holds
/// as opaque pointers (see TypeTable_array()), so that QualType_print() spells their bounds as
/// Clang does. Without it a variable bound is spelled `*`.
///
/// \param tt The table (must not be NULL).
/// \param printer Appends the text of a size expression, or NULL for none.
/// \param ctx Given to \p printer.
void TypeTable_setSizeExprPrinter(TypeTable *tt, TypeSizeExprPrinter printer, void *ctx);

/// \param tt The table (must not be NULL).
/// \param kind A kind from TY_VOID to TY_LDOUBLE.
/// \return the built-in type of that kind, unqualified.
QualType TypeTable_builtin(TypeTable *tt, TypeKind kind);

/// \param tt The table (must not be NULL).
/// \return the table's one type of kind TY_UNKNOWN.
QualType TypeTable_unknown(TypeTable *tt);

/// \param tt The table (must not be NULL).
/// \param elementKind A real floating kind, or (GNU) an integer kind other than TY_BOOL.
/// \return the complex type of that element type, unqualified.
QualType TypeTable_complex(TypeTable *tt, TypeKind elementKind);

/// \param tt The table (must not be NULL).
/// \param pointee The type pointed to; its sugar and qualifiers are kept.
/// \return the pointer type, unqualified.
QualType TypeTable_pointer(TypeTable *tt, QualType pointee);

/// \param tt The table (must not be NULL).
/// \param pointee The function type of the block; its sugar is kept.
/// \return the block pointer type (TY_BLOCK_POINTER), unqualified.
QualType TypeTable_blockPointer(TypeTable *tt, QualType pointee);

/// An array type. A constant, unknown or star bound array is unique like every other type. A
/// variable length array is not: each call with ARRAY_BOUND_VARIABLE or ARRAY_BOUND_NOT_COMPUTED
/// makes a new type holding \p sizeExpr, and two such types are never the same type. Nor is an
/// array whose bound has an error, ARRAY_BOUND_ERROR, for the same reason; nor, as in Clang, is one
/// with a constant bound whose elements are arrays of variable length, if its size expression is
/// given: diagnostics spell it (`int[1 + 1][n]`). The qualifiers of \p elem stay on the element.
///
/// \param tt The table (must not be NULL).
/// \param elem The element type, a complete object type; its sugar and qualifiers are kept.
/// \param bound The kind of bound.
/// \param size The number of elements of an ARRAY_BOUND_CONSTANT array; ignored for the others.
/// \param sizeExpr An opaque pointer the caller owns (its expression for the bound), valid as
///   long as the type, for a variable length array and ARRAY_BOUND_ERROR, NULL for an
///   ARRAY_BOUND_ERROR array whose bound is not written; for ARRAY_BOUND_CONSTANT it may be NULL,
///   and is ignored unless QualType_isVariableArray(\p elem); ignored for the others.
/// \return the array type, unqualified.
QualType TypeTable_array(
    TypeTable *tt,
    QualType elem,
    ArrayBound bound,
    uint64_t size,
    const void *sizeExpr);

/// The array type that a declarator or a type name derives from an element type as written. On the
/// macOS targets it is that of TypeTable_array(), whose alignment is that of its elements.
///
/// On the Linux targets the array leaves out the alignment that `aligned` typedefs gave the
/// element if the typedef (or `__typeof__`) that names it includes a qualifier, as in GCC: after
/// `typedef int A __attribute__((aligned(2))); typedef const A CA;` `CA x[2]` is aligned to 4, as
/// `const int` is, `const A x[2]` to 2. One element, `x[0]`, has the alignment of `CA`, 2, and so
/// has an array whose bound comes from an initializer list: `CA x[] = {1, 2}` is made by
/// TypeTable_array(). Where the declaration adds a qualifier that `CA` does not include, the
/// element too is without the alignment: `volatile CA x[]` is aligned to 4 with any bound.
///
/// Two arrays leave nothing out, as in Clang. One of atomic elements, of whatever dimensions: they
/// are accessed with instructions that need their alignment (GCC leaves it out there too). And one
/// that GCC refuses because the qualifiers were added to an array type whose size is no multiple of
/// its alignment, at any depth in the element: after `typedef int B[3] __attribute__((aligned(8)));
/// typedef const B CB;` `CB x[2]` is aligned to 8. (GCC does not refuse it, and aligns it to 4, if
/// a typedef names the `int`, nor `CB[n]` of variable size.)
///
/// \param tt The table (must not be NULL).
/// \param elem See TypeTable_array(). The qualifiers of the QualType are those of the declaration;
///   only those its type includes make the array leave out the alignment.
/// \param bound See TypeTable_array().
/// \param size See TypeTable_array().
/// \param sizeExpr See TypeTable_array().
/// \return the array type, unqualified.
QualType TypeTable_declaredArray(
    TypeTable *tt,
    QualType elem,
    ArrayBound bound,
    uint64_t size,
    const void *sizeExpr);

/// Add the qualifiers of a declaration to the type it names: QualType_withQuals(), but on the
/// Linux targets an array type under a typedef (or `__typeof__`) that includes a qualifier loses
/// the alignment `aligned` typedefs gave it when the declaration adds another one, as in GCC: after
/// `typedef const int T[2] __attribute__((aligned(2)));` `T x` and `const T x` are aligned to 2,
/// `volatile T x` to 4. A type that is no array keeps its alignment, and so does an array of atomic
/// elements.
///
/// \param tt The table (must not be NULL).
/// \param t The type.
/// \param quals Qualifier bits to add.
/// \return \p t, under the same name, with \p quals added.
QualType TypeTable_declaredQualified(TypeTable *tt, QualType t, unsigned quals);

/// The atomic type `_Atomic(value)` (C11 6.7.2.4), which `_Atomic` as a qualifier names too: a
/// type of its own, whose qualifiers are written on it (`const _Atomic int` is the const-qualified
/// `_Atomic(int)`). The table makes one per wrapped type; the alignment an `aligned` typedef gave
/// \p value is part of it, as it is of a pointee.
///
/// Its size and alignment are those of \p value as named, changed as the target's reference
/// compiler changes them, GCC on the Linux targets and Clang on the macOS targets. With S the
/// size and A the alignment of \p value:
/// - Linux: the size is S; the alignment is the larger of A and S if S is 1, 2, 4, 8 or 16, else A;
/// - macOS: for S from 1 to 16, both are S rounded up to a power of two, whatever A is; for S
///   0 the size is 1 and the alignment A; for a larger S they are S and A.
/// They are found each time they are asked for: the atomic type is complete when \p value is, also
/// if \p value is completed after the atomic type was made. An array of atomic elements is
/// aligned as its elements are, on the Linux targets too, where GCC 13 aligns it as if they were
/// not atomic, too little for its own atomic accesses.
///
/// \param tt The table (must not be NULL).
/// \param value A type that is not an array, a function or an atomic type; its qualifiers are the
///   caller's to have moved out: it has none. It may be incomplete. Its sugar is kept.
/// \return the atomic type, unqualified.
QualType TypeTable_atomic(TypeTable *tt, QualType value);

/// The type that `_Atomic` as a qualifier gives \p t (C11 6.7.3p3, p5): the atomic type of \p t
/// without its qualifiers, which are then on the atomic type, also those of a typedef (after
/// `typedef const int CI;` `_Atomic CI` is `const _Atomic(int)`); an atomic type stays as it is.
/// The sugar kept is that of QualType_unqualified(). The alignment that an `aligned` typedef of a
/// qualified type gave is kept on the Linux targets, as in GCC, and lost on the macOS targets, as
/// in Clang, which looks through the typedef.
///
/// \param tt The table (must not be NULL).
/// \param t A type that is not an array or a function type. It may be incomplete.
/// \return the atomic type; when \p t is not atomic, all its qualifiers are in QualType::quals.
QualType TypeTable_atomicQualified(TypeTable *tt, QualType t);

/// The type of an anonymous structure or union declared with the qualifier `_Atomic`
/// (`struct { _Atomic struct { int a, b; }; }`). Its members are reached as members of the
/// structure around it, which would be undefined behavior through an atomic type (C11 6.5.2.3p5),
/// so it is \p record itself, as in Clang. On the Linux targets it has the alignment of its
/// atomic type, which GCC gives it; the size is the same.
///
/// \param tt The table (must not be NULL).
/// \param record A complete structure or union type, unqualified.
/// \return the type.
QualType TypeTable_anonymousAtomic(TypeTable *tt, QualType record);

/// A function type. \p params are the parameter types as written; the type stores them
/// adjusted (C11 6.7.6.3p7-8): an array becomes a pointer to its element (the array's qualifiers
/// on the element), a function a pointer to it. Their top-level qualifiers and sugar are kept, as
/// Clang keeps them for diagnostics (`void (int *const)`, `void (SP)` after `typedef size_t
/// *const SP;`), but they are not part of the type (C11 6.7.6.3p15): its canonical form has each
/// parameter canonical and unqualified (keeping the alignment an `aligned` typedef gave it), so
/// that `void (const int)` and `void (int)` are the same type.
///
/// \param tt The table (must not be NULL).
/// \param ret The return type; its sugar and qualifiers are kept.
/// \param params The parameter types, as written or already adjusted (an adjusted type is left
///   as it is, so a parameter's type in its own declaration, see TypeTable_paramType(), keeps the
///   qualifiers written in its brackets); may be NULL if \p count is 0.
/// \param count The number of parameters; 0 for `T (void)` and for an unprototyped function.
/// \param variadic Whether the parameters end in `...` (only with \p prototyped).
/// \param prototyped false for `T ()`: no parameter information (then \p count is 0).
/// \return the function type, unqualified.
QualType TypeTable_function(
    TypeTable *tt,
    QualType ret,
    const QualType *params,
    size_t count,
    bool variadic,
    bool prototyped);

/// Give a function type the attribute `noreturn`, or take it away. The attribute is part of the
/// type, as in Clang: with it and without it are two types (see QualType_isSame()), which are
/// compatible (see QualType_compatible()).
///
/// \param tt The table (must not be NULL).
/// \param function A function type.
/// \param noReturn Whether it is to have the attribute.
/// \return the function type \p function with or without `__attribute__((noreturn))`: the same
///   type if it is so already, else one without the typedef names that \p function had around it.
QualType TypeTable_withNoReturn(TypeTable *tt, QualType function, bool noReturn);

/// Give the function type under the pointers, block pointers and arrays of a type the attribute
/// `noreturn`, as Clang does where the type is a typedef name (`FP fp __attribute__((noreturn));`).
/// The typedef names above the function type are lost, but not their qualifiers: Clang loses those
/// too, so that it lets the program assign to an object declared `const` by such a name.
///
/// The alignments that `aligned` gave those names are lost as well, where layout follows Clang.
/// GCC, which it follows on Linux, takes the attribute only on the declaration of a pointer to a
/// function, and ignores it elsewhere: such a pointer loses its alignment, even if the function
/// type has the attribute already, and all others keep theirs.
///
/// \param tt The table (must not be NULL).
/// \param t A type.
/// \param isDeclared Whether \p t is all of the type of a declaration: no type name, and without
///   derivations around it.
/// \return the type; \p t if there is no function type under it, or it has the attribute already
///   and no such alignment to lose.
QualType TypeTable_withNoReturnUnder(TypeTable *tt, QualType t, bool isDeclared);

/// What an error in the way a type is written leaves of it, as Clang has it; the stronger last, and
/// a type has the strongest of what it is made of (see QualType_error()).
typedef enum TypeError {
  /// No error is in it.
  TYPE_ERROR_NONE,
  /// An error is in an expression it is written with, whose type and value are known all the same
  /// (Clang's `contains-errors`). Neither a typedef of the type nor its canonical type has it.
  TYPE_ERROR_CONTAINED,
  /// Something of it is not known, as a bound (Clang's `dependent`): nothing of such a type is
  /// checked. A typedef of the type has it only if its canonical type has.
  TYPE_ERROR_WRITTEN,
  /// The type itself is not known: a typedef has it too.
  TYPE_ERROR_LASTING,
} TypeError;

/// The type \p t with an error that it does not show: the type of a parameter written as an array
/// with an error in its bound (`int a[undeclared]`), a pointer; that of a `__typeof__` of an
/// expression with an error, or `int` if the expression has none. It is sugar, of which diagnostics
/// show nothing: the canonical type is that of \p t.
///
/// \param tt The table (must not be NULL).
/// \param t A type.
/// \param error The error, not TYPE_ERROR_NONE.
/// \return the type.
QualType TypeTable_withError(TypeTable *tt, QualType t, TypeError error);

/// The type a parameter declared with type \p t has in its own declaration (C11 6.7.6.3p7-8,
/// as Clang's AST gives it): an array becomes a pointer to its element (the element's sugar
/// kept, the array's qualifiers on the element), qualified with \p bracketQuals, the qualifiers
/// written in the brackets (`int a[const static 4]` is `int *const`, `const int b[restrict 5]`
/// `const int *restrict`), and atomic if `_Atomic` is among them (`int a[_Atomic 3]` is
/// `_Atomic(int *)`, C11 6.7.6.3p7; a `restrict` beside it is dropped: Clang's rule is that an
/// atomic pointer has none); a function becomes a pointer to it; any other type stays as it is,
/// its top-level qualifiers kept. The canonical function type has the parameter without them (see
/// TypeTable_function()).
///
/// \param tt The table (must not be NULL).
/// \param t The parameter's type as written.
/// \param bracketQuals The qualifiers (QUAL_*) written in the brackets of an array; 0 for a type
///   that is not an array.
/// \param bracketAtomic Whether `_Atomic` is written in the brackets of an array.
/// \return the adjusted type.
QualType TypeTable_paramType(TypeTable *tt, QualType t, unsigned bracketQuals, bool bracketAtomic);

/// A typedef named \p name of \p underlying. When \p align is not 0, an `aligned` attribute
/// gave the typedef that alignment (raising or lowering): its canonical type is then the
/// TY_ALIGNED type of the canonical type of \p underlying with that alignment, unique per type
/// and alignment, whose size is that of \p underlying and whose alignment is \p align.
///
/// The table makes one typedef per name, underlying type (sugar and qualifiers included) and
/// alignment: asking again gives the same object.
///
/// \param tt The table (must not be NULL).
/// \param name The name (must not be NULL); it must outlive the types.
/// \param underlying The type it stands for; its sugar and qualifiers are kept.
/// \param align 0, or a power of two: the alignment in bytes the attribute gave; of several
///   `aligned` attributes, as the target combines them (see TypeTable_typeAligned()); at most
///   TYPE_MAX_ALIGN.
/// \return the typedef type, unqualified.
QualType
TypeTable_typedef(TypeTable *tt, const UniqString *name, QualType underlying, unsigned align);

/// A typedef like that of TypeTable_typedef(), but another one, which has the attribute
/// `warn_unused_result`.
///
/// \param tt The table (must not be NULL).
/// \param name The name (must not be NULL); it must outlive the types.
/// \param underlying The type it stands for; its sugar and qualifiers are kept.
/// \param align 0, or the alignment an `aligned` attribute gave it.
/// \return the typedef type, unqualified.
QualType
TypeTable_warnedTypedef(TypeTable *tt, const UniqString *name, QualType underlying, unsigned align);

/// The type `__typeof__ ( type-name )`: sugar over \p underlying, spelled `typeof(T)` in
/// diagnostics as Clang spells it (`typeof(int *)`, quoted `'typeof(int *)' (aka 'int *')`),
/// whose canonical type is that of \p underlying. The table makes one per underlying type,
/// sugar and qualifiers included.
///
/// \param tt The table (must not be NULL).
/// \param underlying The type named; its sugar and qualifiers are kept.
/// \return the typeof type, unqualified.
QualType TypeTable_typeof(TypeTable *tt, QualType underlying);

/// The type `__typeof__ ( expression )`: sugar over \p underlying, the expression's type, spelled
/// `typeof (e)` in diagnostics as Clang spells it (`'typeof ((void)0)' (aka 'void')`), whose
/// canonical type is that of \p underlying. Each call makes a new one.
///
/// \param tt The table (must not be NULL).
/// \param underlying The type of the expression; its sugar and qualifiers are kept.
/// \param text The expression as Clang prints it (see Expr_print()), in its parentheses (`(x)`),
///   NUL-terminated; it must outlive the table.
/// \param operand The expression, if \p underlying is variably modified (see
///   Type_typeofOperand()), which must live as long as the type; else NULL.
/// \return the typeof type, unqualified.
QualType
TypeTable_typeofExpr(TypeTable *tt, QualType underlying, const char *text, struct Expr *operand);

/// Combine the `aligned` attributes of one structure or union definition, or of one typedef,
/// as the target's reference compiler does: call it for each attribute in the order given
/// below, starting from 0, and give the result to RecordAttrs::alignedAttr or
/// TypeTable_typedef().
///
/// On the Linux targets GCC sets the alignment at each attribute, so the last one it applies
/// wins, raising or lowering: `struct __attribute__((aligned(8))) A { char c; }
/// __attribute__((aligned(4)));` is aligned to 4, `typedef int T __attribute__((aligned(16),
/// aligned(8)));` to 8. It applies those of a definition in source order (after `struct`, then
/// after the closing brace); those of a typedef declarator first, then those among the
/// declaration specifiers after the type specifier, then those before it, each group in source
/// order (`typedef __attribute__((aligned(16))) int U __attribute__((aligned(2)));` is aligned to
/// 16, `typedef int __attribute__((aligned(2))) V __attribute__((aligned(16)));` to 2). On the
/// macOS targets Clang takes the largest (8, 16, 16 and 16). On a member or an object both take
/// the largest (see RecordMember::alignedAttr and TypeTable_objectAlign()), and on an
/// enumeration Clang does (see TypeTable_completeEnum()).
///
/// \param tt The table (must not be NULL).
/// \param sofar 0, or what the attributes before \p next give.
/// \param next The N of the next `aligned(N)` (Target::defaultAttributeAligned for `aligned`
///   without an argument), a power of two, at most TYPE_MAX_ALIGN.
/// \return what the attributes up to \p next give.
unsigned TypeTable_typeAligned(const TypeTable *tt, unsigned sofar, unsigned next);

/// \param tt The table (must not be NULL).
/// \return the built-in typedef __builtin_va_list of the target: on x86-64 an array of one
///   `struct __va_list_tag`, on Linux AArch64 a `struct __va_list`, on Apple's arm64 `char *`.
///   The names of the records' members (`gp_offset`, `__stack`, ...) are strings of the
///   table's StringTable, so that a program finds them (`ap->gp_offset`, as GCC and Clang
///   accept it); the tags and the name of the typedef are strings of no StringTable.
QualType TypeTable_vaList(TypeTable *tt);

/// \param tt The table (must not be NULL).
/// \param isUnsigned Whether to give __uint128_t rather than __int128_t.
/// \return the built-in typedef __int128_t of __int128, or __uint128_t of unsigned __int128.
QualType TypeTable_int128Typedef(TypeTable *tt, bool isUnsigned);

/// A new structure or union type, incomplete. Two calls give two types, whatever the tags.
///
/// \param tt The table (must not be NULL).
/// \param isUnion Whether it is a union.
/// \param tag The tag, or NULL for an anonymous one.
/// \return the record type, unqualified.
QualType TypeTable_newRecord(TypeTable *tt, bool isUnion, const UniqString *tag);

/// A new enumeration type, incomplete. Two calls give two types, whatever the tags.
///
/// \param tt The table (must not be NULL).
/// \param tag The tag, or NULL for an anonymous one.
/// \return the enumeration type, unqualified.
QualType TypeTable_newEnum(TypeTable *tt, const UniqString *tag);

/// A new enumeration type with a fixed underlying type (`enum E : unsigned char`, Clang's
/// extension in C), complete at once: its compatible integer type is \p underlying, so it has
/// that type's size and alignment, and it is never given to TypeTable_completeEnum() (its
/// constants have the underlying type, which sema gives them). Two calls give two types.
///
/// \param tt The table (must not be NULL).
/// \param tag The tag, or NULL for an anonymous one.
/// \param underlying The underlying type: an integer type, `_Bool` included, or a complete
///   enumeration type (whose compatible type is then the compatible type), perhaps under
///   typedefs, whose sugar is kept (see EnumType_fixedType()); its qualifiers are dropped.
/// \return the enumeration type, unqualified.
QualType TypeTable_newFixedEnum(TypeTable *tt, const UniqString *tag, QualType underlying);

/// \param t A type.
/// \param quals Qualifier bits to add.
/// \return \p t with \p quals added. On an array type (or a TY_ALIGNED one over an array) they
///   go to the element type.
QualType QualType_withQuals(QualType t, unsigned quals);

/// \param t A type.
/// \return \p t without qualifiers, as Clang removes them: those written on \p t go, and a
///   typedef (or `__typeof__`) whose underlying type carries qualifiers is looked through, down
///   to the type under the last qualifiers of the chain (after `typedef const int CI;` `CI`
///   gives `int`; after `typedef const I CJ;` `CJ` gives `I`). Other sugar is kept, and so is an
///   atomic type: `const _Atomic int` gives `_Atomic(int)` (see QualType_valueType()).
QualType QualType_unqualified(QualType t);

/// \param t A type.
/// \return the type of a value read from an lvalue of type \p t (C11 6.3.2.1p2): the wrapped type
///   of an atomic type, its sugar kept (see AtomicType_valueAsWritten()), else \p t without
///   qualifiers (see QualType_unqualified()). It has no qualifiers.
QualType QualType_valueType(QualType t);

/// \param t A type.
/// \return the canonical form of \p t: typedef sugar removed (a TY_ALIGNED type kept), the
///   qualifiers merged and moved from an array type to its element type.
QualType QualType_canonical(QualType t);

/// \param a A type.
/// \param b A type.
/// \return whether \p a and \p b are the same QualType, sugar included.
bool QualType_equals(QualType a, QualType b);

/// \param a A type.
/// \param b A type.
/// \return whether \p a and \p b are the same type: their canonical forms are equal once the
///   alignment `aligned` typedefs gave their parts is looked through. For Clang, which keeps that
///   alignment as sugar, they are the same type (so `typedef int Y; typedef int Y
///   __attribute__((aligned(8)));` is a valid redefinition), and for GCC compatible ones.
bool QualType_isSame(QualType a, QualType b);

/// \param a A type.
/// \param b A type.
/// \return whether \p a and \p b are the same type once their qualifiers are dropped; of an array
///   type, those of its innermost element type (see QualType_elementQuals()), which
///   QualType_unqualified() leaves.
bool QualType_isSameUnqualified(QualType a, QualType b);

/// Whether \p a and \p b are compatible types (C11 6.2.7). Their qualifiers must be the same
/// set, at every level. Typedef sugar is looked through, and so is the alignment an `aligned`
/// attribute gave a typedef: an aligned typedef of `int` is compatible with `int`. Otherwise:
/// - pointers: compatible pointees; block pointers likewise, compatible function types (Clang's
///   typesAreBlockPointerCompatible()), and never with a pointer;
/// - arrays: compatible elements, and the same number of elements when both bounds are
///   constant, also over elements of variable length, where Clang does not compare the bounds of
///   `int[2][n]` and `int[3][n]`; an unknown, `[*]` or variable bound is compatible with any bound;
/// - functions: compatible return types, and when both have prototypes, the same number of
///   parameters, both variadic or neither, each parameter compatible after adjustment (its
///   top-level qualifiers ignored), or (GNU) a transparent union and a type compatible with one
///   of its members' (see RecordType_setTransparentUnion()), qualifiers aside, as Clang's
///   mergeTransparentUnionType() has it; a prototype and a function without one are compatible when
///   the prototype is not variadic and no parameter type is changed by the default argument
///   promotions (`char`, `short`, `_Bool`, `float` and their kin are, `_Float16` is not; an
///   enumeration parameter is judged by its compatible integer type, and an incomplete one
///   makes them incompatible, as in Clang; an atomic one by the type it wraps, as in GCC, where
///   Clang 18 takes every atomic parameter); the attribute `noreturn` makes no difference, as in
///   Clang (see Type_isNoReturn());
/// - atomic types: compatible wrapped types; an atomic type is never compatible with a type that
///   is not atomic;
/// - structures and unions: each only with itself;
/// - an enumeration: with itself, and when complete with its compatible integer type (see
///   EnumType_compatibleType());
/// - other types: only the same type (`char`, `signed char` and `unsigned char` are three;
///   `long` and `long long` two, even of one size).
///
/// \param a A type.
/// \param b A type.
/// \return whether they are compatible; the order does not matter.
bool QualType_compatible(QualType a, QualType b);

/// \param a A type.
/// \param b A type.
/// \return whether \p a and \p b are compatible once their qualifiers are dropped, as
///   QualType_isSameUnqualified() drops them.
bool QualType_compatibleUnqualified(QualType a, QualType b);

/// \param a A type.
/// \param b A type.
/// \return whether \p a and \p b are compatible but for their qualifiers at every level, as
///   `const char *` and `char *`; those of the elements of an array must still be the same (the
///   `Unqualified` of Clang's mergeTypes()). For what Clang lets pass with a warning only: C11 has
///   no such rule.
bool QualType_compatibleButQualifiers(QualType a, QualType b);

/// Two hashes of what QualType_compatible() looks at, so that a set of types can be compared in
/// groups that share a hash rather than in pairs (types that are not compatible may share one):
/// - the full hash: the qualifiers at every level, the pointers, block pointers, atomic types,
///   arrays (and their constant sizes) and functions (the number of their parameters, whether
///   variadic, and the parameters, adjusted and unqualified) down to the other types, an
///   enumeration counting as its compatible integer type. It is the same for any two compatible
///   types neither of which is a wildcard;
/// - the reduced hash: the same with the sizes of arrays and the parameters of functions left
///   out. It is the same for any two compatible types.
///
/// A wildcard is a type compatible with types of other full hashes: one that holds, anywhere,
/// an array of unknown or variable size, a function without a prototype or a parameter of a
/// transparent union type.
///
/// \param t A type.
/// \param full Receives the full hash (must not be NULL).
/// \param reduced Receives the reduced hash (must not be NULL).
/// \return whether \p t is a wildcard.
bool QualType_compatibilityHashes(QualType t, uint64_t *full, uint64_t *reduced);

/// The type to which an argument is converted, for a parameter of variably modified type (Clang's
/// getVariableArrayDecayedType()): the bounds that are not constant are in terms of the parameters
/// of the function, which mean nothing where it is called, and are `[*]` (`int (*)[*]` for
/// `int (*a)[n]`). No typedef name is kept above such an array. Made once for each type.
///
/// A constant bound over an array of variable length stays: `int (*)[2][*]` for `int (*a)[2][n]`.
/// Clang has `int (*)[*][*]` there and says nothing of an argument `int (*)[5][3]`, which is not
/// compatible (C11 6.5.2.2p2, 6.7.6.2p6).
///
/// \param tt The table (must not be NULL).
/// \param t The type of the parameter.
/// \return the type; \p t if it is not variably modified.
QualType TypeTable_passedParam(TypeTable *tt, QualType t);

/// The composite type of two compatible types (C11 6.2.7p3), with \p b preferred where C11 leaves a
/// choice, as Clang 18 merges types, and with the typedef names of the side kept; a type made anew
/// has none of its own, but its parts keep theirs. An array has the constant bound of either, else
/// the variable or `[*]` bound of either (\p b's of two: `[*]` and `[n]` give `[*]` if \p b has
/// it), else an unknown bound: `int[3][n]` and `int[n][2]` give `int[3][2]`, where Clang, for which
/// `int[3][n]` is of variable length, keeps one of the two as it is; a block pointer is to the
/// composite function type; an atomic type wraps the composite of the wrapped types; a function has
/// the prototype of either, with the composite parameter types (of a transparent union and a type
/// compatible with one of its members, the composite of that type and the member's, as in Clang);
/// the parts are composite types; of an enumeration and its compatible integer type, the integer
/// type.
///
/// The order decides alignment, which Clang keeps as sugar and so takes from the side it keeps:
/// when \p a and \p b are the same type apart from the alignment `aligned` typedefs gave them,
/// \p b; otherwise, at each pointer, atomic type, array and function, the side whose part already
/// is the composite part apart from alignment (\p b first; for an array, among the sides with the
/// bound the composite takes; for a function, every part), with all its alignment; else a new
/// type of the composite parts, without an alignment of its own. Clang prefers the later
/// declaration's type for an object and the earlier one's for a function: after
/// `typedef int T1 __attribute__((aligned(1)));`, `extern T1 x[3]; extern int x[];` gives `x`
/// the type `T1[3]` (alignment 1), `extern int y; extern T1 y;` gives `T1` and
/// `void f(T1 *); void f(int *);` gives `void (T1 *)`.
///
/// A function type, at any depth, has the attribute `noreturn` if either of the two has it (see
/// TypeTable_conditionalComposite() for `?:`).
///
/// A pointer or atomic type made anew keeps the qualifiers of the two, as C11 and GCC have it;
/// Clang 18 drops them there: after `extern void (*const p)(int (*)[], int (*)[3]);` and
/// `extern void (*const p)(int (*)[3], int (*)[]);` it lets the program assign to `p`.
///
/// \param tt The table (must not be NULL).
/// \param a A type: of two declarations of an object, the earlier one's; of a function, the
///   later one's.
/// \param b The type preferred, compatible with \p a (see QualType_compatible()): of two
///   declarations of an object, the later one's; of a function, the earlier one's.
/// \return the composite type.
QualType TypeTable_composite(TypeTable *tt, QualType a, QualType b);

/// The composite type of what the second and the third operand of `?:` point to, as
/// TypeTable_composite() makes it, but that a function type has the attribute `noreturn` only if
/// both have it: the value may be either operand. What is inside the two types is merged as there,
/// as in Clang (its mergeFunctionTypes()).
///
/// \param tt The table (must not be NULL).
/// \param a A type.
/// \param b The type preferred, compatible with \p a (see QualType_compatible()).
/// \return the composite type.
QualType TypeTable_conditionalComposite(TypeTable *tt, QualType a, QualType b);

/// The type an operator gives two operands of the same type (see QualType_isSame()), as Clang 18
/// has it (its getCommonSugaredType()): the one spelled with what the spellings of both have in
/// common, at every depth. After `typedef int T; typedef T U;` that of `U *` and `T *` is `T *`,
/// that of `T *` and `int *` is `int *`, that of `T (*)(U)` and `T (*)(int)` is `T (*)(int)`. So it
/// has the alignment of an `aligned` typedef only if both types are named with that typedef.
///
/// \param tt The table (must not be NULL).
/// \param a A type.
/// \param b The same type.
/// \return the type, with the qualifiers of the two.
QualType TypeTable_commonType(TypeTable *tt, QualType a, QualType b);

/// What the assignment conversion (initialization, assignment, argument passing, return) of a
/// value to a type makes of a block pointer on either side, as Clang 18 decides it in C
/// (CheckAssignmentConstraints(), checkBlockPointerTypesForAssignment()).
typedef enum BlockAssignment {
  /// Neither type is a block pointer type: not decided here.
  BLOCK_ASSIGN_NONE,
  /// Allowed, silently: two block pointers of compatible function types, a block pointer to or
  /// from a pointer to `void` of any qualifiers, a null pointer constant to a block pointer.
  BLOCK_ASSIGN_COMPATIBLE,
  /// Two block pointers of incompatible function types: the error `incompatible block pointer
  /// types initializing 'B' (aka 'void (^)(int)') with an expression of type 'int (^)(int)'`.
  BLOCK_ASSIGN_INCOMPATIBLE_BLOCK,
  /// An integer that is not a null pointer constant to a block pointer: the error `invalid
  /// block pointer conversion initializing 'B' (aka 'void (^)(int)') with an expression of type
  /// 'int'`.
  BLOCK_ASSIGN_INT_TO_BLOCK,
  /// Anything else (another pointer, a function pointer, a block pointer to an integer or
  /// `_Bool`): the error `initializing 'int *' with an expression of incompatible type 'B' (aka
  /// 'void (^)(int)')`.
  BLOCK_ASSIGN_INCOMPATIBLE,
} BlockAssignment;

/// \param to The type converted to.
/// \param from The type of the value, after its lvalue conversion and decay.
/// \param nullPointerConstant Whether the value is a null pointer constant.
/// \return what the assignment conversion makes of a block pointer among \p to and \p from.
BlockAssignment QualType_blockAssignment(QualType to, QualType from, bool nullPointerConstant);

/// \param t A type.
/// \return the kind of the type object of \p t itself: TY_TYPEDEF for a typedef, TY_TYPEOF for
///   `__typeof__`, TY_ALIGNED for an aligned type.
TypeKind QualType_typeKind(QualType t);

/// \param t A type.
/// \return the kind of the canonical type of \p t, looking through a TY_ALIGNED type: never
///   TY_TYPEDEF, TY_TYPEOF or TY_ALIGNED.
TypeKind QualType_kind(QualType t);

/// \param t A type.
/// \return the qualifiers of the canonical form of \p t (none on an array type).
unsigned QualType_quals(QualType t);

/// \param t A type.
/// \return the qualifiers of \p t; of an array type, those of its innermost element type, where
///   Clang's canonical types have them on the array too: what the rules about the qualifiers of
///   a type that may be an array ask for.
unsigned QualType_elementQuals(QualType t);

/// \param t A type.
/// \param qual Qualifier bits (QUAL_*).
/// \return whether \p t, or the innermost element type of an array, has one of \p qual: with
///   QUAL_CONST, whether it is a constant type (Clang's isConstant() in C).
bool QualType_hasElementQual(QualType t, unsigned qual);

/// \param t A type.
/// \return whether it is a function type under pointers, block pointers and arrays: what an
///   attribute of function types applies to (see TypeTable_withNoReturnUnder()).
bool QualType_hasFunctionUnder(QualType t);

/// \param t A type.
/// \return the alignment an `aligned` attribute on a typedef gave the canonical type of \p t
///   (its TY_ALIGNED type), or 0 if none did.
unsigned QualType_alignedAttr(QualType t);

/// \param t A type.
/// \return whether \p t is a complete object type; false for an incomplete type (void, an array
///   of unknown bound, a structure, union or enumeration not completed, an atomic type of an
///   incomplete type) and for a function type. A variable length array is complete.
bool QualType_isComplete(QualType t);

/// \param t A type.
/// \return whether \p t is a complete object type whose size is known at compile time: false
///   for a variable length array (of either bound) or an array of them, and wherever
///   QualType_isComplete() is false.
bool QualType_hasConstantSize(QualType t);

/// \param tt The table that made \p t (must not be NULL).
/// \param t An integer type or a complete enumeration type, perhaps under typedefs, qualifiers
///   and an `aligned` attribute; or an atomic type.
/// \return whether it is signed: plain `char` per Target::charSigned, an enumeration as its
///   compatible integer type (see EnumType_compatibleType()), `_Bool` unsigned. A bit-field is
///   signed or not as its declared type is. An atomic type is not an integer type, whatever it
///   wraps: false (ask for its QualType_valueType()).
bool TypeTable_isSignedInteger(const TypeTable *tt, QualType t);

/// \param tt The table (must not be NULL).
/// \param kind An integer kind, TY_BOOL to TY_UINT128.
/// \return the width in bits of the type of that kind on the table's target: the number of its
///   value bits and of its sign bit. That of `_Bool` is 1 (its storage is a byte).
unsigned TypeTable_intWidth(const TypeTable *tt, TypeKind kind);

/// \param tt The table (must not be NULL).
/// \param kind An integer kind, TY_BOOL to TY_UINT128.
/// \return whether the type of that kind is unsigned: `_Bool` is, plain `char` per
///   Target::charSigned.
bool TypeTable_isUnsignedKind(const TypeTable *tt, TypeKind kind);

/// \param t A type.
/// \return whether \p t is an integer type (C11 6.2.5p17): `_Bool`, a character type, a signed
///   or unsigned integer type, `__int128` and its unsigned form, or a complete enumeration; an
///   incomplete enumeration is not one (as in Clang). Typedefs, qualifiers and an `aligned`
///   attribute are looked through; an atomic type is not: no atomic type is an integer type, nor
///   a real floating or arithmetic type below (ask for its QualType_valueType()).
bool QualType_isIntegerType(QualType t);

/// \param t A type.
/// \return whether \p t is a real floating type: `_Float16`, `float`, `double` or `long double`.
bool QualType_isRealFloatingType(QualType t);

/// \param t A type.
/// \return whether \p t is an arithmetic type: an integer type (see QualType_isIntegerType()), a
///   real floating type or a complex type (of a floating or, GNU, of an integer element).
bool QualType_isArithmeticType(QualType t);

/// The integer promotions (C11 6.3.1.1p2), with `__int128` ranked above `long long`. A type of
/// rank below `int` (`_Bool`, the character types, `short`, `unsigned short`, an enumeration
/// whose compatible type is one of these) becomes `int` if `int` can represent all its values,
/// else `unsigned int`; an enumeration of rank `int` or above becomes its compatible type (see
/// EnumType_compatibleType()); any other type is unchanged.
///
/// An unchanged type is \p t itself, its typedef sugar and qualifiers kept, as Clang keeps the
/// sugar: after `typedef int I;` an operand of type `I` stays `I`, and Clang reports an overflow
/// in `(I)2147483647 + (I)1` `with type 'I' (aka 'int')`. A changed type is a built-in type,
/// unqualified. Sema gives the operand's type after the lvalue conversion (C11 6.3.2.1p2), which
/// drops the qualifiers: a `const int` operand promoted as such would be named `'const int'` in
/// a note where Clang names `'int'`.
///
/// \param tt The table that made \p t (must not be NULL).
/// \param t A type; an enumeration must be complete.
/// \return the promoted type.
QualType TypeTable_promote(TypeTable *tt, QualType t);

/// The type a parameter of a function defined with an identifier list has in the function's type
/// (C11 6.7.6.3p15): its own after the default argument promotions (C11 6.5.2.2p6), the integer
/// promotions (see TypeTable_promote()) and `float` to `double`. An atomic type and an incomplete
/// enumeration do not change, as in Clang.
///
/// \param tt The table that made \p t (must not be NULL).
/// \param t The type of a parameter, adjusted.
/// \return the promoted type.
QualType TypeTable_promoteParam(TypeTable *tt, QualType t);

/// The integer promotion of a bit-field operand, as Clang 18 does it on the four targets
/// (measured with `_Generic` on `+s.f`): a bit-field narrower than `int` becomes `int`, whatever
/// its declared type, `_Bool`, `long`, `long long`, `__int128`, their unsigned forms and any
/// enumeration included (C11 promotes only the types of rank up to `int`).
/// A bit-field exactly as wide as `int` becomes `int` if its declared type is signed and
/// `unsigned int` if it is unsigned, whatever its rank (`long f:32` is `int`, `unsigned long
/// f:32` and an enumeration of compatible type `unsigned int` are `unsigned int`). A wider
/// bit-field has the promoted declared type (see TypeTable_promote()): `long f:33` is `long`,
/// an enumeration bit-field its compatible type.
///
/// When the result is the declared type, \p t is given back itself, its typedef sugar and
/// qualifiers kept, as in TypeTable_promote(), so sema drops the qualifiers first: Clang gives
/// `I f:5` and `I f:32` the type `I`.
///
/// \param tt The table that made \p t (must not be NULL).
/// \param t The declared type of the bit-field, an integer type or a complete enumeration.
/// \param width The width of the bit-field, from 1 to that of its type.
/// \return the promoted type.
QualType TypeTable_promoteBitField(TypeTable *tt, QualType t, unsigned width);

/// The usual arithmetic conversions (C11 6.3.1.8) of two operands, after their integer
/// promotions (see TypeTable_promote(); a bit-field operand must be given promoted, see
/// TypeTable_promoteBitField()), as Clang 18 does them on the four targets:
/// - two operands of the same type have it;
/// - with a complex floating operand, the complex type of the common real type: with an integer
///   or GNU complex integer operand, the complex floating operand's type; else, of the operand
///   of greater precision (\p a if the two have the same), its type if it is complex, else the
///   complex type of its real type;
/// - else with a real floating operand, the larger one (`_Float16` is below `float`, so
///   `_Float16 + int` is `_Float16`); a GNU complex integer operand makes it complex;
/// - else with a GNU complex integer operand, the complex type of the integer conversion of the
///   element types, which are not promoted (`_Complex unsigned char + _Complex signed char` is
///   `_Complex unsigned char`), while a real integer operand is;
/// - else for two integer types: of the same signedness the one of greater rank; else the
///   unsigned one if its rank is not below that of the signed one; else the signed one if it is
///   wider; else the unsigned type corresponding to the signed one. Ranks: `_Bool`, the character
///   types, `short`, `int`, `long`, `long long`, `__int128`. So `long + long long` is `long long`,
///   `unsigned long + long long` is `unsigned long long` and `unsigned long long + __int128` is
///   `__int128`.
///
/// The result has no qualifiers. Its typedef sugar is Clang's: the result is the type of the
/// operand whose type it is, its sugar kept (after `typedef long L;`, `1 + (L)1` is `L`); of
/// two operands of the same type, the outermost typedef of the one in the other's chain of
/// typedefs, if any (`I + I` is `I`, `I + J` is `I` after `typedef I J;`, `I + int` is `int`). A
/// qualifier written on a typedef drops that typedef as qualifiers are removed (after `typedef
/// const int CI;`, `CI + CI` is `int`). A complex type made from a real operand, and the result of
/// a GNU complex integer operand with another type, have no sugar; Clang spells the complex type of
/// `D + (_Complex double)1` `_Complex D` after `typedef double D;`, a type the table cannot make,
/// and subc `_Complex double`.
///
/// \param tt The table that made \p a and \p b (must not be NULL).
/// \param a An arithmetic type (see QualType_isArithmeticType()).
/// \param b An arithmetic type.
/// \return the common type. The order of the operands matters only to the sugar of the result.
QualType TypeTable_usualArithmetic(TypeTable *tt, QualType a, QualType b);

/// The size in bytes from which a type is too large (see QualType_isTooLarge()): 2^61. Sizes
/// and offsets are kept in bits in 64 bits, so no type has a size of 2^61 bytes or more. Clang
/// 18 has the same limit for an array on the four targets: `char c[(1ULL << 61) - 1]` is
/// accepted, `char a[1ULL << 61]` and `__int128 b[1ULL << 57]` are errors.
#define TYPE_SIZE_LIMIT (UINT64_C(1) << 61)

/// Whether \p t is too large: its size in bytes would be TYPE_SIZE_LIMIT or more. That is
/// - an array of constant bound whose element's size times its bound reaches the limit (an
///   element of size 0 never does), or an array of any bound whose element is too large: Clang
///   18 reports `array is too large (N elements)`, N being the bound, and sema reports it so. So
///   is one that reaches the limit once rounded up to its alignment (see QualType_sizeOf()), whose
///   size Clang wraps to 0;
/// - a structure or union that TypeTable_completeRecord() found too large;
/// - a typedef, an aligned type, an atomic type or a qualified form of one of these.
///
/// A too large type has no size: QualType_sizeOf() must not be asked for it, and a record with
/// a member of that type is too large itself.
///
/// \param t A type.
/// \return whether it is too large; false for an incomplete type and a function type.
bool QualType_isTooLarge(QualType t);

/// \param t A type.
/// \return whether it is variably modified (C11 6.7.6p3): a variable length array (also `[*]`), or
///   a pointer to, an array of, a function that returns or the atomic type of a variably modified
///   type. Known when the type is made: however long the chain of pointers and arrays, the question
///   costs the same.
bool QualType_isVariablyModified(QualType t);

/// Remember that no bound in a variably modified type has an expression with an error, for whoever
/// makes a type of it and asks again: a bound does not change once the type is made.
///
/// \param t The type.
void QualType_setBoundsChecked(QualType t);

/// \param t A type.
/// \return whether QualType_setBoundsChecked() was called for it, under any name and with any
///   qualifiers.
bool QualType_boundsChecked(QualType t);

/// \param t A type.
/// \return whether it is a structure or a union; an atomic one is not (ask for its
///   QualType_valueType()).
bool QualType_isRecord(QualType t);

/// \param t A type.
/// \return whether it is an array of variable length, or an array of constant length of such arrays
///   (C11 6.7.6.2p4); not one whose bound is unknown (`int[][n]`) or has an error. Known when the
///   type is made, as QualType_isVariablyModified() is.
bool QualType_isVariableArray(QualType t);

/// \param t A type.
/// \return whether it is an array of variable length (see QualType_isVariableArray()) that may be
///   one of constant length for Clang: each of its bounds that is no constant is one that subc does
///   not compute (ARRAY_BOUND_NOT_COMPUTED). Known when the type is made.
bool QualType_isSizeNotComputed(QualType t);

/// \param t A type.
/// \return whether it is variably modified (see QualType_isVariablyModified()), but perhaps not for
///   Clang: each bound in it that is no constant is one that subc does not compute. Known when the
///   type is made.
bool QualType_areBoundsNotComputed(QualType t);

/// \param t A type.
/// \return whether an error leaves something of it unknown: it is an array whose bound has an error
///   (ARRAY_BOUND_ERROR), a type made so by TypeTable_withError(), or made of one: a pointer to it,
///   an array of it, its atomic type, a function with a prototype that returns it or has a
///   parameter of it, at any depth (without one, the function type has TYPE_ERROR_CONTAINED). Known
///   when the type is made, as QualType_isVariablyModified() is. The canonical type has only the
///   errors of arrays, and a typedef those and the lasting ones.
bool QualType_hasError(QualType t);

/// \param t A type.
/// \return the error in it, the strongest of what it is made of; TYPE_ERROR_WRITTEN and what is
///   stronger is what QualType_hasError() tells.
TypeError QualType_error(QualType t);

/// \param t A complete object type of constant size (see QualType_hasConstantSize()), not too
///   large (see QualType_isTooLarge()).
/// \return its size in bytes, below TYPE_SIZE_LIMIT. That of an array is rounded up to its
///   alignment, as in Clang, where an `aligned` typedef of an array gave its elements an alignment
///   that their size is no multiple of: after `typedef char T[15] __attribute__((aligned(16)));`
///   that of `T x[2]` is 32, though `x[1]` is at 15.
uint64_t QualType_sizeOf(QualType t);

/// \param t A complete object type, or an array of unknown bound.
/// \return its alignment in bytes; that of a TY_ALIGNED type is its attribute's, that of an
///   array that of its elements (see QualType_elementAlignOf()), but for one that leaves out
///   what an `aligned` typedef gave them (see TypeTable_declaredArray()).
unsigned QualType_alignOf(QualType t);

/// The alignment that \p t has as the element type of an array, and so the alignment of the array
/// that TypeTable_array() makes.
/// It is QualType_alignOf(), but on the Linux targets for the atomic type of a typedef with an
/// `aligned` attribute that the size of the atomic type, at most 16, is no multiple of: the
/// elements are aligned as without that attribute. After `typedef int A
/// __attribute__((aligned(16)))` one `_Atomic(A)` is aligned to 16, as in GCC, and the elements of
/// `_Atomic(A) x[2]` to 4, as in GCC and Clang.
///
/// \param t A complete object type.
/// \return the alignment in bytes.
unsigned QualType_elementAlignOf(QualType t);

/// \param t A type whose canonical type is a pointer type (a TY_ALIGNED one looked through).
/// \return the canonical type pointed to.
QualType PointerType_pointee(QualType t);

/// \param t A type whose canonical type is a block pointer type (a TY_ALIGNED one looked
///   through).
/// \return the canonical function type of the block.
QualType BlockPointerType_pointee(QualType t);

/// \param t A type whose canonical type is a block pointer type (a TY_ALIGNED one looked through).
/// \return the function type pointed to with its sugar (see PointerType_pointeeAsWritten()).
QualType BlockPointerType_pointeeAsWritten(QualType t);

/// \param t A type whose canonical type is a pointer type (a TY_ALIGNED one looked through).
/// \return the type pointed to with its sugar, as Clang's getPointeeType() gives it: the typedefs
///   and typeofs that name the pointer type are looked through, those of the pointee kept
///   (`'Fn'` after `typedef Fn *FP;`).
QualType PointerType_pointeeAsWritten(QualType t);

/// \param t A type whose canonical type is an atomic type (a TY_ALIGNED one looked through).
/// \return the canonical type it wraps, unqualified.
QualType AtomicType_value(QualType t);

/// \param t A type whose canonical type is an atomic type (a TY_ALIGNED one looked through).
/// \return the type it wraps with its sugar, unqualified: the typedefs and typeofs that name the
///   atomic type are looked through, those of the wrapped type kept (`'T'` after `typedef
///   _Atomic(T) AT;`).
QualType AtomicType_valueAsWritten(QualType t);

/// \param t A type whose canonical type is an array type (a TY_ALIGNED one looked through).
/// \return the canonical element type, with the qualifiers of \p t.
QualType ArrayType_element(QualType t);

/// \param t A type whose canonical type is an array type (a TY_ALIGNED one looked through).
/// \return the element type with its sugar, and with the qualifiers of \p t: the typedefs and
///   typeofs that name the array type are looked through, those of the element kept (`'const T'`
///   after `typedef T A[]; const A a;`).
QualType ArrayType_elementAsWritten(QualType t);

/// \param t A type whose canonical type is a complex type (a TY_ALIGNED one looked through).
/// \return its element type, a built-in real floating or integer type, unqualified.
QualType ComplexType_element(QualType t);

/// \param t A type whose canonical type is an array type (a TY_ALIGNED one looked through).
/// \return the kind of its bound.
ArrayBound ArrayType_bound(QualType t);

/// \param t A type whose canonical type is an array type (a TY_ALIGNED one looked through).
/// \return the number of elements of an ARRAY_BOUND_CONSTANT array; 0 for the other bounds.
uint64_t ArrayType_size(QualType t);

/// \param t A type whose canonical type is an array type (a TY_ALIGNED one looked through).
/// \return the size expression of an ARRAY_BOUND_VARIABLE, ARRAY_BOUND_NOT_COMPUTED or
///   ARRAY_BOUND_ERROR array, NULL if the last one's bound is not written; that of an
///   ARRAY_BOUND_CONSTANT array of arrays of variable length, if it was made with it; NULL for the
///   other bounds. That of an array of variable length is evaluated each time the declaration or
///   the type name in which it is written is reached (C11 6.7.6.2p5), but for a parameter's (see
///   Decl::u.param.bound) and in an operand of `sizeof` or `_Alignof` that is not evaluated (see
///   Expr::u.trait): once for a typedef, where it is declared, not where its name is used, nor
///   where the type of an object declared with it is taken (`sizeof x`, `__typeof__(x)`).
const void *ArrayType_sizeExpr(QualType t);

/// \param t A type whose canonical type is a function type.
/// \return the canonical return type.
QualType FunctionType_return(QualType t);

/// \param t A type whose canonical type is a function type.
/// \return the return type with its sugar, as Clang's getReturnType() gives it: the typedefs and
///   typeofs that name the function type are looked through, those of the return type kept.
QualType FunctionType_returnAsWritten(QualType t);

/// \param t A type whose canonical type is a function type.
/// \return the number of parameters; 0 for an unprototyped function.
size_t FunctionType_paramCount(QualType t);

/// \param t A type whose canonical type is a function type.
/// \param i The index of a parameter, below FunctionType_paramCount().
/// \return the canonical, adjusted type of the parameter.
QualType FunctionType_param(QualType t, size_t i);

/// \param t A type whose canonical type is a function type.
/// \param i The index of a parameter, below FunctionType_paramCount().
/// \return the adjusted type of the parameter with its sugar, as the function type that names it
///   has it (the typedefs that name the function type looked through, as for
///   FunctionType_returnAsWritten()).
QualType FunctionType_paramAsWritten(QualType t, size_t i);

/// \param t A type whose canonical type is a function type.
/// \return whether its parameters end in `...`.
bool FunctionType_isVariadic(QualType t);

/// \param t A type whose canonical type is a function type.
/// \return whether it has a prototype (false for `T ()`).
bool FunctionType_isPrototyped(QualType t);

/// \param t A type (must not be NULL).
/// \return whether it is a function type a call through which does not return: one with the
///   attribute `noreturn`, which is part of the type (`_Noreturn` is not, see Decl::noreturn).
bool Type_isNoReturn(const struct Type *t);

/// Name an anonymous structure, union or enumeration after the first typedef that declares it,
/// as Clang does (its TypedefNameForAnonDecl): its type is then spelled `struct T` as written, and
/// `T` where Clang prints the canonical type (after "aka").
///
/// \param t A type whose canonical type is an anonymous structure, union or enumeration type.
/// \param name The typedef name; it must outlive the type.
void TagType_setTypedefName(QualType t, const UniqString *name);

/// \param t A type whose canonical type is a structure, union or enumeration type.
/// \return the typedef name that names it (see TagType_setTypedefName()), or NULL.
const UniqString *TagType_typedefName(QualType t);

/// \param t A type whose canonical type is a structure, union or enumeration type (a TY_ALIGNED
///   one looked through).
/// \return its tag, or NULL for an anonymous one.
const UniqString *TagType_tag(QualType t);

/// \param kind TY_STRUCT, TY_UNION or TY_ENUM.
/// \return the keyword of the kind: "struct", "union" or "enum".
const char *TypeKind_tagKeyword(TypeKind kind);

/// Record where an anonymous structure, union or enumeration is declared, as Clang prints it in
/// the spelling of its type: `struct (unnamed struct at t.c:1:8)` (see QualType_print()).
///
/// \param t A type whose canonical type is an anonymous structure, union or enumeration type.
/// \param where The place, `file:line:column`; it must outlive the type.
void TagType_setWhere(QualType t, const char *where);

/// \param t A type whose canonical type is a structure, union or enumeration type (a TY_ALIGNED
///   one looked through).
/// \return the declaration TagType_setDecl() gave it, or NULL.
struct Decl *TagType_decl(QualType t);

/// Give a structure, union or enumeration type the declaration that made it (see Decl.h), so
/// that the type leads back to it. The table does not look at it.
///
/// \param t A type whose canonical type is a structure, union or enumeration type (a TY_ALIGNED
///   one looked through).
/// \param decl The declaration.
void TagType_setDecl(QualType t, struct Decl *decl);

/// \param t A type whose type object is a typedef (QualType_typeKind() is TY_TYPEDEF).
/// \return the type the typedef stands for, as given to TypeTable_typedef(), its sugar and
///   qualifiers kept, without the qualifiers of \p t itself.
QualType TypedefType_underlying(QualType t);

/// \param t A type.
/// \return whether \p t is named by a typedef with the attribute `warn_unused_result` (see
///   TypeTable_warnedTypedef()), or by a typedef or a `__typeof__` that stands for such a one.
bool QualType_warnsIfUnused(QualType t);

/// \param t A type whose type object is a `__typeof__` (QualType_typeKind() is TY_TYPEOF).
/// \return the type it stands for, its sugar and qualifiers kept, without the qualifiers of \p t
///   itself.
QualType TypeofType_underlying(QualType t);

/// The operand of a `__typeof__` of an expression whose type is variably modified: as that of
/// `sizeof`, it is evaluated, each time the declaration or type name that has the `__typeof__` is
/// reached (`__typeof__(*(i++, q)) x;` with `int (*q)[n]` increments `i`). The operand of any other
/// is not evaluated, and no type has it.
///
/// \param t A type, not what sugar stands for (QualType::type).
/// \return the expression, in its parentheses, in the compilation's arena; NULL for any other type.
struct Expr *Type_typeofOperand(const struct Type *t);

/// \param t A type.
/// \return whether it is written as a typedef name or a `__typeof__`, and not as what it stands
/// for.
bool QualType_isNamed(QualType t);

/// Complete an enumeration made by TypeTable_newEnum() with the values of its constants: set
/// its compatible integer type, size and alignment, and give back the type and value of each
/// constant.
///
/// The compatible type: with no negative value, the first of `unsigned int` and `unsigned long`
/// that holds every value, even if all fit `int`; with a negative value, the first of `int` and
/// `long`; a packed enumeration takes the first of the character type, `short`, `int` and
/// `long` (signed if a value is negative, unsigned otherwise). Beyond `long` the target decides,
/// as its reference compiler does: on the Linux targets `unsigned __int128` or `__int128`
/// (GCC: `{-1, 0xffffffffffffffffUL}` is `__int128`, 16/16), on the macOS targets `unsigned long
/// long` or `long long` (Clang: 8/8). On the Linux targets the type is chosen for GCC's values,
/// which differ from Clang's for a wrapped value (EnumValue::wrapped): after
/// `0xffffffffffffffffUL`, GCC's 2^64 makes the enumeration `unsigned __int128`. (Sema marks
/// the values wrapped only when implicit increments alone follow the first of them.)
///
/// The constants all have one type, by the rule of C23, which GCC 13 and the newer Clangs follow
/// in every mode: `int` if all the values fit `int`, else the enumeration's (`enum E { A = 1, B =
/// 0x100000000 }`: both `unsigned long`, so `sizeof(A) == sizeof(enum E)`). This is not
/// Clang 18's rule, which gives `int` to each constant that fits it, here `A`.
///
/// Beyond `long` the constants' types and values are Clang's on every target, whatever the
/// compatible type: `long long` or `unsigned long long`, with the values converted to it, so
/// truncated to 64 bits (`enum E { A = -1, B = 0xffffffffffffffffUL }` gives both type
/// `long long`, value -1; `enum F { C = (__int128)1 << 100 }` gives `C` type `unsigned long
/// long`, value 0). GCC gives them `__int128` or `unsigned __int128`.
///
/// \param tt The table that made \p en (must not be NULL).
/// \param en An enumeration type made by TypeTable_newEnum() and not completed (sugar and
///   qualifiers are looked through).
/// \param values The values of the constants, in order; may be NULL if \p count is 0.
/// \param count The number of constants.
/// \param packed Whether the enumeration has the `packed` attribute.
/// \param alignedAttr 0, or the N of `aligned(N)` on the definition, the largest of several (see
///   EnumType_align()); at most TYPE_MAX_ALIGN.
/// \param constTypes Receives the type of each constant (\p count of them; may be NULL if
///   \p count is 0).
/// \param constValues Receives the value of each constant, converted to its type (\p count of
///   them; may be NULL if \p count is 0).
/// \param warning Receives the text of the warning Clang gives, if it gives one, `enumeration
///   values exceed range of largest integer` (a negative value with one above the range of
///   `long long`); nothing is appended otherwise (initialized, must not be NULL).
void TypeTable_completeEnum(
    TypeTable *tt,
    QualType en,
    const EnumValue *values,
    size_t count,
    bool packed,
    unsigned alignedAttr,
    QualType *constTypes,
    EnumValue *constValues,
    StringBuffer *warning);

/// Complete an enumeration made by TypeTable_newEnum() whose `mode` attribute gives its
/// compatible integer type, as Clang does: the type has the size and alignment of
/// \p compatible (raised or lowered on the macOS targets by `aligned`, see EnumType_align()).
/// The constants have type `int` if all their values fit it, else all the type \p compatible,
/// the values converted to it; but if \p compatible is narrower than `int`, those that fit `int`
/// keep that type and their values (GCC rejects such an enumeration).
///
/// \param tt The table that made \p en (must not be NULL).
/// \param en An enumeration type made by TypeTable_newEnum() and not completed.
/// \param compatible A built-in integer type other than `_Bool`, unqualified.
/// \param values The values of the constants, in order; may be NULL if \p count is 0.
/// \param count The number of constants.
/// \param alignedAttr As for TypeTable_completeEnum().
/// \param constTypes Receives the type of each constant (\p count of them).
/// \param constValues Receives the value of each constant, converted to its type.
void TypeTable_completeEnumWithType(
    TypeTable *tt,
    QualType en,
    QualType compatible,
    const EnumValue *values,
    size_t count,
    unsigned alignedAttr,
    QualType *constTypes,
    EnumValue *constValues);

/// \param t A type whose canonical type is a complete enumeration type (a TY_ALIGNED one looked
///   through).
/// \return its compatible integer type, a built-in type, unqualified.
QualType EnumType_compatibleType(QualType t);

/// Give an enumeration with a fixed underlying type an `aligned(N)` attribute (written after
/// `enum` or after its body, on any of its declarations): on the macOS targets, as Clang does,
/// its alignment becomes the largest N given so far, raising or lowering that of its underlying
/// type; GCC, the reference of the Linux targets, ignores the attribute there ("type attributes
/// ignored after type is already defined"), and so does subc.
///
/// \param tt The table that made \p en (must not be NULL).
/// \param en An enumeration type made by TypeTable_newFixedEnum().
/// \param alignedAttr The N, a power of two, at most TYPE_MAX_ALIGN.
void TypeTable_alignFixedEnum(TypeTable *tt, QualType en, unsigned alignedAttr);

/// \param t A type whose canonical type is an enumeration type (a TY_ALIGNED one looked
///   through).
/// \return whether it has a fixed underlying type (see TypeTable_newFixedEnum()).
bool EnumType_isFixed(QualType t);

/// \param t A type whose canonical type is an enumeration type with a fixed underlying type (a
///   TY_ALIGNED one looked through).
/// \return the underlying type as given to TypeTable_newFixedEnum(), its sugar kept, unqualified.
QualType EnumType_fixedType(QualType t);

/// \param t A type whose canonical type is a complete enumeration type (a TY_ALIGNED one looked
///   through).
/// \return the alignment of the enumeration type (not of a TY_ALIGNED type over it): that of its
///   compatible type, except that on the macOS targets `aligned(N)` on the definition sets it to
///   N, raising or lowering, as Clang does (4/16 for `aligned(16)`, 4/1 for `aligned(1)`); GCC,
///   the reference of the Linux targets, ignores the attribute there (4/4), and so does subc.
unsigned EnumType_align(QualType t);

/// The alignment of an object (a variable) of type \p t with the given attributes on its
/// declaration: `aligned(N)` sets it, raising or lowering (`int o __attribute__((aligned(1)))`
/// has alignment 1 in both GCC and Clang); `_Alignas(N)` raises it, the type's or the
/// attribute's, never lowers it (lowering is a constraint violation that is not reported here).
///
/// \param tt The table (must not be NULL).
/// \param t A complete object type, or an array of unknown bound.
/// \param alignedAttr 0, or the N of `aligned(N)` (Target::defaultAttributeAligned for
///   `aligned` without an argument); the largest of several; at most TYPE_MAX_ALIGN.
/// \param alignAs 0, or the value of `_Alignas`; the largest of several; at most
///   TYPE_MAX_ALIGN.
/// \return the alignment in bytes.
unsigned TypeTable_objectAlign(TypeTable *tt, QualType t, unsigned alignedAttr, unsigned alignAs);

/// Append \p t to \p out, spelled as Clang spells it in diagnostics, without the quotes:
/// `const int *`, `size_t`, `int (*)(char)`, `struct S`, `int[3]`, `_Complex float`. A TY_ALIGNED
/// type is spelled as its underlying type. An anonymous record or enumeration is `struct (unnamed
/// struct at t.c:1:8)` where TagType_setWhere() gave it a place, else `struct (unnamed struct)`.
/// An atomic type is `_Atomic(T)`, its qualifiers before it and T as written, also in what
/// QualType_printQuoted() adds after "aka". The bound of a variable length array is spelled as its
/// expression (see TypeTable_setSizeExprPrinter()), that of a `[*]` array `*`.
///
/// \param t A type.
/// \param out Receives the text (initialized, must not be NULL).
void QualType_print(QualType t, StringBuffer *out);

/// Append the spelling of a type without its outermost typedefs and `typeof`s, down to a type that
/// is none; what is inside keeps its own (`T *` stays `T *`), as Clang's `desugaredQualType`.
/// Qualifiers of a typedef of an array go to its elements. An unnamed structure, union or
/// enumeration is the typedef name that names it, or `struct (unnamed at t.c:1:8)`.
///
/// \param type A type.
/// \param out Receives the text (initialized, must not be NULL).
void QualType_printDesugared(QualType type, StringBuffer *out);

/// Append a declaration of type \p t to \p out, spelled as QualType_print() does: for a pointer to
/// `int[3]` and the declarator `f(int)`, that of a function that returns it, `int (*f(int))[3]`.
///
/// \param t A type.
/// \param declarator The declarator that \p t is the type of, a name first (must not be NULL).
/// \param out Receives the text (initialized, must not be NULL).
void QualType_printDeclaration(QualType t, const char *declarator, StringBuffer *out);

/// \param decl The first declaration of a tag (see TagType_decl(); never NULL).
/// \return whether the tag still names its type where a type name is to be used.
typedef bool (*TagNameTest)(const struct Decl *decl);

/// Append \p t to \p out as a type name of GNU C that names the same type: spelled as
/// QualType_print() does, with the typedef names it was declared with, but with `__typeof__` looked
/// through, a variable bound as `[*]` (which only a parameter may have), and the structure of the
/// target's `__builtin_va_list`, which has no name in C, by that name. Alignments given by typedefs
/// are in their names alone. No type name of a function type with `noreturn` is C to both GCC and
/// Clang: one that has it outside of a typedef name is not written as C, but as QualType_print()
/// writes it. The other attributes of function types, which the types do not have, are left out.
///
/// \param t A type.
/// \param isNamed Tells which tags can be named (must not be NULL).
/// \param out Receives the text (initialized, must not be NULL).
/// \return false if the spelling is no C: it has a structure, union or enumeration without a tag,
///   written `struct (unnamed)`, or with one that \p isNamed refuses, or the attribute `noreturn`.
bool QualType_printTypeName(QualType t, TagNameTest isNamed, StringBuffer *out);

/// Append the canonical type of \p t to \p out as Clang prints it where a diagnostic shows a
/// declaration's type: an anonymous record or enumeration is the typedef name that names it, `T`,
/// or `struct (unnamed at t.c:1:8)`, not `struct (unnamed struct at t.c:1:8)` as for a type written
/// in the program.
///
/// \param t A type.
/// \param out Receives the text (initialized, must not be NULL).
void QualType_printCanonical(QualType t, StringBuffer *out);

/// Append \p t to \p out quoted as Clang quotes a type in diagnostics: `'int'`, and when typedef
/// sugar hides a different spelling, the type without it: `'size_t' (aka 'unsigned long')`,
/// `'size_t *' (aka 'unsigned long *')`. As in Clang, __builtin_va_list is not looked through,
/// nor the typedef that names an anonymous record or enumeration.
///
/// \param t A type.
/// \param out Receives the text (initialized, must not be NULL).
void QualType_printQuoted(QualType t, StringBuffer *out);

/// Append the type of a parameter written as an array, quoted as QualType_printQuoted() does, with
/// what is written in its brackets: `'int[const static 3]'` for `int a[static const 3]`. Of an
/// array of unknown bound Clang leaves that out: `'int[]'` for `int a[const]`.
///
/// \param t A type whose canonical type is an array type.
/// \param quals The qualifiers (QUAL_*) in the brackets.
/// \param isStatic Whether `static` is in the brackets.
/// \param out Receives the text (initialized, must not be NULL).
void QualType_printQuotedParam(QualType t, unsigned quals, bool isStatic, StringBuffer *out);

#endif // TYPE_H
