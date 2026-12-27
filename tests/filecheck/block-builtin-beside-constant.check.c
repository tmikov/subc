// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A builtin declared in a block, where the file scope has its name as an enumeration constant or a
// typedef name: after the block the name is the file scope's again. The program is valid C, but
// Clang 18 reports `reference to 'log' is ambiguous` at each use of the name after the block.
// clang-format off
enum { log = 3 };
typedef int round;
void f1(void) { double log(double); (void)log(1.0); { double log(double); (void)log(2.0); } }
int f2(void) { return log; }
int a[log];
_Static_assert(sizeof(a) == 3 * sizeof(int), "log is 3");
void f3(void) { { double round(double); (void)round(1.0); } round i = log; (void)i; }
round x;

// The one of the block is the builtin all the same, first met in f1().
void f4(void) { int log(char *); }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:21: warning: incompatible redeclaration of library function 'log'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:24: note: 'log' is a builtin with type 'double (double)'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
