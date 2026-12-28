// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=aarch64-linux-gnu; echo END; } | %filecheck %s

// GNU attributes through the parser, with Clang 18's diagnostics: each position GCC allows
// (before, among and after the specifiers, after a `*`, in parentheses, after a declarator and
// before `=`, `,`, `;`, after a function declarator, on parameters, before a later declarator,
// several lists in a row), names Clang does not know (on the target), those it knows only in
// other languages, those subc rejects, the arguments of the ones subc acts on and where each
// applies, `mode`, the attributes of a function definition GCC does not allow, of type names
// and of empty declarations, the `_Alignas` and `aligned` values, `...` alone on an
// `overloadable` function, the positions and argument shapes of the macOS SDK and the Linux
// kernel headers, Clang's syntax errors with its recovery, the errors a skip of arguments can
// see (an operand missing, a stray closer), the version tuples of `availability` (read by their
// spelling, not as constants: a numeric constant skipped is never diagnosed, as in Clang, but
// one in an initializer is).
// clang-format off
int a1 __attribute__((foo));
int a2 __attribute__((foo(1, 2)));
int a3 __attribute__((algned(8)));
int a4 __attribute__((__foo__));
int a5 __attribute__((____));
int a6 __attribute__((device)), a7 __attribute__((lifetimebound));
int a8 __attribute__((mips16)), a9 __attribute__((interrupt)),
    a10 __attribute__((__clang_arm_builtin_alias(x)));
int a11 __attribute__((ms_struct)), a12 __attribute__((__vector_size__(16)));
typedef int A13 __attribute__((ext_vector_type(4)));
int a14 __attribute__((nothrow, __const__, ,, cold, section("x"), visibility("default"),
    weak, used));
int __attribute__((foo)) b1, b2;
__attribute__((foo)) int;
int __attribute__((foo)) b3[-1], b4;
__attribute__((packed));
__attribute__((unused)) int b5, __attribute__((foo)) b6 __attribute__((bar));
int c1 __attribute__((aligned(1, 2)));
int c2 __attribute__((aligned("x")));
int c3 __attribute__((aligned(3)));
int c4 __attribute__((aligned(0)));
int c5 __attribute__((aligned));
int c6 __attribute__((aligned(1ULL << 40)));
int c7 __attribute__((aligned(1.0)));
int c8 __attribute__((aligned(-1)));
int c9 __attribute__((aligned(8589934592)));
int __attribute__((aligned(3))) c10, c11;
_Alignas(3) int d1, d2;
_Alignas(0) int d3;
_Alignas(1ULL << 33) int d4;
_Alignas(2) int d5, d6;
_Alignas(8589934592) char d7;
_Alignas(-1) int d8;
typedef int T1;
_Alignas(2) T1 d9;
_Alignas(1) T1 d10[3];
_Alignas(2) _Alignas(1) int d11;
_Alignas(8) int d12 __attribute__((aligned(2)));
_Alignas(2) int d13 __attribute__((aligned(8)));
_Alignas(2) int d14 __attribute__((aligned(3)));
_Alignas(3) int __attribute__((aligned(3))) d15;
_Alignas(2) void (*d16)(void);
extern _Alignas(1) int d17[];
typedef int T2 __attribute__((aligned(1)));
_Alignas(1) T2 d18;
_Alignas(3) int;
_Alignas(1.0) int d19, d20;
typedef _Alignas(3) int T3;
int e1 __attribute__((packed));
int e2 __attribute__((packed(1)));
typedef int E3 __attribute__((packed));
void e4(void) __attribute__((packed));
void e5(int p __attribute__((packed)));
int __attribute__((packed)) e6, e7;
int f1 __attribute__((noreturn));
void f2(void) __attribute__((noreturn(1)));
void (*f3)(void) __attribute__((noreturn));
typedef void F4(void) __attribute__((noreturn));
__attribute__((noreturn)) int *f5, f6[3] __attribute__((__noreturn__));
T1 f7 __attribute__((noreturn));
int * __attribute__((noreturn)) f8;
void f9(int p __attribute__((noreturn)));
int g1 __attribute__((deprecated)), g2 __attribute__((deprecated("msg"))),
    g3 __attribute__((deprecated("a" "b")));
