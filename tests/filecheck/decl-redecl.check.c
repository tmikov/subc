// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o; o -pedantic; o -pedantic-errors; echo END; } | %filecheck %s

// Redeclarations at file scope through the parser, with Clang's texts and notes: conflicting
// types of objects and functions, a different kind of symbol, linkage, definitions, typedef
// names (the same type is allowed; the texts spell `typeof(...)` and the qualifiers of
// parameters as Clang does), arrays completed later and the composite types of functions.
// clang-format off
int a;
long a;
int f(int);
int f(long);
int g(int);
long g(int);
extern int *p;
extern const int *p;

int f2(void);
int f2;
int x;
int x(void);
typedef int T;
int T;
int y;
typedef int y;

int a3;
static int a3;
extern int b3;
static int b3;
static int c3;
extern int c3;
static int d3;
int d3;
void f3(void);
static void f3(void);
static void g3(void);
void g3(void);
static void h3(void);
extern void h3(void);
int f4(void);
static int f4(void) { return 0; }

int b5;
int b5;
int f5(void) { return 0; }
int f5(void) { return 1; }
int f5(void) { return 2; }

typedef int T6;
typedef int T6;
typedef long T6;
typedef const int CT6;
typedef int CT6;
typedef int T7;
typedef __typeof__(int *) T7;
typedef __typeof__(int *) T8;
typedef int T8;
typedef const __typeof__(int) T9;
typedef long T9;
typedef void T10(int);
typedef void T10(int *const);
typedef void T11(int);
typedef void T11(const int);
typedef void T12(int);
typedef void T12(int a[const 3]);
typedef __typeof__(int) T13;
typedef int T13;

extern int a11[];
int a11[3];
extern int b11[3];
int b11[4];
int c11[];
int c11[5];
extern int (*d11)[];
extern int (*d11)[3];
extern int e11[][3];
extern int e11[2][];

int f12();
int f12(int);
int g12(int);
int g12();
int h12();
int h12(float);
int k12(float);
int k12();
int m12();
int m12(char);
int n12();
int n12(int, ...);
int p12(float);
int p12(float a) { return 0; }

int f14(const int);
int f14(int);
int g14(int *);
int g14(int []);
int h14(int [3]);
int h14(int [4]);
int k14(void (*)(void));
int k14(void (void));

void f15(void);
_Noreturn void f15(void);
inline void g15(void);
void g15(void) {}
static inline int h15(void);
int h15(void) { return 0; }

int a17;
int a17;

_Thread_local int a19;
int a19;
int b19;
_Thread_local int b19;

