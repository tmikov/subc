// RUN: { s=--target=x86_64-linux-gnu; e() { %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1; echo "status $?"; }; f() { echo "== $*"; e "$@" | grep -E '^[^ ]+:[0-9]+:[0-9]+: |^status'; }; e $s -Xsubc-dump-decls; f $s -DCLANG; f $s -DC11; f --target=arm64-apple-macos -DBLOCKS; } | %filecheck %s

// Declarations with atomic types. First those C11 allows and Clang 18 rejects or changes, with the
// types they have; with -DCLANG, what subc and Clang report alike: the constraints of `_Atomic`,
// one error for each type that breaks them, bit-fields, `restrict`, redeclarations, `main`,
// variably modified types, attributes; with -DC11, errors where Clang has another one or none:
// incomplete types, `_Atomic` in the brackets of a parameter, functions without a prototype, `[*]`;
// with -DBLOCKS, atomic block pointers.
// clang-format off
typedef void V; typedef const void CV;
#if defined(CLANG)
struct S { int a; }; union U { int a; }; enum E { A };
typedef int Arr[3]; typedef int Unk[]; typedef int Fn(void); typedef const int CI;
typedef volatile int VI; typedef const volatile int CVI; typedef _Atomic int AI;
typedef const _Atomic int CAI; typedef int *restrict RP; typedef int *IP; typedef int (*FP)(void);
typedef _Atomic(int *) AP;
// No diagnostic: a structure that points to an atomic version of itself through a pointer, a
// typedef of a qualified or an atomic type under the qualifier.
struct T1 { _Atomic(struct T1 *) p; struct T1 *_Atomic q; };
_Atomic(Fn *) a1; _Atomic CI a2; CI _Atomic a3; _Atomic VI a4; _Atomic AI a5; AI _Atomic a6;
_Atomic CAI a7; _Atomic(int) *restrict a8; _Atomic int *restrict a9;
_Atomic struct S a10; _Atomic(union U) a11; _Atomic enum E a12; _Atomic(void *) a13;
// The constraints of the specifier.
_Atomic(int[3]) b1;
_Atomic(int[]) b2;
_Atomic(Arr) b3;
_Atomic(Unk) b4;
_Atomic(const int[3]) b5;
_Atomic(_Atomic(int)[3]) b6;
_Atomic(int(void)) b7;
_Atomic(Fn) b8;
_Atomic(_Atomic int) b9;
_Atomic(AI) b10;
_Atomic(CAI) b11;
_Atomic(volatile _Atomic(int)) b12;
_Atomic(const int) b13;
_Atomic(CI) b14;
_Atomic(VI) b15;
_Atomic(int const *const) b16;
_Atomic(int *restrict) b17;
_Atomic(RP) b18;
_Atomic(__typeof__(a2)) b19;
extern const int k; _Atomic(__typeof__(k)) b20;
// Those of the qualifier.
_Atomic Arr c1;
Arr _Atomic c2;
const Arr _Atomic c3;
_Atomic Unk c4;
_Atomic Fn c5;
Fn _Atomic *c6;
_Atomic const Fn c7;
// One error, and none about what the declaration declares.
_Atomic(int[3]) d1, d2, *d3; int d4 = sizeof(d1); _Static_assert(sizeof(d1) == 5, "");
_Atomic Arr d5; _Static_assert(sizeof(d5) == 5, ""); extern int d5; int *d6 = &d5;
struct T2 { _Atomic(int[3]) x; _Atomic Arr y; int z; } d7;
int d8 = sizeof(((struct T2 *)0)->x) + sizeof(((struct T2 *)0)->y);
void d9(_Atomic(Arr)); void d9(_Atomic Arr x); void d9(int);
_Atomic(int[3]) d10(void); int d11 = sizeof(d10());
typedef _Atomic Arr BadA; BadA d12; typedef _Atomic(Arr) BadB; BadB d13;
int d14 = sizeof(_Atomic(int[3])) + sizeof(_Atomic Arr) + sizeof(_Atomic(int[3])[4]);
_Atomic(int[3]) d15 = {1, 2, 3}; _Atomic Arr d16 = {1, 2, 3}; _Atomic(int[3]) d17 = 1;
int d18 = (_Atomic(int[3]))1; int d19 = _Generic(1, _Atomic(int[3]): 1, default: 2);
_Atomic(_Atomic(int[3])) d20;
enum F1 : _Atomic(int[3]) { F1A }; enum F2 : _Atomic Arr { F2A }; int d21 = F1A + F2A;
// Bit-fields.
struct B1 { _Atomic int b : 3; };
struct B2 { _Atomic(int) : 3; };
struct B3 { _Atomic int : 0; };
struct B4 { _Atomic _Bool b : 1; int c; };
struct B5 { AI b : 3; };
struct B6 { _Atomic int b : 64; };
struct B7 { _Atomic float b : 3; };
struct B8 { const _Atomic int b : 0; };
struct B9 { _Atomic enum E b : 3; };
struct B10 { _Atomic(int[3]) b : 3; };
// restrict.
int *restrict _Atomic e1;
int *_Atomic restrict e2;
_Atomic(int *) restrict e3;
restrict _Atomic(int *) e4;
_Atomic(int) restrict e5;
restrict _Atomic int e6;
restrict AP e7;
AP restrict e8;
_Atomic IP restrict e9;
restrict _Atomic IP e10;
restrict _Atomic FP e11;
int (*restrict _Atomic e12)(void);
_Atomic RP e13;
struct T3 { int restrict _Atomic x; };
int e14(int (*restrict _Atomic)(void));
int e15 = sizeof(_Atomic(int) restrict);
int e16 = sizeof(int restrict _Atomic);
int e17 = sizeof(int *restrict _Atomic);
void e18(int p[restrict _Atomic 3]);
extern int *restrict _Atomic e19; extern int *_Atomic e19;
// Redeclarations.
extern _Atomic int g1; extern int g1;
extern _Atomic int g2; extern _Atomic(int) g2; extern AI g2; extern int _Atomic g2;
extern _Atomic int *g3; extern int *g3;
extern _Atomic CI g4; extern const _Atomic(int) g4; extern _Atomic int g4;
extern _Atomic int g5[]; extern _Atomic int g5[3]; extern _Atomic int g5[4];
extern _Atomic(int (*)[]) g6; extern _Atomic(int (*)[3]) g6; extern _Atomic(int (*)[4]) g6;
void g7(_Atomic int); void g7(int);
void g8(_Atomic int); void g8(const _Atomic(int));
_Atomic int g9(void); int g9(void);
_Atomic int g10(void); AI g10(void);
typedef _Atomic int G11; typedef AI G11; typedef int G11;
extern _Atomic struct S g12; extern struct S g12;
extern _Atomic(int) *_Atomic g13; extern _Atomic(AI *) g13; extern _Atomic(int *) g13;
// main.
_Atomic int main(_Atomic int argc, char **argv);
// Variably modified types.
const int n = 3; int m;
_Atomic(int (*)[n]) h1;
int (*_Atomic h2)[n];
_Atomic(int (*)[m]) h3;
_Atomic int h4[n];
_Atomic int h5[m];
_Atomic(int (*)[3]) h6[n];
_Atomic(int (*)[n]) h7[n];
_Atomic(int (*)[n]) *h8;
_Atomic int (*h9)[n];
typedef _Atomic(int (*)[n]) H10;
typedef _Atomic int H11[n];
struct T4 { _Atomic(int (*)[n]) x; _Atomic int y[n]; _Atomic(int (*)[3]) z[n]; };
_Atomic(int (*)[n]) h12(void);
void h13(int i, _Atomic(int (*)[i]) p, _Atomic int q[i], int r[_Atomic i], int (*_Atomic s)[i]);
void h14(int i, int (*_Atomic p)[*]);
int h16 = _Generic(1, _Atomic(int (*)[n]): 1, default: 2);
int h17 = _Generic(1, _Atomic(int (*)[m]): 1, default: 2);
int h18 = sizeof(_Atomic(int (*)[n])) + sizeof(_Atomic int[n]);
// _Alignas and attributes.
_Alignas(2) _Atomic int i1; _Alignas(2) _Atomic(struct S) i2; _Alignas(16) _Atomic int i3;
struct T5 { _Alignas(1) _Atomic int x; _Alignas(8) _Atomic short y; };
typedef _Atomic int i4 __attribute__((mode(DI)));
_Atomic int i5 __attribute__((mode(DI)));
_Atomic(void (*)(int)) i6 __attribute__((noreturn));
typedef union { _Atomic float f; int i; } __attribute__((transparent_union)) I8;
typedef union { _Atomic int f; int i; } __attribute__((transparent_union)) I9;
struct Flex { int n; int a[]; };
struct T6 { _Atomic struct Flex x; int y; }; _Atomic struct Flex i10[2];
struct T7 { _Atomic(struct { int a; }); int b; }; struct T8 { _Atomic struct { int a; }; int b; };
enum F3 : _Atomic int { F3A }; enum F4 : AI { F4A };
struct Rs { int a; }; typedef union { int a; unsigned b; } U __attribute__((transparent_union));
_Atomic int a1 __attribute__((packed));
typedef _Atomic int a2 __attribute__((packed));
_Atomic(struct Rs) a3 __attribute__((packed));
struct R1 { char c; _Atomic int x __attribute__((packed)); };
_Static_assert(sizeof(struct R1) == 5, "");
struct __attribute__((packed)) R2 { char c; _Atomic int x; };
_Static_assert(sizeof(struct R2) == 5, "");
struct R3 { _Atomic int x __attribute__((mode(DI))); };
int __attribute__((mode(DI))) _Atomic a4;
int *_Atomic a5 __attribute__((mode(DI)));
typedef int DI __attribute__((mode(DI))); _Atomic DI a7; _Static_assert(sizeof(a7) == 8, "");
_Atomic(void (*)(void)) a8 __attribute__((noreturn));
typedef union { _Atomic int a; int *b; } U1 __attribute__((transparent_union));
typedef _Atomic union { int a; int *b; } U2 __attribute__((transparent_union));
typedef union { int a; _Atomic int b; } U3 __attribute__((transparent_union));
_Alignas(1) _Atomic int b1;
_Alignas(char) _Atomic int b2;
_Alignas(4) _Atomic struct { int a[2]; } b3;
struct R4 { _Alignas(4) _Atomic struct { int a[2]; } x; };
_Alignas(2) _Atomic int b4[2];
_Alignas(0) _Atomic int b5; _Alignas(4) _Atomic int b6; _Alignas(4) _Atomic int b7[2];
_Alignas(_Atomic(struct { int a[2]; })) char b8;
typedef _Atomic int T2 __attribute__((aligned(2))); _Alignas(2) T2 b9;
typedef _Atomic int T16 __attribute__((aligned(16)));
T16 b10[2];
_Atomic int c1 __attribute__((may_alias)); typedef _Atomic int c2 __attribute__((may_alias));
_Atomic int c3 __attribute__((unused));
_Atomic int f10(void) __attribute__((pure));
_Atomic int c5 __attribute__((aligned(16))); _Atomic int c6 __attribute__((aligned(1)));
void f11(_Atomic U);
#elif defined(C11)
// An atomic type of an incomplete type, where a complete one is needed.
_Atomic struct Later c1;
static _Atomic(struct Later) c2;
_Atomic void c3;
_Atomic(void) c4;
struct T { _Atomic struct Later x; };
struct T2 { _Atomic struct T2 x; };
_Atomic(struct Later) c5[3];
int c6 = sizeof(_Atomic struct Later);
int c7 = _Alignof(_Atomic(struct Later));
void f5(_Atomic struct Later x) {}
_Atomic struct Later f6(void) {}
_Atomic void f7(void) {}
void f8(_Atomic void);
void f9(_Atomic(void) x);
void f10(int, _Atomic void);
void f11(_Atomic V, ...);
_Atomic enum Nope c8;
struct T3 { _Atomic struct Later y : 3; };
// The `_Atomic` in brackets makes another type.
void g4(int p[_Atomic]); void g4(int *p);
void g5(_Atomic int p[_Atomic]); void g5(_Atomic int *p);
// An atomic parameter keeps its type in the comparison with a function without a prototype, so
// one of a type that the default argument promotions change is not compatible with it.
void h1(); void h1(_Atomic char);
void h2(); void h2(_Atomic float x);
void h3(_Atomic short); void h3();
void h4(); void h4(_Atomic int);
void h5(); void h5(char);
// `[*]` under an atomic type in a definition, which Clang does not see.
void h6(int n, int (*_Atomic p)[*]) {}
void h7(int n, int (*_Atomic *p)[*]) {}
#elif defined(BLOCKS)
_Atomic(int (^)(void)) k1; int (^_Atomic k2)(void); typedef int (^Block)(void); _Atomic Block k3;
_Atomic int (^k4)(void); int (^const _Atomic k5)(_Atomic int); int (^b)(void);
int (^restrict _Atomic k6)(void);
_Atomic(int (^)(void)) restrict k7;
extern _Atomic(int (^)(void)) k8; extern int (^_Atomic k8)(void); extern int (^k8)(void);
struct T9 { _Atomic Block x; int (^_Atomic y)(void); };
#else
// An atomic type of an incomplete type, which Clang rejects.
_Atomic void *a1; _Atomic(void) *a2; _Atomic V *a3; _Atomic CV *a4; void *_Atomic *a5;
struct L; _Atomic struct L *b1; _Atomic(struct L) *b2; extern _Atomic struct L b3;
struct L { int a[2]; _Atomic struct L *self; _Atomic(struct L) *_Atomic *other; };
_Static_assert(sizeof b3 == 24 && sizeof *b1 == 24, "");
union M; _Atomic union M *b4; union M { char c[8]; };
_Static_assert(_Alignof(_Atomic union M) == 8, "");
enum N; _Atomic(enum N) *b5; extern _Atomic enum N b6; enum N { N1 = 0x100000000 };
_Static_assert(sizeof b6 == 8 && sizeof *b5 == 8, "");
_Atomic void f1(void); _Atomic(void) f2(void); _Atomic struct Later f3(void);
void f4(_Atomic struct Later); extern _Atomic void b7; extern _Atomic struct Later b8;
int b9 = sizeof(_Atomic void) + _Alignof(_Atomic(void));
// `_Atomic` in the brackets of a parameter is on the pointer; Clang drops it.
void g1(int p[_Atomic]); void g1(int *_Atomic p); void g1(_Atomic(int *));
void g2(int p[_Atomic const 3], int q[static _Atomic 3], int r[_Atomic restrict 3]);
void g2(int *const _Atomic p, _Atomic(int *) q, int *_Atomic r);
void g3(int p[const volatile _Atomic][3]); void g3(_Atomic(int (*)[3]));
#endif
// CHECK: typedef V 'void' none 10:14
// CHECK-NEXT: typedef CV 'const void' none 10:36
// CHECK-NEXT: var a1 '_Atomic(void) *' external tentative 218:15 size=8 align=8
// CHECK-NEXT: var a2 '_Atomic(void) *' external tentative 218:34 size=8 align=8
// CHECK-NEXT: var a3 '_Atomic(V) *' external tentative 218:49 size=8 align=8
// CHECK-NEXT: var a4 'const _Atomic(void) *' external tentative 218:65 size=8 align=8
// CHECK-NEXT: var a5 '_Atomic(void *) *' external tentative 218:84 size=8 align=8
// CHECK-NEXT: struct L 'struct L' none 219:8
// CHECK-NEXT: var b1 '_Atomic(struct L) *' external tentative 219:29 size=8 align=8
// CHECK-NEXT: var b2 '_Atomic(struct L) *' external tentative 219:52 size=8 align=8
// CHECK-NEXT: var b3 '_Atomic(struct L)' extern external 219:80 size=24 align=8
// CHECK-NEXT: struct L 'struct L' none definition 220:8 size=24 align=8
// CHECK-NEXT:   member a 'int[2]' offset=0
// CHECK-NEXT:   member self '_Atomic(struct L) *' offset=8
// CHECK-NEXT:   member other '_Atomic(_Atomic(struct L) *) *' offset=16
// CHECK-NEXT: static-assert (unnamed) 'void' none 221:1
// CHECK-NEXT: union M 'union M' none 222:7
// CHECK-NEXT: var b4 '_Atomic(union M) *' external tentative 222:27 size=8 align=8
// CHECK-NEXT: union M 'union M' none definition 222:37 size=8 align=1
// CHECK-NEXT:   member c 'char[8]' offset=0
// CHECK-NEXT: static-assert (unnamed) 'void' none 223:1
// CHECK-NEXT: enum N 'enum N' none 224:6
// CHECK-NEXT: var b5 '_Atomic(enum N) *' external tentative 224:26 size=8 align=8
// CHECK-NEXT: var b6 '_Atomic(enum N)' extern external 224:52 size=8 align=8
// CHECK-NEXT: enum N 'enum N' none definition 224:61 size=8 align=8
// CHECK-NEXT:   enum-const N1 'unsigned long' = 4294967296
// CHECK-NEXT: static-assert (unnamed) 'void' none 225:1
// CHECK-NEXT: function f1 '_Atomic(void) (void)' external 226:14
// CHECK-NEXT: function f2 '_Atomic(void) (void)' external 226:38
// CHECK-NEXT: struct Later 'struct Later' none 226:63 incomplete
// CHECK-NEXT: function f3 '_Atomic(struct Later) (void)' external 226:69
// CHECK-NEXT: function f4 'void (_Atomic(struct Later))' external 227:6
// CHECK-NEXT:   param (unnamed) '_Atomic(struct Later)'
// CHECK-NEXT: var b7 '_Atomic(void)' extern external 227:52
// CHECK-NEXT: var b8 '_Atomic(struct Later)' extern external 227:84
// CHECK-NEXT: var b9 'int' external definition 228:5 size=4 align=4
// CHECK-NEXT:   init sizeof(_Atomic(void)) + _Alignof(_Atomic(void))
// CHECK-NEXT: function g1 'void (_Atomic(int *))' external 230:6
// CHECK-NEXT:   param p '_Atomic(int *)'
// CHECK-NEXT: function g1 'void (_Atomic(int *))' external 230:31
// CHECK-NEXT:   param p '_Atomic(int *)'
// CHECK-NEXT: function g1 'void (_Atomic(int *))' external 230:56
// CHECK-NEXT:   param (unnamed) '_Atomic(int *)'
// CHECK-NEXT: function g2 'void (const _Atomic(int *), _Atomic(int *), _Atomic(int *))' external 231:6
// CHECK-NEXT:   param p 'const _Atomic(int *)'
// CHECK-NEXT:   param q '_Atomic(int *)'
// CHECK-NEXT:   param r '_Atomic(int *)'
// CHECK-NEXT: function g2 'void (const _Atomic(int *), _Atomic(int *), _Atomic(int *))' external 232:6
// CHECK-NEXT:   param p 'const _Atomic(int *)'
// CHECK-NEXT:   param q '_Atomic(int *)'
// CHECK-NEXT:   param r '_Atomic(int *)'
// CHECK-NEXT: function g3 'void (const volatile _Atomic(int (*)[3]))' external 233:6
// CHECK-NEXT:   param p 'const volatile _Atomic(int (*)[3])'
// CHECK-NEXT: function g3 'void (const volatile _Atomic(int (*)[3]))' external 233:49
// CHECK-NEXT:   param (unnamed) '_Atomic(int (*)[3])'
// CHECK-NEXT: status 0
// CHECK-NEXT: == --target=x86_64-linux-gnu -DCLANG
// CHECK-NEXT: {{.*}}.c:24:1: error: _Atomic cannot be applied to array type 'int[3]' {{$}}
// CHECK-NEXT: {{.*}}.c:25:1: error: _Atomic cannot be applied to incomplete type 'int[]' {{$}}
// CHECK-NEXT: {{.*}}.c:26:1: error: _Atomic cannot be applied to array type 'Arr' (aka 'int[3]') {{$}}
// CHECK-NEXT: {{.*}}.c:27:1: error: _Atomic cannot be applied to incomplete type 'Unk' (aka 'int[]') {{$}}
// CHECK-NEXT: {{.*}}.c:28:1: error: _Atomic cannot be applied to array type 'const int[3]' {{$}}
// CHECK-NEXT: {{.*}}.c:29:1: error: _Atomic cannot be applied to array type '_Atomic(int)[3]' {{$}}
// CHECK-NEXT: {{.*}}.c:30:1: error: _Atomic cannot be applied to function type 'int (void)' {{$}}
// CHECK-NEXT: {{.*}}.c:31:1: error: _Atomic cannot be applied to function type 'Fn' (aka 'int (void)') {{$}}
// CHECK-NEXT: {{.*}}.c:32:1: error: _Atomic cannot be applied to atomic type '_Atomic(int)' {{$}}
// CHECK-NEXT: {{.*}}.c:33:1: error: _Atomic cannot be applied to atomic type 'AI' (aka '_Atomic(int)') {{$}}
// CHECK-NEXT: {{.*}}.c:34:1: error: _Atomic cannot be applied to atomic type 'CAI' (aka 'const _Atomic(int)') {{$}}
// CHECK-NEXT: {{.*}}.c:35:1: error: _Atomic cannot be applied to atomic type 'volatile _Atomic(int)' {{$}}
// CHECK-NEXT: {{.*}}.c:36:1: error: _Atomic cannot be applied to qualified type 'const int' {{$}}
// CHECK-NEXT: {{.*}}.c:37:1: error: _Atomic cannot be applied to qualified type 'CI' (aka 'const int') {{$}}
// CHECK-NEXT: {{.*}}.c:38:1: error: _Atomic cannot be applied to qualified type 'VI' (aka 'volatile int') {{$}}
// CHECK-NEXT: {{.*}}.c:39:1: error: _Atomic cannot be applied to qualified type 'const int *const' {{$}}
// CHECK-NEXT: {{.*}}.c:40:1: error: _Atomic cannot be applied to qualified type 'int *restrict' {{$}}
// CHECK-NEXT: {{.*}}.c:41:1: error: _Atomic cannot be applied to qualified type 'RP' (aka 'int *restrict') {{$}}
// CHECK-NEXT: {{.*}}.c:42:1: error: _Atomic cannot be applied to atomic type 'typeof (a2)' (aka 'const _Atomic(int)') {{$}}
// CHECK-NEXT: {{.*}}.c:43:21: error: _Atomic cannot be applied to qualified type 'typeof (k)' (aka 'const int') {{$}}
// CHECK-NEXT: {{.*}}.c:45:1: error: _Atomic cannot be applied to array type 'Arr' (aka 'int[3]') {{$}}
// CHECK-NEXT: {{.*}}.c:46:5: error: _Atomic cannot be applied to array type 'Arr' (aka 'int[3]') {{$}}
// CHECK-NEXT: {{.*}}.c:47:11: error: _Atomic cannot be applied to array type 'Arr' (aka 'int[3]') {{$}}
// CHECK-NEXT: {{.*}}.c:48:1: error: _Atomic cannot be applied to incomplete type 'Unk' (aka 'int[]') {{$}}
// CHECK-NEXT: {{.*}}.c:49:1: error: _Atomic cannot be applied to function type 'Fn' (aka 'int (void)') {{$}}
// CHECK-NEXT: {{.*}}.c:50:4: error: _Atomic cannot be applied to function type 'Fn' (aka 'int (void)') {{$}}
// CHECK-NEXT: {{.*}}.c:51:9: warning: 'const' qualifier on function type 'Fn' (aka 'int (void)') has unspecified behavior
// CHECK-NEXT: {{.*}}.c:51:1: error: _Atomic cannot be applied to function type 'Fn' (aka 'int (void)') {{$}}
// CHECK-NEXT: {{.*}}.c:53:1: error: _Atomic cannot be applied to array type 'int[3]' {{$}}
// CHECK-NEXT: {{.*}}.c:54:1: error: _Atomic cannot be applied to array type 'Arr' (aka 'int[3]') {{$}}
// CHECK-NEXT: {{.*}}.c:55:13: error: _Atomic cannot be applied to array type 'int[3]' {{$}}
// CHECK-NEXT: {{.*}}.c:55:32: error: _Atomic cannot be applied to array type 'Arr' (aka 'int[3]') {{$}}
// CHECK-NEXT: {{.*}}.c:57:9: error: _Atomic cannot be applied to array type 'Arr' (aka 'int[3]') {{$}}
// CHECK-NEXT: {{.*}}.c:57:32: error: _Atomic cannot be applied to array type 'Arr' (aka 'int[3]') {{$}}
// CHECK-NEXT: {{.*}}.c:58:1: error: _Atomic cannot be applied to array type 'int[3]' {{$}}
// CHECK-NEXT: {{.*}}.c:59:9: error: _Atomic cannot be applied to array type 'Arr' (aka 'int[3]') {{$}}
// CHECK-NEXT: {{.*}}.c:59:45: error: _Atomic cannot be applied to array type 'Arr' (aka 'int[3]') {{$}}
// CHECK-NEXT: {{.*}}.c:60:18: error: _Atomic cannot be applied to array type 'int[3]' {{$}}
// CHECK-NEXT: {{.*}}.c:60:44: error: _Atomic cannot be applied to array type 'Arr' (aka 'int[3]') {{$}}
// CHECK-NEXT: {{.*}}.c:60:66: error: _Atomic cannot be applied to array type 'int[3]' {{$}}
// CHECK-NEXT: {{.*}}.c:61:1: error: _Atomic cannot be applied to array type 'int[3]' {{$}}
// CHECK-NEXT: {{.*}}.c:61:34: error: _Atomic cannot be applied to array type 'Arr' (aka 'int[3]') {{$}}
// CHECK-NEXT: {{.*}}.c:61:63: error: _Atomic cannot be applied to array type 'int[3]' {{$}}
// CHECK-NEXT: {{.*}}.c:62:12: error: _Atomic cannot be applied to array type 'int[3]' {{$}}
// CHECK-NEXT: {{.*}}.c:62:53: error: _Atomic cannot be applied to array type 'int[3]' {{$}}
// CHECK-NEXT: {{.*}}.c:63:9: error: _Atomic cannot be applied to array type 'int[3]' {{$}}
// CHECK-NEXT: {{.*}}.c:63:26: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:64:11: error: _Atomic cannot be applied to array type 'int[3]' {{$}}
// CHECK-NEXT: {{.*}}.c:64:46: error: _Atomic cannot be applied to array type 'Arr' (aka 'int[3]') {{$}}
// CHECK-NEXT: {{.*}}.c:66:25: error: bit-field 'b' has non-integral type '_Atomic(int)'
// CHECK-NEXT: {{.*}}.c:67:13: error: anonymous bit-field has non-integral type '_Atomic(int)'
// CHECK-NEXT: {{.*}}.c:68:13: error: anonymous bit-field has non-integral type '_Atomic(int)'
// CHECK-NEXT: {{.*}}.c:69:27: error: bit-field 'b' has non-integral type '_Atomic(_Bool)'
// CHECK-NEXT: {{.*}}.c:70:16: error: bit-field 'b' has non-integral type 'AI' (aka '_Atomic(int)')
// CHECK-NEXT: {{.*}}.c:71:25: error: bit-field 'b' has non-integral type '_Atomic(int)'
// CHECK-NEXT: {{.*}}.c:72:27: error: bit-field 'b' has non-integral type '_Atomic(float)'
// CHECK-NEXT: {{.*}}.c:73:31: error: bit-field 'b' has non-integral type 'const _Atomic(int)'
// CHECK-NEXT: {{.*}}.c:74:28: error: bit-field 'b' has non-integral type '_Atomic(enum E)'
// CHECK-NEXT: {{.*}}.c:75:14: error: _Atomic cannot be applied to array type 'int[3]' {{$}}
// CHECK-NEXT: {{.*}}.c:77:5: error: restrict requires a pointer or reference ('_Atomic(int *)' is invalid)
// CHECK-NEXT: {{.*}}.c:78:5: error: restrict requires a pointer or reference ('_Atomic(int *)' is invalid)
// CHECK-NEXT: {{.*}}.c:79:16: error: restrict requires a pointer or reference ('_Atomic(int *)' is invalid)
// CHECK-NEXT: {{.*}}.c:80:1: error: restrict requires a pointer or reference ('_Atomic(int *)' is invalid)
// CHECK-NEXT: {{.*}}.c:81:14: error: restrict requires a pointer or reference ('_Atomic(int)' is invalid)
// CHECK-NEXT: {{.*}}.c:82:22: error: restrict requires a pointer or reference ('_Atomic(int)' is invalid)
// CHECK-NEXT: {{.*}}.c:83:1: error: restrict requires a pointer or reference ('AP' (aka '_Atomic(int *)') is invalid)
// CHECK-NEXT: {{.*}}.c:84:4: error: restrict requires a pointer or reference ('AP' (aka '_Atomic(int *)') is invalid)
// CHECK-NEXT: {{.*}}.c:85:21: error: restrict requires a pointer or reference ('_Atomic(IP)' is invalid)
// CHECK-NEXT: {{.*}}.c:86:21: error: restrict requires a pointer or reference ('_Atomic(IP)' is invalid)
// CHECK-NEXT: {{.*}}.c:87:21: error: restrict requires a pointer or reference ('_Atomic(FP)' is invalid)
// CHECK-NEXT: {{.*}}.c:88:6: error: restrict requires a pointer or reference ('_Atomic(int (*)(void))' is invalid)
// CHECK-NEXT: {{.*}}.c:89:12: error: restrict requires a pointer or reference ('_Atomic(int *)' is invalid)
// CHECK-NEXT: {{.*}}.c:90:34: error: restrict requires a pointer or reference ('_Atomic(int)' is invalid)
// CHECK-NEXT: {{.*}}.c:91:14: error: restrict requires a pointer or reference ('_Atomic(int (*)(void))' is invalid)
// CHECK-NEXT: {{.*}}.c:92:31: error: restrict requires a pointer or reference ('_Atomic(int)' is invalid)
// CHECK-NEXT: {{.*}}.c:93:38: error: restrict requires a pointer or reference ('_Atomic(int)' is invalid)
// CHECK-NEXT: {{.*}}.c:94:22: error: restrict requires a pointer or reference ('_Atomic(int *)' is invalid)
// CHECK-NEXT: {{.*}}.c:96:12: error: restrict requires a pointer or reference ('_Atomic(int *)' is invalid)
// CHECK-NEXT: {{.*}}.c:98:35: error: redeclaration of 'g1' with a different type: 'int' vs '_Atomic(int)'
// CHECK-NEXT: {{.*}}.c:98:20: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:100:37: error: redeclaration of 'g3' with a different type: 'int *' vs '_Atomic(int) *'
// CHECK-NEXT: {{.*}}.c:100:21: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:101:72: error: redeclaration of 'g4' with a different type: '_Atomic(int)' vs 'const _Atomic(int)'
// CHECK-NEXT: {{.*}}.c:101:49: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:102:71: error: redeclaration of 'g5' with a different type: '_Atomic(int)[4]' vs '_Atomic(int)[3]'
// CHECK-NEXT: {{.*}}.c:102:45: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:103:89: error: redeclaration of 'g6' with a different type: '_Atomic(int (*)[4])' vs '_Atomic(int (*)[3])'
// CHECK-NEXT: {{.*}}.c:103:58: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:104:28: error: conflicting types for 'g7'
// CHECK-NEXT: {{.*}}.c:104:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:106:27: error: conflicting types for 'g9'
// CHECK-NEXT: {{.*}}.c:106:13: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:108:54: error: typedef redefinition with different types ('int' vs 'AI' (aka '_Atomic(int)'))
// CHECK-NEXT: {{.*}}.c:108:37: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:109:46: error: redeclaration of 'g12' with a different type: 'struct S' vs '_Atomic(struct S)'
// CHECK-NEXT: {{.*}}.c:109:25: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:110:83: error: redeclaration of 'g13' with a different type: '_Atomic(int *)' vs '_Atomic(AI *)'
// CHECK-NEXT: {{.*}}.c:110:56: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:112:9: error: 'main' must return 'int'
// CHECK-NEXT: {{.*}}.c:112:13: error: first parameter of 'main' (argument count) must be of type 'int'
// CHECK-NEXT: {{.*}}.c:115:21: error: variably modified type declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:116:15: error: variably modified type declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:117:21: error: variably modified type declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:118:13: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:119:13: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:120:21: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:121:21: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:122:22: error: variably modified type declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:123:15: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:124:29: error: variably modified type declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:125:21: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:126:33: error: fields must have a constant size: 'variable length array in structure' extension will never be supported
// CHECK-NEXT: {{.*}}.c:126:48: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:126:74: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:127:21: error: function declaration cannot have variably modified type
// CHECK-NEXT: {{.*}}.c:130:31: error: type '_Atomic(int (*)[n])' in generic association is a variably modified type
// CHECK-NEXT: {{.*}}.c:131:31: error: type '_Atomic(int (*)[m])' in generic association is a variably modified type
// CHECK-NEXT: {{.*}}.c:132:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:134:1: error: requested alignment is less than minimum alignment of 4 for type '_Atomic(int)'
// CHECK-NEXT: {{.*}}.c:134:29: error: requested alignment is less than minimum alignment of 4 for type '_Atomic(struct S)'
// CHECK-NEXT: {{.*}}.c:135:13: error: requested alignment is less than minimum alignment of 4 for type '_Atomic(int)'
// CHECK-NEXT: {{.*}}.c:136:39: error: mode attribute only supported for integer and floating-point types
// CHECK-NEXT: {{.*}}.c:137:31: error: mode attribute only supported for integer and floating-point types
// CHECK-NEXT: {{.*}}.c:138:42: warning: 'noreturn' only applies to function types; type here is '_Atomic(void (*)(int))'
// CHECK-NEXT: {{.*}}.c:143:13: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:144:19: error: non-integral type '_Atomic(int)' is an invalid underlying type
// CHECK-NEXT: {{.*}}.c:144:42: error: non-integral type 'AI' (aka '_Atomic(int)') is an invalid underlying type
// CHECK-NEXT: {{.*}}.c:146:31: warning: 'packed' attribute ignored
// CHECK-NEXT: {{.*}}.c:146:13: error: redefinition of 'a1' with a different type: '_Atomic(int)' vs '_Atomic(Fn *)'
// CHECK-NEXT: {{.*}}.c:20:15: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:147:39: warning: 'packed' attribute ignored
// CHECK-NEXT: {{.*}}.c:147:21: error: redefinition of 'a2' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:20:30: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:148:38: warning: 'packed' attribute ignored
// CHECK-NEXT: {{.*}}.c:148:20: error: redefinition of 'a3' with a different type: '_Atomic(struct Rs)' vs 'const _Atomic(int)'
// CHECK-NEXT: {{.*}}.c:20:45: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:153:42: error: mode attribute only supported for integer and floating-point types
// CHECK-NEXT: {{.*}}.c:154:20: error: mode attribute only supported for integer and floating-point types
// CHECK-NEXT: {{.*}}.c:154:39: error: redefinition of 'a4' with a different type: 'unsigned long' vs 'volatile _Atomic(int)'
// CHECK-NEXT: {{.*}}.c:20:60: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:155:32: error: mode attribute only supported for integer and floating-point types
// CHECK-NEXT: {{.*}}.c:155:14: error: redefinition of 'a5' with a different type: 'unsigned long' vs 'AI' (aka '_Atomic(int)')
// CHECK-NEXT: {{.*}}.c:20:75: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:156:54: error: redefinition of 'a7' with a different type: '_Atomic(DI)' vs 'CAI' (aka 'const _Atomic(int)')
// CHECK-NEXT: {{.*}}.c:21:13: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:156:73: error: static assertion failed due to requirement 'sizeof (a7) == 8': {{$}}
// CHECK-NEXT: {{.*}}.c:156:84: note: expression evaluates to '4 == 8'
// CHECK-NEXT: {{.*}}.c:157:43: warning: 'noreturn' only applies to function types; type here is '_Atomic(void (*)(void))'
// CHECK-NEXT: {{.*}}.c:157:25: error: redefinition of 'a8' with a different type: '_Atomic(void (*)(void))' vs '_Atomic(int) *restrict'
// CHECK-NEXT: {{.*}}.c:21:40: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:158:37: warning: size of field 'b' (64 bits) does not match the size of the first field in transparent union; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:158:29: note: size of first field is 32 bits
// CHECK-NEXT: {{.*}}.c:159:60: warning: 'transparent_union' attribute only applies to unions
// CHECK-NEXT: {{.*}}.c:161:1: error: requested alignment is less than minimum alignment of 4 for type '_Atomic(int)'
// CHECK-NEXT: {{.*}}.c:162:1: error: requested alignment is less than minimum alignment of 4 for type '_Atomic(int)'
// CHECK-NEXT: {{.*}}.c:163:1: error: requested alignment is less than minimum alignment of 8 for type '_Atomic(struct (unnamed struct at {{.*}}:163:21))'
// CHECK-NEXT: {{.*}}.c:164:13: error: requested alignment is less than minimum alignment of 8 for type '_Atomic(struct (unnamed struct at {{.*}}:164:33))'
// CHECK-NEXT: {{.*}}.c:165:1: error: requested alignment is less than minimum alignment of 4 for type '_Atomic(int)[2]'
// CHECK-NEXT: {{.*}}.c:170:8: error: size of array element of type 'T16' (aka '_Atomic(int)') (4 bytes) isn't a multiple of its alignment (16 bytes)
// CHECK-NEXT: {{.*}}.c:171:64: error: redefinition of 'c2' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:46:13: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:174:13: error: redefinition of 'c5' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:49:12: note: previous definition is here
// CHECK-NEXT: status 1
// CHECK-NEXT: == --target=x86_64-linux-gnu -DC11
// CHECK-NEXT: {{.*}}.c:179:30: warning: tentative definition of variable with internal linkage has incomplete non-array type '_Atomic(struct Later)'
// CHECK-NEXT: {{.*}}.c:178:16: note: forward declaration of 'struct Later'
// CHECK-NEXT: {{.*}}.c:180:14: error: variable has incomplete type '_Atomic(void)'
// CHECK-NEXT: {{.*}}.c:181:15: error: variable has incomplete type '_Atomic(void)'
// CHECK-NEXT: {{.*}}.c:182:33: error: field has incomplete type '_Atomic(struct Later)'
// CHECK-NEXT: {{.*}}.c:178:16: note: forward declaration of 'struct Later'
// CHECK-NEXT: {{.*}}.c:183:31: error: field has incomplete type '_Atomic(struct T2)'
// CHECK-NEXT: {{.*}}.c:183:8: note: definition of 'struct T2' is not complete until the closing '}'
// CHECK-NEXT: {{.*}}.c:184:25: error: array has incomplete element type '_Atomic(struct Later)'
// CHECK-NEXT: {{.*}}.c:178:16: note: forward declaration of 'struct Later'
// CHECK-NEXT: {{.*}}.c:185:10: error: invalid application of 'sizeof' to an incomplete type '_Atomic(struct Later)'
// CHECK-NEXT: {{.*}}.c:178:16: note: forward declaration of 'struct Later'
// CHECK-NEXT: {{.*}}.c:186:10: error: invalid application of 'alignof' to an incomplete type '_Atomic(struct Later)'
// CHECK-NEXT: {{.*}}.c:178:16: note: forward declaration of 'struct Later'
// CHECK-NEXT: {{.*}}.c:187:30: error: variable has incomplete type '_Atomic(struct Later)'
// CHECK-NEXT: {{.*}}.c:178:16: note: forward declaration of 'struct Later'
// CHECK-NEXT: {{.*}}.c:188:22: error: incomplete result type '_Atomic(struct Later)' in function definition
// CHECK-NEXT: {{.*}}.c:178:16: note: forward declaration of 'struct Later'
// CHECK-NEXT: {{.*}}.c:189:16: warning: function cannot return qualified void type '_Atomic(void)'
// CHECK-NEXT: {{.*}}.c:190:8: error: 'void' as parameter must not have type qualifiers
// CHECK-NEXT: {{.*}}.c:191:23: error: argument may not have 'void' type
// CHECK-NEXT: {{.*}}.c:192:27: error: 'void' must be the first and only parameter if specified
// CHECK-NEXT: {{.*}}.c:193:19: error: 'void' must be the first and only parameter if specified
// CHECK-NEXT: {{.*}}.c:195:34: error: field has incomplete type '_Atomic(struct Later)'
// CHECK-NEXT: {{.*}}.c:178:16: note: forward declaration of 'struct Later'
// CHECK-NEXT: {{.*}}.c:197:31: error: conflicting types for 'g4'
// CHECK-NEXT: {{.*}}.c:197:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:198:39: error: conflicting types for 'g5'
// CHECK-NEXT: {{.*}}.c:198:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:201:6: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration
// CHECK-NEXT: {{.*}}.c:201:17: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:201:17: error: conflicting types for 'h1'
// CHECK-NEXT: {{.*}}.c:201:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:202:6: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration
// CHECK-NEXT: {{.*}}.c:202:17: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:202:17: error: conflicting types for 'h2'
// CHECK-NEXT: {{.*}}.c:202:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:203:30: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration
// CHECK-NEXT: {{.*}}.c:203:6: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:203:30: error: conflicting types for 'h3'
// CHECK-NEXT: {{.*}}.c:203:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:204:6: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration
// CHECK-NEXT: {{.*}}.c:204:17: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:205:6: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration
// CHECK-NEXT: {{.*}}.c:205:17: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:205:17: error: conflicting types for 'h5'
// CHECK-NEXT: {{.*}}.c:205:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:207:30: error: variable length array must be bound in function definition
// CHECK-NEXT: {{.*}}.c:208:31: error: variable length array must be bound in function definition
// CHECK-NEXT: {{.*}}.c:178:22: error: tentative definition has type '_Atomic(struct Later)' that is never completed
// CHECK-NEXT: {{.*}}.c:178:16: note: forward declaration of 'struct Later'
// CHECK-NEXT: {{.*}}.c:179:30: error: tentative definition has type '_Atomic(struct Later)' that is never completed
// CHECK-NEXT: {{.*}}.c:178:16: note: forward declaration of 'struct Later'
// CHECK-NEXT: {{.*}}.c:194:19: error: tentative definition has type '_Atomic(enum Nope)' that is never completed
// CHECK-NEXT: {{.*}}.c:194:14: note: forward declaration of 'enum Nope'
// CHECK-NEXT: status 1
// CHECK-NEXT: == --target=arm64-apple-macos -DBLOCKS
// CHECK-NEXT: {{.*}}.c:212:6: error: restrict requires a pointer or reference ('_Atomic(int (^)(void))' is invalid)
// CHECK-NEXT: {{.*}}.c:213:24: error: restrict requires a pointer or reference ('_Atomic(int (^)(void))' is invalid)
// CHECK-NEXT: {{.*}}.c:214:80: error: redeclaration of 'k8' with a different type: 'int (^)(void)' vs '_Atomic(int (^)(void))'
// CHECK-NEXT: {{.*}}.c:214:56: note: previous declaration is here
// CHECK-NEXT: status 1
