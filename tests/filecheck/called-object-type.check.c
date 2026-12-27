// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -w -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// What is called and is no function is named by its type as written: an array is no pointer.
// clang-format off
struct S { int a; } s;
int i, arr[3], *p;
int f1(int);
void fv(void);
int x01 = arr();
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:14: error: called object type 'int[3]' is not a function or function pointer{{$}}
int x02 = (arr)();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: called object type 'int[3]' is not a function or function pointer{{$}}
int x03 = "ab"();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: called object type 'char[3]' is not a function or function pointer{{$}}
int x04 = L"ab"();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: called object type 'int[3]' is not a function or function pointer{{$}}
int x05 = p();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: called object type 'int *' is not a function or function pointer{{$}}
int x06 = (&arr)();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: called object type 'int (*)[3]' is not a function or function pointer{{$}}
int x07 = s();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: called object type 'struct S' is not a function or function pointer{{$}}
int x08 = i();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: called object type 'int' is not a function or function pointer{{$}}
int x09 = (+i)();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: called object type 'int' is not a function or function pointer{{$}}
int x10 = (*&arr)(1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: called object type 'int[3]' is not a function or function pointer{{$}}
const int ca[2]; int y01 = ca();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: called object type 'const int[2]' is not a function or function pointer{{$}}
typedef int A[4]; A ta; int y02 = ta();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: called object type 'A' (aka 'int[4]') is not a function or function pointer{{$}}
_Atomic int ai; int y03 = ai();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: called object type 'int' is not a function or function pointer{{$}}
const int ci; int y04 = ci();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: called object type 'int' is not a function or function pointer{{$}}
volatile struct S vs; int y05 = vs();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: called object type 'struct S' is not a function or function pointer{{$}}
int y06 = sizeof(arr());
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: called object type 'int[3]' is not a function or function pointer{{$}}
void a01(void) { arr(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: called object type 'int[3]' is not a function or function pointer{{$}}
void a02(void) { "ab"(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: called object type 'char[3]' is not a function or function pointer{{$}}
// CHECK-NEXT: {{^}}END{{$}}
