// RUN: { o() { echo "== $*"; %subc --target=x86_64-linux-gnu -fsyntax-only -isystem %S/Inputs/functions-used/sys -I%S/Inputs/functions-used "$@" %s 2>&1; echo "exit $?"; }; echo BEGIN; o; o -Xsubc-parse-bodies; o -Xsubc-parse-bodies -DHEADERS; o -Xsubc-parse-bodies -DINLINE -pedantic; o -Xsubc-parse-bodies -DERROR; o -Xsubc-parse-bodies -Wsystem-headers -DSYSTEM; echo END; } | sed -nE "s,^.*/([a-z-]*[.](h|check[.]c):),\\1,; /^[ ]*\\^$/d; /^(BEGIN|END|== |exit |[a-z-]*[.](h|check[.]c):[0-9]+:[0-9]+: )/p" | %filecheck %s

// The functions a file uses and must define itself, those with internal linkage and the inline
// ones, but does not: warnings at the end of the file, in the order of the first uses that may be
// evaluated, and none after an error. A body that is skipped says nothing of what it uses. And
// names with internal linkage in inline functions with external linkage. The expectations are
// Clang 18's.
// clang-format off
#if defined HEADERS
#include <used.h>
#include <system.h>
#elif defined SYSTEM
#include <system.h>
#elif defined INLINE
static int object; static const int constant = 1; static int called(void) { return 1; }
inline int f1(void) { return object + constant; }
inline int f2(void) { return called(); }
extern inline int f3(int n) { static int own; extern int other; int (*p)[n];
  return own + other + sizeof(p[called()]); }
static inline int f4(void) { return object; }
inline static int f5(void);
int f5(void) { return object; }
inline int f6(void) { struct { int m[sizeof(object)]; } s; enum { K = sizeof(object) };
  return sizeof(s) + K; }
