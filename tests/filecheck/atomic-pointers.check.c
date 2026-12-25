// RUN: out=$(%subc --target=x86_64-linux-gnu -fsyntax-only -DVALID %s 2>&1) && test -z "$out"
// RUN: out=$(%subc --target=arm64-apple-macos -fsyntax-only -DVALID %s 2>&1) && test -z "$out"
// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Pointers to atomic types and atomic pointers. A pointer to an atomic type and one to its value
// type are pointers to incompatible types, whichever is converted to the other; qualifiers of the
// atomic type work as those of any type, and `void *` converts both ways.
// clang-format off
struct S { int a; }; union U { int a; float b; }; enum E { A, B }; enum F { C }; struct Inc;
extern _Atomic int i; extern _Atomic char c; extern _Atomic unsigned char uc;
extern _Atomic unsigned ui; extern _Atomic _Bool b; extern _Atomic enum E e;
extern _Atomic enum F e2; extern _Atomic long l; extern _Atomic float f;
extern _Atomic _Complex double z; extern int *_Atomic p; extern void *_Atomic vp;
extern int (*_Atomic fp)(void); extern struct Inc *_Atomic ip;
extern _Atomic struct S s; extern _Atomic union U u;
extern const _Atomic int ci; extern volatile _Atomic int vi; extern _Atomic int arr[3];
extern _Atomic int *pi; extern _Atomic struct S *ps;
struct M { _Atomic int m; _Atomic struct S ms; int *_Atomic mp; }; extern struct M mm, *mmp;
extern int ni; extern char nc; extern unsigned char nuc; extern _Bool nb; extern enum E ne;
extern enum F ne2; extern float nf; extern double nd; extern int *np; extern void *nvp;
extern struct S ns; extern union U nu;
int g1(int); int g2(); int g3(int, ...); int g4(_Atomic int); int g5(struct S);
int g6(_Atomic struct S); int g7(char); int g8(_Atomic char);
_Atomic int r1(void); _Atomic struct S r2(void); int *_Atomic r3(void);
_Atomic(int (*)(void)) r4(void); struct M r5(void);

void h1(_Atomic int *); void h2(int *); void h3(void *); void h4(int *_Atomic);
int o1(_Atomic int) __attribute__((overloadable)); char o1(double) __attribute__((overloadable));
int o2(int *) __attribute__((overloadable)); int o2(_Atomic int *) __attribute__((overloadable));
int o3(struct S) __attribute__((overloadable)); int o3(int *_Atomic) __attribute__((overloadable));
extern int *_Atomic *pp;

#ifdef VALID

// Conversions.
int v1 = __builtin_choose_expr(1, 1, pi = nvp);
int v2 = __builtin_choose_expr(1, 1, nvp = pi);
const _Atomic int *q1 = &i;
int v4 = __builtin_choose_expr(1, 1, (int *)pi);
int v5 = __builtin_choose_expr(1, 1, (_Atomic int *)np);
int v6 = __builtin_choose_expr(1, 1, 1 ? pi : nvp);
int v7 = __builtin_choose_expr(1, 1, 1 ? pi : 0);
int v8 = __builtin_choose_expr(1, 1, pi == &ci);
int v9 = __builtin_choose_expr(1, 1, 1 ? pi : &ci);
void *q2 = &p;
volatile _Atomic int *q3 = &i;
int v12 = __builtin_choose_expr(1, 1, pi = &i);
int v13 = __builtin_choose_expr(1, 1, pi = arr);
int v14 = __builtin_choose_expr(1, 1, pi - arr);
int v15 = __builtin_choose_expr(1, 1, pi < arr);
int v16 = __builtin_choose_expr(1, 1, pi == 0);
int v17 = __builtin_choose_expr(1, 1, pi && np);
int v18 = __builtin_choose_expr(1, 1, !pi);
int v19 = __builtin_choose_expr(1, 1, (long)pi);
int v20 = __builtin_choose_expr(1, 1, vp = pi);
int v21 = __builtin_choose_expr(1, 1, pi = vp);
int v22 = __builtin_choose_expr(1, 1, pp = &p);
int v23 = __builtin_choose_expr(1, 1, *pp = np);
int v24 = __builtin_choose_expr(1, 1, **pp = 1);
int v25 = __builtin_choose_expr(1, 1, (h1(pi), 1));
int v26 = __builtin_choose_expr(1, 1, (h1(&i), 1));
int v27 = __builtin_choose_expr(1, 1, (h2(p), 1));
int v28 = __builtin_choose_expr(1, 1, (h3(pi), 1));
int v29 = __builtin_choose_expr(1, 1, (h3(p), 1));
int v30 = __builtin_choose_expr(1, 1, (h4(np), 1));
int v31 = __builtin_choose_expr(1, 1, (h4(p), 1));
int v32 = __builtin_choose_expr(1, 1, (h4(0), 1));

