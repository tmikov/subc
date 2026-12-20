// RUN: { ! %subc -fsyntax-only %s 2>&1; } | %filecheck %s

// Each kind of bracket may be nested 256 deep, as in Clang: 256 `(` are accepted, the 257th is
// fatal, with its note, and nothing after it is reported.
// clang-format off
#define P4(x) ((((x))))
#define P16(x) P4(P4(P4(P4(x))))
#define P64(x) P16(P16(P16(P16(x))))
#define P256(x) P64(P64(P64(P64(x))))
int ok[P256(1)];
int too_deep[P256((1))];
int int after;
// CHECK-NOT: error
// CHECK: {{.*}}.c:[[@LINE-3]]:{{[0-9]+}}: fatal error: bracket nesting level exceeded maximum of 256
// CHECK: note: use -fbracket-depth=N to increase maximum nesting level
// CHECK-NOT: error
// CHECK-NOT: previous
