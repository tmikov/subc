// RUN: out=$(%subc --target=x86_64-linux-gnu -fsyntax-only -DVALID -DWIDEST=8 %s 2>&1) && test -z "$out"
// RUN: out=$(%subc --target=aarch64-linux-gnu -fsyntax-only -DVALID -DWIDEST=16 %s 2>&1) && test -z "$out"
// RUN: out=$(%subc --target=arm64-apple-macos -fsyntax-only -DVALID -DWIDEST=16 %s 2>&1) && test -z "$out"
// RUN: out=$(%subc --target=x86_64-apple-macos -fsyntax-only -DVALID -DWIDEST=16 %s 2>&1) && test -z "$out"
// RUN: { for t in x86_64-linux-gnu aarch64-linux-gnu arm64-apple-macos x86_64-apple-macos; do echo "== $t"; %subc --target=$t -fsyntax-only -ferror-limit=0 %s 2>&1; done; echo END; } | grep -E "^(END|==)|^[^ ]+: (error|warning|note): " | %filecheck %s

// The lock-free builtins as constants, as Clang folds them: a size that is a power of two (or 0) up
// to the widest the target's instructions take, 8 bytes on x86-64 Linux and 16 elsewhere. With a
// pointer the answer is yes if the pointer is a null pointer constant, or the size is 1, or the
// type it points to, before the conversion to `void *`, is aligned to the size. Otherwise
// `__atomic_always_lock_free` is 0 and the other two are not constants. In Clang 18 it is 1 in two
// rows: of the size 1ull << 63, and of 8 with `ap`, for whose `int` it takes the pointer.
// clang-format off
struct S8 { int a, b; }; struct S16 { long a, b; }; struct Inc;
typedef int Aligned16 __attribute__((aligned(16))); typedef int Aligned1 __attribute__((aligned(1)));
extern char c, chars[16]; extern short sh; extern int i, ints[4], *p; extern long l; extern __int128 q;
extern struct S8 s8; extern struct S16 s16; extern Aligned16 a16; extern Aligned1 a1;
extern void *vp; extern struct Inc *ip; extern _Atomic int ai; extern _Atomic struct S8 as8;
 extern void fn(void); extern int ni; extern int *_Atomic ap;
static const int four = 4; _Alignas(16) extern char aligned;

#ifdef VALID
#define YES(e) _Static_assert(e, #e)
#define NO(e) _Static_assert(!(e), #e)

YES(__c11_atomic_is_lock_free(0)); YES(__c11_atomic_is_lock_free(1));
YES(__c11_atomic_is_lock_free(2)); YES(__c11_atomic_is_lock_free(4));
YES(__c11_atomic_is_lock_free(8)); YES(__c11_atomic_is_lock_free(WIDEST));
YES(__c11_atomic_is_lock_free(sizeof(struct S8))); YES(__c11_atomic_is_lock_free(four));

YES(__atomic_always_lock_free(0, 0)); YES(__atomic_always_lock_free(1, 0));
YES(__atomic_always_lock_free(2, 0)); YES(__atomic_always_lock_free(4, 0));
YES(__atomic_always_lock_free(8, 0)); YES(__atomic_always_lock_free(WIDEST, 0));
YES(__atomic_always_lock_free(8, (void *)0)); YES(__atomic_is_lock_free(8, 0));
YES(__atomic_is_lock_free(WIDEST, 0));
NO(__atomic_always_lock_free(3, 0)); NO(__atomic_always_lock_free(12, 0));
NO(__atomic_always_lock_free(32, 0)); NO(__atomic_always_lock_free(-1, 0));
NO(__atomic_always_lock_free(1ull << 32, 0)); NO(__atomic_always_lock_free(1ull << 63, 0));
_Static_assert(__atomic_always_lock_free(16, 0) == (WIDEST == 16), "");

// The alignment of the type pointed to.
YES(__atomic_always_lock_free(1, &c)); NO(__atomic_always_lock_free(2, &c));
YES(__atomic_always_lock_free(2, &sh)); NO(__atomic_always_lock_free(4, &sh));
YES(__atomic_always_lock_free(4, &i)); NO(__atomic_always_lock_free(8, &i));
YES(__atomic_is_lock_free(4, &i)); YES(__atomic_always_lock_free(4, p));
YES(__atomic_always_lock_free(8, &l)); NO(__atomic_always_lock_free(16, &l));
YES(__atomic_always_lock_free(WIDEST, &q)); YES(__atomic_always_lock_free(WIDEST, &a16));
NO(__atomic_always_lock_free(4, &a1)); NO(__atomic_always_lock_free(8, &s8));
YES(__atomic_always_lock_free(4, &s8)); NO(__atomic_always_lock_free(16, &s16));
YES(__atomic_always_lock_free(4, &ai)); YES(__atomic_always_lock_free(8, &as8));
YES(__atomic_always_lock_free(4, &ints)); YES(__atomic_always_lock_free(4, ints));
NO(__atomic_always_lock_free(8, ints)); NO(__atomic_always_lock_free(2, chars));
YES(__atomic_always_lock_free(4, ap)); NO(__atomic_always_lock_free(8, ap));
YES(__atomic_always_lock_free(4, ints + 1)); YES(__atomic_always_lock_free(4, &ints[1]));
NO(__atomic_always_lock_free(2, "abc")); YES(__atomic_always_lock_free(4, &fn));
NO(__atomic_always_lock_free(8, &fn)); NO(__atomic_always_lock_free(2, &aligned));

