// RUN: { echo BEGIN; %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1; echo END; } | grep -E '^(BEGIN|END)|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { echo BEGIN; %subc --target=arm64-apple-macos -fsyntax-only -ferror-limit=0 %s 2>&1; echo END; } | grep -E '^(BEGIN|END)|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Where the error is if `__builtin_object_size` has no value: at the builtin, but for an array of
// variable length, or a part of one, whose size is asked for: at the argument. The diagnostics are
// Clang 18's.
// clang-format off
// CHECK: BEGIN
int *gp; int *call(int); int arr[4];
struct M { int a, b[4]; char c; };
#define AT(x) x
#define SIZE(x, t) __builtin_object_size(x, t)
#define CHECK(x, t) _Static_assert(1 + __builtin_object_size(x, t), "")

// The four modes. A part of its own has a size in the modes 1 and 3 (a07).
void a01(int n) { int v[n]; _Static_assert(__builtin_object_size(v, 0), ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:66: error: static assertion expression is not an integral constant expression{{$}}
void a02(int n) { int v[n]; _Static_assert(__builtin_object_size(v, 1), ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:66: error: static assertion expression is not an integral constant expression{{$}}
void a03(int n) { int v[n]; _Static_assert(__builtin_object_size(v, 2), ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:66: error: static assertion expression is not an integral constant expression{{$}}
void a04(int n) { int v[n]; _Static_assert(__builtin_object_size(v, 3), ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:66: error: static assertion expression is not an integral constant expression{{$}}
void a05(int n) { int v[n]; _Static_assert(__builtin_object_size(&v[1], 3), ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:66: error: static assertion expression is not an integral constant expression{{$}}
void a06(int n) { struct M v[n]; _Static_assert(__builtin_object_size(v[1].b, 2), ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:71: error: static assertion expression is not an integral constant expression{{$}}
void a07(int n) { struct M v[n]; _Static_assert(__builtin_object_size(v[1].b, 3), ""); }
void a08(int n) { int v[n][3]; _Static_assert(__builtin_object_size(v[1], 2), ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:69: error: static assertion expression is not an integral constant expression{{$}}

// The argument as written: its parentheses, operators, casts and selections.
void b01(int n) { int v[n]; _Static_assert(1 + __builtin_object_size((v), 0), ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:70: error: static assertion expression is not an integral constant expression{{$}}
void b02(int n) { int v[n]; _Static_assert(1 + __builtin_object_size(&v, 0), ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:70: error: static assertion expression is not an integral constant expression{{$}}
void b03(int n) { int v[n]; _Static_assert(1 + __builtin_object_size(v + 1, 0), ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:70: error: static assertion expression is not an integral constant expression{{$}}
void b04(int n) { int v[n]; _Static_assert(1 + __builtin_object_size((char *)v, 0), ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:70: error: static assertion expression is not an integral constant expression{{$}}
void b05(int n) { int v[n]; _Static_assert(1 + __builtin_object_size(*&v, 0), ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:70: error: static assertion expression is not an integral constant expression{{$}}
void b06(int n) { int v[n]; _Static_assert(1 + __builtin_object_size(1 ? v : gp, 0), ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:70: error: static assertion expression is not an integral constant expression{{$}}
void b07(int n) { int v[n]; _Static_assert(1 + __builtin_object_size(_Generic(1, int: v), 0), ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:70: error: static assertion expression is not an integral constant expression{{$}}
void b08(int n) { int v[n]; _Static_assert(1 + __builtin_object_size((n, v), 0), ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:70: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:71: warning: left operand of comma operator has no effect{{$}}

// An argument without a value.
void c01(int n) { int v[n]; _Static_assert(1 + __builtin_object_size(v + n, 0), ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: error: static assertion expression is not an integral constant expression{{$}}
void c02(int n) { int v[n]; _Static_assert(1 + __builtin_object_size(n ? v : v, 0), ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: error: static assertion expression is not an integral constant expression{{$}}
void c03(int n) { int v[2][n]; _Static_assert(1 + __builtin_object_size(v[1], 0), ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: error: static assertion expression is not an integral constant expression{{$}}
void c04(int n, int v[n]) { _Static_assert(1 + __builtin_object_size(v, 0), ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: error: static assertion expression is not an integral constant expression{{$}}
void c05(int n, int (*v)[n]) { _Static_assert(1 + __builtin_object_size(*v, 0), ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: error: static assertion expression is not an integral constant expression{{$}}
void c06(int n) { _Static_assert(1 + __builtin_object_size((int (*)[n])gp, 0), ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: static assertion expression is not an integral constant expression{{$}}

// An argument that may have side effects: what has no size otherwise is -1, and no error is there.
void d01(int n) { int v[n]; _Static_assert(1 + __builtin_object_size((n++, v), 0), ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: static assertion failed due to requirement '1 + __builtin_object_size((n++ , v), 0)': {{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: note: expression evaluates to '1 + 18446744073709551615'{{$}}
void d02(int n) { int v[n]; _Static_assert(1 + __builtin_object_size(v + n++, 0), ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: static assertion failed due to requirement '1 + __builtin_object_size(v + n++, 0)': {{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: note: expression evaluates to '1 + 18446744073709551615'{{$}}
void d03(int n) { _Static_assert(1 + __builtin_object_size(call(n), 0), ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: static assertion failed due to requirement '1 + __builtin_object_size(call(n), 0)': {{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: note: expression evaluates to '1 + 18446744073709551615'{{$}}
void d04(int n) { _Static_assert(2 + __builtin_object_size((n++, gp), 0), ""); }

// In macros.
void e01(int n) { int v[n]; CHECK(v, 0); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: static assertion expression is not an integral constant expression{{$}}
void e02(int n) { int v[n]; _Static_assert(1 + __builtin_object_size(AT(v), 0), ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:73: error: static assertion expression is not an integral constant expression{{$}}
void e03(int n) { int v[n]; _Static_assert(1 + SIZE(v, 0), ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:53: error: static assertion expression is not an integral constant expression{{$}}

// In the other places that want a constant.
void f01(int n) { int v[n]; enum { E = __builtin_object_size(v, 0) }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:62: error: expression is not an integer constant expression{{$}}
void f02(int n) { int v[n]; static unsigned long s = __builtin_object_size(v, 0); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:54: error: initializer element is not a compile-time constant{{$}}
void f03(int n) { int v[n]; switch (n) { case __builtin_object_size(v, 0): ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:69: error: expression is not an integer constant expression{{$}}
void f04(int n) { int v[n]; struct { int b : __builtin_object_size(v, 0); } s; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:68: error: expression is not an integer constant expression{{$}}
void f05(int n) { int v[n]; enum { E = __builtin_object_size(gp, 0) }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: expression is not an integer constant expression{{$}}
void f06(int n) { switch (n) { case __builtin_object_size(gp, 0): ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: expression is not an integer constant expression{{$}}
// CHECK-NEXT: END
