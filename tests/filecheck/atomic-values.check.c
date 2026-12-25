// RUN: %subc --target=x86_64-linux-gnu -fsyntax-only -w -DTYPES %s
// RUN: %subc --target=arm64-apple-macos -fsyntax-only -w -DTYPES %s
// RUN: out=$(%subc --target=x86_64-linux-gnu -fsyntax-only -DVALID %s 2>&1) && test -z "$out"
// RUN: out=$(%subc --target=arm64-apple-macos -fsyntax-only -DVALID %s 2>&1) && test -z "$out"
// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'initializer element is not a compile-time constant' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'initializer element is not a compile-time constant' | %filecheck %s

// The warnings about the value converted, which are not given when the destination is atomic (but
// for the null pointer that a constant other than a literal zero makes), and those about the
// operands of an operator, which are given for an atomic operand as for one of its value type (but
// for a constant operand of a logical operator, and a comparison that `_Bool` decides). Then the
// values that have no atomic type in subc though they do in Clang 18, and what else follows from
// C11 where Clang does not: a compound assignment to an atomic pointer (6.5.16.2p1), the value of a
// call of a function that returns an atomic type and of a cast to one, which has the unqualified
// type (defect report 423), a member of such a value and a member of a structure value, and the
// `const` members of an atomic structure, which make it not modifiable (6.3.2.1p1).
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

extern int ga(_Atomic char); extern int gn(char); const _Atomic int big = 300;
struct Bits { int f : 4; }; extern struct Bits bits;
struct K { const int k; int a; }; struct N { struct K in; };
struct AK { _Atomic struct K m; int n; };
extern _Atomic struct K k, k2; extern struct K nk; extern _Atomic struct N kn; extern struct N nkn;
extern struct AK ak, ak2; extern _Atomic struct K *pk; extern struct K *_Atomic kp;

#ifdef VALID

// Accepted without a diagnostic. The value of a call, of a cast and of a member of a structure value
// has no atomic type.
extern __typeof__(r1()) t1; extern int t1;
extern __typeof__((_Atomic int)4) t2; extern int t2;
extern __typeof__(+r5().m) t3; extern int t3;
extern __typeof__(r3() + 1) t4; extern int *t4;
extern __typeof__(1 ? r2() : ns) t5; extern struct S t5;
int w1 = _Generic(r1(), _Atomic int: 2, int: 1);
int w2 = sizeof(r2().a);
int w3 = sizeof(g3(1, r1(), (_Atomic(float))1));
// The value of a cast is a constant where that of the wrapped type is one.
int w4 = (_Atomic int)4;
int *w5 = (_Atomic(int *))&ni;
double w6 = (_Atomic double)2 + 1;
_Static_assert((_Atomic int)4 + 1 == 5, "");
_Static_assert((_Atomic(_Bool))2 == 1, "");
_Static_assert((_Atomic char)258 == 2, "");
int w7[(_Atomic int)3]; _Static_assert(sizeof(w7) == 3 * sizeof(int), "");
enum { W8 = (_Atomic int)8 }; _Static_assert(W8 == 8, "");
// The value converted into an atomic object.
_Atomic char w9 = 300; _Atomic unsigned w10 = -1; _Atomic(_Bool) w11 = 2; _Atomic float w12 = 1e300;
int *_Atomic w13 = 0; void *_Atomic w14 = &ni; _Atomic enum E w15 = B;
// An atomic pointer to a structure with a `const` member, and a member that is not `const`.
_Atomic struct K *w16 = &k; struct K *_Atomic w17 = &nk; int *w18 = &nk.a;

#elif defined(TYPES)

// A compound assignment to an atomic pointer: an error in Clang.
int v1 = __builtin_choose_expr(1, 1, _Generic(p += 1, int *: 1));
int v2 = __builtin_choose_expr(1, 1, _Generic(p -= 1, int *: 1));
int v3 = __builtin_choose_expr(1, 1, _Generic(p += i, int *: 1));
int v4 = __builtin_choose_expr(1, 1, _Generic(p -= c, int *: 1));
int v5 = __builtin_choose_expr(1, 1, _Generic(mm.mp += 1, int *: 1));
int v6 = __builtin_choose_expr(1, 1, _Generic(mmp->mp -= 1, int *: 1));
int v7 = __builtin_choose_expr(1, 1, _Generic((p) += 1, int *: 1));
int v8 = __builtin_choose_expr(1, 1, _Generic(p += r1(), int *: 1));
int v9 = __builtin_choose_expr(1, 1, _Generic(vp += 1, void *: 1));
int v10 = __builtin_choose_expr(1, 1, _Generic(fp += 1, int (*)(void): 1));
int v11 = __builtin_choose_expr(1, 1, (p += 1)[0]);
int v12 = __builtin_choose_expr(1, 1, *(p -= 1) = 2);

