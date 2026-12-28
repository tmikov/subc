// RUN: { %subc -fsyntax-only --target=x86_64-linux-gnu -pedantic -Xsubc-dump-decls %s 2>&1 && echo ACCEPTED; e() { %subc -fsyntax-only --target=x86_64-linux-gnu -ferror-limit=0 -DERRORS %s 2>&1; echo "status $?"; }; e | grep -E '^[^ ]+:[0-9]+:[0-9]+: |^status'; } | %filecheck %s

// `_Atomic` as a qualifier and as the type specifier `_Atomic ( type-name )`, wherever C11 allows
// them: the types they give; then, with -DERRORS, the combinations with other specifiers, what the
// parentheses may hold and Clang's recovery after what they may not, declarations without a type
// specifier or a declarator.
// clang-format off
typedef int T;
// No diagnostic: the qualifier before, among and after the specifiers, and after a `*`; the
// specifier; both; in members, parameters, brackets and type names.
_Atomic int a1; int _Atomic a2; int *_Atomic a3; int *_Atomic const volatile a4;
_Atomic const int a5; const _Atomic int a6; static _Atomic int a7; _Atomic static int a8;
typedef _Atomic int T1; _Atomic typedef int T2; extern _Atomic int a9; T _Atomic a10;
_Atomic(int) a11; _Atomic (int) a12; const _Atomic(int) a13; _Atomic(int) typedef T3; T3 a14;
void f1(int a[_Atomic 3], int b[_Atomic], int c[static _Atomic 3], int d[_Atomic static 3]);
void f2(int *a[_Atomic const 3], int b[const _Atomic *], int *_Atomic *c);
struct S1 { _Atomic int x; int _Atomic y; int *_Atomic z; _Atomic(int) w; };
int s1 = sizeof(_Atomic int) + sizeof(int _Atomic) + sizeof(int *_Atomic) + sizeof(_Atomic(int));
int s2 = sizeof(_Atomic (int) *) + sizeof(_Atomic(int)[3]) + _Alignof(_Atomic(int (*)(int)));
_Atomic __typeof__(int) b1; _Atomic(__typeof__(1)) b2; __typeof__(_Atomic int) b3;
_Atomic(unsigned long int) b4; long _Atomic int b5; unsigned _Atomic b6; _Complex _Atomic double b7;
_Alignas(8) _Atomic(int) b8; _Atomic _Alignas(16) int b9;
int *_Atomic (b10); int *_Atomic(b11);
_Atomic int f3(void) { return 0; }
_Atomic(int) c1, *c2, c3[3], f4(void); _Atomic int d1, *d2, d3[3], f5(void);
__extension__ _Atomic int d4; __extension__ _Atomic(int) d5; _Atomic _Thread_local int d6;
_Atomic(int) __attribute__((aligned(16))) d7; _Atomic __attribute__((aligned(16))) int d8;
int *_Atomic __attribute__((aligned(16))) d9;
_Atomic _Atomic(int) e1; _Atomic T3 e2; T3 _Atomic e3;
_Atomic(_Atomic(int) *) e4; _Atomic(struct { _Atomic int a; }) e5; _Atomic(int *const *) e6;
_Atomic(int (*)(_Atomic int)) e7; _Atomic(int (*)(int[_Atomic 3])) e8;
_Atomic(__typeof__((const int)1)) e9; _Atomic(int(*(*)(void))[3]) e10;
#ifdef ERRORS
// A duplicate, in one list only.
_Atomic _Atomic int g1;
_Atomic int _Atomic g2;
int *_Atomic _Atomic g3;
void f6(int a[_Atomic _Atomic 3]);
_Atomic _Atomic(int) _Atomic g4;
// The specifier beside another type specifier.
_Atomic(int) unsigned h1;
unsigned _Atomic(int) h2;
_Atomic(int) signed h3;
_Atomic(int) int h4;
_Atomic(int) _Atomic(long) h5;
_Atomic(int) struct S2 { int a; } h6;
int _Atomic(int) h7;
int f7(int _Atomic (int));
int _Atomic (T) h8;
int h9 = sizeof(int _Atomic (void));
long _Atomic(int) i1;
_Atomic(int) long i2;
long long _Atomic(int) i3;
_Atomic short _Atomic(int) i4;
_Atomic(double) _Complex i5;
_Complex _Atomic(double) i6;
struct S3 { int a; } _Atomic(int) i7;
T _Atomic(int) i8;
_Atomic(int) enum E1 { A1 } i9;
_Atomic(int) __typeof__(1) i10;
__typeof__(1) _Atomic(int) i11;
_Atomic(int) T;
// What the type name in the parentheses cannot have.
_Atomic(static int) j1;
_Atomic(typedef int) j2;
_Atomic(_Alignas(8) int) j3;
_Atomic(int __attribute__((aligned(16)))) j4;
// No type in the parentheses: no type specifier.
_Atomic (k1);
const _Atomic (k2);
int _Atomic (k3);
struct S4 { int _Atomic (k4); };
int k5;
_Atomic (k5) k6;
_Atomic (*k7);
int _Atomic (*k8);
int _Atomic (*k9)(void);
_Atomic ();
_Atomic () l1;
_Atomic (1) l2;
_Atomic(_Atomic) l3;
_Atomic(const) l4;
_Atomic(static) l5;
_Atomic(inline) l6;
_Atomic( l7;
_Atomic(foo) l8, l9;
const _Atomic(foo) *l10;
struct S5 { _Atomic (k5); };
struct S6 { _Atomic(foo) x; _Atomic(foo) *y, z; _Atomic(foo) : 3; int w; };
int f8(_Atomic (k5));
int f9(int _Atomic (k5));
int f10(_Atomic ());
int f11(_Atomic(foo) x, int y);
int l11 = sizeof(_Atomic(foo));
int l12 = sizeof(_Atomic());
int l13 = sizeof(int _Atomic (*));
_Atomic(int[-1]) l14;
// Something after the type name: the type is kept if the `)` is found before the `;`.
_Atomic(int x);
_Atomic(int x) m1; extern _Atomic(int) m1;
_Atomic(int, long) m2; extern _Atomic(int) m2;
_Atomic(int x;
_Atomic(int;
struct S7 { _Atomic(int x; int y; };
int m3 = sizeof(_Atomic(int);
int f12(_Atomic(int x), int y); int f12(_Atomic(int), int);
// Without a type specifier, without a declarator.
_Atomic n1;
_Atomic n2(void) { return 0; }
_Atomic auto n3;
_Atomic _Complex n4;
int f13(_Atomic);
int f14(_Atomic(int), _Atomic);
int f15(_Atomic x);
struct S8 { _Atomic x; };
int n5 = sizeof(_Atomic);
_Atomic;
_Atomic int;
_Atomic(int);
_Atomic(int[3]);
_Atomic(struct S9);
_Atomic(struct S10 { int a; }) const;
_Atomic T;
static _Atomic int;
struct S11 { _Atomic; int _Atomic; _Atomic(int); _Atomic T; int y; };
_Atomic struct S12;
_Atomic struct S12 { int a; };
const volatile _Atomic struct S12;
_Atomic enum E2 { A2 };
struct _Atomic S13 { int a; };
typedef _Atomic(int);
typedef _Atomic int;
// Where neither form can be.
_Atomic[3] o1;
int o2 _Atomic;
int f16(void) _Atomic;
int *_Atomic (int);
_Atomic(int) o3 o4;
int o5 = sizeof _Atomic(int);
int o6 = _Atomic(int);
int o7 = _Atomic;
_Atomic 3;
int (_Atomic o8);
int o9[_Atomic 3];
int o10[_Atomic _Atomic 3];
void f17(int a[3][_Atomic 3]);
void f18(int (*a)[_Atomic 3]);
void f19(int a[_Atomic static]);
#endif
// CHECK: typedef T 'int' none 8:13 size=4 align=4
// CHECK-NEXT: var a1 '_Atomic(int)' external tentative 11:13 size=4 align=4
// CHECK-NEXT: var a2 '_Atomic(int)' external tentative 11:29 size=4 align=4
// CHECK-NEXT: var a3 '_Atomic(int *)' external tentative 11:46 size=8 align=8
// CHECK-NEXT: var a4 'const volatile _Atomic(int *)' external tentative 11:78 size=8 align=8
// CHECK-NEXT: var a5 'const _Atomic(int)' external tentative 12:19 size=4 align=4
// CHECK-NEXT: var a6 'const _Atomic(int)' external tentative 12:41 size=4 align=4
// CHECK-NEXT: var a7 '_Atomic(int)' static internal tentative 12:64 size=4 align=4
// CHECK-NEXT: var a8 '_Atomic(int)' static internal tentative 12:87 size=4 align=4
// CHECK-NEXT: typedef T1 '_Atomic(int)' none 13:21 size=4 align=4
// CHECK-NEXT: typedef T2 '_Atomic(int)' none 13:45 size=4 align=4
// CHECK-NEXT: var a9 '_Atomic(int)' extern external 13:68 size=4 align=4
// CHECK-NEXT: var a10 '_Atomic(T)' external tentative 13:82 size=4 align=4
// CHECK-NEXT: var a11 '_Atomic(int)' external tentative 14:14 size=4 align=4
// CHECK-NEXT: var a12 '_Atomic(int)' external tentative 14:33 size=4 align=4
// CHECK-NEXT: var a13 'const _Atomic(int)' external tentative 14:57 size=4 align=4
// CHECK-NEXT: typedef T3 '_Atomic(int)' none 14:83 size=4 align=4
// CHECK-NEXT: var a14 'T3' (aka '_Atomic(int)') external tentative 14:90 size=4 align=4
// CHECK-NEXT: function f1 'void (_Atomic(int *), _Atomic(int *), _Atomic(int *), _Atomic(int *))' external 15:6
// CHECK-NEXT:   param a '_Atomic(int *)'
// CHECK-NEXT:   param b '_Atomic(int *)'
// CHECK-NEXT:   param c '_Atomic(int *)'
// CHECK-NEXT:   param d '_Atomic(int *)'
// CHECK-NEXT: function f2 'void (const _Atomic(int **), const _Atomic(int *), _Atomic(int *) *)' external 16:6
// CHECK-NEXT:   param a 'const _Atomic(int **)'
// CHECK-NEXT:   param b 'const _Atomic(int *)'
// CHECK-NEXT:   param c '_Atomic(int *) *'
// CHECK-NEXT: struct S1 'struct S1' none definition 17:8 size=24 align=8
// CHECK-NEXT:   member x '_Atomic(int)' offset=0
// CHECK-NEXT:   member y '_Atomic(int)' offset=4
// CHECK-NEXT:   member z '_Atomic(int *)' offset=8
// CHECK-NEXT:   member w '_Atomic(int)' offset=16
// CHECK-NEXT: var s1 'int' external definition 18:5 size=4 align=4
// CHECK-NEXT:   init sizeof(_Atomic(int)) + sizeof(_Atomic(int)) + sizeof(_Atomic(int *)) + sizeof(_Atomic(int))
// CHECK-NEXT: var s2 'int' external definition 19:5 size=4 align=4
// CHECK-NEXT:   init sizeof(_Atomic(int) *) + sizeof(_Atomic(int)[3]) + _Alignof(_Atomic(int (*)(int)))
// CHECK-NEXT: var b1 '_Atomic(typeof(int))' external tentative 20:25 size=4 align=4
// CHECK-NEXT: var b2 '_Atomic(typeof (1))' external tentative 20:52 size=4 align=4
// CHECK-NEXT: var b3 'typeof(_Atomic(int))' (aka '_Atomic(int)') external tentative 20:80 size=4 align=4
// CHECK-NEXT: var b4 '_Atomic(unsigned long)' external tentative 21:28 size=8 align=8
// CHECK-NEXT: var b5 '_Atomic(long)' external tentative 21:49 size=8 align=8
// CHECK-NEXT: var b6 '_Atomic(unsigned int)' external tentative 21:70 size=4 align=4
// CHECK-NEXT: var b7 '_Atomic(_Complex double)' external tentative 21:98 size=16 align=16
// CHECK-NEXT: var b8 '_Atomic(int)' external tentative aligned=8 22:26 size=4 align=8
// CHECK-NEXT: var b9 '_Atomic(int)' external tentative aligned=16 22:55 size=4 align=16
// CHECK-NEXT: var b10 '_Atomic(int *)' external tentative 23:15 size=8 align=8
// CHECK-NEXT: var b11 '_Atomic(int *)' external tentative 23:34 size=8 align=8
// CHECK-NEXT: function f3 '_Atomic(int) (void)' external definition 24:13
// CHECK-NEXT:   compound
// CHECK-NEXT:     return 0 'int' <NonAtomicToAtomic '_Atomic(int)'>
// CHECK-NEXT: var c1 '_Atomic(int)' external tentative 25:14 size=4 align=4
// CHECK-NEXT: var c2 '_Atomic(int) *' external tentative 25:19 size=8 align=8
// CHECK-NEXT: var c3 '_Atomic(int)[3]' external tentative 25:23 size=12 align=4
// CHECK-NEXT: function f4 '_Atomic(int) (void)' external 25:30
// CHECK-NEXT: var d1 '_Atomic(int)' external tentative 25:52 size=4 align=4
// CHECK-NEXT: var d2 '_Atomic(int) *' external tentative 25:57 size=8 align=8
// CHECK-NEXT: var d3 '_Atomic(int)[3]' external tentative 25:61 size=12 align=4
// CHECK-NEXT: function f5 '_Atomic(int) (void)' external 25:68
// CHECK-NEXT: var d4 '_Atomic(int)' external tentative 26:27 size=4 align=4
// CHECK-NEXT: var d5 '_Atomic(int)' external tentative 26:58 size=4 align=4
// CHECK-NEXT: var d6 '_Atomic(int)' external tentative 26:88 size=4 align=4
// CHECK-NEXT: var d7 '_Atomic(int)' external tentative aligned=16 27:43 size=4 align=16
// CHECK-NEXT: var d8 '_Atomic(int)' external tentative aligned=16 27:88 size=4 align=16
// CHECK-NEXT: var d9 '_Atomic(int *)' external tentative aligned=16 28:43 size=8 align=16
// CHECK-NEXT: var e1 '_Atomic(int)' external tentative 29:22 size=4 align=4
// CHECK-NEXT: var e2 'T3' (aka '_Atomic(int)') external tentative 29:37 size=4 align=4
// CHECK-NEXT: var e3 'T3' (aka '_Atomic(int)') external tentative 29:52 size=4 align=4
// CHECK-NEXT: var e4 '_Atomic(_Atomic(int) *)' external tentative 30:25 size=8 align=8
// CHECK-NEXT: struct (unnamed) 'struct (unnamed struct at {{.*}}:30:37)' none definition 30:37 size=4 align=4
// CHECK-NEXT:   member a '_Atomic(int)' offset=0
// CHECK-NEXT: var e5 '_Atomic(struct (unnamed struct at {{.*}}:30:37))' external tentative 30:64 size=4 align=4
// CHECK-NEXT: var e6 '_Atomic(int *const *)' external tentative 30:90 size=8 align=8
// CHECK-NEXT: var e7 '_Atomic(int (*)(_Atomic(int)))' external tentative 31:31 size=8 align=8
// CHECK-NEXT: var e8 '_Atomic(int (*)(_Atomic(int *)))' external tentative 31:68 size=8 align=8
// CHECK-NEXT: var e9 '_Atomic(typeof ((const int)1))' external tentative 32:35 size=4 align=4
// CHECK-NEXT: var e10 '_Atomic(int (*(*)(void))[3])' external tentative 32:67 size=8 align=8
// CHECK-NEXT: ACCEPTED
// CHECK-NEXT: {{.*}}.c:35:9: warning: duplicate '_Atomic' declaration specifier
// CHECK-NEXT: {{.*}}.c:36:13: warning: duplicate '_Atomic' declaration specifier
// CHECK-NEXT: {{.*}}.c:37:14: warning: duplicate '_Atomic' declaration specifier
// CHECK-NEXT: {{.*}}.c:38:23: warning: duplicate '_Atomic' declaration specifier
// CHECK-NEXT: {{.*}}.c:39:22: warning: duplicate '_Atomic' declaration specifier
// CHECK-NEXT: {{.*}}.c:41:14: error: '_Atomic' cannot be signed or unsigned
// CHECK-NEXT: {{.*}}.c:42:1: error: '_Atomic' cannot be signed or unsigned
// CHECK-NEXT: {{.*}}.c:43:14: error: '_Atomic' cannot be signed or unsigned
// CHECK-NEXT: {{.*}}.c:44:14: error: cannot combine with previous '_Atomic' declaration specifier
// CHECK-NEXT: {{.*}}.c:45:14: error: cannot combine with previous '_Atomic' declaration specifier
// CHECK-NEXT: {{.*}}.c:46:14: error: cannot combine with previous '_Atomic' declaration specifier
// CHECK-NEXT: {{.*}}.c:47:5: error: cannot combine with previous 'int' declaration specifier
// CHECK-NEXT: {{.*}}.c:48:12: error: cannot combine with previous 'int' declaration specifier
// CHECK-NEXT: {{.*}}.c:49:5: error: cannot combine with previous 'int' declaration specifier
// CHECK-NEXT: {{.*}}.c:50:21: error: cannot combine with previous 'int' declaration specifier
// CHECK-NEXT: {{.*}}.c:51:1: error: 'long _Atomic' is invalid
// CHECK-NEXT: {{.*}}.c:52:14: error: 'long _Atomic' is invalid
// CHECK-NEXT: {{.*}}.c:53:1: error: 'long long _Atomic' is invalid
// CHECK-NEXT: {{.*}}.c:54:9: error: 'short _Atomic' is invalid
// CHECK-NEXT: {{.*}}.c:55:17: error: '_Complex _Atomic' is invalid
// CHECK-NEXT: {{.*}}.c:56:1: error: '_Complex _Atomic' is invalid
// CHECK-NEXT: {{.*}}.c:57:22: error: cannot combine with previous 'struct' declaration specifier
// CHECK-NEXT: {{.*}}.c:58:3: error: cannot combine with previous 'type-name' declaration specifier
// CHECK-NEXT: {{.*}}.c:59:14: error: cannot combine with previous '_Atomic' declaration specifier
// CHECK-NEXT: {{.*}}.c:60:14: error: cannot combine with previous '_Atomic' declaration specifier
// CHECK-NEXT: {{.*}}.c:61:15: error: cannot combine with previous 'typeof' declaration specifier
// CHECK-NEXT: {{.*}}.c:62:14: error: redefinition of 'T' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:8:13: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:64:9: error: type name does not allow storage class to be specified
// CHECK-NEXT: {{.*}}.c:65:9: error: type name does not allow storage class to be specified
// CHECK-NEXT: {{.*}}.c:66:9: warning: '_Alignas' attribute ignored when parsing type
// CHECK-NEXT: {{.*}}.c:67:28: warning: 'aligned' attribute ignored when parsing type
// CHECK-NEXT: {{.*}}.c:69:10: error: unknown type name 'k1'
// CHECK-NEXT: {{.*}}.c:69:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:70:16: error: unknown type name 'k2'
// CHECK-NEXT: {{.*}}.c:70:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:71:14: error: unknown type name 'k3'
// CHECK-NEXT: {{.*}}.c:71:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:72:26: error: unknown type name 'k4'
// CHECK-NEXT: {{.*}}.c:72:13: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:74:10: error: unknown type name 'k5'
// CHECK-NEXT: {{.*}}.c:74:14: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:75:10: error: expected a type
// CHECK-NEXT: {{.*}}.c:75:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:76:14: error: expected a type
// CHECK-NEXT: {{.*}}.c:76:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:77:14: error: expected a type
// CHECK-NEXT: {{.*}}.c:77:19: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:77:19: error: expected ')'
// CHECK-NEXT: {{.*}}.c:77:18: note: to match this '('
// CHECK-NEXT: {{.*}}.c:78:10: error: expected a type
// CHECK-NEXT: {{.*}}.c:78:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:79:10: error: expected a type
// CHECK-NEXT: {{.*}}.c:79:12: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:80:10: error: expected a type
// CHECK-NEXT: {{.*}}.c:80:13: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:81:16: error: expected a type
// CHECK-NEXT: {{.*}}.c:81:18: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:82:14: error: expected a type
// CHECK-NEXT: {{.*}}.c:82:16: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:83:15: error: expected a type
// CHECK-NEXT: {{.*}}.c:83:9: error: type name does not allow storage class to be specified
// CHECK-NEXT: {{.*}}.c:83:17: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:84:15: error: expected a type
// CHECK-NEXT: {{.*}}.c:84:9: error: type name does not allow function specifier to be specified
// CHECK-NEXT: {{.*}}.c:84:17: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:85:10: error: unknown type name 'l7'
// CHECK-NEXT: {{.*}}.c:85:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:86:9: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:86:14: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:86:18: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:87:15: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:87:21: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:88:22: error: unknown type name 'k5'
// CHECK-NEXT: {{.*}}.c:88:25: error: type name requires a specifier or qualifier
// CHECK-NEXT: {{.*}}.c:89:21: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:89:26: error: type name requires a specifier or qualifier
// CHECK-NEXT: {{.*}}.c:89:37: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:89:42: error: type name requires a specifier or qualifier
// CHECK-NEXT: {{.*}}.c:89:57: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:89:62: error: type name requires a specifier or qualifier
// CHECK-NEXT: {{.*}}.c:90:17: error: unknown type name 'k5'
// CHECK-NEXT: {{.*}}.c:90:8: error: expected parameter declarator
// CHECK-NEXT: {{.*}}.c:91:21: error: unknown type name 'k5'
// CHECK-NEXT: {{.*}}.c:92:18: error: expected a type
// CHECK-NEXT: {{.*}}.c:92:9: error: expected parameter declarator
// CHECK-NEXT: {{.*}}.c:93:17: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:93:22: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:94:26: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:94:30: error: type name requires a specifier or qualifier
// CHECK-NEXT: {{.*}}.c:95:26: error: expected a type
// CHECK-NEXT: {{.*}}.c:95:27: error: type name requires a specifier or qualifier
// CHECK-NEXT: {{.*}}.c:96:31: error: expected a type
// CHECK-NEXT: {{.*}}.c:97:13: error: array size is negative
// CHECK-NEXT: {{.*}}.c:97:18: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:99:13: error: expected ')'
// CHECK-NEXT: {{.*}}.c:99:8: note: to match this '('
// CHECK-NEXT: {{.*}}.c:99:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:100:13: error: expected ')'
// CHECK-NEXT: {{.*}}.c:100:8: note: to match this '('
// CHECK-NEXT: {{.*}}.c:101:12: error: expected ')'
// CHECK-NEXT: {{.*}}.c:101:8: note: to match this '('
// CHECK-NEXT: {{.*}}.c:102:13: error: expected ')'
// CHECK-NEXT: {{.*}}.c:102:8: note: to match this '('
// CHECK-NEXT: {{.*}}.c:102:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:103:12: error: expected ')'
// CHECK-NEXT: {{.*}}.c:103:8: note: to match this '('
// CHECK-NEXT: {{.*}}.c:103:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:104:25: error: expected ')'
// CHECK-NEXT: {{.*}}.c:104:20: note: to match this '('
// CHECK-NEXT: {{.*}}.c:104:26: error: type name requires a specifier or qualifier
// CHECK-NEXT: {{.*}}.c:105:29: error: expected ')'
// CHECK-NEXT: {{.*}}.c:105:16: note: to match this '('
// CHECK-NEXT: {{.*}}.c:106:21: error: expected ')'
// CHECK-NEXT: {{.*}}.c:106:16: note: to match this '('
// CHECK-NEXT: {{.*}}.c:108:9: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:109:9: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:110:14: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:110:14: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:111:9: warning: plain '_Complex' requires a type specifier; assuming '_Complex double'
// CHECK-NEXT: {{.*}}.c:112:16: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:113:30: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:114:17: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:115:21: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:116:24: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:117:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:118:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:119:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:120:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:121:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:122:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:123:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:124:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:125:14: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:125:23: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:125:36: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:125:50: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:126:1: warning: '_Atomic' ignored on this declaration
// CHECK-NEXT: {{.*}}.c:127:1: warning: '_Atomic' ignored on this declaration
// CHECK-NEXT: {{.*}}.c:128:1: warning: 'const' ignored on this declaration
// CHECK-NEXT: {{.*}}.c:128:1: warning: 'volatile' ignored on this declaration
// CHECK-NEXT: {{.*}}.c:128:16: warning: '_Atomic' ignored on this declaration
// CHECK-NEXT: {{.*}}.c:129:1: warning: '_Atomic' ignored on this declaration
// CHECK-NEXT: {{.*}}.c:130:1: error: declaration of anonymous struct must be a definition
// CHECK-NEXT: {{.*}}.c:130:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:131:1: warning: typedef requires a name
// CHECK-NEXT: {{.*}}.c:132:1: warning: typedef requires a name
// CHECK-NEXT: {{.*}}.c:132:9: warning: '_Atomic' ignored on this declaration
// CHECK-NEXT: {{.*}}.c:134:14: error: brackets are not allowed here; to declare an array, place the brackets after the identifier
// CHECK-NEXT: {{.*}}.c:134:12: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:135:7: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:135:8: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:136:14: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:136:15: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:137:15: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:137:15: error: expected ')'
// CHECK-NEXT: {{.*}}.c:137:14: note: to match this '('
// CHECK-NEXT: {{.*}}.c:138:16: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:139:16: error: expected parentheses around type name in sizeof expression
// CHECK-NEXT: {{.*}}.c:140:10: error: expected expression
// CHECK-NEXT: {{.*}}.c:141:10: error: expected expression
// CHECK-NEXT: {{.*}}.c:142:9: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:143:6: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:143:6: error: expected ')'
// CHECK-NEXT: {{.*}}.c:143:5: note: to match this '('
// CHECK-NEXT: {{.*}}.c:144:7: error: type qualifier used in array declarator outside of function prototype
// CHECK-NEXT: {{.*}}.c:145:17: warning: duplicate '_Atomic' declaration specifier
// CHECK-NEXT: {{.*}}.c:145:8: error: type qualifier used in array declarator outside of function prototype
// CHECK-NEXT: {{.*}}.c:146:18: error: type qualifier used in non-outermost array type derivation
// CHECK-NEXT: {{.*}}.c:147:18: error: type qualifier used in non-outermost array type derivation
// CHECK-NEXT: {{.*}}.c:148:24: error: 'static' may not be used without an array size
// CHECK-NEXT: status 1
