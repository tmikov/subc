// RUN: out=$(%subc --target=x86_64-linux-gnu -fsyntax-only -DVALID %s 2>&1) && test -z "$out"
// RUN: out=$(%subc --target=arm64-apple-macos -fsyntax-only -DVALID %s 2>&1) && test -z "$out"
// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -w %s 2>&1; } | grep -c 'error: accessing a member of an atomic structure or union is undefined behavior$' | grep -x 25

// Expressions on atomic objects: assignments, `++` and `--`, unary and binary operators, member
// access, calls and `_Generic`, with what is accepted silently. A diagnostic names an operand's
// type as it was before the operand was read, but for the unary operators, which name the type of
// the value. The access of a member of an atomic structure is a warning that is an error by
// default, which `-w` leaves an error, given in every operand but the unevaluated ones.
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

#ifdef VALID

// Reads, assignments and updates.
int v1 = __builtin_choose_expr(1, 1, i);
int v2 = __builtin_choose_expr(1, 1, z);
int v3 = __builtin_choose_expr(1, 1, p);
int v4 = __builtin_choose_expr(1, 1, s);
int v5 = __builtin_choose_expr(1, 1, i = 1);
int v6 = __builtin_choose_expr(1, 1, i = nd);
int v7 = __builtin_choose_expr(1, 1, b = 5);
int v8 = __builtin_choose_expr(1, 1, e = B);
int v9 = __builtin_choose_expr(1, 1, z = 1.0);
int v10 = __builtin_choose_expr(1, 1, p = 0);
int v11 = __builtin_choose_expr(1, 1, p = np);
int v12 = __builtin_choose_expr(1, 1, p = nvp);
int v13 = __builtin_choose_expr(1, 1, vp = np);
int v14 = __builtin_choose_expr(1, 1, s = ns);
int v15 = __builtin_choose_expr(1, 1, s = s);
int v16 = __builtin_choose_expr(1, 1, ns = s);
int v17 = __builtin_choose_expr(1, 1, ni = i);
int v18 = __builtin_choose_expr(1, 1, nc = i);
int v19 = __builtin_choose_expr(1, 1, c = i);
int v20 = __builtin_choose_expr(1, 1, i = 0.5);
int v21 = __builtin_choose_expr(1, 1, b = p);
int v22 = __builtin_choose_expr(1, 1, e = 5);
int v23 = __builtin_choose_expr(1, 1, vp = fp);
int v24 = __builtin_choose_expr(1, 1, mm.m = 1);
int v25 = __builtin_choose_expr(1, 1, mmp->ms = ns);
int v26 = __builtin_choose_expr(1, 1, *arr = 1);
int v27 = __builtin_choose_expr(1, 1, (i) = 1);
int v28 = __builtin_choose_expr(1, 1, arr[1] += 1);
int v29 = __builtin_choose_expr(1, 1, *pi += 1);
int v30 = __builtin_choose_expr(1, 1, ps[0] = ns);
int v31 = __builtin_choose_expr(1, 1, mmp->m++);
int v32 = __builtin_choose_expr(1, 1, i += 1);
int v33 = __builtin_choose_expr(1, 1, i -= i);
int v34 = __builtin_choose_expr(1, 1, i *= nd);
int v35 = __builtin_choose_expr(1, 1, i /= 2);
int v36 = __builtin_choose_expr(1, 1, i %= 2);
int v37 = __builtin_choose_expr(1, 1, i <<= 1);
int v38 = __builtin_choose_expr(1, 1, i >>= ni);
int v39 = __builtin_choose_expr(1, 1, i &= 1);
int v40 = __builtin_choose_expr(1, 1, i ^= c);
int v41 = __builtin_choose_expr(1, 1, i |= 1);
int v42 = __builtin_choose_expr(1, 1, c += 1000);
int v43 = __builtin_choose_expr(1, 1, c += nd);
int v44 = __builtin_choose_expr(1, 1, b |= 1);
int v45 = __builtin_choose_expr(1, 1, e += 1);
int v46 = __builtin_choose_expr(1, 1, f += nd);
int v47 = __builtin_choose_expr(1, 1, z += 1);
int v48 = __builtin_choose_expr(1, 1, z *= z);
int v49 = __builtin_choose_expr(1, 1, nc += c);
int v50 = __builtin_choose_expr(1, 1, np += i);
int v51 = __builtin_choose_expr(1, 1, np -= i);
int v52 = __builtin_choose_expr(1, 1, l <<= ni);
int v53 = __builtin_choose_expr(1, 1, ui = -1);
int v54 = __builtin_choose_expr(1, 1, i++);
int v55 = __builtin_choose_expr(1, 1, --i);
int v56 = __builtin_choose_expr(1, 1, b++);
int v57 = __builtin_choose_expr(1, 1, e++);
int v58 = __builtin_choose_expr(1, 1, f--);
int v59 = __builtin_choose_expr(1, 1, z++);
int v60 = __builtin_choose_expr(1, 1, p++);
int v61 = __builtin_choose_expr(1, 1, --p);
int v62 = __builtin_choose_expr(1, 1, vp++);
int v63 = __builtin_choose_expr(1, 1, fp--);
int v64 = __builtin_choose_expr(1, 1, pi++);
int v65 = __builtin_choose_expr(1, 1, pi += 1);