// The value of a call: its type, with every operator.
int v13 = __builtin_choose_expr(1, 1, _Generic(r1(), int: 1));
int v14 = __builtin_choose_expr(1, 1, _Generic((r1()), int: 1));
int v15 = __builtin_choose_expr(1, 1, _Generic(+r1(), int: 1));
int v16 = __builtin_choose_expr(1, 1, _Generic(~r1(), int: 1));
int v17 = __builtin_choose_expr(1, 1, _Generic(!r1(), int: 1));
int v18 = __builtin_choose_expr(1, 1, _Generic(-r1(), int: 1));
int v19 = __builtin_choose_expr(1, 1, _Generic(1 + r1(), int: 1));
int v20 = __builtin_choose_expr(1, 1, _Generic(r1() + 1, int: 1));
int v21 = __builtin_choose_expr(1, 1, _Generic(r1() + r1(), int: 1));
int v22 = __builtin_choose_expr(1, 1, _Generic(r1() - r1(), int: 1));
int v23 = __builtin_choose_expr(1, 1, _Generic(r1() * i, int: 1));
int v24 = __builtin_choose_expr(1, 1, _Generic(r1() / 2, int: 1));
int v25 = __builtin_choose_expr(1, 1, _Generic(r1() % 2, int: 1));
int v26 = __builtin_choose_expr(1, 1, _Generic(r1() & 1, int: 1));
int v27 = __builtin_choose_expr(1, 1, _Generic(r1() ^ 1, int: 1));
int v28 = __builtin_choose_expr(1, 1, _Generic(r1() | 1, int: 1));
int v29 = __builtin_choose_expr(1, 1, _Generic(r1() << 1, int: 1));
int v30 = __builtin_choose_expr(1, 1, _Generic(1 >> r1(), int: 1));
int v31 = __builtin_choose_expr(1, 1, _Generic(r1() < 2, int: 1));
int v32 = __builtin_choose_expr(1, 1, _Generic(r1() > 2, int: 1));
int v33 = __builtin_choose_expr(1, 1, _Generic(r1() <= 2, int: 1));
int v34 = __builtin_choose_expr(1, 1, _Generic(2 >= r1(), int: 1));
int v35 = __builtin_choose_expr(1, 1, _Generic(r1() == r1(), int: 1));
int v36 = __builtin_choose_expr(1, 1, _Generic(r1() != 1, int: 1));
int v37 = __builtin_choose_expr(1, 1, _Generic(r1() && 1, int: 1));
int v38 = __builtin_choose_expr(1, 1, _Generic(1 || r1(), int: 1));
int v39 = __builtin_choose_expr(1, 1, _Generic(r1() ? 1 : 2, int: 1));
int v40 = __builtin_choose_expr(1, 1, _Generic(1 ? r1() : 2, int: 1));
int v41 = __builtin_choose_expr(1, 1, _Generic(1 ? r1() : r1(), int: 1));
int v42 = __builtin_choose_expr(1, 1, _Generic(r1() ?: 2, int: 1));
int v43 = __builtin_choose_expr(1, 1, _Generic((1, r1()), int: 1));
int v44 = __builtin_choose_expr(1, 1, _Generic(ni = r1(), int: 1));
int v45 = __builtin_choose_expr(1, 1, _Generic(ni = (1, r1()), int: 1));
int v46 = __builtin_choose_expr(1, 1, _Generic(ni += r1(), int: 1));
int v47 = __builtin_choose_expr(1, 1, _Generic(ni <<= r1(), int: 1));
int v48 = __builtin_choose_expr(1, 1, _Generic(i += r1(), int: 1));
int v49 = __builtin_choose_expr(1, 1, _Generic(i = r1(), int: 1));
int v50 = __builtin_choose_expr(1, 1, _Generic(np[r1()], int: 1));
int v51 = __builtin_choose_expr(1, 1, _Generic(r1()[np], int: 1));
int v52 = __builtin_choose_expr(1, 1, _Generic(g1(r1()), int: 1));
int v53 = __builtin_choose_expr(1, 1, _Generic(g2(r1()), int: 1));
int v54 = __builtin_choose_expr(1, 1, _Generic(g3(1, r1()), int: 1));
int v55 = __builtin_choose_expr(1, 1, _Generic(g4(r1()), int: 1));
int v56 = __builtin_choose_expr(1, 1, _Generic(r3() == np, int: 1));
int v57 = __builtin_choose_expr(1, 1, _Generic(r3() == 0, int: 1));
int v58 = __builtin_choose_expr(1, 1, _Generic(!r3(), int: 1));
int v59 = __builtin_choose_expr(1, 1, _Generic(*r3(), int: 1));
int v60 = __builtin_choose_expr(1, 1, _Generic(r3()[1], int: 1));
int v61 = __builtin_choose_expr(1, 1, _Generic(r3() ? 1 : 2, int: 1));
int v62 = __builtin_choose_expr(1, 1, _Generic(r3() && r1(), int: 1));
int v63 = __builtin_choose_expr(1, 1, _Generic(r2().a, int: 1));
int v64 = __builtin_choose_expr(1, 1, _Generic(r4()(), int: 1));
int v65 = __builtin_choose_expr(1, 1, _Generic((*r4())(), int: 1));
int v66 = __builtin_choose_expr(1, 1, _Generic(nc = r1(), char: 1));
int v67 = __builtin_choose_expr(1, 1, _Generic(c = r1(), char: 1));
int v68 = __builtin_choose_expr(1, 1, _Generic(nf = r1(), float: 1));
int v69 = __builtin_choose_expr(1, 1, _Generic((float)r1(), float: 1));
int v70 = __builtin_choose_expr(1, 1, _Generic((long)r1(), long: 1));
int v71 = __builtin_choose_expr(1, 1, _Generic((long)r3(), long: 1));
int v72 = __builtin_choose_expr(1, 1, _Generic(r3(), int *: 1));
int v73 = __builtin_choose_expr(1, 1, _Generic(r3() + 1, int *: 1));
int v74 = __builtin_choose_expr(1, 1, _Generic(1 + r3(), int *: 1));
int v75 = __builtin_choose_expr(1, 1, _Generic(r3() - 1, int *: 1));
int v76 = __builtin_choose_expr(1, 1, _Generic(np = r3(), int *: 1));
int v77 = __builtin_choose_expr(1, 1, _Generic(np += r1(), int *: 1));
int v78 = __builtin_choose_expr(1, 1, _Generic(np + r1(), int *: 1));
int v79 = __builtin_choose_expr(1, 1, _Generic(1 ? r3() : np, int *: 1));
int v80 = __builtin_choose_expr(1, 1, _Generic(1 ? r3() : 0, int *: 1));
int v81 = __builtin_choose_expr(1, 1, _Generic((int *)r3(), int *: 1));
int v82 = __builtin_choose_expr(1, 1, _Generic(&*r3(), int *: 1));
int v83 = __builtin_choose_expr(1, 1, _Generic(p = r3(), int *: 1));
int v84 = __builtin_choose_expr(1, 1, _Generic(r2(), struct S: 1));
int v85 = __builtin_choose_expr(1, 1, _Generic(ns = r2(), struct S: 1));
int v86 = __builtin_choose_expr(1, 1, _Generic(s = r2(), struct S: 1));
int v87 = __builtin_choose_expr(1, 1, _Generic(1 ? r2() : ns, struct S: 1));
int v88 = __builtin_choose_expr(1, 1, _Generic(1 ? r2() : r2(), struct S: 1));
int v89 = __builtin_choose_expr(1, 1, _Generic(1 ? s : r2(), struct S: 1));
int v90 = __builtin_choose_expr(1, 1, _Generic((struct S)r2(), struct S: 1));
int v91 = __builtin_choose_expr(1, 1, _Generic((0, r2()), struct S: 1));
int v92 = __builtin_choose_expr(1, 1, g5(r2()));
int v93 = __builtin_choose_expr(1, 1, g6(r2()));
int v94 = __builtin_choose_expr(1, 1, g3(1, r2()));
int v95 = __builtin_choose_expr(1, 1, ((void)r1(), 1));
int v96 = __builtin_choose_expr(1, 1, (r1(), 1));
int v97 = __builtin_choose_expr(1, 1, (int)r1());
int v98 = __builtin_choose_expr(1, 1, (_Bool)r3());
int v99 = __builtin_choose_expr(1, 1, _Generic(r1(), _Atomic int: 2, int: 1));
int v100 = __builtin_choose_expr(1, 1, _Generic(r4(), int (*)(void): 1));
int v101 = __builtin_choose_expr(1, 1, ((void)r2(), 1));
int v102 = __builtin_choose_expr(1, 1, ((_Atomic(void))1, 1));

