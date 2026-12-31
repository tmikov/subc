// Bounds with a constant value that are no constant expressions, which Apple's clang folds with
// `-std=gnu11`. vla_folded.clang-apple-21.json is no output of Apple's: it is that of LLVM's Clang
// for this text with the numbers in the place of the bounds (FOLDED in fake_tree_tools.py).
const int size = 5;
int taken(int (*rows)[size]);

int folded_types(int c) {
  const int k = 3;
  enum { ONE = 1 };
  int a[k], rows[2][k + ONE];
  int (*q)[k];
  int *const s[k];
  int h[(1, 2)];
  a[1] = h[0];
  (*q)[1] = rows[1][2];
  __extension__(a);
  q += 1;
  q ?: (int (*)[k])s;
  _Generic(0, int: q);
  __builtin_choose_expr(1, q, 0);
  return sizeof a;
}

void folded_nodes(void) {
  const int k = 3;
  typedef int T[k];
  T t, *p = &t;
  sizeof(int[k]);
  sizeof(int (*)[k]);
  sizeof(T);
}

void folded_conversions(int c) {
  const int k = 3;
  int a[k], (*q)[k] = &a;
  int (*const r)[k] = q;
  c ? r : &a;
  (int (*)[k])q;
  (int (*[1])[k]){q};
}

void folded_unknown(void) {
  const unsigned u = 3;
  int a[u];
  {
    const int size = 3;
    int b[size];
  }
}

void not_folded(int n) {
  const int k = 3;
  int a[n][k];
  a[1][2];
}
