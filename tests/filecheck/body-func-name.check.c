// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// __func__, __FUNCTION__ and __PRETTY_FUNCTION__ in a function: its name, and its declaration with
// the types as written; outside of it, in its parameter list too, they are empty, with a warning.
// clang-format off
// An error unless the text of kind is text.
#define TEXT(kind, text) ((void)sizeof(struct { int a : __builtin_strcmp(kind, text) ? -1 : 1; }))
typedef int T; typedef T A[3]; typedef struct S { int a; } S; typedef void (*FP)(int);
int arr[1], i;

void a01(void) {
  TEXT(__func__, "a01"); TEXT(__FUNCTION__, "a01"); TEXT(__PRETTY_FUNCTION__, "void a01(void)");
}
// A wrong text is an error.
void a02(void) { TEXT(__func__, "a01"); TEXT(__PRETTY_FUNCTION__, "void a01(void)"); }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:18: error: bit-field 'a' has negative width (-1){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:53: note: expanded from macro 'TEXT'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: error: bit-field 'a' has negative width (-1){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:53: note: expanded from macro 'TEXT'{{$}}
void a03() { TEXT(__PRETTY_FUNCTION__, "void a03()"); }
int a04(void);
int a04() { TEXT(__PRETTY_FUNCTION__, "int a04()"); return 0; }
static T *a05(T x, A y, const S *z, ...) {
  TEXT(__PRETTY_FUNCTION__, "T *a05(T, T *, const S *, ...)"); return 0;
}
FP a06(FP f, int (*g)(T, ...)) {
  TEXT(__PRETTY_FUNCTION__, "FP a06(FP, int (*)(T, ...))"); return 0;
}
int (*a07(int x))[3] { TEXT(__PRETTY_FUNCTION__, "int (*a07(int))[3]"); return 0; }
int (*(*a08(int x))(char))(long) {
  TEXT(__PRETTY_FUNCTION__, "int (*(*a08(int))(char))(long)"); return 0;
}
int a09(const int k, int *restrict r, _Atomic int q) {
  TEXT(__PRETTY_FUNCTION__, "int a09(const int, int *restrict, _Atomic(int))"); return 0;
}
void a10(int n, int b[n], int c[n][4], int d[static 3]) {
  TEXT(__PRETTY_FUNCTION__, "void a10(int, int *, int (*)[4], int *)");
}
int (a11)(void (f)(int)) { TEXT(__PRETTY_FUNCTION__, "int a11(void (*)(int))"); return 0; }
__attribute__((overloadable)) void a12(int a) {
  TEXT(__func__, "a12"); TEXT(__PRETTY_FUNCTION__, "void a12(int)");
}
__attribute__((overloadable)) void a12(char a) { TEXT(__PRETTY_FUNCTION__, "void a12(char)"); }
_Noreturn void a13(void) { TEXT(__PRETTY_FUNCTION__, "void a13(void)"); for (;;) ; }
_Complex float a14(long long unsigned x, _Bool b) {
  TEXT(__PRETTY_FUNCTION__, "_Complex float a14(unsigned long long, _Bool)"); return 0;
}

// An array of const char, an lvalue, whose elements are constants.
void b01(void) { arr[sizeof __func__]; arr[sizeof __FUNCTION__]; arr[sizeof __PRETTY_FUNCTION__]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: warning: array index 4 is past the end of the array (that has type 'int[1]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-44]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:63: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:40: warning: array index 4 is past the end of the array (that has type 'int[1]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-47]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:96: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:66: warning: array index 15 is past the end of the array (that has type 'int[1]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-50]]:1: note: array 'arr' declared here{{$}}
void b02(void) { arr[__func__[0]]; arr[__func__[2]]; arr[*__FUNCTION__]; __func__[4]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: warning: array index 98 is past the end of the array (that has type 'int[1]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-54]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:51: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:36: warning: array index 50 is past the end of the array (that has type 'int[1]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-57]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:71: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:54: warning: array index 98 is past the end of the array (that has type 'int[1]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-60]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:84: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:74: warning: array index 4 is past the end of the array (that has type 'const char[4]'){{$}}
void b03(void) { __func__ = 0; __func__[0] = 1; &__func__ + 1.0; __PRETTY_FUNCTION__ = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: read-only variable is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: error: read-only variable is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:59: error: invalid operands to binary expression ('const char (*)[4]' and 'double'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:86: error: read-only variable is not assignable{{$}}
void b04(void) { sizeof(struct { int a[sizeof __func__]; char b[sizeof __func__ - 5]; }); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:65: error: array is too large (18446744073709551615 elements){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: warning: expression result unused{{$}}
void b05(void) { "a" __func__; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:22: warning: expression result unused{{$}}
void b06(void) { __func__ "a"; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:27: warning: expression result unused{{$}}
void b07(void) { (char[4]){__func__}; (const char *){__func__}; i = __func__; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: incompatible pointer to integer conversion initializing 'char' with an expression of type 'const char[4]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:67: error: incompatible pointer to integer conversion assigning to 'int' from 'const char[4]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:18: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:39: warning: expression result unused{{$}}

// Outside of a function.
void c01(int a[sizeof __func__]) { arr[sizeof __func__]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: predefined identifier is only valid inside function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:55: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:36: warning: array index 4 is past the end of the array (that has type 'int[1]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-90]]:1: note: array 'arr' declared here{{$}}
int c02(int a[sizeof __PRETTY_FUNCTION__]) { return sizeof __PRETTY_FUNCTION__; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: predefined identifier is only valid inside function{{$}}
int c03[sizeof __func__ + sizeof __PRETTY_FUNCTION__];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: predefined identifier is only valid inside function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: warning: predefined identifier is only valid inside function{{$}}
// CHECK-NEXT: {{^}}END{{$}}
