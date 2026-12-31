// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s
// RUN: { %subc --target=arm64-apple-macos -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s
// RUN: { %subc --target=x86_64-apple-macos -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s

// Clang's warnings about a comparison of a `char`, which is signed, with a constant that it does not
// have. The diagnostics are Clang 18's.
// clang-format off
char c, *cp; struct S { char m; } s; enum E { EC = 5 }; int i; const char cc;
void a01(void) { (void)(c == 300); (void)(c == 200); (void)(c == 0x80); (void)(c == 0xff); (void)(c < 128); (void)(c == -1); (void)(c == -129); (void)(cp[0] == 0xEF); (void)(*cp == 128); (void)(s.m == 255); (void)(cc == 255); }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:27: warning: result of comparison of constant 300 with expression of type 'char' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:45: warning: result of comparison of constant 200 with expression of type 'char' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:63: warning: result of comparison of constant 128 with expression of type 'char' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:82: warning: result of comparison of constant 255 with expression of type 'char' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:101: warning: result of comparison of constant 128 with expression of type 'char' is always true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:135: warning: result of comparison of constant -129 with expression of type 'char' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:158: warning: result of comparison of constant 239 with expression of type 'char' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:179: warning: result of comparison of constant 128 with expression of type 'char' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:199: warning: result of comparison of constant 255 with expression of type 'char' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:218: warning: result of comparison of constant 255 with expression of type 'const char' is always false{{$}}
void a02(void) { (void)((char)i == 300); (void)((unsigned char)c == 300); (void)(c++ == 300); (void)(c == (unsigned char)200); (void)((unsigned char)i == (char)-1); (void)(c == 1000u); (void)(c == 255u); (void)((unsigned char)i == '\xff'); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: warning: result of comparison of constant 300 with expression of type 'char' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:66: warning: result of comparison of constant 300 with expression of type 'unsigned char' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:86: warning: result of comparison of constant 300 with expression of type 'char' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:104: warning: result of comparison of constant 200 with expression of type 'char' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:152: warning: result of comparison of constant -1 with expression of type 'unsigned char' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:175: warning: result of comparison of constant 1000 with expression of type 'char' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:195: warning: result of comparison of constant 255 with expression of type 'char' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:229: warning: result of comparison of constant -1 with expression of type 'unsigned char' is always false{{$}}
void a03(void) { (void)(c > 127); (void)(c >= -128); (void)(c == EC); (void)(c == 'a'); (void)(c == '\x80'); (void)(c == '\377'); (void)((c & 0x80) == 0x80); (void)((i ? c : c) == 300); (void)(-c == 300); (void)(c != c + 300); (void)(c == 300.0); (void)(c >= 0); (void)(c < 0); (void)(c == (char)300); }
// CHECK-NEXT: {{^}}END{{$}}
