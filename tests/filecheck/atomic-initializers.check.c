// RUN: out=$(%subc --target=x86_64-linux-gnu -fsyntax-only -DVALID %s 2>&1) && test -z "$out"
// RUN: out=$(%subc --target=arm64-apple-macos -fsyntax-only -DVALID %s 2>&1) && test -z "$out"
// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The initializers of atomic objects that Clang takes: an expression, converted as by an
// assignment, for a whole object, an element or a member; a conversion to an atomic type gives no
// warning about the value. An array of atomic characters takes no string literal (C11 6.7.9p14).
// clang-format off
struct S { int a, b; }; union U { int a; float f; }; enum E { A, B }; typedef int T;
int ni; int f1(void); int arr[3]; _Atomic int gi; const _Atomic int ci = 7; const int nci = 7;
extern struct S gs; extern _Atomic struct S as; extern volatile _Atomic int v;

#ifdef VALID

// Scalars; no warning about a value converted.
_Atomic int a1 = 1 + 2 * 3;
_Atomic _Bool a2 = 5;
_Atomic _Bool a3 = &ni;
_Atomic signed char a4 = 200;
_Atomic unsigned a5 = -1;
_Atomic int a6 = 1.5;
_Atomic int a7 = 1e30;
_Atomic float a8 = 1e300;
_Atomic(_Complex double) a9 = 1.0;
_Atomic enum E a10 = 5;
_Atomic int a11 = nci;
_Atomic int a12 = ci;
_Atomic int a13 = (_Atomic int)3;
_Atomic int a14 = 2147483648;
_Atomic unsigned char a15 = 256;
_Atomic T a16 = 1;

// Pointers.
int *_Atomic b1 = 0;
int *_Atomic b2 = (void *)0;
int *_Atomic b3 = &ni + 1;
int *_Atomic b4 = (int *)1;
int *_Atomic b5 = arr;
int *_Atomic b6 = &arr[2];
_Atomic int *b7 = &gi;
_Atomic int *_Atomic b8 = &gi;
void *_Atomic b9 = &gi;
const char *_Atomic b10 = "abc";
int (*_Atomic b11)(void) = f1;
int (*_Atomic b12)(void) = &f1;
int *_Atomic b13 = (_Atomic(int *))&ni;

// Structures and unions from an expression.
_Atomic struct S c1 = (struct S){1, 2};
_Atomic union U c2 = (union U){1};
const _Atomic struct S c3 = (struct S){3};

// Elements.
_Atomic int d1[] = {1, 2, 3};
_Static_assert(sizeof d1 == 12, "");
_Atomic int d2[3] = {[1] = 2};
_Atomic int d3[3] = {[0 ... 1] = 2};
_Atomic int d4[2][2] = {1, 2, 3, 4};
_Atomic int d5[3] = {};
_Atomic char d6[3] = {300};
_Atomic struct S d7[2] = {(struct S){1, 2}, (struct S){3}};
_Atomic struct S d8[2] = {[1] = (struct S){1, 2}};
_Atomic struct S d9[2] = {[0 ... 1] = (struct S){1, 2}};
int *_Atomic d10[] = {&ni, 0, arr + 1};
_Atomic(_Complex float) d11[2] = {1, 2.5};
_Atomic int d12[2] = (_Atomic int[2]){1, 2};
_Atomic int d13[] = (_Atomic int[]){1, 2, 3};
_Static_assert(sizeof d13 == 12, "");

// Members.
struct { _Atomic int m; int n; } e1 = {1, 2}, e2 = {.m = 1}, e3 = {};
struct { _Atomic struct S m; int n; } e4 = {(struct S){1, 2}, 3},
    e5 = {.m = (struct S){1, 2}}, e6 = {.n = 1};
struct { _Atomic int m[2]; int n; } e7 = {1, 2, 3}, e8 = {.m[1] = 1};
struct { int *_Atomic m; } e9 = {&ni};
struct { _Atomic char m; int n; } e10 = {300, 2};
union { _Atomic int m; float f; } e11 = {1};
union { _Atomic struct S m; float f; } e12 = {(struct S){1, 2}};
struct { struct { _Atomic int m; }; int n; } e13 = {1, 2};
struct { int n; _Atomic int m[]; } e14 = {1, {2, 3}};

// Compound literals of arrays.
_Atomic int *f2 = (_Atomic int[]){1, 2};
_Atomic(struct S) *f3 = (_Atomic(struct S)[]){(struct S){1, 2}};

