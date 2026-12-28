// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=arm64-apple-macos -DMACOS; echo END; } | %filecheck %s

// The attributes that say how an object or a function is linked, called or generated, at file scope
// and in blocks, with Clang 18's diagnostics: `cleanup` and what its function must be, `section`,
// `alias`, `ifunc`, `weak`, `weakref`, `tls_model`, `pure`, `const`, `warn_unused_result`, `used`,
// `retain`, `nomerge`, and `naked` with a body.
// clang-format off
#ifndef MACOS
int i;
void ok(int *p);
void any(void *p);
void toconst(const int *);
void uns(unsigned *);
void two(int *, int *);
void none(void);
void arr(int (*)[3]);
void byval(int);
int ret(int *);
typedef void Fn(int *);
Fn typed;
static void later(int *);
void listed(p) int *p; {}
void set(int *) __attribute__((overloadable));
void set(char *) __attribute__((overloadable));
struct S { int m; };
int file __attribute__((cleanup(ok)));
void cleanups(int par __attribute__((cleanup(ok)))) {
  int a1 __attribute__((cleanup(ok))), a2 __attribute__((cleanup(any))) = 1;
  int a3 __attribute__((cleanup(toconst), cleanup(ret), cleanup(typed), cleanup(listed)));
  int a4 __attribute__((cleanup(uns)));
  int a5 __attribute__((cleanup(two)));
  int a6 __attribute__((cleanup(none)));
  int a7 __attribute__((cleanup(i)));
  int a8 __attribute__((cleanup(undeclared)));
  int a9 __attribute__((cleanup("ok"), cleanup(&ok), cleanup((ok)), cleanup(1)));
  static int b1 __attribute__((cleanup(ok)));
  extern int b2 __attribute__((cleanup(ok)));
  long b3 __attribute__((cleanup(ok)));
  int b4[3] __attribute__((cleanup(arr))), b5[] __attribute__((cleanup(arr))) = {1, 2, 3};
  const int b6 __attribute__((cleanup(ok))) = 1;
  int b7 __attribute__((cleanup(byval)));
  int b8 __attribute__((cleanup, cleanup(ok, any)));
  struct S s __attribute__((cleanup(ok)));
  int b9 __attribute__((cleanup(b9)));
  __attribute__((cleanup(ok))) int c1, *c2;
  for (int c3 __attribute__((cleanup(uns))) = 0; c3 < 1; ++c3) {}
  enum { E }; int c4 __attribute__((cleanup(E))), c5 __attribute__((cleanup(set)));
  int c6[i] __attribute__((cleanup(any))), c7[i] __attribute__((cleanup(ok)));
  _Atomic int c8 __attribute__((cleanup(ok)));
  register int c9 __attribute__((cleanup(later)));
}

void d1(void) __attribute__((section("a"), section("b"), section("a")));
void d2(void) __attribute__((section("a")));
void d2(void) __attribute__((section("b")));
void d2(void);
void d2(void) __attribute__((section("b")));
int d3 __attribute__((section("a")));
const int d4 __attribute__((section("ro"))) = 1;
int d5 __attribute__((section("ro")));
extern int d6 __attribute__((section("ro")));
const int d7 __attribute__((section("ro")));
int d8 __attribute__((section("rw"))) = 1;
const int d9 __attribute__((section("rw")));
void sections(void) {
  static int a1 __attribute__((section("a"))), a2 __attribute__((section("rw")));
  static const int a3 __attribute__((section("ro"))) = 1;
  int a4 __attribute__((section("a")));
  extern int a5 __attribute__((section("a")));
  void a6(void) __attribute__((section("ro")));
}

int tentative;
int e1 __attribute__((alias("i")));
extern int e2 __attribute__((alias("i")));
extern int e2 __attribute__((alias("i")));
extern int e3 __attribute__((alias("i")));
int e3 = 1;
extern int tentative __attribute__((alias("i")));
static int e4 __attribute__((alias("i"))), e5 __attribute__((alias("i"))) = 5;
void e6(void) __attribute__((alias("none")));
void e6(void) {}
void e7(void) {}
void e7(void) __attribute__((alias("none")));
void e8(void) __attribute__((alias("none"))) {}
void e9(void) __attribute__((ifunc("none")));
void e9(void) __attribute__((cold));
__attribute__((ifunc("none"))) void e10(void) {}
void aliases(void) {
  int a1 __attribute__((alias("i")));
  static int a2 __attribute__((alias("i"))), a3 __attribute__((alias("i"))) = 3;
  extern int a4 __attribute__((alias("i")));
  void a5(void) __attribute__((alias("none")));
}

