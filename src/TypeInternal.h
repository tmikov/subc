#ifndef TYPEINTERNAL_H
#define TYPEINTERNAL_H

/// \file TypeInternal.h
/// The representation of the types of a TypeTable, shared by the files that implement Type.h.
/// Nothing else may include it, but the unit tests (for TypeTable_setDegenerateHash()).

#include "RecordLayout.h"

/// A type. Made only by the table; never changed once made, except a record or an enumeration
/// when it is completed, an enumeration with a fixed underlying type by `aligned` (see
/// TypeTable_alignFixedEnum()), and where an anonymous tag is declared (TagType_setWhere()).
typedef struct Type {
  /// The kind; selects the member of \c u.
  TypeKind kind;
  /// The next type made with the same structure hash (see TypeTable::unique_), or NULL.
  const struct Type *hashNext;
  /// The canonical form: {this type, 0} for a canonical type.
  QualType canon;
  /// The size in bytes of a built-in, complex or pointer type, and of a complete record or
  /// enumeration; 0 for the others, whose size is computed from their parts (an atomic type may
  /// be made before the type it wraps is completed).
  uint64_t size;
  /// The alignment in bytes, for the same types as \c size.
  unsigned align;
  /// Of a pointer, array, function or atomic type, whether it is variably modified (see
  /// QualType_isVariablyModified()); false for the others.
  bool variablyModified;
  /// Of an array type, whether it is one of variable length, or of constant length of such (see
  /// QualType_isVariableArray()); false for the others.
  bool variableArray;
  /// Whether \c variablyModified is so for a bound that is no constant for Clang either (not
  /// ARRAY_BOUND_NOT_COMPUTED).
  bool surelyModified;
  /// Whether \c variableArray is, likewise.
  bool surelyVariable;
  /// Of a canonical variably modified type, whether its bounds are known to have no error (see
  /// QualType_setBoundsChecked()).
  bool boundsChecked;
  /// Of a variably modified type, what TypeTable_passedParam() made of it without qualifiers; a
  /// NULL type if it was not asked yet.
  QualType passed;
  /// The error in it: TYPE_ERROR_WRITTEN for an ARRAY_BOUND_ERROR array, that of the mark for a
  /// type made by TypeTable_withError(), and for any other the strongest of what it is made of.
  TypeError error;
  /// What the kind needs.
  union {
    /// TY_COMPLEX.
    struct {
      /// The built-in real or integer element type.
      const struct Type *elem;
    } complex;
    /// TY_POINTER and TY_BLOCK_POINTER.
    struct {
      /// The type pointed to (a function type for a block pointer), sugar and qualifiers
      /// kept.
      QualType pointee;
    } pointer;
    /// TY_ARRAY.
    struct {
      /// The table that made it, to make its qualified forms and spell its bound.
      TypeTable *table;
      /// The element type, sugar and qualifiers kept.
      QualType elem;
      /// The kind of bound.
      ArrayBound bound;
      /// The number of elements of an ARRAY_BOUND_CONSTANT array; 0 for the others.
      uint64_t size;
      /// The size expression of an array whose bound has one (ArrayBound_hasOrigin()), or of an
      /// ARRAY_BOUND_CONSTANT one of arrays of variable length, if it was made with it, valid as
      /// long as the type; NULL for the others.
      const void *sizeExpr;
      /// For an array of such a bound, or one with a \c sizeExpr: the one made by TypeTable_array()
      /// that this one is a form of (itself, or the one whose qualified or canonical form it is);
      /// NULL for the other bounds.
      const struct Type *boundOrigin;
      /// Of a canonical array, what is known of its size (ArraySizeState), computed when first
      /// asked for, so that a query on N nested arrays costs O(N) once and O(1) after.
      unsigned char sizeState;
      /// Of a canonical array without a constant size, whether it is known to be complete, for the
      /// same reason: what is complete stays so.
      bool isComplete;
      /// Of such an array, whether its elements are too large.
      bool elemTooLarge;
      /// Of a canonical array whose ArraySizeState is ARRAY_SIZE_KNOWN, its size in bytes.
      uint64_t byteSize;
      /// Its alignment in bytes, for the same arrays.
      unsigned byteAlign;
      /// Whether the array leaves out the alignment that an `aligned` typedef gave its elements,
      /// so that it is aligned as their type without it (see TypeTable_declaredArray()). Only of
      /// an array whose element's canonical type is TY_ALIGNED, with another alignment than the
      /// type under it.
      bool elemAlignLeftOut;
    } array;
    /// TY_FUNCTION.
    struct {
      /// The return type, sugar and qualifiers kept.
      QualType ret;
      /// The adjusted parameter types, in the arena; NULL if there are none.
      const QualType *params;
      /// The number of parameters.
      size_t count;
      /// Whether the parameters end in `...`.
      bool variadic;
      /// Whether it has a prototype.
      bool prototyped;
      /// Whether a call of it does not return (see Type_isNoReturn()).
      bool noReturn;
    } function;
    /// TY_STRUCT, TY_UNION and TY_ENUM.
    struct {
      /// The tag, or NULL for an anonymous one.
      const UniqString *tag;
      /// Whether it is complete.
      bool complete;
      /// Whether a complete record is too large (see QualType_isTooLarge()).
      bool tooLarge;
      /// The members of a complete record, in the arena.
      const RecordMember *members;
      /// The offset of each member, in bits.
      const uint64_t *bitOffsets;
      /// The number of members.
      size_t memberCount;
      /// The compatible integer type of a complete enumeration, a built-in type; NULL for a
      /// record or an incomplete enumeration.
      const struct Type *compatible;
      /// The fixed underlying type of an enumeration made by TypeTable_newFixedEnum(), its
      /// sugar kept; a NULL type for any other.
      QualType fixed;
      /// 0, or the largest `aligned(N)` given to an enumeration with a fixed underlying type
      /// (see TypeTable_alignFixedEnum()).
      unsigned fixedAligned;
      /// Whether a complete record is invalid (see TypeTable_completeInvalidRecord()).
      bool invalid;
      /// Whether a complete union is transparent (see RecordType_setTransparentUnion()).
      bool transparent;
      /// Whether a complete record's definition has the `packed` attribute.
      bool packed;
      /// Whether a member of a complete record holds a value (see QualType_holdsValue()).
      bool holdsValue;
      /// Where an anonymous tag is declared, as diagnostics print it (see TagType_setWhere());
      /// NULL if not given.
      const char *where;
      /// The typedef name that names an anonymous tag (see TagType_setTypedefName()); NULL for
      /// none.
      const UniqString *typedefName;
      /// The declaration that made it (see TagType_setDecl()); NULL until one is set.
      struct Decl *decl;
    } tag;
    /// TY_ATOMIC.
    struct {
      /// The target, whose rule the size and the alignment follow (see AtomicType_sizeFrom()).
      const Target *target;
      /// The type it wraps, sugar kept: neither qualified nor an array, a function or an atomic
      /// type.
      QualType value;
    } atomic;
    /// TY_ALIGNED.
    struct {
      /// The table that made it, to make its qualified forms.
      TypeTable *table;
      /// The canonical, unqualified type it gives an alignment, never itself TY_ALIGNED.
      const struct Type *underlying;
      /// The alignment in bytes.
      unsigned align;
    } aligned;
    /// TY_TYPEDEF.
    struct {
      /// The name.
      const UniqString *name;
      /// The type it stands for, sugar and qualifiers kept.
      QualType underlying;
      /// 0, or the alignment its `aligned` attribute gave it.
      unsigned align;
      /// Whether an unused result of this type is worth a warning (see QualType_warnsIfUnused()).
      bool warnsIfUnused;
      /// Whether it is the table's __builtin_va_list, which diagnostics do not look through.
      bool isBuiltinVaList;
    } typedef_;
    /// TY_TYPEOF.
    struct {
      /// The type named, sugar and qualifiers kept.
      QualType underlying;
      /// For `__typeof__` of an expression, the expression in its parentheses as Clang prints
      /// it; NULL for a type name.
      const char *exprText;
      /// The expression, if its type is variably modified (see Type_typeofOperand()); else NULL.
      struct Expr *operand;
      /// Whether it is no `__typeof__`, but a mark on the type, which it is printed as (see
      /// TypeTable_withError()); Type::error tells which.
      bool isErrorMark;
    } typeof_;
  } u;
} Type;