// The operators.
int v66 = __builtin_choose_expr(1, 1, +c);
int v67 = __builtin_choose_expr(1, 1, ~i);
int v68 = __builtin_choose_expr(1, 1, !p);
int v69 = __builtin_choose_expr(1, 1, -z);
int v70 = __builtin_choose_expr(1, 1, *p);
int v71 = __builtin_choose_expr(1, 1, &i);
int v72 = __builtin_choose_expr(1, 1, *&i);
int v73 = __builtin_choose_expr(1, 1, i + 1);
int v74 = __builtin_choose_expr(1, 1, c + c);
int v75 = __builtin_choose_expr(1, 1, p - p);
int v76 = __builtin_choose_expr(1, 1, p + 1);
int v77 = __builtin_choose_expr(1, 1, 1 + p);
int v78 = __builtin_choose_expr(1, 1, p == 0);
int v79 = __builtin_choose_expr(1, 1, p < np);
int v80 = __builtin_choose_expr(1, 1, p[1]);
int v81 = __builtin_choose_expr(1, 1, np[i]);
int v82 = __builtin_choose_expr(1, 1, i[np]);
int v83 = __builtin_choose_expr(1, 1, e == B);
int v84 = __builtin_choose_expr(1, 1, i && p);
int v85 = __builtin_choose_expr(1, 1, b || f);
int v86 = __builtin_choose_expr(1, 1, 1 ? i : 2);
int v87 = __builtin_choose_expr(1, 1, 1 ? p : 0);
int v88 = __builtin_choose_expr(1, 1, 1 ? p : nvp);
int v89 = __builtin_choose_expr(1, 1, 1 ? s : ns);
int v90 = __builtin_choose_expr(1, 1, p ? 1 : 2);
int v91 = __builtin_choose_expr(1, 1, i ?: 2);
int v92 = __builtin_choose_expr(1, 1, ((void)0, i));
int v93 = __builtin_choose_expr(1, 1, ((void)0, s).a);
int v94 = __builtin_choose_expr(1, 1, (s = ns).a);
int v95 = __builtin_choose_expr(1, 1, (int)i);
int v96 = __builtin_choose_expr(1, 1, (long)p);
int v97 = __builtin_choose_expr(1, 1, (struct S)s);
int v98 = __builtin_choose_expr(1, 1, ((void)i, 1));
int v99 = __builtin_choose_expr(1, 1, fp());
int v100 = __builtin_choose_expr(1, 1, (*fp)());
int v101 = __builtin_choose_expr(1, 1, mm.m);
int v102 = __builtin_choose_expr(1, 1, *mm.mp);
int v103 = __builtin_choose_expr(1, 1, i << 1);
int v104 = __builtin_choose_expr(1, 1, g1(i));
int v105 = __builtin_choose_expr(1, 1, g1(f));
int v106 = __builtin_choose_expr(1, 1, g3(1, c, f, s, p));
int v107 = __builtin_choose_expr(1, 1, g4(ni));
int v108 = __builtin_choose_expr(1, 1, g4(i));
int v109 = __builtin_choose_expr(1, 1, g5(s));
int v110 = __builtin_choose_expr(1, 1, g6(ns));
int v111 = __builtin_choose_expr(1, 1, g6(s));
int v112 = __builtin_choose_expr(1, 1, g8(300));

