// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Tags, their members and enumeration constants declared in blocks, in the parameter list of a
// function and in conditions (C11 6.2.1, 6.7.2.3).
// clang-format off
int i, j, k; unsigned u; long l; _Bool b; char c; double d; float fl; int *p; void *vp; char *cp; const int ci = 1; volatile int vi; _Atomic int ai; int arr[3]; struct S { int a, b; } s, s2, *ps; union U { int a; double d; } un; struct I; extern struct I inc; struct I *pi; enum E { EA, EB, EC = 5 } e; _Complex double cd; int f0(void); int f1(int); void fv(void); struct S fs(void); int (*fp)(int); __attribute__((noreturn)) void die(void);
void f1(void) { struct Q1 { int a; } x1; struct Q1; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:6: error: conflicting types for 'f1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:342: note: previous declaration is here{{$}}
void f2(void) { struct Q2 { int a; } x2; { struct Q2; struct Q2 *y2; y2->a; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:72: error: incomplete definition of type 'struct Q2'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: note: forward declaration of 'struct Q2'{{$}}
void f3(void) { struct Q3 { int a; } x3; { struct Q3 { int b; } y3; y3.b = 1; y3.a; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:82: error: no member named 'a' in 'struct Q3'{{$}}
void f4(void) { struct Q4 { int a; } x4; struct Q4 { int b; }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: error: redefinition of 'Q4'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: note: previous definition is here{{$}}
void f5(void) { { struct Q5 *y5; struct Q5 { int b; }; y5->b; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:60: warning: expression result unused{{$}}
void f6(void) { struct Q6 *y6; { struct Q6 { int b; }; y6->b; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: error: incomplete definition of type 'struct Q6'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: note: forward declaration of 'struct Q6'{{$}}
void f7(void) { struct S y7; y7.a = 1; { struct S { int z7; } y7; y7.z = 1; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:70: error: no member named 'z' in 'struct S'{{$}}
void f8(void) { struct I { int z8; }; struct I y8; pi = &y8; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:55: warning: incompatible pointer types assigning to 'struct I *' from 'struct I *'{{$}}
void f9(void) { { struct I; struct I { int z9; }; } pi->z9; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:55: error: incomplete definition of type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-23]]:237: note: forward declaration of 'struct I'{{$}}
void f10(void) { struct Q10; { struct Q10 { int a; } x10; } struct Q10 y10; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:72: error: variable has incomplete type 'struct Q10'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: note: forward declaration of 'struct Q10'{{$}}
void f11(void) { enum Q11 { Q111 } x11 = Q111; { enum Q11 { Q211 } y11 = Q211; } }
void f12(void) { enum { Q112, Q112 }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: redefinition of enumerator 'Q112'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: note: previous definition is here{{$}}
void f13(void) { enum { EA }; }
void f14(void) { enum { Q114 }; int Q114; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: redefinition of 'Q114' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: note: previous definition is here{{$}}
void f15(void) { int Q115; enum { Q115 }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: redefinition of 'Q115'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: previous definition is here{{$}}
void f16(void) { enum { Q116 = sizeof(int) } x16; char y16[Q116]; }
void f17(void) { enum { Q117 = 1 / 0 }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: expression is not an integer constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: note: division by zero{{$}}
void f18(void) { enum { Q118 = i }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: expression is not an integer constant expression{{$}}
void f19(void) { enum { i219 = 3, j219 = i219 + 1 }; }
void f20(void) { enum { i = 3 }; int x20[i]; }
void f22(void) { union S x22; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of 'S' with tag type that does not match previous declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-48]]:169: note: previous use is here{{$}}
void f23(void) { enum S x23; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of 'S' with tag type that does not match previous declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-51]]:169: note: previous use is here{{$}}
void f24(void) { struct E x24; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of 'E' with tag type that does not match previous declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-54]]:280: note: previous use is here{{$}}
void f25(void) { { union S; union S x25; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: variable has incomplete type 'union S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: note: forward declaration of 'union S'{{$}}
void f26(void) { struct { int a; } x26, y26; x26 = y26; }
void f27(void) { struct { int a; } x27; struct { int a; } y27; x27 = y27; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:68: error: assigning to 'struct (unnamed struct at {{.*}}:[[@LINE-1]]:18)' from incompatible type 'struct (unnamed struct at {{.*}}:[[@LINE-1]]:41)'{{$}}
void f28(void) { struct Q28 { int a; struct Q28 b; }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: error: field has incomplete type 'struct Q28'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: note: definition of 'struct Q28' is not complete until the closing '}'{{$}}
void f29(void) { struct Q29 { int a[i]; }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
void f30(void) { struct Q30 { int (*a)[i]; }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
void f31(void) { struct Q31 { int a[ci]; }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: warning: variable length array folded to constant array as an extension{{$}}
void f32(void) { struct Q32 { int a : i; }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: expression is not an integer constant expression{{$}}
void f33(void) { struct Q33 { int f33(void); }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: field 'f33' declared as a function{{$}}
void f34(void) { struct Q34 { extern int a; }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: type name does not allow storage class to be specified{{$}}
void f35(void) { struct Q35 { int a; } const; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: warning: 'const' ignored on this declaration{{$}}
void f36(void) { static struct Q36 { int a; }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: 'static' ignored on this declaration{{$}}
void f37(void) { struct Q37 { }; }
void f38(void) { struct { int a; }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: declaration does not declare anything{{$}}
void f39(void) { struct Q39 { int a; int a; }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: duplicate member 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: note: previous declaration is here{{$}}
void f40(void) { extern struct Q40 { int a; } x40; }
void f41(void) { typedef struct Q41 { int a; }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: typedef requires a name{{$}}
void f42(void) { typedef struct { int a; } T42; T42 x42 = { 1 }; }
void f43(void) { sizeof(struct Q43 { int a; }); struct Q43 x43; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: expression result unused{{$}}
void f44(void) { (void)(struct Q44 { int a; } *)0; struct Q44 x44; }
void f45(void) { if (sizeof(struct Q45 { int a; })) ; struct Q45 x45; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:53: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:66: error: variable has incomplete type 'struct Q45'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:62: note: forward declaration of 'struct Q45'{{$}}
void f46(void) { for (struct Q46 { int a; } x46; ; ) ; struct Q46 y46; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:67: error: variable has incomplete type 'struct Q46'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:63: note: forward declaration of 'struct Q46'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:54: warning: for loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:54: note: put the semicolon on a separate line to silence this warning{{$}}
void f47(void) { while (sizeof(struct Q47 { int a; })) ; struct Q47 y47; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:69: error: variable has incomplete type 'struct Q47'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:65: note: forward declaration of 'struct Q47'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:56: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:56: note: put the semicolon on a separate line to silence this warning{{$}}
void f48(void) { if (i) sizeof(struct Q48 { int a; }); struct Q48 y48; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:67: error: variable has incomplete type 'struct Q48'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:63: note: forward declaration of 'struct Q48'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:25: warning: expression result unused{{$}}
void f49(void) { i = ((struct Q49 { int a; }){ 1 }).a; struct Q49 x49; }
void f50(void) { struct Q50 { int a; } x50 = { 1 }, *y50 = &x50; }
void f51(void) { _Static_assert(1, "a"); }
void f52(void) { _Static_assert(0, "a"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: static assertion failed: a{{$}}
void f53(void) { _Static_assert(0); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: '_Static_assert' with no message is a C23 extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: error: static assertion failed{{$}}
void f54(void) { _Static_assert(sizeof(int) == 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: warning: '_Static_assert' with no message is a C23 extension{{$}}
void f55(void) { _Static_assert(i, "a"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: static assertion expression is not an integral constant expression{{$}}
void f56(void) { _Static_assert(ci, "a"); }
void f57(void) { const int x57 = 1; _Static_assert(x57, "a"); }
void f58(void) { _Static_assert(1 == 2, "a"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: static assertion failed due to requirement '1 == 2': a{{$}}
void f59(void) { _Static_assert(1.0, "a"); }
void f60(void) { ; }
void f61(void) { ;;; }
void f62(void) { int x62;; }
void f63(void) { struct S; }
void f64(void) { enum E; }
void f65(void) { enum Nope265; }
void f66(void) { struct Q66 { int a; } x66; struct Q66 *y66 = &x66; { typedef struct Q66 R66; R66 *z66 = y66; } }
void f67(void) { int x67 = sizeof(struct S { char c; }), y67 = sizeof(struct S); }
// CHECK-NEXT: {{^}}END{{$}}
