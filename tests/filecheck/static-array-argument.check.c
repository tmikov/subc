// An argument for a parameter `T p[static N]`: a null pointer, and an array with fewer elements,
// are Clang's warnings, given at once.
//
// RUN: { %subc --target=x86_64-linux-gnu -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s
// RUN: { %subc --target=arm64-apple-macos -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s

#define NULL ((void *)0)
#define ZERO 0
#define ID(x) take(x)
extern int two[2], three[3], unknown[], matrix[2][3];
extern const int constants[2];
extern char chars[4];
extern unsigned unsigneds[2];
extern double doubles[1];
struct S;
struct R { int a[2]; int f[]; } r, *rp;
typedef int I3[3];
int n;
void sink(int, ...);
int take(int p[static 3]);
int takeBoth(int p[static 3], int q[static 3]);
int takeN(int n, int p[static n]);
int takeChars(char p[static 8]);
int takeZero(int p[static 0]);
int takeMatrix(int p[static 2][3]);
int takeSecond(void *p, int q[static 1]);

void elements(void) {
  take(two);
// CHECK: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-11]]:14: note: callee declares array parameter as static here{{$}}
  take(three);
  take(unknown);
  take(&two[0]);
  take(two + 0);
  take((two));
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-18]]:14: note: callee declares array parameter as static here{{$}}
  take((int *)two);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-21]]:14: note: callee declares array parameter as static here{{$}}
  take((int *)(void *)two);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-24]]:14: note: callee declares array parameter as static here{{$}}
  take(*matrix);
  take(matrix[0]);
  take(rp->a);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-29]]:14: note: callee declares array parameter as static here{{$}}
  take(r.a);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-32]]:14: note: callee declares array parameter as static here{{$}}
  take(r.f);
  take((int[]){1});
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 1 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-36]]:14: note: callee declares array parameter as static here{{$}}
  take((int[]){1, 2, 3});
  take((int[3]){0});
  takeBoth(two, two);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-40]]:18: note: callee declares array parameter as static here{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-3]]:3: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-42]]:35: note: callee declares array parameter as static here{{$}}
  takeBoth(three, two);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-45]]:35: note: callee declares array parameter as static here{{$}}
  takeZero(two);
  takeMatrix(matrix);
  takeMatrix(&matrix[1]);
  takeSecond(0, two);
}

// Of another type: by the size.
void sizes(void) {
  take((int *)chars);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; is of size 4, callee requires at least 12{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-57]]:14: note: callee declares array parameter as static here{{$}}
  take((int *)doubles);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; is of size 8, callee requires at least 12{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-60]]:14: note: callee declares array parameter as static here{{$}}
  take((int *)unsigneds);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; is of size 8, callee requires at least 12{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-63]]:14: note: callee declares array parameter as static here{{$}}
  take((int *)constants);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-66]]:14: note: callee declares array parameter as static here{{$}}
  take((int *)"abc");
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; is of size 4, callee requires at least 12{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-69]]:14: note: callee declares array parameter as static here{{$}}
  take((int *)matrix);
  takeChars("abc");
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 4 elements, callee requires at least 8{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-70]]:20: note: callee declares array parameter as static here{{$}}
  takeChars(chars);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 4 elements, callee requires at least 8{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-73]]:20: note: callee declares array parameter as static here{{$}}
  takeChars("abcdefgh");
  takeChars((char *)two);
  takeChars((char *)three);
  takeMatrix((int(*)[3])two);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; is of size 8, callee requires at least 24{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-77]]:20: note: callee declares array parameter as static here{{$}}
}

void null(void) {
  take(0);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-88]]:14: note: callee declares array parameter as static here{{$}}
  take(NULL);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-91]]:14: note: callee declares array parameter as static here{{$}}
  take((int *)0);
  take((0));
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-95]]:14: note: callee declares array parameter as static here{{$}}
  take(ZERO);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-98]]:14: note: callee declares array parameter as static here{{$}}
  take(1 - 1);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:10: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-2]]:3: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-102]]:14: note: callee declares array parameter as static here{{$}}
  take('\0');
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:8: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-2]]:3: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-106]]:14: note: callee declares array parameter as static here{{$}}
  takeBoth(0, 0);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-108]]:18: note: callee declares array parameter as static here{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-3]]:3: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-110]]:35: note: callee declares array parameter as static here{{$}}
  takeBoth(two, 0);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-113]]:18: note: callee declares array parameter as static here{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-3]]:3: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-115]]:35: note: callee declares array parameter as static here{{$}}
  takeN(3, two);
  takeN(3, 0);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-118]]:22: note: callee declares array parameter as static here{{$}}
  takeZero(0);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-119]]:18: note: callee declares array parameter as static here{{$}}
  takeMatrix(0);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-121]]:20: note: callee declares array parameter as static here{{$}}
  takeSecond(0, 0);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-123]]:29: note: callee declares array parameter as static here{{$}}
}

