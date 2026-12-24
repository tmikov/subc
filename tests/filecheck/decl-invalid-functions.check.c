// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1; } | grep -E '^[^ ]+:[0-9]+:[0-9]+: (error|warning)' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -ferror-limit=0 %s 2>&1; } | grep -E '^[^ ]+:[0-9]+:[0-9]+: (error|warning)' | %filecheck %s

// What an error in a function derivation makes invalid, as in Clang: a declarator that is invalid
// already is not checked for the type its function returns, while each error of an array's elements
// is reported; an invalid parameter makes only a declared function invalid, whose uses are then
// silent, not an object, a parameter, a member or a typedef with such a function in its type.
// clang-format off
typedef int A[3]; typedef int U[]; typedef int F(void); struct I;
// Two errors: the return type, then the elements.
A a1[2](void);
F a2[2](void);
U a3[2](void);
int a4[2](void)[3];
struct I a5[2][2](void);
A a6[static 2](void);
A a7[2](void)[2];
// One error: the declarator was invalid.
int b1(void)[2][-1];
int b2(void)(void)(void);
int b3(void)(void)[3];
int b4(void)[*][2];
F b5[-1](void);
int b6(void)[2][static 2];
A b7(void)(void), b8(void);
// An invalid parameter, and uses.
extern int (*c1)(int y[-1]); char *d1 = &c1;
int (*c2)(int y[-1]) = 1.0; int d2[] = {c2};
int *c3(int y[-1]); char *d3 = &c3;
int (c4)(int y[-1]); char *d4 = &c4;
int (*c5(int y[-1]))(void); char *d5 = &c5;
int (*c6(void))(int y[-1]); char *d6 = &c6;
typedef int C7(int y[-1]); C7 c7; char *d7 = &c7; C7 *e7; char *f7 = &e7;
struct C8 { int (*m)(int y[-1]); int k; } c8; char *d8 = &c8; char *e8 = &c8.m;
void c9(int (*p)(int y[-1])); char *d9 = &c9;
void c10(int p(int y[-1])); char *d10 = &c10;
int (*c11[2])(int y[-1]); char *d11 = &c11;
int c12(int y[-1])[2]; char *d12 = &c12;
int c13(int (*p)(int y[-1])) { return 0; } char *d13 = &c13;
int c14(int y[-1]) { return 0; } char *d14 = &c14;
int (*c15)(int p(int y[-1])); char *d15 = &c15;
extern __typeof__(int (*)(int y[-1])) c16; char *d16 = &c16;
int (*c17)(int y[-1]), c18(int y[-1]), c19; char *d17 = &c17, *d18 = &c18, *d19 = &c19;
int d20 = sizeof(int (*)(int y[-1])); int d21 = _Generic(&c1, int (**)(int *): 1);
void c22(int (*p)(int y[-1]), int q[sizeof(p)]); char *d22 = &c22;
typedef int C25(int y[-1]); typedef float C25; typedef int (*C26)(int y[-1]); typedef float C26;
extern int c23; extern int (*c23)(int y[-1]); extern int c24; extern int c24(int y[-1]);