int g4 __attribute__((deprecated(1)));
int g5 __attribute__((deprecated("a", "b"))), g6 __attribute__((deprecated()));
int g7 __attribute__((deprecated("a", "b", "c")));
int g8 __attribute__((deprecated(L"w"))), g9 __attribute__((deprecated(x)));
int h1 __attribute__((unused(1)));
typedef int H2 __attribute__((may_alias)), H3 __attribute__((__may_alias__(1)));
typedef int H4 __attribute__((transparent_union));
int h5 __attribute__((transparent_union(1)));
typedef int H6 __attribute__((transparent_union(1)));
int i1 __attribute__((gnu_inline));
void i2(void) __attribute__((gnu_inline));
inline void i3(void) __attribute__((gnu_inline(1)));
extern __inline __attribute__((__gnu_inline__)) __attribute__((__always_inline__)) int i4(int c);
int j1 __attribute__((overloadable));
void j2(void) __attribute__((overloadable(1)));
static int j3(...) __attribute__((overloadable));
int j4(...);
int j5(int, ...);
__attribute__((overloadable)) int j6(...);
int __attribute__((overloadable)) j7(...);
int j8() __attribute__((overloadable));
typedef int k1 __attribute__((mode(XX)));
typedef int k2 __attribute__((mode(SF)));
typedef float k3 __attribute__((mode(QI)));
typedef int *k4 __attribute__((mode(DI)));
typedef int k5 __attribute__((mode));
typedef int k6 __attribute__((mode("SI")));
typedef int k7 __attribute__((mode(SI, 1)));
typedef int k8 __attribute__((mode(SI, DI)));
typedef int k9 __attribute__((mode(V4SI)));
typedef int k10 __attribute__((mode(XI)));
typedef _Complex int k11 __attribute__((mode(QI)));
typedef void k12 __attribute__((mode(QI)));
typedef int __attribute__((mode(QI))) *k13;
int k14(void) __attribute__((mode(HI)));
void l1(void) __attribute__((foo, noinline)) { }
void l2(void) __attribute__((unused)) __attribute__((cold)) { }
void l3(void) __attribute__((overloadable, availability(macos, introduced=10.12), device)) { }
void l4(void) __attribute__((noreturn)) _Noreturn __attribute__((cold)) { }
void l5(void) __attribute__((aligned(3))) { }
void __attribute__((noinline)) l6(void) { }
_Static_assert(sizeof(int __attribute__((unused))) == 4, "");
_Static_assert(sizeof(int __attribute__((foo))) == 4, "");
_Static_assert(sizeof(int __attribute__((mode(QI), packed, aligned(3), may_alias,
    noreturn))) == 4, "");
