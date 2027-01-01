// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A call of an undeclared function declares it in the innermost block, and the implicit declaration
// of a closed block is found again by those after it.
// clang-format off
void f1(void) { g1(); }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:17: error: call to undeclared function 'g1'; ISO C99 and later do not support implicit function declarations{{$}}
void f2(void) { g2(1); g2(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: call to undeclared function 'g2'; ISO C99 and later do not support implicit function declarations{{$}}
void f3(void) { g3(); } void h3(void) { g3(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: call to undeclared function 'g3'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: call to undeclared function 'g3'; ISO C99 and later do not support implicit function declarations{{$}}
void f4(void) { g4(); } int g4(void) { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: call to undeclared function 'g4'; ISO C99 and later do not support implicit function declarations{{$}}
void f5(void) { g5(); } int g5(int a) { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: call to undeclared function 'g5'; ISO C99 and later do not support implicit function declarations{{$}}
void f6(void) { g6(1); } int g6(int a) { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: call to undeclared function 'g6'; ISO C99 and later do not support implicit function declarations{{$}}
void f7(void) { g7(1); } int g7(float a) { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: call to undeclared function 'g7'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: conflicting types for 'g7'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:17: note: previous implicit declaration is here{{$}}
void f8(void) { g8(); } void g8(void) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: call to undeclared function 'g8'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: conflicting types for 'g8'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:17: note: previous implicit declaration is here{{$}}
void f9(void) { g9(); } static int g9(void) { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: call to undeclared function 'g9'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: static declaration of 'g9' follows non-static declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:17: note: previous implicit declaration is here{{$}}
void f10(void) { g10(); } float g10(void);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared function 'g10'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: note: did you mean 'f10'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:6: note: 'f10' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:33: error: conflicting types for 'g10'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:18: note: previous implicit declaration is here{{$}}
void f11(void) { g11(); } int g11;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared function 'g11'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: redefinition of 'g11' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:18: note: previous definition is here{{$}}
void f12(void) { { g12(); } g12(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: call to undeclared function 'g12'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: call to undeclared function 'g12'; ISO C99 and later do not support implicit function declarations{{$}}
void f13(void) { g13(); int g13; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared function 'g13'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: redefinition of 'g13' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:18: note: previous definition is here{{$}}
void f14(void) { int g14; g14(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: called object type 'int' is not a function or function pointer{{$}}
void f15(void) { { g15(); } int g15 = 1; g15++; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: call to undeclared function 'g15'; ISO C99 and later do not support implicit function declarations{{$}}
void f16(void) { g16; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'g16'{{$}}
void f17(void) { g17(); g17; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared function 'g17'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: warning: expression result unused{{$}}
void f18(void) { &g18; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: use of undeclared identifier 'g18'; did you mean 'f18'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:6: note: 'f18' declared here{{$}}
void f19(void) { int x19 = g19(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: call to undeclared function 'g19'; ISO C99 and later do not support implicit function declarations{{$}}
void f20(void) { char *x20 = g20(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: call to undeclared function 'g20'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: incompatible integer to pointer conversion initializing 'char *' with an expression of type 'int'{{$}}
void f21(void) { struct S21 { int a; } x21 = g21(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: call to undeclared function 'g21'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: note: did you mean 'f21'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:6: note: 'f21' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:40: error: initializing 'struct S21' with an expression of incompatible type 'int'{{$}}
void f22(void) { g22().a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared function 'g22'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: note: did you mean 'f22'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:6: note: 'f22' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:23: error: member reference base type 'int' is not a structure or union{{$}}
void f23(void) { g23(nope23); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared function 'g23'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: note: did you mean 'f23'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:6: note: 'f23' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:22: error: use of undeclared identifier 'nope23'{{$}}
void f24(void) { (g24)(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: use of undeclared identifier 'g24'{{$}}
void f25(void) { g25(g25()); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared function 'g25'; ISO C99 and later do not support implicit function declarations{{$}}
void f26(void) { sizeof(g26()); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: call to undeclared function 'g26'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: warning: expression result unused{{$}}
void f27(void) { printf("x"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared library function 'printf' with type 'int (const char *, ...)'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: note: include the header <stdio.h> or explicitly provide a declaration for 'printf'{{$}}
void f28(void) { malloc(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared library function 'malloc' with type 'void *(unsigned long)'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: note: include the header <stdlib.h> or explicitly provide a declaration for 'malloc'{{$}}
void f29(void) { char *x29 = malloc(1); }
void f30(void) { strlen("a"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared library function 'strlen' with type 'unsigned long (const char *)'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: note: include the header <string.h> or explicitly provide a declaration for 'strlen'{{$}}
void f31(void) { memcpy(0, 0, 0); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared library function 'memcpy' with type 'void *(void *, const void *, unsigned long)'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: note: include the header <string.h> or explicitly provide a declaration for 'memcpy'{{$}}
void f34(void) { fopen34("a", "b"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared function 'fopen34'; ISO C99 and later do not support implicit function declarations{{$}}
void f35(void) { __builtin_nope(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of unknown builtin '__builtin_nope'{{$}}
void f36(void) { typedef int g36; g36(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: expected identifier or '('{{$}}
void f37(void) { typedef int g37; g37(x37); x37 = 1; }
void f38(void) { g38(1); } int g38();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared function 'g38'; ISO C99 and later do not support implicit function declarations{{$}}
void f39(void) { g39(); } int g39(int, ...);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared function 'g39'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: conflicting types for 'g39'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:18: note: previous implicit declaration is here{{$}}
int first40(void); void f40(void) { firts40(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: call to undeclared function 'firts40'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: note: did you mean 'first40'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: 'first40' declared here{{$}}
void f41(void) { g41(); } int x41 = g41();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared function 'g41'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: call to undeclared function 'g41'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: error: initializer element is not a compile-time constant{{$}}
void f42(void) { static int x42 = g42(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: call to undeclared function 'g42'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: initializer element is not a compile-time constant{{$}}
void f43(void) { extern int g43(void); } void h43(void) { g43(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:59: error: call to undeclared function 'g43'; ISO C99 and later do not support implicit function declarations{{$}}
void f44(void) { if (g44()) { } g44(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: call to undeclared function 'g44'; ISO C99 and later do not support implicit function declarations{{$}}
void f45(void) { for (g45(); ; ) ; } void h45(void) { extern int g45(int); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: call to undeclared function 'g45'; ISO C99 and later do not support implicit function declarations{{$}}
void f46(void) { g46(1, 2.0f, (char)1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared function 'g46'; ISO C99 and later do not support implicit function declarations{{$}}
void f47(int (*p47)[g47()]) { g47(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: call to undeclared function 'g47'; ISO C99 and later do not support implicit function declarations{{$}}
void f48(void) { setjmp48(0); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared function 'setjmp48'; ISO C99 and later do not support implicit function declarations{{$}}
void f49(void) { alloca49(3); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared function 'alloca49'; ISO C99 and later do not support implicit function declarations{{$}}
void f50(void) { pow50(1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared function 'pow50'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}END{{$}}
