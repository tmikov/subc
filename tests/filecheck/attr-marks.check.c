// RUN: { o() { echo "== $*"; %subc -fsyntax-only -Xsubc-dump-decls "$@" %s 2>/dev/null; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=arm64-apple-macos | grep -E 'function (sqrt|fma|strlen|nan)'; echo END; } | %filecheck %s

// The marks that attributes and builtins leave on declarations, as the dump shows them: `pure`,
// `const` and `warn_unused_result`, inherited by later declarations, dropped after a definition
// without them, both of two declarations; that of a tag on its first declaration, those of a
// pointer to a function on objects, members and parameters too; `cleanup=` of an automatic object.
// The functions Clang knows to set no `errno` differ by target.
// clang-format off
int f1(void) __attribute__((pure));
int f1(void);
int f2(void) __attribute__((const, pure));
int f3(void) __attribute__((pure));
int f3(void) __attribute__((const));
int f3(void);
void f4(void) __attribute__((const));
int f5(void) __attribute__((warn_unused_result));
int f5(void) { return 0; }
int f6(void) { return 0; }
int f6(void) __attribute__((warn_unused_result, const));
int f7(void) { return 0; }
int f7(void) __attribute__((pure));
int v1 __attribute__((pure, const));
struct s1 { int m; } __attribute__((warn_unused_result));
struct s2;
struct __attribute__((warn_unused_result)) s2 { int m; };
struct s3 { int m; };
struct __attribute__((warn_unused_result)) s3;
enum __attribute__((warn_unused_result)) e1 { E1 };
struct __attribute__((warn_unused_result)) s4;
typedef int t1 __attribute__((warn_unused_result));
int (*v2)(void) __attribute__((warn_unused_result));
struct s5 { int (*m1)(void) __attribute__((warn_unused_result));
  int (*m2)(void) __attribute__((const)); };
