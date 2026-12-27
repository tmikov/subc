// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Why a candidate does not take an argument: the note has the type of the argument as it is, before
// it decays or is read.
// clang-format off
#define O __attribute__((overloadable))
int o(int) O; float o(float) O; void fn(int); struct I; int ar[3]; const int car[2]; int p(int *) O; int p(float *) O; volatile int v; struct S {int a;} s; const struct S cs; const char *cp; int q(char) O; int q(int*,int) O;
_Atomic int ai; _Atomic(int *) ap;
int x1 = sizeof(o(ar));
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:17: error: no matching function for call to 'o'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: candidate function not viable: no known conversion from 'int[3]' to 'int' for 1st argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:21: note: candidate function not viable: no known conversion from 'int[3]' to 'float' for 1st argument{{$}}
int x2 = sizeof(o(car));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: no matching function for call to 'o'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:5: note: candidate function not viable: no known conversion from 'const int[2]' to 'int' for 1st argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:21: note: candidate function not viable: no known conversion from 'const int[2]' to 'float' for 1st argument{{$}}
int x3 = sizeof(o(fn));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: no matching function for call to 'o'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:5: note: candidate function not viable: no known conversion from 'void (int)' to 'int' for 1st argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:21: note: candidate function not viable: no known conversion from 'void (int)' to 'float' for 1st argument{{$}}
int x4 = sizeof(o(cp));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: no matching function for call to 'o'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-16]]:5: note: candidate function not viable: no known conversion from 'const char *' to 'int' for 1st argument; dereference the argument with *{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-17]]:21: note: candidate function not viable: no known conversion from 'const char *' to 'float' for 1st argument; dereference the argument with *{{$}}
int x5 = sizeof(p(car));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: call to 'p' is ambiguous{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-20]]:90: note: candidate function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-21]]:106: note: candidate function{{$}}
int x6 = sizeof(p("a"));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: call to 'p' is ambiguous{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-24]]:90: note: candidate function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-25]]:106: note: candidate function{{$}}
int x7 = sizeof(p(cp));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: call to 'p' is ambiguous{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-28]]:90: note: candidate function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-29]]:106: note: candidate function{{$}}
int x8 = sizeof(o(cs));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: no matching function for call to 'o'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-32]]:5: note: candidate function not viable: no known conversion from 'const struct S' to 'int' for 1st argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-33]]:21: note: candidate function not viable: no known conversion from 'const struct S' to 'float' for 1st argument{{$}}
int x9 = sizeof(p(v));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: no matching function for call to 'p'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-36]]:90: note: candidate function not viable: no known conversion from 'volatile int' to 'int *' for 1st argument; take the address of the argument with &{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-37]]:106: note: candidate function not viable: no known conversion from 'volatile int' to 'float *' for 1st argument; take the address of the argument with &{{$}}
int x10 = sizeof(p(cs));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: no matching function for call to 'p'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-40]]:90: note: candidate function not viable: no known conversion from 'const struct S' to 'int *' for 1st argument; take the address of the argument with &{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-41]]:106: note: candidate function not viable: no known conversion from 'const struct S' to 'float *' for 1st argument; take the address of the argument with &{{$}}
int x11 = sizeof(q((ar)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: no matching function for call to 'q'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-44]]:196: note: candidate function not viable: no known conversion from 'int[3]' to 'char' for 1st argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-45]]:211: note: candidate function not viable: requires 2 arguments, but 1 was provided{{$}}
int x12 = sizeof(p(&cs));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to 'p' is ambiguous{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-48]]:90: note: candidate function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-49]]:106: note: candidate function{{$}}
int x13 = sizeof(o(&fn));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: no matching function for call to 'o'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-52]]:5: note: candidate function not viable: no known conversion from 'void (*)(int)' to 'int' for 1st argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-53]]:21: note: candidate function not viable: no known conversion from 'void (*)(int)' to 'float' for 1st argument{{$}}
int x14 = sizeof(o((struct I *)0));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: no matching function for call to 'o'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-56]]:5: note: candidate function not viable: cannot convert argument of incomplete type 'struct I *' to 'int' for 1st argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-57]]:21: note: candidate function not viable: cannot convert argument of incomplete type 'struct I *' to 'float' for 1st argument{{$}}
int x15 = sizeof(o((void *)0));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: no matching function for call to 'o'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-60]]:5: note: candidate function not viable: cannot convert argument of incomplete type 'void *' to 'int' for 1st argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-61]]:21: note: candidate function not viable: cannot convert argument of incomplete type 'void *' to 'float' for 1st argument{{$}}
int x16 = sizeof(q(&ar));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: no matching function for call to 'q'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-64]]:196: note: candidate function not viable: no known conversion from 'int (*)[3]' to 'char' for 1st argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-65]]:211: note: candidate function not viable: requires 2 arguments, but 1 was provided{{$}}
int x17 = sizeof(p(ai));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: no matching function for call to 'p'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-68]]:90: note: candidate function not viable: no known conversion from '_Atomic(int)' to 'int *' for 1st argument; take the address of the argument with &{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-69]]:106: note: candidate function not viable: no known conversion from '_Atomic(int)' to 'float *' for 1st argument; take the address of the argument with &{{$}}
int x18 = sizeof(o(ap));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: no matching function for call to 'o'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-72]]:5: note: candidate function not viable: no known conversion from '_Atomic(int *)' to 'int' for 1st argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-73]]:21: note: candidate function not viable: no known conversion from '_Atomic(int *)' to 'float' for 1st argument{{$}}
int x19 = sizeof(p(1.5)) + sizeof(o(s));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: no matching function for call to 'p'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-76]]:90: note: candidate function not viable: no known conversion from 'double' to 'int *' for 1st argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-77]]:106: note: candidate function not viable: no known conversion from 'double' to 'float *' for 1st argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:35: error: no matching function for call to 'o'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-79]]:5: note: candidate function not viable: no known conversion from 'struct S' to 'int' for 1st argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-80]]:21: note: candidate function not viable: no known conversion from 'struct S' to 'float' for 1st argument{{$}}
int x20 = sizeof(o(*&ar)) + sizeof(p(*fn));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: no matching function for call to 'o'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-83]]:5: note: candidate function not viable: no known conversion from 'int[3]' to 'int' for 1st argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-84]]:21: note: candidate function not viable: no known conversion from 'int[3]' to 'float' for 1st argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:36: error: call to 'p' is ambiguous{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-86]]:90: note: candidate function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-87]]:106: note: candidate function{{$}}
// CHECK-NEXT: {{^}}END{{$}}
