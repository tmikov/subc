// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; for t in x86_64-linux-gnu arm64-apple-macos; do for m in "" -pedantic-errors; do r=1; while [ $r -le 66 ]; do o --target=$t $m -DROW=$r; r=$((r+1)); done; done; done; echo END; } | %filecheck %s

// `main` as Clang 18 checks it in C (its CheckMain()): its specifiers, its return type, its
// parameters (a fourth one on the macOS targets), `...`, and an object named `main` with
// external linkage; each row alone, selected by ROW.
// clang-format off
#if ROW == 1
void main(void) {}
#endif
#if ROW == 2
char main(void);
#endif
#if ROW == 3
unsigned main(void);
#endif
#if ROW == 4
int main(int n, int argv) {}
#endif
#if ROW == 5
int main(int n);
#endif
#if ROW == 6
int main(long n, char **v);
#endif
#if ROW == 7
int main(int n, char **v, char **e);
#endif
#if ROW == 8
int main(int n, char **v, int e);
#endif
#if ROW == 9
int main(int n, char **v, char **e, int x);
#endif
#if ROW == 10
int main(int n, char *v[]);
#endif
#if ROW == 11
int main(int n, const char **v);
#endif
#if ROW == 12
int main(const int n, char ** const v);
#endif
#if ROW == 13
int main();
#endif
#if ROW == 14
static int main(void);
#endif
#if ROW == 15
inline int main(void);
#endif
#if ROW == 16
_Noreturn int main(void);
#endif
#if ROW == 17
int main(int, ...);
#endif
#if ROW == 18
int main(...);
#endif
#if ROW == 19
int main;
#endif
#if ROW == 20
extern int main;
#endif
#if ROW == 21
static int main;
#endif
#if ROW == 22
float main;
#endif
#if ROW == 23
typedef int main;
#endif
#if ROW == 24
enum E {A}; enum E main(void);
#endif
#if ROW == 25
typedef int I; I main(void);
#endif
#if ROW == 26
const int main(void);
#endif
#if ROW == 27
int main(char n, char **v);
#endif
#if ROW == 28
int main(int n, char * restrict *v);
#endif
#if ROW == 29
int main(int n, char ** v, char *** e);
#endif
#if ROW == 30
int (*main)(void);
#endif
#if ROW == 31
void *main(void);
#endif
#if ROW == 32
int main(_Bool);
#endif
#if ROW == 33
int main; int main;
#endif
#if ROW == 34
int main; float main;
#endif
#if ROW == 35
static int main; int main;
#endif
#if ROW == 36
int main(void); int main;
#endif
#if ROW == 37
int main; int main(void);
#endif
#if ROW == 38
int x, main;
#endif
#if ROW == 39
register int main;
#endif
#if ROW == 40
int main[];
#endif
#if ROW == 41
void main;
#endif
#if ROW == 42
int main __attribute__((foo));
#endif
#if ROW == 43
void main(void); void main(void);
#endif
#if ROW == 44
void main(void); int main(void);
#endif
#if ROW == 45
int main(void); void main(void);
#endif
#if ROW == 46
long unsigned int main(void);
#endif
#if ROW == 47
const long main(void);
#endif
#if ROW == 48
static unsigned main(void);
#endif
#if ROW == 49
typedef int I; const I main(void);
#endif
#if ROW == 50
int main(int n, char **v, char **e, char **a);
#endif
#if ROW == 51
int main(int n, char **v, char **e, int a);
#endif
#if ROW == 52
int main(int n, char **v, char **e, char **a, int b);
#endif
#if ROW == 53
int main(long, char**, char**, char**, char**);
#endif
#if ROW == 54
int main(int n, char const * const *v);
#endif
#if ROW == 55
int main(int n, volatile char **v);
#endif
#if ROW == 56
int main(int n, signed char **v);
#endif
#if ROW == 57
int main(const long n, int v);
#endif
#if ROW == 58
void main(long n);
#endif
#if ROW == 59
register void main(void);
#endif
#if ROW == 60
static inline void main(int);
#endif
#if ROW == 61
__typeof__(int) main(void);
#endif
#if ROW == 62
int main(int n, char v[][2]);
#endif
#if ROW == 63
int main(int n, char *v[2]);
#endif
#if ROW == 64
int main(int n, char ** volatile v);
#endif
#if ROW == 65
int main(int n, const char * volatile *v);
#endif
#if ROW == 66
int main(int n, char * const * const v);
#endif

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=1{{$}}
// CHECK-NEXT: {{.*}}.c:8:1: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=2{{$}}
// CHECK-NEXT: {{.*}}.c:11:1: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=3{{$}}
// CHECK-NEXT: {{.*}}.c:14:1: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=4{{$}}
// CHECK-NEXT: {{.*}}.c:17:5: error: second parameter of 'main' (argument array) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=5{{$}}
// CHECK-NEXT: {{.*}}.c:20:5: warning: only one parameter on 'main' declaration
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=6{{$}}
// CHECK-NEXT: {{.*}}.c:23:5: error: first parameter of 'main' (argument count) must be of type 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=7{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=8{{$}}
// CHECK-NEXT: {{.*}}.c:29:5: error: third parameter of 'main' (environment) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=9{{$}}
// CHECK-NEXT: {{.*}}.c:32:5: error: too many parameters (4) for 'main': must be 0, 2, or 3
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=10{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=11{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=12{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=13{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=14{{$}}
// CHECK-NEXT: {{.*}}.c:47:1: warning: 'main' should not be declared static
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=15{{$}}
// CHECK-NEXT: {{.*}}.c:50:1: error: 'main' is not allowed to be declared inline
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=16{{$}}
// CHECK-NEXT: {{.*}}.c:53:1: warning: 'main' is not allowed to be declared _Noreturn
// CHECK-NEXT: {{.*}}.c:53:1: note: remove '_Noreturn'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=17{{$}}
// CHECK-NEXT: {{.*}}.c:56:5: warning: 'main' is not allowed to be declared variadic
// CHECK-NEXT: {{.*}}.c:56:5: warning: only one parameter on 'main' declaration
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=18{{$}}
// CHECK-NEXT: {{.*}}.c:59:10: error: ISO C requires a named parameter before '...'
// CHECK-NEXT: {{.*}}.c:59:5: warning: 'main' is not allowed to be declared variadic
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=19{{$}}
// CHECK-NEXT: {{.*}}.c:62:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=20{{$}}
// CHECK-NEXT: {{.*}}.c:65:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=21{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=22{{$}}
// CHECK-NEXT: {{.*}}.c:71:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=23{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=24{{$}}
// CHECK-NEXT: {{.*}}.c:77:13: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=25{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=26{{$}}
// CHECK-NEXT: {{.*}}.c:83:7: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=27{{$}}
// CHECK-NEXT: {{.*}}.c:86:5: error: first parameter of 'main' (argument count) must be of type 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=28{{$}}
// CHECK-NEXT: {{.*}}.c:89:5: error: second parameter of 'main' (argument array) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=29{{$}}
// CHECK-NEXT: {{.*}}.c:92:5: error: third parameter of 'main' (environment) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=30{{$}}
// CHECK-NEXT: {{.*}}.c:95:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=31{{$}}
// CHECK-NEXT: {{.*}}.c:98:1: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=32{{$}}
// CHECK-NEXT: {{.*}}.c:101:5: error: first parameter of 'main' (argument count) must be of type 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=33{{$}}
// CHECK-NEXT: {{.*}}.c:104:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{.*}}.c:104:11: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=34{{$}}
// CHECK-NEXT: {{.*}}.c:107:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{.*}}.c:107:17: error: redefinition of 'main' with a different type: 'float' vs 'int'
// CHECK-NEXT: {{.*}}.c:107:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:107:11: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=35{{$}}
// CHECK-NEXT: {{.*}}.c:110:22: error: non-static declaration of 'main' follows static declaration
// CHECK-NEXT: {{.*}}.c:110:12: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:110:18: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=36{{$}}
// CHECK-NEXT: {{.*}}.c:113:21: error: redefinition of 'main' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:113:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:113:17: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=37{{$}}
// CHECK-NEXT: {{.*}}.c:116:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{.*}}.c:116:15: error: redefinition of 'main' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:116:5: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=38{{$}}
// CHECK-NEXT: {{.*}}.c:119:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=39{{$}}
// CHECK-NEXT: {{.*}}.c:122:14: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:122:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=40{{$}}
// CHECK-NEXT: {{.*}}.c:125:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{.*}}.c:125:5: warning: tentative array definition assumed to have one element
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=41{{$}}
// CHECK-NEXT: {{.*}}.c:128:6: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:128:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=42{{$}}
// CHECK-NEXT: {{.*}}.c:131:25: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:131:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=43{{$}}
// CHECK-NEXT: {{.*}}.c:134:1: error: 'main' must return 'int'
// CHECK-NEXT: {{.*}}.c:134:18: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=44{{$}}
// CHECK-NEXT: {{.*}}.c:137:1: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=45{{$}}
// CHECK-NEXT: {{.*}}.c:140:17: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=46{{$}}
// CHECK-NEXT: {{.*}}.c:143:1: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=47{{$}}
// CHECK-NEXT: {{.*}}.c:146:7: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=48{{$}}
// CHECK-NEXT: {{.*}}.c:149:1: warning: 'main' should not be declared static
// CHECK-NEXT: {{.*}}.c:149:8: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=49{{$}}
// CHECK-NEXT: {{.*}}.c:152:22: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=50{{$}}
// CHECK-NEXT: {{.*}}.c:155:5: error: too many parameters (4) for 'main': must be 0, 2, or 3
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=51{{$}}
// CHECK-NEXT: {{.*}}.c:158:5: error: too many parameters (4) for 'main': must be 0, 2, or 3
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=52{{$}}
// CHECK-NEXT: {{.*}}.c:161:5: error: too many parameters (5) for 'main': must be 0, 2, or 3
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=53{{$}}
// CHECK-NEXT: {{.*}}.c:164:5: error: too many parameters (5) for 'main': must be 0, 2, or 3
// CHECK-NEXT: {{.*}}.c:164:5: error: first parameter of 'main' (argument count) must be of type 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=54{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=55{{$}}
// CHECK-NEXT: {{.*}}.c:170:5: error: second parameter of 'main' (argument array) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=56{{$}}
// CHECK-NEXT: {{.*}}.c:173:5: error: second parameter of 'main' (argument array) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=57{{$}}
// CHECK-NEXT: {{.*}}.c:176:5: error: first parameter of 'main' (argument count) must be of type 'int'
// CHECK-NEXT: {{.*}}.c:176:5: error: second parameter of 'main' (argument array) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=58{{$}}
// CHECK-NEXT: {{.*}}.c:179:1: error: 'main' must return 'int'
// CHECK-NEXT: {{.*}}.c:179:6: error: first parameter of 'main' (argument count) must be of type 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=59{{$}}
// CHECK-NEXT: {{.*}}.c:182:1: error: illegal storage class on function
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=60{{$}}
// CHECK-NEXT: {{.*}}.c:185:1: warning: 'main' should not be declared static
// CHECK-NEXT: {{.*}}.c:185:8: error: 'main' is not allowed to be declared inline
// CHECK-NEXT: {{.*}}.c:185:15: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=61{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=62{{$}}
// CHECK-NEXT: {{.*}}.c:191:5: error: second parameter of 'main' (argument array) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=63{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=64{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=65{{$}}
// CHECK-NEXT: {{.*}}.c:200:5: error: second parameter of 'main' (argument array) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=66{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=1{{$}}
// CHECK-NEXT: {{.*}}.c:8:1: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=2{{$}}
// CHECK-NEXT: {{.*}}.c:11:1: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=3{{$}}
// CHECK-NEXT: {{.*}}.c:14:1: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=4{{$}}
// CHECK-NEXT: {{.*}}.c:17:5: error: second parameter of 'main' (argument array) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=5{{$}}
// CHECK-NEXT: {{.*}}.c:20:5: warning: only one parameter on 'main' declaration
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=6{{$}}
// CHECK-NEXT: {{.*}}.c:23:5: error: first parameter of 'main' (argument count) must be of type 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=7{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=8{{$}}
// CHECK-NEXT: {{.*}}.c:29:5: error: third parameter of 'main' (environment) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=9{{$}}
// CHECK-NEXT: {{.*}}.c:32:5: error: too many parameters (4) for 'main': must be 0, 2, or 3
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=10{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=11{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=12{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=13{{$}}
// CHECK-NEXT: {{.*}}.c:44:9: error: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=14{{$}}
// CHECK-NEXT: {{.*}}.c:47:1: warning: 'main' should not be declared static
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=15{{$}}
// CHECK-NEXT: {{.*}}.c:50:1: error: 'main' is not allowed to be declared inline
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=16{{$}}
// CHECK-NEXT: {{.*}}.c:53:1: error: 'main' is not allowed to be declared _Noreturn
// CHECK-NEXT: {{.*}}.c:53:1: note: remove '_Noreturn'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=17{{$}}
// CHECK-NEXT: {{.*}}.c:56:5: error: 'main' is not allowed to be declared variadic
// CHECK-NEXT: {{.*}}.c:56:5: warning: only one parameter on 'main' declaration
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=18{{$}}
// CHECK-NEXT: {{.*}}.c:59:10: error: ISO C requires a named parameter before '...'
// CHECK-NEXT: {{.*}}.c:59:5: error: 'main' is not allowed to be declared variadic
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=19{{$}}
// CHECK-NEXT: {{.*}}.c:62:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=20{{$}}
// CHECK-NEXT: {{.*}}.c:65:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=21{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=22{{$}}
// CHECK-NEXT: {{.*}}.c:71:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=23{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=24{{$}}
// CHECK-NEXT: {{.*}}.c:77:13: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=25{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=26{{$}}
// CHECK-NEXT: {{.*}}.c:83:7: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=27{{$}}
// CHECK-NEXT: {{.*}}.c:86:5: error: first parameter of 'main' (argument count) must be of type 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=28{{$}}
// CHECK-NEXT: {{.*}}.c:89:5: error: second parameter of 'main' (argument array) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=29{{$}}
// CHECK-NEXT: {{.*}}.c:92:5: error: third parameter of 'main' (environment) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=30{{$}}
// CHECK-NEXT: {{.*}}.c:95:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=31{{$}}
// CHECK-NEXT: {{.*}}.c:98:1: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=32{{$}}
// CHECK-NEXT: {{.*}}.c:101:5: error: first parameter of 'main' (argument count) must be of type 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=33{{$}}
// CHECK-NEXT: {{.*}}.c:104:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{.*}}.c:104:11: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=34{{$}}
// CHECK-NEXT: {{.*}}.c:107:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{.*}}.c:107:17: error: redefinition of 'main' with a different type: 'float' vs 'int'
// CHECK-NEXT: {{.*}}.c:107:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:107:11: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=35{{$}}
// CHECK-NEXT: {{.*}}.c:110:22: error: non-static declaration of 'main' follows static declaration
// CHECK-NEXT: {{.*}}.c:110:12: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:110:18: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=36{{$}}
// CHECK-NEXT: {{.*}}.c:113:21: error: redefinition of 'main' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:113:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:113:17: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=37{{$}}
// CHECK-NEXT: {{.*}}.c:116:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{.*}}.c:116:15: error: redefinition of 'main' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:116:5: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=38{{$}}
// CHECK-NEXT: {{.*}}.c:119:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=39{{$}}
// CHECK-NEXT: {{.*}}.c:122:14: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:122:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=40{{$}}
// CHECK-NEXT: {{.*}}.c:125:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{.*}}.c:125:5: warning: tentative array definition assumed to have one element
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=41{{$}}
// CHECK-NEXT: {{.*}}.c:128:6: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:128:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=42{{$}}
// CHECK-NEXT: {{.*}}.c:131:25: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:131:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=43{{$}}
// CHECK-NEXT: {{.*}}.c:134:1: error: 'main' must return 'int'
// CHECK-NEXT: {{.*}}.c:134:18: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=44{{$}}
// CHECK-NEXT: {{.*}}.c:137:1: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=45{{$}}
// CHECK-NEXT: {{.*}}.c:140:17: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=46{{$}}
// CHECK-NEXT: {{.*}}.c:143:1: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=47{{$}}
// CHECK-NEXT: {{.*}}.c:146:7: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=48{{$}}
// CHECK-NEXT: {{.*}}.c:149:1: warning: 'main' should not be declared static
// CHECK-NEXT: {{.*}}.c:149:8: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=49{{$}}
// CHECK-NEXT: {{.*}}.c:152:22: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=50{{$}}
// CHECK-NEXT: {{.*}}.c:155:5: error: too many parameters (4) for 'main': must be 0, 2, or 3
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=51{{$}}
// CHECK-NEXT: {{.*}}.c:158:5: error: too many parameters (4) for 'main': must be 0, 2, or 3
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=52{{$}}
// CHECK-NEXT: {{.*}}.c:161:5: error: too many parameters (5) for 'main': must be 0, 2, or 3
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=53{{$}}
// CHECK-NEXT: {{.*}}.c:164:5: error: too many parameters (5) for 'main': must be 0, 2, or 3
// CHECK-NEXT: {{.*}}.c:164:5: error: first parameter of 'main' (argument count) must be of type 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=54{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=55{{$}}
// CHECK-NEXT: {{.*}}.c:170:5: error: second parameter of 'main' (argument array) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=56{{$}}
// CHECK-NEXT: {{.*}}.c:173:5: error: second parameter of 'main' (argument array) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=57{{$}}
// CHECK-NEXT: {{.*}}.c:176:5: error: first parameter of 'main' (argument count) must be of type 'int'
// CHECK-NEXT: {{.*}}.c:176:5: error: second parameter of 'main' (argument array) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=58{{$}}
// CHECK-NEXT: {{.*}}.c:179:1: error: 'main' must return 'int'
// CHECK-NEXT: {{.*}}.c:179:6: error: first parameter of 'main' (argument count) must be of type 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=59{{$}}
// CHECK-NEXT: {{.*}}.c:182:1: error: illegal storage class on function
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=60{{$}}
// CHECK-NEXT: {{.*}}.c:185:1: warning: 'main' should not be declared static
// CHECK-NEXT: {{.*}}.c:185:8: error: 'main' is not allowed to be declared inline
// CHECK-NEXT: {{.*}}.c:185:15: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=61{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=62{{$}}
// CHECK-NEXT: {{.*}}.c:191:5: error: second parameter of 'main' (argument array) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=63{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=64{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=65{{$}}
// CHECK-NEXT: {{.*}}.c:200:5: error: second parameter of 'main' (argument array) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors -DROW=66{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=1{{$}}
// CHECK-NEXT: {{.*}}.c:8:1: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=2{{$}}
// CHECK-NEXT: {{.*}}.c:11:1: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=3{{$}}
// CHECK-NEXT: {{.*}}.c:14:1: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=4{{$}}
// CHECK-NEXT: {{.*}}.c:17:5: error: second parameter of 'main' (argument array) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=5{{$}}
// CHECK-NEXT: {{.*}}.c:20:5: warning: only one parameter on 'main' declaration
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=6{{$}}
// CHECK-NEXT: {{.*}}.c:23:5: error: first parameter of 'main' (argument count) must be of type 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=7{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=8{{$}}
// CHECK-NEXT: {{.*}}.c:29:5: error: third parameter of 'main' (environment) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=9{{$}}
// CHECK-NEXT: {{.*}}.c:32:5: error: fourth parameter of 'main' (platform-specific data) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=10{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=11{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=12{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=13{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=14{{$}}
// CHECK-NEXT: {{.*}}.c:47:1: warning: 'main' should not be declared static
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=15{{$}}
// CHECK-NEXT: {{.*}}.c:50:1: error: 'main' is not allowed to be declared inline
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=16{{$}}
// CHECK-NEXT: {{.*}}.c:53:1: warning: 'main' is not allowed to be declared _Noreturn
// CHECK-NEXT: {{.*}}.c:53:1: note: remove '_Noreturn'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=17{{$}}
// CHECK-NEXT: {{.*}}.c:56:5: warning: 'main' is not allowed to be declared variadic
// CHECK-NEXT: {{.*}}.c:56:5: warning: only one parameter on 'main' declaration
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=18{{$}}
// CHECK-NEXT: {{.*}}.c:59:10: error: ISO C requires a named parameter before '...'
// CHECK-NEXT: {{.*}}.c:59:5: warning: 'main' is not allowed to be declared variadic
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=19{{$}}
// CHECK-NEXT: {{.*}}.c:62:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=20{{$}}
// CHECK-NEXT: {{.*}}.c:65:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=21{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=22{{$}}
// CHECK-NEXT: {{.*}}.c:71:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=23{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=24{{$}}
// CHECK-NEXT: {{.*}}.c:77:13: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=25{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=26{{$}}
// CHECK-NEXT: {{.*}}.c:83:7: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=27{{$}}
// CHECK-NEXT: {{.*}}.c:86:5: error: first parameter of 'main' (argument count) must be of type 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=28{{$}}
// CHECK-NEXT: {{.*}}.c:89:5: error: second parameter of 'main' (argument array) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=29{{$}}
// CHECK-NEXT: {{.*}}.c:92:5: error: third parameter of 'main' (environment) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=30{{$}}
// CHECK-NEXT: {{.*}}.c:95:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=31{{$}}
// CHECK-NEXT: {{.*}}.c:98:1: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=32{{$}}
// CHECK-NEXT: {{.*}}.c:101:5: error: first parameter of 'main' (argument count) must be of type 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=33{{$}}
// CHECK-NEXT: {{.*}}.c:104:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{.*}}.c:104:11: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=34{{$}}
// CHECK-NEXT: {{.*}}.c:107:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{.*}}.c:107:17: error: redefinition of 'main' with a different type: 'float' vs 'int'
// CHECK-NEXT: {{.*}}.c:107:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:107:11: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=35{{$}}
// CHECK-NEXT: {{.*}}.c:110:22: error: non-static declaration of 'main' follows static declaration
// CHECK-NEXT: {{.*}}.c:110:12: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:110:18: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=36{{$}}
// CHECK-NEXT: {{.*}}.c:113:21: error: redefinition of 'main' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:113:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:113:17: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=37{{$}}
// CHECK-NEXT: {{.*}}.c:116:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{.*}}.c:116:15: error: redefinition of 'main' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:116:5: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=38{{$}}
// CHECK-NEXT: {{.*}}.c:119:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=39{{$}}
// CHECK-NEXT: {{.*}}.c:122:14: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:122:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=40{{$}}
// CHECK-NEXT: {{.*}}.c:125:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{.*}}.c:125:5: warning: tentative array definition assumed to have one element
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=41{{$}}
// CHECK-NEXT: {{.*}}.c:128:6: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:128:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=42{{$}}
// CHECK-NEXT: {{.*}}.c:131:25: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:131:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=43{{$}}
// CHECK-NEXT: {{.*}}.c:134:1: error: 'main' must return 'int'
// CHECK-NEXT: {{.*}}.c:134:18: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=44{{$}}
// CHECK-NEXT: {{.*}}.c:137:1: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=45{{$}}
// CHECK-NEXT: {{.*}}.c:140:17: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=46{{$}}
// CHECK-NEXT: {{.*}}.c:143:1: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=47{{$}}
// CHECK-NEXT: {{.*}}.c:146:7: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=48{{$}}
// CHECK-NEXT: {{.*}}.c:149:1: warning: 'main' should not be declared static
// CHECK-NEXT: {{.*}}.c:149:8: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=49{{$}}
// CHECK-NEXT: {{.*}}.c:152:22: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=50{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=51{{$}}
// CHECK-NEXT: {{.*}}.c:158:5: error: fourth parameter of 'main' (platform-specific data) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=52{{$}}
// CHECK-NEXT: {{.*}}.c:161:5: error: too many parameters (5) for 'main': must be 0, 2, or 3
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=53{{$}}
// CHECK-NEXT: {{.*}}.c:164:5: error: too many parameters (5) for 'main': must be 0, 2, or 3
// CHECK-NEXT: {{.*}}.c:164:5: error: first parameter of 'main' (argument count) must be of type 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=54{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=55{{$}}
// CHECK-NEXT: {{.*}}.c:170:5: error: second parameter of 'main' (argument array) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=56{{$}}
// CHECK-NEXT: {{.*}}.c:173:5: error: second parameter of 'main' (argument array) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=57{{$}}
// CHECK-NEXT: {{.*}}.c:176:5: error: first parameter of 'main' (argument count) must be of type 'int'
// CHECK-NEXT: {{.*}}.c:176:5: error: second parameter of 'main' (argument array) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=58{{$}}
// CHECK-NEXT: {{.*}}.c:179:1: error: 'main' must return 'int'
// CHECK-NEXT: {{.*}}.c:179:6: error: first parameter of 'main' (argument count) must be of type 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=59{{$}}
// CHECK-NEXT: {{.*}}.c:182:1: error: illegal storage class on function
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=60{{$}}
// CHECK-NEXT: {{.*}}.c:185:1: warning: 'main' should not be declared static
// CHECK-NEXT: {{.*}}.c:185:8: error: 'main' is not allowed to be declared inline
// CHECK-NEXT: {{.*}}.c:185:15: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=61{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=62{{$}}
// CHECK-NEXT: {{.*}}.c:191:5: error: second parameter of 'main' (argument array) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=63{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=64{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=65{{$}}
// CHECK-NEXT: {{.*}}.c:200:5: error: second parameter of 'main' (argument array) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=66{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=1{{$}}
// CHECK-NEXT: {{.*}}.c:8:1: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=2{{$}}
// CHECK-NEXT: {{.*}}.c:11:1: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=3{{$}}
// CHECK-NEXT: {{.*}}.c:14:1: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=4{{$}}
// CHECK-NEXT: {{.*}}.c:17:5: error: second parameter of 'main' (argument array) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=5{{$}}
// CHECK-NEXT: {{.*}}.c:20:5: warning: only one parameter on 'main' declaration
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=6{{$}}
// CHECK-NEXT: {{.*}}.c:23:5: error: first parameter of 'main' (argument count) must be of type 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=7{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=8{{$}}
// CHECK-NEXT: {{.*}}.c:29:5: error: third parameter of 'main' (environment) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=9{{$}}
// CHECK-NEXT: {{.*}}.c:32:5: error: fourth parameter of 'main' (platform-specific data) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=10{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=11{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=12{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=13{{$}}
// CHECK-NEXT: {{.*}}.c:44:9: error: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=14{{$}}
// CHECK-NEXT: {{.*}}.c:47:1: warning: 'main' should not be declared static
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=15{{$}}
// CHECK-NEXT: {{.*}}.c:50:1: error: 'main' is not allowed to be declared inline
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=16{{$}}
// CHECK-NEXT: {{.*}}.c:53:1: error: 'main' is not allowed to be declared _Noreturn
// CHECK-NEXT: {{.*}}.c:53:1: note: remove '_Noreturn'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=17{{$}}
// CHECK-NEXT: {{.*}}.c:56:5: error: 'main' is not allowed to be declared variadic
// CHECK-NEXT: {{.*}}.c:56:5: warning: only one parameter on 'main' declaration
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=18{{$}}
// CHECK-NEXT: {{.*}}.c:59:10: error: ISO C requires a named parameter before '...'
// CHECK-NEXT: {{.*}}.c:59:5: error: 'main' is not allowed to be declared variadic
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=19{{$}}
// CHECK-NEXT: {{.*}}.c:62:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=20{{$}}
// CHECK-NEXT: {{.*}}.c:65:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=21{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=22{{$}}
// CHECK-NEXT: {{.*}}.c:71:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=23{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=24{{$}}
// CHECK-NEXT: {{.*}}.c:77:13: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=25{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=26{{$}}
// CHECK-NEXT: {{.*}}.c:83:7: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=27{{$}}
// CHECK-NEXT: {{.*}}.c:86:5: error: first parameter of 'main' (argument count) must be of type 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=28{{$}}
// CHECK-NEXT: {{.*}}.c:89:5: error: second parameter of 'main' (argument array) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=29{{$}}
// CHECK-NEXT: {{.*}}.c:92:5: error: third parameter of 'main' (environment) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=30{{$}}
// CHECK-NEXT: {{.*}}.c:95:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=31{{$}}
// CHECK-NEXT: {{.*}}.c:98:1: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=32{{$}}
// CHECK-NEXT: {{.*}}.c:101:5: error: first parameter of 'main' (argument count) must be of type 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=33{{$}}
// CHECK-NEXT: {{.*}}.c:104:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{.*}}.c:104:11: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=34{{$}}
// CHECK-NEXT: {{.*}}.c:107:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{.*}}.c:107:17: error: redefinition of 'main' with a different type: 'float' vs 'int'
// CHECK-NEXT: {{.*}}.c:107:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:107:11: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=35{{$}}
// CHECK-NEXT: {{.*}}.c:110:22: error: non-static declaration of 'main' follows static declaration
// CHECK-NEXT: {{.*}}.c:110:12: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:110:18: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=36{{$}}
// CHECK-NEXT: {{.*}}.c:113:21: error: redefinition of 'main' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:113:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:113:17: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=37{{$}}
// CHECK-NEXT: {{.*}}.c:116:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{.*}}.c:116:15: error: redefinition of 'main' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:116:5: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=38{{$}}
// CHECK-NEXT: {{.*}}.c:119:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=39{{$}}
// CHECK-NEXT: {{.*}}.c:122:14: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:122:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=40{{$}}
// CHECK-NEXT: {{.*}}.c:125:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{.*}}.c:125:5: warning: tentative array definition assumed to have one element
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=41{{$}}
// CHECK-NEXT: {{.*}}.c:128:6: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:128:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=42{{$}}
// CHECK-NEXT: {{.*}}.c:131:25: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:131:1: warning: variable named 'main' with external linkage has undefined behavior
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=43{{$}}
// CHECK-NEXT: {{.*}}.c:134:1: error: 'main' must return 'int'
// CHECK-NEXT: {{.*}}.c:134:18: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=44{{$}}
// CHECK-NEXT: {{.*}}.c:137:1: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=45{{$}}
// CHECK-NEXT: {{.*}}.c:140:17: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=46{{$}}
// CHECK-NEXT: {{.*}}.c:143:1: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=47{{$}}
// CHECK-NEXT: {{.*}}.c:146:7: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=48{{$}}
// CHECK-NEXT: {{.*}}.c:149:1: warning: 'main' should not be declared static
// CHECK-NEXT: {{.*}}.c:149:8: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=49{{$}}
// CHECK-NEXT: {{.*}}.c:152:22: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=50{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=51{{$}}
// CHECK-NEXT: {{.*}}.c:158:5: error: fourth parameter of 'main' (platform-specific data) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=52{{$}}
// CHECK-NEXT: {{.*}}.c:161:5: error: too many parameters (5) for 'main': must be 0, 2, or 3
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=53{{$}}
// CHECK-NEXT: {{.*}}.c:164:5: error: too many parameters (5) for 'main': must be 0, 2, or 3
// CHECK-NEXT: {{.*}}.c:164:5: error: first parameter of 'main' (argument count) must be of type 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=54{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=55{{$}}
// CHECK-NEXT: {{.*}}.c:170:5: error: second parameter of 'main' (argument array) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=56{{$}}
// CHECK-NEXT: {{.*}}.c:173:5: error: second parameter of 'main' (argument array) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=57{{$}}
// CHECK-NEXT: {{.*}}.c:176:5: error: first parameter of 'main' (argument count) must be of type 'int'
// CHECK-NEXT: {{.*}}.c:176:5: error: second parameter of 'main' (argument array) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=58{{$}}
// CHECK-NEXT: {{.*}}.c:179:1: error: 'main' must return 'int'
// CHECK-NEXT: {{.*}}.c:179:6: error: first parameter of 'main' (argument count) must be of type 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=59{{$}}
// CHECK-NEXT: {{.*}}.c:182:1: error: illegal storage class on function
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=60{{$}}
// CHECK-NEXT: {{.*}}.c:185:1: warning: 'main' should not be declared static
// CHECK-NEXT: {{.*}}.c:185:8: error: 'main' is not allowed to be declared inline
// CHECK-NEXT: {{.*}}.c:185:15: error: 'main' must return 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=61{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=62{{$}}
// CHECK-NEXT: {{.*}}.c:191:5: error: second parameter of 'main' (argument array) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=63{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=64{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=65{{$}}
// CHECK-NEXT: {{.*}}.c:200:5: error: second parameter of 'main' (argument array) must be of type 'char **'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors -DROW=66{{$}}
// CHECK-NEXT: {{^}}END{{$}}