// Arithmetic and access through an atomic pointer.
int v33 = __builtin_choose_expr(1, 1, p + i);
int v34 = __builtin_choose_expr(1, 1, i + p);
int v35 = __builtin_choose_expr(1, 1, p - np);
int v36 = __builtin_choose_expr(1, 1, np - p);
int v37 = __builtin_choose_expr(1, 1, p[i]);
int v38 = __builtin_choose_expr(1, 1, *(p + 1));
int v39 = __builtin_choose_expr(1, 1, *p = 1);
int v40 = __builtin_choose_expr(1, 1, (*p)++);
int v41 = __builtin_choose_expr(1, 1, p++);
int v42 = __builtin_choose_expr(1, 1, *p++);
int v43 = __builtin_choose_expr(1, 1, ++*p);
int v44 = __builtin_choose_expr(1, 1, p < np);
int v45 = __builtin_choose_expr(1, 1, p == np);
int v46 = __builtin_choose_expr(1, 1, p != nvp);
int v47 = __builtin_choose_expr(1, 1, vp + 1);
int v48 = __builtin_choose_expr(1, 1, vp - vp);
int v49 = __builtin_choose_expr(1, 1, fp == 0);
int v50 = __builtin_choose_expr(1, 1, ip == 0);
int v51 = __builtin_choose_expr(1, 1, ps[1]);
int v52 = __builtin_choose_expr(1, 1, &*p);
int v53 = __builtin_choose_expr(1, 1, &p[1]);

// Overloads: a parameter of atomic type takes the value of its type.
int v54 = __builtin_choose_expr(1, 1, _Generic(o1(1), int: 1));
int v55 = __builtin_choose_expr(1, 1, _Generic(o1(i), int: 1));
int v56 = __builtin_choose_expr(1, 1, _Generic(o1(c), int: 1));
int v57 = __builtin_choose_expr(1, 1, _Generic(o1(2.5), char: 1));
int v58 = __builtin_choose_expr(1, 1, _Generic(o1(f), char: 1));
int v59 = __builtin_choose_expr(1, 1, o2(np));
int v60 = __builtin_choose_expr(1, 1, o2(p));
int v61 = __builtin_choose_expr(1, 1, o2(pi));
int v62 = __builtin_choose_expr(1, 1, o2(&i));
int v63 = __builtin_choose_expr(1, 1, o3(s));
int v64 = __builtin_choose_expr(1, 1, o3(p));

#else