// CHECK: {{.*}}.c:11:8: error: function cannot return array type 'A' (aka 'int[3]')
// CHECK-NEXT: {{.*}}.c:11:5: error: 'a1' declared as array of functions of type 'int (void)'
// CHECK-NEXT: {{.*}}.c:12:8: error: function cannot return function type 'F' (aka 'int (void)')
// CHECK-NEXT: {{.*}}.c:12:5: error: 'a2' declared as array of functions of type 'int (void)'
// CHECK-NEXT: {{.*}}.c:13:8: error: function cannot return array type 'U' (aka 'int[]')
// CHECK-NEXT: {{.*}}.c:13:5: error: 'a3' declared as array of functions of type 'int (void)'
// CHECK-NEXT: {{.*}}.c:14:10: error: function cannot return array type 'int[3]'
// CHECK-NEXT: {{.*}}.c:14:7: error: 'a4' declared as array of functions of type 'int (void)'
// CHECK-NEXT: {{.*}}.c:15:15: error: 'a5' declared as array of functions of type 'struct I (void)'
// CHECK-NEXT: {{.*}}.c:16:15: error: function cannot return array type 'A' (aka 'int[3]')
// CHECK-NEXT: {{.*}}.c:16:5: error: 'static' used in array declarator outside of function prototype
// CHECK-NEXT: {{.*}}.c:16:5: error: 'a6' declared as array of functions of type 'int (void)'
// CHECK-NEXT: {{.*}}.c:17:8: error: function cannot return array type 'A[2]' (aka 'int[2][3]')
// CHECK-NEXT: {{.*}}.c:17:5: error: 'a7' declared as array of functions of type 'int (void)'
// CHECK-NEXT: {{.*}}.c:19:17: error: 'b1' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:20:13: error: function cannot return function type 'int (void)'
// CHECK-NEXT: {{.*}}.c:21:13: error: function cannot return array type 'int[3]'
// CHECK-NEXT: {{.*}}.c:22:13: error: star modifier used outside of function prototype
// CHECK-NEXT: {{.*}}.c:23:9: error: function cannot return function type 'F' (aka 'int (void)')
// CHECK-NEXT: {{.*}}.c:23:5: error: 'b5' declared as array of functions of type 'int (void)'
// CHECK-NEXT: {{.*}}.c:24:16: error: 'static' used in array declarator outside of function prototype
// CHECK-NEXT: {{.*}}.c:24:16: error: type qualifier used in non-outermost array type derivation
// CHECK-NEXT: {{.*}}.c:25:11: error: function cannot return array type 'A' (aka 'int[3]')
// CHECK-NEXT: {{.*}}.c:27:24: error: 'y' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:27:36: warning: incompatible pointer types initializing 'char *' with an expression of type 'int (**)(int)'
// CHECK-NEXT: {{.*}}.c:28:17: error: 'y' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:28:7: error: initializing 'int (*)(int)' with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:28:41: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'int (*)(int)'
// CHECK-NEXT: {{.*}}.c:28:41: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:29:15: error: 'y' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:30:16: error: 'y' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:31:16: error: 'y' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:32:23: error: 'y' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:32:35: warning: incompatible pointer types initializing 'char *' with an expression of type 'int (*(*)(void))(int)'
// CHECK-NEXT: {{.*}}.c:33:22: error: 'y' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:33:41: warning: incompatible pointer types initializing 'char *' with an expression of type 'C7 *' (aka 'int (*)(int)')
// CHECK-NEXT: {{.*}}.c:33:65: warning: incompatible pointer types initializing 'char *' with an expression of type 'C7 **' (aka 'int (**)(int)')
// CHECK-NEXT: {{.*}}.c:34:28: error: 'y' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:34:53: warning: incompatible pointer types initializing 'char *' with an expression of type 'struct C8 *'
// CHECK-NEXT: {{.*}}.c:34:69: warning: incompatible pointer types initializing 'char *' with an expression of type 'int (**)(int)'
// CHECK-NEXT: {{.*}}.c:35:24: error: 'y' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:35:37: warning: incompatible pointer types initializing 'char *' with an expression of type 'void (*)(int (*)(int))'
// CHECK-NEXT: {{.*}}.c:36:22: error: 'y' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:36:35: warning: incompatible pointer types initializing 'char *' with an expression of type 'void (*)(int (*)(int))'
// CHECK-NEXT: {{.*}}.c:37:21: error: 'y' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:37:33: warning: incompatible pointer types initializing 'char *' with an expression of type 'int (*(*)[2])(int)'
// CHECK-NEXT: {{.*}}.c:38:15: error: 'y' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:38:8: error: function cannot return array type 'int[2]'
// CHECK-NEXT: {{.*}}.c:39:24: error: 'y' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:39:50: warning: incompatible pointer types initializing 'char *' with an expression of type 'int (*)(int (*)(int))'
// CHECK-NEXT: {{.*}}.c:40:15: error: 'y' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:41:24: error: 'y' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:41:37: warning: incompatible pointer types initializing 'char *' with an expression of type 'int (**)(int (*)(int))'
// CHECK-NEXT: {{.*}}.c:42:33: error: 'y' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:42:50: warning: incompatible pointer types initializing 'char *' with an expression of type 'typeof(int (*)(int)) *' (aka 'int (**)(int)')
// CHECK-NEXT: {{.*}}.c:43:18: error: 'y' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:43:34: error: 'y' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:43:51: warning: incompatible pointer types initializing 'char *' with an expression of type 'int (**)(int)'
// CHECK-NEXT: {{.*}}.c:43:77: warning: incompatible pointer types initializing 'char *' with an expression of type 'int *'
// CHECK-NEXT: {{.*}}.c:44:32: error: 'y' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:44:58: error: controlling expression type 'int (**)(int)' not compatible with any generic association type
// CHECK-NEXT: {{.*}}.c:45:25: error: 'y' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:45:56: warning: incompatible pointer types initializing 'char *' with an expression of type 'void (*)(int (*)(int), int *)'
// CHECK-NEXT: {{.*}}.c:46:23: error: 'y' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:46:43: error: typedef redefinition with different types ('float' vs 'int (int)')
// CHECK-NEXT: {{.*}}.c:46:73: error: 'y' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:46:93: error: typedef redefinition with different types ('float' vs 'int (*)(int)')
// CHECK-NEXT: {{.*}}.c:47:41: error: 'y' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:47:30: error: redeclaration of 'c23' with a different type: 'int (*)(int)' vs 'int'
// CHECK-NEXT: {{.*}}.c:47:84: error: 'y' declared as an array with a negative size
// CHECK-NOT: {{.}}
