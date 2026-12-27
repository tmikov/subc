// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The names a body uses: functions that are not declared, one report for each block, and the
// parameters, which hide the declarations of the file scope.
// clang-format off
int i, j, k; unsigned u; long l; _Bool b; char c; double d; float fl; int *p; void *vp; char *cp;
const int ci = 1; volatile int vi; _Atomic int ai; int arr[3]; _Complex double cd;
struct S { int a, b; } s, s2, *ps; union U { int a; double d; } un; enum E { EA, EB, EC = 5 } e;
struct I; extern struct I inc; struct I *pi;
int f0(void); int f1(int); void fv(void); struct S fs(void); int (*fp)(int);
void a01(void) { und1(1); und1(2); { und1(3); } i = und1; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared function 'und1'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: error: incompatible pointer to integer conversion assigning to 'int' from 'int ()'{{$}}
// Each block, and each function, declares its own.
void a02(void) { { und1(1); und1(2); } und1(3); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: call to undeclared function 'und1'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: call to undeclared function 'und1'; ISO C99 and later do not support implicit function declarations{{$}}
void a03(int a) { while (und2(a)) und2(a); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: call to undeclared function 'und2'; ISO C99 and later do not support implicit function declarations{{$}}
// A function of the C library is declared once.
void a04(void) { { strlen("a"); } strlen("b"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: call to undeclared library function 'strlen' with type 'unsigned long (const char *)'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: note: include the header <string.h> or explicitly provide a declaration for 'strlen'{{$}}
void a05(void) { strlen("c"); }
// The parameters hide.
void a06(int i, int f1) { i = s; f1(i); p = i; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: assigning to 'int' from incompatible type 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: called object type 'int' is not a function or function pointer{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:43: error: incompatible integer to pointer conversion assigning to 'int *' from 'int'; take the address with &{{$}}
void a07(void) { f1(i); i = s; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: assigning to 'int' from incompatible type 'struct S'{{$}}
int und1(int);
void a08(void) { und1(1); }
// CHECK-NEXT: {{^}}END{{$}}
