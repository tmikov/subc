// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o; o -pedantic; o -pedantic-errors; echo END; } | %filecheck %s

// The constraints on declaration specifiers at file scope, with Clang's texts, carets and
// recovery: conflicting and duplicate specifiers, storage classes on each kind of declaration,
// `inline` and `_Noreturn` on what is not a function, `_Alignas` where it cannot be, `restrict`
// on what is not a pointer to an object, qualifiers on a function type, implicit int, unknown
// type names. Each line checks that the declaration is still made as Clang makes it, through a
// redeclaration or a _Static_assert where it matters.
// clang-format off
int int a1;
long long long a2;
short long a3;
long short a4;
signed unsigned a5;
unsigned signed a6;
unsigned float a7;
signed double a8;
unsigned _Bool a9;
signed void *a10;
char double a11;
float int a12;
long double long a13;
long float a14;
_Complex int a15;
_Complex a16;
_Complex unsigned char a17;
_Complex long double a18;
_Imaginary double a19;
signed signed int a20;
unsigned unsigned a21;
short short a22;
extern short a3; extern long a4; extern int a5; extern unsigned a6; extern float a7;
extern char a11; extern float a12; extern long long a13; extern long a14;

typedef int T;
unsigned T b1;
T T b2;
T int b3;

x;
const x2;
f();
static y;
register;
void g(const p);

foo c1;
foo *c2;
void g2(foo a, bar b);
foo bar1 baz;
unsigned foo c3;

typedef const int CI;
const const int d1;
volatile volatile int d2;
const CI d3;
int * restrict restrict d4;

static extern int e1;
extern static int e2;
static static int e3;
typedef static int E4;
static typedef int E5;
register auto int e6;
extern int e1;
static int e2;
int E5;

auto int h1;
register int h2;
register int h3(void);
auto int (*h4)(void);
inline auto int h5;
_Noreturn inline register int h6;
inline register int h7(void);
int h1;

typedef extern int T1;
typedef _Thread_local int T2;
typedef inline int T3;
typedef _Noreturn int T4;
_Noreturn inline typedef int T5;
typedef int F(void);
inline F h8;
typedef long T1;

inline int i1;
_Noreturn int i2;
void i3(inline int p);
void i4(_Noreturn int p);
void i5(inline _Thread_local int p);
void i6(static inline int p);
void i7(_Thread_local static int p);
void i8(static int a);
void i9(extern int a);
void i10(register int a);
void i11(auto int a);
void i12(typedef int a);
long i1;

inline inline void j1(void);
_Noreturn _Noreturn void j2(void);
inline int main(void) { return 0; }
_Noreturn int main(void);
static int main(void);

_Thread_local int k1;
static _Thread_local int k2;
extern _Thread_local int k3;
_Thread_local static int k4;
register _Thread_local int k5;
auto _Thread_local int k6;
_Thread_local void k7(void);
static _Thread_local int k8(void);
_Thread_local register int k9(void);
void k10(_Thread_local int p);
_Thread_local _Thread_local int k11;
_Thread_local typedef int k12;

typedef _Alignas(8) int A1;
typedef _Alignas(8) _Alignas(4) int A2;
_Alignas(8) void l1(void);
void l2(_Alignas(8) int p);
void l3(_Alignas(8) _Alignas(4) int p);
void l4(register _Alignas(4) int p);
_Alignas(8) register int l5;
_Alignas(8) auto int l6;
inline _Alignas(8) int l7;
inline _Alignas(8) typedef int A3;
_Alignas(8) _Noreturn typedef int A4;
register _Alignas(8) inline int l8(void);
_Alignas(8) static int l9;
static int l9;

_Alignas(16) extern int m1;
_Alignas(8) extern int m1;
extern int m2;
_Alignas(16) int m2;
_Alignas(16) extern int m3; int m3;
_Alignas(16) extern int m4; extern int m4;
_Alignas(16) extern int m5; _Alignas(16) int m5;
_Alignas(8) extern int m6; _Alignas(16) extern int m6; _Alignas(8) extern int m6;
_Alignas(16) extern int m7; _Alignas(8) extern long m7;
_Alignas(8) extern int m8; extern int m8; _Alignas(4) int m8;
_Alignas(0) extern int m9; _Alignas(4) extern int m9;
_Alignas(8) _Alignas(16) extern int m10; _Alignas(8) extern int m10;
_Alignas(16) static int m11; static int m11;

restrict int n1;
int restrict n2;
typedef int *IP;
restrict IP n3;
void (* restrict n4)(void);
typedef void FV(void);
FV * restrict n5;
int (* restrict n6)[3];
restrict int n7, n8;
void (*restrict n9)(void), (*restrict n10)(void);
restrict FV n11;
typedef void (*FP)(void);
restrict FP n12;
typedef FV *FP2;
FP2 restrict n13;
typedef __typeof__(FV *) FP3;
FP3 restrict n14;

const FV o1;
volatile FV o2;
FV const *o3;
const volatile FV o4;
const FV o5, o6;
const restrict FV o7;

int static q1;
int const volatile q2;
const int static extern q3;

static int;
inline int;
typedef int;
_Thread_local int;
_Alignas(8) int;
const int;
_Noreturn int;
extern int;
register int;
auto;
_Noreturn inline int;
restrict int;
const FV;
foo const;

