// RUN: %subc --target=arm64-apple-macos -fsyntax-only %s 2>&1 | %filecheck %s

// The composite type of two declarations keeps the typedef names of the one whose type it is, and
// one made of the parts of both the names in these, as in Clang.

typedef unsigned long size_t;
typedef const size_t CS;
typedef size_t Row[3];
typedef size_t Unk[];
extern const size_t list[]; const size_t list[] = {1, 2};
extern size_t a1[]; extern size_t a1[4];
extern size_t a2[4]; extern size_t a2[];
extern unsigned long a3[]; extern size_t a3[4];
extern size_t a4[]; extern unsigned long a4[4];
extern Row a5[]; extern Row a5[4];
extern Unk a6; extern size_t a6[4];
extern CS a7[]; extern const size_t a7[4];
extern int (*a8[])(size_t); extern int (*a8[4])();
extern int (*a9[])(); extern int (*a9[4])(size_t);
size_t f1(size_t); unsigned long f1(unsigned long);
size_t f2(); size_t f2(size_t);
size_t f3(size_t); size_t f3();
extern size_t (*p1)[]; extern size_t (*p1)[4];
extern size_t (*p2)[4]; extern size_t (*p2)[];
extern void (*p3)(size_t (*)[3], int (*)[]); extern void (*p3)(unsigned long (*)[], int (*)[4]);
extern void (^b1)(size_t (*)[3], int (*)[]); extern void (^b1)(unsigned long (*)[], int (*)[4]);
extern void (^b2)(int); extern void (^b2)(const int);

// CHECK: [[@LINE+1]]:8: warning: incompatible pointer types initializing 'float *' with an expression of type 'const size_t (*)[2]' (aka 'const unsigned long (*)[2]')
float *q_list = &list;
// CHECK: [[@LINE+1]]:8: warning: incompatible pointer types initializing 'float *' with an expression of type 'size_t (*)[4]' (aka 'unsigned long (*)[4]')
float *q_a1 = &a1;
// CHECK: [[@LINE+1]]:8: warning: incompatible pointer types initializing 'float *' with an expression of type 'size_t (*)[4]' (aka 'unsigned long (*)[4]')
float *q_a2 = &a2;
// CHECK: [[@LINE+1]]:8: warning: incompatible pointer types initializing 'float *' with an expression of type 'size_t (*)[4]' (aka 'unsigned long (*)[4]')
float *q_a3 = &a3;
// CHECK: [[@LINE+1]]:8: warning: incompatible pointer types initializing 'float *' with an expression of type 'unsigned long (*)[4]'
float *q_a4 = &a4;
// CHECK: [[@LINE+1]]:8: warning: incompatible pointer types initializing 'float *' with an expression of type 'Row (*)[4]' (aka 'unsigned long (*)[4][3]')
float *q_a5 = &a5;
// CHECK: [[@LINE+1]]:8: warning: incompatible pointer types initializing 'float *' with an expression of type 'size_t (*)[4]' (aka 'unsigned long (*)[4]')
float *q_a6 = &a6;
// CHECK: [[@LINE+1]]:8: warning: incompatible pointer types initializing 'float *' with an expression of type 'const size_t (*)[4]' (aka 'const unsigned long (*)[4]')
float *q_a7 = &a7;
// CHECK: [[@LINE+1]]:8: warning: incompatible pointer types initializing 'float *' with an expression of type 'int (*(*)[4])(size_t)' (aka 'int (*(*)[4])(unsigned long)')
float *q_a8 = &a8;
// CHECK: [[@LINE+1]]:8: warning: incompatible pointer types initializing 'float *' with an expression of type 'int (*(*)[4])(size_t)' (aka 'int (*(*)[4])(unsigned long)')
float *q_a9 = &a9;
// CHECK: [[@LINE+1]]:8: warning: incompatible pointer types initializing 'float *' with an expression of type 'size_t (*)(size_t)' (aka 'unsigned long (*)(unsigned long)')
float *q_f1 = &f1;
// CHECK: [[@LINE+1]]:8: warning: incompatible pointer types initializing 'float *' with an expression of type 'size_t (*)(size_t)' (aka 'unsigned long (*)(unsigned long)')
float *q_f2 = &f2;
// CHECK: [[@LINE+1]]:8: warning: incompatible pointer types initializing 'float *' with an expression of type 'size_t (*)(size_t)' (aka 'unsigned long (*)(unsigned long)')
float *q_f3 = &f3;
// CHECK: [[@LINE+1]]:8: warning: incompatible pointer types initializing 'float *' with an expression of type 'size_t (**)[4]' (aka 'unsigned long (**)[4]')
float *q_p1 = &p1;
// CHECK: [[@LINE+1]]:8: warning: incompatible pointer types initializing 'float *' with an expression of type 'size_t (**)[4]' (aka 'unsigned long (**)[4]')
float *q_p2 = &p2;
// CHECK: [[@LINE+1]]:8: warning: incompatible pointer types initializing 'float *' with an expression of type 'void (**)(size_t (*)[3], int (*)[4])' (aka 'void (**)(unsigned long (*)[3], int (*)[4])')
float *q_p3 = &p3;
// CHECK: [[@LINE+1]]:8: warning: incompatible pointer types initializing 'float *' with an expression of type 'void (^*)(size_t (*)[3], int (*)[4])'
float *q_b1 = &b1;
// CHECK: [[@LINE+1]]:8: warning: incompatible pointer types initializing 'float *' with an expression of type 'void (^*)(const int)'
float *q_b2 = &b2;

