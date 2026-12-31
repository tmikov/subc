#ifndef ATTR_H
#define ATTR_H

/// \file Attr.h
/// Attr - the GNU attributes (`__attribute__((...))`) the compiler proper knows, and the
/// attributes of a declaration as the parser hands them to sema.
///
/// The table (attrs.def) holds every GNU attribute name Clang 18 knows on subc's targets, what
/// each can be on and which arguments it takes, and what subc does with each (AttrAction): it acts
/// on some, drops the others once they are checked, gives Clang's `'x' attribute ignored` for
/// those Clang knows only in other languages, and rejects with an error of its own those that
/// change the layout or the representation of a type and that it does not implement. A name that
/// is not in the table, or that exists only for another architecture, is Clang's `unknown
/// attribute 'x' ignored`.
///
/// A declaration's attributes are kept in AttrList: the `_Alignas` specifiers are among them,
/// as Clang keeps them, so that the attributes of a declaration are handled in Clang's order.

#include "IdentTable.h"
#include "SourceBuffer.h"
#include "StringRef.h"
#include "Target.h"

#include <stdbool.h>

struct Expr;

/// What an attribute is, for the attributes subc acts on.
typedef enum AttrKind {
  /// A name Clang does not know on the target: `unknown attribute 'x' ignored`.
  ATTR_UNKNOWN,
  /// A known attribute subc does not act on: see AttrInfo::action.
  ATTR_OTHER,
  /// `aligned` or `aligned(N)`: AttrArg::expr.
  ATTR_ALIGNED,
  /// `packed`.
  ATTR_PACKED,
  /// `noreturn`.
  ATTR_NORETURN,
  /// `deprecated`, `deprecated("message")`, `deprecated("message", "replacement")`:
  /// AttrArg::string is the message.
  ATTR_DEPRECATED,
  /// `unavailable` or `unavailable("message")`: AttrArg::string is the message.
  ATTR_UNAVAILABLE,
  /// `unused`.
  ATTR_UNUSED,
  /// `may_alias`.
  ATTR_MAY_ALIAS,
  /// `transparent_union`.
  ATTR_TRANSPARENT_UNION,
  /// `gnu_inline`: GNU89 `extern inline`.
  ATTR_GNU_INLINE,
  /// `overloadable`: Clang's overloading of functions in C.
  ATTR_OVERLOADABLE,
  /// `mode(M)`: AttrArg::ident.
  ATTR_MODE,
  /// `ms_struct` (ATTR_REJECT): Microsoft's layout of a record, which subc does not implement;
  /// on anything but a record, Clang's warning.
  ATTR_MS_STRUCT,
  /// A calling convention, such as `cdecl` or `ms_abi`: a part of a function type, which subc
  /// checks and drops.
  ATTR_CALLING_CONV,
  /// `nocf_check`, a part of a function type under `-fcf-protection`: subc does not have that
  /// option, and Clang without it warns wherever a type takes the attribute, on every target;
  /// elsewhere it is an attribute of x86-64 (see Sema_isKnownAttr()).
  ATTR_NOCF_CHECK,
  /// `cleanup(f)`: the function to call when an object of a block goes out of scope.
  ATTR_CLEANUP,
  /// `section("name")`.
  ATTR_SECTION,
  /// `malloc`, `alloc_size`, `alloc_align` or `assume_aligned`, of a function that returns a
  /// pointer.
  ATTR_POINTER_RESULT,
  /// `returns_nonnull`, of a function that returns a pointer.
  ATTR_RETURNS_NONNULL,
  /// `nonnull` or `nonnull(N, ...)`, of a function or a parameter: what sema makes of it is in
  /// DeclExtra::nonNull.
  ATTR_NONNULL,
  /// `sentinel`, `sentinel(N)` or `sentinel(N, 1)`, of a variadic function or a pointer to one:
  /// what sema makes of it is in DeclExtra::sentinel.
  ATTR_SENTINEL,
  /// `alias("target")`.
  ATTR_ALIAS,
  /// `ifunc("resolver")`.
  ATTR_IFUNC,
  /// `weak`.
  ATTR_WEAK,
  /// `weak_import`, of a declaration that is no definition.
  ATTR_WEAK_IMPORT,
  /// `weakref` or `weakref("target")`.
  ATTR_WEAKREF,
  /// `tls_model("model")`.
  ATTR_TLS_MODEL,
  /// `pure`.
  ATTR_PURE,
  /// `const` or `__const`.
  ATTR_CONST,
  /// `warn_unused_result`.
  ATTR_WARN_UNUSED_RESULT,
  /// `naked`: a function of assembly alone, which subc rejects if it has a body.
  ATTR_NAKED,
  /// `used`.
  ATTR_USED,
  /// `fallthrough` on an empty statement.
  ATTR_FALLTHROUGH,
  /// `musttail` on a `return`, which subc rejects.
  ATTR_MUSTTAIL,
  /// `always_inline` or `noinline`, of a function; Clang's warning on a statement.
  ATTR_INLINE_HINT,
  /// `nomerge`, of a function, an object or a statement.
  ATTR_NOMERGE,
  /// `opencl_unroll_hint` on a loop.
  ATTR_UNROLL_HINT,
  /// `flag_enum`: the constants of the enumeration are the bits of a set.
  ATTR_FLAG_ENUM,
  /// `enum_extensibility(open)` or `(closed)`: AttrArg::ident.
  ATTR_ENUM_EXTENSIBILITY,
  /// `_Alignas(N)` or `_Alignas(type-name)` among declaration specifiers.
  ATTR_ALIGNAS,
} AttrKind;

