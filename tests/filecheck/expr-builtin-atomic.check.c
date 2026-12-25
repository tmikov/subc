// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=aarch64-linux-gnu; echo END; } | %filecheck %s

// The builtins whose types Clang checks apart: the atomic families, __builtin_launder and the
// alignment builtins, with the types of their results (shown by redeclaring each typedef with
// another type) and their errors; the others whose type string gives no type are not supported
// yet, with no type and no constant.
// clang-format off

int *ip;
long *lp;
const int *cip;
volatile int *vip;
int **pp;
float *fp;
double *dp;
long double *ldp;
_Complex double *cdp;
_Complex int *cip2;
void *vp;
struct S *sp;
struct B { int x; } *bp;
char (*ap)[3];
_Bool *boolp;
enum E { E0 } *ep;
__int128 *qp;
const int ci;
volatile long vl;
char arr[4];
short sh;
void fn(void);

// __atomic_*: the value is the type pointed to, unqualified.
typedef __typeof__(__atomic_load_n(ip, 0)) A1; typedef struct Z A1;
typedef __typeof__(__atomic_load_n(cip, 0)) A2; typedef struct Z A2;
typedef __typeof__(__atomic_load_n(vip, 0)) A3; typedef struct Z A3;
typedef __typeof__(__atomic_load_n(pp, 0)) A4; typedef struct Z A4;
typedef __typeof__(__atomic_load(ip, ip, 0)) A5; typedef struct Z A5;
typedef __typeof__(__atomic_store_n(ip, 1, 0)) A6; typedef struct Z A6;
typedef __typeof__(__atomic_store(bp, bp, 0)) A7; typedef struct Z A7;
typedef __typeof__(__atomic_exchange_n(lp, 1, 0)) A8; typedef struct Z A8;
typedef __typeof__(__atomic_exchange(ip, ip, ip, 0)) A9; typedef struct Z A9;
typedef __typeof__(__atomic_compare_exchange_n(ip, ip, 1, 0, 0, 0)) A10; typedef struct Z A10;
typedef __typeof__(__atomic_compare_exchange(bp, bp, bp, 0, 0, 0)) A11; typedef struct Z A11;
typedef __typeof__(__atomic_fetch_add(fp, 1, 0)) A12; typedef struct Z A12;
typedef __typeof__(__atomic_add_fetch(pp, 1, 0)) A13; typedef struct Z A13;
typedef __typeof__(__atomic_fetch_max(dp, 1, 0)) A14; typedef struct Z A14;
typedef __typeof__(__atomic_nand_fetch(ep, 1, 0)) A15; typedef struct Z A15;
typedef __typeof__(__atomic_fetch_add(cdp, 1, 0)) A16; typedef struct Z A16;
typedef __typeof__(__atomic_test_and_set(ip, 0)) A17; typedef struct Z A17;
typedef __typeof__(__atomic_is_lock_free(4, ip)) A18; typedef struct Z A18;
typedef __typeof__(__atomic_load_n(qp, 0)) A19; typedef struct Z A19;
typedef __typeof__(__atomic_fetch_add(ldp, 1, 0)) A20; typedef struct Z A20;
typedef __typeof__(__atomic_fetch_add(boolp, 1, 0)) A21; typedef struct Z A21;

// Their errors.
__typeof__(__atomic_load_n(1, 0)) e1;
__typeof__(__atomic_load(1, ip, 0)) e2;
__typeof__(__atomic_load_n(fp, 0)) e3;
__typeof__(__atomic_load_n(sp, 0)) e4;
__typeof__(__atomic_load(sp, sp, 0)) e5;
__typeof__(__atomic_load(vp, vp, 0)) e6;
__typeof__(__atomic_fetch_add(vp, 1, 0)) e7;
__typeof__(__atomic_fetch_and(pp, 1, 0)) e8;
__typeof__(__atomic_fetch_or(fp, 1, 0)) e9;
__typeof__(__atomic_fetch_min(pp, 1, 0)) e10;
__typeof__(__atomic_fetch_max(cip2, 1, 0)) e11;
__typeof__(__atomic_store_n(cip, 1, 0)) e12;
__typeof__(__atomic_fetch_add(cip, 1, 0)) e13;
__typeof__(__atomic_load_n()) e14;
__typeof__(__atomic_load_n(ip)) e15;
__typeof__(__atomic_load_n(ip, 0, 0)) e16;
__typeof__(__atomic_load(ip, ip)) e17;
__typeof__(__atomic_compare_exchange_n(ip, ip, 1, 0, 0)) e18;

