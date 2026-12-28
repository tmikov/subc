// RUN: { echo BEGIN; %subc --target=x86_64-linux-gnu -fsyntax-only -Xsubc-parse-bodies %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo END; } | %filecheck %s

// Functions used and not defined whose declarations are inline in GNU's sense and in C11's, and
// uses in an operand that is not evaluated, after an attribute with an operand of its own. The
// expectations are Clang 18's.

static int s1(void);
static int s2(void);
static int s3(void);
unsigned long c2(void) { return sizeof(*(int __attribute__((aligned(8))) *)s1()); }
unsigned long c3(void) {
  return sizeof(struct { int i __attribute__((aligned(sizeof(s2())))); int a[sizeof(s3())]; }); }
static int a1(void);
int ua1(void) { return a1(); }
static __inline__ __attribute__((gnu_inline)) int a1(void);
int a2(void);
int ua2(void) { return a2(); }
__inline__ __attribute__((gnu_inline)) int a2(void);
inline int a3(void);
int ua3(void) { return a3(); }
__inline__ __attribute__((gnu_inline)) int a3(void);
static inline int a4(void);
int ua4(void) { return a4(); }
static __inline__ __attribute__((gnu_inline)) int a4(void);
int a5(void);
int ua5(void) { return a5(); }
inline int a5(void);
__inline__ __attribute__((gnu_inline)) int a5(void);
inline int a5(void);
int ub5(void) { return a5(); }
int a6(void);
int ua6(void) { return a6(); }
__inline__ __attribute__((gnu_inline)) int a6(void);
inline int a6(void);
int ub6(void) { return a6(); }
static int a7(void);
int ua7(void) { return a7(); }
static inline int a7(void);
static __inline__ __attribute__((gnu_inline)) int a7(void);
static inline int a7(void);
int ub7(void) { return a7(); }

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:10:61: warning: 'aligned' attribute ignored when parsing type
// CHECK-NEXT: {{.*}}.c:10:41: warning: cast to 'int *' from smaller integer type 'int'
// CHECK-NEXT: {{.*}}.c:13:12: warning: function 'a1' has internal linkage but is not defined
// CHECK-NEXT: {{.*}}.c:14:24: note: used here
// CHECK-NEXT: {{^}}END{{$}}
