// RUN: out=$(%subc --target=x86_64-linux-gnu -fsyntax-only -DVALID %s 2>&1) && test -z "$out"
// RUN: out=$(%subc --target=arm64-apple-macos -fsyntax-only -DVALID %s 2>&1) && test -z "$out"
// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The initializers of atomic objects that C11 (6.7.9p11, p16, p17, p20) and GCC allow and Clang
// rejects: braces around that of an object, an element, a member or a compound literal, empty
// braces, designators into an atomic structure and its elided braces. Each is that of the type
// the atomic type holds, with that type's diagnostics (those of Clang without the `_Atomic`).
// clang-format off
struct S { int a, b; }; union U { int a; float f; }; enum E { A, B }; typedef int T;
struct N { char c; _Atomic(struct S) s; int t[2]; }; struct F { int n; char f[]; };
int ni; int f1(void); extern struct S gs; extern _Atomic(struct S) as;

#ifdef VALID

// Scalars.
_Atomic(int) a1 = {1};
_Atomic(int) a2 = {};
const _Atomic(int) a3 = {1};
_Atomic(T) a4 = {1};
int *_Atomic a5 = {&ni};
_Atomic(float) a6 = {1};
_Atomic(_Bool) a7 = {5};
_Atomic(enum E) a8 = {B};
_Atomic(_Complex double) a9 = {1};
int (*_Atomic a10)(void) = {f1};
_Atomic(int *) a11 = {};

// Structures and unions.
_Atomic(struct S) b1 = {1, 2};
_Atomic(struct S) b2 = {};
_Atomic(struct S) b3 = {0};
_Atomic(struct S) b4 = {.b = 1};
_Atomic(union U) b5 = {1};
_Atomic(union U) b6 = {.f = 1};
_Atomic(union U) b7 = {};
_Atomic(struct F) b8 = {1, "ab"};
_Atomic(struct N) b9 = {1, 2, 3, 4, 5};
_Atomic(struct N) b10 = {1, {2, 3}, {4, 5}};
_Atomic(struct N) b11 = {.s = {2, 3}, .t[1] = 5};
_Atomic(struct N) b12 = {.s.b = 3, 4, 5};
_Atomic(struct N) b13 = {.s = (struct S){1, 2}, .c = 1};

// Elements and members.
_Atomic(struct S) c1[2] = {{1, 2}, {3, 4}};
_Atomic(struct S) c2[2] = {1, 2, 3, 4};
_Atomic(struct S) c3[] = {1, 2, 3, 4, 5};
_Static_assert(sizeof c3 == 3 * sizeof(struct S), "");
_Atomic(struct S) c4[2] = {[1].a = 3};
_Atomic(struct S) c5[4] = {[0 ... 2] = {1, 2}, [3].b = 4};
_Atomic(struct S) c6[4] = {[0 ... 2].b = 1};
struct { _Atomic(struct S) m; int n; } c7 = {{1, 2}, 3}, c8 = {1, 2, 3}, c9 = {.m.a = 1};
union { _Atomic(struct S) m; float f; } c10 = {{1, 2}}, c11 = {.m.b = 2};
struct { _Atomic(union U) m; int n; } c12 = {1, 2}, c13 = {{.f = 1}, 2}, c14 = {.m.f = 1, 2};

// Compound literals.
_Atomic(int) *d1 = &(_Atomic(int)){1};
_Atomic(int) *d2 = &(_Atomic(int)){};
_Atomic(struct S) *d3 = &(_Atomic(struct S)){1, 2};
_Atomic(struct S) *d4 = &(_Atomic(struct S)){.b = 2};
int *_Atomic *d5 = &(int *_Atomic){&ni};
_Static_assert(sizeof((_Atomic(int)){1}) == 4, "");
_Static_assert(sizeof((_Atomic(struct S)){1, 2}) == 8, "");
int d6 = (_Atomic(int)){1};
_Atomic(struct S) d7 = (_Atomic(struct S)){1, 2};
struct S d8 = (_Atomic(struct S)){1, 2};
_Atomic(struct S) d9[2] = {(_Atomic(struct S)){1, 2}, (struct S){3}};

#else

