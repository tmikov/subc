#ifndef LAYOUTASSERT_H
#define LAYOUTASSERT_H

/// \file LayoutAssert.h
/// LayoutAssert - the layout assertions of a parsed translation unit, for tests (the driver's
/// -Xsubc-layout-asserts): C11 `_Static_assert`s on the layout subc gave each type and on the
/// value and type of each enumeration constant, to be appended to the translation unit's
/// preprocessed text and compiled by a reference compiler as preprocessed input. They use no
/// macro, so no predefined macro of the reference can change them.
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
/// and its type, one of the built-in integer types. The type of an enumeration constant is
/// Clang's rule, which GCC does not follow: the message of the type assertion starts with
/// `clang: `, for Clang alone. So does the message of the value of a constant of an enumeration
/// whose compatible type is wider than 64 bits (on the Linux targets, where GCC keeps the values
/// that Clang, and subc, truncate to 64 bits), and of a constant whose implicit increment Clang
/// wrapped past the largest type, or that follows one (GCC's value is 2^64 more).
///
/// Nothing at all is written for a translation unit with an error; warnings do not matter.

#include "Sema.h"
#include "StringBuffer.h"

/// Append the layout assertions of the translation unit \p s has parsed to \p out; nothing if
/// an error was reported (SourceMgr_hasErrors() of the state's source manager).
///
/// \param s The state, after Sema_actOnEndOfTranslationUnit() (must not be NULL).
/// \param out Receives the text (initialized, must not be NULL).
void LayoutAssert_print(Sema *s, StringBuffer *out);

#endif // LAYOUTASSERT_H