unknown_t u1;
int u1;

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== {{$}}
// CHECK-NEXT: {{.*}}.c:9:6: error: redefinition of 'a' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:8:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:11:5: error: conflicting types for 'f'
// CHECK-NEXT: {{.*}}.c:10:5: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:13:6: error: conflicting types for 'g'
// CHECK-NEXT: {{.*}}.c:12:5: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:15:19: error: redeclaration of 'p' with a different type: 'const int *' vs 'int *'
// CHECK-NEXT: {{.*}}.c:14:13: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:18:5: error: redefinition of 'f2' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:17:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:20:5: error: redefinition of 'x' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:19:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:5: error: redefinition of 'T' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:21:13: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:24:13: error: redefinition of 'y' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:23:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:27:12: error: static declaration of 'a3' follows non-static declaration
// CHECK-NEXT: {{.*}}.c:26:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:29:12: error: static declaration of 'b3' follows non-static declaration
// CHECK-NEXT: {{.*}}.c:28:12: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:33:5: error: non-static declaration of 'd3' follows static declaration
// CHECK-NEXT: {{.*}}.c:32:12: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:35:13: error: static declaration of 'f3' follows non-static declaration
// CHECK-NEXT: {{.*}}.c:34:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:41:12: error: static declaration of 'f4' follows non-static declaration
// CHECK-NEXT: {{.*}}.c:40:5: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:46:5: error: redefinition of 'f5'
// CHECK-NEXT: {{.*}}.c:45:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:51:14: error: typedef redefinition with different types ('long' vs 'int')
// CHECK-NEXT: {{.*}}.c:50:13: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:53:13: error: typedef redefinition with different types ('int' vs 'const int')
// CHECK-NEXT: {{.*}}.c:52:19: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:27: error: typedef redefinition with different types ('typeof(int *)' (aka 'int *') vs 'int')
// CHECK-NEXT: {{.*}}.c:54:13: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:57:13: error: typedef redefinition with different types ('int' vs 'typeof(int *)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:56:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:59:14: error: typedef redefinition with different types ('long' vs 'const typeof(int)' (aka 'const int'))
// CHECK-NEXT: {{.*}}.c:58:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:61:14: error: typedef redefinition with different types ('void (int *const)' vs 'void (int)')
// CHECK-NEXT: {{.*}}.c:60:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:65:14: error: typedef redefinition with different types ('void (int *const)' vs 'void (int)')
// CHECK-NEXT: {{.*}}.c:64:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:72:5: error: redefinition of 'b11' with a different type: 'int[4]' vs 'int[3]'
// CHECK-NEXT: {{.*}}.c:71:12: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:78:15: error: array has incomplete element type 'int[]'
// CHECK-NEXT: {{.*}}.c:80:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration
// CHECK-NEXT: {{.*}}.c:81:5: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:83:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration
// CHECK-NEXT: {{.*}}.c:82:5: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:84:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration
// CHECK-NEXT: {{.*}}.c:85:5: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:85:5: error: conflicting types for 'h12'
// CHECK-NEXT: {{.*}}.c:84:5: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:87:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration
// CHECK-NEXT: {{.*}}.c:86:5: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:87:5: error: conflicting types for 'k12'
// CHECK-NEXT: {{.*}}.c:86:5: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:88:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration
// CHECK-NEXT: {{.*}}.c:89:5: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:89:5: error: conflicting types for 'm12'
// CHECK-NEXT: {{.*}}.c:88:5: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:90:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration
// CHECK-NEXT: {{.*}}.c:91:5: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:91:5: error: conflicting types for 'n12'
// CHECK-NEXT: {{.*}}.c:90:5: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:115:5: error: non-thread-local declaration of 'a19' follows thread-local declaration
// CHECK-NEXT: {{.*}}.c:114:19: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:117:19: error: thread-local declaration of 'b19' follows non-thread-local declaration
// CHECK-NEXT: {{.*}}.c:116:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:119:1: error: unknown type name 'unknown_t'
// CHECK-NEXT: {{^}}== -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:9:6: error: redefinition of 'a' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:8:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:11:5: error: conflicting types for 'f'
// CHECK-NEXT: {{.*}}.c:10:5: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:13:6: error: conflicting types for 'g'
// CHECK-NEXT: {{.*}}.c:12:5: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:15:19: error: redeclaration of 'p' with a different type: 'const int *' vs 'int *'
// CHECK-NEXT: {{.*}}.c:14:13: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:18:5: error: redefinition of 'f2' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:17:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:20:5: error: redefinition of 'x' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:19:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:5: error: redefinition of 'T' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:21:13: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:24:13: error: redefinition of 'y' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:23:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:27:12: error: static declaration of 'a3' follows non-static declaration
// CHECK-NEXT: {{.*}}.c:26:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:29:12: error: static declaration of 'b3' follows non-static declaration
// CHECK-NEXT: {{.*}}.c:28:12: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:33:5: error: non-static declaration of 'd3' follows static declaration
// CHECK-NEXT: {{.*}}.c:32:12: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:35:13: error: static declaration of 'f3' follows non-static declaration
// CHECK-NEXT: {{.*}}.c:34:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:41:12: error: static declaration of 'f4' follows non-static declaration
// CHECK-NEXT: {{.*}}.c:40:5: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:46:5: error: redefinition of 'f5'
// CHECK-NEXT: {{.*}}.c:45:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:51:14: error: typedef redefinition with different types ('long' vs 'int')
// CHECK-NEXT: {{.*}}.c:50:13: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:53:13: error: typedef redefinition with different types ('int' vs 'const int')
// CHECK-NEXT: {{.*}}.c:52:19: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:27: error: typedef redefinition with different types ('typeof(int *)' (aka 'int *') vs 'int')
// CHECK-NEXT: {{.*}}.c:54:13: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:57:13: error: typedef redefinition with different types ('int' vs 'typeof(int *)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:56:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:59:14: error: typedef redefinition with different types ('long' vs 'const typeof(int)' (aka 'const int'))
// CHECK-NEXT: {{.*}}.c:58:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:61:14: error: typedef redefinition with different types ('void (int *const)' vs 'void (int)')
// CHECK-NEXT: {{.*}}.c:60:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:65:14: error: typedef redefinition with different types ('void (int *const)' vs 'void (int)')
// CHECK-NEXT: {{.*}}.c:64:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:72:5: error: redefinition of 'b11' with a different type: 'int[4]' vs 'int[3]'
// CHECK-NEXT: {{.*}}.c:71:12: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:78:15: error: array has incomplete element type 'int[]'
// CHECK-NEXT: {{.*}}.c:80:8: warning: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:80:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration
// CHECK-NEXT: {{.*}}.c:81:5: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:83:8: warning: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:83:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration
// CHECK-NEXT: {{.*}}.c:82:5: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:84:8: warning: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:84:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration
// CHECK-NEXT: {{.*}}.c:85:5: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:85:5: error: conflicting types for 'h12'
// CHECK-NEXT: {{.*}}.c:84:5: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:87:8: warning: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:87:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration
// CHECK-NEXT: {{.*}}.c:86:5: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:87:5: error: conflicting types for 'k12'
// CHECK-NEXT: {{.*}}.c:86:5: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:88:8: warning: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:88:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration
// CHECK-NEXT: {{.*}}.c:89:5: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:89:5: error: conflicting types for 'm12'
// CHECK-NEXT: {{.*}}.c:88:5: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:90:8: warning: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:90:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration
// CHECK-NEXT: {{.*}}.c:91:5: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:91:5: error: conflicting types for 'n12'
// CHECK-NEXT: {{.*}}.c:90:5: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:115:5: error: non-thread-local declaration of 'a19' follows thread-local declaration
// CHECK-NEXT: {{.*}}.c:114:19: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:117:19: error: thread-local declaration of 'b19' follows non-thread-local declaration
// CHECK-NEXT: {{.*}}.c:116:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:119:1: error: unknown type name 'unknown_t'
// CHECK-NEXT: {{^}}== -pedantic-errors{{$}}
// CHECK-NEXT: {{.*}}.c:9:6: error: redefinition of 'a' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:8:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:11:5: error: conflicting types for 'f'
// CHECK-NEXT: {{.*}}.c:10:5: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:13:6: error: conflicting types for 'g'
// CHECK-NEXT: {{.*}}.c:12:5: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:15:19: error: redeclaration of 'p' with a different type: 'const int *' vs 'int *'
// CHECK-NEXT: {{.*}}.c:14:13: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:18:5: error: redefinition of 'f2' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:17:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:20:5: error: redefinition of 'x' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:19:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:5: error: redefinition of 'T' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:21:13: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:24:13: error: redefinition of 'y' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:23:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:27:12: error: static declaration of 'a3' follows non-static declaration
// CHECK-NEXT: {{.*}}.c:26:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:29:12: error: static declaration of 'b3' follows non-static declaration
// CHECK-NEXT: {{.*}}.c:28:12: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:33:5: error: non-static declaration of 'd3' follows static declaration
// CHECK-NEXT: {{.*}}.c:32:12: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:35:13: error: static declaration of 'f3' follows non-static declaration
// CHECK-NEXT: {{.*}}.c:34:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:41:12: error: static declaration of 'f4' follows non-static declaration
// CHECK-NEXT: {{.*}}.c:40:5: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:46:5: error: redefinition of 'f5'
// CHECK-NEXT: {{.*}}.c:45:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:51:14: error: typedef redefinition with different types ('long' vs 'int')
// CHECK-NEXT: {{.*}}.c:50:13: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:53:13: error: typedef redefinition with different types ('int' vs 'const int')
// CHECK-NEXT: {{.*}}.c:52:19: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:27: error: typedef redefinition with different types ('typeof(int *)' (aka 'int *') vs 'int')
// CHECK-NEXT: {{.*}}.c:54:13: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:57:13: error: typedef redefinition with different types ('int' vs 'typeof(int *)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:56:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:59:14: error: typedef redefinition with different types ('long' vs 'const typeof(int)' (aka 'const int'))
// CHECK-NEXT: {{.*}}.c:58:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:61:14: error: typedef redefinition with different types ('void (int *const)' vs 'void (int)')
// CHECK-NEXT: {{.*}}.c:60:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:65:14: error: typedef redefinition with different types ('void (int *const)' vs 'void (int)')
// CHECK-NEXT: {{.*}}.c:64:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:72:5: error: redefinition of 'b11' with a different type: 'int[4]' vs 'int[3]'
// CHECK-NEXT: {{.*}}.c:71:12: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:78:15: error: array has incomplete element type 'int[]'
// CHECK-NEXT: {{.*}}.c:80:8: error: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:80:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration
// CHECK-NEXT: {{.*}}.c:81:5: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:83:8: error: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:83:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration
// CHECK-NEXT: {{.*}}.c:82:5: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:84:8: error: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:84:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration
// CHECK-NEXT: {{.*}}.c:85:5: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:85:5: error: conflicting types for 'h12'
// CHECK-NEXT: {{.*}}.c:84:5: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:87:8: error: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:87:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration
// CHECK-NEXT: {{.*}}.c:86:5: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:87:5: error: conflicting types for 'k12'
// CHECK-NEXT: {{.*}}.c:86:5: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:88:8: error: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:88:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration
// CHECK-NEXT: {{.*}}.c:89:5: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:89:5: error: conflicting types for 'm12'
// CHECK-NEXT: {{.*}}.c:88:5: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:90:8: error: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:90:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration
// CHECK-NEXT: {{.*}}.c:91:5: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:91:5: error: conflicting types for 'n12'
// CHECK-NEXT: {{.*}}.c:90:5: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:115:5: error: non-thread-local declaration of 'a19' follows thread-local declaration
// CHECK-NEXT: {{.*}}.c:114:19: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:117:19: error: thread-local declaration of 'b19' follows non-thread-local declaration
// CHECK-NEXT: {{.*}}.c:116:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:119:1: error: unknown type name 'unknown_t'
// CHECK-NEXT: {{^}}END{{$}}
