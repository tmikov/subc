// RUN: %subc --target=x86_64-linux-gnu -fsyntax-only %s
// RUN: %subc --target=aarch64-linux-gnu -fsyntax-only %s
// RUN: %subc --target=x86_64-apple-macos -fsyntax-only %s
// RUN: %subc --target=arm64-apple-macos -fsyntax-only %s

// `__alignof__` of an object is the alignment of its type, which loses that of a typedef name if
// the object is declared with `noreturn` (see layout-asserts-noreturn-aligned.check.c). Of `high`
// it is 8 in Clang. Of `never` it is 16 in Clang, whose type keeps the alignment there; on Linux
// the type has 8, as in GCC. GCC itself says 16 for both objects, and 8 for the type of each.

typedef void (*High)(void) __attribute__((aligned(16)));
typedef void (*Never)(void) __attribute__((noreturn, aligned(16)));

High high __attribute__((noreturn));
Never never __attribute__((noreturn));
Never as_named;

#ifdef __APPLE__
enum { OfNever = 16 };
#else
enum { OfNever = 8 };
#endif

_Static_assert(_Alignof(__typeof__(high)) == 8 && __alignof__(high) == 8, "");
_Static_assert(_Alignof(__typeof__(never)) == OfNever && __alignof__(never) == OfNever, "");
_Static_assert(_Alignof(__typeof__(as_named)) == 16 && __alignof__(as_named) == 16, "");
