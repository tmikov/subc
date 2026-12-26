// RUN: %subc --target=x86_64-linux-gnu -fsyntax-only %s
// RUN: %subc --target=x86_64-linux-gnu -fsyntax-only -DQUALIFIER %s
// RUN: %subc --target=aarch64-linux-gnu -fsyntax-only %s
// RUN: %subc --target=aarch64-linux-gnu -fsyntax-only -DQUALIFIER %s
// RUN: %subc --target=x86_64-apple-macos -fsyntax-only %s
// RUN: %subc --target=x86_64-apple-macos -fsyntax-only -DQUALIFIER %s
// RUN: %subc --target=arm64-apple-macos -fsyntax-only %s
// RUN: %subc --target=arm64-apple-macos -fsyntax-only -DQUALIFIER %s
// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -DERRORS %s 2>&1; } | %filecheck %s
// RUN: { ! %subc --target=aarch64-linux-gnu -fsyntax-only -DERRORS %s 2>&1; } | %filecheck %s
// RUN: { ! %subc --target=x86_64-apple-macos -fsyntax-only -DERRORS %s 2>&1; } | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -DERRORS %s 2>&1; } | %filecheck %s

// Arrays whose atomic elements a typedef aligns to more than their size. On Linux one such object
// keeps the typedef's alignment, as in GCC, and the elements of an array do not, so that the array
// is possible, as it is in Clang; the array is then aligned as the atomic type is without the
// typedef's alignment, where GCC forgets `_Atomic` as well (1 for S8 and S16). On macOS the
// typedef's alignment is lost from the start.

#define ALIGNED(n) __attribute__((aligned(n)))

typedef int A16 ALIGNED(16);
typedef struct { char a[3]; } S3 ALIGNED(8);
typedef struct { char a[8]; } S8 ALIGNED(16);
typedef struct { char a[16]; } S16 ALIGNED(32);
typedef struct { char a[32]; } S32 ALIGNED(64);

#ifndef ERRORS

#ifdef __APPLE__
#define V(linux_, macos) macos
#else
#define V(linux_, macos) linux_
#endif

#ifdef QUALIFIER
#define ATOMIC(t) _Atomic t
#else
#define ATOMIC(t) _Atomic(t)
#endif

#define SAME(e, v) _Static_assert((e) == (v), #e)
#define OFFSET(s, m, v) SAME(__builtin_offsetof(struct s, m), v)

typedef struct { char a[3]; } S3Low ALIGNED(2);
typedef S3 S3Again;

