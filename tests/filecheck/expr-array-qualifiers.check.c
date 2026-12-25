// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The qualifiers of an array type are those of its elements. Pointers to arrays that differ in them alone
// are compared and subtracted, `?:` and overload resolution take them over to `void`, and what an
// assignment says or suggests looks through them.
// clang-format off
typedef int A[2]; typedef const int CA[2]; struct Q; extern int cond;
extern int (*p)[2]; extern const int (*cp)[2]; extern volatile int (*vp)[2]; extern const int (*cp3)[3]; extern const int (*cpu)[];
extern int (*pm)[2][3]; extern const int (*cpm)[2][3]; extern const A *ca; extern int a[2]; extern const int c[2]; extern void *v; extern const void *cv;

int compare1 = sizeof(p == cp3);
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:25: warning: comparison of distinct pointer types ('int (*)[2]' and 'const int (*)[3]'){{$}}
int compare2 = sizeof(p == cp) + sizeof(cp < vp) + sizeof(pm != cpm) + sizeof(p == cpu);
int difference1 = sizeof(cp - p) + sizeof(p - vp) + sizeof(pm - cpm);
int difference2 = sizeof(cp3 - p);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: 'const int (*)[3]' and 'int (*)[2]' are not pointers to compatible types{{$}}
static const int x[2] = {1, 2};
_Static_assert(&x == (int (*)[2])&x, ""); int distance = (const int (*)[2])&x + 1 - (int (*)[2])&x;

_Static_assert(__builtin_types_compatible_p(int[2], const int[2]), "");
_Static_assert(__builtin_types_compatible_p(const A, CA), "");
_Static_assert(__builtin_types_compatible_p(volatile A[3], const int[][2]), "");
_Static_assert(!__builtin_types_compatible_p(int[2], const int[3]), "");
_Static_assert(!__builtin_types_compatible_p(int (*)[2], const int (*)[2]), "");
int cast = (*(int (*)[2])&x)[1];
int cast3 = (*(int (*)[3])&x)[1];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: initializer element is not a compile-time constant{{$}}

int conditional1 = _Generic(cond ? cp : v, struct Q *: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: controlling expression type 'const void *' not compatible with any generic association type{{$}}
int conditional2 = _Generic(cond ? v : cpm, struct Q *: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: controlling expression type 'const void *' not compatible with any generic association type{{$}}
int conditional3 = _Generic(cond ? vp : cv, struct Q *: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: controlling expression type 'const volatile void *' not compatible with any generic association type{{$}}
int conditional4 = _Generic(cond ? ca : p, const int (*)[2]: 1) + _Generic(cond ? p : ca, const int (*)[2]: 1);
int conditional5 = _Generic(cond ? cp : p, struct Q *: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: pointer type mismatch ('const int (*)[2]' and 'int (*)[2]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: controlling expression type 'void *' not compatible with any generic association type{{$}}

int assign1 = sizeof(cp = a);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: incompatible pointer types assigning to 'const int (*)[2]' from 'int[2]'; take the address with &{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: warning: expression with side effects has no effect in an unevaluated context{{$}}
int assign2 = sizeof(p = c);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: incompatible pointer types assigning to 'int (*)[2]' from 'const int[2]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: warning: expression with side effects has no effect in an unevaluated context{{$}}
int assign3 = sizeof(cp = &p);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: incompatible pointer types assigning to 'const int (*)[2]' from 'int (**)[2]'; remove &{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: warning: expression with side effects has no effect in an unevaluated context{{$}}
int assign4 = sizeof(p = &cp);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: incompatible pointer types assigning to 'int (*)[2]' from 'const int (**)[2]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: warning: expression with side effects has no effect in an unevaluated context{{$}}
extern int (**pp)[2]; extern const int (**cpp)[2]; extern const int (**cpp3)[3];
int assign5 = sizeof(pp = cpp);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: assigning to 'int (**)[2]' from 'const int (**)[2]' discards qualifiers in nested pointer types{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: warning: expression with side effects has no effect in an unevaluated context{{$}}
int assign6 = sizeof(pp = cpp3);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: incompatible pointer types assigning to 'int (**)[2]' from 'const int (**)[3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: warning: expression with side effects has no effect in an unevaluated context{{$}}
int assign7 = sizeof(cp = pp);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: incompatible pointer types assigning to 'const int (*)[2]' from 'int (**)[2]'; dereference with *{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: warning: expression with side effects has no effect in an unevaluated context{{$}}

void f(void *) __attribute__((overloadable)); void f(const void *) __attribute__((overloadable));
void g(const void *) __attribute__((overloadable)); void g(volatile void *) __attribute__((overloadable));
int call1 = sizeof(f(cp), 1) + sizeof(f(p), 1) + sizeof(g(cp), 1) + sizeof(g(vp), 1);
int call2 = sizeof(g(p), 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: call to 'g' is ambiguous{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:6: note: candidate function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:58: note: candidate function{{$}}
void h(void *) __attribute__((overloadable)); void h(const int *) __attribute__((overloadable));
int call3 = sizeof(h(cp), 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: call to 'h' is ambiguous{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:6: note: candidate function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:52: note: candidate function{{$}}
void k(int (**)[2], int) __attribute__((overloadable)); void k(struct Q *, int, int) __attribute__((overloadable));
int call4 = sizeof(k(cpp, 1), 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: no matching function for call to 'k'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:6: note: candidate function not viable: no known conversion from 'const int (**)[2]' to 'int (**)[2]' for 1st argument; dereference the argument with *{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:62: note: candidate function not viable: requires 3 arguments, but 2 were provided{{$}}
// CHECK-NEXT: END