_Static_assert(sizeof(__attribute__((unused)) int) == 4, "");
_Static_assert(sizeof(int (* __attribute__((deprecated)))(void)) == 8, "");
_Static_assert(sizeof(int __attribute__((vector_size(16)))) == 16, "");
_Static_assert(sizeof(void (*)(void) __attribute__((noreturn))) == 8, "");
int m1 __attribute__((unused);
int m2 __attribute__(unused);
int m3 __attribute__((unused)) __attribute__;
int m4 __attribute__((aligned(8));
int m5 __attribute__((unused 1));
int m6 __attribute__((aligned(1 +)));
int m7;
void n1(int (__attribute__((unused))));
void n2(int (__attribute__((unused)) int));
void n3(int (__attribute__((aligned(3))) int x));
int (__attribute__((unused)) n4);
int (__attribute__((unused)) (n5));
void n6(int (__attribute__((unused)) *p));
void n7(int p __attribute__((unused)), int __attribute__((unused)) q,
    __attribute__((unused)) int r);
void n8(int (*)(int) __attribute__((unused)));
void n9(__attribute__((unused)) int);
extern __attribute__((__visibility__("default"))) void o1(void);
__attribute__((visibility("default"))) extern int o2;
static __inline__ __attribute__((__always_inline__)) int o3(int x) { return x; }
int o4(int, const char *, ...) __asm("_" "o4" "$DARWIN_EXTSN")
    __attribute__((__format__(__printf__, 2, 3)));
int o5(const char *, ...) __attribute__((format(printf, 1, 2))) __attribute__((__nonnull__(1)));
typedef int (*o6)(void *, const char *, ...) __attribute__((__format__(__printf__, 2, 3)));
typedef int o7 __attribute__((unused));
void o8(__attribute__((__unused__)) int *x);
void *o9(int n) __attribute__((__malloc__)) __attribute__((__warn_unused_result__));
char *__attribute__((__malloc__)) o10(void);
void o11(void)
    __attribute__((availability(macos, introduced=10.12, deprecated=11.0, replacement="o12")));
void o12(void) __attribute__((__noreturn__)) __attribute__((__cold__, __nothrow__));
extern void o13(void) __attribute__((weak_import)), o14(int) __attribute__((deprecated("use o15")));
static const char *const o16[3] __attribute__((__unused__));
int o17(int) __attribute__((const)) __attribute__((__const)) __attribute__((pure));
void p1(__attribute__((unused)));
void p2(int, __attribute__((unused)));
__extension__ __attribute__((foo)) int p3;
__attribute__((foo)) __extension__ int p4;
_Alignas(int __attribute__((aligned(16)))) int p5;
__typeof__(int __attribute__((foo))) p6;
int p7, __attribute__((foo));
int p8 __attribute__((foo)) , p9;
__attribute__((foo)) _Static_assert(1, "");
int p10 __attribute__((foo)) __attribute__((bar)), p11;
int __attribute__((unused)) __attribute__((foo)) p12 __attribute__((bar)) __attribute__((baz));
void p13(void) __attribute__((foo)) __asm__("x") __attribute__((bar));
void p14(void) __attribute__((a1)) _Noreturn __attribute__((a2)) __asm__("y") __attribute__((a3));
const __attribute__((aligned(16))) int __attribute__((aligned(2))) p15;
int q1(void) __attribute__((availability(macos,introduced=10.12.1)));
int q2(void) __attribute__((availability(ios,introduced=14.0.1,deprecated=15.2.3)));
int q3 __attribute__((foo(0xg))), q4 __attribute__((aligned(0xg))), q5 __attribute__((cold(1e+)));
void (*q6[2])(void) __attribute__((noreturn));
void (**q7)(void) __attribute__((noreturn));
int (*q8)[3] __attribute__((noreturn));
int q9 __attribute__((foo, noreturn));
int r1 __attribute__((foo(])));
int r2 __attribute__((foo([)));
int r3 __attribute__((foo(}))) ;
int r4 __attribute__((foo((]))));
int r5 __attribute__((foo(1])));
int r6 __attribute__((foo((1]))));
int r7 __attribute__((foo(1,)));
int r8 __attribute__((foo(,1)));
int r9 __attribute__((foo(1 +)));
int r10 __attribute__((foo(1 + 2, (3), -4, "s", 'c', sizeof(int))));
int r11 __attribute__((foo(;)));
int r12;
int s1 s2 = 1e + 0x;
int s3 = 1e;
int s4 = (0x) + [1e];

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:16:23: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:17:23: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:18:23: warning: unknown attribute 'algned' ignored
// CHECK-NEXT: {{.*}}.c:19:23: warning: unknown attribute '__foo__' ignored
// CHECK-NEXT: {{.*}}.c:20:23: warning: unknown attribute '____' ignored
// CHECK-NEXT: {{.*}}.c:21:23: warning: 'device' attribute ignored
// CHECK-NEXT: {{.*}}.c:21:51: warning: 'lifetimebound' attribute ignored
// CHECK-NEXT: {{.*}}.c:22:23: warning: unknown attribute 'mips16' ignored
// CHECK-NEXT: {{.*}}.c:22:51: warning: 'interrupt' attribute only applies to non-K&R-style functions
// CHECK-NEXT: {{.*}}.c:23:24: warning: unknown attribute '__clang_arm_builtin_alias' ignored
// CHECK-NEXT: {{.*}}.c:24:24: warning: 'ms_struct' attribute only applies to structs, unions, and classes
// CHECK-NEXT: {{.*}}.c:24:56: error: '__vector_size__' attribute is not supported
// CHECK-NEXT: {{.*}}.c:25:32: error: 'ext_vector_type' attribute is not supported
// CHECK-NEXT: {{.*}}.c:26:24: warning: 'nothrow' attribute only applies to functions and function pointers
// CHECK-NEXT: {{.*}}.c:26:47: warning: 'cold' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:28:20: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:28:20: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:29:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:30:29: error: 'b3' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:30:20: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:32:72: warning: unknown attribute 'bar' ignored
// CHECK-NEXT: {{.*}}.c:32:48: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:33:23: error: 'aligned' attribute takes no more than 1 argument
// CHECK-NEXT: {{.*}}.c:34:31: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}.c:35:23: error: requested alignment is not a power of 2
// CHECK-NEXT: {{.*}}.c:36:23: error: requested alignment is not a power of 2
// CHECK-NEXT: {{.*}}.c:38:23: error: requested alignment must be 4294967296 bytes or smaller
// CHECK-NEXT: {{.*}}.c:39:31: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}.c:40:23: error: requested alignment is not a power of 2
// CHECK-NEXT: {{.*}}.c:41:23: error: requested alignment must be 4294967296 bytes or smaller
// CHECK-NEXT: {{.*}}.c:42:20: error: requested alignment is not a power of 2
// CHECK-NEXT: {{.*}}.c:42:20: error: requested alignment is not a power of 2
// CHECK-NEXT: {{.*}}.c:43:1: error: requested alignment is not a power of 2
// CHECK-NEXT: {{.*}}.c:43:1: error: requested alignment is not a power of 2
// CHECK-NEXT: {{.*}}.c:45:1: error: requested alignment must be 4294967296 bytes or smaller
// CHECK-NEXT: {{.*}}.c:46:1: error: requested alignment is less than minimum alignment of 4 for type 'int'
// CHECK-NEXT: {{.*}}.c:46:1: error: requested alignment is less than minimum alignment of 4 for type 'int'
// CHECK-NEXT: {{.*}}.c:47:1: error: requested alignment must be 4294967296 bytes or smaller
// CHECK-NEXT: {{.*}}.c:48:1: error: requested alignment is not a power of 2
// CHECK-NEXT: {{.*}}.c:50:1: error: requested alignment is less than minimum alignment of 4 for type 'T1' (aka 'int')
// CHECK-NEXT: {{.*}}.c:51:1: error: requested alignment is less than minimum alignment of 4 for type 'T1[3]' (aka 'int[3]')
// CHECK-NEXT: {{.*}}.c:52:13: error: requested alignment is less than minimum alignment of 4 for type 'int'
// CHECK-NEXT: {{.*}}.c:55:36: error: requested alignment is not a power of 2
// CHECK-NEXT: {{.*}}.c:55:1: error: requested alignment is less than minimum alignment of 4 for type 'int'
// CHECK-NEXT: {{.*}}.c:56:1: error: requested alignment is not a power of 2
// CHECK-NEXT: {{.*}}.c:56:32: error: requested alignment is not a power of 2
// CHECK-NEXT: {{.*}}.c:57:1: error: requested alignment is less than minimum alignment of 8 for type 'void (*)(void)'
// CHECK-NEXT: {{.*}}.c:61:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:62:10: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}.c:62:10: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}.c:63:9: error: '_Alignas' attribute only applies to variables and fields
// CHECK-NEXT: {{.*}}.c:64:23: warning: 'packed' attribute ignored
// CHECK-NEXT: {{.*}}.c:65:23: error: 'packed' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:66:31: warning: 'packed' attribute ignored
// CHECK-NEXT: {{.*}}.c:67:30: warning: 'packed' attribute ignored
// CHECK-NEXT: {{.*}}.c:68:30: warning: 'packed' attribute ignored
// CHECK-NEXT: {{.*}}.c:69:20: warning: 'packed' attribute ignored
// CHECK-NEXT: {{.*}}.c:69:20: warning: 'packed' attribute ignored
// CHECK-NEXT: {{.*}}.c:70:23: warning: 'noreturn' only applies to function types; type here is 'int'
// CHECK-NEXT: {{.*}}.c:71:30: error: 'noreturn' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:74:16: warning: 'noreturn' only applies to function types; type here is 'int *'
// CHECK-NEXT: {{.*}}.c:74:16: warning: 'noreturn' only applies to function types; type here is 'int[3]'
// CHECK-NEXT: {{.*}}.c:74:57: warning: '__noreturn__' only applies to function types; type here is 'int[3]'
// CHECK-NEXT: {{.*}}.c:75:22: warning: 'noreturn' only applies to function types; type here is 'T1' (aka 'int')
// CHECK-NEXT: {{.*}}.c:76:22: warning: 'noreturn' only applies to function types; type here is 'int *'
// CHECK-NEXT: {{.*}}.c:77:30: warning: 'noreturn' only applies to function types; type here is 'int'
// CHECK-NEXT: {{.*}}.c:80:34: error: expected string literal as argument of 'deprecated' attribute
// CHECK-NEXT: {{.*}}.c:82:23: error: 'deprecated' attribute takes no more than 2 arguments
// CHECK-NEXT: {{.*}}.c:83:34: warning: encoding prefix 'L' on an unevaluated string literal has no effect
// CHECK-NEXT: {{.*}}.c:83:72: error: expected string literal as argument of 'deprecated' attribute
// CHECK-NEXT: {{.*}}.c:84:23: error: 'unused' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:85:62: error: '__may_alias__' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:86:31: warning: 'transparent_union' attribute only applies to unions
// CHECK-NEXT: {{.*}}.c:87:23: error: 'transparent_union' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:88:31: error: 'transparent_union' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:89:23: warning: 'gnu_inline' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:90:30: warning: 'gnu_inline' attribute requires function to be marked 'inline', attribute ignored
// CHECK-NEXT: {{.*}}.c:91:37: error: 'gnu_inline' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:93:23: error: 'overloadable' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:94:30: error: 'overloadable' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:96:8: error: ISO C requires a named parameter before '...'
// CHECK-NEXT: {{.*}}.c:100:5: error: 'overloadable' function 'j8' must have a prototype
// CHECK-NEXT: {{.*}}.c:101:31: error: unknown machine mode 'XX'
// CHECK-NEXT: {{.*}}.c:102:31: error: machine mode 'SF' is not supported yet
// CHECK-NEXT: {{.*}}.c:103:33: error: type of machine mode does not match type of base type
// CHECK-NEXT: {{.*}}.c:104:32: error: mode attribute only supported for integer and floating-point types
// CHECK-NEXT: {{.*}}.c:105:31: error: 'mode' attribute takes one argument
// CHECK-NEXT: {{.*}}.c:106:31: error: 'mode' attribute requires an identifier
// CHECK-NEXT: {{.*}}.c:107:31: error: 'mode' attribute takes one argument
// CHECK-NEXT: {{.*}}.c:108:40: error: use of undeclared identifier 'DI'
// CHECK-NEXT: {{.*}}.c:109:31: error: machine mode 'V4SI' is not supported yet
// CHECK-NEXT: {{.*}}.c:110:32: error: unsupported machine mode 'XI'
// CHECK-NEXT: {{.*}}.c:111:41: error: mode attribute only supported for integer and floating-point types
// CHECK-NEXT: {{.*}}.c:112:33: error: type of machine mode does not match type of base type
// CHECK-NEXT: {{.*}}.c:113:28: error: mode attribute only supported for integer and floating-point types
// CHECK-NEXT: {{.*}}.c:114:30: error: 'mode' attribute only applies to variables, enums, typedefs, and non-static data members
// CHECK-NEXT: {{.*}}.c:115:35: warning: GCC does not allow 'noinline' attribute in this position on a function definition
// CHECK-NEXT: {{.*}}.c:115:30: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:116:30: warning: GCC does not allow 'unused' attribute in this position on a function definition
// CHECK-NEXT: {{.*}}.c:116:54: warning: GCC does not allow 'cold' attribute in this position on a function definition
// CHECK-NEXT: {{.*}}.c:117:83: warning: 'device' attribute ignored
// CHECK-NEXT: {{.*}}.c:118:41: error: '_Noreturn' keyword must precede function declarator
// CHECK-NEXT: {{.*}}.c:118:66: warning: GCC does not allow 'cold' attribute in this position on a function definition
// CHECK-NEXT: {{.*}}.c:118:30: warning: GCC does not allow 'noreturn' attribute in this position on a function definition
// CHECK-NEXT: {{.*}}.c:119:30: warning: GCC does not allow 'aligned' attribute in this position on a function definition
// CHECK-NEXT: {{.*}}.c:119:30: error: requested alignment is not a power of 2
// CHECK-NEXT: {{.*}}.c:121:42: warning: 'unused' attribute ignored when parsing type
// CHECK-NEXT: {{.*}}.c:122:42: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:124:5: warning: 'noreturn' only applies to function types; type here is 'int'
// CHECK-NEXT: {{.*}}.c:123:42: warning: 'mode' attribute ignored when parsing type
// CHECK-NEXT: {{.*}}.c:123:52: warning: 'packed' attribute ignored when parsing type
// CHECK-NEXT: {{.*}}.c:123:60: warning: 'aligned' attribute ignored when parsing type
// CHECK-NEXT: {{.*}}.c:125:38: warning: 'unused' attribute ignored when parsing type
// CHECK-NEXT: {{.*}}.c:126:45: warning: 'deprecated' attribute ignored when parsing type
// CHECK-NEXT: {{.*}}.c:127:42: error: 'vector_size' attribute is not supported
// CHECK-NEXT: {{.*}}.c:128:38: error: expected ')'
// CHECK-NEXT: {{.*}}.c:128:22: note: to match this '('
// CHECK-NEXT: {{.*}}.c:129:30: error: expected ')'
// CHECK-NEXT: {{.*}}.c:130:22: error: expected '(' after '('
// CHECK-NEXT: {{.*}}.c:131:45: error: expected '(' after 'attribute'
// CHECK-NEXT: {{.*}}.c:132:34: error: expected ')'
// CHECK-NEXT: {{.*}}.c:133:29: error: expected ')'
// CHECK-NEXT: {{.*}}.c:134:34: error: expected expression
// CHECK-NEXT: {{.*}}.c:136:37: error: argument required after attribute
// CHECK-NEXT: {{.*}}.c:138:29: error: requested alignment is not a power of 2
// CHECK-NEXT: {{.*}}.c:162:5: warning: 'const' attribute imposes more restrictions; 'pure' attribute ignored
// CHECK-NEXT: {{.*}}.c:163:9: error: expected parameter declarator
// CHECK-NEXT: {{.*}}.c:164:14: error: expected parameter declarator
// CHECK-NEXT: {{.*}}.c:165:30: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:166:16: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:167:29: warning: 'aligned' attribute ignored when parsing type
// CHECK-NEXT: {{.*}}.c:168:31: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:169:29: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:170:23: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:171:1: error: an attribute list cannot appear here
// CHECK-NEXT: {{.*}}.c:172:24: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:172:45: warning: unknown attribute 'bar' ignored
// CHECK-NEXT: {{.*}}.c:173:44: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:173:69: warning: unknown attribute 'bar' ignored
// CHECK-NEXT: {{.*}}.c:173:90: warning: unknown attribute 'baz' ignored
// CHECK-NEXT: {{.*}}.c:174:65: warning: unknown attribute 'bar' ignored
// CHECK-NEXT: {{.*}}.c:174:31: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:175:36: error: '_Noreturn' keyword must precede function declarator
// CHECK-NEXT: {{.*}}.c:175:94: warning: unknown attribute 'a3' ignored
// CHECK-NEXT: {{.*}}.c:175:61: warning: unknown attribute 'a2' ignored
// CHECK-NEXT: {{.*}}.c:175:31: warning: unknown attribute 'a1' ignored
// CHECK-NEXT: {{.*}}.c:179:27: error: invalid hex constant
// CHECK-NEXT: {{.*}}.c:179:61: error: invalid hex constant
// CHECK-NEXT: {{.*}}.c:179:92: error: invalid floating-point constant
// CHECK-NEXT: {{.*}}.c:182:29: warning: 'noreturn' only applies to function types; type here is 'int (*)[3]'
// CHECK-NEXT: {{.*}}.c:183:28: warning: 'noreturn' only applies to function types; type here is 'int'
// CHECK-NEXT: {{.*}}.c:183:23: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:184:27: error: expected expression
// CHECK-NEXT: {{.*}}.c:185:27: error: expected expression
// CHECK-NEXT: {{.*}}.c:185:31: error: expected ')'
// CHECK-NEXT: {{.*}}.c:186:27: error: expected expression
// CHECK-NEXT: {{.*}}.c:187:28: error: expected expression
// CHECK-NEXT: {{.*}}.c:188:28: error: expected ')'
// CHECK-NEXT: {{.*}}.c:188:28: error: expected ')'
// CHECK-NEXT: {{.*}}.c:188:31: error: extraneous ')' before ';'
// CHECK-NEXT: {{.*}}.c:189:29: error: expected ')'
// CHECK-NEXT: {{.*}}.c:189:27: note: to match this '('
// CHECK-NEXT: {{.*}}.c:189:29: error: expected ')'
// CHECK-NEXT: {{.*}}.c:189:29: error: expected ')'
// CHECK-NEXT: {{.*}}.c:189:32: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:190:29: error: expected expression
// CHECK-NEXT: {{.*}}.c:191:27: error: expected expression
// CHECK-NEXT: {{.*}}.c:192:30: error: expected expression
// CHECK-NEXT: {{.*}}.c:193:24: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:194:28: error: expected expression
// CHECK-NEXT: {{.*}}.c:194:28: error: expected ')'
// CHECK-NEXT: {{.*}}.c:194:28: error: expected ')'
// CHECK-NEXT: {{.*}}.c:194:29: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:196:7: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:197:10: error: invalid floating-point constant
// CHECK-NEXT: {{.*}}.c:198:11: error: invalid hex constant
// CHECK-NEXT: {{.*}}.c:198:17: error: expected expression
// CHECK-NEXT: {{^}}== --target=aarch64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:16:23: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:17:23: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:18:23: warning: unknown attribute 'algned' ignored
// CHECK-NEXT: {{.*}}.c:19:23: warning: unknown attribute '__foo__' ignored
// CHECK-NEXT: {{.*}}.c:20:23: warning: unknown attribute '____' ignored
// CHECK-NEXT: {{.*}}.c:21:23: warning: 'device' attribute ignored
// CHECK-NEXT: {{.*}}.c:21:51: warning: 'lifetimebound' attribute ignored
// CHECK-NEXT: {{.*}}.c:22:23: warning: unknown attribute 'mips16' ignored
// CHECK-NEXT: {{.*}}.c:22:51: warning: unknown attribute 'interrupt' ignored
// CHECK-NEXT: {{.*}}.c:23:24: error: '__clang_arm_builtin_alias' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:24:24: warning: 'ms_struct' attribute only applies to structs, unions, and classes
// CHECK-NEXT: {{.*}}.c:24:56: error: '__vector_size__' attribute is not supported
// CHECK-NEXT: {{.*}}.c:25:32: error: 'ext_vector_type' attribute is not supported
// CHECK-NEXT: {{.*}}.c:26:24: warning: 'nothrow' attribute only applies to functions and function pointers
// CHECK-NEXT: {{.*}}.c:26:47: warning: 'cold' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:28:20: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:28:20: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:29:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:30:29: error: 'b3' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:30:20: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:32:72: warning: unknown attribute 'bar' ignored
// CHECK-NEXT: {{.*}}.c:32:48: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:33:23: error: 'aligned' attribute takes no more than 1 argument
// CHECK-NEXT: {{.*}}.c:34:31: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}.c:35:23: error: requested alignment is not a power of 2
// CHECK-NEXT: {{.*}}.c:36:23: error: requested alignment is not a power of 2
// CHECK-NEXT: {{.*}}.c:38:23: error: requested alignment must be 4294967296 bytes or smaller
// CHECK-NEXT: {{.*}}.c:39:31: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}.c:40:23: error: requested alignment is not a power of 2
// CHECK-NEXT: {{.*}}.c:41:23: error: requested alignment must be 4294967296 bytes or smaller
// CHECK-NEXT: {{.*}}.c:42:20: error: requested alignment is not a power of 2
// CHECK-NEXT: {{.*}}.c:42:20: error: requested alignment is not a power of 2
// CHECK-NEXT: {{.*}}.c:43:1: error: requested alignment is not a power of 2
// CHECK-NEXT: {{.*}}.c:43:1: error: requested alignment is not a power of 2
// CHECK-NEXT: {{.*}}.c:45:1: error: requested alignment must be 4294967296 bytes or smaller
// CHECK-NEXT: {{.*}}.c:46:1: error: requested alignment is less than minimum alignment of 4 for type 'int'
// CHECK-NEXT: {{.*}}.c:46:1: error: requested alignment is less than minimum alignment of 4 for type 'int'
// CHECK-NEXT: {{.*}}.c:47:1: error: requested alignment must be 4294967296 bytes or smaller
// CHECK-NEXT: {{.*}}.c:48:1: error: requested alignment is not a power of 2
// CHECK-NEXT: {{.*}}.c:50:1: error: requested alignment is less than minimum alignment of 4 for type 'T1' (aka 'int')
// CHECK-NEXT: {{.*}}.c:51:1: error: requested alignment is less than minimum alignment of 4 for type 'T1[3]' (aka 'int[3]')
// CHECK-NEXT: {{.*}}.c:52:13: error: requested alignment is less than minimum alignment of 4 for type 'int'
// CHECK-NEXT: {{.*}}.c:55:36: error: requested alignment is not a power of 2
// CHECK-NEXT: {{.*}}.c:55:1: error: requested alignment is less than minimum alignment of 4 for type 'int'
// CHECK-NEXT: {{.*}}.c:56:1: error: requested alignment is not a power of 2
// CHECK-NEXT: {{.*}}.c:56:32: error: requested alignment is not a power of 2
// CHECK-NEXT: {{.*}}.c:57:1: error: requested alignment is less than minimum alignment of 8 for type 'void (*)(void)'
// CHECK-NEXT: {{.*}}.c:61:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:62:10: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}.c:62:10: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}.c:63:9: error: '_Alignas' attribute only applies to variables and fields
// CHECK-NEXT: {{.*}}.c:64:23: warning: 'packed' attribute ignored
// CHECK-NEXT: {{.*}}.c:65:23: error: 'packed' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:66:31: warning: 'packed' attribute ignored
// CHECK-NEXT: {{.*}}.c:67:30: warning: 'packed' attribute ignored
// CHECK-NEXT: {{.*}}.c:68:30: warning: 'packed' attribute ignored
// CHECK-NEXT: {{.*}}.c:69:20: warning: 'packed' attribute ignored
// CHECK-NEXT: {{.*}}.c:69:20: warning: 'packed' attribute ignored
// CHECK-NEXT: {{.*}}.c:70:23: warning: 'noreturn' only applies to function types; type here is 'int'
// CHECK-NEXT: {{.*}}.c:71:30: error: 'noreturn' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:74:16: warning: 'noreturn' only applies to function types; type here is 'int *'
// CHECK-NEXT: {{.*}}.c:74:16: warning: 'noreturn' only applies to function types; type here is 'int[3]'
// CHECK-NEXT: {{.*}}.c:74:57: warning: '__noreturn__' only applies to function types; type here is 'int[3]'
// CHECK-NEXT: {{.*}}.c:75:22: warning: 'noreturn' only applies to function types; type here is 'T1' (aka 'int')
// CHECK-NEXT: {{.*}}.c:76:22: warning: 'noreturn' only applies to function types; type here is 'int *'
// CHECK-NEXT: {{.*}}.c:77:30: warning: 'noreturn' only applies to function types; type here is 'int'
// CHECK-NEXT: {{.*}}.c:80:34: error: expected string literal as argument of 'deprecated' attribute
// CHECK-NEXT: {{.*}}.c:82:23: error: 'deprecated' attribute takes no more than 2 arguments
// CHECK-NEXT: {{.*}}.c:83:34: warning: encoding prefix 'L' on an unevaluated string literal has no effect
// CHECK-NEXT: {{.*}}.c:83:72: error: expected string literal as argument of 'deprecated' attribute
// CHECK-NEXT: {{.*}}.c:84:23: error: 'unused' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:85:62: error: '__may_alias__' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:86:31: warning: 'transparent_union' attribute only applies to unions
// CHECK-NEXT: {{.*}}.c:87:23: error: 'transparent_union' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:88:31: error: 'transparent_union' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:89:23: warning: 'gnu_inline' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:90:30: warning: 'gnu_inline' attribute requires function to be marked 'inline', attribute ignored
// CHECK-NEXT: {{.*}}.c:91:37: error: 'gnu_inline' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:93:23: error: 'overloadable' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:94:30: error: 'overloadable' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:96:8: error: ISO C requires a named parameter before '...'
// CHECK-NEXT: {{.*}}.c:100:5: error: 'overloadable' function 'j8' must have a prototype
// CHECK-NEXT: {{.*}}.c:101:31: error: unknown machine mode 'XX'
// CHECK-NEXT: {{.*}}.c:102:31: error: machine mode 'SF' is not supported yet
// CHECK-NEXT: {{.*}}.c:103:33: error: type of machine mode does not match type of base type
// CHECK-NEXT: {{.*}}.c:104:32: error: mode attribute only supported for integer and floating-point types
// CHECK-NEXT: {{.*}}.c:105:31: error: 'mode' attribute takes one argument
// CHECK-NEXT: {{.*}}.c:106:31: error: 'mode' attribute requires an identifier
// CHECK-NEXT: {{.*}}.c:107:31: error: 'mode' attribute takes one argument
// CHECK-NEXT: {{.*}}.c:108:40: error: use of undeclared identifier 'DI'
// CHECK-NEXT: {{.*}}.c:109:31: error: machine mode 'V4SI' is not supported yet
// CHECK-NEXT: {{.*}}.c:110:32: error: unsupported machine mode 'XI'
// CHECK-NEXT: {{.*}}.c:111:41: error: mode attribute only supported for integer and floating-point types
// CHECK-NEXT: {{.*}}.c:112:33: error: type of machine mode does not match type of base type
// CHECK-NEXT: {{.*}}.c:113:28: error: mode attribute only supported for integer and floating-point types
// CHECK-NEXT: {{.*}}.c:114:30: error: 'mode' attribute only applies to variables, enums, typedefs, and non-static data members
// CHECK-NEXT: {{.*}}.c:115:35: warning: GCC does not allow 'noinline' attribute in this position on a function definition
// CHECK-NEXT: {{.*}}.c:115:30: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:116:30: warning: GCC does not allow 'unused' attribute in this position on a function definition
// CHECK-NEXT: {{.*}}.c:116:54: warning: GCC does not allow 'cold' attribute in this position on a function definition
// CHECK-NEXT: {{.*}}.c:117:83: warning: 'device' attribute ignored
// CHECK-NEXT: {{.*}}.c:118:41: error: '_Noreturn' keyword must precede function declarator
// CHECK-NEXT: {{.*}}.c:118:66: warning: GCC does not allow 'cold' attribute in this position on a function definition
// CHECK-NEXT: {{.*}}.c:118:30: warning: GCC does not allow 'noreturn' attribute in this position on a function definition
// CHECK-NEXT: {{.*}}.c:119:30: warning: GCC does not allow 'aligned' attribute in this position on a function definition
// CHECK-NEXT: {{.*}}.c:119:30: error: requested alignment is not a power of 2
// CHECK-NEXT: {{.*}}.c:121:42: warning: 'unused' attribute ignored when parsing type
// CHECK-NEXT: {{.*}}.c:122:42: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:124:5: warning: 'noreturn' only applies to function types; type here is 'int'
// CHECK-NEXT: {{.*}}.c:123:42: warning: 'mode' attribute ignored when parsing type
// CHECK-NEXT: {{.*}}.c:123:52: warning: 'packed' attribute ignored when parsing type
// CHECK-NEXT: {{.*}}.c:123:60: warning: 'aligned' attribute ignored when parsing type
// CHECK-NEXT: {{.*}}.c:125:38: warning: 'unused' attribute ignored when parsing type
// CHECK-NEXT: {{.*}}.c:126:45: warning: 'deprecated' attribute ignored when parsing type
// CHECK-NEXT: {{.*}}.c:127:42: error: 'vector_size' attribute is not supported
// CHECK-NEXT: {{.*}}.c:128:38: error: expected ')'
// CHECK-NEXT: {{.*}}.c:128:22: note: to match this '('
// CHECK-NEXT: {{.*}}.c:129:30: error: expected ')'
// CHECK-NEXT: {{.*}}.c:130:22: error: expected '(' after '('
// CHECK-NEXT: {{.*}}.c:131:45: error: expected '(' after 'attribute'
// CHECK-NEXT: {{.*}}.c:132:34: error: expected ')'
// CHECK-NEXT: {{.*}}.c:133:29: error: expected ')'
// CHECK-NEXT: {{.*}}.c:134:34: error: expected expression
// CHECK-NEXT: {{.*}}.c:136:37: error: argument required after attribute
// CHECK-NEXT: {{.*}}.c:138:29: error: requested alignment is not a power of 2
// CHECK-NEXT: {{.*}}.c:162:5: warning: 'const' attribute imposes more restrictions; 'pure' attribute ignored
// CHECK-NEXT: {{.*}}.c:163:9: error: expected parameter declarator
// CHECK-NEXT: {{.*}}.c:164:14: error: expected parameter declarator
// CHECK-NEXT: {{.*}}.c:165:30: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:166:16: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:167:29: warning: 'aligned' attribute ignored when parsing type
// CHECK-NEXT: {{.*}}.c:168:31: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:169:29: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:170:23: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:171:1: error: an attribute list cannot appear here
// CHECK-NEXT: {{.*}}.c:172:24: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:172:45: warning: unknown attribute 'bar' ignored
// CHECK-NEXT: {{.*}}.c:173:44: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:173:69: warning: unknown attribute 'bar' ignored
// CHECK-NEXT: {{.*}}.c:173:90: warning: unknown attribute 'baz' ignored
// CHECK-NEXT: {{.*}}.c:174:65: warning: unknown attribute 'bar' ignored
// CHECK-NEXT: {{.*}}.c:174:31: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:175:36: error: '_Noreturn' keyword must precede function declarator
// CHECK-NEXT: {{.*}}.c:175:94: warning: unknown attribute 'a3' ignored
// CHECK-NEXT: {{.*}}.c:175:61: warning: unknown attribute 'a2' ignored
// CHECK-NEXT: {{.*}}.c:175:31: warning: unknown attribute 'a1' ignored
// CHECK-NEXT: {{.*}}.c:179:27: error: invalid hex constant
// CHECK-NEXT: {{.*}}.c:179:61: error: invalid hex constant
// CHECK-NEXT: {{.*}}.c:179:92: error: invalid floating-point constant
// CHECK-NEXT: {{.*}}.c:182:29: warning: 'noreturn' only applies to function types; type here is 'int (*)[3]'
// CHECK-NEXT: {{.*}}.c:183:28: warning: 'noreturn' only applies to function types; type here is 'int'
// CHECK-NEXT: {{.*}}.c:183:23: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:184:27: error: expected expression
// CHECK-NEXT: {{.*}}.c:185:27: error: expected expression
// CHECK-NEXT: {{.*}}.c:185:31: error: expected ')'
// CHECK-NEXT: {{.*}}.c:186:27: error: expected expression
// CHECK-NEXT: {{.*}}.c:187:28: error: expected expression
// CHECK-NEXT: {{.*}}.c:188:28: error: expected ')'
// CHECK-NEXT: {{.*}}.c:188:28: error: expected ')'
// CHECK-NEXT: {{.*}}.c:188:31: error: extraneous ')' before ';'
// CHECK-NEXT: {{.*}}.c:189:29: error: expected ')'
// CHECK-NEXT: {{.*}}.c:189:27: note: to match this '('
// CHECK-NEXT: {{.*}}.c:189:29: error: expected ')'
// CHECK-NEXT: {{.*}}.c:189:29: error: expected ')'
// CHECK-NEXT: {{.*}}.c:189:32: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:190:29: error: expected expression
// CHECK-NEXT: {{.*}}.c:191:27: error: expected expression
// CHECK-NEXT: {{.*}}.c:192:30: error: expected expression
// CHECK-NEXT: {{.*}}.c:193:24: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:194:28: error: expected expression
// CHECK-NEXT: {{.*}}.c:194:28: error: expected ')'
// CHECK-NEXT: {{.*}}.c:194:28: error: expected ')'
// CHECK-NEXT: {{.*}}.c:194:29: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:196:7: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:197:10: error: invalid floating-point constant
// CHECK-NEXT: {{.*}}.c:198:11: error: invalid hex constant
// CHECK-NEXT: {{.*}}.c:198:17: error: expected expression
// CHECK-NEXT: {{^}}END{{$}}