// __sync_*: the call is made to the builtin of the value's size.
typedef __typeof__(__sync_fetch_and_add(ip, 1)) S1; typedef struct Z S1;
typedef __typeof__(__sync_fetch_and_add(ep, 1)) S2; typedef struct Z S2;
typedef __typeof__(__sync_fetch_and_add(qp, 1)) S3; typedef struct Z S3;
typedef __typeof__(__sync_fetch_and_add_4(lp, 1)) S4; typedef struct Z S4;
typedef __typeof__(__sync_lock_release(ip)) S5; typedef struct Z S5;
typedef __typeof__(__sync_bool_compare_and_swap(lp, 1, 2)) S6; typedef struct Z S6;
typedef __typeof__(__sync_val_compare_and_swap(pp, 0, 0)) S7; typedef struct Z S7;
typedef __typeof__(__sync_lock_test_and_set(vip, 1)) S8; typedef struct Z S8;
typedef __typeof__(__sync_swap(boolp, 1)) S9; typedef struct Z S9;
typedef __typeof__(__sync_add_and_fetch(ip, 1, 2, 3)) S10; typedef struct Z S10;
typedef __typeof__(__sync_synchronize()) S11; typedef struct Z S11;

// Their errors.
__typeof__(__sync_fetch_and_add(1)) f1;
__typeof__(__sync_fetch_and_add(fp, 1)) f2;
__typeof__(__sync_fetch_and_add(ap, 1)) f3;
__typeof__(__sync_fetch_and_add(bp, 1)) f4;
__typeof__(__sync_fetch_and_add(vp, 1)) f5;
__typeof__(__sync_fetch_and_add(cip, 1)) f6;
__typeof__(__sync_fetch_and_add()) f7;
__typeof__(__sync_fetch_and_add(ip)) f8;
__typeof__(__sync_fetch_and_add(dp)) f9;
__typeof__(__sync_val_compare_and_swap(ip, 1)) f10;
__typeof__(__sync_lock_release()) f11;

// __c11_atomic_* without a pointer to an atomic type.
__typeof__(__c11_atomic_load(ip, 0)) c1;
__typeof__(__c11_atomic_load(1, 0)) c2;
__typeof__(__c11_atomic_load(ip)) c3;
__typeof__(__c11_atomic_compare_exchange_strong(ip, ip, 1, 0)) c4;
__typeof__(__c11_atomic_store(ip, 1, 0, 0)) c5;

// __builtin_launder: an array or a function decays.
typedef __typeof__(__builtin_launder(cip)) L1; typedef struct Z L1;
typedef __typeof__(__builtin_launder(bp)) L2; typedef struct Z L2;
typedef __typeof__(__builtin_launder(arr)) L3; typedef struct Z L3;
__typeof__(__builtin_launder(1)) l4;
__typeof__(__builtin_launder(fn)) l5;
__typeof__(__builtin_launder(vp)) l6;
__typeof__(__builtin_launder(sp)) l7;
__typeof__(__builtin_launder()) l8;
__typeof__(__builtin_launder(ip, ip)) l9;

// The alignment builtins: the operand's type, qualifiers kept, an array decayed.
typedef __typeof__(__builtin_align_up(ip, 4)) G1; typedef struct Z G1;
typedef __typeof__(__builtin_align_down(ci, 4)) G2; typedef struct Z G2;
typedef __typeof__(__builtin_align_up(vl, 4)) G3; typedef struct Z G3;
typedef __typeof__(__builtin_align_up(arr, 4)) G4; typedef struct Z G4;
typedef __typeof__(__builtin_align_up(sh, 2)) G5; typedef struct Z G5;
typedef __typeof__(__builtin_is_aligned(vp, 8)) G6; typedef struct Z G6;
__typeof__(__builtin_align_up(1.0, 4)) g7;
__typeof__(__builtin_align_up(fn, 4)) g8;
__typeof__(__builtin_align_up(*boolp, 4)) g9;
__typeof__(__builtin_is_aligned(*ep, 4)) g10;
__typeof__(__builtin_align_down(ip, 4.5)) g11;
__typeof__(__builtin_align_down(ip, (_Bool)1)) g12;
__typeof__(__builtin_align_up(ip, 3)) g13;
__typeof__(__builtin_align_up(ip, 0)) g14;
__typeof__(__builtin_align_up(ip, -1)) g15;
__typeof__(__builtin_align_up(ci, 1LL << 40)) g16;
__typeof__(__builtin_align_up((char)1, 256)) g17;
__typeof__(__builtin_align_up(ci, 1)) g18;
__typeof__(__builtin_is_aligned(ci, 1)) g19;
__typeof__(__builtin_align_up(ci, *ip)) g20;
__typeof__(__builtin_align_up(ip)) g21;