// A member of an atomic structure in an unevaluated operand.
int m1 = sizeof(s.a);
int m2 = sizeof(ps->a);
int m3 = _Generic(s.a, int: 1);
int m4 = _Generic(&s.a, int *: 1);
__typeof__(s.a) m5;
int m6 = _Generic(1, int: sizeof(s.a));
int m7[sizeof(s.a)];
_Static_assert(sizeof(s.a) == 4, "");
int m8 = __builtin_offsetof(struct S, a) + sizeof(((_Atomic struct S *)0)->a);

// An atomic operand selects its value type.
int v122 = __builtin_choose_expr(1, 1, _Generic(i, int: 1));
int v123 = __builtin_choose_expr(1, 1, _Generic(i, _Atomic int: 1, default: 2));
int v124 = __builtin_choose_expr(1, 1, _Generic(i, _Atomic int: 1, int: 2));
int v125 = __builtin_choose_expr(1, 1, _Generic(&i, _Atomic int *: 1));
int v126 = __builtin_choose_expr(1, 1, _Generic(s, struct S: 1));
int v127 = __builtin_choose_expr(1, 1, _Generic(p, int *: 1));
int v128 = __builtin_choose_expr(1, 1, _Generic(ci, int: 1));
int v129 = __builtin_choose_expr(1, 1, _Generic(vi, int: 1));
int v130 = __builtin_choose_expr(1, 1, _Generic(1, int: i));
int v131 = __builtin_choose_expr(1, 1, _Generic(arr, _Atomic int *: 1));
int v132 = __builtin_choose_expr(1, 1, _Generic(((void)0, i), int: 1));
int v133 = __builtin_choose_expr(1, 1, _Generic(c + c, int: 1));

// No side effect in an unevaluated operand.
int n1 = sizeof(i);
int n2 = sizeof(i + 1);
int n3 = sizeof(vi + 1);
int n4 = sizeof(r1());

#else

