// RUN: { echo BEGIN; ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo END; } | %filecheck %s

// Definitions after declarations with `alias` and `weakref`, and wrong operands of `cleanup`. The
// expectations are Clang 18's.

int e2(int);
static int s1(void);
static int s2(void);
static int s3(void);
void c1(void) { int x __attribute__((cleanup(e2(undeclared))));
int y __attribute__((cleanup(e2("a", 1)))); }
unsigned long c2(void) { return sizeof(*(int __attribute__((aligned(8))) *)s1()); }
unsigned long c3(void) { return sizeof(struct { int i __attribute__((aligned(sizeof(s2()))));
int a[sizeof(s3())]; }); }
int (*w3)(void) __attribute__((alias("e2"), ifunc("e2")));
int al1 = 1;
extern int al1 __attribute__((alias("e2")));
extern float al1;
int al1 = 2;
int al2;
extern int al2 __attribute__((alias("e2")));
extern float al2;
int al2 = 2;
static int al3;
extern int al3 __attribute__((alias("e2")));
int al3 = 2;
int wr1(void) __attribute__((weakref("e2")));
int wr1(void) { return 1; }
int wr1(void) { return 1; }
int wr2(void) __attribute__((weakref("e2")));
int wr2(void) __attribute__((weakref("e2")));
extern int wr3 __attribute__((weakref("e2")));
int wr3 = 1;
int wr3 = 2;
__attribute__((weakref("e2"))) static int wr4(void) { return 1; }
static int wr4(void) { return 1; }
static int wr5 __attribute__((weakref("e2"))) = 1;
static int wr5 = 1;

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:10:49: error: use of undeclared identifier 'undeclared'
// CHECK-NEXT: {{.*}}.c:11:38: error: too many arguments to function call, expected 1, have 2
// CHECK-NEXT: {{.*}}.c:6:5: note: 'e2' declared here
// CHECK-NEXT: {{.*}}.c:11:30: error: 'cleanup' argument is not a function
// CHECK-NEXT: {{.*}}.c:12:61: warning: 'aligned' attribute ignored when parsing type
// CHECK-NEXT: {{.*}}.c:12:41: warning: cast to 'int *' from smaller integer type 'int'
// CHECK-NEXT: {{.*}}.c:15:32: error: definition 'w3' cannot also be an alias
// CHECK-NEXT: {{.*}}.c:15:45: warning: 'ifunc' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:17:12: error: redefinition of 'al1'
// CHECK-NEXT: {{.*}}.c:16:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:18:14: error: redeclaration of 'al1' with a different type: 'float' vs 'int'
// CHECK-NEXT: {{.*}}.c:16:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:5: error: redefinition of 'al1'
// CHECK-NEXT: {{.*}}.c:16:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:21:12: error: alias definition of 'al2' after tentative definition
// CHECK-NEXT: {{.*}}.c:20:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:14: error: redeclaration of 'al2' with a different type: 'float' vs 'int'
// CHECK-NEXT: {{.*}}.c:20:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:25:12: error: alias definition of 'al3' after tentative definition
// CHECK-NEXT: {{.*}}.c:24:12: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:26:5: error: non-static declaration of 'al3' follows static declaration
// CHECK-NEXT: {{.*}}.c:24:12: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:27:30: error: weakref declaration must have internal linkage
// CHECK-NEXT: {{.*}}.c:29:5: error: redefinition of 'wr1'
// CHECK-NEXT: {{.*}}.c:28:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:30:30: error: weakref declaration must have internal linkage
// CHECK-NEXT: {{.*}}.c:31:30: error: weakref declaration must have internal linkage
// CHECK-NEXT: {{.*}}.c:32:31: error: weakref declaration must have internal linkage
// CHECK-NEXT: {{.*}}.c:34:5: error: redefinition of 'wr3'
// CHECK-NEXT: {{.*}}.c:33:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:35:16: error: definition 'wr4' cannot also be an alias
// CHECK-NEXT: {{.*}}.c:37:31: error: definition 'wr5' cannot also be an alias
// CHECK-NEXT: {{.*}}.c:38:12: error: redefinition of 'wr5'
// CHECK-NEXT: {{.*}}.c:37:12: note: previous definition is here
// CHECK-NEXT: {{^}}END{{$}}
