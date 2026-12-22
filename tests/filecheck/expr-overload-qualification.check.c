// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1; } | %filecheck %s

// Overload resolution between conversions that add qualifiers, as Clang 18 ranks them in C: the
// identity before a qualification conversion, of two qualification conversions the one whose
// type converts to the other's (at any level of pointers, through arrays of one bound), unless
// a string literal's; a pointer conversion before one to `void *`, and the same without the
// qualifications before one that ends in them; a null pointer constant is a pointer conversion
// even to `const void *`. Each selection asserted by the type of its call; the ambiguous calls
// list their best candidates by the ranks of their conversions, argument by argument.
// clang-format off
#define OV __attribute__((overloadable))
#define NUL ((void *)0)
int *p; const int *cp; int **pp; int ***ppp; int (*pa)[3]; int (*pu)[]; int arr[3];
int a1(int *) OV; double a1(const int *) OV;
_Static_assert(_Generic(a1(p), int: 1, default: 0), "identity before qualification");
_Static_assert(_Generic(a1(arr), int: 1, default: 0), "a decayed array too");
int a2(const int *) OV; double a2(const volatile int *) OV;
_Static_assert(_Generic(a2(p), int: 1, default: 0), "fewer qualifiers added");
_Static_assert(_Generic(a2(cp), int: 1, default: 0), "identity from const int *");
int a3(int **) OV; double a3(int *restrict *) OV;
_Static_assert(_Generic(a3(pp), int: 1, default: 0), "restrict at the second level");
int a4(int *) OV; double a4(int *restrict *) OV;
_Static_assert(_Generic(a4(pp), double: 1, default: 0), "qualification before incompatible");
int a5(int *const *) OV; double a5(const int *const *) OV;
_Static_assert(_Generic(a5(pp), int: 1, default: 0), "two levels");
int a6(int *const *) OV; double a6(int *const volatile *) OV;
_Static_assert(_Generic(a6(pp), int: 1, default: 0), "volatile added at the first level");
int a7(int **const *) OV; double a7(int *const *const *) OV;
_Static_assert(_Generic(a7(ppp), int: 1, default: 0), "three levels");
int a8(const int *const *) OV; double a8(int *const *) OV;
_Static_assert(_Generic(a8(pp), double: 1, default: 0), "the other way round");
int a9(int *const *) OV; double a9(const int *const volatile *) OV;
_Static_assert(_Generic(a9(pp), int: 1, default: 0), "a subset at each level");
int b1(int *, int) OV; double b1(const int *, long) OV;
_Static_assert(_Generic(b1(p, 1), int: 1, default: 0), "better in both arguments");
int b2(const int *const *) OV; double b2(void *) OV;
_Static_assert(_Generic(b2(pp), int: 1, default: 0), "a C++ qualification conversion is exact");
int b3(int *volatile *) OV; double b3(void *) OV;
_Static_assert(_Generic(b3(pp), int: 1, default: 0), "volatile at the first level");
int b4(volatile int *volatile *) OV; double b4(void *) OV;
_Static_assert(_Generic(b4(pp), double: 1, default: 0), "no const above the second level");
int b5(int *const *const *) OV; double b5(void *) OV;
_Static_assert(_Generic(b5(ppp), int: 1, default: 0), "const at every level above");
int b6(int *const **) OV; double b6(void *) OV;
_Static_assert(_Generic(b6(ppp), double: 1, default: 0), "a level above without const");
int b7(const int (*)[3]) OV; double b7(void *) OV;
_Static_assert(_Generic(b7(pa), int: 1, default: 0), "through an array");
int b8(const int (*)[]) OV; double b8(void *) OV;
_Static_assert(_Generic(b8(pa), double: 1, default: 0), "not to another bound");
int b9(const int **) OV; double b9(void *) OV;
_Static_assert(_Generic(b9(pp), double: 1, default: 0), "const int ** is not viable");
int c1(void *) OV; double c1(const void *) OV;
_Static_assert(_Generic(c1(p), int: 1, default: 0), "void * without the qualification");
int c2(const void *) OV; double c2(const volatile void *) OV;
_Static_assert(_Generic(c2(p), int: 1, default: 0), "const void * a subset");
int c3(void *) OV; double c3(int (*)[3]) OV;
_Static_assert(_Generic(c3(pu), double: 1, default: 0), "a compatible type before void *");
int c4(const void *) OV; double c4(int *) OV;
_Static_assert(_Generic(c4(NUL), double: 1, default: 0), "a null pointer to void * is worse");
int c5(const void *) OV; double c5(void *) OV;
_Static_assert(_Generic(c5(NUL), double: 1, default: 0), "the identity for a null void *");
int c6(char *) OV; double c6(void *) OV;
_Static_assert(_Generic(c6("x"), int: 1, default: 0), "a string literal to char *");
int d1 = sizeof(c1(1));
int e1(const int *) OV; double e1(volatile int *) OV;
int x1 = sizeof(e1(p));
int e2(int *volatile *) OV; double e2(int *restrict *) OV;
int x2 = sizeof(e2(pp));
int e3(char *) OV; double e3(const char *) OV;
int x3 = sizeof(e3("x"));
int e4(int *, long) OV; double e4(const int *, int) OV;
int x4 = sizeof(e4(p, 1));
double e5(const int *, int) OV; int e5(int *, long) OV; char e5(volatile int *, int) OV;
int x5 = sizeof(e5(p, 1));
int e6(const void *) OV; double e6(volatile void *) OV;
int x6 = sizeof(e6(p));
int e7(const int *) OV; double e7(int *) OV;
int x7 = sizeof(e7(NUL));