// The value of a cast to an atomic type.
int v103 = __builtin_choose_expr(1, 1, _Generic((_Atomic int)4, int: 1));
int v104 = __builtin_choose_expr(1, 1, _Generic((const _Atomic int)4, int: 1));
int v105 = __builtin_choose_expr(1, 1, _Generic(-(_Atomic int)4, int: 1));
int v106 = __builtin_choose_expr(1, 1, _Generic(+(_Atomic int)4, int: 1));
int v107 = __builtin_choose_expr(1, 1, _Generic(~(_Atomic int)4, int: 1));
int v108 = __builtin_choose_expr(1, 1, _Generic(!(_Atomic int)4, int: 1));
int v109 = __builtin_choose_expr(1, 1, _Generic((_Atomic int)4 + 1, int: 1));
int v110 = __builtin_choose_expr(1, 1, _Generic(1 + (_Atomic int)4, int: 1));
int v111 = __builtin_choose_expr(1, 1, _Generic((_Atomic int)4 * (_Atomic int)5, int: 1));
int v112 = __builtin_choose_expr(1, 1, _Generic((_Atomic int)4 - 1, int: 1));
int v113 = __builtin_choose_expr(1, 1, _Generic((_Atomic int)4 / 2, int: 1));
int v114 = __builtin_choose_expr(1, 1, _Generic((_Atomic int)4 % 3, int: 1));
int v115 = __builtin_choose_expr(1, 1, _Generic((_Atomic int)4 & 1, int: 1));
int v116 = __builtin_choose_expr(1, 1, _Generic((_Atomic int)4 | 1, int: 1));
int v117 = __builtin_choose_expr(1, 1, _Generic((_Atomic int)4 ^ ni, int: 1));
int v118 = __builtin_choose_expr(1, 1, _Generic((_Atomic int)4 << 1, int: 1));
int v119 = __builtin_choose_expr(1, 1, _Generic((_Atomic int)4 >> 1, int: 1));
int v120 = __builtin_choose_expr(1, 1, _Generic((_Atomic int)4 ? 1 : 2, int: 1));
int v121 = __builtin_choose_expr(1, 1, _Generic((_Atomic int)i && ni, int: 1));
int v122 = __builtin_choose_expr(1, 1, _Generic(ni || (_Atomic int)i, int: 1));
int v123 = __builtin_choose_expr(1, 1, _Generic((_Atomic int)4 == 4, int: 1));
int v124 = __builtin_choose_expr(1, 1, _Generic((_Atomic int)4 != 4, int: 1));
int v125 = __builtin_choose_expr(1, 1, _Generic((_Atomic int)4 < 4, int: 1));
int v126 = __builtin_choose_expr(1, 1, _Generic((_Atomic int)4 > 4, int: 1));
int v127 = __builtin_choose_expr(1, 1, _Generic((_Atomic int)4 <= 4, int: 1));
int v128 = __builtin_choose_expr(1, 1, _Generic((_Atomic int)4 >= 4, int: 1));
int v129 = __builtin_choose_expr(1, 1, _Generic(1 ? (_Atomic int)4 : 2, int: 1));
int v130 = __builtin_choose_expr(1, 1, _Generic(1 ? (_Atomic int)4 : (_Atomic int)5, int: 1));
int v131 = __builtin_choose_expr(1, 1, _Generic(ni = (_Atomic int)4, int: 1));
int v132 = __builtin_choose_expr(1, 1, _Generic(ni = (1, (_Atomic int)4), int: 1));
int v133 = __builtin_choose_expr(1, 1, _Generic(ni += (_Atomic int)4, int: 1));
int v134 = __builtin_choose_expr(1, 1, _Generic(np[(_Atomic int)4], int: 1));
int v135 = __builtin_choose_expr(1, 1, _Generic(g1((_Atomic int)4), int: 1));
int v136 = __builtin_choose_expr(1, 1, _Generic(g4((_Atomic int)4), int: 1));
int v137 = __builtin_choose_expr(1, 1, _Generic((int)(_Atomic int)4, int: 1));
int v138 = __builtin_choose_expr(1, 1, _Generic((_Atomic int)(_Atomic int)4, int: 1));
int v139 = __builtin_choose_expr(1, 1, _Generic((_Atomic int)i, int: 1));
int v140 = __builtin_choose_expr(1, 1, _Generic(*(_Atomic(int *))np, int: 1));
int v141 = __builtin_choose_expr(1, 1, _Generic((_Atomic(int *))np == np, int: 1));
int v142 = __builtin_choose_expr(1, 1, _Generic(ni = (_Atomic double)4, int: 1));
int v143 = __builtin_choose_expr(1, 1, _Generic(((_Atomic(struct S))s).a, int: 1));
int v144 = __builtin_choose_expr(1, 1, _Generic(nf = (_Atomic int)4, float: 1));
int v145 = __builtin_choose_expr(1, 1, _Generic((_Atomic(float))ni, float: 1));
int v146 = __builtin_choose_expr(1, 1, _Generic((_Atomic double)ni + 1, double: 1));
int v147 = __builtin_choose_expr(1, 1, _Generic((_Atomic double)ni, double: 1));
int v148 = __builtin_choose_expr(1, 1, _Generic((long)(_Atomic int)4, long: 1));
int v149 = __builtin_choose_expr(1, 1, _Generic((_Atomic long)(_Atomic int)4, long: 1));
int v150 = __builtin_choose_expr(1, 1, _Generic((char)(_Atomic int)4, char: 1));
int v151 = __builtin_choose_expr(1, 1, _Generic(np + (_Atomic int)4, int *: 1));
int v152 = __builtin_choose_expr(1, 1, _Generic(np = (_Atomic(int *))np, int *: 1));
int v153 = __builtin_choose_expr(1, 1, _Generic(np = (_Atomic(int *))0, int *: 1));
int v154 = __builtin_choose_expr(1, 1, _Generic(p = (_Atomic(int *))np, int *: 1));
int v155 = __builtin_choose_expr(1, 1, _Generic(p = (_Atomic(int *))0, int *: 1));
int v156 = __builtin_choose_expr(1, 1, _Generic((struct S)ns, struct S: 1));
int v157 = __builtin_choose_expr(1, 1, _Generic(ns = (struct S)s, struct S: 1));
int v158 = __builtin_choose_expr(1, 1, _Generic(ns = (_Atomic(struct S))ns, struct S: 1));
int v159 = __builtin_choose_expr(1, 1, _Generic(ns = (_Atomic(struct S))s, struct S: 1));
int v160 = __builtin_choose_expr(1, 1, (_Atomic(_Bool))2);
int v161 = __builtin_choose_expr(1, 1, (_Atomic(_Complex double))1);
int v162 = __builtin_choose_expr(1, 1, (_Atomic(enum E))1);
int v163 = __builtin_choose_expr(1, 1, ((void)(_Atomic int)4, 1));
int v164 = __builtin_choose_expr(1, 1, _Generic((_Atomic int)1, _Atomic int: 2, int: 1));
int v165 = __builtin_choose_expr(1, 1, _Generic((_Atomic int *)&ni, _Atomic int *: 1));

