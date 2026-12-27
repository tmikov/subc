// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The alignment of the type name of `_Alignof` and `_Alignas`: that of an array needs no bound, an
// incomplete type has none, and `_Alignas` takes 4 for a function type; as Clang.
int i;
int a[_Alignof(int[])]; _Static_assert(sizeof a == 16, "");
int b[__alignof__(double[][3])]; _Static_assert(sizeof b == 32, "");
_Alignas(double[]) int c; _Static_assert(_Alignof(c) == 8, "");
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:42: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
_Alignas(int(void)) char d; _Static_assert(_Alignof(d) == 4, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
int e = _Alignof(struct Q); int f = _Alignof(struct Q[]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:9: error: invalid application of 'alignof' to an incomplete type 'struct Q'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: note: forward declaration of 'struct Q'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:54: error: array has incomplete element type 'struct Q'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:25: note: forward declaration of 'struct Q'{{$}}
_Alignas(struct Q) int g; _Alignas(void) int h; _Alignas(char[]) int k;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: invalid application of '_Alignas' to an incomplete type 'struct Q'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:25: note: forward declaration of 'struct Q'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:27: error: requested alignment is less than minimum alignment of 4 for type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:49: error: requested alignment is less than minimum alignment of 4 for type 'int'{{$}}
// An array of unknown bound whose elements have a variable size is no variable length array.
int l[][i]; int m[i]; int n[i][3];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: variably modified type declaration not allowed at file scope{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: error: variable length array declaration not allowed at file scope{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:27: error: variable length array declaration not allowed at file scope{{$}}
// CHECK-NEXT: {{^}}END{{$}}
