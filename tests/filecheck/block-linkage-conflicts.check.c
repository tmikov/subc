// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Declarations with linkage in blocks inside one where such a declaration conflicts with a name
// without linkage: Clang looks no further than that one, but for those of closed blocks.
// clang-format off
char c1; void f1(void) { int c1(int); { int c1(int); } }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:30: error: redefinition of 'c1' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:6: note: previous definition is here{{$}}
char c2; void f2(void) { int c2(int); { int c2(long); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: redefinition of 'c2' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:6: note: previous definition is here{{$}}
char c3; void f3(void) { int c3(int); { extern char c3; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: redefinition of 'c3' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:6: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:53: error: redefinition of 'c3' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:30: note: previous definition is here{{$}}
char c4; void f4(void) { int c4(int); { extern int c4; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: redefinition of 'c4' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:6: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:52: error: redefinition of 'c4' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:30: note: previous definition is here{{$}}
char c5; void f5(void) { int c5(int); { extern int c5 = 1; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: redefinition of 'c5' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:6: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:52: error: redefinition of 'c5' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:30: note: previous definition is here{{$}}
char c6; void f6(void) { extern int c6; { extern int c6; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: redeclaration of 'c6' with a different type: 'int' vs 'char'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:6: note: previous definition is here{{$}}
char c7; void f7(void) { extern int c7; { extern long c7; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: redeclaration of 'c7' with a different type: 'int' vs 'char'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:6: note: previous definition is here{{$}}
char c8; void f8(void) { extern int c8; { extern char c8; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: redeclaration of 'c8' with a different type: 'int' vs 'char'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:6: note: previous definition is here{{$}}
char c9; void f9(void) { extern int c9; { int c9(int); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: redeclaration of 'c9' with a different type: 'int' vs 'char'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:6: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:47: error: redefinition of 'c9' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:37: note: previous definition is here{{$}}
char c10; void f10(void) { extern int c10; extern int c10; extern long c10; int c10(int); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: redeclaration of 'c10' with a different type: 'int' vs 'char'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:6: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:72: error: redeclaration of 'c10' with a different type: 'long' vs 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:55: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:81: error: redefinition of 'c10' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:55: note: previous definition is here{{$}}
char c11; void f11(void) { extern int c11; { int c11(int); } } void g11(void) { int c11(int); extern char c11; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: redeclaration of 'c11' with a different type: 'int' vs 'char'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:6: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:50: error: redefinition of 'c11' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:39: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:85: error: redefinition of 'c11' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:6: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:107: error: redefinition of 'c11' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:85: note: previous definition is here{{$}}
int c12(int); void f12(void) { extern int c12; { int c12(long); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: redefinition of 'c12' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:54: error: redefinition of 'c12' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:43: note: previous definition is here{{$}}
int c13(int); void f13(void) { extern int c13; { int c13(int); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: redefinition of 'c13' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:54: error: redefinition of 'c13' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:43: note: previous definition is here{{$}}
int c14(int); void f14(void) { int c14(long); { int c14(void); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: conflicting types for 'c14'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous declaration is here{{$}}
int c15(int); void f15(void) { int c15(long); { int c15(int); { int c15(void); } } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: conflicting types for 'c15'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous declaration is here{{$}}
int c16(int); void f16(void) { int c16(long); { extern int c16; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: conflicting types for 'c16'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:60: error: redefinition of 'c16' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:36: note: previous definition is here{{$}}
char c17; void f17(int c17) { extern int c17; { extern int c17; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: extern declaration of 'c17' follows non-extern declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: note: previous definition is here{{$}}
char c18; void f18(int c18) { extern int c18; { extern char c18; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: extern declaration of 'c18' follows non-extern declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: note: previous definition is here{{$}}
char c19; void f19(int c19) { int c19(int); { extern int c19; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: redefinition of 'c19' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: note: previous definition is here{{$}}
void f20(int c20) { extern int c20; { extern long c20; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: extern declaration of 'c20' follows non-extern declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: note: previous definition is here{{$}}
void f21(int c21) { extern int c21; { extern long c21; } } extern char c21;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: extern declaration of 'c21' follows non-extern declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:72: error: redeclaration of 'c21' with a different type: 'char' vs 'long'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:51: note: previous declaration is here{{$}}
void f22(int c22) { extern int c22; } extern char c22;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: extern declaration of 'c22' follows non-extern declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: note: previous definition is here{{$}}
void f23(void) { int c23; int c23(int); { int c23(long); } } int c23(void);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: redefinition of 'c23' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:66: error: conflicting types for 'c23'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:47: note: previous declaration is here{{$}}
void f24(void) { int c24; int c24(int); { extern long c24; } } int c24;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: redefinition of 'c24' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:68: error: redefinition of 'c24' with a different type: 'int' vs 'long'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:55: note: previous declaration is here{{$}}
void f25(void) { int c25; extern int c25; { extern long c25; } } char c25;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: extern declaration of 'c25' follows non-extern declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:71: error: redefinition of 'c25' with a different type: 'char' vs 'long'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:57: note: previous declaration is here{{$}}
static int c26(int); void f26(void) { static int c26(long); { int c26(void); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: function declared in block scope cannot have 'static' storage class{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:50: error: conflicting types for 'c26'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:12: note: previous declaration is here{{$}}
char c27; void f27(void) { extern char c27 = 1; { extern int c27; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: declaration of block scope identifier with linkage cannot have an initializer{{$}}
char c28; void f28(void) { static int c28(int); { int c28(long); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: function declared in block scope cannot have 'static' storage class{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: error: redefinition of 'c28' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:6: note: previous definition is here{{$}}
void f29(void) { static int c29(int); { int c29(long); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: function declared in block scope cannot have 'static' storage class{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:45: error: conflicting types for 'c29'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: note: previous declaration is here{{$}}
void f30(char *c30) { extern int c30; c30 = 1.0 + ""; c30 = 1.0; *c30 = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: redeclaration of 'c30' with a different type: 'int' vs 'char *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:49: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:59: error: assigning to 'char *' from incompatible type 'double'{{$}}
void f31(char *c31) { extern int c31; { extern char *c31(int); } { extern int c31; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: redeclaration of 'c31' with a different type: 'int' vs 'char *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:79: error: redefinition of 'c31' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:54: note: previous definition is here{{$}}
void f32(char *c32) { extern int c32; { extern char *c32(int); extern int c32; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: redeclaration of 'c32' with a different type: 'int' vs 'char *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:75: error: redefinition of 'c32' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:54: note: previous definition is here{{$}}
void f33(char *c33) { extern int c33; { extern int c33; } { extern long c33; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: redeclaration of 'c33' with a different type: 'int' vs 'char *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:73: error: redeclaration of 'c33' with a different type: 'long' vs 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:52: note: previous declaration is here{{$}}
void f34(char *c34) { { extern int c34; } { extern long c34; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:57: error: redeclaration of 'c34' with a different type: 'long' vs 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: note: previous declaration is here{{$}}
char c35; void f35(char *c35) { extern int c35; { extern long c35; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: redeclaration of 'c35' with a different type: 'int' vs 'char *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: note: previous definition is here{{$}}
char c36; void f36(char *c36) { extern char c36; { extern long c36; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: error: redeclaration of 'c36' with a different type: 'char' vs 'char *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: note: previous definition is here{{$}}
char c37; void f37(char *c37) { extern int c37; { extern long c37; } { extern int c37; } { int c37(int); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: redeclaration of 'c37' with a different type: 'int' vs 'char *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:83: error: redeclaration of 'c37' with a different type: 'int' vs 'long'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:63: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:96: error: redefinition of 'c37' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:63: note: previous definition is here{{$}}
char c38; void f38(char *c38) { extern int c38; { int c38(int); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: redeclaration of 'c38' with a different type: 'int' vs 'char *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: note: previous definition is here{{$}}
char c39; void f39(char *c39) { int c39(int); { extern int c39; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: redefinition of 'c39' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: note: previous definition is here{{$}}
char c40; void f40(char *c40) { int c40(int); { int c40(long); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: redefinition of 'c40' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: note: previous definition is here{{$}}
void f41(char *c41) { int c41(int); { int c41(long); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: redefinition of 'c41' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: note: previous definition is here{{$}}
void f42(char *c42) { int c42(int); { int c42(long); } { int c42(char *); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: redefinition of 'c42' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:62: error: conflicting types for 'c42'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:43: note: previous declaration is here{{$}}
void f43(char *c43) { int c43(int); { int c43(long); } { extern int c43; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: redefinition of 'c43' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:69: error: redefinition of 'c43' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:43: note: previous definition is here{{$}}
void f44(char *c44) { int c44(int); { extern int c44; } { int c44(int); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: redefinition of 'c44' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:63: error: redefinition of 'c44' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:50: note: previous definition is here{{$}}
void f45(char *c45) { { int c45(int); } int c45(int); { extern int c45; } { int c45(long); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: error: redefinition of 'c45' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:68: error: redefinition of 'c45' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:29: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:81: error: conflicting types for 'c45'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:29: note: previous declaration is here{{$}}
int c46(int); void f46(char *c46) { int c46(int); { extern int c46; } { int c46(long); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: error: redefinition of 'c46' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:77: error: redefinition of 'c46' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:64: note: previous definition is here{{$}}
void f47(void) { int c47; extern int c47; { extern int c47; } { extern long c47; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: extern declaration of 'c47' follows non-extern declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:77: error: redeclaration of 'c47' with a different type: 'long' vs 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:56: note: previous declaration is here{{$}}
char c48; void f48(void) { int c48; int c48(int); { int c48(int); } { extern long c48; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: error: redefinition of 'c48' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:83: error: redefinition of 'c48' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:57: note: previous definition is here{{$}}
char c49; void f49(void) { int c49; int c49(int); { int c49; { extern long c49; } } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: error: redefinition of 'c49' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}END{{$}}