int f8(int (*p1)(void) __attribute__((warn_unused_result)), int (*p2)(void) __attribute__((pure)));
double sqrt(double);
double fma(double, double, double);
unsigned long strlen(const char *);
double nan(const char *);
int abs(int);
int abs(int) __attribute__((pure));
static double fabs(double);
void done(int *p);
void body(void) {
  int a1 __attribute__((cleanup(done))), a2;
  __attribute__((cleanup(done))) int a3 = 1;
  int a4(void) __attribute__((pure));
}

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}function f1 'int (void)' external pure 9:5{{$}}
// CHECK-NEXT: {{^}}function f1 'int (void)' external pure 10:5{{$}}
// CHECK-NEXT: {{^}}function f2 'int (void)' external const 11:5{{$}}
// CHECK-NEXT: {{^}}function f3 'int (void)' external pure 12:5{{$}}
// CHECK-NEXT: {{^}}function f3 'int (void)' external pure const 13:5{{$}}
// CHECK-NEXT: {{^}}function f3 'int (void)' external pure const 14:5{{$}}
// CHECK-NEXT: {{^}}function f4 'void (void)' external 15:6{{$}}
// CHECK-NEXT: {{^}}function f5 'int (void)' external warn_unused_result 16:5{{$}}
// CHECK-NEXT: {{^}}function f5 'int (void)' external definition warn_unused_result 17:5{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    return 0 'int'{{$}}
// CHECK-NEXT: {{^}}function f6 'int (void)' external definition 18:5{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    return 0 'int'{{$}}
// CHECK-NEXT: {{^}}function f6 'int (void)' external 19:5{{$}}
// CHECK-NEXT: {{^}}function f7 'int (void)' external definition 20:5{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    return 0 'int'{{$}}
// CHECK-NEXT: {{^}}function f7 'int (void)' external 21:5{{$}}
// CHECK-NEXT: {{^}}var v1 'int' external tentative pure const 22:5 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}struct s1 'struct s1' none definition warn_unused_result 23:8 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}  member m 'int' offset=0{{$}}
// CHECK-NEXT: {{^}}struct s2 'struct s2' none warn_unused_result 24:8{{$}}
// CHECK-NEXT: {{^}}struct s2 'struct s2' none definition 25:44 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}  member m 'int' offset=0{{$}}
// CHECK-NEXT: {{^}}struct s3 'struct s3' none definition 26:8 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}  member m 'int' offset=0{{$}}
// CHECK-NEXT: {{^}}struct s3 'struct s3' none 27:44{{$}}
// CHECK-NEXT: {{^}}enum e1 'enum e1' none definition warn_unused_result 28:42 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}  enum-const E1 'int' = 0{{$}}
// CHECK-NEXT: {{^}}struct s4 'struct s4' none warn_unused_result 29:44 incomplete{{$}}
// CHECK-NEXT: {{^}}typedef t1 'int' none warn_unused_result 30:13 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v2 'int (*)(void)' external tentative warn_unused_result 31:7 size=8 align=8{{$}}
// CHECK-NEXT: {{^}}struct s5 'struct s5' none definition 32:8 size=16 align=8{{$}}
// CHECK-NEXT: {{^}}  member m1 'int (*)(void)' offset=0 warn_unused_result{{$}}
// CHECK-NEXT: {{^}}  member m2 'int (*)(void)' offset=8 const{{$}}
// CHECK-NEXT: {{^}}function f8 'int (int (*)(void), int (*)(void))' external 34:5{{$}}
// CHECK-NEXT: {{^}}  param p1 'int (*)(void)' warn_unused_result{{$}}
// CHECK-NEXT: {{^}}  param p2 'int (*)(void)' pure{{$}}
// CHECK-NEXT: {{^}}function sqrt 'double (double)' external 35:8{{$}}
// CHECK-NEXT: {{^}}  param (unnamed) 'double'{{$}}
// CHECK-NEXT: {{^}}function fma 'double (double, double, double)' external const 36:8{{$}}
// CHECK-NEXT: {{^}}  param (unnamed) 'double'{{$}}
// CHECK-NEXT: {{^}}  param (unnamed) 'double'{{$}}
// CHECK-NEXT: {{^}}  param (unnamed) 'double'{{$}}
// CHECK-NEXT: {{^}}function strlen 'unsigned long (const char *)' external 37:15{{$}}
// CHECK-NEXT: {{^}}  param (unnamed) 'const char *'{{$}}
// CHECK-NEXT: {{^}}function nan 'double (const char *)' external pure 38:8{{$}}
// CHECK-NEXT: {{^}}  param (unnamed) 'const char *'{{$}}
// CHECK-NEXT: {{^}}function abs 'int (int)' external const 39:5{{$}}
// CHECK-NEXT: {{^}}  param (unnamed) 'int'{{$}}
// CHECK-NEXT: {{^}}function abs 'int (int)' external pure const 40:5{{$}}
// CHECK-NEXT: {{^}}  param (unnamed) 'int'{{$}}
// CHECK-NEXT: {{^}}function fabs 'double (double)' static internal 41:15{{$}}
// CHECK-NEXT: {{^}}  param (unnamed) 'double'{{$}}
// CHECK-NEXT: {{^}}function done 'void (int *)' external 42:6{{$}}
// CHECK-NEXT: {{^}}  param p 'int *'{{$}}
// CHECK-NEXT: {{^}}function body 'void (void)' external definition 43:6{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var a1 'int' none definition cleanup=done 44:7 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}      var a2 'int' none definition 44:42 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var a3 'int' none definition cleanup=done 45:38 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}        init 1{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      function a4 'int (void)' external pure 46:7{{$}}
// CHECK-NEXT: {{^}}function sqrt 'double (double)' external const 35:8{{$}}
// CHECK-NEXT: {{^}}function fma 'double (double, double, double)' external const 36:8{{$}}
// CHECK-NEXT: {{^}}function strlen 'unsigned long (const char *)' external 37:15{{$}}
// CHECK-NEXT: {{^}}function nan 'double (const char *)' external pure 38:8{{$}}
// CHECK-NEXT: {{^}}END{{$}}