int f7(void) { return object; }
inline int f8(void);
int f8(void) { return object; }
extern inline __attribute__((gnu_inline)) int f9(void) { return object; }
#elif defined ERROR
static int undefined(void);
int f1(void) { return undefined(); }
int f2(void) { return missing; }
#else
// Used at file scope.
static int a1(void); int (*p1)(void) = a1;
static int a2(void); int v2[sizeof(a2())];
static int a3(void); struct s { int m : sizeof(a3()); };
static int a4(void); __typeof__(a4()) v4;
static int a5(void); int (*p5)(void) = &a5;
// In an evaluated place, or not.
static int b1(void), b2(void), b3(void), b4(void), b5(void), b6(void), b7(void), b8(void), b9(void);
void used(int n, int (*vla)[n], int (*array)[3]) {
  b2(); b1(); b1();
  (void)sizeof(b3()); (void)_Alignof(__typeof__(b3())); (void)__builtin_constant_p(b4());
  int a[b5()]; (void)a; (void)sizeof(int[b6()]);
  (void)sizeof(vla[b7()]); (void)sizeof(array[b8()]);
  if (0) b9();
}
// The operands `_Generic` and `__builtin_choose_expr` do not choose count, the control does not.
static int c1(void), c2(void), c3(void), c4(void), c5(void);
int chosen(void) {
  return _Generic(c1(), int: c2(), default: c3()) + __builtin_choose_expr(1, c4(), c5());
}
// The bound of a parameter of a definition is evaluated, that of a prototype is not.
static int d1(void), d2(void);
void bound(int a[d1()]);
void bound_defined(int a[d2()]) { }
// Defined before, after or never; declared again after the use.
static int e1(void) { return 1; }
static int e2(void), e3(void), e4(void);
int define(void) { return e1() + e2() + e3() + e4(); }
static int e2(void) { return 1; }
static int e3(void) __attribute__((alias("define")));
static int e4(void);
// `inline`: with external linkage it needs a definition too, but as GNU's `inline`.
inline int g1(void); extern inline int g2(void); int g3(void); int g4(void); inline int g5(void);
extern inline __attribute__((gnu_inline)) int g6(void); static inline int g7(void);
int inlined(void) { return g1() + g2() + g3() + g4() + sizeof(g5()) + g6() + g7(); }
inline int g3(void);
inline int g4(void) { return 1; }
// In a block; a builtin; a call no definition is needed for.
inline int abs(int); extern int external(void);
int declared(void) { extern int a5(void), b9(void); return a5() + b9() + abs(1) + external(); }
#endif
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== {{$}}
// CHECK-NEXT: {{.*}}.c:35:12: warning: function 'a1' has internal linkage but is not defined
// CHECK-NEXT: {{.*}}.c:35:40: note: used here
// CHECK-NEXT: {{.*}}.c:39:12: warning: function 'a5' has internal linkage but is not defined
// CHECK-NEXT: {{.*}}.c:39:41: note: used here
// CHECK-NEXT: {{.*}}.c:55:12: warning: function 'd1' has internal linkage but is not defined
// CHECK-NEXT: {{.*}}.c:56:18: note: used here
// CHECK-NEXT: {{.*}}.c:55:22: warning: function 'd2' has internal linkage but is not defined
// CHECK-NEXT: {{.*}}.c:57:26: note: used here
// CHECK-NEXT: {{^}}exit 0{{$}}
// CHECK-NEXT: {{^}}== -Xsubc-parse-bodies{{$}}
// CHECK-NEXT: {{.*}}.c:35:12: warning: function 'a1' has internal linkage but is not defined
// CHECK-NEXT: {{.*}}.c:35:40: note: used here
// CHECK-NEXT: {{.*}}.c:39:12: warning: function 'a5' has internal linkage but is not defined
// CHECK-NEXT: {{.*}}.c:39:41: note: used here
// CHECK-NEXT: {{.*}}.c:41:22: warning: function 'b2' has internal linkage but is not defined
// CHECK-NEXT: {{.*}}.c:43:3: note: used here
// CHECK-NEXT: {{.*}}.c:41:12: warning: function 'b1' has internal linkage but is not defined
// CHECK-NEXT: {{.*}}.c:43:9: note: used here
// CHECK-NEXT: {{.*}}.c:41:42: warning: function 'b4' has internal linkage but is not defined
// CHECK-NEXT: {{.*}}.c:44:84: note: used here
// CHECK-NEXT: {{.*}}.c:41:52: warning: function 'b5' has internal linkage but is not defined
// CHECK-NEXT: {{.*}}.c:45:9: note: used here
// CHECK-NEXT: {{.*}}.c:41:62: warning: function 'b6' has internal linkage but is not defined
// CHECK-NEXT: {{.*}}.c:45:42: note: used here
// CHECK-NEXT: {{.*}}.c:41:72: warning: function 'b7' has internal linkage but is not defined
// CHECK-NEXT: {{.*}}.c:46:20: note: used here
// CHECK-NEXT: {{.*}}.c:41:92: warning: function 'b9' has internal linkage but is not defined
// CHECK-NEXT: {{.*}}.c:47:10: note: used here
// CHECK-NEXT: {{.*}}.c:50:22: warning: function 'c2' has internal linkage but is not defined
// CHECK-NEXT: {{.*}}.c:52:30: note: used here
// CHECK-NEXT: {{.*}}.c:50:32: warning: function 'c3' has internal linkage but is not defined
// CHECK-NEXT: {{.*}}.c:52:45: note: used here
// CHECK-NEXT: {{.*}}.c:50:42: warning: function 'c4' has internal linkage but is not defined
// CHECK-NEXT: {{.*}}.c:52:78: note: used here
// CHECK-NEXT: {{.*}}.c:50:52: warning: function 'c5' has internal linkage but is not defined
// CHECK-NEXT: {{.*}}.c:52:84: note: used here
// CHECK-NEXT: {{.*}}.c:55:12: warning: function 'd1' has internal linkage but is not defined
// CHECK-NEXT: {{.*}}.c:56:18: note: used here
// CHECK-NEXT: {{.*}}.c:55:22: warning: function 'd2' has internal linkage but is not defined
// CHECK-NEXT: {{.*}}.c:57:26: note: used here
// CHECK-NEXT: {{.*}}.c:60:32: warning: function 'e4' has internal linkage but is not defined
// CHECK-NEXT: {{.*}}.c:61:48: note: used here
// CHECK-NEXT: {{.*}}.c:66:12: warning: inline function 'g1' is not defined
// CHECK-NEXT: {{.*}}.c:68:28: note: used here
// CHECK-NEXT: {{.*}}.c:66:40: warning: inline function 'g2' is not defined
// CHECK-NEXT: {{.*}}.c:68:35: note: used here
// CHECK-NEXT: {{.*}}.c:67:75: warning: function 'g7' has internal linkage but is not defined
// CHECK-NEXT: {{.*}}.c:68:78: note: used here
// CHECK-NEXT: {{.*}}.c:66:54: warning: inline function 'g3' is not defined
// CHECK-NEXT: {{^}}exit 0{{$}}
// CHECK-NEXT: {{^}}== -Xsubc-parse-bodies -DHEADERS{{$}}
// CHECK-NEXT: {{^}}used.h:10:3: warning: static variable 'h_object' is used in an inline function with external linkage{{$}}
// CHECK-NEXT: {{^}}used.h:9:1: note: use 'static' to give inline function 'h_external' internal linkage{{$}}
// CHECK-NEXT: {{^}}used.h:4:12: note: 'h_object' declared here{{$}}
// CHECK-NEXT: {{^}}used.h:10:14: warning: static variable 'h_constant' is used in an inline function with external linkage{{$}}
// CHECK-NEXT: {{^}}used.h:9:1: note: use 'static' to give inline function 'h_external' internal linkage{{$}}
// CHECK-NEXT: {{^}}used.h:5:18: note: 'h_constant' declared here{{$}}
// CHECK-NEXT: {{^}}used.h:10:34: warning: static variable 'h_object' is used in an inline function with external linkage{{$}}
// CHECK-NEXT: {{^}}used.h:9:1: note: use 'static' to give inline function 'h_external' internal linkage{{$}}
// CHECK-NEXT: {{^}}used.h:4:12: note: 'h_object' declared here{{$}}
// CHECK-NEXT: {{^}}used.h:11:21: warning: static function 'h_function' is used in an inline function with external linkage{{$}}
// CHECK-NEXT: {{^}}used.h:9:1: note: use 'static' to give inline function 'h_external' internal linkage{{$}}
// CHECK-NEXT: {{^}}used.h:6:12: note: 'h_function' declared here{{$}}
// CHECK-NEXT: {{^}}used.h:13:10: warning: static function 'h_function' is used in an inline function with external linkage{{$}}
// CHECK-NEXT: {{^}}used.h:9:1: note: use 'static' to give inline function 'h_external' internal linkage{{$}}
// CHECK-NEXT: {{^}}used.h:6:12: note: 'h_function' declared here{{$}}
// CHECK-NEXT: {{^}}used.h:15:44: warning: static function 'h_function' is used in an inline function with external linkage{{$}}
// CHECK-NEXT: {{^}}used.h:6:12: note: 'h_function' declared here{{$}}
// CHECK-NEXT: {{^}}used.h:17:69: warning: static function 'h_function' is used in an inline function with external linkage{{$}}
// CHECK-NEXT: {{^}}used.h:6:12: note: 'h_function' declared here{{$}}
// CHECK-NEXT: {{^}}used.h:6:12: warning: function 'h_function' has internal linkage but is not defined{{$}}
// CHECK-NEXT: {{^}}used.h:13:10: note: used here{{$}}
// CHECK-NEXT: {{^}}used.h:7:19: warning: function 'h_inline' has internal linkage but is not defined{{$}}
// CHECK-NEXT: {{^}}used.h:13:26: note: used here{{$}}
// CHECK-NEXT: {{^}}used.h:8:12: warning: function 'h_const' has internal linkage but is not defined{{$}}
// CHECK-NEXT: {{^}}used.h:13:40: note: used here{{$}}
// CHECK-NEXT: {{^}}used.h:19:12: warning: function 'h_undefined' has internal linkage but is not defined{{$}}
// CHECK-NEXT: {{^}}used.h:20:41: note: used here{{$}}
// CHECK-NEXT: {{^}}exit 0{{$}}
// CHECK-NEXT: {{^}}== -Xsubc-parse-bodies -DINLINE -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:16:30: warning: static variable 'object' is used in an inline function with external linkage
// CHECK-NEXT: {{.*}}.c:16:1: note: use 'static' to give inline function 'f1' internal linkage
// CHECK-NEXT: {{.*}}.c:15:12: note: 'object' declared here
// CHECK-NEXT: {{.*}}.c:16:39: warning: static variable 'constant' is used in an inline function with external linkage
// CHECK-NEXT: {{.*}}.c:16:1: note: use 'static' to give inline function 'f1' internal linkage
// CHECK-NEXT: {{.*}}.c:15:37: note: 'constant' declared here
// CHECK-NEXT: {{.*}}.c:17:30: warning: static function 'called' is used in an inline function with external linkage
// CHECK-NEXT: {{.*}}.c:17:1: note: use 'static' to give inline function 'f2' internal linkage
// CHECK-NEXT: {{.*}}.c:15:62: note: 'called' declared here
// CHECK-NEXT: {{.*}}.c:19:33: warning: static function 'called' is used in an inline function with external linkage
// CHECK-NEXT: {{.*}}.c:15:62: note: 'called' declared here
// CHECK-NEXT: {{.*}}.c:19:33: warning: static function 'called' is used in an inline function with external linkage
// CHECK-NEXT: {{.*}}.c:15:62: note: 'called' declared here
// CHECK-NEXT: {{.*}}.c:23:78: warning: static variable 'object' is used in an inline function with external linkage
// CHECK-NEXT: {{.*}}.c:23:1: note: use 'static' to give inline function 'f6' internal linkage
// CHECK-NEXT: {{.*}}.c:15:12: note: 'object' declared here
// CHECK-NEXT: {{.*}}.c:27:23: warning: static variable 'object' is used in an inline function with external linkage
// CHECK-NEXT: {{.*}}.c:26:1: note: use 'static' to give inline function 'f8' internal linkage
// CHECK-NEXT: {{.*}}.c:15:12: note: 'object' declared here
// CHECK-NEXT: {{.*}}.c:28:65: warning: static variable 'object' is used in an inline function with external linkage
// CHECK-NEXT: {{.*}}.c:15:12: note: 'object' declared here
// CHECK-NEXT: {{^}}exit 0{{$}}
// CHECK-NEXT: {{^}}== -Xsubc-parse-bodies -DERROR{{$}}
// CHECK-NEXT: {{.*}}.c:32:23: error: use of undeclared identifier 'missing'
// CHECK-NEXT: {{^}}exit 1{{$}}
// CHECK-NEXT: {{^}}== -Xsubc-parse-bodies -Wsystem-headers -DSYSTEM{{$}}
// CHECK-NEXT: {{^}}system.h:6:38: warning: static variable 's_object' is used in an inline function with external linkage{{$}}
// CHECK-NEXT: {{^}}system.h:6:1: note: use 'static' to give inline function 's_external' internal linkage{{$}}
// CHECK-NEXT: {{^}}system.h:3:12: note: 's_object' declared here{{$}}
// CHECK-NEXT: {{^}}system.h:6:49: warning: static function 's_undefined' is used in an inline function with external linkage{{$}}
// CHECK-NEXT: {{^}}system.h:6:1: note: use 'static' to give inline function 's_external' internal linkage{{$}}
// CHECK-NEXT: {{^}}system.h:4:12: note: 's_undefined' declared here{{$}}
// CHECK-NEXT: {{^}}system.h:4:12: warning: function 's_undefined' has internal linkage but is not defined{{$}}
// CHECK-NEXT: {{^}}system.h:6:49: note: used here{{$}}
// CHECK-NEXT: {{^}}system.h:5:12: warning: inline function 's_inline' is not defined{{$}}
// CHECK-NEXT: {{^}}system.h:6:65: note: used here{{$}}
// CHECK-NEXT: {{^}}exit 0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
