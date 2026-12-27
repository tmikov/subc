// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -pedantic -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Variably modified types at file scope: what is folded to an array of constant length and what is
// an error (C11 6.7.6.2p2). The expectations are what Clang 18 says.
// clang-format off
extern int n;
const int cn = 3, cm = -3;
int (*x01[2])[cn];
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:7: error: variably modified type declaration not allowed at file scope{{$}}
int (*(*x02)(void))[cn];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:9: error: variably modified type declaration not allowed at file scope{{$}}
int (*(*x03)(void))[n];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:9: error: variably modified type declaration not allowed at file scope{{$}}
typedef int (*(*x04)(void))[n];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: variably modified type declaration not allowed at file scope{{$}}
int (*(*x05(void))(void))[n];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:9: error: function declaration cannot have variably modified type{{$}}
int (*(*x06)(void))[n], y06[n];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:9: error: variably modified type declaration not allowed at file scope{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: error: variable length array declaration not allowed at file scope{{$}}
struct S07 { int (*(*x07)(void))[n]; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
struct S08 { int (*x08[2])[cn]; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
struct S09 { __typeof__(int[cn]) x09; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
__typeof__(int[cn]) x10;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: variable length array declaration not allowed at file scope{{$}}
__typeof__(int[cn]) *x11;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: variably modified type declaration not allowed at file scope{{$}}
__typeof__(*(int(*)[cn])0) x12;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: variable length array declaration not allowed at file scope{{$}}
const __typeof__(int[cn]) x13;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: variable length array declaration not allowed at file scope{{$}}
typedef __typeof__(int[cn]) x14;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: variable length array declaration not allowed at file scope{{$}}
__typeof__(int[cn]) x15 = {1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: variable length array declaration not allowed at file scope{{$}}
int (*x16)[cn][2][cn];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:7: warning: variable length array folded to constant array as an extension{{$}}
int x17[2][cn];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: variable length array folded to constant array as an extension{{$}}
int x18[cn][2];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: variable length array folded to constant array as an extension{{$}}
int (*const x19)[cn] = 0;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: warning: variable length array folded to constant array as an extension{{$}}
int (*const (*volatile x20)[cn])[cn];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: variable length array folded to constant array as an extension{{$}}
_Atomic(int (*)[cn]) x21;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: variably modified type declaration not allowed at file scope{{$}}
int (*_Atomic x22)[cn];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: variably modified type declaration not allowed at file scope{{$}}
__typeof__(int[cm]) x23;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: variable length array declaration not allowed at file scope{{$}}
__typeof__(int[cm]) *x24;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: variably modified type declaration not allowed at file scope{{$}}
int (*x25)[cm];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:7: error: variably modified type declaration not allowed at file scope{{$}}
int x26[cm];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: variable length array declaration not allowed at file scope{{$}}
typedef int (*x27)[cm];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: array size is negative{{$}}
int x28[cm] = {1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: array size is negative{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: error: variable length array declaration not allowed at file scope{{$}}
int x29[cn] = {1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: variable length array folded to constant array as an extension{{$}}
int (^x30)[cn];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:6: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:7: error: block pointer to non-function type is invalid{{$}}
int (*const f31(void))[cn];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: function declaration cannot have variably modified type{{$}}
typedef int T32[n], U32[cn]; U32 x32; T32 y32;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: variable length array declaration not allowed at file scope{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: warning: variable length array folded to constant array as an extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:43: error: variable length array declaration not allowed at file scope{{$}}
int x33[2][n], y33[2][cm], (*z33)[2][cm];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: variable length array declaration not allowed at file scope{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: error: variable length array declaration not allowed at file scope{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:30: error: variably modified type declaration not allowed at file scope{{$}}
int x34[cn] = "a"; char y34[cn] = "a", z34[n] = "a";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: variable length array folded to constant array as an extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: error: initializing wide char array with non-wide string literal{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:25: warning: variable length array folded to constant array as an extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:40: error: variable length array declaration not allowed at file scope{{$}}
int *x35 = (int[cn]){1}, *y35 = (int[n]){1}, *z35 = (int[2][cn]){{1}, {2}}[1];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: warning: variable length array folded to constant array as an extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: error: variable-sized object may not be initialized{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:53: warning: variable length array folded to constant array as an extension{{$}}
typedef int T36[cn]; typedef int T36[3];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: warning: variable length array folded to constant array as an extension{{$}}
extern int x37[cn]; extern int x37[3]; extern int x37[4];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: warning: variable length array folded to constant array as an extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: error: redeclaration of 'x37' with a different type: 'int[4]' vs 'int[3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: note: previous declaration is here{{$}}
// With an error in what the bound evaluates: the first of them alone is reported.
int g38(int); const int bad = g38(1, 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: too many arguments to function call, expected 1, have 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: 'g38' declared here{{$}}
int (*x39)[bad]; int (*y39)[bad];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:7: error: variably modified type declaration not allowed at file scope{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: variably modified type declaration not allowed at file scope{{$}}
int (*(*x40)(void))[bad]; struct S40 { int (*(*m)(void))[bad]; int k; } s40;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:9: error: variably modified type declaration not allowed at file scope{{$}}
typedef int (*(*T41)(void))[bad]; T41 x41;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: variably modified type declaration not allowed at file scope{{$}}
// CHECK-NEXT: {{^}}END{{$}}