/// What subc does with a known attribute.
typedef enum AttrAction {
  /// Acts on it (the kinds after ATTR_OTHER).
  ATTR_ACT,
  /// Drops it once what it is on and the number of its arguments are checked.
  ATTR_DROP,
  /// As ATTR_DROP, with Clang's warning `'x' attribute ignored` where a declaration has it:
  /// Clang knows it only in another language (C++, CUDA, Objective-C, OpenCL, ...).
  ATTR_IGNORE,
  /// An error of subc's own, `'x' attribute is not supported`: it changes the layout or the
  /// representation of a type (vector types, `ms_struct`), and subc does not implement it; the
  /// declaration is invalid. A vector type attribute is reported where it is written,
  /// `ms_struct` where it applies to a record.
  ATTR_REJECT,
} AttrAction;

/// Flags of AttrInfo.
enum {
  /// GCC knows the attribute (Clang's isKnownToGCC(): it has a GCC spelling in Attr.td).
  ATTR_FLAG_GCC = 1,
  /// Clang handles it as a type attribute where a type name has it: no `'x' attribute ignored
  /// when parsing type` there.
  ATTR_FLAG_TYPE = 2,
  /// It exists only on x86-64 (a target-specific attribute).
  ATTR_FLAG_X86_64 = 4,
  /// It exists only on AArch64 (a target-specific attribute).
  ATTR_FLAG_AARCH64 = 8,
  /// Clang keeps it on a function declaration (it is not dropped by its checks there), which
  /// matters to an attribute added after the definition.
  ATTR_FLAG_KEPT_FUNCTION = 16,
  /// Clang keeps it on an object declaration.
  ATTR_FLAG_KEPT_OBJECT = 32,
  /// Clang parses its arguments with a parser of its own that subc does not have: they are
  /// skipped as balanced tokens and not counted.
  ATTR_FLAG_SKIP_ARGS = 64,
  /// An identifier written as its first argument is the argument, not an expression.
  ATTR_FLAG_IDENT = 128,
  /// An identifier written as any of its arguments is the argument, not an expression.
  ATTR_FLAG_IDENTS = 256,
  /// Clang ignores it wherever it is, without a word.
  ATTR_FLAG_SILENT = 512,
  /// A calling convention of x86-64.
  ATTR_FLAG_CALL_X86_64 = 1024,
  /// A calling convention of AArch64.
  ATTR_FLAG_CALL_AARCH64 = 2048,
  /// Its arguments are expressions that are not evaluated.
  ATTR_FLAG_UNEVALUATED = 4096,
  /// Its arguments are expressions that Clang parses after the declaration if it follows the
  /// declarator of a function, whose parameters are then in scope.
  ATTR_FLAG_LATE = 8192,
  /// Its arguments are expressions in which the parameters of the function whose declarator it
  /// follows are in scope.
  ATTR_FLAG_PARAMS = 16384,
};

