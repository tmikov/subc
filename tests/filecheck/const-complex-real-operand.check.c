// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning): ' | %filecheck %s

// The values of complex operators with one real operand and of `?:` with one complex result: an
// integer operand, and any operand of a complex integer operator, is made complex first.
// Nothing is reported about a constant converted from one complex type to another.

_Static_assert((_Complex int)1 == 1, "");
_Static_assert((_Complex int)1 + 1 == 2, "");
_Static_assert(3 - (_Complex int)1 == 2.0, "");
_Static_assert((_Complex long)4 / 2 == (char)2, "");
_Static_assert((_Complex int)1 + 1.5 == 2.5, "");
_Static_assert((_Complex double)1 * 3 == 3, "");
_Static_assert((1 ? 2.0 : (_Complex double)1) == 2.0, "");
_Static_assert((0 ? (_Complex int)1 : 2) == 2, "");
_Static_assert((2 ?: (_Complex int)1) == 2, "");
_Complex unsigned conversion = (_Complex int)1 + 300u;
_Complex char narrowing = (_Complex int)300;
_Static_assert((_Complex int)1 == 2, "different");
_Static_assert((_Complex double)1 != 1, "equal");

// CHECK: {{.*}}.c:18:16: error: static assertion failed due to requirement '(_Complex int)1 == 2': different
// CHECK-NEXT: {{.*}}.c:19:16: error: static assertion failed due to requirement '(_Complex double)1 != 1': equal
// CHECK-NEXT: END