void operands(int v) {
  int variable[v], local[2];
  take(variable);
  take(local);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-137]]:14: note: callee declares array parameter as static here{{$}}
  take(v ? two : three);
  take(v ? two : 0);
  take((v, two));
  take(_Generic(1, int: two));
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-143]]:14: note: callee declares array parameter as static here{{$}}
  take(__extension__ two);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-146]]:14: note: callee declares array parameter as static here{{$}}
  take(__builtin_choose_expr(1, two, 1));
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-149]]:14: note: callee declares array parameter as static here{{$}}
  ID(0);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-152]]:14: note: callee declares array parameter as static here{{$}}
  ID(two);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-155]]:14: note: callee declares array parameter as static here{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-16]]:9: warning: left operand of comma operator has no effect{{$}}
}

// How the parameter is written.
void parameters(int v) {
  int grouped(int(p)[static 3]);
  grouped(two);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
  int groupedWhole(int(p[static 3]));
  groupedWhole(two);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-3]]:24: note: callee declares array parameter as static here{{$}}
  int unnamed(int[static 3]);
  unnamed(two);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-3]]:18: note: callee declares array parameter as static here{{$}}
  unnamed(0);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-6]]:18: note: callee declares array parameter as static here{{$}}
  int qualified(int p[const static 3]);
  qualified(two);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-3]]:21: note: callee declares array parameter as static here{{$}}
  int qualifiedAfter(int p[static const 3]);
  qualifiedAfter(two);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-3]]:26: note: callee declares array parameter as static here{{$}}
  int variable(int p[static v]);
  variable(0);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-3]]:20: note: callee declares array parameter as static here{{$}}
  variable(two);
  int constElement(const int p[static 3]);
  constElement(two);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-3]]:30: note: callee declares array parameter as static here{{$}}
  constElement(constants);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-6]]:30: note: callee declares array parameter as static here{{$}}
  int ofArrays(I3 p[static 3]);
  ofArrays(&three);
  ofArrays(0);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-4]]:19: note: callee declares array parameter as static here{{$}}
}

// The function a call names.
void callees(int (*pointer)(int p[static 3])) {
  pointer(two);
  pointer(0);
  (*take)(two);
  (&take)(two);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-209]]:14: note: callee declares array parameter as static here{{$}}
  (take)(two);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-212]]:14: note: callee declares array parameter as static here{{$}}
  (1 ? take : take)(two);
}
int declared(int p[]);
int declared(int p[static 3]);
void declaredCalled(void) { declared(two); }
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:29: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-3]]:18: note: callee declares array parameter as static here{{$}}
int declared(int *);
void declaredCalledAgain(void) { declared(two); }
int declared(int p[static 1]);
void declaredCalledLast(void) {
  declared(two);
  declared(0);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-5]]:18: note: callee declares array parameter as static here{{$}}
}
int listed(p) int p[static 3]; { return *p; }
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int listedAfter(int p[static 3]);
int listedAfter(p) int p[static 3]; { return *p; }
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int listedBefore(int *p);
int listedBefore(p) int p[static 3]; { return *p; } int listedBefore(int p[static 3]);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-2]]:5: warning: a function declaration without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-3]]:57: note: conflicting prototype is here{{$}}
void listedCalled(void) {
  listedAfter(two);
  listedAfter(0);
  listedBefore(two);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-9]]:74: note: callee declares array parameter as static here{{$}}
  listed(two);
  listed(0);
}
// An array of arrays of variable length is one too, for Clang, and has no number of elements.
void rowsOfAny(int v) {
  extern int constant[2][3], small[1][3];
  int rows[2][v], both[v][v], first[v][3], deep[1][3][v], *pointers[1][v];
  int takeRows(int n, int p[static 2][n]);
  int takeStar(int n, int p[static 2][*]);
  int takeDeep(int n, int p[static 2][3][n]);
  int takePointers(int n, int *p[static 2][n]);
  int takePointersToRows(int n, int (*p[static 2])[n]);
  int(*toRows[1])[v];
  takeRows(3, constant);
  takeRows(3, small);
  takeRows(3, rows);
  takeRows(3, both);
  takeRows(3, first);
  takeRows(3, 0);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-13]]:27: note: callee declares array parameter as static here{{$}}
  takeStar(3, small);
  takeStar(3, NULL);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-16]]:27: note: callee declares array parameter as static here{{$}}
  takeDeep(3, deep);
  takePointers(3, pointers);
  takePointersToRows(3, toRows);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; is of size 8, callee requires at least 16{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-18]]:39: note: callee declares array parameter as static here{{$}}
  takeMatrix(rows);
  takeMatrix(both);
  takeMatrix(first);
  takeMatrix(small);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 1 elements, callee requires at least 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-275]]:20: note: callee declares array parameter as static here{{$}}
}
int unprototyped(int p[static 3]);
int unprototyped();
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-3]]:5: note: conflicting prototype is here{{$}}
void unprototypedCalled(void) {
  unprototyped(two);
  unprototyped(0);
}
int variadic(int p[static 3], ...);
void variadicCalled(void) {
  variadic(two, 0);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-4]]:18: note: callee declares array parameter as static here{{$}}
  variadic(0, two);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-7]]:18: note: callee declares array parameter as static here{{$}}
}
int chosen(int p[static 3]) __attribute__((overloadable));
int chosen(double) __attribute__((overloadable));
void chosenCalled(void) {
  chosen(two);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-5]]:16: note: callee declares array parameter as static here{{$}}
  chosen(1.0);
}
int attributed(int p[static 3]) __attribute__((nonnull));
void attributedCalled(void) {
  attributed(0);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-4]]:20: note: callee declares array parameter as static here{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-3]]:15: warning: null passed to a callee that requires a non-null argument{{$}}
  attributed((int *)0);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:22: warning: null passed to a callee that requires a non-null argument{{$}}
}