static int f1 __attribute__((weak));
int f2 __attribute__((weak));
static void f3(void);
void f3(void) __attribute__((weak));
static void f3(void);
static int g1 __attribute__((weakref)), g2 __attribute__((weakref("x")));
int g3 __attribute__((weakref("x")));
void g4(void) __attribute__((alias("x"), weakref));
static void g5(void) __attribute__((unused, weakref));
__attribute__((weakref)) static void g6(void) __attribute__((alias("x")));
static void g7(void) __attribute__((weakref, alias("x")));
static void g7(void) {}
void weaks(int par __attribute__((weak))) {
  int a1 __attribute__((weak));
  static int a2 __attribute__((weak)), a3 __attribute__((weakref("x")));
  extern int a4 __attribute__((weak)), a5 __attribute__((weakref("x")));
  void a6(void) __attribute__((weak)), a7(void) __attribute__((weakref("x")));
  int a8 __attribute__((weakref("x")));
}

_Thread_local int h1 __attribute__((tls_model("fast")));
_Thread_local int h2 __attribute__((tls_model("global-dynamic"), tls_model("local-exec")));
void models(void) {
  static _Thread_local int a1 __attribute__((tls_model("x"))),
    a2 __attribute__((tls_model("local-dynamic")));
  int a3 __attribute__((tls_model("initial-exec")));
}

void j1(void) __attribute__((pure));
void j2(void) __attribute__((const));
int j3(void) __attribute__((const, pure));
void j4(void) __attribute__((const, pure));
int j5(void) __attribute__((pure));
int j5(void) __attribute__((const));
int j6 __attribute__((pure, const));
void pures(void) {
  void a1(void) __attribute__((pure));
  int a2(void) __attribute__((pure, const));
}

void k1(void) __attribute__((warn_unused_result));
int k2(void) __attribute__((warn_unused_result)), (*k3)(void) __attribute__((warn_unused_result));
void (*k4)(void) __attribute__((warn_unused_result));
typedef void k5(void) __attribute__((warn_unused_result));
typedef int k6 __attribute__((warn_unused_result));
int k7 __attribute__((warn_unused_result));
struct k8 { int m; };
struct __attribute__((warn_unused_result)) k8;
struct __attribute__((warn_unused_result)) k9 { int m; };
struct __attribute__((warn_unused_result)) k9;

extern int l1 __attribute__((used)), l2 __attribute__((retain, used)), l3 __attribute__((used)) ;
int l3 __attribute__((used)), l4 __attribute__((used));
extern int l4 __attribute__((used));
int l5 __attribute__((nomerge)), (*l6)(void) __attribute__((nomerge)), (*l7[2])(void)
  __attribute__((nomerge));
void kept(void) {
  int a1 __attribute__((used));
  static int a2 __attribute__((used, retain));
  extern int a3 __attribute__((used));
}

__attribute__((naked)) int m1(void) { return 1; }
int m2(void) __attribute__((naked));
int m2(void) { ; int local; }
__attribute__((naked)) void m3(void) { register int a __asm__("rax"); register int b __asm__("rbx")
  = 1; }
__attribute__((naked)) void m4(void) { typedef int T; }
__attribute__((naked)) void m5(void) { ; { } }
#else
int n1 __attribute__((section("x"))), n2 __attribute__((section("__DATA, ")));
int n3 __attribute__((section("__DATA,x"))), n4 __attribute__((section(" __DATA , x ,regular")));
int n5 __attribute__((section("__DATA,sixteen_letters_"))),
  n6 __attribute__((section("__DATA,seventeen_letters")));
