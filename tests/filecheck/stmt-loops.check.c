// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -pedantic -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The clauses of `for`, expressions here, and `break` and `continue` in and outside of a loop.
// clang-format off
int i, j, k; unsigned u; long l; _Bool b; char c; double d; float fl; int *p; void *vp; char *cp;
const int ci = 1; volatile int vi; _Atomic int ai; int arr[3]; _Complex double cd;
struct S { int a, b; } s, s2, *ps; union U { int a; double d; } un; enum E { EA, EB, EC = 5 } e;
struct I; extern struct I inc; struct I *pi;
int f0(void); int f1(int); void fv(void); struct S fs(void); int (*fp)(int);
void a001(void) { for (nope x; ; ) { } }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:24: error: use of undeclared identifier 'nope'{{$}}
void a002(void) { for (x; ; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: use of undeclared identifier 'x'{{$}}
void a003(void) { for (i = 0, j = 0; i < 3; i++, j++) { } }
void a004(void) { for (;;) ; }
void a005(void) { for (s; ; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: expression result unused{{$}}
void a006(void) { for (; ; s) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: warning: expression result unused{{$}}
void a007(void) { for (fv(); ; fv()) { } }
void a008(void) { break; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: 'break' statement not in loop or switch statement{{$}}
void a009(void) { continue; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: 'continue' statement not in loop statement{{$}}
void a010(void) { if (i) break; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: 'break' statement not in loop or switch statement{{$}}
void a011(void) { for (;;) break; }
void a012(void) { for (break; ; ) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expected expression{{$}}
void a013(void) { while (i) ; break; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: 'break' statement not in loop or switch statement{{$}}
void a014(void) { do break; while (0); }
void a015(void) { { break; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: 'break' statement not in loop or switch statement{{$}}
void a016(void) { for (nope; i; i) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: warning: expression result unused{{$}}
void a017(void) { for (nope i; i; i) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: warning: expression result unused{{$}}
void a018(void) { for (; i; nope) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: use of undeclared identifier 'nope'{{$}}
void a019(void) { for (; s; s) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: statement requires expression of scalar type ('struct S' invalid){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: warning: expression result unused{{$}}
void a020(void) { for (inc; ; inc) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: incomplete type 'struct I' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-40]]:8: note: forward declaration of 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:31: error: incomplete type 'struct I' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-42]]:8: note: forward declaration of 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:24: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:31: warning: expression result unused{{$}}
void a021(void) { if (i) break; else continue; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: 'break' statement not in loop or switch statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: error: 'continue' statement not in loop statement{{$}}
void a022(void) { while (i) { if (j) break; else continue; } break; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:62: error: 'break' statement not in loop or switch statement{{$}}
void a023(void) { do break; while (i); continue; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: 'continue' statement not in loop statement{{$}}
void a024(void) { for (;;) while (i) { } break; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: 'break' statement not in loop or switch statement{{$}}
// CHECK-NEXT: {{^}}END{{$}}
