// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only %s 2>&1; } | %filecheck %s

// Strings compared through the evaluator in arrays of 2^40 characters, most of them from holes,
// GNU ranges or the zeros after a string: their stretches are skipped at once, however long.
// Clang 18 gives the same results and errors on arrays of 4096 characters (it reads them one by
// one, without a limit on the steps).
// clang-format off
#define N (1L << 40)
static const char z1[N] = {1};
static const char z2[N] = {1};
static const char d2[N] = {1, [N - 1] = 2};
static const char ra[N] = {[0 ... N - 2] = 'a'};
static const char rb[N] = {[0 ... N / 4] = 'a', [N / 4 + 1 ... N - 3] = 'a', [N - 2] = 'b'};
static const char rc[N] = {[0 ... N / 2] = 'a', [N / 2 + 1 ... N - 2] = 'a'};
static const char rf[N] = {[0 ... N - 1] = 'a'};
static const char sa[N] = "abc";
static const char sb[N] = {'a', 'b', 'c'};
static const struct { int i; char c[N]; } st1 = {1}, st2 = {2, {0}};
struct T { char c[N]; };
static const struct T t1 = {{1}};
static const struct U { int k; struct T t; } u = {0, t1};
_Static_assert(__builtin_memcmp(z1, z2, N) == 0, "");
_Static_assert(__builtin_memcmp(z1, d2, N) == -1, "");
_Static_assert(__builtin_memcmp(d2, z1, N) == 1, "");
_Static_assert(__builtin_strcmp(ra, rc) == 0, "");
_Static_assert(__builtin_strcmp(ra, rb) == -1, "");
_Static_assert(__builtin_strncmp(ra, rb, N - 2) == 0, "");
_Static_assert(__builtin_strncmp(rb, ra, N - 1) == 1, "");
_Static_assert(__builtin_memcmp(ra, rc, N) == 0, "");
_Static_assert(__builtin_memcmp(sa, sb, N) == 0, "");
_Static_assert(__builtin_memcmp(st1.c, st2.c, N) == 0, "");
_Static_assert(__builtin_memcmp(u.t.c, t1.c, N) == 0, "");
_Static_assert(__builtin_memcmp(z1 + 1, z2 + 1, N - 1) == 0, "");
_Static_assert(__builtin_memcmp(z1, (const char[N]){1}, N) == 0, "");
_Static_assert(__builtin_memcmp((const char[N]){1}, (const char[N]){1}, N) == 0, "");
enum { E1 = __builtin_memcmp(z1, z2, N + 1) };
enum { E2 = __builtin_strcmp(rf, rf) };
enum { E3 = __builtin_strncmp(rf, rf, N + 5) };
enum { E4 = __builtin_memcmp(z1 + 1, z2, N) };

// CHECK-NOT: :{{[0-9]+}}:{{[0-9]+}}: {{error|warning}}
// CHECK: {{.*}}.c:[[@LINE-6]]:13: error: expression is not an integer constant expression
// CHECK-NEXT: enum { E1
// CHECK: {{.*}}.c:[[@LINE-7]]:13: error: expression is not an integer constant expression
// CHECK-NEXT: enum { E2
// CHECK: {{.*}}.c:[[@LINE-8]]:13: error: expression is not an integer constant expression
// CHECK-NEXT: enum { E3
// CHECK-NOT: :{{[0-9]+}}:{{[0-9]+}}: {{error|warning|note}}