// Assignments between a pointer to an atomic type and one to its value type.
int v65 = __builtin_choose_expr(1, 1, np = pi);
// CHECK: {{.*}}.c:[[@LINE-1]]:42: warning: incompatible pointer types assigning to 'int *' from '_Atomic(int) *'{{$}}
int v66 = __builtin_choose_expr(1, 1, np = &i);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: warning: incompatible pointer types assigning to 'int *' from '_Atomic(int) *'{{$}}
int v67 = __builtin_choose_expr(1, 1, pi = np);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: warning: incompatible pointer types assigning to '_Atomic(int) *' from 'int *'{{$}}
int v68 = __builtin_choose_expr(1, 1, pi = &ni);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: warning: incompatible pointer types assigning to '_Atomic(int) *' from 'int *'{{$}}
int v69 = __builtin_choose_expr(1, 1, pi = &ci);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: warning: assigning to '_Atomic(int) *' from 'const _Atomic(int) *' discards qualifiers{{$}}
const int *q4 = &i;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:12: warning: incompatible pointer types initializing 'const int *' with an expression of type '_Atomic(int) *'{{$}}
int v71 = __builtin_choose_expr(1, 1, np = &ci);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: warning: incompatible pointer types assigning to 'int *' from 'const _Atomic(int) *'{{$}}
struct S *q5 = &s;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:11: warning: incompatible pointer types initializing 'struct S *' with an expression of type '_Atomic(struct S) *'{{$}}
_Atomic unsigned *q6 = &i;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:19: warning: incompatible pointer types initializing '_Atomic(unsigned int) *' with an expression of type '_Atomic(int) *'{{$}}
unsigned *q7 = &i;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:11: warning: incompatible pointer types initializing 'unsigned int *' with an expression of type '_Atomic(int) *'{{$}}
_Atomic(int *) *q8 = &np;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:17: warning: incompatible pointer types initializing '_Atomic(int *) *' with an expression of type 'int **'{{$}}
int **q9 = &p;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:7: warning: incompatible pointer types initializing 'int **' with an expression of type '_Atomic(int *) *'{{$}}
int *const *q10 = &p;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:13: warning: incompatible pointer types initializing 'int *const *' with an expression of type '_Atomic(int *) *'{{$}}
void *q11 = &ci;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:7: warning: initializing 'void *' with an expression of type 'const _Atomic(int) *' discards qualifiers{{$}}
void (*q12)(int) = (void (*)(_Atomic int))0;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:8: error: incompatible function pointer types initializing 'void (*)(int)' with an expression of type 'void (*)(_Atomic(int))'{{$}}
int v80 = __builtin_choose_expr(1, 1, pp = &np);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: warning: incompatible pointer types assigning to '_Atomic(int *) *' from 'int **'{{$}}
int v81 = __builtin_choose_expr(1, 1, *pp = pi);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:43: warning: incompatible pointer types assigning to '_Atomic(int *)' from '_Atomic(int) *'{{$}}
int v82 = __builtin_choose_expr(1, 1, p = pi);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: warning: incompatible pointer types assigning to '_Atomic(int *)' from '_Atomic(int) *'{{$}}
int v83 = __builtin_choose_expr(1, 1, p = (const int *)0);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: warning: assigning to '_Atomic(int *)' from 'const int *' discards qualifiers{{$}}
int v84 = __builtin_choose_expr(1, 1, vp = (const int *)0);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: warning: assigning to '_Atomic(void *)' from 'const int *' discards qualifiers{{$}}

