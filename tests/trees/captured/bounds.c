int f(int n, int m) {
  typedef int A[n][m];
  typedef int (*P)[n];
  typedef __typeof__(int[n]) T;
  return sizeof(int[n][m]) + sizeof(int (*)[n]) + sizeof(A) + sizeof(__typeof__(int[n]));
}
int g(int n, void *p, int (*call)(int (*)[n])) {
  int row[n + 1];
  int (*rows)[n] = p;
  __typeof__(int[n]) same;
  __typeof__(n + 1) sum = sizeof(__typeof__(n + 1));
  return row[0] + same[0] + sum + call(rows) + ((int (*)[n])p)[0][0];
}