// The value of an atomic member of a structure value.
int v166 = __builtin_choose_expr(1, 1, _Generic(r5().m, int: 1));
int v167 = __builtin_choose_expr(1, 1, _Generic(r5().m + 1, int: 1));
int v168 = __builtin_choose_expr(1, 1, _Generic(1 + r5().m, int: 1));
int v169 = __builtin_choose_expr(1, 1, _Generic((mm = mm).m, int: 1));
int v170 = __builtin_choose_expr(1, 1, _Generic(!r5().mp, int: 1));
int v171 = __builtin_choose_expr(1, 1, _Generic(r5().mp, int *: 1));
int v172 = __builtin_choose_expr(1, 1, _Generic(r5().mp + 1, int *: 1));
int v173 = __builtin_choose_expr(1, 1, _Generic(r5().ms, struct S: 1));

// Structures with a `const` member that are not assigned.
int v174 = __builtin_choose_expr(1, 1, pk = &k);
int v175 = __builtin_choose_expr(1, 1, ak.n = 1);
int v176 = __builtin_choose_expr(1, 1, kp = &nk);
int v177 = __builtin_choose_expr(1, 1, kp->a = 1);

#else

// Warnings about the value converted: none for an atomic destination.
int v178 = ((void)(c = 300), 1);
int v179 = ((void)(ui = -1), 1);
int v180 = ((void)(uc = -1), 1);
int v181 = ((void)(uc = 256), 1);
int v182 = ((void)(i = 1.5), 1);
int v183 = ((void)(i = 1e30), 1);
int v184 = ((void)(b = &ni), 1);
int v185 = ((void)(b = "a"), 1);
int v186 = ((void)(nb = "a"), 1);
int v187 = ((void)(b = 1.5), 1);
int v188 = ((void)(b = 2), 1);
int v189 = ((void)(nb = 2), 1);
int v190 = ((void)(f = 1e300), 1);
int v191 = ((void)(nf = 1e300), 1);
int v192 = ((void)(e = B), 1);
int v193 = ((void)(e = e2), 1);
int v194 = ((void)(e = ne2), 1);
int v195 = ((void)(ne = e2), 1);
int v196 = ((void)(ga(300)), 1);
int v197 = ((void)(c += 300), 1);
int v198 = ((void)(nc += 300), 1);
int v199 = ((void)(c = i ? 300 : 1), 1);
int v200 = ((void)(i = 1u << 31), 1);
int v201 = ((void)(i = 2147483648), 1);
int v202 = ((void)(i += 1), 1);
int v203 = ((void)(nc = c), 1);
int v204 = ((void)(bits.f = big), 1);
int v205 = ((void)(uc < 0), 1);
int v206 = ((void)(b < 0), 1);
int v207 = ((void)(ui < 0), 1);
int v208 = ((void)(i = i), 1);
int v209 = ((void)(uc << 9), 1);
int v210 = ((void)(i && 5), 1);
int v211 = ((void)(i || 5), 1);
int v212 = ((void)(i + (void *)0), 1);
int v213 = ((void)(p + 1 > p), 1);
int v214 = ((void)(p < 0), 1);
int v215 = ((void)(-ui), 1);
int v216 = ((void)(i == 1), 1);
int v217 = ((void)(b--), 1);
int v218 = ((void)(b = !b), 1);
int v219 = ((void)(~b), 1);
int v220 = ((void)(b += 1), 1);
int v221 = ((void)(b *= 2), 1);
int v222 = ((void)(b <<= 1), 1);
int v223 = ((void)(sizeof(p) / sizeof(p[0])), 1);

