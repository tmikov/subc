// RUN: %subc --target=arm64-apple-macos -fsyntax-only -Xsubc-dump-decls %s | %filecheck %s

// Layouts in the dump are the target's: `long double` is `double` there, and a zero-width
// unnamed bit-field gives its record no alignment, unlike GCC on AArch64 Linux.

struct L { char c; long double d; };
// CHECK: struct L 'struct L' none definition [[@LINE-1]]:8 size=16 align=8
// CHECK-NEXT:   member c 'char' offset=0
// CHECK-NEXT:   member d 'long double' offset=8
struct Z { char c; int : 0; char d; };
// CHECK-NEXT: struct Z 'struct Z' none definition [[@LINE-1]]:8 size=5 align=1
// CHECK-NEXT:   member c 'char' offset=0
// CHECK-NEXT:   member (unnamed bit-field) 'int' bit-offset=32 width=0
// CHECK-NEXT:   member d 'char' offset=4
