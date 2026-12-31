// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only -isystem %S/Inputs/unused-results %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { %subc --target=arm64-apple-macos -fsyntax-only -isystem %S/Inputs/unused-results %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A statement whose value nothing uses, the first and the third clause of a `for`, and the left
// operand of a comma. The diagnostics are Clang 18's.
// clang-format off
#define WUR __attribute__((warn_unused_result))
struct S { int a, arr[3]; volatile int va; volatile _Complex double vc; } s, *ps, fs(void);
enum E { E0, E1 } en; enum Inc; extern volatile enum Inc vinc; extern enum Inc inc;
int i, j, *p, arr[4], f(void), (*pf)(void); long l; double d; _Complex double cd; extern void ev;
volatile int vi, varr[2]; volatile _Complex double vcd; _Atomic int ai; volatile _Atomic int vai;
void *v; volatile void *vv; void fv(void);
int must(void) WUR, why(void) __attribute__((warn_unused_result("why")));
int pure(void) __attribute__((pure)), cnst(void) __attribute__((const));
int merged(void) __attribute__((const)); int merged(void) __attribute__((pure));
int both(void) __attribute__((const, pure)), mustPure(void) WUR __attribute__((pure));
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:5: warning: 'const' attribute imposes more restrictions; 'pure' attribute ignored{{$}}

