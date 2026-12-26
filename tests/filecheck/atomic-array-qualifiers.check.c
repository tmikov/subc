// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The qualifiers of an array of atomic elements are those of its elements, as in
// expr-array-qualifiers.check.c, and so are those of an array that an atomic pointer points to.
// clang-format off
typedef _Atomic int AI; typedef AI A[2]; typedef const AI CA[2]; struct Q; extern int cond;
extern A *p; extern CA *cp; extern const A *ca; extern AI a[2]; extern void *v; extern void **pv; extern A **pp; extern CA **cpp;
extern _Atomic(int (*)[2]) ap; extern _Atomic(const int (*)[2]) acp; extern int i[2]; extern int (*ip)[2];

int compare1 = sizeof(p == ip);
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:25: warning: comparison of distinct pointer types ('A *' (aka '_Atomic(int) (*)[2]') and 'int (*)[2]'){{$}}
int compare2 = sizeof(p == cp) + sizeof(ca < p) + sizeof(ap == acp) + sizeof(acp < ip);
int difference1 = sizeof(p - ip);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: 'A *' (aka '_Atomic(int) (*)[2]') and 'int (*)[2]' are not pointers to compatible types{{$}}
int difference2 = sizeof(cp - p) + sizeof(acp - ap) + sizeof(ip - acp);
_Static_assert(__builtin_types_compatible_p(A, CA) && !__builtin_types_compatible_p(CA, const int[2]), "");
int conditional1 = _Generic(cond ? cp : v, struct Q *: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: controlling expression type 'const void *' not compatible with any generic association type{{$}}
int conditional2 = _Generic(cond ? v : acp, struct Q *: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: controlling expression type 'const void *' not compatible with any generic association type{{$}}
int conditional3 = _Generic(cond ? ca : p, CA *: 1);
int assign1 = sizeof(cp = a);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: incompatible pointer types assigning to 'CA *' (aka 'const _Atomic(int) (*)[2]') from 'AI[2]' (aka '_Atomic(int)[2]'); take the address with &{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: warning: expression with side effects has no effect in an unevaluated context{{$}}
int assign2 = sizeof(acp = i);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: incompatible pointer types assigning to '_Atomic(const int (*)[2])' from 'int[2]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: warning: expression with side effects has no effect in an unevaluated context{{$}}
int assign3 = sizeof(pp = cpp);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: assigning to 'A **' (aka '_Atomic(int) (**)[2]') from 'CA **' (aka 'const _Atomic(int) (**)[2]') discards qualifiers in nested pointer types{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: warning: expression with side effects has no effect in an unevaluated context{{$}}
void f(void *) __attribute__((overloadable)); void f(const void *) __attribute__((overloadable));
int call = sizeof(f(cp), 1) + sizeof(f(acp), 1) + sizeof(f(ap), 1);
// CHECK-NEXT: END