// The type T: alone, the alignment `one`; two of them, the size `size` and the alignment `align`.
#define CHECK_ELEMENT(T, one, size, align) \
  extern ATOMIC(T) single##T, array##T[2]; \
  typedef ATOMIC(T) Array##T[2]; \
  SAME(_Alignof(ATOMIC(T)), one); \
  SAME(__alignof__(single##T), one); \
  SAME(__alignof__(array##T[1]), one); \
  SAME(2 * sizeof(single##T), size); \
  SAME(sizeof(array##T), size); \
  SAME(__alignof__(array##T), align); \
  SAME(_Alignof(Array##T), align); \
  SAME(_Alignof(const Array##T), align); \
  SAME(_Alignof(const Array##T[3][2]), align); \
  SAME(sizeof(Array##T[3][2]), 6 * (size)); \
  SAME(_Alignof(__typeof__(array##T)), align); \
  struct One##T { char c; ATOMIC(T) x; }; \
  OFFSET(One##T, x, one); \
  struct Two##T { char c; ATOMIC(T) x[2]; }; \
  OFFSET(Two##T, x, align); \
  SAME(_Alignof(struct Two##T), align); \
  SAME(__alignof__(((struct Two##T *)0)->x), align); \
  struct Packed##T { char c; ATOMIC(T) x[2]; } __attribute__((packed)); \
  OFFSET(Packed##T, x, 1); \
  SAME(sizeof(struct Packed##T), 1 + (size)); \
  struct Flexible##T { char c; ATOMIC(T) x[]; }; \
  OFFSET(Flexible##T, x, align); \
  struct Empty##T { char c; ATOMIC(T) x[0]; char d; }; \
  OFFSET(Empty##T, d, align); \
  struct Nested##T { char c; const Array##T x[2]; }; \
  OFFSET(Nested##T, x, align); \
  union Union##T { char c; ATOMIC(T) x[2]; }; \
  SAME(_Alignof(union Union##T), align)

CHECK_ELEMENT(A16, V(16, 4), 8, 4);
CHECK_ELEMENT(S3, V(8, 4), V(6, 8), V(1, 4));
CHECK_ELEMENT(S3Again, V(8, 4), V(6, 8), V(1, 4));
CHECK_ELEMENT(S3Low, V(2, 4), V(6, 8), V(1, 4));
CHECK_ELEMENT(S8, V(16, 8), 16, 8);
CHECK_ELEMENT(S16, V(32, 16), 32, 16);

#pragma pack(push, 2)
struct Pack2 { char c; ATOMIC(S8) x[2]; char d; ATOMIC(S3) y[2]; };
#pragma pack(pop)
OFFSET(Pack2, x, 2);
OFFSET(Pack2, y, V(19, 20));
SAME(_Alignof(struct Pack2), 2);

// Atomic types made before the structure was complete.
typedef struct Late Late8 ALIGNED(8);
typedef ATOMIC(Late8) AtomicLate;
struct Late { char a[3]; };
struct LateMember { char c; AtomicLate x[2]; };
SAME(_Alignof(AtomicLate), V(8, 4));
OFFSET(LateMember, x, V(1, 4));
SAME(sizeof(struct LateMember), V(7, 12));

// A typedef of a qualified type.
typedef const int Const16 ALIGNED(16);
typedef _Atomic Const16 AtomicConst;
extern AtomicConst consts[2];
SAME(_Alignof(AtomicConst), V(16, 4));
SAME(__alignof__(consts), 4);

// An `aligned` typedef of the array itself, atomic or not.
typedef ATOMIC(A16) Aligned32[2] ALIGNED(32);
typedef int Aligned1[2] ALIGNED(1);
extern Aligned32 aligned32, aligned32s[1];
extern Aligned1 aligned1;
struct AlignedArrays { char c; Aligned1 low; Aligned32 high; };
SAME(_Alignof(Aligned32), 32);
SAME(__alignof__(aligned32), 32);
SAME(__alignof__(aligned32s), 32);
SAME(__alignof__(aligned1), 1);
SAME(__alignof__(((struct AlignedArrays *)0)->low), 1);
SAME(__alignof__(((struct AlignedArrays *)0)->high), 32);

// What is known of the address of an array.
int known[] = {
  __builtin_is_aligned(&arrayA16[0], 4),
  __builtin_is_aligned((ATOMIC(A16)[2]){}, 4),
  __builtin_is_aligned((Aligned32){}, 32),
};

// Parameters, of a constant and a variable length.
void f(int n, ATOMIC(A16) p[static 2], ATOMIC(A16) q[][n], ATOMIC(S3) r[*][2]);

#else

// What stays an error: elements that are not atomic, more than 16 bytes, and an alignment given to
// the atomic type itself.
typedef struct { char a[17]; } S17 ALIGNED(2);
typedef _Atomic(int) AI ALIGNED(16);
typedef _Atomic(A16) AA ALIGNED(16);
A16 a[2];
const A16 b[2];
_Atomic(S32) c[2];
_Atomic S32 d[2];
_Atomic(S17) e[2];
AI f[2];
const AI g[2];
AA h[2];
struct M { char c; _Atomic(S32) m[2]; };
void p(_Atomic(S32) q[]);
_Atomic(S32) i[2][3];
_Atomic(A16) *(*fine[2])[2];

// An address that is not known to be aligned as a single object would be.
extern _Atomic(A16) array[2];
int unknown = __builtin_is_aligned(&array[0], 8);
int unknownLiteral = __builtin_is_aligned((_Atomic(A16)[2]){}, 8);

#endif

// CHECK: {{.*}}.c:141:6: error: size of array element of type 'A16' (aka 'int') (4 bytes) isn't a multiple of its alignment (16 bytes)
// CHECK: {{.*}}.c:142:12: error: size of array element of type 'const A16' (aka 'const int') (4 bytes) isn't a multiple of its alignment (16 bytes)
// CHECK: {{.*}}.c:143:15: error: size of array element of type '_Atomic(S32)' (32 bytes) isn't a multiple of its alignment (64 bytes)
// CHECK: {{.*}}.c:144:14: error: size of array element of type '_Atomic(S32)' (32 bytes) isn't a multiple of its alignment (64 bytes)
// CHECK: {{.*}}.c:145:15: error: size of array element of type '_Atomic(S17)' (17 bytes) isn't a multiple of its alignment (2 bytes)
// CHECK: {{.*}}.c:146:5: error: size of array element of type 'AI' (aka '_Atomic(int)') (4 bytes) isn't a multiple of its alignment (16 bytes)
// CHECK: {{.*}}.c:147:11: error: size of array element of type 'const AI' (aka 'const _Atomic(int)') (4 bytes) isn't a multiple of its alignment (16 bytes)
// CHECK: {{.*}}.c:148:5: error: size of array element of type 'AA' (aka '_Atomic(A16)') (4 bytes) isn't a multiple of its alignment (16 bytes)
// CHECK: {{.*}}.c:149:34: error: size of array element of type '_Atomic(S32)' (32 bytes) isn't a multiple of its alignment (64 bytes)
// CHECK: {{.*}}.c:150:22: error: size of array element of type '_Atomic(S32)' (32 bytes) isn't a multiple of its alignment (64 bytes)
// CHECK: {{.*}}.c:151:18: error: size of array element of type '_Atomic(S32)' (32 bytes) isn't a multiple of its alignment (64 bytes)
// CHECK: {{.*}}.c:156:15: error: initializer element is not a compile-time constant
// CHECK: {{.*}}.c:157:22: error: initializer element is not a compile-time constant
// CHECK-NOT: error:
