// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1; } | grep -E '^[^ ]+:[0-9]+:[0-9]+: (error|warning)' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -ferror-limit=0 %s 2>&1; } | grep -E '^[^ ]+:[0-9]+:[0-9]+: (error|warning)' | %filecheck %s

// An initializer that names an invalid declaration reports nothing, and is an initializer all the
// same, of an unknown value, as in Clang: its object is defined, and an `extern` one warned about,
// which it is only when its initializer could be converted to its type.
// clang-format off
int x[-1]; int v;
int *y1 = x; int *y1 = 0;
int y2 = sizeof x; int y2 = 0;
int y4[2] = {x}; int y4[2] = {1};
int y5 = x[0]; int y5 = 1;
int y6 = x(1); int y6 = 1;
int y7 = x.a; int y7 = 1;
int y8 = x->a; int y8 = 1;
int y9 = -x + 1; int y9 = 1;
int y10 = 1 ? x : 2; int y10 = 1;
int y11 = (int)x, *y12 = &x, y11 = 3;
int y13 = _Generic(x, default: 1); int y13 = 1;
int y14[] = x; int y14[] = {1};
int y15 = {x}; int y15 = 1;
int y16 = (int[]){x}[0]; int y16 = 1;
static int y17[] = x; int y18[]; int y18[] = x;
// An initializer that cannot be parsed is none.
int y19 = 1 + ; int y19 = 1;
extern int z1 = x, z2 = x[0], z3 = x(1), z4 = x.a, z5 = x + 1, z6 = {x}, z7[2] = {x};
extern int z8 = (int)x, z9 = !x, z10[] = x, z11[2] = x;
extern char z12[] = x; extern struct { int a; } z13 = x;
extern int (*z14)(int y[-1]) = 1.0; extern int (*z15)(int y[-1]) = 1;
extern int (*z16)(int) = 1.0; extern int z17 = (void)0; extern int z18[2] = 1;
extern int z19 = {1, 2}; extern int z20 = v; extern int z21 = 1 + ; extern int z22 = {.a = 1};
extern char z23[2] = "abc"; extern int *z24 = {1.0}; extern int z25 = {{1}};

// CHECK: {{.*}}.c:8:7: error: 'x' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:9:19: error: redefinition of 'y1'
// CHECK-NEXT: {{.*}}.c:10:24: error: redefinition of 'y2'
// CHECK-NEXT: {{.*}}.c:11:22: error: redefinition of 'y4'
// CHECK-NEXT: {{.*}}.c:12:20: error: redefinition of 'y5'
// CHECK-NEXT: {{.*}}.c:13:20: error: redefinition of 'y6'
// CHECK-NEXT: {{.*}}.c:14:19: error: redefinition of 'y7'
// CHECK-NEXT: {{.*}}.c:15:20: error: redefinition of 'y8'
// CHECK-NEXT: {{.*}}.c:16:22: error: redefinition of 'y9'
// CHECK-NEXT: {{.*}}.c:17:26: error: redefinition of 'y10'
// CHECK-NEXT: {{.*}}.c:18:30: error: redefinition of 'y11'
// CHECK-NEXT: {{.*}}.c:19:40: error: redefinition of 'y13'
// CHECK-NEXT: {{.*}}.c:20:20: error: redefinition of 'y14'
// CHECK-NEXT: {{.*}}.c:21:20: error: redefinition of 'y15'
// CHECK-NEXT: {{.*}}.c:22:30: error: redefinition of 'y16'
// CHECK-NEXT: {{.*}}.c:25:15: error: expected expression
// CHECK-NEXT: {{.*}}.c:26:12: warning: 'extern' variable has an initializer
// CHECK-NEXT: {{.*}}.c:26:20: warning: 'extern' variable has an initializer
// CHECK-NEXT: {{.*}}.c:26:31: warning: 'extern' variable has an initializer
// CHECK-NEXT: {{.*}}.c:26:42: warning: 'extern' variable has an initializer
// CHECK-NEXT: {{.*}}.c:26:52: warning: 'extern' variable has an initializer
// CHECK-NEXT: {{.*}}.c:26:64: warning: 'extern' variable has an initializer
// CHECK-NEXT: {{.*}}.c:26:74: warning: 'extern' variable has an initializer
// CHECK-NEXT: {{.*}}.c:27:12: warning: 'extern' variable has an initializer
// CHECK-NEXT: {{.*}}.c:27:25: warning: 'extern' variable has an initializer
// CHECK-NEXT: {{.*}}.c:27:34: warning: 'extern' variable has an initializer
// CHECK-NEXT: {{.*}}.c:27:45: warning: 'extern' variable has an initializer
// CHECK-NEXT: {{.*}}.c:28:13: warning: 'extern' variable has an initializer
// CHECK-NEXT: {{.*}}.c:28:49: warning: 'extern' variable has an initializer
// CHECK-NEXT: {{.*}}.c:29:25: error: 'y' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:29:14: error: initializing 'int (*)(int)' with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:29:61: error: 'y' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:29:50: error: incompatible integer to pointer conversion initializing 'int (*)(int)' with an expression of type 'int'
// CHECK-NEXT: {{.*}}.c:29:50: warning: 'extern' variable has an initializer
// CHECK-NEXT: {{.*}}.c:30:14: error: initializing 'int (*)(int)' with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:30:42: error: initializing 'int' with an expression of incompatible type 'void'
// CHECK-NEXT: {{.*}}.c:30:68: error: array initializer must be an initializer list or wide string literal
// CHECK-NEXT: {{.*}}.c:31:22: warning: excess elements in scalar initializer
// CHECK-NEXT: {{.*}}.c:31:12: warning: 'extern' variable has an initializer
// CHECK-NEXT: {{.*}}.c:31:37: warning: 'extern' variable has an initializer
// CHECK-NEXT: {{.*}}.c:31:43: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:31:67: error: expected expression
// CHECK-NEXT: {{.*}}.c:31:80: error: initialization of non-aggregate type 'int' with a designated initializer list
// CHECK-NEXT: {{.*}}.c:32:22: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:32:13: warning: 'extern' variable has an initializer
// CHECK-NEXT: {{.*}}.c:32:48: error: initializing 'int *' with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:32:72: warning: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:32:65: warning: 'extern' variable has an initializer
// CHECK-NOT: {{.}}
