// RUN: { echo BEGIN; ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo END; } | %filecheck %s

// Statements with attributes that have an error: a call is one for `nomerge` where something in it
// is not declared, but not where it is wrong itself; and a name that is no type after an attribute
// of declarations. The expectations are Clang 18's.
// clang-format off
int i; int f(int); int g; int k(int, int);
void a1(void) { __attribute__((nomerge)) { i = zz; } __attribute__((nomerge)) f(zz); }
void a2(void) { __attribute__((nomerge)) i = zz; __attribute__((nomerge)) zz(1);
  __attribute__((nomerge)) g(1); }
void a3(void) { __attribute__((nomerge)) if (zz) i = 1; __attribute__((nomerge)) while (i) f(zz); }
void a4(void) { __attribute__((nomerge)) return zz; } int a5(void) { __attribute__((nomerge))
  return zz; }
void a6(void) { __attribute__((nomerge)) f(1, 2); __attribute__((nomerge)) f();
  __attribute__((nomerge)) { f(zz); } }
void a7(void) { __attribute__((nomerge)) f(zz, 1); __attribute__((nomerge)) k(zz);
  __attribute__((nomerge)) g(zz); }
void a8(void) { __attribute__((nomerge)) zz(zz); __attribute__((nomerge)) i = sizeof(f(zz)); }
void a9(void) { __attribute__((nomerge)) f(g(1)); __attribute__((nomerge)) i = zz + f(1); }
void b1(void) { __attribute__((unused)) i 1; }
void b2(void) { __attribute__((unused)) i i2; __attribute__((unused)) zz i3;
  __attribute__((unused)) zz 1; }
void b3(void) { __attribute__((unused)) i = 2; __attribute__((unused)) f(1);
  __attribute__((unused)) i; }
int c1 __attribute__((noreturn(1))), c2 __attribute__((device_builtin));
int c3(void) { return 0; } int c3(void) __attribute__((device_builtin, unknown, device));
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:8:48: error: use of undeclared identifier 'zz'
// CHECK-NEXT: {{.*}}.c:8:42: warning: 'nomerge' attribute is ignored because there exists no call expression inside the statement
// CHECK-NEXT: {{.*}}.c:8:81: error: use of undeclared identifier 'zz'
// CHECK-NEXT: {{.*}}.c:9:46: error: use of undeclared identifier 'zz'
// CHECK-NEXT: {{.*}}.c:9:42: warning: 'nomerge' attribute is ignored because there exists no call expression inside the statement
// CHECK-NEXT: {{.*}}.c:9:75: error: call to undeclared function 'zz'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:10:29: error: called object type 'int' is not a function or function pointer
// CHECK-NEXT: {{.*}}.c:10:28: warning: 'nomerge' attribute is ignored because there exists no call expression inside the statement
// CHECK-NEXT: {{.*}}.c:11:46: error: use of undeclared identifier 'zz'
// CHECK-NEXT: {{.*}}.c:11:42: warning: 'nomerge' attribute is ignored because there exists no call expression inside the statement
// CHECK-NEXT: {{.*}}.c:11:94: error: use of undeclared identifier 'zz'
// CHECK-NEXT: {{.*}}.c:12:49: error: use of undeclared identifier 'zz'
// CHECK-NEXT: {{.*}}.c:12:42: warning: 'nomerge' attribute is ignored because there exists no call expression inside the statement
// CHECK-NEXT: {{.*}}.c:13:10: error: use of undeclared identifier 'zz'
// CHECK-NEXT: {{.*}}.c:13:3: warning: 'nomerge' attribute is ignored because there exists no call expression inside the statement
// CHECK-NEXT: {{.*}}.c:14:47: error: too many arguments to function call, expected 1, have 2
// CHECK-NEXT: {{.*}}.c:7:12: note: 'f' declared here
// CHECK-NEXT: {{.*}}.c:14:42: warning: 'nomerge' attribute is ignored because there exists no call expression inside the statement
// CHECK-NEXT: {{.*}}.c:14:78: error: too few arguments to function call, expected 1, have 0
// CHECK-NEXT: {{.*}}.c:7:12: note: 'f' declared here
// CHECK-NEXT: {{.*}}.c:14:76: warning: 'nomerge' attribute is ignored because there exists no call expression inside the statement
// CHECK-NEXT: {{.*}}.c:15:32: error: use of undeclared identifier 'zz'
// CHECK-NEXT: {{.*}}.c:16:44: error: use of undeclared identifier 'zz'
// CHECK-NEXT: {{.*}}.c:16:79: error: use of undeclared identifier 'zz'
// CHECK-NEXT: {{.*}}.c:17:30: error: use of undeclared identifier 'zz'
// CHECK-NEXT: {{.*}}.c:18:42: error: call to undeclared function 'zz'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:18:88: error: incompatible pointer to integer conversion passing 'int ()' to parameter of type 'int'
// CHECK-NEXT: {{.*}}.c:7:17: note: passing argument to parameter here
// CHECK-NEXT: {{.*}}.c:18:75: warning: 'nomerge' attribute is ignored because there exists no call expression inside the statement
// CHECK-NEXT: {{.*}}.c:19:45: error: called object type 'int' is not a function or function pointer
// CHECK-NEXT: {{.*}}.c:19:80: error: use of undeclared identifier 'zz'
// CHECK-NEXT: {{.*}}.c:20:41: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:21:41: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:21:71: error: unknown type name 'zz'
// CHECK-NEXT: {{.*}}.c:22:27: error: unknown type name 'zz'
// CHECK-NEXT: {{.*}}.c:22:30: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:23:41: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:23:72: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:24:27: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:25:23: error: 'noreturn' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:26:72: warning: unknown attribute 'unknown' ignored
// CHECK-NEXT: {{.*}}.c:26:81: warning: 'device' attribute ignored
// CHECK-NEXT: {{^}}END{{$}}