// Compound assignments and the operands no operator takes.
int v138 = __builtin_choose_expr(1, 1, p += np);
// CHECK: {{.*}}.c:[[@LINE-1]]:42: error: invalid operands to binary expression ('_Atomic(int *)' and 'int *'){{$}}
int v139 = __builtin_choose_expr(1, 1, p *= 2);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: invalid operands to binary expression ('_Atomic(int *)' and 'int'){{$}}
int v140 = __builtin_choose_expr(1, 1, p &= 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: invalid operands to binary expression ('_Atomic(int *)' and 'int'){{$}}
int v141 = __builtin_choose_expr(1, 1, s += 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: invalid operands to binary expression ('_Atomic(struct S)' and 'int'){{$}}
int v142 = __builtin_choose_expr(1, 1, i += p);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: invalid operands to binary expression ('_Atomic(int)' and '_Atomic(int *)'){{$}}
int v143 = __builtin_choose_expr(1, 1, i %= nd);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: invalid operands to binary expression ('_Atomic(int)' and 'double'){{$}}
int v144 = __builtin_choose_expr(1, 1, f %= 2);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: invalid operands to binary expression ('_Atomic(float)' and 'int'){{$}}
int v145 = __builtin_choose_expr(1, 1, f <<= 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: invalid operands to binary expression ('_Atomic(float)' and 'int'){{$}}
int v146 = __builtin_choose_expr(1, 1, i <<= nd);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: invalid operands to binary expression ('_Atomic(int)' and 'double'){{$}}
int v147 = __builtin_choose_expr(1, 1, f &= 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: invalid operands to binary expression ('_Atomic(float)' and 'int'){{$}}
int v148 = __builtin_choose_expr(1, 1, z %= 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: invalid operands to binary expression ('_Atomic(_Complex double)' and 'int'){{$}}
int v149 = __builtin_choose_expr(1, 1, z <<= 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: invalid operands to binary expression ('_Atomic(_Complex double)' and 'int'){{$}}
int v150 = __builtin_choose_expr(1, 1, z < z);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: invalid operands to binary expression ('_Atomic(_Complex double)' and '_Atomic(_Complex double)'){{$}}
int v151 = __builtin_choose_expr(1, 1, i += s);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: invalid operands to binary expression ('_Atomic(int)' and '_Atomic(struct S)'){{$}}
int v152 = __builtin_choose_expr(1, 1, np += p);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:43: error: invalid operands to binary expression ('int *' and '_Atomic(int *)'){{$}}
int v153 = __builtin_choose_expr(1, 1, b += p);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: invalid operands to binary expression ('_Atomic(_Bool)' and '_Atomic(int *)'){{$}}
int v154 = __builtin_choose_expr(1, 1, i & f);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: invalid operands to binary expression ('_Atomic(int)' and '_Atomic(float)'){{$}}
int v155 = __builtin_choose_expr(1, 1, p + p);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: invalid operands to binary expression ('_Atomic(int *)' and '_Atomic(int *)'){{$}}
int v156 = __builtin_choose_expr(1, 1, p - s);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: invalid operands to binary expression ('_Atomic(int *)' and '_Atomic(struct S)'){{$}}
int v157 = __builtin_choose_expr(1, 1, s && 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: invalid operands to binary expression ('_Atomic(struct S)' and 'int'){{$}}
int v158 = __builtin_choose_expr(1, 1, 1 ? s : i);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: incompatible operand types ('struct S' and 'int'){{$}}
int v159 = __builtin_choose_expr(1, 1, 1 ? p : s);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: incompatible operand types ('int *' and 'struct S'){{$}}

// `++`, `--` and the unary operators.
int v160 = __builtin_choose_expr(1, 1, ip++);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: arithmetic on a pointer to an incomplete type 'struct Inc'{{$}}
// CHECK-NEXT: {{.*}}.c:13:89: note: forward declaration of 'struct Inc'{{$}}
int v161 = __builtin_choose_expr(1, 1, s++);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: error: cannot increment value of type 'struct S'{{$}}
int v162 = __builtin_choose_expr(1, 1, --u);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:40: error: cannot decrement value of type 'union U'{{$}}
int v163 = __builtin_choose_expr(1, 1, ci++);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: cannot assign to variable 'ci' with const-qualified type 'const _Atomic(int)'{{$}}
// CHECK-NEXT: {{.*}}.c:20:26: note: variable 'ci' declared const here{{$}}
int v164 = __builtin_choose_expr(1, 1, --ci);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:40: error: cannot assign to variable 'ci' with const-qualified type 'const _Atomic(int)'{{$}}
// CHECK-NEXT: {{.*}}.c:20:26: note: variable 'ci' declared const here{{$}}
int v165 = __builtin_choose_expr(1, 1, ~f);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:40: error: invalid argument type 'float' to unary expression{{$}}
int v166 = __builtin_choose_expr(1, 1, ~p);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:40: error: invalid argument type 'int *' to unary expression{{$}}
int v167 = __builtin_choose_expr(1, 1, !s);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:40: error: invalid argument type 'struct S' to unary expression{{$}}
int v168 = __builtin_choose_expr(1, 1, *i);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:40: error: indirection requires pointer operand ('int' invalid){{$}}
int v169 = __builtin_choose_expr(1, 1, *s);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:40: error: indirection requires pointer operand ('struct S' invalid){{$}}
int v170 = __builtin_choose_expr(1, 1, -p);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:40: error: invalid argument type 'int *' to unary expression{{$}}
int v171 = __builtin_choose_expr(1, 1, +p);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:40: error: invalid argument type 'int *' to unary expression{{$}}
int v172 = __builtin_choose_expr(1, 1, -s);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:40: error: invalid argument type 'struct S' to unary expression{{$}}
int v173 = __builtin_choose_expr(1, 1, +s);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:40: error: invalid argument type 'struct S' to unary expression{{$}}
int v174 = __builtin_choose_expr(1, 1, i[1]);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: error: subscripted value is not an array, pointer, or vector{{$}}
int v175 = __builtin_choose_expr(1, 1, p[f]);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: error: array subscript is not an integer{{$}}
int v176 = __builtin_choose_expr(1, 1, i());
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: error: called object type 'int' is not a function or function pointer{{$}}
int v177 = __builtin_choose_expr(1, 1, s());
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: error: called object type 'struct S' is not a function or function pointer{{$}}
int v178 = __builtin_choose_expr(1, 1, np[p]);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: array subscript is not an integer{{$}}

// Assignments.
int v179 = __builtin_choose_expr(1, 1, ci = 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:43: error: cannot assign to variable 'ci' with const-qualified type 'const _Atomic(int)'{{$}}
// CHECK-NEXT: {{.*}}.c:20:26: note: variable 'ci' declared const here{{$}}
int v180 = __builtin_choose_expr(1, 1, ci += 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:43: error: cannot assign to variable 'ci' with const-qualified type 'const _Atomic(int)'{{$}}
// CHECK-NEXT: {{.*}}.c:20:26: note: variable 'ci' declared const here{{$}}
int v181 = __builtin_choose_expr(1, 1, *(const _Atomic int *)pi = 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:65: error: read-only variable is not assignable{{$}}
int v182 = __builtin_choose_expr(1, 1, i = ns);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: assigning to '_Atomic(int)' from incompatible type 'struct S'{{$}}
int v183 = __builtin_choose_expr(1, 1, s = 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: assigning to '_Atomic(struct S)' from incompatible type 'int'{{$}}
int v184 = __builtin_choose_expr(1, 1, s = i);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: assigning to '_Atomic(struct S)' from incompatible type '_Atomic(int)'{{$}}
int v185 = __builtin_choose_expr(1, 1, ns = u);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:43: error: assigning to 'struct S' from incompatible type '_Atomic(union U)'{{$}}
int v186 = __builtin_choose_expr(1, 1, i = s);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: assigning to '_Atomic(int)' from incompatible type '_Atomic(struct S)'{{$}}
int v187 = __builtin_choose_expr(1, 1, p = nd);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: assigning to '_Atomic(int *)' from incompatible type 'double'{{$}}
int v188 = __builtin_choose_expr(1, 1, p = 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: incompatible integer to pointer conversion assigning to '_Atomic(int *)' from 'int'{{$}}
int v189 = __builtin_choose_expr(1, 1, i = p);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: incompatible pointer to integer conversion assigning to '_Atomic(int)' from '_Atomic(int *)'{{$}}
int v190 = __builtin_choose_expr(1, 1, fp = np);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:43: warning: incompatible pointer types assigning to '_Atomic(int (*)(void))' from 'int *'{{$}}
int v191 = __builtin_choose_expr(1, 1, p = fp);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: warning: incompatible pointer types assigning to '_Atomic(int *)' from '_Atomic(int (*)(void))'{{$}}
int v192 = __builtin_choose_expr(1, 1, ni = p);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:43: error: incompatible pointer to integer conversion assigning to 'int' from '_Atomic(int *)'{{$}}
int v193 = __builtin_choose_expr(1, 1, np = i);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:43: error: incompatible integer to pointer conversion assigning to 'int *' from '_Atomic(int)'{{$}}
int v194 = __builtin_choose_expr(1, 1, arr = 0);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:44: error: array type '_Atomic(int)[3]' is not assignable{{$}}
int v195 = __builtin_choose_expr(1, 1, i + 1 = 2);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:46: error: expression is not assignable{{$}}
int v196 = __builtin_choose_expr(1, 1, (0, i) = 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:47: error: expression is not assignable{{$}}
int v197 = __builtin_choose_expr(1, 1, &(0, i));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:40: error: cannot take the address of an rvalue of type 'int'{{$}}

// Calls.
int v198 = __builtin_choose_expr(1, 1, g1(s));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:43: error: passing '_Atomic(struct S)' to parameter of incompatible type 'int'{{$}}
// CHECK-NEXT: {{.*}}.c:26:11: note: passing argument to parameter here{{$}}
int v199 = __builtin_choose_expr(1, 1, g4(s));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:43: error: passing '_Atomic(struct S)' to parameter of incompatible type '_Atomic(int)'{{$}}
// CHECK-NEXT: {{.*}}.c:26:60: note: passing argument to parameter here{{$}}
int v200 = __builtin_choose_expr(1, 1, g4(p));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:43: error: incompatible pointer to integer conversion passing '_Atomic(int *)' to parameter of type '_Atomic(int)'{{$}}
// CHECK-NEXT: {{.*}}.c:26:60: note: passing argument to parameter here{{$}}
int v201 = __builtin_choose_expr(1, 1, g6(1));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:43: error: passing 'int' to parameter of incompatible type '_Atomic(struct S)'{{$}}
// CHECK-NEXT: {{.*}}.c:27:24: note: passing argument to parameter here{{$}}
int v202 = __builtin_choose_expr(1, 1, g6(i));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:43: error: passing '_Atomic(int)' to parameter of incompatible type '_Atomic(struct S)'{{$}}
// CHECK-NEXT: {{.*}}.c:27:24: note: passing argument to parameter here{{$}}
int v203 = __builtin_choose_expr(1, 1, g5(i));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:43: error: passing '_Atomic(int)' to parameter of incompatible type 'struct S'{{$}}
// CHECK-NEXT: {{.*}}.c:26:78: note: passing argument to parameter here{{$}}
int v204 = __builtin_choose_expr(1, 1, g1(p));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:43: error: incompatible pointer to integer conversion passing '_Atomic(int *)' to parameter of type 'int'{{$}}
// CHECK-NEXT: {{.*}}.c:26:11: note: passing argument to parameter here{{$}}
int v205 = __builtin_choose_expr(1, 1, g4());
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:43: error: too few arguments to function call, expected 1, have 0{{$}}
// CHECK-NEXT: {{.*}}.c:26:46: note: 'g4' declared here{{$}}
int v206 = __builtin_choose_expr(1, 1, g4(1, 2));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:46: error: too many arguments to function call, expected 1, have 2{{$}}
// CHECK-NEXT: {{.*}}.c:26:46: note: 'g4' declared here{{$}}

// Members of an atomic structure.
int v207 = __builtin_choose_expr(1, 1, s.a);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: error: accessing a member of an atomic structure or union is undefined behavior{{$}}
int v208 = __builtin_choose_expr(1, 1, s.a = 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: error: accessing a member of an atomic structure or union is undefined behavior{{$}}
int v209 = __builtin_choose_expr(1, 1, s.a += 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: error: accessing a member of an atomic structure or union is undefined behavior{{$}}
int v210 = __builtin_choose_expr(1, 1, &s.a);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: accessing a member of an atomic structure or union is undefined behavior{{$}}
int v211 = __builtin_choose_expr(1, 1, _Generic(1, int: s.a));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:58: error: accessing a member of an atomic structure or union is undefined behavior{{$}}
int v212 = __builtin_choose_expr(1, 1, s.a++);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: error: accessing a member of an atomic structure or union is undefined behavior{{$}}
int v213 = __builtin_choose_expr(1, 1, --s.a);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:43: error: accessing a member of an atomic structure or union is undefined behavior{{$}}
int v214 = __builtin_choose_expr(1, 1, ps->a);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: accessing a member of an atomic structure or union is undefined behavior{{$}}
int v215 = __builtin_choose_expr(1, 1, (*ps).a);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:45: error: accessing a member of an atomic structure or union is undefined behavior{{$}}
int v216 = __builtin_choose_expr(1, 1, u.a);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: error: accessing a member of an atomic structure or union is undefined behavior{{$}}
int v217 = __builtin_choose_expr(1, 1, u.b = 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: error: accessing a member of an atomic structure or union is undefined behavior{{$}}
int v218 = __builtin_choose_expr(1, 1, mm.ms.a);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:45: error: accessing a member of an atomic structure or union is undefined behavior{{$}}
int v219 = __builtin_choose_expr(1, 1, mmp->ms.a);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:47: error: accessing a member of an atomic structure or union is undefined behavior{{$}}
int v220 = __builtin_choose_expr(1, 1, s->a);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?{{$}}
int v221 = __builtin_choose_expr(1, 1, ps.a);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: member reference base type '_Atomic(struct S) *' is not a structure or union{{$}}
int v222 = __builtin_choose_expr(1, 1, s.nosuch);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: error: accessing a member of an atomic structure or union is undefined behavior{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:42: error: no member named 'nosuch' in 'struct S'{{$}}
int v223 = __builtin_choose_expr(1, 1, ps->nosuch);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: accessing a member of an atomic structure or union is undefined behavior{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:44: error: no member named 'nosuch' in 'struct S'{{$}}
int v224 = __builtin_choose_expr(1, 1, 1 ? 1 : s.a);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:49: error: accessing a member of an atomic structure or union is undefined behavior{{$}}
int v225 = __builtin_choose_expr(1, 1, 0 && s.a);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:46: error: accessing a member of an atomic structure or union is undefined behavior{{$}}
int v226 = __builtin_choose_expr(1, 1, 0 && ps->a);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:47: error: accessing a member of an atomic structure or union is undefined behavior{{$}}
int v227 = __builtin_choose_expr(1, 1, arr.a);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:43: error: member reference base type '_Atomic(int)[3]' is not a structure or union{{$}}
int v228 = __builtin_choose_expr(1, 1, i.a);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: error: accessing a member of an atomic structure or union is undefined behavior{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:41: error: member reference base type 'int' is not a structure or union{{$}}
int v229 = __builtin_choose_expr(1, 1, i->a);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:43: error: member reference type 'int' is not a pointer{{$}}
int v230 = __builtin_choose_expr(1, 1, p.a);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: error: accessing a member of an atomic structure or union is undefined behavior{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:41: error: member reference base type 'int *' is not a structure or union{{$}}
int v231 = __builtin_choose_expr(1, 1, ip->a);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: incomplete definition of type 'struct Inc'{{$}}
// CHECK-NEXT: {{.*}}.c:13:89: note: forward declaration of 'struct Inc'{{$}}
int v232 = __builtin_choose_expr(1, 1, __builtin_offsetof(_Atomic struct S, a));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:40: error: offsetof requires struct, union, or class type, '_Atomic(struct S)' invalid{{$}}
int v233 = __builtin_choose_expr(1, 1, __builtin_offsetof(__typeof__(s), a));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:40: error: offsetof requires struct, union, or class type, 'typeof (s)' (aka '_Atomic(struct S)') invalid{{$}}
int v234 = __builtin_choose_expr(1, 1, __builtin_offsetof(struct M, ms.a));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:72: error: offsetof requires struct, union, or class type, '_Atomic(struct S)' invalid{{$}}
int *t1 = &s.a;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:13: error: accessing a member of an atomic structure or union is undefined behavior{{$}}
__extension__ int *t2 = &s.a;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:27: error: accessing a member of an atomic structure or union is undefined behavior{{$}}
int t3 = s.a;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:11: error: accessing a member of an atomic structure or union is undefined behavior{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:12: error: initializer element is not a compile-time constant{{$}}
int *t4 = &ps->a;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:14: error: accessing a member of an atomic structure or union is undefined behavior{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:11: error: initializer element is not a compile-time constant{{$}}
int t5 = sizeof(s.nosuch);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:19: error: no member named 'nosuch' in 'struct S'{{$}}
long t6 = (long)&((_Atomic struct S *)0)->a;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: error: accessing a member of an atomic structure or union is undefined behavior{{$}}

// `_Generic`.
int v241 = __builtin_choose_expr(1, 1, _Generic(i, _Atomic int: 1));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:49: error: controlling expression type 'int' not compatible with any generic association type{{$}}
int v242 = __builtin_choose_expr(1, 1, _Generic(s, _Atomic struct S: 1));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:49: error: controlling expression type 'struct S' not compatible with any generic association type{{$}}
int v243 = __builtin_choose_expr(1, 1, _Generic(ci, const _Atomic int: 1));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:67: warning: due to lvalue conversion of the controlling expression, association of type 'const _Atomic(int)' will never be selected because it is qualified{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:49: error: controlling expression type 'int' not compatible with any generic association type{{$}}
int v244 = __builtin_choose_expr(1, 1, _Generic(1, int: 1, _Atomic int: 2, const _Atomic int: 3));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:90: warning: due to lvalue conversion of the controlling expression, association of type 'const _Atomic(int)' will never be selected because it is qualified{{$}}
int v245 = __builtin_choose_expr(1, 1, _Generic(1, _Atomic int: 1, _Atomic(int): 2, int: 3));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:76: error: type '_Atomic(int)' in generic association compatible with previously specified type '_Atomic(int)'{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:60: note: compatible type '_Atomic(int)' specified here{{$}}
int v246 = __builtin_choose_expr(1, 1, _Generic(1, _Atomic(int[3]): 1, int: 2));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:52: error: _Atomic cannot be applied to array type 'int[3]' {{$}}

// Side effects in an unevaluated operand.
int o1 = sizeof(i = 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:16: warning: expression with side effects has no effect in an unevaluated context{{$}}
int o2 = sizeof(i++);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:16: warning: expression with side effects has no effect in an unevaluated context{{$}}
int o3 = sizeof(i += 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:16: warning: expression with side effects has no effect in an unevaluated context{{$}}
int o4 = sizeof(s = s);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:16: warning: expression with side effects has no effect in an unevaluated context{{$}}
int o5 = _Generic(i--, int: 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:20: warning: expression with side effects has no effect in an unevaluated context{{$}}

#endif

// CHECK-NEXT: END