/// \param t A type.
/// \return whether \p t is sugar that names another type: a typedef or `__typeof__`.
static inline bool Type_isNamingSugar(const Type *t) {
  return t->kind == TY_TYPEDEF || t->kind == TY_TYPEOF;
}

/// \param t A typedef or `__typeof__` type (see Type_isNamingSugar()).
/// \return the type it names, sugar and qualifiers kept.
static inline QualType Type_namedType(const Type *t) {
  return t->kind == TY_TYPEDEF ? t->u.typedef_.underlying : t->u.typeof_.underlying;
}

/// \param t A type.
/// \return the canonical type of \p t, looking through a TY_ALIGNED type, without qualifiers.
static inline const Type *QualType_canonBase(QualType t) {
  const Type *c = t.type->canon.type;
  return c->kind == TY_ALIGNED ? c->u.aligned.underlying : c;
}

/// \param bound The bound of an array.
/// \return whether each array of that bound is a type of its own, with a size expression.
static inline bool ArrayBound_hasOrigin(ArrayBound bound) {
  return bound == ARRAY_BOUND_VARIABLE || bound == ARRAY_BOUND_NOT_COMPUTED ||
      bound == ARRAY_BOUND_ERROR;
}

/// \param t A type.
/// \return \p t with the typedef and typeof sugar at its top removed, the qualifiers merged; a
///   TY_ALIGNED type is not looked through.
static inline QualType QualType_desugarTop(QualType t) {
  while (Type_isNamingSugar(t.type)) {
    QualType u = Type_namedType(t.type);
    t = (QualType){u.type, u.quals | t.quals};
  }
  return t;
}

