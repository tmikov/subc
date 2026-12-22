#ifndef LAYOUTASSERT_H
#define LAYOUTASSERT_H

/// \file LayoutAssert.h
/// LayoutAssert - the layout assertions and the bit-field objects of a parsed translation unit, for
/// tests: what subc gives as the layout, in C for a reference compiler to check.
///
/// The layout assertions (the driver's -Xsubc-layout-asserts) are C11 `_Static_assert`s on the
/// layout subc gave each type and on the value and type of each enumeration constant, to be
/// appended to the translation unit's preprocessed text and compiled by a reference compiler as
/// preprocessed input. They use no macro, so no predefined macro of the reference can change them.
///
/// The text starts with the line marker `# 1 "subc-assertions"`, so that a reference reports a
/// failed assertion at `subc-assertions:LINE`, apart from the lines of the translation unit.
/// Then one assertion per line, its message saying what it asserts:
///
///     _Static_assert(sizeof(X) == N, "sizeof X");
///     _Static_assert(_Alignof(X) == N, "_Alignof X");
///     _Static_assert(__builtin_offsetof(X, path) == N, "offsetof X path");
///     _Static_assert((unsigned long long)(C) == 0x...ULL && ((C) <= 0) == B, "value C");
///     _Static_assert(_Generic(C, type: 1, default: 0), "clang: type C");
///
/// X is a type: `struct NAME`, `union NAME`, `enum NAME` or a typedef name. The types asserted,
/// in the order of their declarations: each structure, union and enumeration with a tag, at its
/// definition, and each typedef name, at its first declaration, of a complete object type
/// (neither `void`, nor a function type, nor an incomplete type), unless the declaration is
/// invalid; the declarations sema made itself (the built-in typedefs) are left out, and so are
/// the tags declared in a prototype, which cannot be named afterwards. Each gets its `sizeof`
/// and its `_Alignof`. A structure or union also gets the `__builtin_offsetof` of each named
/// member that is not a bit-field, in layout order (a flexible array member's offset too): the
/// members of an anonymous member by their own names, and the members of a named member whose
/// type is an unnamed structure or union by their path, `m.a` (`m[0].a` for an array of them,
/// one `[0]` per dimension). A structure or union has its members asserted once: through its
/// tag; without one, through the first typedef name of it (`__builtin_offsetof(T, a)`), else
/// through the path of the first member of its type. An unnamed structure or union reached by
/// none of these has no member asserted: one reached only through a typedef of an array of it
/// (`typedef struct { int b; } TB[2];`) or of a pointer to it, or only as the type of an object
/// (`struct { int a; long b; } var;`), since no type name nor member path names it without
/// `__typeof__`.
///
/// The output is linear in the source but for one case: a line repeats the path of its member
/// twice, so the members of unnamed records nested in each other (`struct { struct { ... } m; }
/// m;`) take text that grows with the depth times the length of the path, quadratic in the
/// depth, which the parser's bracket limit bounds.
///
/// Each enumeration constant, whether its enumeration has a name or not, gets its value (its low
/// 64 bits and whether it is at most 0, which together tell every value of up to 64 bits apart)
/// and its type, one of the built-in integer types. That type is Clang's, which GCC does not
/// follow, so the message of the type assertion starts with a mark that says which Clangs it is
/// for. Clang has had two rules for an enumeration without a fixed underlying type; both give
/// `int` to the constants if all of them fit `int`, and otherwise:
///
/// - Clang 18 gives a constant that fits `int` that type, and any other the type it chooses for
///   the enumeration, its compatible type;
/// - the rule of C23, which newer Clangs follow in every mode, gives them all that type.
///
/// Where the two agree there is one assertion, marked `clang: `, for every Clang; where they
/// differ, on a constant that fits `int` beside one that does not, two, each for the Clangs of
/// its rule alone:
///
///     _Static_assert(_Generic(C, type: 1, default: 0), "clang: type C");
///
///     _Static_assert(_Generic(C, int: 1, default: 0), "clang18: type C");
///     _Static_assert(_Generic(C, type: 1, default: 0), "clang23: type C");
///
/// The second type is Clang's compatible type of the enumeration also on the Linux targets where
/// the layout asserted is GCC's (`long long` for an enumeration that GCC, and subc, make an
/// `__int128`). A fixed underlying type is the type of the constants under both rules.
///
/// The message of the value assertion starts with `clang: ` too for a constant of an enumeration
/// whose compatible type is wider than 64 bits (on the Linux targets, where GCC keeps the values
/// that Clang, and subc, truncate to 64 bits), and for a constant whose implicit increment Clang
/// wrapped past the largest type, or that follows one (GCC's value is 2^64 more).
///
/// The bit-field objects (the driver's -Xsubc-bit-field-objects) check what no assertion can:
/// where the bit-fields are. They are constant objects, to be appended to the preprocessed text
/// and compiled by a reference compiler as GNU C, whose bytes in the compiler's output show which
/// bits it sets for a value of a bit-field. The text starts with the line marker
/// `# 1 "subc-bit-fields"`, written even if there is no bit-field:
///
///     # 1 "subc-bit-fields"
///     const struct S subc_ones_0 = {.a.b = -1}; /* 35 3 struct S a.b */
///     const struct S subc_bit_0_0 = {.a.b = (unsigned __int128)1 << 0};
///     const struct S subc_bit_0_1 = {.a.b = (unsigned __int128)1 << 1};
///     const struct S subc_bit_0_2 = {.a.b = (unsigned __int128)1 << 2};
///     const __typeof__(((struct S *)0)->m[0]) subc_ones_1 = {.c = -1}; /* 2 4 struct S m[0].c */
///
/// Each named bit-field of the records whose members the assertions reach, in the same order, has
/// a group of objects, the groups numbered from 0: `subc_ones_N`, with all the bits of the field
/// set, then `subc_bit_N_I` for each bit I of its width, with that bit of the value alone set.
/// The comment of the first gives the offset of the field's lowest bit from the start of the
/// object declared, in bits; its width; and the name of the type and the path of the field, as
/// the assertions spell them. The object is of the type named, or, where the path goes through
/// arrays of unnamed records, of the type of the element at the last `[0]` before the field, the
/// designator being the rest of the path: an initializer cannot designate an element of a
/// zero-length array, nor, for every compiler, of a flexible one. The place of the element in
/// the type named is what the assertions check.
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
