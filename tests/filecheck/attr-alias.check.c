// RUN: { echo BEGIN; ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo END; } | %filecheck %s

// `alias`, `ifunc` and `weakref` make a declaration a definition, but not where they are an error;
// `section` on a later declaration; the attributes of a function that returns a pointer. The
// expectations are Clang 18's.
// clang-format off
int base(int); extern int object;
extern int a1(int) __attribute__((weakref("base")));
extern int a1(int) __attribute__((weakref("base")));
int a1(int p) { return p; }
extern int a2(int) __attribute__((weakref("base")));
extern int a2(int) __attribute__((alias("base")));
int a2(int);
static int a3(int) __attribute__((weakref("base")));
static int a3(int p) { return p; }
static int a4(int) __attribute__((alias("base")));
static int a4(int p) { return p; }
static int a5(int);
__attribute__((alias("base"))) static int a5(int p) { return p; }
static int a5(int p) { return p; }
__attribute__((weakref("base"))) static int a6(int p) { return p; }
__attribute__((weakref("base"))) int a7(int p) { return p; }
int a7(int p) { return p; }
__attribute__((ifunc("base"))) int a8(int p) { return p; }
int a8(int p) { return p; }
extern int a9(int) __attribute__((ifunc("base"), ifunc("base")));
extern int a10(int) __attribute__((ifunc("base"), alias("base")));
extern int a11(int) __attribute__((weakref("base"), alias("base")));
__attribute__((weakref("object"))) extern int b1;
int b1 = 1;
__attribute__((weakref("object"))) extern int b2;
extern int b2 __attribute__((alias("object")));
__attribute__((weakref("object"))) int b3 = 2;
int b3 = 3;
static int b4 __attribute__((weakref("object")));
static int b4 = 1;
static int b5 __attribute__((weakref("object"))) = 2;
static int b5 = 1;
int b6;
static int b6 __attribute__((alias("object")));
int b7 = 1;
static int b7 __attribute__((alias("object")));
int b8 = 1; extern int b8 __attribute__((section("a"), alias("object")));
extern int b8;
extern int b9 __attribute__((alias("object"))); extern int b9 __attribute__((alias("object")));
void b10(void) { extern int b7 __attribute__((alias("object"))); }
extern int b11 __attribute__((alias("object"), alias("object")));
static int c1(int) __attribute__((ifunc("base"), weakref));
static int c2(int) __attribute__((noreturn, section("a"), weakref));
static int c3(int) __attribute__((cdecl, may_alias, weakref));
static int c4 __attribute__((noreturn, nothrow, weakref));
extern int d1; extern int d1 __attribute__((section("s")));
extern int d2; extern int d2 __attribute__((section("s"))) = 1;
int d3; extern int d3 __attribute__((section("s")));
extern int d4; int d4 __attribute__((section("s")));
extern int d5 __attribute__((section("s"))); extern int d5 __attribute__((section("s")));
extern int d6; extern char d6 __attribute__((section("s")));
extern int d7; extern int d7 __attribute__((section("s"), alias("object")));
int d8 = 1; extern int d8 __attribute__((section("s")));
void d9(void) { extern int d1 __attribute__((section("t"))); extern int d10; }
extern int d10 __attribute__((section("s")));
int e1(int) __attribute__((malloc, returns_nonnull));
int *e2(int) __attribute__((malloc, returns_nonnull));
typedef int *ip; typedef const ip cip;
cip e3(int) __attribute__((malloc, returns_nonnull));
void e4(int) __attribute__((malloc, returns_nonnull));
int e5(int p) { return p; }
int e5(int) __attribute__((malloc));
int *e6(int p) { return 0; }
int *e6(int) __attribute__((malloc));
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:8:35: error: weakref declaration must have internal linkage
// CHECK-NEXT: {{.*}}.c:9:35: error: weakref declaration must have internal linkage
// CHECK-NEXT: {{.*}}.c:11:35: error: weakref declaration must have internal linkage
// CHECK-NEXT: {{.*}}.c:15:12: error: redefinition of 'a3'
// CHECK-NEXT: {{.*}}.c:14:12: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:12: error: redefinition of 'a4'
// CHECK-NEXT: {{.*}}.c:16:12: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:16: error: definition 'a5' cannot also be an alias
// CHECK-NEXT: {{.*}}.c:21:16: error: definition 'a6' cannot also be an alias
// CHECK-NEXT: {{.*}}.c:22:16: error: weakref declaration must have internal linkage
// CHECK-NEXT: {{.*}}.c:23:5: error: redefinition of 'a7'
// CHECK-NEXT: {{.*}}.c:22:38: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:24:16: error: definition 'a8' cannot also be an ifunc
// CHECK-NEXT: {{.*}}.c:26:50: error: definition 'a9' cannot also be an ifunc
// CHECK-NEXT: {{.*}}.c:27:51: error: definition 'a10' cannot also be an alias
// CHECK-NEXT: {{.*}}.c:28:53: error: definition 'a11' cannot also be an alias
// CHECK-NEXT: {{.*}}.c:28:36: error: weakref declaration must have internal linkage
// CHECK-NEXT: {{.*}}.c:29:16: error: weakref declaration must have internal linkage
// CHECK-NEXT: {{.*}}.c:31:16: error: weakref declaration must have internal linkage
// CHECK-NEXT: {{.*}}.c:33:16: error: weakref declaration must have internal linkage
// CHECK-NEXT: {{.*}}.c:34:5: error: redefinition of 'b3'
// CHECK-NEXT: {{.*}}.c:33:40: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:36:12: error: redefinition of 'b4'
// CHECK-NEXT: {{.*}}.c:35:12: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:37:30: error: definition 'b5' cannot also be an alias
// CHECK-NEXT: {{.*}}.c:38:12: error: redefinition of 'b5'
// CHECK-NEXT: {{.*}}.c:37:12: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:40:12: error: alias definition of 'b6' after tentative definition
// CHECK-NEXT: {{.*}}.c:39:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:42:12: error: redefinition of 'b7'
// CHECK-NEXT: {{.*}}.c:41:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:43:42: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:43:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:43:24: error: redefinition of 'b8'
// CHECK-NEXT: {{.*}}.c:43:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:45:60: error: redefinition of 'b9'
// CHECK-NEXT: {{.*}}.c:45:12: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:46:29: error: redefinition of 'b7'
// CHECK-NEXT: {{.*}}.c:41:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:47:48: error: definition 'b11' cannot also be an alias
// CHECK-NEXT: {{.*}}.c:48:35: error: weakref declaration of 'c1' must also have an alias attribute
// CHECK-NEXT: {{.*}}.c:49:45: error: weakref declaration of 'c2' must also have an alias attribute
// CHECK-NEXT: {{.*}}.c:50:42: error: weakref declaration of 'c3' must also have an alias attribute
// CHECK-NEXT: {{.*}}.c:51:30: warning: 'noreturn' only applies to function types; type here is 'int'
// CHECK-NEXT: {{.*}}.c:51:40: warning: 'nothrow' attribute only applies to functions and function pointers
// CHECK-NEXT: {{.*}}.c:51:40: error: weakref declaration of 'c4' must also have an alias attribute
// CHECK-NEXT: {{.*}}.c:52:27: warning: section attribute is specified on redeclared variable
// CHECK-NEXT: {{.*}}.c:52:12: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:53:27: warning: section attribute is specified on redeclared variable
// CHECK-NEXT: {{.*}}.c:53:12: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:53:27: warning: 'extern' variable has an initializer
// CHECK-NEXT: {{.*}}.c:54:20: warning: section attribute is specified on redeclared variable
// CHECK-NEXT: {{.*}}.c:54:5: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:57:28: warning: section attribute is specified on redeclared variable
// CHECK-NEXT: {{.*}}.c:57:12: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:57:28: error: redeclaration of 'd6' with a different type: 'char' vs 'int'
// CHECK-NEXT: {{.*}}.c:57:12: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:59:42: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:59:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:60:46: warning: section does not match previous declaration
// CHECK-NEXT: {{.*}}.c:52:45: note: previous attribute is here
// CHECK-NEXT: {{.*}}.c:61:12: warning: section attribute is specified on redeclared variable
// CHECK-NEXT: {{.*}}.c:60:73: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:62:28: warning: 'malloc' attribute only applies to return values that are pointers
// CHECK-NEXT: {{.*}}.c:62:36: warning: 'returns_nonnull' attribute only applies to return values that are pointers
// CHECK-NEXT: {{.*}}.c:66:29: warning: 'malloc' attribute only applies to return values that are pointers
// CHECK-NEXT: {{.*}}.c:66:37: warning: 'returns_nonnull' attribute only applies to return values that are pointers
// CHECK-NEXT: {{.*}}.c:68:28: warning: 'malloc' attribute only applies to return values that are pointers
// CHECK-NEXT: {{.*}}.c:70:29: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:69:6: note: previous definition is here
// CHECK-NEXT: {{^}}END{{$}}
