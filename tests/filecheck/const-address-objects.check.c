// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic; echo END; } | %filecheck %s

// The objects a constant expression reads: a constant object with a constant initializer (in a
// static initializer, and folded in an integer constant expression: silently for one of an
// integer type, the fold's warning at the read for another), the characters of a string literal
// and of an array a string literal initializes; not an object without an initializer, a weak
// one, one whose initializer is not a constant, a volatile one, a parameter, nor a read through
// a null pointer or past the end of an array, each with Clang's note.
// clang-format off
const int k = 5; const double cd = 2.5; extern const int ek; const volatile int cv = 1;
int g; int *const kp = &g; const char cs[] = "abc"; const int kk = k + 1;
__attribute__((weak)) const int wk = 1; const int kn = g; const long kl = (long)&g;
const char cs10[10] = "ab"; volatile int vi; int *ip;
int x1 = k;
double x2 = cd;
int x3 = ek;
int x4 = cv;
int *x5 = kp;
char x6 = cs[1];
int x7 = kk;
int x8 = wk;
int x9 = kn;
long x10 = kl;
int x11 = (int)cd;
char x12 = "abc"[1];
char x13 = *"abc";
char x14 = "abc"[3];
char x15 = "abc"[4];
int x16 = L"ab"[1];
int x17 = *kp;
char x18 = cs[3];
char x19 = *(cs + 2);
int x20 = *&k;
int x21 = *(const int *)(const char *)&k;
char x22 = cs10[7];
int x24 = *(int *)4096;
const char *x25 = __func__;
char x26 = __func__[0];
enum { E1 = k, E2 = (int)cd, E3 = cs[1], E4 = kk, E5 = ek, E6 = cv, E7 = wk, E8 = kn };
enum { E9 = "abc"[1], E10 = *"abc", E11 = "abc"[4], E12 = *&k, E13 = cs[5], E14 = kl };
enum { E15 = cs10[9], E16 = (char)kl, E17 = *(int *)0 };
int b1[k];
int b2["abc"[1] - 'a' + 1];
_Static_assert(k == 5, "");
_Static_assert(*(volatile int *)&vi, "");
_Static_assert(vi, "");
_Static_assert(*(int *)0, "");
_Static_assert(*ip, "");
_Static_assert(cv, "");
void f1(int n, enum { F1 = n } x);
void f2(const int n, enum { F2 = n } x);

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:12:56: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:16:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:17:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:21:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:22:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:28:12: warning: array index 4 is past the end of the array (that has type 'char[4]')
// CHECK-NEXT: {{.*}}.c:28:12: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:30:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:34:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:36:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:37:19: warning: predefined identifier is only valid inside function
// CHECK-NEXT: {{.*}}.c:38:12: warning: predefined identifier is only valid inside function
// CHECK-NEXT: {{.*}}.c:39:56: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:39:56: note: initializer of 'ek' is unknown
// CHECK-NEXT: {{.*}}.c:10:58: note: declared here
// CHECK-NEXT: {{.*}}.c:39:65: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:39:74: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:39:74: note: initializer of weak variable 'wk' is not considered constant because it may be different at runtime
// CHECK-NEXT: {{.*}}.c:12:33: note: declared here
// CHECK-NEXT: {{.*}}.c:39:83: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:39:83: note: initializer of 'kn' is not a constant expression
// CHECK-NEXT: {{.*}}.c:12:51: note: declared here
// CHECK-NEXT: {{.*}}.c:40:43: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:40:70: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:40:70: note: cannot refer to element 5 of array of 4 elements in a constant expression
// CHECK-NEXT: {{.*}}.c:40:83: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:41:29: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:41:45: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:41:45: note: read of dereferenced null pointer is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:42:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:43:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:45:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:46:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:47:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:47:16: note: read of dereferenced null pointer is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:48:17: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:49:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:50:16: warning: declaration of 'enum (unnamed at {{.*}}.c:50:16)' will not be visible outside of this function
// CHECK-NEXT: {{.*}}.c:50:28: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:51:22: warning: declaration of 'enum (unnamed at {{.*}}.c:51:22)' will not be visible outside of this function
// CHECK-NEXT: {{.*}}.c:51:34: error: expression is not an integer constant expression
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:12:56: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:16:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:17:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:21:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:22:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:28:12: warning: array index 4 is past the end of the array (that has type 'char[4]')
// CHECK-NEXT: {{.*}}.c:28:12: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:30:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:34:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:36:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:37:19: warning: predefined identifier is only valid inside function
// CHECK-NEXT: {{.*}}.c:38:12: warning: predefined identifier is only valid inside function
// CHECK-NEXT: {{.*}}.c:39:13: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:39:26: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:39:35: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:39:47: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:39:56: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:39:56: note: initializer of 'ek' is unknown
// CHECK-NEXT: {{.*}}.c:10:58: note: declared here
// CHECK-NEXT: {{.*}}.c:39:65: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:39:74: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:39:74: note: initializer of weak variable 'wk' is not considered constant because it may be different at runtime
// CHECK-NEXT: {{.*}}.c:12:33: note: declared here
// CHECK-NEXT: {{.*}}.c:39:83: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:39:83: note: initializer of 'kn' is not a constant expression
// CHECK-NEXT: {{.*}}.c:12:51: note: declared here
// CHECK-NEXT: {{.*}}.c:40:13: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:40:29: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:40:43: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:40:59: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:40:70: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:40:70: note: cannot refer to element 5 of array of 4 elements in a constant expression
// CHECK-NEXT: {{.*}}.c:40:83: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:41:14: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:41:29: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:41:45: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:41:45: note: read of dereferenced null pointer is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:42:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:43:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:44:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:45:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:46:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:47:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:47:16: note: read of dereferenced null pointer is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:48:17: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:49:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:50:16: warning: declaration of 'enum (unnamed at {{.*}}.c:50:16)' will not be visible outside of this function
// CHECK-NEXT: {{.*}}.c:50:28: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:51:22: warning: declaration of 'enum (unnamed at {{.*}}.c:51:22)' will not be visible outside of this function
// CHECK-NEXT: {{.*}}.c:51:34: error: expression is not an integer constant expression
// CHECK-NEXT: {{^}}END{{$}}
