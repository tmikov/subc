// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// `static` in the brackets of a parameter: once, before the qualifiers or after them.
// clang-format off
int f1(int v[static 3], int w[static const volatile 3], int x[const restrict static 3]);
int f2(int v[static static 3], int w[static const static 3]);
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:21: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: error: expected expression{{$}}
int f3(int v[const static const 3], int w[_Atomic static const 3], int x[const static static 3]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:58: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:87: error: expected expression{{$}}
int f4(int v[const const static]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: warning: duplicate 'const' declaration specifier{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: 'static' may not be used without an array size{{$}}
// CHECK-NEXT: {{^}}END{{$}}
