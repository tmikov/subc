// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Clang's warning about an object with static storage duration in the inline definition of a function
// with external linkage.
// clang-format off
inline int f1(void) { static int a1; static const int b1 = 1; static const int c1[2] = { 1 }; static int *const d1 = 0; static const int *e1; return a1; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:23: warning: non-constant static local variable in inline function may be different in different files{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:1: note: use 'static' to give inline function 'f1' internal linkage{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:121: warning: non-constant static local variable in inline function may be different in different files{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:1: note: use 'static' to give inline function 'f1' internal linkage{{$}}
static inline int f2(void) { static int a2; return a2; }
extern inline int f3(void) { static int a3; return a3; }
extern int f4(void); inline int f4(void) { static int a4; return a4; }
int f5(void); inline int f5(void) { static int a5; return a5; }
inline int f6(void); inline int f6(void) { static int a6, b6; { static int c6; } return a6; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: warning: non-constant static local variable in inline function may be different in different files{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:1: note: use 'static' to give inline function 'f6' internal linkage{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:44: warning: non-constant static local variable in inline function may be different in different files{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:1: note: use 'static' to give inline function 'f6' internal linkage{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:65: warning: non-constant static local variable in inline function may be different in different files{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:1: note: use 'static' to give inline function 'f6' internal linkage{{$}}
inline int f7(void) { static int a7; return a7; } int f7(void);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: non-constant static local variable in inline function may be different in different files{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:1: note: use 'static' to give inline function 'f7' internal linkage{{$}}
inline int f8(void) { static int a8; return a8; } extern int f8(void);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: non-constant static local variable in inline function may be different in different files{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:1: note: use 'static' to give inline function 'f8' internal linkage{{$}}
inline static int f9(void) { static int a9; return a9; }
static int f10(void); inline int f10(void) { static int a10; return a10; }
int f11(void) { static int a11; return a11; }
__attribute__((gnu_inline)) inline int f12(void) { static int a12; return a12; }
__attribute__((gnu_inline)) extern inline int f13(void) { static int a13; return a13; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:59: warning: non-constant static local variable in inline function may be different in different files{{$}}
inline int f14(void) { extern int a14; static _Thread_local int b14; int f14(void); static int c14; return a14; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: warning: non-constant static local variable in inline function may be different in different files{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:1: note: use 'static' to give inline function 'f14' internal linkage{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:85: warning: non-constant static local variable in inline function may be different in different files{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:1: note: use 'static' to give inline function 'f14' internal linkage{{$}}
inline int f15(void) { typedef int T15; static struct { const int m; } a15; static volatile int b15; static const volatile int c15; return b15; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: warning: non-constant static local variable in inline function may be different in different files{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:1: note: use 'static' to give inline function 'f15' internal linkage{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:77: warning: non-constant static local variable in inline function may be different in different files{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:1: note: use 'static' to give inline function 'f15' internal linkage{{$}}
void g16(void) { int f16(void); } inline int f16(void) { static int a16; return a16; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: warning: non-constant static local variable in inline function may be different in different files{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: note: use 'static' to give inline function 'f16' internal linkage{{$}}
void g17(void) { extern int f17(void); } inline int f17(void) { static int a17; return a17; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:65: warning: non-constant static local variable in inline function may be different in different files{{$}}
inline int f18(void) { return 1; } inline int g18(void) { static int a18; return f18(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:59: warning: non-constant static local variable in inline function may be different in different files{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: note: use 'static' to give inline function 'g18' internal linkage{{$}}
void g19(void) { f19(); } inline int f19() { static int a19; return a19; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared function 'f19'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: warning: non-constant static local variable in inline function may be different in different files{{$}}
inline int f20(void) { for (static int a20; ; ) ; static int f20(void); static int b20[]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: non-constant static local variable in inline function may be different in different files{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:1: note: use 'static' to give inline function 'f20' internal linkage{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:40: error: declaration of non-local variable in 'for' loop{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:51: error: function declared in block scope cannot have 'static' storage class{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:73: warning: non-constant static local variable in inline function may be different in different files{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:1: note: use 'static' to give inline function 'f20' internal linkage{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:84: error: definition of variable with array type needs an explicit size or an initializer{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:49: warning: for loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:49: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}END{{$}}