// The elements are the same but for their qualifiers, also those of the arrays in the array.
extern const int constRows[2][3];
extern const volatile int constDeep[1][2][3];
extern const short constShorts[2][3];
typedef int Row[3];
int takeIntRows(int p[static 3][3]);
int takeConstRows(const Row p[static 3]);
int takeIntDeep(int p[static 2][2][3]);
void qualifiedRows(void) {
  int plain[2][3];
  takeConstRows(plain);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-6]]:29: note: callee declares array parameter as static here{{$}}
  takeIntRows((int(*)[3])constRows);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-10]]:21: note: callee declares array parameter as static here{{$}}
  takeConstRows(constRows);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-12]]:29: note: callee declares array parameter as static here{{$}}
  takeIntDeep((void *)constDeep);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; contains 1 elements, callee requires at least 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-14]]:21: note: callee declares array parameter as static here{{$}}
  takeIntRows((void *)constShorts);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; is of size 12, callee requires at least 36{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-19]]:21: note: callee declares array parameter as static here{{$}}
  takeIntRows((void *)constDeep);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; is of size 24, callee requires at least 36{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-22]]:21: note: callee declares array parameter as static here{{$}}
  // Rows of another length are other elements.
  int pairs[4][2];
  takeIntRows((void *)pairs);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:3: warning: array argument is too small; is of size 32, callee requires at least 36{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-27]]:21: note: callee declares array parameter as static here{{$}}
}

// Reached or not, evaluated or not; twice where the operand is built twice.
void again(int v) {
  if (0)
    take(two);
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:5: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-357]]:14: note: callee declares array parameter as static here{{$}}
  sink(sizeof(take(two)));
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:15: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-360]]:14: note: callee declares array parameter as static here{{$}}
  sink(sizeof(int[take(0) + v]));
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:19: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-363]]:14: note: callee declares array parameter as static here{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-3]]:19: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-365]]:14: note: callee declares array parameter as static here{{$}}
  sink(sizeof(int[take(two) + v]));
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:19: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-368]]:14: note: callee declares array parameter as static here{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-3]]:19: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-370]]:14: note: callee declares array parameter as static here{{$}}
  __typeof__(int[take(two) + v]) x;
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:18: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-373]]:14: note: callee declares array parameter as static here{{$}}
  int y[] = {[0 ... 3] = take(0)};
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:26: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-376]]:14: note: callee declares array parameter as static here{{$}}
  sink(_Generic(1, int: 1, default: take(two)));
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:37: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-379]]:14: note: callee declares array parameter as static here{{$}}
  take(two + take(two));
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:14: warning: array argument is too small; contains 2 elements, callee requires at least 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-382]]:14: note: callee declares array parameter as static here{{$}}
}
int object[] = {[0 ... 3] = sizeof(take(0))};
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-1]]:36: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}static-array-argument.check.c:[[@LINE-386]]:14: note: callee declares array parameter as static here{{$}}
// CHECK-NEXT: END