void n7(void) __attribute__((alias("n8")));
int n8(void) __attribute__((ifunc("n7")));
#endif

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:22:6: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23
// CHECK-NEXT: {{.*}}.c:26:25: warning: 'cleanup' attribute only applies to local variables
// CHECK-NEXT: {{.*}}.c:27:38: warning: 'cleanup' attribute only applies to local variables
// CHECK-NEXT: {{.*}}.c:30:33: error: 'cleanup' function 'uns' parameter has type 'unsigned int *' which is incompatible with type 'int *'
// CHECK-NEXT: {{.*}}.c:31:33: error: 'cleanup' function 'two' must take 1 parameter
// CHECK-NEXT: {{.*}}.c:32:33: error: 'cleanup' function 'none' must take 1 parameter
// CHECK-NEXT: {{.*}}.c:33:33: error: 'cleanup' argument 'i' is not a function
// CHECK-NEXT: {{.*}}.c:34:33: error: use of undeclared identifier 'undeclared'
// CHECK-NEXT: {{.*}}.c:35:33: error: 'cleanup' argument is not a function
// CHECK-NEXT: {{.*}}.c:35:48: error: 'cleanup' argument is not a function
// CHECK-NEXT: {{.*}}.c:35:62: error: 'cleanup' argument is not a function
// CHECK-NEXT: {{.*}}.c:35:77: error: 'cleanup' argument is not a function
// CHECK-NEXT: {{.*}}.c:36:32: warning: 'cleanup' attribute only applies to local variables
// CHECK-NEXT: {{.*}}.c:37:32: warning: 'cleanup' attribute only applies to local variables
// CHECK-NEXT: {{.*}}.c:38:34: error: 'cleanup' function 'ok' parameter has type 'int *' which is incompatible with type 'long *'
// CHECK-NEXT: {{.*}}.c:40:39: error: 'cleanup' function 'ok' parameter has type 'int *' which is incompatible with type 'const int *'
// CHECK-NEXT: {{.*}}.c:41:33: error: 'cleanup' function 'byval' parameter has type 'int' which is incompatible with type 'int *'
// CHECK-NEXT: {{.*}}.c:42:25: error: 'cleanup' attribute takes one argument
// CHECK-NEXT: {{.*}}.c:42:34: error: 'cleanup' attribute takes one argument
// CHECK-NEXT: {{.*}}.c:43:37: error: 'cleanup' function 'ok' parameter has type 'int *' which is incompatible with type 'struct S *'
// CHECK-NEXT: {{.*}}.c:44:33: error: use of undeclared identifier 'b9'
// CHECK-NEXT: {{.*}}.c:45:26: error: 'cleanup' function 'ok' parameter has type 'int *' which is incompatible with type 'int **'
// CHECK-NEXT: {{.*}}.c:46:38: error: 'cleanup' function 'uns' parameter has type 'unsigned int *' which is incompatible with type 'int *'
// CHECK-NEXT: {{.*}}.c:47:45: error: 'cleanup' argument 'E' is not a function
// CHECK-NEXT: {{.*}}.c:47:77: error: 'cleanup' argument 'set' is not a single function
// CHECK-NEXT: {{.*}}.c:24:6: note: candidate function
// CHECK-NEXT: {{.*}}.c:23:6: note: candidate function
// CHECK-NEXT: {{.*}}.c:48:73: error: 'cleanup' function 'ok' parameter has type 'int *' which is incompatible with type 'int (*)[i]'
// CHECK-NEXT: {{.*}}.c:49:41: error: 'cleanup' function 'ok' parameter has type 'int *' which is incompatible with type '_Atomic(int) *'
// CHECK-NEXT: {{.*}}.c:53:30: warning: section does not match previous declaration
// CHECK-NEXT: {{.*}}.c:53:44: note: previous attribute is here
// CHECK-NEXT: {{.*}}.c:55:30: warning: section does not match previous declaration
// CHECK-NEXT: {{.*}}.c:54:30: note: previous attribute is here
// CHECK-NEXT: {{.*}}.c:66:14: error: 'a1' causes a section type conflict with 'd1'
// CHECK-NEXT: {{.*}}.c:53:6: note: declared here
// CHECK-NEXT: {{.*}}.c:68:25: error: 'section' attribute only applies to functions, global variables, Objective-C methods, and Objective-C properties
// CHECK-NEXT: {{.*}}.c:70:8: error: 'a6' causes a section type conflict with 'd4'
// CHECK-NEXT: {{.*}}.c:59:11: note: declared here
// CHECK-NEXT: {{.*}}.c:74:23: error: definition 'e1' cannot also be an alias
// CHECK-NEXT: {{.*}}.c:76:12: error: redefinition of 'e2'
// CHECK-NEXT: {{.*}}.c:75:12: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:78:5: error: redefinition of 'e3'
// CHECK-NEXT: {{.*}}.c:77:12: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:79:12: error: alias definition of 'tentative' after tentative definition
// CHECK-NEXT: {{.*}}.c:73:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:80:62: error: definition 'e5' cannot also be an alias
// CHECK-NEXT: {{.*}}.c:82:6: error: redefinition of 'e6'
// CHECK-NEXT: {{.*}}.c:81:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:84:6: error: redefinition of 'e7'
// CHECK-NEXT: {{.*}}.c:83:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:85:30: warning: GCC does not allow 'alias' attribute in this position on a function definition
// CHECK-NEXT: {{.*}}.c:85:30: error: definition 'e8' cannot also be an alias
// CHECK-NEXT: {{.*}}.c:87:30: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:86:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:88:16: error: definition 'e10' cannot also be an ifunc
// CHECK-NEXT: {{.*}}.c:90:25: error: 'alias' attribute only applies to functions and global variables
// CHECK-NEXT: {{.*}}.c:91:64: error: definition 'a3' cannot also be an alias
// CHECK-NEXT: {{.*}}.c:93:8: error: redefinition of 'a5' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:69:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:96:30: error: weak declaration cannot have internal linkage
// CHECK-NEXT: {{.*}}.c:99:30: error: weak declaration cannot have internal linkage
// CHECK-NEXT: {{.*}}.c:101:30: error: weakref declaration of 'g1' must also have an alias attribute
// CHECK-NEXT: {{.*}}.c:102:23: error: weakref declaration must have internal linkage
// CHECK-NEXT: {{.*}}.c:103:42: error: weakref declaration must have internal linkage
// CHECK-NEXT: {{.*}}.c:104:37: error: weakref declaration of 'g5' must also have an alias attribute
// CHECK-NEXT: {{.*}}.c:105:16: error: weakref declaration of 'g6' must also have an alias attribute
// CHECK-NEXT: {{.*}}.c:107:13: error: redefinition of 'g7'
// CHECK-NEXT: {{.*}}.c:106:13: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:109:25: error: weak declaration cannot have internal linkage
// CHECK-NEXT: {{.*}}.c:110:32: error: weak declaration cannot have internal linkage
// CHECK-NEXT: {{.*}}.c:110:58: error: weakref declaration of 'a3' must be in a global context
// CHECK-NEXT: {{.*}}.c:111:32: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:92:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:111:58: error: weakref declaration must have internal linkage
// CHECK-NEXT: {{.*}}.c:112:64: error: weakref declaration must have internal linkage
// CHECK-NEXT: {{.*}}.c:113:25: error: weakref declaration of 'a8' must be in a global context
// CHECK-NEXT: {{.*}}.c:116:47: error: tls_model must be "global-dynamic", "local-dynamic", "initial-exec" or "local-exec"
// CHECK-NEXT: {{.*}}.c:119:56: error: tls_model must be "global-dynamic", "local-dynamic", "initial-exec" or "local-exec"
// CHECK-NEXT: {{.*}}.c:121:25: error: 'tls_model' attribute only applies to thread-local variables
// CHECK-NEXT: {{.*}}.c:124:6: warning: 'pure' attribute on function returning 'void'; attribute ignored
// CHECK-NEXT: {{.*}}.c:125:6: warning: 'const' attribute on function returning 'void'; attribute ignored
// CHECK-NEXT: {{.*}}.c:126:5: warning: 'const' attribute imposes more restrictions; 'pure' attribute ignored
// CHECK-NEXT: {{.*}}.c:127:6: warning: 'const' attribute imposes more restrictions; 'pure' attribute ignored
// CHECK-NEXT: {{.*}}.c:127:6: warning: 'const' attribute on function returning 'void'; attribute ignored
// CHECK-NEXT: {{.*}}.c:132:8: warning: 'pure' attribute on function returning 'void'; attribute ignored
// CHECK-NEXT: {{.*}}.c:133:7: warning: 'const' attribute imposes more restrictions; 'pure' attribute ignored
// CHECK-NEXT: {{.*}}.c:136:30: warning: attribute 'warn_unused_result' cannot be applied to functions without return value
// CHECK-NEXT: {{.*}}.c:138:33: warning: attribute 'warn_unused_result' cannot be applied to functions without return value
// CHECK-NEXT: {{.*}}.c:139:38: warning: attribute 'warn_unused_result' cannot be applied to functions without return value
// CHECK-NEXT: {{.*}}.c:141:23: warning: 'warn_unused_result' attribute only applies to Objective-C methods, enums, structs, unions, classes, functions, function pointers, and typedefs
// CHECK-NEXT: {{.*}}.c:143:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:142:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:147:30: warning: 'used' attribute ignored on a non-definition declaration
// CHECK-NEXT: {{.*}}.c:147:64: warning: 'used' attribute ignored on a non-definition declaration
// CHECK-NEXT: {{.*}}.c:147:56: warning: 'retain' attribute ignored on a non-definition declaration
// CHECK-NEXT: {{.*}}.c:147:90: warning: 'used' attribute ignored on a non-definition declaration
// CHECK-NEXT: {{.*}}.c:150:23: warning: 'nomerge' attribute is ignored because 'l5' is not a function pointer
// CHECK-NEXT: {{.*}}.c:151:18: warning: 'nomerge' attribute is ignored because 'l7' is not a function pointer
// CHECK-NEXT: {{.*}}.c:153:25: warning: 'used' attribute only applies to variables with non-local storage, functions, and Objective-C methods
// CHECK-NEXT: {{.*}}.c:155:32: warning: 'used' attribute ignored on a non-definition declaration
// CHECK-NEXT: {{.*}}.c:158:39: error: non-ASM statement in naked function is not supported
// CHECK-NEXT: {{.*}}.c:158:16: note: attribute is here
// CHECK-NEXT: {{.*}}.c:160:18: error: non-ASM statement in naked function is not supported
// CHECK-NEXT: {{.*}}.c:159:29: note: attribute is here
// CHECK-NEXT: {{.*}}.c:161:71: error: non-ASM statement in naked function is not supported
// CHECK-NEXT: {{.*}}.c:161:16: note: attribute is here
// CHECK-NEXT: {{.*}}.c:163:40: error: non-ASM statement in naked function is not supported
// CHECK-NEXT: {{.*}}.c:163:16: note: attribute is here
// CHECK-NEXT: {{.*}}.c:164:42: error: non-ASM statement in naked function is not supported
// CHECK-NEXT: {{.*}}.c:164:16: note: attribute is here
// CHECK-NEXT: {{.*}}.c:58:5: error: 'd3' causes a section type conflict with 'd1'
// CHECK-NEXT: {{.*}}.c:53:6: note: declared here
// CHECK-NEXT: {{.*}}.c:60:5: error: 'd5' causes a section type conflict with 'd4'
// CHECK-NEXT: {{.*}}.c:59:11: note: declared here
// CHECK-NEXT: {{.*}}.c:64:11: error: 'd9' causes a section type conflict with 'd8'
// CHECK-NEXT: {{.*}}.c:63:5: note: declared here
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DMACOS{{$}}
// CHECK-NEXT: {{.*}}.c:166:31: error: argument to 'section' attribute is not valid for this target: mach-o section specifier requires a segment and section separated by a comma
// CHECK-NEXT: {{.*}}.c:166:65: error: argument to 'section' attribute is not valid for this target: mach-o section specifier requires a segment and section separated by a comma
// CHECK-NEXT: {{.*}}.c:169:29: error: argument to 'section' attribute is not valid for this target: mach-o section specifier requires a section whose length is between 1 and 16 characters
// CHECK-NEXT: {{.*}}.c:170:30: error: aliases are not supported on darwin
// CHECK-NEXT: {{^}}END{{$}}