/// \param target A target.
/// \return whether layout follows GCC on \p target, where GCC and Clang differ: true on the
///   Linux targets, false on the macOS targets, which follow Clang.
static inline bool followsGcc(const Target *target) {
  return target->os == TARGET_SYS_LINUX;
}

/// The size of an atomic type: that of the wrapped type, but on the macOS targets 1 for a type of
/// size 0, and a power of two up to 16.
///
/// \param target The target.
/// \param size The size in bytes of the wrapped type.
/// \return the size in bytes of the atomic type.
uint64_t AtomicType_sizeFrom(const Target *target, uint64_t size);

/// The alignment of an atomic type. On the Linux targets a size of 1, 2, 4, 8 or 16 raises the
/// alignment to itself, and any other leaves that of the wrapped type. On the macOS targets the
/// alignment is the size of the atomic type for a wrapped type of size 1 to 16, whatever the
/// alignment of that type, which is kept only for the other sizes.
///
/// \param target The target.
/// \param size The size in bytes of the wrapped type.
/// \param align The alignment in bytes of the wrapped type as named: what an `aligned` typedef
///   gave it counts.
/// \return the alignment in bytes of the atomic type.
unsigned AtomicType_alignFrom(const Target *target, uint64_t size, unsigned align);

/// The alignment of the elements of an array whose element type is an atomic type of an `aligned`
/// typedef. An array needs elements whose size is a multiple of their alignment, so on the Linux
/// targets a typedef's alignment that the size, at most 16, is no multiple of is left out, as GCC
/// does there. (On the macOS targets the alignment never depends on the typedef for these sizes.)
///
/// \param target The target.
/// \param size The size in bytes of the wrapped type.
/// \param align The alignment in bytes that the typedef gave it.
/// \param natural Its alignment in bytes without the typedef's.
/// \return the alignment in bytes of the elements.
unsigned
AtomicType_elementAlignFrom(const Target *target, uint64_t size, unsigned align, unsigned natural);

/// \param tt The table.
/// \param kind A kind whose types are made unique by \p inner alone.
/// \param inner The type it is derived from, or names.
/// \return the key in TypeTable::unique_ of the type of kind \p kind over \p inner.
uintptr_t TypeTable_derivedKey(const TypeTable *tt, TypeKind kind, QualType inner);

/// \param tt The table.
/// \param key The hash of \p probe.
/// \param probe A type with the structure to look for.
/// \return the type of the table with the structure of \p probe, or NULL if there is none.
const Type *TypeTable_findUnique(TypeTable *tt, uintptr_t key, const Type *probe);

/// Copy \p probe into the arena and record it as the type with its structure.
///
/// \param tt The table.
/// \param key The hash of \p probe.
/// \param probe The type, not yet in the table; its \c canon is {NULL, 0} if the copy is to be
///   canonical.
/// \return the copy.
const Type *TypeTable_insertUnique(TypeTable *tt, uintptr_t key, const Type *probe);

/// \param tt The table.
/// \param kind The kind.
/// \return a new type in the table's arena, zeroed but for \p kind, canonical, in no structure
///   hash (for the built-in typedefs, see TypeBuiltin.c).
Type *TypeTable_allocType(TypeTable *tt, TypeKind kind);

/// \param tt The table.
/// \param underlying A canonical, unqualified type, not TY_ALIGNED.
/// \param align The alignment.
/// \return the TY_ALIGNED type of \p underlying with \p align, unique per type and alignment.
const Type *TypeTable_alignedType(TypeTable *tt, const Type *underlying, unsigned align);

/// \param tt The table.
/// \param array An array type.
/// \param elem An element type.
/// \return the form of \p array with the element \p elem: an array of the same bound, that leaves
///   out the alignment an `aligned` typedef gave its elements if \p array does. The form of a
///   variable length array is the same array, with its size expression, of another element type.
///   The form is unique per array and element, and \p array itself if \p elem is its element.
const Type *TypeTable_arrayForm(TypeTable *tt, const Type *array, QualType elem);

/// \param t A canonical type, unqualified: a complete object type or an array of unknown bound.
/// \return its alignment in bytes.
unsigned Type_canonAlign(const Type *t);

/// \param t A canonical type, unqualified.
/// \return whether it is a complete object type.
bool Type_canonIsComplete(const Type *t);

/// For tests: make every type that the table makes unique by its structure share one key of
/// TypeTable::unique_, so that every lookup compares structures (see sameStructure() in
/// Type.c). Call it right after TypeTable_init().
///
/// \param tt The table, which has made no such type yet.
void TypeTable_setDegenerateHash(TypeTable *tt);

#endif // TYPEINTERNAL_H
