// RUN: { ! %subc -fsyntax-only -ferror-limit=0 %s 2>&1; } | %filecheck %s

// The declaration specifiers through the driver: the combinations Clang rejects, with the
// specifier it drops; an identifier taken as a typedef name, an unknown type name or the name
// declared; Clang's recovery at file scope.
// clang-format off
typedef int T;
int int a1;          // CHECK: {{.*}}.c:[[@LINE]]:5: error: cannot combine with previous 'int' declaration specifier
long long long a2;   // CHECK: {{.*}}.c:[[@LINE]]:11: error: cannot combine with previous 'long long' declaration specifier
short long a3;       // CHECK: {{.*}}.c:[[@LINE]]:7: error: cannot combine with previous 'short' declaration specifier
signed unsigned a4;  // CHECK: {{.*}}.c:[[@LINE]]:8: error: cannot combine with previous 'signed' declaration specifier
unsigned float a5;   // CHECK: {{.*}}.c:[[@LINE]]:1: error: 'float' cannot be signed or unsigned
long float a6;       // CHECK: {{.*}}.c:[[@LINE]]:1: error: 'long float' is invalid
long double long a7; // CHECK: {{.*}}.c:[[@LINE]]:1: error: 'long long double' is invalid
_Complex a8;         // CHECK: {{.*}}.c:[[@LINE]]:1: warning: plain '_Complex' requires a type specifier; assuming '_Complex double'
_Complex _Bool a9;   // CHECK: {{.*}}.c:[[@LINE]]:1: error: '_Complex _Bool' is invalid
_Imaginary double b; // CHECK: {{.*}}.c:[[@LINE]]:1: error: imaginary types are not supported
signed signed b1;    // CHECK: {{.*}}.c:[[@LINE]]:8: warning: duplicate 'signed' declaration specifier
const const int b2;  // CHECK: {{.*}}.c:[[@LINE]]:7: warning: duplicate 'const' declaration specifier
static extern int b3;      // CHECK: {{.*}}.c:[[@LINE]]:8: error: cannot combine with previous 'static' declaration specifier
typedef _Thread_local int b4; // CHECK: {{.*}}.c:[[@LINE]]:9: error: cannot combine with previous 'typedef' declaration specifier
T int b5;            // CHECK: {{.*}}.c:[[@LINE]]:3: error: cannot combine with previous 'type-name' declaration specifier
foo b6;              // CHECK: {{.*}}.c:[[@LINE]]:1: error: unknown type name 'foo'
b7;                  // CHECK: {{.*}}.c:[[@LINE]]:1: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
void f1(int T, T x); // CHECK: {{.*}}.c:[[@LINE]]:16: error: unknown type name 'T'
T;                   // CHECK: {{.*}}.c:[[@LINE]]:1: warning: declaration does not declare anything
int c1 c2;           // CHECK: {{.*}}.c:[[@LINE]]:7: error: expected ';' after top level declarator
int f2(a, b);        // CHECK: {{.*}}.c:[[@LINE]]:8: error: a parameter list without types is only allowed in a function definition
int *;               // CHECK: {{.*}}.c:[[@LINE]]:6: error: expected identifier or '('
}                    // CHECK: {{.*}}.c:[[@LINE]]:1: error: extraneous closing brace ('}')
int f3(int));        // CHECK: {{.*}}.c:[[@LINE]]:12: error: expected function body after function declarator
void f4(1);          // CHECK: {{.*}}.c:[[@LINE]]:9: error: expected parameter declarator
                     // CHECK: {{.*}}.c:[[@LINE-1]]:9: error: expected ')'
                     // CHECK: {{.*}}.c:[[@LINE-2]]:8: note: to match this '('
int g(void)(void);   // CHECK: {{.*}}.c:[[@LINE]]:6: error: function cannot return function type 'int (void)'
int h[3](void);      // CHECK: {{.*}}.c:[[@LINE]]:6: error: 'h' declared as array of functions of type 'int (void)'
void v[3];           // CHECK: {{.*}}.c:[[@LINE]]:7: error: array has incomplete element type 'void'
int typeof, asm;
_Atomic int at;      // CHECK: {{.*}}.c:[[@LINE]]:1: error: _Atomic is not supported
int after;
// CHECK-NOT: {{^[^ ]+\.c:[0-9]+:[0-9]+: error}}
