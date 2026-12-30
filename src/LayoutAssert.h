#ifndef LAYOUTASSERT_H
#define LAYOUTASSERT_H

/// \file LayoutAssert.h
/// LayoutAssert - the layout assertions and the bit-field objects of a parsed translation unit, for
/// tests: what subc gives as the layout, in C for a reference compiler to check.
///
/// The layout assertions (the driver's -Xsubc-layout-asserts) are C11 `_Static_assert`s on the
/// layout subc gave each type, on the types of the declarations and on the value and type of each
/// enumeration constant, to be appended to the translation unit's preprocessed text and compiled
/// by a reference compiler as preprocessed input, in GNU C. They use no macro, so no predefined
/// macro of the reference can change them.
///
/// The text starts with the line marker `# 1 "subc-assertions"`, so that a reference reports a
/// failed assertion at `subc-assertions:LINE`, apart from the lines of the translation unit.
/// Then one assertion per line, its message saying what it asserts:
///
///     _Static_assert(sizeof(X) == N, "sizeof X");
///     _Static_assert(_Alignof(X) == N, "_Alignof X");
///     _Static_assert(((enum E)-1 < 0) == B, "signedness enum E");
///     _Static_assert(__builtin_offsetof(X, path) == N, "offsetof X path");
///     _Static_assert(__builtin_types_compatible_p(X, T), "type X");
///     _Static_assert(__builtin_types_compatible_p(__typeof__(((X *)0)->path), T), "type X path");
///     _Static_assert(__builtin_types_compatible_p(X, T), "type X"); /* U */
///     _Static_assert(__builtin_types_compatible_p(X, X), "name X"); /* U */
///     extern __typeof__(T) NAME; /* type NAME */
///     extern __typeof__(T) NAME; /* type NAME: U */
///     extern __typeof__(NAME) NAME; /* name NAME: U */
///     _Static_assert((unsigned long long)(C) == 0x...ULL && ((C) <= 0) == B, "value C");
///     _Static_assert(_Generic(C, type: 1, default: 0), "clang: type C");
///
/// X is a type: `struct NAME`, `union NAME`, `enum NAME` or a typedef name. The types asserted,
/// in the order of their declarations: each structure, union and enumeration with a tag, at its
/// definition, and each typedef name, at its first declaration, unless the declaration is
/// invalid; the declarations sema made itself (the built-in typedefs) are left out, and so are
/// the tags declared in a prototype, which cannot be named afterwards. Each complete object type
/// (neither `void`, nor a function type, nor an incomplete type) gets its `sizeof` and its
/// `_Alignof`, and an enumeration with a tag its signedness. A structure or union also gets the
/// `__builtin_offsetof` of each named member that is not a bit-field, in layout order (a flexible
/// array member's offset too), and its type: the members of an anonymous member by their own
/// names, and the members of a named member whose type is an unnamed structure or union by their
/// path, `m.a` (`m[0].a` for an array of them, one `[0]` per dimension). A structure or union has
/// its members asserted once: through its tag; without one, through the first typedef name of it
/// (`__builtin_offsetof(R, a)`), else through the path of the first member of its type.
///
/// No member of an atomic structure can be named: that is undefined behavior (C11 6.5.2.3p5) and an
/// error in Clang (`-Watomic-access`). A value read from it, such as the right operand of a comma,
/// has the type without `_Atomic`, though. So the members of an unnamed structure or union that a
/// member has the atomic type of are asserted in the type of that value, X being a `__typeof__`,
/// with their offsets in it; in the path of the messages, a `@` stands for the value:
///
///     struct S { _Atomic(struct { int b; }) m; };
///                       __typeof__((0, ((struct S *)0)->m))        "offsetof struct S m@.b"
///     struct S { _Atomic(struct { int b; }) n[2]; };
///                       __typeof__((0, ((struct S *)0)->n[0]))     "offsetof struct S n[0]@.b"
///
/// An unnamed structure or union reached by none of these, but by a typedef name of an array of it,
/// a pointer to it or its atomic type, or as the type of an object or the element, target or value
/// of one, has its members asserted after everything else, by the first such declaration, X being
/// a `__typeof__`:
///
///     typedef struct { int b; } A[2][3];  __typeof__((*(A *)0)[0][0])  "offsetof A [0][0].b"
///     typedef struct { int b; } *P;       __typeof__(*(P)0)            "offsetof P *.b"
///     struct { int b; } v;                __typeof__(v)                "offsetof v b"
///     struct { int b; } *a[2];            __typeof__(*a[0])            "offsetof a [0]*.b"
///     typedef _Atomic(struct { int b; }) T;  __typeof__((0, *(T *)0))  "offsetof T @.b"
///     _Atomic(struct { int b; }) *p;      __typeof__((0, *p))          "offsetof p *@.b"
///
/// In its messages, and in the comments of the bit-field objects below, it is called by the name
/// declared, and the path starts with a `[0]` for each array, a `*` for each pointer and a `@` for
/// each atomic type on the way from the name to the structure, from the outermost, and a `.`. One
/// reached only through a member that is a pointer to it, or through the return type or a
/// parameter of a function, has no member asserted.
///
/// T is the type as declared, by the typedef names it was declared with (see
/// QualType_printTypeName()): each of those has an assertion of its own, so that together they lead
/// to built-in types and tags. As `__builtin_types_compatible_p` does, the assertions ignore the
/// outermost qualifiers of a type, for GCC `_Atomic` too. Each object and each function is declared
/// once more instead, at the last of its declarations, with the type of that one (the composite
/// type, completed; `_Thread_local` if it is): C requires a compatible type, qualifiers included,
/// and a declaration is no use of the name, which an `unavailable` one would not allow. An
/// `overloadable` function is not: each of its declarations needs the attribute.
///
/// A type with an unnamed structure, union or enumeration in it cannot be written, nor one with a
/// tag declared in a prototype. A member of such a type has no assertion of its type. A typedef
/// name, an object or a function has one that it is there, the lines with `name`, which hold
/// whatever its type is. U is the type as T would be, with `struct (unnamed)` for a structure
/// without a tag: no C, but to be compared with the reference's own words. So is T: a compiler
/// confirms that it is compatible with the reference's type, not that it is the same (`int ()`
/// for `int (int)`, `int[]` for `int[3]`, `unsigned int` for an enumeration).
///
/// Nor can a type that has the attribute `noreturn` outside of a typedef name be written: GCC
/// ignores the attribute in a type name, and Clang takes it in one place where GCC does not, and
/// not where it prints it itself. Of such a type a member has no assertion, and a typedef name and
/// an object have the one with `name`, with the attribute in U. Only that of a function type
/// itself is no obstacle, as the type without it is compatible with it, in both compilers: T is
/// without it (`extern __typeof__(void (int)) exit; /* type exit: void (int)
/// __attribute__((noreturn)) */`).
///
/// The time to write either output is linear in the number of the declarations and the length of
/// the text. So it is for a chain of typedef names, each of a pointer to the one before: one line
/// for each name, and if the chain ends at an unnamed record, the lines of its members once more,
/// by the way from the first name alone. The text is linear in the source but for three cases:
///
/// - unnamed records nested in each other (`struct { struct { ... } m; } m;`): each line has the
///   path of its member, twice, so the text is quadratic in the depth, which the parser's bracket
///   limit bounds;
/// - an unnamed record behind many arrays and pointers in one declaration
///   (`struct { ... } ***v[2][2];`): the line of each member has the whole way to it;
/// - several declarators after one `__typeof__`: the line of each has its type.
///
/// Each enumeration constant, whether its enumeration has a name or not, gets its value (its low
/// 64 bits and whether it is at most 0, which together tell every value of up to 64 bits apart)
/// and its type, one of the built-in integer types. It has the type C23 gives it (see
/// TypeTable_completeEnum()), as in GCC 13 and the newer Clangs, whatever the mode: `int` if all
/// the constants of the enumeration fit it, else the enumeration's type for them all. Clang 18
/// gives `int` to each constant that fits it. The start of the message says which compilers the
/// type assertion is for:
///
///     _Static_assert(_Generic(C, type: 1, default: 0), "type C");
///     _Static_assert(_Generic(C, type: 1, default: 0), "c23: type C");
///     _Static_assert(_Generic(C, type: 1, default: 0), "clang: type C");
///     _Static_assert(_Generic(C, type: 1, default: 0), "clang23: type C");
///
/// - no mark: every compiler;
/// - `c23: `: those with the rule of C23, on a constant that fits `int` beside one that does not;
/// - `clang: `: every Clang, but no GCC, where GCC's types are others than subc's: in an
///   enumeration whose compatible type is wider than 64 bits (GCC's constants are `__int128`,
///   Clang's and subc's `long long`), with a constant that wrapped or was truncated (below), or
///   with a `mode` and no negative constant (GCC's type is unsigned, Clang's and subc's signed). In
///   the last case the assertion of the enumeration's signedness has this mark too, but the
///   constants do not if GCC makes them `int` as well;
/// - `clang23: `: the Clangs with the rule of C23, where both of these hold.
///
/// The message of the value assertion starts with `clang: ` too for a constant of an enumeration
/// whose compatible type is wider than 64 bits (on the Linux targets, where GCC keeps the values
/// that Clang, and subc, truncate to 64 bits), for a constant that its type truncated elsewhere
/// (0xffffffff is -1 with `mode(SI)`, but not in GCC, whose type is unsigned), and for a constant
/// whose implicit increment Clang wrapped past the largest type, or that follows one (GCC's value
/// is 2^64 more). The signedness of an enumeration with a wrapped constant is not asserted: it may
/// be negative in Clang alone, and subc's enumeration, which has GCC's layout, is signed in some
/// such cases where GCC's is not.
///
/// The bit-field objects (the driver's -Xsubc-bit-field-objects) check what no assertion can:
/// where the bit-fields are. They are constant objects, to be appended to the preprocessed text
/// and compiled by a reference compiler as GNU C, whose bytes in the compiler's output show which
/// bits it sets for a value of a bit-field. The text starts with the line marker
/// `# 1 "subc-bit-fields"`, written even if there is no bit-field:
///
///     # 1 "subc-bit-fields"
///     const struct S subc_ones_0 = {.a.b = -1}; /* 35 3 struct S a.b: int */
///     const struct S subc_bit_0_0 = {.a.b = (unsigned __int128)1 << 0};
///     const struct S subc_bit_0_1 = {.a.b = (unsigned __int128)1 << 1};
///     const struct S subc_bit_0_2 = {.a.b = (unsigned __int128)1 << 2};
///     const __typeof__(((R *)0)->m[0]) subc_ones_1 = {.c = -1}; /* 2 4 R m[0].c: unsigned int */
///
/// Each named bit-field of the records whose members the assertions reach, in the same order, has
/// a group of objects, the groups numbered from 0: `subc_ones_N`, with all the bits of the field
/// set, then `subc_bit_N_I` for each bit I of its width, with that bit of the value alone set.
/// The comment of the first gives the offset of the field's lowest bit from the start of the
/// object declared, in bits; its width; the name of the type and the path of the field, as the
/// assertions spell them; and the T or the U of the field, which no assertion checks (`__typeof__`
/// takes no bit-field). The object is of the type the assertions use, or, where the path goes
/// through arrays of unnamed records in it, of the type of the element at the last `[0]` before the
/// field, the designator being the rest of the path: an initializer cannot designate an element of
/// a zero-length array, nor, for every compiler, of a flexible one. The place of the element in the
/// type named is what the assertions check.
///
/// A group has one line per bit of the width and one more, up to 129, each with the path of the
/// field, so this text is much longer than the declarations it is for (some 250 times for
/// records of nothing but wide bit-fields), though linear in them as above.
///
/// Nothing at all is written, of either text, for a translation unit with an error; warnings do not
/// matter.

#include "Sema.h"
#include "StringBuffer.h"

/// Append the layout assertions of the translation unit \p s has parsed to \p out; nothing if
/// an error was reported (SourceMgr_hasErrors() of the state's source manager).
///
/// \param s The state, after Sema_actOnEndOfTranslationUnit() (must not be NULL).
/// \param out Receives the text (initialized, must not be NULL).
void LayoutAssert_print(Sema *s, StringBuffer *out);

/// Append the bit-field objects of the translation unit \p s has parsed to \p out; nothing if an
/// error was reported (SourceMgr_hasErrors() of the state's source manager).
///
/// \param s The state, after Sema_actOnEndOfTranslationUnit() (must not be NULL).
/// \param out Receives the text (initialized, must not be NULL).
void LayoutAssert_printBitFields(Sema *s, StringBuffer *out);

#endif // LAYOUTASSERT_H