// CHECK-NOT: {{error|warning}}
// CHECK: {{.*}}.c:37:28: warning: passing 'int **' to parameter of type 'const int *const *' discards qualifiers in nested pointer types
// CHECK: {{.*}}.c:36:26: note: passing argument to parameter here
// CHECK-NOT: {{error|warning}}
// CHECK: {{.*}}.c:43:28: warning: passing 'int ***' to parameter of type 'int *const *const *' discards qualifiers in nested pointer types
// CHECK: {{.*}}.c:42:27: note: passing argument to parameter here
// CHECK-NOT: {{error|warning}}
// CHECK: {{.*}}.c:64:17: error: no matching function for call to 'c1'
// CHECK: {{.*}}.c:52:5: note: candidate function not viable: no known conversion from 'int' to 'void *' for 1st argument
// CHECK: {{.*}}.c:52:27: note: candidate function not viable: no known conversion from 'int' to 'const void *' for 1st argument
// CHECK-NOT: {{error|warning}}
// CHECK: {{.*}}.c:66:17: error: call to 'e1' is ambiguous
// CHECK: {{.*}}.c:65:5: note: candidate function
// CHECK: {{.*}}.c:65:32: note: candidate function
// CHECK: {{.*}}.c:68:17: error: call to 'e2' is ambiguous
// CHECK: {{.*}}.c:67:5: note: candidate function
// CHECK: {{.*}}.c:67:36: note: candidate function
// CHECK: {{.*}}.c:70:17: error: call to 'e3' is ambiguous
// CHECK: {{.*}}.c:69:5: note: candidate function
// CHECK: {{.*}}.c:69:27: note: candidate function
// CHECK: {{.*}}.c:72:17: error: call to 'e4' is ambiguous
// CHECK: {{.*}}.c:71:32: note: candidate function
// CHECK: {{.*}}.c:71:5: note: candidate function
// CHECK: {{.*}}.c:74:17: error: call to 'e5' is ambiguous
// CHECK: {{.*}}.c:73:8: note: candidate function
// CHECK: {{.*}}.c:73:62: note: candidate function
// CHECK: {{.*}}.c:73:37: note: candidate function
// CHECK: {{.*}}.c:76:17: error: call to 'e6' is ambiguous
// CHECK: {{.*}}.c:75:5: note: candidate function
// CHECK: {{.*}}.c:75:33: note: candidate function
// CHECK: {{.*}}.c:78:17: error: call to 'e7' is ambiguous
// CHECK: {{.*}}.c:77:5: note: candidate function
// CHECK: {{.*}}.c:77:32: note: candidate function
// CHECK-NOT: {{error|warning}}