// Given for a plain destination, and for a null pointer.
int v224 = ((void)(nc = 300), 1);
// CHECK: {{.*}}.c:[[@LINE-1]]:25: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44{{$}}
int v225 = ((void)(bits.f = 300), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:27: warning: implicit truncation from 'int' to bit-field changes value from 300 to -4{{$}}
int v226 = ((void)(gn(300)), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:23: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44{{$}}
int v227 = ((void)(nc = ni ? 300 : 1), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:30: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44{{$}}
int v228 = ((void)(nuc = 256), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:26: warning: implicit conversion from 'int' to 'unsigned char' changes value from 256 to 0{{$}}
int v229 = ((void)(ni = 1.5), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:25: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1{{$}}
int v230 = ((void)(ni = 1e30), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:25: warning: implicit conversion of out of range value from 'double' to 'int' is undefined{{$}}
int v231 = ((void)(nb = &ni), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:26: warning: address of 'ni' will always evaluate to 'true'{{$}}
int v232 = ((void)(nb = 1.5), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:25: warning: implicit conversion from 'double' to '_Bool' changes value from 1.5 to true{{$}}
int v233 = ((void)(p = 0 * 1), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:26: warning: expression which evaluates to zero treated as a null pointer constant of type '_Atomic(int *)'{{$}}
int v234 = ((void)(p = (int)0), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:24: warning: expression which evaluates to zero treated as a null pointer constant of type '_Atomic(int *)'{{$}}
int v235 = ((void)(np = 0 * 1), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:27: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'{{$}}
int v236 = ((void)((p = (void *)0, i = (void *)0)), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:38: error: incompatible pointer to integer conversion assigning to '_Atomic(int)' from 'void *'{{$}}
int v237 = ((void)(ni = (void *)0), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:23: error: incompatible pointer to integer conversion assigning to 'int' from 'void *'{{$}}
int v238 = ((void)(ne = C), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:25: warning: implicit conversion from enumeration type 'enum F' to different enumeration type 'enum E'{{$}}
int v239 = ((void)(ne = ne2), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:25: warning: implicit conversion from enumeration type 'enum F' to different enumeration type 'enum E'{{$}}

// Given for the operands of an operator.
int v240 = ((void)(!i == ni), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:20: warning: logical not is only applied to the left hand side of this comparison{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:20: note: add parentheses after the '!' to evaluate the comparison first{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:20: note: add parentheses around left hand side expression to silence this warning{{$}}
int v241 = ((void)(!i & 1), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:20: warning: logical not is only applied to the left hand side of this bitwise operator{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:20: note: add parentheses after the '!' to evaluate the bitwise operator first{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:20: note: add parentheses around left hand side expression to silence this warning{{$}}
int v242 = ((void)(i & 1 == 2), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:22: warning: & has lower precedence than ==; == will be evaluated first{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:22: note: place parentheses around the '==' expression to silence this warning{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:22: note: place parentheses around the & expression to evaluate it first{{$}}
int v243 = ((void)(ni & 1 == 2), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:23: warning: & has lower precedence than ==; == will be evaluated first{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:23: note: place parentheses around the '==' expression to silence this warning{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:23: note: place parentheses around the & expression to evaluate it first{{$}}
int v244 = ((void)(i << 40), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:22: warning: shift count >= width of type{{$}}
int v245 = ((void)(i <<= 40), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:22: warning: shift count >= width of type{{$}}
int v246 = ((void)(i <<= -1), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:22: warning: shift count is negative{{$}}
int v247 = ((void)(i << -1), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:22: warning: shift count is negative{{$}}
int v248 = ((void)(i / 0), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:22: warning: division by zero is undefined{{$}}
int v249 = ((void)(i /= 0), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:22: warning: division by zero is undefined{{$}}
int v250 = ((void)(i % 0), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:22: warning: remainder by zero is undefined{{$}}
int v251 = ((void)(ni && 5), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:23: warning: use of logical '&&' with constant operand{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:23: note: use '&' for a bitwise operation{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:23: note: remove constant to silence this warning{{$}}
int v252 = ((void)(p != 1), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:22: warning: comparison between pointer and integer ('int *' and 'int'){{$}}
int v253 = ((void)(c << 40 | 1), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:22: warning: shift count >= width of type{{$}}

// Not values of an object: errors as for a call or a cast of the value type.
int v254 = __builtin_choose_expr(1, 1, r1() = 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:45: error: expression is not assignable{{$}}
int v255 = __builtin_choose_expr(1, 1, r1()++);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:44: error: expression is not assignable{{$}}
int v256 = __builtin_choose_expr(1, 1, &r1());
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:40: error: cannot take the address of an rvalue of type 'int'{{$}}
int v257 = __builtin_choose_expr(1, 1, r2().a = 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:47: error: expression is not assignable{{$}}
int v258 = __builtin_choose_expr(1, 1, (_Atomic int)4 = 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:55: error: expression is not assignable{{$}}
int v259 = __builtin_choose_expr(1, 1, &(_Atomic int)4);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:40: error: cannot take the address of an rvalue of type 'int'{{$}}
int v260 = __builtin_choose_expr(1, 1, (_Atomic(struct S))1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:40: error: used type 'struct S' where arithmetic or pointer type is required{{$}}
int v261 = __builtin_choose_expr(1, 1, (_Atomic(int *))1.0);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:56: error: operand of type 'double' cannot be cast to a pointer type{{$}}
int v262 = __builtin_choose_expr(1, 1, (_Atomic(int[3]))np);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: error: _Atomic cannot be applied to array type 'int[3]' {{$}}
int v263 = __builtin_choose_expr(1, 1, np == (_Atomic char)0);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:46: warning: comparing a pointer to a null character constant; did you mean to compare to (void *)0?{{$}}
int v264 = __builtin_choose_expr(1, 1, p += nd);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: invalid operands to binary expression ('_Atomic(int *)' and 'double'){{$}}
int v265 = __builtin_choose_expr(1, 1, p -= p);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: invalid operands to binary expression ('_Atomic(int *)' and '_Atomic(int *)'){{$}}
int v266 = __builtin_choose_expr(1, 1, p -= np);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: invalid operands to binary expression ('_Atomic(int *)' and 'int *'){{$}}
int v267 = __builtin_choose_expr(1, 1, p += p);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: invalid operands to binary expression ('_Atomic(int *)' and '_Atomic(int *)'){{$}}
int v268 = __builtin_choose_expr(1, 1, ip += 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:43: error: arithmetic on a pointer to an incomplete type 'struct Inc'{{$}}
// CHECK-NEXT: {{.*}}.c:18:89: note: forward declaration of 'struct Inc'{{$}}
int v269 = __builtin_choose_expr(1, 1, p *= r1());
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: invalid operands to binary expression ('_Atomic(int *)' and 'int'){{$}}
int v270 = __builtin_choose_expr(1, 1, r1() * r3());
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:45: error: invalid operands to binary expression ('int' and 'int *'){{$}}
int v271 = __builtin_choose_expr(1, 1, _Generic(r1(), _Atomic int: 1));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:49: error: controlling expression type 'int' not compatible with any generic association type{{$}}
int v272 = __builtin_choose_expr(1, 1, _Generic((_Atomic int)1, _Atomic int: 1));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:49: error: controlling expression type 'int' not compatible with any generic association type{{$}}

// Structures with a `const` member.
int v273 = __builtin_choose_expr(1, 1, k = k2);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: cannot assign to variable 'k' with const-qualified data member 'k'{{$}}
// CHECK-NEXT: {{.*}}.c:38:22: note: data member 'k' declared const here{{$}}
int v274 = __builtin_choose_expr(1, 1, k = nk);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: cannot assign to variable 'k' with const-qualified data member 'k'{{$}}
// CHECK-NEXT: {{.*}}.c:38:22: note: data member 'k' declared const here{{$}}
int v275 = __builtin_choose_expr(1, 1, kn = nkn);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:43: error: cannot assign to variable 'kn' with nested const-qualified data member 'k'{{$}}
// CHECK-NEXT: {{.*}}.c:38:22: note: nested data member 'k' declared const here{{$}}
int v276 = __builtin_choose_expr(1, 1, *pk = nk);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:44: error: cannot assign to lvalue with const-qualified data member 'k'{{$}}
// CHECK-NEXT: {{.*}}.c:38:22: note: data member 'k' declared const here{{$}}
int v277 = __builtin_choose_expr(1, 1, ak = ak2);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:43: error: cannot assign to variable 'ak' with nested const-qualified data member 'k'{{$}}
// CHECK-NEXT: {{.*}}.c:38:22: note: nested data member 'k' declared const here{{$}}
int v278 = __builtin_choose_expr(1, 1, ak.m = nk);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:45: error: cannot assign to non-static data member 'm' with const-qualified data member 'k'{{$}}
// CHECK-NEXT: {{.*}}.c:38:22: note: data member 'k' declared const here{{$}}
int v279 = __builtin_choose_expr(1, 1, *kp = nk);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:44: error: cannot assign to lvalue with const-qualified data member 'k'{{$}}
// CHECK-NEXT: {{.*}}.c:38:22: note: data member 'k' declared const here{{$}}
int v280 = __builtin_choose_expr(1, 1, kp->k = 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:46: error: cannot assign to non-static data member 'k' with const-qualified type 'const int'{{$}}
// CHECK-NEXT: {{.*}}.c:38:22: note: non-static data member 'k' declared const here{{$}}

#endif

// CHECK-NEXT: END