__extension__ long long r1;
__extension__ int r2();
__extension__ int;

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== {{$}}
// CHECK-NEXT: {{.*}}.c:10:5: error: cannot combine with previous 'int' declaration specifier
// CHECK-NEXT: {{.*}}.c:11:11: error: cannot combine with previous 'long long' declaration specifier
// CHECK-NEXT: {{.*}}.c:12:7: error: cannot combine with previous 'short' declaration specifier
// CHECK-NEXT: {{.*}}.c:13:6: error: cannot combine with previous 'long' declaration specifier
// CHECK-NEXT: {{.*}}.c:14:8: error: cannot combine with previous 'signed' declaration specifier
// CHECK-NEXT: {{.*}}.c:15:10: error: cannot combine with previous 'unsigned' declaration specifier
// CHECK-NEXT: {{.*}}.c:16:1: error: 'float' cannot be signed or unsigned
// CHECK-NEXT: {{.*}}.c:17:1: error: 'double' cannot be signed or unsigned
// CHECK-NEXT: {{.*}}.c:18:1: error: '_Bool' cannot be signed or unsigned
// CHECK-NEXT: {{.*}}.c:19:1: error: 'void' cannot be signed or unsigned
// CHECK-NEXT: {{.*}}.c:20:6: error: cannot combine with previous 'char' declaration specifier
// CHECK-NEXT: {{.*}}.c:21:7: error: cannot combine with previous 'float' declaration specifier
// CHECK-NEXT: {{.*}}.c:22:1: error: 'long long double' is invalid
// CHECK-NEXT: {{.*}}.c:23:1: error: 'long float' is invalid
// CHECK-NEXT: {{.*}}.c:25:1: warning: plain '_Complex' requires a type specifier; assuming '_Complex double'
// CHECK-NEXT: {{.*}}.c:28:1: error: imaginary types are not supported
// CHECK-NEXT: {{.*}}.c:29:8: warning: duplicate 'signed' declaration specifier
// CHECK-NEXT: {{.*}}.c:30:10: warning: duplicate 'unsigned' declaration specifier
// CHECK-NEXT: {{.*}}.c:31:7: warning: duplicate 'short' declaration specifier
// CHECK-NEXT: {{.*}}.c:36:10: error: redefinition of 'T' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:35:13: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:36:11: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:37:3: error: redefinition of 'T' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:35:13: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:37:4: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:38:3: error: cannot combine with previous 'type-name' declaration specifier
// CHECK-NEXT: {{.*}}.c:40:1: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:41:7: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:42:1: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:43:8: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:44:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:45:14: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:47:1: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:48:1: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:49:9: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:49:16: error: unknown type name 'bar'
// CHECK-NEXT: {{.*}}.c:50:1: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:50:9: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:51:13: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:54:7: warning: duplicate 'const' declaration specifier
// CHECK-NEXT: {{.*}}.c:55:10: warning: duplicate 'volatile' declaration specifier
// CHECK-NEXT: {{.*}}.c:57:16: warning: duplicate 'restrict' declaration specifier
// CHECK-NEXT: {{.*}}.c:59:8: error: cannot combine with previous 'static' declaration specifier
// CHECK-NEXT: {{.*}}.c:60:8: error: cannot combine with previous 'extern' declaration specifier
// CHECK-NEXT: {{.*}}.c:61:8: warning: duplicate 'static' declaration specifier
// CHECK-NEXT: {{.*}}.c:62:9: error: cannot combine with previous 'typedef' declaration specifier
// CHECK-NEXT: {{.*}}.c:63:8: error: cannot combine with previous 'static' declaration specifier
// CHECK-NEXT: {{.*}}.c:64:10: error: cannot combine with previous 'register' declaration specifier
// CHECK-NEXT: {{.*}}.c:64:19: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:66:12: error: static declaration of 'e2' follows non-static declaration
// CHECK-NEXT: {{.*}}.c:60:19: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:67:5: error: non-static declaration of 'E5' follows static declaration
// CHECK-NEXT: {{.*}}.c:63:20: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:69:10: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:70:14: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:71:1: error: illegal storage class on function
// CHECK-NEXT: {{.*}}.c:72:12: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:73:17: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:73:1: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:74:1: error: '_Noreturn' can only appear on functions
// CHECK-NEXT: {{.*}}.c:74:31: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:74:11: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:75:8: error: illegal storage class on function
// CHECK-NEXT: {{.*}}.c:78:9: error: cannot combine with previous 'typedef' declaration specifier
// CHECK-NEXT: {{.*}}.c:79:9: error: cannot combine with previous 'typedef' declaration specifier
// CHECK-NEXT: {{.*}}.c:80:9: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:81:9: error: '_Noreturn' can only appear on functions
// CHECK-NEXT: {{.*}}.c:82:1: error: '_Noreturn' can only appear on functions
// CHECK-NEXT: {{.*}}.c:82:11: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:85:14: error: typedef redefinition with different types ('long' vs 'int')
// CHECK-NEXT: {{.*}}.c:78:20: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:87:1: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:88:1: error: '_Noreturn' can only appear on functions
// CHECK-NEXT: {{.*}}.c:89:9: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:90:9: error: '_Noreturn' can only appear on functions
// CHECK-NEXT: {{.*}}.c:91:16: error: '_Thread_local' is only allowed on variable declarations
// CHECK-NEXT: {{.*}}.c:91:9: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:92:9: error: invalid storage class specifier in function declarator
// CHECK-NEXT: {{.*}}.c:92:16: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:93:23: error: invalid storage class specifier in function declarator
// CHECK-NEXT: {{.*}}.c:94:9: error: invalid storage class specifier in function declarator
// CHECK-NEXT: {{.*}}.c:95:9: error: invalid storage class specifier in function declarator
// CHECK-NEXT: {{.*}}.c:97:10: error: invalid storage class specifier in function declarator
// CHECK-NEXT: {{.*}}.c:98:10: error: invalid storage class specifier in function declarator
// CHECK-NEXT: {{.*}}.c:99:6: error: redefinition of 'i1' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:87:12: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:101:8: warning: duplicate 'inline' declaration specifier
// CHECK-NEXT: {{.*}}.c:102:11: warning: duplicate '_Noreturn' declaration specifier
// CHECK-NEXT: {{.*}}.c:103:1: error: 'main' is not allowed to be declared inline
// CHECK-NEXT: {{.*}}.c:104:1: warning: 'main' is not allowed to be declared _Noreturn
// CHECK-NEXT: {{.*}}.c:104:1: note: remove '_Noreturn'
// CHECK-NEXT: {{.*}}.c:105:1: warning: 'main' should not be declared static
// CHECK-NEXT: {{.*}}.c:105:12: error: static declaration of 'main' follows non-static declaration
// CHECK-NEXT: {{.*}}.c:104:15: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:111:10: error: cannot combine with previous 'register' declaration specifier
// CHECK-NEXT: {{.*}}.c:111:28: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:112:6: error: cannot combine with previous 'auto' declaration specifier
// CHECK-NEXT: {{.*}}.c:112:24: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:113:1: error: '_Thread_local' is only allowed on variable declarations
// CHECK-NEXT: {{.*}}.c:114:8: error: '_Thread_local' is only allowed on variable declarations
// CHECK-NEXT: {{.*}}.c:115:15: error: cannot combine with previous '_Thread_local' declaration specifier
// CHECK-NEXT: {{.*}}.c:115:15: error: illegal storage class on function
// CHECK-NEXT: {{.*}}.c:116:10: error: '_Thread_local' is only allowed on variable declarations
// CHECK-NEXT: {{.*}}.c:117:15: warning: duplicate '_Thread_local' declaration specifier
// CHECK-NEXT: {{.*}}.c:118:15: error: cannot combine with previous '_Thread_local' declaration specifier
// CHECK-NEXT: {{.*}}.c:120:9: error: '_Alignas' attribute only applies to variables and fields
// CHECK-NEXT: {{.*}}.c:121:9: error: '_Alignas' attribute only applies to variables and fields
// CHECK-NEXT: {{.*}}.c:121:21: error: '_Alignas' attribute only applies to variables and fields
// CHECK-NEXT: {{.*}}.c:122:1: error: '_Alignas' attribute only applies to variables and fields
// CHECK-NEXT: {{.*}}.c:123:9: error: '_Alignas' attribute cannot be applied to a function parameter
// CHECK-NEXT: {{.*}}.c:124:9: error: '_Alignas' attribute cannot be applied to a function parameter
// CHECK-NEXT: {{.*}}.c:124:21: error: '_Alignas' attribute cannot be applied to a function parameter
// CHECK-NEXT: {{.*}}.c:125:18: error: '_Alignas' attribute cannot be applied to a function parameter
// CHECK-NEXT: {{.*}}.c:126:26: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:126:1: error: '_Alignas' attribute cannot be applied to a variable with 'register' storage class
// CHECK-NEXT: {{.*}}.c:127:22: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:128:1: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:129:1: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:129:8: error: '_Alignas' attribute only applies to variables and fields
// CHECK-NEXT: {{.*}}.c:130:13: error: '_Noreturn' can only appear on functions
// CHECK-NEXT: {{.*}}.c:130:1: error: '_Alignas' attribute only applies to variables and fields
// CHECK-NEXT: {{.*}}.c:131:1: error: illegal storage class on function
// CHECK-NEXT: {{.*}}.c:131:10: error: '_Alignas' attribute only applies to variables and fields
// CHECK-NEXT: {{.*}}.c:133:12: error: '_Alignas' must be specified on definition if it is specified on any declaration
// CHECK-NEXT: {{.*}}.c:132:1: note: declared with '_Alignas' attribute here
// CHECK-NEXT: {{.*}}.c:136:1: error: redeclaration has different alignment requirement (8 vs 16)
// CHECK-NEXT: {{.*}}.c:135:1: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:139:33: error: '_Alignas' must be specified on definition if it is specified on any declaration
// CHECK-NEXT: {{.*}}.c:139:1: note: declared with '_Alignas' attribute here
// CHECK-NEXT: {{.*}}.c:142:28: error: redeclaration has different alignment requirement (16 vs 8)
// CHECK-NEXT: {{.*}}.c:142:1: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:142:56: error: redeclaration has different alignment requirement (8 vs 16)
// CHECK-NEXT: {{.*}}.c:142:28: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:143:29: error: redeclaration has different alignment requirement (8 vs 16)
// CHECK-NEXT: {{.*}}.c:143:1: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:143:53: error: redeclaration of 'm7' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:143:25: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:144:43: error: redeclaration has different alignment requirement (4 vs 8)
// CHECK-NEXT: {{.*}}.c:144:1: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:146:42: error: redeclaration has different alignment requirement (8 vs 16)
// CHECK-NEXT: {{.*}}.c:146:13: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:147:41: error: '_Alignas' must be specified on definition if it is specified on any declaration
// CHECK-NEXT: {{.*}}.c:147:1: note: declared with '_Alignas' attribute here
// CHECK-NEXT: {{.*}}.c:149:1: error: restrict requires a pointer or reference ('int' is invalid)
// CHECK-NEXT: {{.*}}.c:150:5: error: restrict requires a pointer or reference ('int' is invalid)
// CHECK-NEXT: {{.*}}.c:153:7: error: pointer to function type 'void (void)' may not be 'restrict' qualified
// CHECK-NEXT: {{.*}}.c:155:4: error: pointer to function type 'FV' (aka 'void (void)') may not be 'restrict' qualified
// CHECK-NEXT: {{.*}}.c:157:1: error: restrict requires a pointer or reference ('int' is invalid)
// CHECK-NEXT: {{.*}}.c:157:1: error: restrict requires a pointer or reference ('int' is invalid)
// CHECK-NEXT: {{.*}}.c:158:7: error: pointer to function type 'void (void)' may not be 'restrict' qualified
// CHECK-NEXT: {{.*}}.c:158:29: error: pointer to function type 'void (void)' may not be 'restrict' qualified
// CHECK-NEXT: {{.*}}.c:159:1: error: restrict requires a pointer or reference ('FV' (aka 'void (void)') is invalid)
// CHECK-NEXT: {{.*}}.c:161:1: error: pointer to function type 'void (void)' may not be 'restrict' qualified
// CHECK-NEXT: {{.*}}.c:163:5: error: pointer to function type 'FV' (aka 'void (void)') may not be 'restrict' qualified
// CHECK-NEXT: {{.*}}.c:165:5: error: pointer to function type 'FV' (aka 'void (void)') may not be 'restrict' qualified
// CHECK-NEXT: {{.*}}.c:167:1: warning: 'const' qualifier on function type 'FV' (aka 'void (void)') has unspecified behavior
// CHECK-NEXT: {{.*}}.c:168:1: warning: 'volatile' qualifier on function type 'FV' (aka 'void (void)') has unspecified behavior
// CHECK-NEXT: {{.*}}.c:169:4: warning: 'const' qualifier on function type 'FV' (aka 'void (void)') has unspecified behavior
// CHECK-NEXT: {{.*}}.c:170:1: warning: 'const' qualifier on function type 'FV' (aka 'void (void)') has unspecified behavior
// CHECK-NEXT: {{.*}}.c:170:7: warning: 'volatile' qualifier on function type 'FV' (aka 'void (void)') has unspecified behavior
// CHECK-NEXT: {{.*}}.c:171:1: warning: 'const' qualifier on function type 'FV' (aka 'void (void)') has unspecified behavior
// CHECK-NEXT: {{.*}}.c:171:1: warning: 'const' qualifier on function type 'FV' (aka 'void (void)') has unspecified behavior
// CHECK-NEXT: {{.*}}.c:172:1: warning: 'const' qualifier on function type 'FV' (aka 'void (void)') has unspecified behavior
// CHECK-NEXT: {{.*}}.c:172:7: error: restrict requires a pointer or reference ('FV' (aka 'void (void)') is invalid)
// CHECK-NEXT: {{.*}}.c:176:18: error: cannot combine with previous 'static' declaration specifier
// CHECK-NEXT: {{.*}}.c:178:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:179:1: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:179:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:180:1: warning: typedef requires a name
// CHECK-NEXT: {{.*}}.c:181:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:182:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:183:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:184:1: error: '_Noreturn' can only appear on functions
// CHECK-NEXT: {{.*}}.c:184:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:185:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:186:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:187:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:188:11: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:188:1: error: '_Noreturn' can only appear on functions
// CHECK-NEXT: {{.*}}.c:188:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:189:1: error: restrict requires a pointer or reference
// CHECK-NEXT: {{.*}}.c:189:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:190:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:191:1: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:195:15: warning: declaration does not declare anything
// CHECK-NEXT: {{^}}== -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:10:5: error: cannot combine with previous 'int' declaration specifier
// CHECK-NEXT: {{.*}}.c:11:11: error: cannot combine with previous 'long long' declaration specifier
// CHECK-NEXT: {{.*}}.c:12:7: error: cannot combine with previous 'short' declaration specifier
// CHECK-NEXT: {{.*}}.c:13:6: error: cannot combine with previous 'long' declaration specifier
// CHECK-NEXT: {{.*}}.c:14:8: error: cannot combine with previous 'signed' declaration specifier
// CHECK-NEXT: {{.*}}.c:15:10: error: cannot combine with previous 'unsigned' declaration specifier
// CHECK-NEXT: {{.*}}.c:16:1: error: 'float' cannot be signed or unsigned
// CHECK-NEXT: {{.*}}.c:17:1: error: 'double' cannot be signed or unsigned
// CHECK-NEXT: {{.*}}.c:18:1: error: '_Bool' cannot be signed or unsigned
// CHECK-NEXT: {{.*}}.c:19:1: error: 'void' cannot be signed or unsigned
// CHECK-NEXT: {{.*}}.c:20:6: error: cannot combine with previous 'char' declaration specifier
// CHECK-NEXT: {{.*}}.c:21:7: error: cannot combine with previous 'float' declaration specifier
// CHECK-NEXT: {{.*}}.c:22:1: error: 'long long double' is invalid
// CHECK-NEXT: {{.*}}.c:23:1: error: 'long float' is invalid
// CHECK-NEXT: {{.*}}.c:24:10: warning: complex integer types are a GNU extension
// CHECK-NEXT: {{.*}}.c:25:1: warning: plain '_Complex' requires a type specifier; assuming '_Complex double'
// CHECK-NEXT: {{.*}}.c:26:19: warning: complex integer types are a GNU extension
// CHECK-NEXT: {{.*}}.c:28:1: error: imaginary types are not supported
// CHECK-NEXT: {{.*}}.c:29:8: warning: duplicate 'signed' declaration specifier
// CHECK-NEXT: {{.*}}.c:30:10: warning: duplicate 'unsigned' declaration specifier
// CHECK-NEXT: {{.*}}.c:31:7: warning: duplicate 'short' declaration specifier
// CHECK-NEXT: {{.*}}.c:36:10: error: redefinition of 'T' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:35:13: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:36:11: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:37:3: error: redefinition of 'T' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:35:13: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:37:4: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:38:3: error: cannot combine with previous 'type-name' declaration specifier
// CHECK-NEXT: {{.*}}.c:40:1: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:41:7: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:42:1: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:42:2: warning: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:43:8: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:44:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:45:14: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:47:1: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:48:1: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:49:9: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:49:16: error: unknown type name 'bar'
// CHECK-NEXT: {{.*}}.c:50:1: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:50:9: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:51:13: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:54:7: warning: duplicate 'const' declaration specifier
// CHECK-NEXT: {{.*}}.c:55:10: warning: duplicate 'volatile' declaration specifier
// CHECK-NEXT: {{.*}}.c:57:16: warning: duplicate 'restrict' declaration specifier
// CHECK-NEXT: {{.*}}.c:59:8: error: cannot combine with previous 'static' declaration specifier
// CHECK-NEXT: {{.*}}.c:60:8: error: cannot combine with previous 'extern' declaration specifier
// CHECK-NEXT: {{.*}}.c:61:8: warning: duplicate 'static' declaration specifier
// CHECK-NEXT: {{.*}}.c:62:9: error: cannot combine with previous 'typedef' declaration specifier
// CHECK-NEXT: {{.*}}.c:63:8: error: cannot combine with previous 'static' declaration specifier
// CHECK-NEXT: {{.*}}.c:64:10: error: cannot combine with previous 'register' declaration specifier
// CHECK-NEXT: {{.*}}.c:64:19: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:66:12: error: static declaration of 'e2' follows non-static declaration
// CHECK-NEXT: {{.*}}.c:60:19: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:67:5: error: non-static declaration of 'E5' follows static declaration
// CHECK-NEXT: {{.*}}.c:63:20: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:69:10: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:70:14: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:71:1: error: illegal storage class on function
// CHECK-NEXT: {{.*}}.c:72:12: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:73:17: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:73:1: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:74:1: error: '_Noreturn' can only appear on functions
// CHECK-NEXT: {{.*}}.c:74:31: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:74:11: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:75:8: error: illegal storage class on function
// CHECK-NEXT: {{.*}}.c:78:9: error: cannot combine with previous 'typedef' declaration specifier
// CHECK-NEXT: {{.*}}.c:79:9: error: cannot combine with previous 'typedef' declaration specifier
// CHECK-NEXT: {{.*}}.c:80:9: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:81:9: error: '_Noreturn' can only appear on functions
// CHECK-NEXT: {{.*}}.c:82:1: error: '_Noreturn' can only appear on functions
// CHECK-NEXT: {{.*}}.c:82:11: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:85:14: error: typedef redefinition with different types ('long' vs 'int')
// CHECK-NEXT: {{.*}}.c:78:20: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:87:1: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:88:1: error: '_Noreturn' can only appear on functions
// CHECK-NEXT: {{.*}}.c:89:9: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:90:9: error: '_Noreturn' can only appear on functions
// CHECK-NEXT: {{.*}}.c:91:16: error: '_Thread_local' is only allowed on variable declarations
// CHECK-NEXT: {{.*}}.c:91:9: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:92:9: error: invalid storage class specifier in function declarator
// CHECK-NEXT: {{.*}}.c:92:16: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:93:23: error: invalid storage class specifier in function declarator
// CHECK-NEXT: {{.*}}.c:94:9: error: invalid storage class specifier in function declarator
// CHECK-NEXT: {{.*}}.c:95:9: error: invalid storage class specifier in function declarator
// CHECK-NEXT: {{.*}}.c:97:10: error: invalid storage class specifier in function declarator
// CHECK-NEXT: {{.*}}.c:98:10: error: invalid storage class specifier in function declarator
// CHECK-NEXT: {{.*}}.c:99:6: error: redefinition of 'i1' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:87:12: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:101:8: warning: duplicate 'inline' declaration specifier
// CHECK-NEXT: {{.*}}.c:102:11: warning: duplicate '_Noreturn' declaration specifier
// CHECK-NEXT: {{.*}}.c:103:1: error: 'main' is not allowed to be declared inline
// CHECK-NEXT: {{.*}}.c:104:1: warning: 'main' is not allowed to be declared _Noreturn
// CHECK-NEXT: {{.*}}.c:104:1: note: remove '_Noreturn'
// CHECK-NEXT: {{.*}}.c:105:1: warning: 'main' should not be declared static
// CHECK-NEXT: {{.*}}.c:105:12: error: static declaration of 'main' follows non-static declaration
// CHECK-NEXT: {{.*}}.c:104:15: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:111:10: error: cannot combine with previous 'register' declaration specifier
// CHECK-NEXT: {{.*}}.c:111:28: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:112:6: error: cannot combine with previous 'auto' declaration specifier
// CHECK-NEXT: {{.*}}.c:112:24: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:113:1: error: '_Thread_local' is only allowed on variable declarations
// CHECK-NEXT: {{.*}}.c:114:8: error: '_Thread_local' is only allowed on variable declarations
// CHECK-NEXT: {{.*}}.c:115:15: error: cannot combine with previous '_Thread_local' declaration specifier
// CHECK-NEXT: {{.*}}.c:115:15: error: illegal storage class on function
// CHECK-NEXT: {{.*}}.c:116:10: error: '_Thread_local' is only allowed on variable declarations
// CHECK-NEXT: {{.*}}.c:117:15: warning: duplicate '_Thread_local' declaration specifier
// CHECK-NEXT: {{.*}}.c:118:15: error: cannot combine with previous '_Thread_local' declaration specifier
// CHECK-NEXT: {{.*}}.c:120:9: error: '_Alignas' attribute only applies to variables and fields
// CHECK-NEXT: {{.*}}.c:121:9: error: '_Alignas' attribute only applies to variables and fields
// CHECK-NEXT: {{.*}}.c:121:21: error: '_Alignas' attribute only applies to variables and fields
// CHECK-NEXT: {{.*}}.c:122:1: error: '_Alignas' attribute only applies to variables and fields
// CHECK-NEXT: {{.*}}.c:123:9: error: '_Alignas' attribute cannot be applied to a function parameter
// CHECK-NEXT: {{.*}}.c:124:9: error: '_Alignas' attribute cannot be applied to a function parameter
// CHECK-NEXT: {{.*}}.c:124:21: error: '_Alignas' attribute cannot be applied to a function parameter
// CHECK-NEXT: {{.*}}.c:125:18: error: '_Alignas' attribute cannot be applied to a function parameter
// CHECK-NEXT: {{.*}}.c:126:26: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:126:1: error: '_Alignas' attribute cannot be applied to a variable with 'register' storage class
// CHECK-NEXT: {{.*}}.c:127:22: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:128:1: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:129:1: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:129:8: error: '_Alignas' attribute only applies to variables and fields
// CHECK-NEXT: {{.*}}.c:130:13: error: '_Noreturn' can only appear on functions
// CHECK-NEXT: {{.*}}.c:130:1: error: '_Alignas' attribute only applies to variables and fields
// CHECK-NEXT: {{.*}}.c:131:1: error: illegal storage class on function
// CHECK-NEXT: {{.*}}.c:131:10: error: '_Alignas' attribute only applies to variables and fields
// CHECK-NEXT: {{.*}}.c:133:12: error: '_Alignas' must be specified on definition if it is specified on any declaration
// CHECK-NEXT: {{.*}}.c:132:1: note: declared with '_Alignas' attribute here
// CHECK-NEXT: {{.*}}.c:136:1: error: redeclaration has different alignment requirement (8 vs 16)
// CHECK-NEXT: {{.*}}.c:135:1: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:139:33: error: '_Alignas' must be specified on definition if it is specified on any declaration
// CHECK-NEXT: {{.*}}.c:139:1: note: declared with '_Alignas' attribute here
// CHECK-NEXT: {{.*}}.c:142:28: error: redeclaration has different alignment requirement (16 vs 8)
// CHECK-NEXT: {{.*}}.c:142:1: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:142:56: error: redeclaration has different alignment requirement (8 vs 16)
// CHECK-NEXT: {{.*}}.c:142:28: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:143:29: error: redeclaration has different alignment requirement (8 vs 16)
// CHECK-NEXT: {{.*}}.c:143:1: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:143:53: error: redeclaration of 'm7' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:143:25: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:144:43: error: redeclaration has different alignment requirement (4 vs 8)
// CHECK-NEXT: {{.*}}.c:144:1: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:146:42: error: redeclaration has different alignment requirement (8 vs 16)
// CHECK-NEXT: {{.*}}.c:146:13: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:147:41: error: '_Alignas' must be specified on definition if it is specified on any declaration
// CHECK-NEXT: {{.*}}.c:147:1: note: declared with '_Alignas' attribute here
// CHECK-NEXT: {{.*}}.c:149:1: error: restrict requires a pointer or reference ('int' is invalid)
// CHECK-NEXT: {{.*}}.c:150:5: error: restrict requires a pointer or reference ('int' is invalid)
// CHECK-NEXT: {{.*}}.c:153:7: error: pointer to function type 'void (void)' may not be 'restrict' qualified
// CHECK-NEXT: {{.*}}.c:155:4: error: pointer to function type 'FV' (aka 'void (void)') may not be 'restrict' qualified
// CHECK-NEXT: {{.*}}.c:157:1: error: restrict requires a pointer or reference ('int' is invalid)
// CHECK-NEXT: {{.*}}.c:157:1: error: restrict requires a pointer or reference ('int' is invalid)
// CHECK-NEXT: {{.*}}.c:158:7: error: pointer to function type 'void (void)' may not be 'restrict' qualified
// CHECK-NEXT: {{.*}}.c:158:29: error: pointer to function type 'void (void)' may not be 'restrict' qualified
// CHECK-NEXT: {{.*}}.c:159:1: error: restrict requires a pointer or reference ('FV' (aka 'void (void)') is invalid)
// CHECK-NEXT: {{.*}}.c:161:1: error: pointer to function type 'void (void)' may not be 'restrict' qualified
// CHECK-NEXT: {{.*}}.c:163:5: error: pointer to function type 'FV' (aka 'void (void)') may not be 'restrict' qualified
// CHECK-NEXT: {{.*}}.c:165:5: error: pointer to function type 'FV' (aka 'void (void)') may not be 'restrict' qualified
// CHECK-NEXT: {{.*}}.c:167:1: warning: 'const' qualifier on function type 'FV' (aka 'void (void)') has unspecified behavior
// CHECK-NEXT: {{.*}}.c:168:1: warning: 'volatile' qualifier on function type 'FV' (aka 'void (void)') has unspecified behavior
// CHECK-NEXT: {{.*}}.c:169:4: warning: 'const' qualifier on function type 'FV' (aka 'void (void)') has unspecified behavior
// CHECK-NEXT: {{.*}}.c:170:1: warning: 'const' qualifier on function type 'FV' (aka 'void (void)') has unspecified behavior
// CHECK-NEXT: {{.*}}.c:170:7: warning: 'volatile' qualifier on function type 'FV' (aka 'void (void)') has unspecified behavior
// CHECK-NEXT: {{.*}}.c:171:1: warning: 'const' qualifier on function type 'FV' (aka 'void (void)') has unspecified behavior
// CHECK-NEXT: {{.*}}.c:171:1: warning: 'const' qualifier on function type 'FV' (aka 'void (void)') has unspecified behavior
// CHECK-NEXT: {{.*}}.c:172:1: warning: 'const' qualifier on function type 'FV' (aka 'void (void)') has unspecified behavior
// CHECK-NEXT: {{.*}}.c:172:7: error: restrict requires a pointer or reference ('FV' (aka 'void (void)') is invalid)
// CHECK-NEXT: {{.*}}.c:176:18: error: cannot combine with previous 'static' declaration specifier
// CHECK-NEXT: {{.*}}.c:178:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:179:1: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:179:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:180:1: warning: typedef requires a name
// CHECK-NEXT: {{.*}}.c:181:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:182:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:183:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:184:1: error: '_Noreturn' can only appear on functions
// CHECK-NEXT: {{.*}}.c:184:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:185:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:186:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:187:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:188:11: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:188:1: error: '_Noreturn' can only appear on functions
// CHECK-NEXT: {{.*}}.c:188:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:189:1: error: restrict requires a pointer or reference
// CHECK-NEXT: {{.*}}.c:189:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:190:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:191:1: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:195:15: warning: declaration does not declare anything
// CHECK-NEXT: {{^}}== -pedantic-errors{{$}}
// CHECK-NEXT: {{.*}}.c:10:5: error: cannot combine with previous 'int' declaration specifier
// CHECK-NEXT: {{.*}}.c:11:11: error: cannot combine with previous 'long long' declaration specifier
// CHECK-NEXT: {{.*}}.c:12:7: error: cannot combine with previous 'short' declaration specifier
// CHECK-NEXT: {{.*}}.c:13:6: error: cannot combine with previous 'long' declaration specifier
// CHECK-NEXT: {{.*}}.c:14:8: error: cannot combine with previous 'signed' declaration specifier
// CHECK-NEXT: {{.*}}.c:15:10: error: cannot combine with previous 'unsigned' declaration specifier
// CHECK-NEXT: {{.*}}.c:16:1: error: 'float' cannot be signed or unsigned
// CHECK-NEXT: {{.*}}.c:17:1: error: 'double' cannot be signed or unsigned
// CHECK-NEXT: {{.*}}.c:18:1: error: '_Bool' cannot be signed or unsigned
// CHECK-NEXT: {{.*}}.c:19:1: error: 'void' cannot be signed or unsigned
// CHECK-NEXT: {{.*}}.c:20:6: error: cannot combine with previous 'char' declaration specifier
// CHECK-NEXT: {{.*}}.c:21:7: error: cannot combine with previous 'float' declaration specifier
// CHECK-NEXT: {{.*}}.c:22:1: error: 'long long double' is invalid
// CHECK-NEXT: {{.*}}.c:23:1: error: 'long float' is invalid
// CHECK-NEXT: {{.*}}.c:24:10: error: complex integer types are a GNU extension
// CHECK-NEXT: {{.*}}.c:25:1: error: plain '_Complex' requires a type specifier; assuming '_Complex double'
// CHECK-NEXT: {{.*}}.c:26:19: error: complex integer types are a GNU extension
// CHECK-NEXT: {{.*}}.c:28:1: error: imaginary types are not supported
// CHECK-NEXT: {{.*}}.c:29:8: error: duplicate 'signed' declaration specifier
// CHECK-NEXT: {{.*}}.c:30:10: error: duplicate 'unsigned' declaration specifier
// CHECK-NEXT: {{.*}}.c:31:7: error: duplicate 'short' declaration specifier
// CHECK-NEXT: {{.*}}.c:36:10: error: redefinition of 'T' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:35:13: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:36:11: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:37:3: error: redefinition of 'T' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:35:13: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:37:4: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:38:3: error: cannot combine with previous 'type-name' declaration specifier
// CHECK-NEXT: {{.*}}.c:40:1: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:41:7: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:42:1: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:42:2: error: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:43:8: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:44:1: error: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:45:14: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:47:1: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:48:1: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:49:9: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:49:16: error: unknown type name 'bar'
// CHECK-NEXT: {{.*}}.c:50:1: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:50:9: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:51:13: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:54:7: warning: duplicate 'const' declaration specifier
// CHECK-NEXT: {{.*}}.c:55:10: warning: duplicate 'volatile' declaration specifier
// CHECK-NEXT: {{.*}}.c:57:16: warning: duplicate 'restrict' declaration specifier
// CHECK-NEXT: {{.*}}.c:59:8: error: cannot combine with previous 'static' declaration specifier
// CHECK-NEXT: {{.*}}.c:60:8: error: cannot combine with previous 'extern' declaration specifier
// CHECK-NEXT: {{.*}}.c:61:8: error: duplicate 'static' declaration specifier
// CHECK-NEXT: {{.*}}.c:62:9: error: cannot combine with previous 'typedef' declaration specifier
// CHECK-NEXT: {{.*}}.c:63:8: error: cannot combine with previous 'static' declaration specifier
// CHECK-NEXT: {{.*}}.c:64:10: error: cannot combine with previous 'register' declaration specifier
// CHECK-NEXT: {{.*}}.c:64:19: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:66:12: error: static declaration of 'e2' follows non-static declaration
// CHECK-NEXT: {{.*}}.c:60:19: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:67:5: error: non-static declaration of 'E5' follows static declaration
// CHECK-NEXT: {{.*}}.c:63:20: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:69:10: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:70:14: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:71:1: error: illegal storage class on function
// CHECK-NEXT: {{.*}}.c:72:12: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:73:17: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:73:1: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:74:1: error: '_Noreturn' can only appear on functions
// CHECK-NEXT: {{.*}}.c:74:31: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:74:11: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:75:8: error: illegal storage class on function
// CHECK-NEXT: {{.*}}.c:78:9: error: cannot combine with previous 'typedef' declaration specifier
// CHECK-NEXT: {{.*}}.c:79:9: error: cannot combine with previous 'typedef' declaration specifier
// CHECK-NEXT: {{.*}}.c:80:9: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:81:9: error: '_Noreturn' can only appear on functions
// CHECK-NEXT: {{.*}}.c:82:1: error: '_Noreturn' can only appear on functions
// CHECK-NEXT: {{.*}}.c:82:11: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:85:14: error: typedef redefinition with different types ('long' vs 'int')
// CHECK-NEXT: {{.*}}.c:78:20: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:87:1: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:88:1: error: '_Noreturn' can only appear on functions
// CHECK-NEXT: {{.*}}.c:89:9: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:90:9: error: '_Noreturn' can only appear on functions
// CHECK-NEXT: {{.*}}.c:91:16: error: '_Thread_local' is only allowed on variable declarations
// CHECK-NEXT: {{.*}}.c:91:9: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:92:9: error: invalid storage class specifier in function declarator
// CHECK-NEXT: {{.*}}.c:92:16: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:93:23: error: invalid storage class specifier in function declarator
// CHECK-NEXT: {{.*}}.c:94:9: error: invalid storage class specifier in function declarator
// CHECK-NEXT: {{.*}}.c:95:9: error: invalid storage class specifier in function declarator
// CHECK-NEXT: {{.*}}.c:97:10: error: invalid storage class specifier in function declarator
// CHECK-NEXT: {{.*}}.c:98:10: error: invalid storage class specifier in function declarator
// CHECK-NEXT: {{.*}}.c:99:6: error: redefinition of 'i1' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:87:12: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:101:8: warning: duplicate 'inline' declaration specifier
// CHECK-NEXT: {{.*}}.c:102:11: warning: duplicate '_Noreturn' declaration specifier
// CHECK-NEXT: {{.*}}.c:103:1: error: 'main' is not allowed to be declared inline
// CHECK-NEXT: {{.*}}.c:104:1: error: 'main' is not allowed to be declared _Noreturn
// CHECK-NEXT: {{.*}}.c:104:1: note: remove '_Noreturn'
// CHECK-NEXT: {{.*}}.c:105:1: warning: 'main' should not be declared static
// CHECK-NEXT: {{.*}}.c:105:12: error: static declaration of 'main' follows non-static declaration
// CHECK-NEXT: {{.*}}.c:104:15: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:111:10: error: cannot combine with previous 'register' declaration specifier
// CHECK-NEXT: {{.*}}.c:111:28: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:112:6: error: cannot combine with previous 'auto' declaration specifier
// CHECK-NEXT: {{.*}}.c:112:24: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:113:1: error: '_Thread_local' is only allowed on variable declarations
// CHECK-NEXT: {{.*}}.c:114:8: error: '_Thread_local' is only allowed on variable declarations
// CHECK-NEXT: {{.*}}.c:115:15: error: cannot combine with previous '_Thread_local' declaration specifier
// CHECK-NEXT: {{.*}}.c:115:15: error: illegal storage class on function
// CHECK-NEXT: {{.*}}.c:116:10: error: '_Thread_local' is only allowed on variable declarations
// CHECK-NEXT: {{.*}}.c:117:15: error: duplicate '_Thread_local' declaration specifier
// CHECK-NEXT: {{.*}}.c:118:15: error: cannot combine with previous '_Thread_local' declaration specifier
// CHECK-NEXT: {{.*}}.c:120:9: error: '_Alignas' attribute only applies to variables and fields
// CHECK-NEXT: {{.*}}.c:121:9: error: '_Alignas' attribute only applies to variables and fields
// CHECK-NEXT: {{.*}}.c:121:21: error: '_Alignas' attribute only applies to variables and fields
// CHECK-NEXT: {{.*}}.c:122:1: error: '_Alignas' attribute only applies to variables and fields
// CHECK-NEXT: {{.*}}.c:123:9: error: '_Alignas' attribute cannot be applied to a function parameter
// CHECK-NEXT: {{.*}}.c:124:9: error: '_Alignas' attribute cannot be applied to a function parameter
// CHECK-NEXT: {{.*}}.c:124:21: error: '_Alignas' attribute cannot be applied to a function parameter
// CHECK-NEXT: {{.*}}.c:125:18: error: '_Alignas' attribute cannot be applied to a function parameter
// CHECK-NEXT: {{.*}}.c:126:26: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:126:1: error: '_Alignas' attribute cannot be applied to a variable with 'register' storage class
// CHECK-NEXT: {{.*}}.c:127:22: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:128:1: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:129:1: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:129:8: error: '_Alignas' attribute only applies to variables and fields
// CHECK-NEXT: {{.*}}.c:130:13: error: '_Noreturn' can only appear on functions
// CHECK-NEXT: {{.*}}.c:130:1: error: '_Alignas' attribute only applies to variables and fields
// CHECK-NEXT: {{.*}}.c:131:1: error: illegal storage class on function
// CHECK-NEXT: {{.*}}.c:131:10: error: '_Alignas' attribute only applies to variables and fields
// CHECK-NEXT: {{.*}}.c:133:12: error: '_Alignas' must be specified on definition if it is specified on any declaration
// CHECK-NEXT: {{.*}}.c:132:1: note: declared with '_Alignas' attribute here
// CHECK-NEXT: {{.*}}.c:136:1: error: redeclaration has different alignment requirement (8 vs 16)
// CHECK-NEXT: {{.*}}.c:135:1: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:139:33: error: '_Alignas' must be specified on definition if it is specified on any declaration
// CHECK-NEXT: {{.*}}.c:139:1: note: declared with '_Alignas' attribute here
// CHECK-NEXT: {{.*}}.c:142:28: error: redeclaration has different alignment requirement (16 vs 8)
// CHECK-NEXT: {{.*}}.c:142:1: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:142:56: error: redeclaration has different alignment requirement (8 vs 16)
// CHECK-NEXT: {{.*}}.c:142:28: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:143:29: error: redeclaration has different alignment requirement (8 vs 16)
// CHECK-NEXT: {{.*}}.c:143:1: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:143:53: error: redeclaration of 'm7' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:143:25: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:144:43: error: redeclaration has different alignment requirement (4 vs 8)
// CHECK-NEXT: {{.*}}.c:144:1: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:146:42: error: redeclaration has different alignment requirement (8 vs 16)
// CHECK-NEXT: {{.*}}.c:146:13: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:147:41: error: '_Alignas' must be specified on definition if it is specified on any declaration
// CHECK-NEXT: {{.*}}.c:147:1: note: declared with '_Alignas' attribute here
// CHECK-NEXT: {{.*}}.c:149:1: error: restrict requires a pointer or reference ('int' is invalid)
// CHECK-NEXT: {{.*}}.c:150:5: error: restrict requires a pointer or reference ('int' is invalid)
// CHECK-NEXT: {{.*}}.c:153:7: error: pointer to function type 'void (void)' may not be 'restrict' qualified
// CHECK-NEXT: {{.*}}.c:155:4: error: pointer to function type 'FV' (aka 'void (void)') may not be 'restrict' qualified
// CHECK-NEXT: {{.*}}.c:157:1: error: restrict requires a pointer or reference ('int' is invalid)
// CHECK-NEXT: {{.*}}.c:157:1: error: restrict requires a pointer or reference ('int' is invalid)
// CHECK-NEXT: {{.*}}.c:158:7: error: pointer to function type 'void (void)' may not be 'restrict' qualified
// CHECK-NEXT: {{.*}}.c:158:29: error: pointer to function type 'void (void)' may not be 'restrict' qualified
// CHECK-NEXT: {{.*}}.c:159:1: error: restrict requires a pointer or reference ('FV' (aka 'void (void)') is invalid)
// CHECK-NEXT: {{.*}}.c:161:1: error: pointer to function type 'void (void)' may not be 'restrict' qualified
// CHECK-NEXT: {{.*}}.c:163:5: error: pointer to function type 'FV' (aka 'void (void)') may not be 'restrict' qualified
// CHECK-NEXT: {{.*}}.c:165:5: error: pointer to function type 'FV' (aka 'void (void)') may not be 'restrict' qualified
// CHECK-NEXT: {{.*}}.c:167:1: warning: 'const' qualifier on function type 'FV' (aka 'void (void)') has unspecified behavior
// CHECK-NEXT: {{.*}}.c:168:1: warning: 'volatile' qualifier on function type 'FV' (aka 'void (void)') has unspecified behavior
// CHECK-NEXT: {{.*}}.c:169:4: warning: 'const' qualifier on function type 'FV' (aka 'void (void)') has unspecified behavior
// CHECK-NEXT: {{.*}}.c:170:1: warning: 'const' qualifier on function type 'FV' (aka 'void (void)') has unspecified behavior
// CHECK-NEXT: {{.*}}.c:170:7: warning: 'volatile' qualifier on function type 'FV' (aka 'void (void)') has unspecified behavior
// CHECK-NEXT: {{.*}}.c:171:1: warning: 'const' qualifier on function type 'FV' (aka 'void (void)') has unspecified behavior
// CHECK-NEXT: {{.*}}.c:171:1: warning: 'const' qualifier on function type 'FV' (aka 'void (void)') has unspecified behavior
// CHECK-NEXT: {{.*}}.c:172:1: warning: 'const' qualifier on function type 'FV' (aka 'void (void)') has unspecified behavior
// CHECK-NEXT: {{.*}}.c:172:7: error: restrict requires a pointer or reference ('FV' (aka 'void (void)') is invalid)
// CHECK-NEXT: {{.*}}.c:176:18: error: cannot combine with previous 'static' declaration specifier
// CHECK-NEXT: {{.*}}.c:178:1: error: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:179:1: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:179:1: error: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:180:1: error: typedef requires a name
// CHECK-NEXT: {{.*}}.c:181:1: error: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:182:1: error: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:183:1: error: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:184:1: error: '_Noreturn' can only appear on functions
// CHECK-NEXT: {{.*}}.c:184:1: error: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:185:1: error: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:186:1: error: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:187:1: error: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:188:11: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:188:1: error: '_Noreturn' can only appear on functions
// CHECK-NEXT: {{.*}}.c:188:1: error: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:189:1: error: restrict requires a pointer or reference
// CHECK-NEXT: {{.*}}.c:189:1: error: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:190:1: error: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:191:1: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:195:15: error: declaration does not declare anything
// CHECK-NEXT: {{^}}END{{$}}