/// The declarations and the statements an attribute can be on (AttrSubjects::on), and what a
/// declaration or a statement is, as the subjects of Clang's Attr.td tell them apart: most are
/// several of them.
enum {
  /// A function.
  ATTR_ON_FUNCTION = 1,
  /// What has a function type with a prototype, or a type pointer (or block pointer) to one.
  ATTR_ON_PROTOTYPED = 2,
  /// An `inline` function.
  ATTR_ON_INLINE = 4,
  /// What has a function type or a type pointer to function.
  ATTR_ON_FUNCTION_LIKE = 8,
  /// An object or a parameter.
  ATTR_ON_VAR = 16,
  /// An object with automatic storage duration.
  ATTR_ON_AUTOMATIC = 32,
  /// An object with static storage duration.
  ATTR_ON_STATIC = 64,
  /// An object with thread storage duration.
  ATTR_ON_THREAD = 128,
  /// A parameter.
  ATTR_ON_PARAM = 256,
  /// A member of a structure or union.
  ATTR_ON_FIELD = 512,
  /// A member that is a bit-field.
  ATTR_ON_BIT_FIELD = 1024,
  /// A typedef name.
  ATTR_ON_TYPEDEF = 2048,
  /// A structure or union.
  ATTR_ON_RECORD = 4096,
  /// A structure.
  ATTR_ON_STRUCT = 8192,
  /// An enumeration.
  ATTR_ON_ENUM = 16384,
  /// Any statement.
  ATTR_ON_STMT = 32768,
  /// An empty statement.
  ATTR_ON_NULL_STMT = 65536,
  /// A statement labeled `case` or `default`.
  ATTR_ON_CASE_STMT = 131072,
  /// A `return` statement.
  ATTR_ON_RETURN_STMT = 262144,
  /// A `for`, `while` or `do` statement.
  ATTR_ON_LOOP_STMT = 524288,
  /// All of those of statements.
  ATTR_ON_STATEMENTS = ATTR_ON_STMT | ATTR_ON_NULL_STMT | ATTR_ON_CASE_STMT | ATTR_ON_RETURN_STMT |
      ATTR_ON_LOOP_STMT,
};

/// What an attribute can be on (the `Subjects` of Clang's Attr.td).
typedef struct AttrSubjects {
  /// What it can be on (ATTR_ON_* bits): one of them must be what the declaration or the statement
  /// is.
  unsigned on;
  /// Whether it is an error elsewhere, not a warning.
  bool isError;
  /// What Clang's diagnostic says it `only applies to`; NULL if it can be on every declaration.
  const char *text;
} AttrSubjects;

enum {
  /// AttrInfo::maxArgs of an attribute that takes any number of arguments.
  ATTR_ARGS_MANY = 255,
  /// AttrInfo::stringArgs of one whose arguments are all string literals.
  ATTR_STRINGS_ALL = 255,
};

/// An attribute of the table.
typedef struct AttrInfo {
  /// The name, normalized (`packed`, not `__packed__`).
  const char *name;
  /// The kind (AttrKind): ATTR_OTHER, or one of the kinds subc acts on.
  unsigned char kind;
  /// What subc does with it (AttrAction).
  unsigned char action;
  /// The fewest arguments it takes.
  unsigned char minArgs;
  /// The most arguments it takes, or ATTR_ARGS_MANY.
  unsigned char maxArgs;
  /// Which of its arguments are string literals: bit N for argument N, or ATTR_STRINGS_ALL.
  unsigned char stringArgs;
  /// What it can be on (see Attr_subjects()).
  unsigned char subjects;
  /// ATTR_FLAG_* bits.
  unsigned short flags;
} AttrInfo;

/// \param spelling The name of an attribute as written.
/// \return the name Clang looks up: `__x__` becomes `x` (four characters at least, as in Clang).
StringRef Attr_normalizeName(StringRef spelling);

/// \param spelling The name of an attribute as written (it is normalized, see
///   Attr_normalizeName()).
/// \param target The target (must not be NULL).
/// \return the table's entry for it, or NULL if Clang 18 does not know it on \p target.
const AttrInfo *Attr_lookup(StringRef spelling, const Target *target);

/// \param info An entry of the table (must not be NULL).
/// \return what it can be on.
const AttrSubjects *Attr_subjects(const AttrInfo *info);

/// \param info An entry of the table (must not be NULL).
/// \return whether it is only for statements.
bool Attr_isStatementOnly(const AttrInfo *info);

/// \return the number of entries of the table.
size_t Attr_tableSize(void);