// They fold for an integer.
_Static_assert(__builtin_align_up(5, 4) == 8, "");
_Static_assert(__builtin_align_down(15u, 4) == 12, "");
_Static_assert(__builtin_is_aligned(16, 8), "");
_Static_assert(!__builtin_is_aligned(12, 8), "");
_Static_assert(__builtin_align_up((signed char)127, 2) == -128, "");
int h1[__builtin_align_up(5, 4)];
_Static_assert(sizeof h1 == 8 * sizeof(int), "");
_Static_assert(__builtin_align_up(sh, 4) == 0, "");
_Static_assert(__builtin_is_aligned(ip, 4), "");

// The others whose type string gives no type are not supported yet: no type, no constant.
typedef __typeof__(__builtin_reduce_add(1)) N1; typedef struct Z N1;
int n2 = sizeof(__builtin_elementwise_abs(1));
_Static_assert(__builtin_reduce_max(1), "");
int n3[sizeof(__scoped_atomic_load_n(ip, 0, 0))];
__typeof__(__builtin_shufflevector(1, 2)) n4;
// Those whose type string gives a type keep it.
typedef __typeof__(__builtin_isnan(1.0)) K1; typedef struct Z K1;
typedef __typeof__(__builtin_add_overflow(1, 2, ip)) K2; typedef struct Z K2;
typedef __typeof__(__builtin_assume_aligned(ip, 8)) K3; typedef struct Z K3;

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:33:65: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_load_n(ip, 0))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:33:44: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:34:66: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_load_n(cip, 0))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:34:45: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:35:66: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_load_n(vip, 0))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:35:45: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:36:65: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_load_n(pp, 0))' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:36:44: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:37:67: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_load(ip, ip, 0))' (aka 'void'))
// CHECK-NEXT: {{.*}}.c:37:46: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:38:69: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_store_n(ip, 1, 0))' (aka 'void'))
// CHECK-NEXT: {{.*}}.c:38:48: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:39:68: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_store(bp, bp, 0))' (aka 'void'))
// CHECK-NEXT: {{.*}}.c:39:47: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:40:72: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_exchange_n(lp, 1, 0))' (aka 'long'))
// CHECK-NEXT: {{.*}}.c:40:51: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:41:75: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_exchange(ip, ip, ip, 0))' (aka 'void'))
// CHECK-NEXT: {{.*}}.c:41:54: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:42:91: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_compare_exchange_n(ip, ip, 1, 0, 0, 0))' (aka '_Bool'))
// CHECK-NEXT: {{.*}}.c:42:69: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:43:90: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_compare_exchange(bp, bp, bp, 0, 0, 0))' (aka '_Bool'))
// CHECK-NEXT: {{.*}}.c:43:68: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:44:72: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_fetch_add(fp, 1, 0))' (aka 'float'))
// CHECK-NEXT: {{.*}}.c:44:50: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:45:72: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_add_fetch(pp, 1, 0))' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:45:50: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:46:72: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_fetch_max(dp, 1, 0))' (aka 'double'))
// CHECK-NEXT: {{.*}}.c:46:50: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:47:73: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_nand_fetch(ep, 1, 0))' (aka 'enum E'))
// CHECK-NEXT: {{.*}}.c:47:51: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:48:73: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_fetch_add(cdp, 1, 0))' (aka '_Complex double'))
// CHECK-NEXT: {{.*}}.c:48:51: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:49:72: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_test_and_set(ip, 0))' (aka '_Bool'))
// CHECK-NEXT: {{.*}}.c:49:50: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:50:72: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_is_lock_free(4, ip))' (aka '_Bool'))
// CHECK-NEXT: {{.*}}.c:50:50: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:51:66: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_load_n(qp, 0))' (aka '__int128'))
// CHECK-NEXT: {{.*}}.c:51:44: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:52:20: error: address argument to atomic operation must be a pointer to integer, pointer or supported floating point type ('long double *' invalid)
// CHECK-NEXT: {{.*}}.c:53:75: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_fetch_add(boolp, 1, 0))' (aka '_Bool'))
// CHECK-NEXT: {{.*}}.c:53:53: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:56:12: error: address argument to atomic builtin must be a pointer ('int' invalid)
// CHECK-NEXT: {{.*}}.c:57:12: error: address argument to atomic builtin must be a pointer ('int' invalid)
// CHECK-NEXT: {{.*}}.c:58:12: error: address argument to atomic operation must be a pointer to integer or pointer ('float *' invalid)
// CHECK-NEXT: {{.*}}.c:59:12: error: address argument to atomic operation must be a pointer to integer or pointer ('struct S *' invalid)
// CHECK-NEXT: {{.*}}.c:60:12: error: address argument to atomic operation must be a pointer to a trivially-copyable type ('struct S *' invalid)
// CHECK-NEXT: {{.*}}.c:61:12: error: address argument to atomic operation must be a pointer to a trivially-copyable type ('void *' invalid)
// CHECK-NEXT: {{.*}}.c:62:12: error: address argument to atomic operation must be a pointer to integer, pointer or supported floating point type ('void *' invalid)
// CHECK-NEXT: {{.*}}.c:63:12: error: address argument to atomic operation must be a pointer to integer ('int **' invalid)
// CHECK-NEXT: {{.*}}.c:64:12: error: address argument to atomic operation must be a pointer to integer ('float *' invalid)
// CHECK-NEXT: {{.*}}.c:65:12: error: address argument to atomic operation must be a pointer to integer or supported floating point type ('int **' invalid)
// CHECK-NEXT: {{.*}}.c:66:12: error: address argument to atomic operation must be a pointer to integer or supported floating point type ('_Complex int *' invalid)
// CHECK-NEXT: {{.*}}.c:67:12: error: address argument to atomic operation must be a pointer to non-const type ('const int *' invalid)
// CHECK-NEXT: {{.*}}.c:68:12: error: address argument to atomic operation must be a pointer to non-const type ('const int *' invalid)
// CHECK-NEXT: {{.*}}.c:69:28: error: too few arguments to function call, expected 2, have 0
// CHECK-NEXT: {{.*}}.c:70:30: error: too few arguments to function call, expected 2, have 1
// CHECK-NEXT: {{.*}}.c:71:35: error: too many arguments to function call, expected 2, have 3
// CHECK-NEXT: {{.*}}.c:72:32: error: too few arguments to function call, expected 3, have 2
// CHECK-NEXT: {{.*}}.c:73:55: error: too few arguments to function call, expected 6, have 5
// CHECK-NEXT: {{.*}}.c:76:70: error: typedef redefinition with different types ('struct Z' vs 'typeof (__sync_fetch_and_add_4(ip, 1))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:76:49: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:77:70: error: typedef redefinition with different types ('struct Z' vs 'typeof (__sync_fetch_and_add_4(ep, 1))' (aka 'enum E'))
// CHECK-NEXT: {{.*}}.c:77:49: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:78:70: error: typedef redefinition with different types ('struct Z' vs 'typeof (__sync_fetch_and_add_16(qp, 1))' (aka '__int128'))
// CHECK-NEXT: {{.*}}.c:78:49: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:79:72: error: typedef redefinition with different types ('struct Z' vs 'typeof (__sync_fetch_and_add_8(lp, 1))' (aka 'long'))
// CHECK-NEXT: {{.*}}.c:79:51: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:80:66: error: typedef redefinition with different types ('struct Z' vs 'typeof (__sync_lock_release_4(ip))' (aka 'void'))
// CHECK-NEXT: {{.*}}.c:80:45: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:81:81: error: typedef redefinition with different types ('struct Z' vs 'typeof (__sync_bool_compare_and_swap_8(lp, 1, 2))' (aka '_Bool'))
// CHECK-NEXT: {{.*}}.c:81:60: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:82:80: error: typedef redefinition with different types ('struct Z' vs 'typeof (__sync_val_compare_and_swap_8(pp, 0, 0))' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:82:59: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:83:75: error: typedef redefinition with different types ('struct Z' vs 'typeof (__sync_lock_test_and_set_4(vip, 1))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:83:54: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:84:64: error: typedef redefinition with different types ('struct Z' vs 'typeof (__sync_swap_1(boolp, 1))' (aka '_Bool'))
// CHECK-NEXT: {{.*}}.c:84:43: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:85:77: error: typedef redefinition with different types ('struct Z' vs 'typeof (__sync_add_and_fetch_4(ip, 1, 2, 3))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:85:55: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:86:64: error: typedef redefinition with different types ('struct Z' vs 'typeof (__sync_synchronize())' (aka 'void'))
// CHECK-NEXT: {{.*}}.c:86:42: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:89:12: error: address argument to atomic builtin must be a pointer ('int' invalid)
// CHECK-NEXT: {{.*}}.c:90:12: error: address argument to atomic builtin must be a pointer to integer or pointer ('float *' invalid)
// CHECK-NEXT: {{.*}}.c:91:12: error: address argument to atomic builtin must be a pointer to integer or pointer ('char (*)[3]' invalid)
// CHECK-NEXT: {{.*}}.c:92:12: error: address argument to atomic builtin must be a pointer to integer or pointer ('struct B *' invalid)
// CHECK-NEXT: {{.*}}.c:93:12: error: address argument to atomic builtin must be a pointer to integer or pointer ('void *' invalid)
// CHECK-NEXT: {{.*}}.c:94:12: error: address argument to atomic builtin cannot be const-qualified ('const int *' invalid)
// CHECK-NEXT: {{.*}}.c:95:33: error: too few arguments to function call, expected at least 1, have 0
// CHECK-NEXT: {{.*}}.c:96:35: error: too few arguments to function call, expected at least 2, have 1
// CHECK-NEXT: {{.*}}.c:97:12: error: address argument to atomic builtin must be a pointer to integer or pointer ('double *' invalid)
// CHECK-NEXT: {{.*}}.c:98:45: error: too few arguments to function call, expected at least 3, have 2
// CHECK-NEXT: {{.*}}.c:99:32: error: too few arguments to function call, expected at least 1, have 0
// CHECK-NEXT: {{.*}}.c:102:12: error: address argument to atomic operation must be a pointer to _Atomic type ('int *' invalid)
// CHECK-NEXT: {{.*}}.c:103:12: error: address argument to atomic builtin must be a pointer ('int' invalid)
// CHECK-NEXT: {{.*}}.c:104:32: error: too few arguments to function call, expected 2, have 1
// CHECK-NEXT: {{.*}}.c:105:61: error: too few arguments to function call, expected 5, have 4
// CHECK-NEXT: {{.*}}.c:106:41: error: too many arguments to function call, expected 3, have 4
// CHECK-NEXT: {{.*}}.c:109:65: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_launder(cip))' (aka 'const int *'))
// CHECK-NEXT: {{.*}}.c:109:44: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:110:64: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_launder(bp))' (aka 'struct B *'))
// CHECK-NEXT: {{.*}}.c:110:43: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:111:65: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_launder(arr))' (aka 'char *'))
// CHECK-NEXT: {{.*}}.c:111:44: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:112:12: error: non-pointer argument to '__builtin_launder' is not allowed
// CHECK-NEXT: {{.*}}.c:113:12: error: function pointer argument to '__builtin_launder' is not allowed
// CHECK-NEXT: {{.*}}.c:114:12: error: void pointer argument to '__builtin_launder' is not allowed
// CHECK-NEXT: {{.*}}.c:115:12: error: incomplete type 'struct S' where a complete type is required
// CHECK-NEXT: {{.*}}.c:20:8: note: forward declaration of 'struct S'
// CHECK-NEXT: {{.*}}.c:116:30: error: too few arguments to function call, expected 1, have 0
// CHECK-NEXT: {{.*}}.c:117:34: error: too many arguments to function call, expected 1, have 2
// CHECK-NEXT: {{.*}}.c:120:68: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_align_up(ip, 4))' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:120:47: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:121:70: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_align_down(ci, 4))' (aka 'const int'))
// CHECK-NEXT: {{.*}}.c:121:49: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:122:68: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_align_up(vl, 4))' (aka 'volatile long'))
// CHECK-NEXT: {{.*}}.c:122:47: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:123:69: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_align_up(arr, 4))' (aka 'char *'))
// CHECK-NEXT: {{.*}}.c:123:48: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:124:68: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_align_up(sh, 2))' (aka 'short'))
// CHECK-NEXT: {{.*}}.c:124:47: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:125:70: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_is_aligned(vp, 8))' (aka '_Bool'))
// CHECK-NEXT: {{.*}}.c:125:49: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:126:31: error: operand of type 'double' where arithmetic or pointer type is required
// CHECK-NEXT: {{.*}}.c:127:31: error: operand of type 'void (void)' where arithmetic or pointer type is required
// CHECK-NEXT: {{.*}}.c:128:31: error: operand of type '_Bool' where arithmetic or pointer type is required
// CHECK-NEXT: {{.*}}.c:129:33: error: operand of type 'enum E' where arithmetic or pointer type is required
// CHECK-NEXT: {{.*}}.c:130:37: error: used type 'double' where integer is required
// CHECK-NEXT: {{.*}}.c:131:37: error: used type '_Bool' where integer is required
// CHECK-NEXT: {{.*}}.c:132:35: error: requested alignment is not a power of 2
// CHECK-NEXT: {{.*}}.c:133:35: error: requested alignment must be 1 or greater
// CHECK-NEXT: {{.*}}.c:134:35: error: requested alignment must be 1 or greater
// CHECK-NEXT: {{.*}}.c:135:39: error: requested alignment must be 2147483648 or smaller
// CHECK-NEXT: {{.*}}.c:136:40: error: requested alignment must be 128 or smaller
// CHECK-NEXT: {{.*}}.c:137:35: warning: aligning a value to 1 byte is a no-op
// CHECK-NEXT: {{.*}}.c:138:37: warning: the result of checking whether a value is aligned to 1 byte is always true
// CHECK-NEXT: {{.*}}.c:140:33: error: too few arguments to function call, expected 2, have 1
// CHECK-NEXT: {{.*}}.c:150:35: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:151:37: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:154:20: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:155:17: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:156:16: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:157:15: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:158:12: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:160:63: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_isnan(1.))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:160:42: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:161:75: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_add_overflow(1, 2, ip))' (aka '_Bool'))
// CHECK-NEXT: {{.*}}.c:161:54: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:162:74: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_assume_aligned(ip, 8))' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:162:53: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=aarch64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:33:65: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_load_n(ip, 0))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:33:44: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:34:66: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_load_n(cip, 0))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:34:45: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:35:66: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_load_n(vip, 0))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:35:45: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:36:65: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_load_n(pp, 0))' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:36:44: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:37:67: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_load(ip, ip, 0))' (aka 'void'))
// CHECK-NEXT: {{.*}}.c:37:46: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:38:69: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_store_n(ip, 1, 0))' (aka 'void'))
// CHECK-NEXT: {{.*}}.c:38:48: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:39:68: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_store(bp, bp, 0))' (aka 'void'))
// CHECK-NEXT: {{.*}}.c:39:47: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:40:72: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_exchange_n(lp, 1, 0))' (aka 'long'))
// CHECK-NEXT: {{.*}}.c:40:51: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:41:75: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_exchange(ip, ip, ip, 0))' (aka 'void'))
// CHECK-NEXT: {{.*}}.c:41:54: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:42:91: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_compare_exchange_n(ip, ip, 1, 0, 0, 0))' (aka '_Bool'))
// CHECK-NEXT: {{.*}}.c:42:69: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:43:90: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_compare_exchange(bp, bp, bp, 0, 0, 0))' (aka '_Bool'))
// CHECK-NEXT: {{.*}}.c:43:68: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:44:72: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_fetch_add(fp, 1, 0))' (aka 'float'))
// CHECK-NEXT: {{.*}}.c:44:50: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:45:72: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_add_fetch(pp, 1, 0))' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:45:50: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:46:72: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_fetch_max(dp, 1, 0))' (aka 'double'))
// CHECK-NEXT: {{.*}}.c:46:50: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:47:73: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_nand_fetch(ep, 1, 0))' (aka 'enum E'))
// CHECK-NEXT: {{.*}}.c:47:51: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:48:73: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_fetch_add(cdp, 1, 0))' (aka '_Complex double'))
// CHECK-NEXT: {{.*}}.c:48:51: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:49:72: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_test_and_set(ip, 0))' (aka '_Bool'))
// CHECK-NEXT: {{.*}}.c:49:50: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:50:72: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_is_lock_free(4, ip))' (aka '_Bool'))
// CHECK-NEXT: {{.*}}.c:50:50: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:51:66: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_load_n(qp, 0))' (aka '__int128'))
// CHECK-NEXT: {{.*}}.c:51:44: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:52:73: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_fetch_add(ldp, 1, 0))' (aka 'long double'))
// CHECK-NEXT: {{.*}}.c:52:51: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:53:75: error: typedef redefinition with different types ('struct Z' vs 'typeof (__atomic_fetch_add(boolp, 1, 0))' (aka '_Bool'))
// CHECK-NEXT: {{.*}}.c:53:53: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:56:12: error: address argument to atomic builtin must be a pointer ('int' invalid)
// CHECK-NEXT: {{.*}}.c:57:12: error: address argument to atomic builtin must be a pointer ('int' invalid)
// CHECK-NEXT: {{.*}}.c:58:12: error: address argument to atomic operation must be a pointer to integer or pointer ('float *' invalid)
// CHECK-NEXT: {{.*}}.c:59:12: error: address argument to atomic operation must be a pointer to integer or pointer ('struct S *' invalid)
// CHECK-NEXT: {{.*}}.c:60:12: error: address argument to atomic operation must be a pointer to a trivially-copyable type ('struct S *' invalid)
// CHECK-NEXT: {{.*}}.c:61:12: error: address argument to atomic operation must be a pointer to a trivially-copyable type ('void *' invalid)
// CHECK-NEXT: {{.*}}.c:62:12: error: address argument to atomic operation must be a pointer to integer, pointer or supported floating point type ('void *' invalid)
// CHECK-NEXT: {{.*}}.c:63:12: error: address argument to atomic operation must be a pointer to integer ('int **' invalid)
// CHECK-NEXT: {{.*}}.c:64:12: error: address argument to atomic operation must be a pointer to integer ('float *' invalid)
// CHECK-NEXT: {{.*}}.c:65:12: error: address argument to atomic operation must be a pointer to integer or supported floating point type ('int **' invalid)
// CHECK-NEXT: {{.*}}.c:66:12: error: address argument to atomic operation must be a pointer to integer or supported floating point type ('_Complex int *' invalid)
// CHECK-NEXT: {{.*}}.c:67:12: error: address argument to atomic operation must be a pointer to non-const type ('const int *' invalid)
// CHECK-NEXT: {{.*}}.c:68:12: error: address argument to atomic operation must be a pointer to non-const type ('const int *' invalid)
// CHECK-NEXT: {{.*}}.c:69:28: error: too few arguments to function call, expected 2, have 0
// CHECK-NEXT: {{.*}}.c:70:30: error: too few arguments to function call, expected 2, have 1
// CHECK-NEXT: {{.*}}.c:71:35: error: too many arguments to function call, expected 2, have 3
// CHECK-NEXT: {{.*}}.c:72:32: error: too few arguments to function call, expected 3, have 2
// CHECK-NEXT: {{.*}}.c:73:55: error: too few arguments to function call, expected 6, have 5
// CHECK-NEXT: {{.*}}.c:76:70: error: typedef redefinition with different types ('struct Z' vs 'typeof (__sync_fetch_and_add_4(ip, 1))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:76:49: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:77:70: error: typedef redefinition with different types ('struct Z' vs 'typeof (__sync_fetch_and_add_4(ep, 1))' (aka 'enum E'))
// CHECK-NEXT: {{.*}}.c:77:49: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:78:70: error: typedef redefinition with different types ('struct Z' vs 'typeof (__sync_fetch_and_add_16(qp, 1))' (aka '__int128'))
// CHECK-NEXT: {{.*}}.c:78:49: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:79:72: error: typedef redefinition with different types ('struct Z' vs 'typeof (__sync_fetch_and_add_8(lp, 1))' (aka 'long'))
// CHECK-NEXT: {{.*}}.c:79:51: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:80:66: error: typedef redefinition with different types ('struct Z' vs 'typeof (__sync_lock_release_4(ip))' (aka 'void'))
// CHECK-NEXT: {{.*}}.c:80:45: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:81:81: error: typedef redefinition with different types ('struct Z' vs 'typeof (__sync_bool_compare_and_swap_8(lp, 1, 2))' (aka '_Bool'))
// CHECK-NEXT: {{.*}}.c:81:60: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:82:80: error: typedef redefinition with different types ('struct Z' vs 'typeof (__sync_val_compare_and_swap_8(pp, 0, 0))' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:82:59: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:83:75: error: typedef redefinition with different types ('struct Z' vs 'typeof (__sync_lock_test_and_set_4(vip, 1))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:83:54: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:84:64: error: typedef redefinition with different types ('struct Z' vs 'typeof (__sync_swap_1(boolp, 1))' (aka '_Bool'))
// CHECK-NEXT: {{.*}}.c:84:43: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:85:77: error: typedef redefinition with different types ('struct Z' vs 'typeof (__sync_add_and_fetch_4(ip, 1, 2, 3))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:85:55: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:86:64: error: typedef redefinition with different types ('struct Z' vs 'typeof (__sync_synchronize())' (aka 'void'))
// CHECK-NEXT: {{.*}}.c:86:42: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:89:12: error: address argument to atomic builtin must be a pointer ('int' invalid)
// CHECK-NEXT: {{.*}}.c:90:12: error: address argument to atomic builtin must be a pointer to integer or pointer ('float *' invalid)
// CHECK-NEXT: {{.*}}.c:91:12: error: address argument to atomic builtin must be a pointer to integer or pointer ('char (*)[3]' invalid)
// CHECK-NEXT: {{.*}}.c:92:12: error: address argument to atomic builtin must be a pointer to integer or pointer ('struct B *' invalid)
// CHECK-NEXT: {{.*}}.c:93:12: error: address argument to atomic builtin must be a pointer to integer or pointer ('void *' invalid)
// CHECK-NEXT: {{.*}}.c:94:12: error: address argument to atomic builtin cannot be const-qualified ('const int *' invalid)
// CHECK-NEXT: {{.*}}.c:95:33: error: too few arguments to function call, expected at least 1, have 0
// CHECK-NEXT: {{.*}}.c:96:35: error: too few arguments to function call, expected at least 2, have 1
// CHECK-NEXT: {{.*}}.c:97:12: error: address argument to atomic builtin must be a pointer to integer or pointer ('double *' invalid)
// CHECK-NEXT: {{.*}}.c:98:45: error: too few arguments to function call, expected at least 3, have 2
// CHECK-NEXT: {{.*}}.c:99:32: error: too few arguments to function call, expected at least 1, have 0
// CHECK-NEXT: {{.*}}.c:102:12: error: address argument to atomic operation must be a pointer to _Atomic type ('int *' invalid)
// CHECK-NEXT: {{.*}}.c:103:12: error: address argument to atomic builtin must be a pointer ('int' invalid)
// CHECK-NEXT: {{.*}}.c:104:32: error: too few arguments to function call, expected 2, have 1
// CHECK-NEXT: {{.*}}.c:105:61: error: too few arguments to function call, expected 5, have 4
// CHECK-NEXT: {{.*}}.c:106:41: error: too many arguments to function call, expected 3, have 4
// CHECK-NEXT: {{.*}}.c:109:65: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_launder(cip))' (aka 'const int *'))
// CHECK-NEXT: {{.*}}.c:109:44: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:110:64: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_launder(bp))' (aka 'struct B *'))
// CHECK-NEXT: {{.*}}.c:110:43: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:111:65: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_launder(arr))' (aka 'char *'))
// CHECK-NEXT: {{.*}}.c:111:44: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:112:12: error: non-pointer argument to '__builtin_launder' is not allowed
// CHECK-NEXT: {{.*}}.c:113:12: error: function pointer argument to '__builtin_launder' is not allowed
// CHECK-NEXT: {{.*}}.c:114:12: error: void pointer argument to '__builtin_launder' is not allowed
// CHECK-NEXT: {{.*}}.c:115:12: error: incomplete type 'struct S' where a complete type is required
// CHECK-NEXT: {{.*}}.c:20:8: note: forward declaration of 'struct S'
// CHECK-NEXT: {{.*}}.c:116:30: error: too few arguments to function call, expected 1, have 0
// CHECK-NEXT: {{.*}}.c:117:34: error: too many arguments to function call, expected 1, have 2
// CHECK-NEXT: {{.*}}.c:120:68: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_align_up(ip, 4))' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:120:47: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:121:70: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_align_down(ci, 4))' (aka 'const int'))
// CHECK-NEXT: {{.*}}.c:121:49: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:122:68: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_align_up(vl, 4))' (aka 'volatile long'))
// CHECK-NEXT: {{.*}}.c:122:47: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:123:69: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_align_up(arr, 4))' (aka 'char *'))
// CHECK-NEXT: {{.*}}.c:123:48: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:124:68: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_align_up(sh, 2))' (aka 'short'))
// CHECK-NEXT: {{.*}}.c:124:47: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:125:70: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_is_aligned(vp, 8))' (aka '_Bool'))
// CHECK-NEXT: {{.*}}.c:125:49: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:126:31: error: operand of type 'double' where arithmetic or pointer type is required
// CHECK-NEXT: {{.*}}.c:127:31: error: operand of type 'void (void)' where arithmetic or pointer type is required
// CHECK-NEXT: {{.*}}.c:128:31: error: operand of type '_Bool' where arithmetic or pointer type is required
// CHECK-NEXT: {{.*}}.c:129:33: error: operand of type 'enum E' where arithmetic or pointer type is required
// CHECK-NEXT: {{.*}}.c:130:37: error: used type 'double' where integer is required
// CHECK-NEXT: {{.*}}.c:131:37: error: used type '_Bool' where integer is required
// CHECK-NEXT: {{.*}}.c:132:35: error: requested alignment is not a power of 2
// CHECK-NEXT: {{.*}}.c:133:35: error: requested alignment must be 1 or greater
// CHECK-NEXT: {{.*}}.c:134:35: error: requested alignment must be 1 or greater
// CHECK-NEXT: {{.*}}.c:135:39: error: requested alignment must be 2147483648 or smaller
// CHECK-NEXT: {{.*}}.c:136:40: error: requested alignment must be 128 or smaller
// CHECK-NEXT: {{.*}}.c:137:35: warning: aligning a value to 1 byte is a no-op
// CHECK-NEXT: {{.*}}.c:138:37: warning: the result of checking whether a value is aligned to 1 byte is always true
// CHECK-NEXT: {{.*}}.c:140:33: error: too few arguments to function call, expected 2, have 1
// CHECK-NEXT: {{.*}}.c:150:35: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:151:37: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:154:20: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:155:17: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:156:16: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:157:15: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:158:12: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:160:63: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_isnan(1.))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:160:42: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:161:75: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_add_overflow(1, 2, ip))' (aka '_Bool'))
// CHECK-NEXT: {{.*}}.c:161:54: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:162:74: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_assume_aligned(ip, 8))' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:162:53: note: previous definition is here
// CHECK-NEXT: {{^}}END{{$}}