// The type as it is written, a null pointer or not; an incomplete type has no alignment.
NO(__atomic_always_lock_free(8, (int *)0)); YES(__atomic_always_lock_free(4, (int *)0));
NO(__atomic_always_lock_free(4, (void *)1)); NO(__atomic_always_lock_free(4, (void *)4));
YES(__atomic_always_lock_free(4, (int *)1)); NO(__atomic_always_lock_free(4, (void *)&i));
YES(__atomic_always_lock_free(8, (long *)&c)); NO(__atomic_always_lock_free(4, vp));
NO(__atomic_always_lock_free(0, vp)); YES(__atomic_always_lock_free(1, vp));
YES(__atomic_is_lock_free(1, vp)); NO(__atomic_always_lock_free(4, ip));
NO(__atomic_always_lock_free(4, (const void *)(int *)0));

// The pointer is not evaluated, and the size need not be a constant expression.
YES(__atomic_always_lock_free(four, &ints[ni])); YES(__atomic_is_lock_free(four, p++));
int v1[__c11_atomic_is_lock_free(4)]; enum { YES1 = __atomic_is_lock_free(4, 0) };
int v2 = __atomic_always_lock_free(8, 0) + __atomic_is_lock_free(2, 0);
struct { int f : __c11_atomic_is_lock_free(4); } v3;
_Static_assert(__builtin_constant_p(__c11_atomic_is_lock_free(4)), "");
_Static_assert(!__builtin_constant_p(__c11_atomic_is_lock_free(3)), "");

#else
int e1 = __c11_atomic_is_lock_free(3);
int e2 = __c11_atomic_is_lock_free(16);
int e3 = __c11_atomic_is_lock_free(32);
int e4 = __c11_atomic_is_lock_free(ni);
int e5 = __atomic_always_lock_free(ni, 0);
int e6 = __atomic_is_lock_free(16, 0);
int e7 = __atomic_is_lock_free(4, &c);
int e8 = __atomic_is_lock_free(4, vp);
int e9 = __atomic_is_lock_free(3, 0);
int e10 = __atomic_always_lock_free(4, 5);
_Static_assert(__c11_atomic_is_lock_free(3), "");
_Static_assert(__atomic_always_lock_free(3, 0), "");
_Static_assert(__atomic_is_lock_free(8, &i), "");
enum { E11 = __c11_atomic_is_lock_free(-1) };
enum { E12 = __c11_atomic_is_lock_free((unsigned long)&i) };
#endif

// CHECK: == x86_64-linux-gnu
// CHECK-NEXT: {{.*}}.c:76:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:77:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:78:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:79:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:80:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:81:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:82:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:83:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:84:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:85:40: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'const volatile void *'
// CHECK-NEXT: {{.*}}.c:86:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:87:16: error: static assertion failed due to requirement '__atomic_always_lock_free(3, 0)':
// CHECK-NEXT: {{.*}}.c:88:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:89:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:90:40: error: expression is not an integer constant expression
// CHECK-NEXT: == aarch64-linux-gnu
// CHECK-NEXT: {{.*}}.c:76:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:78:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:79:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:80:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:82:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:83:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:84:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:85:40: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'const volatile void *'
// CHECK-NEXT: {{.*}}.c:86:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:87:16: error: static assertion failed due to requirement '__atomic_always_lock_free(3, 0)':
// CHECK-NEXT: {{.*}}.c:88:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:89:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:90:40: error: expression is not an integer constant expression
// CHECK-NEXT: == arm64-apple-macos
// CHECK-NEXT: {{.*}}.c:76:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:78:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:79:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:80:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:82:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:83:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:84:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:85:40: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'const volatile void *'
// CHECK-NEXT: {{.*}}.c:86:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:87:16: error: static assertion failed due to requirement '__atomic_always_lock_free(3, 0)':
// CHECK-NEXT: {{.*}}.c:88:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:89:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:90:40: error: expression is not an integer constant expression
// CHECK-NEXT: == x86_64-apple-macos
// CHECK-NEXT: {{.*}}.c:76:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:78:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:79:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:80:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:82:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:83:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:84:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:85:40: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'const volatile void *'
// CHECK-NEXT: {{.*}}.c:86:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:87:16: error: static assertion failed due to requirement '__atomic_always_lock_free(3, 0)':
// CHECK-NEXT: {{.*}}.c:88:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:89:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:90:40: error: expression is not an integer constant expression
// CHECK-NEXT: END