/// \param i An index below Attr_tableSize().
/// \return the entry of the table at \p i; the table is sorted by name.
const AttrInfo *Attr_tableEntry(size_t i);

/// An argument of an attribute.
typedef struct AttrArg {
  /// Where it is; {NULL, NULL} for that of `_Alignas`.
  SMRange range;
  /// The identifier, for one taken as it is (see ATTR_FLAG_IDENT); NULL for anything else.
  const Ident *ident;
  /// The bytes of a string literal, in the compilation's arena (see AttrInfo::stringArgs);
  /// {NULL, 0} for anything else.
  StringRef string;
  /// The expression, NULL for anything else. That of `aligned` or `_Alignas` is in the
  /// compilation's arena; every other is in the arena of expressions (Sema::cur) and must not be
  /// read once its external declaration has ended, though the argument is still there. Those of
  /// `nonnull` and `sentinel` are NULL on a declaration (see DeclExtra::attrs): their values are in
  /// DeclExtra.
  struct Expr *expr;
} AttrArg;

/// One attribute of a declaration as parsed, in the compilation's arena with its arguments.
typedef struct Attr {
  /// The next one of its list, or NULL.
  struct Attr *next;
  /// The kind; ATTR_UNKNOWN for a name the table does not have.
  AttrKind kind;
  /// Its entry in the table; NULL for ATTR_UNKNOWN and ATTR_ALIGNAS.
  const AttrInfo *info;
  /// The name as written, which Clang's diagnostics show; NULL for ATTR_ALIGNAS.
  const Ident *name;
  /// The name, or the `_Alignas` keyword: where diagnostics about it point.
  SMLoc loc;
  /// The arguments, in order; NULL for none (see Attr_firstArg()).
  const AttrArg *args;
  /// The number of \c args: of those written, or 1, which is empty, for those that are skipped
  /// (see ATTR_FLAG_SKIP_ARGS).
  unsigned argCount;
  /// The list of `__attribute__` it was parsed in, numbered from 0 for each declarator: Clang
  /// handles the lists after a declarator from the last to the first (see
  /// Declarator::attrs).
  unsigned batch;
  /// Whether it is among declaration specifiers before any type specifier (GCC applies those
  /// last, see TypeTable_typeAligned()).
  bool beforeTypeSpec;
  /// Whether the warning about a `nocf_check` was given: one among the declaration specifiers has
  /// it once, with the first declarator.
  bool isReported;
  /// For `_Alignas(type-name)`: the alignment of the type, 0 if it is incomplete.
  unsigned typeAlign;
  /// For `_Alignas`: whether its operand is a type name; its argument is then empty.
  bool isType;
} Attr;

/// A list of attributes, in order. A list may be shared: the attributes of declaration
/// specifiers belong to every declarator of the declaration.
typedef struct AttrList {
  /// The first one, or NULL.
  Attr *first;
  /// The last one, or NULL.
  Attr *last;
} AttrList;

/// \param list The list to initialize, empty (must not be NULL).
void AttrList_init(AttrList *list);

/// Append an attribute.
///
/// \param list The list (must not be NULL).
/// \param a The attribute, in no list (must not be NULL).
void AttrList_append(AttrList *list, Attr *a);

/// Append the attributes of \p other, which is left empty.
///
/// \param list The list (must not be NULL).
/// \param other The attributes to move (must not be NULL).
void AttrList_appendList(AttrList *list, AttrList *other);

/// \param list A list (must not be NULL).
/// \param kind A kind.
/// \return whether an attribute of \p list is of kind \p kind.
bool AttrList_has(const AttrList *list, AttrKind kind);

/// \param list A list (must not be NULL).
/// \param kind A kind.
/// \return the first attribute of \p list of kind \p kind, or NULL.
const Attr *AttrList_find(const AttrList *list, AttrKind kind);

/// \param a An attribute (must not be NULL).
/// \return its first argument; one with every field zero if it has none, never NULL.
const AttrArg *Attr_firstArg(const Attr *a);

/// \param a The first one of the attributes to look at, those after it too (NULL for none).
/// \return whether one of them makes a function type one that does not return: `noreturn` without
///   an argument, which is an error.
bool Attr_hasNoReturn(const Attr *a);

/// \param list A list (must not be NULL).
/// \return whether an attribute of \p list is one subc rejects where it is written (see
///   ATTR_REJECT).
bool AttrList_hasRejected(const AttrList *list);

#endif // ATTR_H