#else

// Conversions Clang takes with a diagnostic: made straight to the atomic type, they are not
// constant, but where only qualifiers are lost.
_Atomic int a1 = "a";
// CHECK: {{.*}}.c:[[@LINE-1]]:13: error: incompatible pointer to integer conversion initializing '_Atomic(int)' with an expression of type 'char[2]'{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:18: error: initializer element is not a compile-time constant{{$}}
_Atomic int a2 = &ni;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:13: error: incompatible pointer to integer conversion initializing '_Atomic(int)' with an expression of type 'int *'{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:18: error: initializer element is not a compile-time constant{{$}}
_Atomic long a3 = &ni;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:14: error: incompatible pointer to integer conversion initializing '_Atomic(long)' with an expression of type 'int *'{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:19: error: initializer element is not a compile-time constant{{$}}
int *_Atomic a4 = 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:14: error: incompatible integer to pointer conversion initializing '_Atomic(int *)' with an expression of type 'int'{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:19: error: initializer element is not a compile-time constant{{$}}
int *_Atomic a5 = ni;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:14: error: incompatible integer to pointer conversion initializing '_Atomic(int *)' with an expression of type 'int'{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:19: error: initializer element is not a compile-time constant{{$}}
int *_Atomic a6 = (char *)0;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:14: warning: incompatible pointer types initializing '_Atomic(int *)' with an expression of type 'char *'{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:19: error: initializer element is not a compile-time constant{{$}}
int *_Atomic a7 = &gi;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:14: warning: incompatible pointer types initializing '_Atomic(int *)' with an expression of type '_Atomic(int) *'{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:19: error: initializer element is not a compile-time constant{{$}}
int *_Atomic a8 = &nci;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:14: warning: initializing '_Atomic(int *)' with an expression of type 'const int *' discards qualifiers{{$}}
_Atomic(int (*)(int)) a9 = f1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:23: error: incompatible function pointer types initializing '_Atomic(int (*)(int))' with an expression of type 'int (void)'{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:28: error: initializer element is not a compile-time constant{{$}}
_Atomic(int *) a10[2] = {1, &ni};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:26: error: incompatible integer to pointer conversion initializing '_Atomic(int *)' with an expression of type 'int'{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:26: error: initializer element is not a compile-time constant{{$}}
struct { char *_Atomic m; } a11 = {&ni};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:36: warning: incompatible pointer types initializing '_Atomic(char *)' with an expression of type 'int *'{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:36: error: initializer element is not a compile-time constant{{$}}
_Atomic int *a12 = &ni;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:14: warning: incompatible pointer types initializing '_Atomic(int) *' with an expression of type 'int *'{{$}}
_Atomic int *a13 = &ci;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:14: warning: initializing '_Atomic(int) *' with an expression of type 'const _Atomic(int) *' discards qualifiers{{$}}
_Atomic(int *) a14 = &a14;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:16: warning: incompatible pointer types initializing '_Atomic(int *)' with an expression of type '_Atomic(int *) *'; remove &{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:22: error: initializer element is not a compile-time constant{{$}}

// Not constants.
_Atomic int b1 = ni;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:18: error: initializer element is not a compile-time constant{{$}}
_Atomic int b2 = f1();
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:18: error: initializer element is not a compile-time constant{{$}}
_Atomic int b3 = gi;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:18: error: initializer element is not a compile-time constant{{$}}
_Atomic struct S b4 = gs;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:23: error: initializer element is not a compile-time constant{{$}}
_Atomic struct S b5 = as;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:23: error: initializer element is not a compile-time constant{{$}}
struct S b6 = as;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:15: error: initializer element is not a compile-time constant{{$}}
struct S b7[1] = {as};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:19: error: initializer element is not a compile-time constant{{$}}
_Atomic struct S b8[1] = {as};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:27: error: initializer element is not a compile-time constant{{$}}
_Atomic int b9[3] = {1, ni};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:25: error: initializer element is not a compile-time constant{{$}}
struct { _Atomic int m; } b10 = {ni};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:34: error: initializer element is not a compile-time constant{{$}}

// Of no type that converts.
_Atomic int c1 = (struct S){1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:13: error: initializing '_Atomic(int)' with an expression of incompatible type 'struct S'{{$}}
_Atomic struct S c2 = 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:18: error: initializing '_Atomic(struct S)' with an expression of incompatible type 'int'{{$}}
_Atomic union U c3 = 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:17: error: initializing '_Atomic(union U)' with an expression of incompatible type 'int'{{$}}
_Atomic struct S c4 = (union U){1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:18: error: initializing '_Atomic(struct S)' with an expression of incompatible type 'union U'{{$}}

// Arrays of atomic characters and strings.
_Atomic char d1[4] = "abc";
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:14: error: array initializer must be an initializer list{{$}}
_Atomic char d2[] = "abc";
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:14: error: array initializer must be an initializer list{{$}}
_Atomic __WCHAR_TYPE__ d3[] = L"abc";
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:24: error: array initializer must be an initializer list{{$}}
const _Atomic unsigned char d4[] = "abc";
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:29: error: array initializer must be an initializer list{{$}}
_Atomic char d5[4] = L"abc";
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:14: error: array initializer must be an initializer list{{$}}
_Atomic int d6[4] = "abc";
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:13: error: array initializer must be an initializer list{{$}}
_Atomic char d7[4] = {"abc"};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:23: error: incompatible pointer to integer conversion initializing '_Atomic(char)' with an expression of type 'char[4]'{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:23: error: initializer element is not a compile-time constant{{$}}
_Atomic char d8[2][4] = {"abc", "de"};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:26: error: incompatible pointer to integer conversion initializing '_Atomic(char)' with an expression of type 'char[4]'{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:33: error: incompatible pointer to integer conversion initializing '_Atomic(char)' with an expression of type 'char[3]'{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:26: error: initializer element is not a compile-time constant{{$}}
struct { _Atomic char m[4]; int n; } d9 = {"abc", 3};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:44: error: incompatible pointer to integer conversion initializing '_Atomic(char)' with an expression of type 'char[4]'{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:44: error: initializer element is not a compile-time constant{{$}}
_Atomic char *d10 = (_Atomic char[]){"abc"};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:38: error: incompatible pointer to integer conversion initializing '_Atomic(char)' with an expression of type 'char[4]'{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:38: error: initializer element is not a compile-time constant{{$}}

// Lists of arrays and structures.
_Atomic int e1[3] = {1, 2, 3, 4};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:31: warning: excess elements in array initializer{{$}}
_Atomic int e2[3] = 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:13: error: array initializer must be an initializer list{{$}}
_Atomic int e3[2] = {[2] = 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:23: error: array designator index (2) exceeds array bounds (2){{$}}
_Atomic int e4[2] = (_Atomic int[3]){1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:13: error: cannot initialize array of type '_Atomic(int)[2]' with array of type '_Atomic(int)[3]'{{$}}
int e5[2] = (_Atomic int[2]){1, 2};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:5: error: cannot initialize array of type 'int[2]' with array of type '_Atomic(int)[2]'{{$}}
_Atomic int e6[2] = {[0] = 1, [0] = 2};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:37: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:28: note: previous initialization is here{{$}}
_Atomic struct S e7[2] = {[0] = (struct S){1, 2}, [0] = (struct S){3, 4}};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:57: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:33: note: previous initialization is here{{$}}
int e8[1] = {[0] = v, [0] = 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:29: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:20: note: previous initialization with side effects is here (side effects will not occur at run time){{$}}
_Atomic int e9[1] = {[0] = (gi = 1), [0] = 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:44: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:28: note: previous initialization with side effects is here (side effects will not occur at run time){{$}}

// Designators into and for atomic scalars.
_Atomic int f2 = {[0] = 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:13: error: initialization of non-aggregate type '_Atomic(int)' with a designated initializer list{{$}}
_Atomic int f3 = {.a = 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:13: error: initialization of non-aggregate type '_Atomic(int)' with a designated initializer list{{$}}
_Atomic int f4[2] = {[0].a = 3};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:25: error: field designator cannot initialize a non-struct, non-union type '_Atomic(int)'{{$}}
_Atomic int f5[2] = {[0] = 1, [0].a = 3};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:34: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:28: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:34: error: field designator cannot initialize a non-struct, non-union type '_Atomic(int)'{{$}}
_Atomic int f6[2] = {[0][1] = 2};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:25: error: array designator cannot initialize non-array type '_Atomic(int)'{{$}}
struct { _Atomic int m; } f7 = {.m.a = 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:35: error: field designator cannot initialize a non-struct, non-union type '_Atomic(int)'{{$}}
_Atomic int *f8 = &(_Atomic int){.a = 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:20: error: initialization of non-aggregate type '_Atomic(int)' with a designated initializer list{{$}}

#endif

// CHECK-NEXT: END
