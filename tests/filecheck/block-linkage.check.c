// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Declarations with linkage in blocks (C11 6.2.2, 6.2.7): each is compared with every other one of
// the entity, those of closed blocks and of other functions included; the type a block completes
// stays in it.
// clang-format off
static int x1; void f1(void) { extern int x1; }
int x2; void f2(void) { extern int x2; x2 = 1; }
extern int x3; void f3(void) { extern int x3; }
int x4; void f4(void) { extern float x4; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:38: error: redeclaration of 'x4' with a different type: 'float' vs 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous definition is here{{$}}
static int x5; void f5(void) { extern float x5; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: error: redeclaration of 'x5' with a different type: 'float' vs 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:12: note: previous definition is here{{$}}
void f6(void) { extern int x6; } float x6;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: redefinition of 'x6' with a different type: 'float' vs 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: note: previous declaration is here{{$}}
void f7(void) { extern int x7; } int x7;
void f8(void) { extern int x8; } static int x8;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: error: static declaration of 'x8' follows non-static declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: note: previous declaration is here{{$}}
void f9(void) { extern int x9; } extern int x9;
void f10(void) { extern int x10; } void g10(void) { extern float x10; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:66: error: redeclaration of 'x10' with a different type: 'float' vs 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: note: previous declaration is here{{$}}
void f11(void) { { extern int x11; } { extern float x11; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:53: error: redeclaration of 'x11' with a different type: 'float' vs 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: note: previous declaration is here{{$}}
void f12(void) { extern int x12; extern float x12; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: error: redeclaration of 'x12' with a different type: 'float' vs 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: note: previous declaration is here{{$}}
void f13(void) { extern int x13; extern int x13; }
void f14(void) { extern int x14; { extern int x14; } }
void f15(void) { extern int x15; { extern float x15; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: error: redeclaration of 'x15' with a different type: 'float' vs 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: note: previous declaration is here{{$}}
void f16(void) { int x16; extern int x16; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: extern declaration of 'x16' follows non-extern declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: previous definition is here{{$}}
void f17(void) { extern int x17; int x17; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: non-extern declaration of 'x17' follows extern declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: note: previous declaration is here{{$}}
void f18(void) { static int x18; extern int x18; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: error: non-static declaration of 'x18' follows static declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: note: previous definition is here{{$}}
void f19(void) { extern int x19; static int x19; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: error: static declaration of 'x19' follows non-static declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: note: previous declaration is here{{$}}
void f20(void) { int x20; { extern int x20; } }
static int x21; void f21(void) { int x21; { extern int x21; } }
int x22; void f22(void) { int x22; { extern int x22; } }
int x23; void f23(void) { float x23; { extern float x23; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:53: error: redeclaration of 'x23' with a different type: 'float' vs 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous definition is here{{$}}
static int x24; void f24(void) { extern int x24; { int x24; { extern int x24; } } }
void f25(void) { int x25; { extern int x25; } } static int x25;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:60: error: static declaration of 'x25' follows non-static declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: note: previous declaration is here{{$}}
void f26(void) { static int x26; { extern int x26; x26 = 1; } }
void f27(int x27) { extern int x27; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: extern declaration of 'x27' follows non-extern declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: note: previous definition is here{{$}}
void f28(int x28) { { extern int x28; } } float x28;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: error: redefinition of 'x28' with a different type: 'float' vs 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: note: previous declaration is here{{$}}
void f29(void) { typedef int x29; { extern int x29; } }
typedef int x30; void f30(void) { extern int x30; }
void f31(void) { extern int x31; } typedef int x31;
void f32(void) { extern int x32; } int x32(void);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: redefinition of 'x32' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: note: previous definition is here{{$}}
void f33(void) { extern int x33; } enum { x33 };
enum { x34 }; void f34(void) { extern int x34; }
int x35(void); void f35(void) { extern int x35; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: redefinition of 'x35' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous definition is here{{$}}
void f36(void) { extern int x36[]; } int x36[3];
int x37[3]; void f37(void) { extern int x37[]; sizeof x37; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: warning: expression result unused{{$}}
extern int x38[]; void f38(void) { extern int x38[3]; sizeof x38; } int y38 = sizeof x38;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:55: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:86: error: invalid application of 'sizeof' to an incomplete type 'int[]'{{$}}
void f39(void) { extern int x39[3]; } extern int x39[]; int y39 = sizeof x39;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:74: error: invalid application of 'sizeof' to an incomplete type 'int[]'{{$}}
void f40(void) { extern int x40[3]; } extern int x40[4];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:50: error: redeclaration of 'x40' with a different type: 'int[4]' vs 'int[3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: note: previous declaration is here{{$}}
void f41(void) { extern int x41[3]; { extern int x41[]; int y41 = sizeof x41; } }
void f42(void) { extern int x42[]; { extern int x42[3]; } int y42 = sizeof x42; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:76: error: invalid application of 'sizeof' to an incomplete type 'int[]'{{$}}
void f43(void) { extern _Thread_local int x43; } int x43;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:54: error: non-thread-local declaration of 'x43' follows thread-local declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: note: previous declaration is here{{$}}
_Thread_local int x44; void f44(void) { extern int x44; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:52: error: non-thread-local declaration of 'x44' follows thread-local declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: note: previous definition is here{{$}}
void f45(void) { extern const int x45; } int x45;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: redefinition of 'x45' with a different type: 'int' vs 'const int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: note: previous declaration is here{{$}}
struct Q46 *x46; void f46(void) { struct Q46; extern struct Q46 *x46; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:66: error: redeclaration of 'x46' with a different type: 'struct Q46 *' vs 'struct Q46 *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: note: previous definition is here{{$}}
void f47(void) { struct Q47 { int a; }; extern struct Q47 x47; } struct Q47 { int a; }; struct Q47 x47;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:100: error: redefinition of 'x47' with a different type: 'struct Q47' vs 'struct Q47'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:59: note: previous declaration is here{{$}}
void f48(void) { extern int x48; } int x48 = 1; int x48 = 2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:53: error: redefinition of 'x48'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: note: previous definition is here{{$}}
int x49 = 1; void f49(void) { extern int x49; }
static int x50; void f50(void) { extern int x50; x50 = 1; } int x50;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:65: error: non-static declaration of 'x50' follows static declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:12: note: previous definition is here{{$}}
void f51(void) { extern int f51; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: redefinition of 'f51' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:6: note: previous definition is here{{$}}
void f52(void) { int f52 = 1; f52++; } void g52(void) { f52(); }
void f54(void) { extern int x54; } void g54(void) { x54 = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:53: error: use of undeclared identifier 'x54'{{$}}
void f55(void) { extern int x55 __attribute__((aligned(32))); } int x55;
int x56; void f56(void) { for (int x56 = 0; ; ) { extern int x56; } }
void f57(void) { int g57(void); } float g57(void);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: error: conflicting types for 'g57'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: previous declaration is here{{$}}
void f58(void) { int g58(void); } int g58(void) { return 1; }
void f59(void) { int g59(void); } static int g59(void) { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: static declaration of 'g59' follows non-static declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: previous declaration is here{{$}}
static int g60(void); void f60(void) { int g60(void); g60(); } int g60(void) { return 1; }
static int g61(void); void f61(void) { extern int g61(void); }
void f62(void) { int g62(void); { int g62(int); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: conflicting types for 'g62'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: previous declaration is here{{$}}
void f63(void) { { int g63(void); } { int g63(int); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: conflicting types for 'g63'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: note: previous declaration is here{{$}}
void f64(void) { int g64(void); int g64(int); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: conflicting types for 'g64'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: previous declaration is here{{$}}
void f65(void) { int g65(void); int g65(void); }
void f66(void) { int g66(void); int g66; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: redefinition of 'g66' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: previous definition is here{{$}}
void f67(void) { int g67; int g67(void); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: redefinition of 'g67' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: previous definition is here{{$}}
void f68(void) { int g68; { int g68(void); g68(); } } float g68(void);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:61: error: conflicting types for 'g68'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: note: previous declaration is here{{$}}
static int g69(void); void f69(void) { int g69; { int g69(void); g69(); } }
static int g70; void f70(void) { int g70(void); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: redefinition of 'g70' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:12: note: previous definition is here{{$}}
int g71; void f71(void) { int g71(void); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: redefinition of 'g71' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous definition is here{{$}}
typedef int g72; void f72(void) { int g72(void); }
void f73(void) { int g73(); } int g73(int a) { return a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: note: conflicting prototype is here{{$}}
void f74(void) { int g74(); g74(1); } int g74(int a, int b) { return a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: warning: passing arguments to 'g74' without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:43: note: conflicting prototype is here{{$}}
int g75(int); void f75(void) { int g75(); g75(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:47: error: too few arguments to function call, expected 1, have 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:36: note: 'g75' declared here{{$}}
void f76(void) { int g76(int); } int g76(); void h76(void) { g76(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: conflicting prototype is here{{$}}
void f77(void) { int g77(int); } void h77(void) { g77(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: error: call to undeclared function 'g77'; ISO C99 and later do not support implicit function declarations{{$}}
void f78(void) { int g78(int); } void h78(void) { g78(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: error: call to undeclared function 'g78'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:55: error: too few arguments to function call, expected 1, have 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:22: note: 'g78' declared here{{$}}
void f79(void) { int g79(int); } void h79(void) { extern int g79(); g79(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:62: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: conflicting prototype is here{{$}}
void f80(void) { int f80(void); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: conflicting types for 'f80'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:6: note: previous definition is here{{$}}
int f81(void) { int f81(int); return 0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: conflicting types for 'f81'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous definition is here{{$}}
void f82(int g82) { int g82(void); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: redefinition of 'g82' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: note: previous definition is here{{$}}
void f83(int g83(void)) { extern int g83(void); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: redefinition of 'g83' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: note: previous definition is here{{$}}
void f84(void) { typedef int F84(void); F84 g84; g84(); }
void f85(void) { typedef int F85(void); F85 g85 { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: error: expected ';' at end of declaration{{$}}
void f86(void) { inline int g86(void); g86(); } inline int g86(void) { return 1; }
inline int g87(void) { return 1; } void f87(void) { extern int g87(void); }
void f88(void) { _Noreturn void g88(void); g88(); } void g88(void);
void f89(void) { int printf(const char *, ...); }
void f90(void) { int printf(int); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: incompatible redeclaration of library function 'printf'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:22: note: 'printf' is a builtin with type 'int (const char *, ...)'{{$}}
void f91(void) { int malloc; malloc = 1; }
void f92(void) { float strlen(void); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: incompatible redeclaration of library function 'strlen'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: note: 'strlen' is a builtin with type 'unsigned long (const char *)'{{$}}
void f93(void) { int strlen; }
void f94(void) { double strlen; } int strlen(int);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: warning: incompatible redeclaration of library function 'strlen'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:24: note: 'strlen' is a builtin with type 'unsigned long (const char *)'{{$}}
extern int La1[]; void lf1(void) { extern int La1[3]; } void lg1(void) { extern int La1[]; sizeof La1; } void lh1(void) { extern int La1[4]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:99: error: invalid application of 'sizeof' to an incomplete type 'int[]'{{$}}
int Lm2(); void lf2(void) { int Lm2(int); } void lg2(void) { int Lm2(char *); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:66: note: conflicting prototype is here{{$}}
void lf3(void) { int Lm3(int); } int Lm3(); void lg3(void) { int Lm3(char *); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:38: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:66: note: conflicting prototype is here{{$}}
void lf4(void) { extern int La4[]; } void lg4(void) { extern int La4[3]; } void lg5(void) { extern int La4[]; sizeof La4; } void lh4(void) { extern int La4[4]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:118: error: invalid application of 'sizeof' to an incomplete type 'int[]'{{$}}
extern int La5[]; void lf5(void) { extern int La5[3]; { extern int La5[]; sizeof La5; } sizeof La5; } int La5[4];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:75: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:89: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:107: error: redefinition of 'La5' with a different type: 'int[4]' vs 'int[3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:68: note: previous declaration is here{{$}}
extern float Lx6; void lf6(void) { extern float Lx6; { extern int Lx6; } } int Lx6;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:67: error: redeclaration of 'Lx6' with a different type: 'int' vs 'float'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:80: error: redefinition of 'Lx6' with a different type: 'int' vs 'float'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:49: note: previous declaration is here{{$}}
void lf7(void) { extern float Lx7; } void lg7(void) { extern int Lx7; } void lh7(void) { extern float Lx7; } int Lx7;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:66: error: redeclaration of 'Lx7' with a different type: 'int' vs 'float'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:114: error: redefinition of 'Lx7' with a different type: 'int' vs 'float'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:103: note: previous declaration is here{{$}}
static int Lx8; void lf8(void) { int Lx8; { extern int Lx8; } } static int Lx8;
void lf9(void) { int Lx9; { int Lx9(void); } int Lx9(void); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:50: error: redefinition of 'Lx9' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: previous definition is here{{$}}
void lf10(void) { int Lx10(void); static int Lx10; extern int Lx10; typedef int Lx10; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: redefinition of 'Lx10' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:63: error: redefinition of 'Lx10' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:23: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:81: error: redefinition of 'Lx10' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:23: note: previous definition is here{{$}}
void lf11(void) { extern int Lx11; } static int Lx11; void lg11(void) { extern int Lx11; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: error: static declaration of 'Lx11' follows non-static declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}END{{$}}