// Comparisons, differences and conditionals.
int v85 = __builtin_choose_expr(1, 1, pi == np);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: warning: comparison of distinct pointer types ('_Atomic(int) *' and 'int *'){{$}}
int v86 = __builtin_choose_expr(1, 1, pi < np);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: warning: comparison of distinct pointer types ('_Atomic(int) *' and 'int *'){{$}}
int v87 = __builtin_choose_expr(1, 1, 1 ? pi : np);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: warning: pointer type mismatch ('_Atomic(int) *' and 'int *'){{$}}
int v88 = __builtin_choose_expr(1, 1, pi - np);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: '_Atomic(int) *' and 'int *' are not pointers to compatible types{{$}}
int v89 = __builtin_choose_expr(1, 1, p == pi);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: warning: comparison of distinct pointer types ('int *' and '_Atomic(int) *'){{$}}
int v90 = __builtin_choose_expr(1, 1, p - pi);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: error: 'int *' and '_Atomic(int) *' are not pointers to compatible types{{$}}
int v91 = __builtin_choose_expr(1, 1, 1 ? p : pi);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: warning: pointer type mismatch ('int *' and '_Atomic(int) *'){{$}}
int v92 = __builtin_choose_expr(1, 1, p == i);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: warning: comparison between pointer and integer ('int *' and 'int'){{$}}
int v93 = __builtin_choose_expr(1, 1, p < 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: warning: ordered comparison between pointer and integer ('int *' and 'int'){{$}}
int v94 = __builtin_choose_expr(1, 1, 1 ? p : 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: warning: pointer/integer type mismatch in conditional expression ('int *' and 'int'){{$}}
int v95 = __builtin_choose_expr(1, 1, p == nd);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: error: invalid operands to binary expression ('_Atomic(int *)' and 'double'){{$}}
int v96 = __builtin_choose_expr(1, 1, vp < fp);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: warning: comparison of distinct pointer types ('void *' and 'int (*)(void)'){{$}}
int v97 = __builtin_choose_expr(1, 1, fp == np);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: warning: comparison of distinct pointer types ('int (*)(void)' and 'int *'){{$}}
int v98 = __builtin_choose_expr(1, 1, 1 ? fp : np);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: warning: pointer type mismatch ('int (*)(void)' and 'int *'){{$}}

// Arguments.
int v99 = __builtin_choose_expr(1, 1, (h1(np), 1));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:43: warning: incompatible pointer types passing 'int *' to parameter of type '_Atomic(int) *'{{$}}
// CHECK-NEXT: {{.*}}.c:28:22: note: passing argument to parameter here{{$}}
int v100 = __builtin_choose_expr(1, 1, (h1(&ni), 1));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:44: warning: incompatible pointer types passing 'int *' to parameter of type '_Atomic(int) *'{{$}}
// CHECK-NEXT: {{.*}}.c:28:22: note: passing argument to parameter here{{$}}
int v101 = __builtin_choose_expr(1, 1, (h1(p), 1));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:44: warning: incompatible pointer types passing '_Atomic(int *)' to parameter of type '_Atomic(int) *'{{$}}
// CHECK-NEXT: {{.*}}.c:28:22: note: passing argument to parameter here{{$}}
int v102 = __builtin_choose_expr(1, 1, (h1(&ci), 1));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:44: warning: passing 'const _Atomic(int) *' to parameter of type '_Atomic(int) *' discards qualifiers{{$}}
// CHECK-NEXT: {{.*}}.c:28:22: note: passing argument to parameter here{{$}}
int v103 = __builtin_choose_expr(1, 1, (h2(pi), 1));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:44: warning: incompatible pointer types passing '_Atomic(int) *' to parameter of type 'int *'{{$}}
// CHECK-NEXT: {{.*}}.c:28:38: note: passing argument to parameter here{{$}}
int v104 = __builtin_choose_expr(1, 1, (h2(&i), 1));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:44: warning: incompatible pointer types passing '_Atomic(int) *' to parameter of type 'int *'{{$}}
// CHECK-NEXT: {{.*}}.c:28:38: note: passing argument to parameter here{{$}}
int v105 = __builtin_choose_expr(1, 1, (h4(pi), 1));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:44: warning: incompatible pointer types passing '_Atomic(int) *' to parameter of type '_Atomic(int *)'{{$}}
// CHECK-NEXT: {{.*}}.c:28:78: note: passing argument to parameter here{{$}}
int v106 = __builtin_choose_expr(1, 1, (h4(1), 1));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:44: error: incompatible integer to pointer conversion passing 'int' to parameter of type '_Atomic(int *)'{{$}}
// CHECK-NEXT: {{.*}}.c:28:78: note: passing argument to parameter here{{$}}
int v107 = __builtin_choose_expr(1, 1, (h4(i), 1));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:44: error: incompatible integer to pointer conversion passing '_Atomic(int)' to parameter of type '_Atomic(int *)'{{$}}
// CHECK-NEXT: {{.*}}.c:28:78: note: passing argument to parameter here{{$}}
int v108 = __builtin_choose_expr(1, 1, (h1(i), 1));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:44: error: incompatible integer to pointer conversion passing '_Atomic(int)' to parameter of type '_Atomic(int) *'; take the address with &{{$}}
// CHECK-NEXT: {{.*}}.c:28:22: note: passing argument to parameter here{{$}}

// Overloads: the notes name the atomic types of the parameter and of the argument.
int v109 = __builtin_choose_expr(1, 1, o1(pi));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:40: error: no matching function for call to 'o1'{{$}}
// CHECK-NEXT: {{.*}}.c:29:5: note: candidate function not viable: no known conversion from '_Atomic(int) *' to '_Atomic(int)' for 1st argument; dereference the argument with *{{$}}
// CHECK-NEXT: {{.*}}.c:29:57: note: candidate function not viable: no known conversion from '_Atomic(int) *' to 'double' for 1st argument; dereference the argument with *{{$}}
int v110 = __builtin_choose_expr(1, 1, o1(s));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:40: error: no matching function for call to 'o1'{{$}}
// CHECK-NEXT: {{.*}}.c:29:5: note: candidate function not viable: no known conversion from '_Atomic(struct S)' to '_Atomic(int)' for 1st argument{{$}}
// CHECK-NEXT: {{.*}}.c:29:57: note: candidate function not viable: no known conversion from '_Atomic(struct S)' to 'double' for 1st argument{{$}}
int v111 = __builtin_choose_expr(1, 1, o3(1));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:40: error: no matching function for call to 'o3'{{$}}
// CHECK-NEXT: {{.*}}.c:31:5: note: candidate function not viable: no known conversion from 'int' to 'struct S' for 1st argument{{$}}
// CHECK-NEXT: {{.*}}.c:31:53: note: candidate function not viable: no known conversion from 'int' to '_Atomic(int *)' for 1st argument{{$}}
int v112 = __builtin_choose_expr(1, 1, o3(u));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:40: error: no matching function for call to 'o3'{{$}}
// CHECK-NEXT: {{.*}}.c:31:5: note: candidate function not viable: no known conversion from '_Atomic(union U)' to 'struct S' for 1st argument{{$}}
// CHECK-NEXT: {{.*}}.c:31:53: note: candidate function not viable: no known conversion from '_Atomic(union U)' to '_Atomic(int *)' for 1st argument{{$}}
int v113 = __builtin_choose_expr(1, 1, o3(&s));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:43: warning: incompatible pointer types passing '_Atomic(struct S) *' to parameter of type '_Atomic(int *)'{{$}}
// CHECK-NEXT: {{.*}}.c:31:68: note: passing argument to parameter here{{$}}
int v114 = __builtin_choose_expr(1, 1, o2(nd));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:40: error: no matching function for call to 'o2'{{$}}
// CHECK-NEXT: {{.*}}.c:30:5: note: candidate function not viable: no known conversion from 'double' to 'int *' for 1st argument; take the address of the argument with &{{$}}
// CHECK-NEXT: {{.*}}.c:30:50: note: candidate function not viable: no known conversion from 'double' to '_Atomic(int) *' for 1st argument; take the address of the argument with &{{$}}
int v115 = __builtin_choose_expr(1, 1, o2(s));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:40: error: no matching function for call to 'o2'{{$}}
// CHECK-NEXT: {{.*}}.c:30:5: note: candidate function not viable: no known conversion from '_Atomic(struct S)' to 'int *' for 1st argument; take the address of the argument with &{{$}}
// CHECK-NEXT: {{.*}}.c:30:50: note: candidate function not viable: no known conversion from '_Atomic(struct S)' to '_Atomic(int) *' for 1st argument; take the address of the argument with &{{$}}

#endif

// CHECK-NEXT: END
