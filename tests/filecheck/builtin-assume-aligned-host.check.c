// RUN: { %subc -ferror-limit=0 -fsyntax-only --target=aarch64-linux-gnu %s 2>&1 || test $? = 1; } | %filecheck %s
//
// An alignment whose value depends on a type of the target that this host may not have (`long
// double` of AArch64): the error, if there is one, is that, and not that it is no constant.

void f(char *p, int n) {
  __builtin_assume_aligned(p, n);
// CHECK: {{.*}}.c:[[@LINE-1]]:3: error: argument to '__builtin_assume_aligned' must be a constant integer
  __builtin_assume_aligned(p, 16.0L);
// CHECK: {{.*}}.c:[[@LINE-1]]:3: error: argument to '__builtin_assume_aligned' must be a constant integer
  __builtin_assume_aligned(p, (int)16.0L);
  __builtin_assume_aligned(p, __builtin_isnan(1.0L) ? 8 : 16);
  (__extension__ __builtin_assume_aligned)(p, (int)16.0L, 1);
}
// CHECK-NOT: must be a constant integer