// Scalars. A designator is Clang's error in both, of the atomic type.
_Atomic(int) a1 = {{1}};
// CHECK: {{.*}}.c:[[@LINE-1]]:20: warning: too many braces around scalar initializer{{$}}
_Atomic(int) a2 = {1, 2};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:23: warning: excess elements in scalar initializer{{$}}
_Atomic(int) a3 = {"a"};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:20: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'char[2]'{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:19: error: initializer element is not a compile-time constant{{$}}
_Atomic(int) a4 = {ni};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:19: error: initializer element is not a compile-time constant{{$}}
_Atomic(char) a5 = {300};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:21: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44{{$}}
_Atomic(int) a6 = {gs};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:20: error: initializing 'int' with an expression of incompatible type 'struct S'{{$}}
_Atomic(int *) a7 = {1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:22: error: incompatible integer to pointer conversion initializing 'int *' with an expression of type 'int'{{$}}
_Atomic(_Complex double) a8 = {1, 2};
_Atomic(int) a9[3] = {{1}, 2, {{3}}};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:23: warning: braces around scalar initializer{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:32: warning: too many braces around scalar initializer{{$}}
_Atomic(int) a10[2] = {{1, 2}, {ni}};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: warning: excess elements in scalar initializer{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:32: warning: braces around scalar initializer{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:32: error: initializer element is not a compile-time constant{{$}}
struct { _Atomic(int) m; int n; } a11 = {{1}, 2};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: warning: braces around scalar initializer{{$}}
_Atomic(int) *a12 = &(_Atomic(int)){1, 2};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:40: warning: excess elements in scalar initializer{{$}}

// Structures.
_Atomic(struct S) b1 = {{1, 2}};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:29: warning: excess elements in scalar initializer{{$}}
_Atomic(struct S) b2 = {(struct S){1, 2}};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:25: error: initializing 'int' with an expression of incompatible type 'struct S'{{$}}
_Atomic(struct S) b3 = {.nosuch = 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:26: error: field designator 'nosuch' does not refer to any field in type 'struct S'{{$}}
_Atomic(struct S) b4 = {1, 2, 3};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:31: warning: excess elements in struct initializer{{$}}
_Atomic(struct S) b5 = {1, ni};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: error: initializer element is not a compile-time constant{{$}}
_Atomic(struct S) b6 = {[0] = 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:25: error: array designator cannot initialize non-array type 'struct S'{{$}}
_Atomic(struct S) b7 = {.a = 1, .a = 2};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:38: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:30: note: previous initialization is here{{$}}
_Atomic(union U) b8 = {1, 2};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:27: warning: excess elements in union initializer{{$}}
_Atomic(struct S) b9[2] = {{1, 2, 3}, {.nosuch = 1}};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:35: warning: excess elements in struct initializer{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:41: error: field designator 'nosuch' does not refer to any field in type 'struct S'{{$}}
_Atomic(struct S) b10[2] = {1, 2, 3, 4, 5};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: warning: excess elements in array initializer{{$}}
_Atomic(struct S) b11[2] = {&ni};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:29: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'int *'; remove &{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:29: error: initializer element is not a compile-time constant{{$}}
_Atomic(struct S) b12[2] = {[0].nosuch = 1, [1][0] = 2};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:33: error: field designator 'nosuch' does not refer to any field in type 'struct S'{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:48: error: array designator cannot initialize non-array type 'struct S'{{$}}
struct { _Atomic(struct S) m; } b13 = {.m = {1, 2, 3}, .m.nosuch = 3};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:52: warning: excess elements in struct initializer{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:59: error: field designator 'nosuch' does not refer to any field in type 'struct S'{{$}}
_Atomic(struct S) *b14 = &(_Atomic(struct S)){1, 2, 3};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:53: warning: excess elements in struct initializer{{$}}
_Atomic(struct S) *b15 = &(_Atomic(struct S)){.nosuch = 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:48: error: field designator 'nosuch' does not refer to any field in type 'struct S'{{$}}
_Atomic(struct { }) b16[1] = {1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:31: error: initializer for aggregate with no elements requires explicit braces{{$}}
struct { struct F m; } b17 = {{1, "a"}};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:35: error: initialization of flexible array member is not allowed{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-129]]:77: note: initialized flexible array member 'f' is here{{$}}
struct { _Atomic(struct F) m; } b18 = {{1, "a"}};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:44: error: initialization of flexible array member is not allowed{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-132]]:77: note: initialized flexible array member 'f' is here{{$}}

// Overrides.
_Atomic(struct S) c1[2] = {[0] = {1, 2}, [0].b = 3};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:50: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:38: note: previous initialization is here{{$}}
_Atomic(struct S) c2[2] = {[0] = (struct S){1, 2}, [0].b = 3};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:55: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:34: note: previous initialization is here{{$}}
_Atomic(struct S) c3[2] = {[0] = (struct S){1, 2}, [0].b = 3, [0].b = 4, [0].a = 5};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:55: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:34: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:66: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-4]]:34: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-5]]:71: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-6]]:60: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-7]]:77: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-8]]:34: note: previous initialization is here{{$}}
_Atomic(struct S) c4[2] = {[0] = {1, 2}, [0] = {3, 4}};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:48: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:34: note: previous initialization is here{{$}}
_Atomic(struct S) c5[2] = {[0] = {1, 2}, [0] = (struct S){3, 4}};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:48: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:34: note: previous initialization is here{{$}}
_Atomic(struct S) c6[2] = {[0].b = 1, [0] = 2, 3};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:48: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:36: note: previous initialization is here{{$}}
_Atomic(struct S) c7[3] = {[0 ... 2] = {1, 2}, [1].b = 3};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:56: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:44: note: previous initialization is here{{$}}
_Atomic(struct S) c8[3] = {[0 ... 2] = (struct S){1, 2}, [0 ... 1].b = 3};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:67: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:40: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:67: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-4]]:40: note: previous initialization is here{{$}}
struct N c9 = {.s = {1, 2}, .s.a = 3};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:36: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:22: note: previous initialization is here{{$}}
union { _Atomic(struct S) m; int i; } c10 = {.m.a = 1, .i = 2};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:56: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:48: note: previous initialization is here{{$}}
_Atomic(union U) c11 = {.a = 1, .f = 2};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:33: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:30: note: previous initialization is here{{$}}
_Atomic(struct S) c12[2] = {{1, f1()}, {3}};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:33: error: initializer element is not a compile-time constant{{$}}
_Atomic(struct S) c13[1] = {[0] = {f1()}, [0] = {1}};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:49: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:35: note: previous initialization with side effects is here (side effects will not occur at run time){{$}}

// What the expressions in the lists are warned about.
_Atomic(int) d1 = {2147483647 + 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:31: warning: overflow in expression; result is -2147483648 with type 'int'{{$}}
_Atomic(struct S) d2[2] = {{1, 2147483647 + 1}, 2147483647 + 2};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:60: warning: overflow in expression; result is -2147483647 with type 'int'{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:43: warning: overflow in expression; result is -2147483648 with type 'int'{{$}}
struct N d3 = {.s.b = 1000000};

#endif

// CHECK-NEXT: END