// The qualifiers of a parameter itself do not count, in types that differ in something else too.

enum E { E1 };
union __attribute__((transparent_union)) TU { int *ip; float *fp; };
extern void c1(const char *const, int (*)()); extern void c1(const char *, int (*)(int));
extern void c2(const char *, int (*)[]); extern void c2(const char *const, int (*)[4]);
extern void c3(const enum E, int (*)()); extern void c3(unsigned, int (*)(size_t));
extern void (*c4)(const size_t, size_t (*)[]); extern void (*c4)(CS, size_t (*)[3]);
extern void c5(CS, int (*)(int)); extern void c5(size_t, int (*)());
extern void c6(union TU, int (*)()); extern void c6(int *const, int (*)(int));
void c7(int *const p, int (*q)()); void c7(int *p, int (*q)(int)) {}
extern void c8(size_t *volatile, int (*)[3]); extern void c8(size_t *const, int (*)[]);

// CHECK: [[@LINE+1]]:8: warning: incompatible pointer types initializing 'float *' with an expression of type 'void (*)(const char *, int (*)(int))'
float *r1 = &c1;
// CHECK: [[@LINE+1]]:8: warning: incompatible pointer types initializing 'float *' with an expression of type 'void (*)(const char *const, int (*)[4])'
float *r2 = &c2;
// CHECK: [[@LINE+1]]:8: warning: incompatible pointer types initializing 'float *' with an expression of type 'void (*)(unsigned int, int (*)(size_t))' (aka 'void (*)(unsigned int, int (*)(unsigned long))')
float *r3 = &c3;
// CHECK: [[@LINE+1]]:8: warning: incompatible pointer types initializing 'float *' with an expression of type 'void (**)(CS, size_t (*)[3])' (aka 'void (**)(const unsigned long, unsigned long (*)[3])')
float *r4 = &c4;
// CHECK: [[@LINE+1]]:8: warning: incompatible pointer types initializing 'float *' with an expression of type 'void (*)(CS, int (*)(int))' (aka 'void (*)(const unsigned long, int (*)(int))')
float *r5 = &c5;
// CHECK: [[@LINE+1]]:8: warning: incompatible pointer types initializing 'float *' with an expression of type 'void (*)(int *const, int (*)(int))'
float *r6 = &c6;
// CHECK: [[@LINE+1]]:8: warning: incompatible pointer types initializing 'float *' with an expression of type 'void (*)(int *, int (*)(int))'
float *r7 = &c7;
// CHECK: [[@LINE+1]]:8: warning: incompatible pointer types initializing 'float *' with an expression of type 'void (*)(size_t *volatile, int (*)[3])' (aka 'void (*)(unsigned long *volatile, int (*)[3])')
float *r8 = &c8;