// The kinds of expression, and where each is reported.
void a01(void) { i; 1; 2.5; 'c'; "s"; __func__; E1; f; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:29: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:34: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:39: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:49: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:53: warning: expression result unused{{$}}
void a02(void) { sizeof(int); sizeof i; _Alignof(int); __builtin_offsetof(struct S, arr); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:56: warning: expression result unused{{$}}
void a03(void) { &i; *p; -i; +i; ~i; !i; &arr; *arr; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:26: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:30: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:34: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:38: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:42: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:48: warning: expression result unused{{$}}
void a04(void) { i + j; i - 1; i * j; i / 3; i % 3; i << 1; i >> 1; i & j; i | j; i ^ j; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:34: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:41: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:48: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:55: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:63: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:71: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:78: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:85: warning: expression result unused{{$}}
void a05(void) { s.a; ps->a; (*ps).arr; p[0]; arr[i]; 1[arr]; s.arr[i + 1]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:36: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:44: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:52: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:60: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:74: warning: expression result unused{{$}}
void a06(void) { (char)i; (int)f(); (long)(i); (int)i; (const int)i; (struct S *)v; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:48: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:56: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:70: warning: expression result unused{{$}}
void a07(void) { (int){1}; (int[]){1, 2}; (struct S){1}; s; inc; en; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:43: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:58: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:61: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:66: warning: expression result unused{{$}}
void a08(void) { fs().a; fs().arr[1]; f() + 1; -f(); f() + f(); !f(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:43: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:48: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:58: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:65: warning: expression result unused{{$}}

// A comparison, not in parentheses.
void b01(void) { i == j; i != j; i < j; i > j; i <= j; i >= j; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: warning: equality comparison result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:28: warning: inequality comparison result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:28: note: use '|=' to turn this inequality comparison into an or-assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:36: warning: relational comparison result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:43: warning: relational comparison result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:50: warning: relational comparison result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:58: warning: relational comparison result unused{{$}}
void b02(void) { (i == j); f() == 1; p == &i; d < 1; __extension__ (i == j); +(i == j); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: warning: equality comparison result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: warning: equality comparison result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:40: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:49: warning: relational comparison result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:21: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:71: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:78: warning: expression result unused{{$}}

// What has an effect, or a value that is not to be missed.
void c01(void) { i = 1; i += 1; i++; --i; f(); fv(); pf(); fs(); }
void c02(void) { (void)i; (void)(i == j); (void)must(); }
void c03(void) { (i = 1); (f()); __extension__ f(); fv(), f(); __builtin_trap(); }
void c04(void) { __atomic_load_n(&i, 0); __sync_synchronize(); __c11_atomic_load(&ai, 0); }

// A volatile object is read as a statement; not where its value goes on, nor if nothing can be.
void d01(void) { vi; (vi); vai; s.va; varr[1]; *(volatile int *)p; __extension__ vi; }
void d02(void) { vi + 1; -vi; (int)vi; varr; fs().va; &vi; ai; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:31: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:40: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:51: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:55: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:60: warning: expression result unused{{$}}
void d03(void) { *vv; vinc; *v; ev; (volatile int)i; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: ISO C does not allow indirection on operand of type 'volatile void *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: warning: expression result unused; assign into a variable to force a volatile load{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:23: warning: expression result unused; assign into a variable to force a volatile load{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:29: warning: ISO C does not allow indirection on operand of type 'void *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:29: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:37: warning: expression result unused{{$}}

// Parentheses, `__extension__`, and what selects one of several, are what is in them.
void e01(void) { (i); ((i + 1)); (((s.a))); __extension__ 1; (__extension__ (i)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:59: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:78: warning: expression result unused{{$}}
void e02(void) { _Generic(1, int: i + 1, default: f()); _Generic(1, int: f(), default: i); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: warning: expression result unused{{$}}
void e03(void) { __builtin_choose_expr(1, i + 1, f()); __builtin_choose_expr(0, i + 1, f()); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: warning: expression result unused{{$}}

// Both operands of `&&` and `||`, both of `?:`.
void g01(void) { i && j; i && f(); f() && i; i || j; i || f(); f() || i; (i == 1) && (j == 1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:83: warning: expression result unused{{$}}
void g02(void) { i ? 1 : 2; i ? f() : 2; i ? 1 : f(); i ? f() : f(); i ?: 1; i ?: f(); f() ?: 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:75: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:95: warning: expression result unused{{$}}
void g03(void) { i ? j == 1 : (j == 2); i && (j ? 1 : 2); i && (j ? f() : 2); i ? fv() : fv(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: warning: converting the result of '?:' with integer constants to a boolean always evaluates to 'true'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:43: warning: expression result unused{{$}}
void g04(void) { f() && pure(); f() ? must() : must(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}

// Commas: the right operand is the value; a literal 0 there is not meant to be used.
void h01(void) { i, j; f(), i; i, f(); i, j, f(); (i, j), i++; i++, (i, j); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:32: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:40: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:43: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:52: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:55: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:70: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:73: warning: expression result unused{{$}}
void h02(void) { f(), 0; f(), (0); f(), 0u; f(), 0L; f(), 1; f(), '\0'; f(), 0.0; f(), (int)0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:59: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:67: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:78: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:88: warning: expression result unused{{$}}
void h03(void) { f(), (f(), 0); (f(), 0) + 1; i, 0; i == 1, j == 1, i = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:55: warning: equality comparison result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:55: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:42: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:47: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:63: warning: left operand of comma operator has no effect{{$}}
void h04(void) { i = (j, 1); i = (j == 1, 1); i = -(j + 1, 2); (void)i, i = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: warning: equality comparison result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:23: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:55: warning: left operand of comma operator has no effect{{$}}
void h05(void) { vi, i = 1; must(), i = 1; pure(), i = 1; s.a, i = 1; i < j, i = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: warning: ignoring return value of function declared with pure attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:73: warning: relational comparison result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:61: warning: left operand of comma operator has no effect{{$}}

// A cast to `void *` was perhaps to be one to `void`: only as the type is written.
typedef void *VoidP;
void k01(void) { (void *)p; (void *)f(); (const void *)p; (void *const)p; (VoidP)p; (void **)p; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: expression result unused; should this cast be to 'void'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: warning: cast to 'void *' from smaller integer type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: warning: expression result unused; should this cast be to 'void'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:42: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:59: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:75: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:85: warning: expression result unused{{$}}
void k02(void) { ((void *)p); (void *)p, i = 1; i ? (void *)p : (void *)&i; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: warning: expression result unused; should this cast be to 'void'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: warning: expression result unused; should this cast be to 'void'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:65: warning: expression result unused; should this cast be to 'void'?{{$}}

// The attributes of a function.
void m01(void) { must(); (must()); __extension__ must(); (int)must(); (long)must(); must() + 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:50: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:58: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:71: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:92: warning: expression result unused{{$}}
void m02(void) { why(); pure(); cnst(); both(); mustPure(); merged(); (pure()); (int)pure(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: warning: ignoring return value of function declared with pure attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:33: warning: ignoring return value of function declared with const attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:41: warning: ignoring return value of function declared with const attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:49: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:61: warning: ignoring return value of function declared with pure attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:72: warning: ignoring return value of function declared with pure attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:81: warning: ignoring return value of function declared with pure attribute{{$}}
void m03(void) { must() == 1; i && must(); i ? must() : 1; i ? 1 : must(); must(), must(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: equality comparison result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:68: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:76: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:84: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:33: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:57: warning: expression result unused{{$}}
void m04(void) { (&must)(); (*must)(); (**must)(); (i ? must : must)(); (0, must)(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:40: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:74: warning: left operand of comma operator has no effect{{$}}
void m05(void) { __builtin_abs(1); __builtin_strlen(""); __builtin_isnan(d); __builtin_bswap32(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: ignoring return value of function declared with const attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:58: warning: ignoring return value of function declared with const attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:78: warning: ignoring return value of function declared with const attribute{{$}}
void m06(void) { __builtin_expect(i, 1); __builtin_constant_p(i); __builtin_huge_val(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: ignoring return value of function declared with const attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: warning: ignoring return value of function declared with const attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:67: warning: ignoring return value of function declared with const attribute{{$}}

// `warn_unused_result` on the type a function returns, and on one of a pointer to a function.
struct WS { int a; } WUR; struct WS ws(void), *pws(void), (*fpws)(void); typedef struct WS WST;
WST wst(void); const struct WS cws(void);
union WU { int a; } WUR wu(void); enum WE { WE0 } WUR we(void);
typedef int WT WUR; typedef WT WT2; typedef const WT WT3; typedef int (*WPF)(void) WUR; WPF wpf;
WT w, wt(void), *pwt(void), (*fpwt)(void), (*wts[2])(void); WT2 wt2(void); WT3 wt3(void);
__typeof__(wt()) wt4(void);
int (*pmust)(void) WUR, (*pmusts[2])(void) WUR, (*ppure)(void) __attribute__((pure));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: warning: 'warn_unused_result' attribute only applies to Objective-C methods, enums, structs, unions, classes, functions, function pointers, and typedefs{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-244]]:28: note: expanded from macro 'WUR'{{$}}
struct M { int (*must)(void) WUR; WT (*wt)(void); } m, *pm;
void n01(void) { ws(); pws(); fpws(); wst(); cws(); wu(); we(); (void)ws(); ws().a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:46: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:53: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:59: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:82: warning: expression result unused{{$}}
void n02(void) { wt(); pwt(); fpwt(); wt2(); wt3(); wt4(); wpf(); wt() + 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:46: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:53: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:72: warning: expression result unused{{$}}
// Clang says nothing of a call of what is no name of a declaration, nor of an atomic operation.
void n03(void) { wts[1](); (0, wt)(); __atomic_load_n(&w, 0); __atomic_exchange_n(&w, 1, 0); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: left operand of comma operator has no effect{{$}}
void n04(int (*par)(void) WUR) { pmust(); (*pmust)(); pmusts[1](); par(); ppure(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:68: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:75: warning: ignoring return value of function declared with pure attribute{{$}}
void n05(void) { m.must(); pm->wt(); (*pm->must)(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:38: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}

// An attribute that a later declaration of a typedef adds is in what is declared after it.
typedef int Late; Late late1(void); typedef int Late WUR; Late late2(void);
typedef int Late; Late late3(void);
void n06(void) { late1(); late2(); late3(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
void n07(void) { typedef int Late; Late late4(void); late4();
  { typedef int In WUR; In in(void); in(); }
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}

// Of a typedef declared again, the attribute stays, and the greater alignment.
typedef int AW; typedef int AW __attribute__((aligned(16))); typedef int AW WUR; AW aw(void);
typedef int WA; typedef int WA WUR; typedef int WA __attribute__((aligned(16))); WA wa(void);
typedef int A16W __attribute__((aligned(16))); typedef int A16W WUR; A16W a16w(void);
typedef int WA16 WUR; typedef int WA16 __attribute__((aligned(16))); WA16 wa16(void);
typedef int A8W4 __attribute__((aligned(8))); typedef int A8W4 WUR __attribute__((aligned(4)));
typedef int A4W8 __attribute__((aligned(4))); typedef int A4W8 WUR __attribute__((aligned(8)));
typedef int A16A8 __attribute__((aligned(16))); typedef int A16A8 __attribute__((aligned(8)));
A8W4 a8w4(void); A4W8 a4w8(void); A16A8 a16a8(void);
_Static_assert(_Alignof(AW) == 16 && _Alignof(WA) == 16 && _Alignof(A16W) == 16, "");
_Static_assert(_Alignof(WA16) == 16 && _Alignof(A8W4) == 8 && _Alignof(A4W8) == 8, "");
void n08(void) { aw(); wa(); a16w(); wa16(); a8w4(); a4w8(); a16a8(); (int)a16w(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:30: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:38: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:46: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:54: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:71: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}

// Clauses of `for`; the condition is used.
void q01(void) { for (i; i; i) { } for (i == 1; i == 1; i == 1) { } for (i, j; i, j; i, j) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: warning: equality comparison result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:59: warning: equality comparison result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:59: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:23: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:29: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:74: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:77: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:80: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:86: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:89: warning: expression result unused{{$}}
void q02(void) { for (must(); must(); must()) { } for (i = 0; i < 3; i++) { } for (vi; ; vi) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
void q03(void) { if (i, j) i++; while (i == 1) i--; switch (i) { case 1: i; default: i + 1; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:74: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:88: warning: expression result unused{{$}}

// What comes from the replacement list of a macro is not reported, unless it must be used; what is
// written in an argument is.
#define ADD(a) ((a) + 1)
#define ID(a) a
#define ID_ADD(a) ID(a + 1)
#define VAR i
#define EQ(a, b) a == b
#define CALL() must()
#define PURE() pure()
#define VOIDP(a) (void *)a
#define COMMA(a) (a, i = 1)
#define CAST_F() (int)f()
#define CAST_TAB() (int)pmusts[0]()
void r01(void) { ADD(i); ID(i); ID(i + 1); ID((i + 1)); VAR; (VAR); VAR + 1; i + VAR; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:50: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:73: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:80: warning: expression result unused{{$}}
void r02(void) { EQ(i, j); ID(i == j); ID((i == j)); ID(EQ(i, j)); (EQ(i, j)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: warning: equality comparison result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:57: warning: equality comparison result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-17]]:20: note: expanded from macro 'EQ'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:57: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-19]]:20: note: expanded from macro 'EQ'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:46: warning: expression result unused{{$}}
void r03(void) { CALL(); PURE(); ID(must()); ID(pure()); CALL() + 1; VOIDP(p); ID((void *)p); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-22]]:16: note: expanded from macro 'CALL'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:49: warning: ignoring return value of function declared with pure attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:83: warning: expression result unused; should this cast be to 'void'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:65: warning: expression result unused{{$}}
void r04(void) { COMMA(i); COMMA(j + 1); COMMA(CALL()); ID((i, j)); ADD(i), i = 1; VAR[arr]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-29]]:16: note: expanded from macro 'CALL'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:36: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:61: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:64: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:91: warning: expression result unused{{$}}
void r05(void) { ID_ADD(i); CAST_F(); CAST_TAB(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-40]]:24: note: expanded from macro 'ID_ADD'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-34]]:20: note: expanded from macro 'CAST_TAB'{{$}}
#include <system.h>
void r06(void) { SYS_ADD(i); SYS_ID(i); SYS_ID(i + 1); SYS_CALL(); SYS_PURE(); SYS_ID_ADD(i); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:56: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}system.h:5:20: note: expanded from macro 'SYS_CALL'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:50: warning: expression result unused{{$}}
void r07(void) { UNREFERENCED_PARAMETER(i); UNREFERENCED_PARAMETER(i + 1); }
#define UNREFERENCED_PARAMETER_(P) (P)
void r08(void) { UNREFERENCED_PARAMETER_(i); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: warning: expression result unused{{$}}

// The text without another cause waits for the closing brace, and is not given of what control
// never comes to; the others come at once, whatever control does.
void t01(void) { i; i == 1; j; must(); i, i = 1; (void *)p; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: equality comparison result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:50: warning: expression result unused; should this cast be to 'void'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:18: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:29: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:40: warning: left operand of comma operator has no effect{{$}}
void t02(void) { return; i; i == 1; must(); pure(); i, i = 1; (void *)p; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: warning: equality comparison result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:45: warning: ignoring return value of function declared with pure attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:63: warning: expression result unused; should this cast be to 'void'?{{$}}
void t03(void) { if (0) { i; must(); } while (1) { } for (i; i; i) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}

// Among the warnings of the same expression, after those of its operators, before those of the
// whole expression.
void w01(void) { i << 40; i / 0; must() / 0; arr[5]; (char)300; 2147483647 + 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:76: warning: overflow in expression; result is -2147483648 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:20: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:29: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:29: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:41: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:41: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:51: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:46: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-412]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:54: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:76: warning: expression result unused{{$}}
void w02(void) { arr[5], i = 1; i << 40, i = 1; i == 2147483647 + 1; !i == 1; p == 0 ? 1 : 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: warning: equality comparison result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:65: warning: overflow in expression; result is -2147483648 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:70: warning: logical not is only applied to the left hand side of this comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:70: note: add parentheses after the '!' to evaluate the comparison first{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:70: note: add parentheses around left hand side expression to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:73: warning: equality comparison result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:23: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:18: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-425]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:35: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:35: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:92: warning: expression result unused{{$}}
void w03(void) { arr[5]; i = 1.5; must(); i << 40; c01; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:23: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:18: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-434]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:45: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:45: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:52: warning: expression result unused{{$}}

// The operand of `sizeof` is not evaluated, unless its type is variably modified.
void x01(int n) { i = sizeof(i, j); i = sizeof(i == 1, j); i = sizeof(must(), 1); }
void x02(int n) { i = sizeof(int[(i, n)]); i = sizeof(int[(i == 1, n)]); int a[(i, n)]; (void)a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:62: warning: equality comparison result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:62: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:62: warning: equality comparison result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:62: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:35: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:35: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:81: warning: left operand of comma operator has no effect{{$}}
void x03(int n) { i = sizeof(int[(must(), n)]); int a[(must(), n)]; (void)a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:56: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
void x04(int n) { i = _Generic((i == 1, j), int: 1); __typeof__((i == 1, j)) a; a = 1; }
int x05 = sizeof(i == 1, 1);
// CHECK-NEXT: {{^}}END{{$}}
