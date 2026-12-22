// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 --target=x86_64-linux-gnu "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o; o -pedantic-errors; echo END; } | %filecheck %s

// Unary `*` of a pointer to `void` (any qualifiers): Clang's extension warning, except in an
// unevaluated operand and as the operand of `&` with no parentheses between them; and the
// unused `volatile void` lvalue at the left of a comma, which is not read.
// clang-format off
void *vp; const void *cvp; volatile void *vvp; const volatile void *cvvp; int i;
typedef void *VP; VP tvp;
void f1(int (*p)[((void)*vp, 1)], int (*q)[(*cvp, 2)], int (*r)[(*vvp, 2)], int (*t)[(*cvvp, 2)]);
void f2(int (*p)[sizeof(*vp)], __typeof__(*vp) *q, int (*r)[_Generic((*vp, 1), int: 1)]);
void f3(int (*p)[(&*vp, 1)], int (*q)[(&(*vp), 1)], int (*r)[(&*cvp, 1)],
        int (*t)[(&**(void **)vp, 1)]);
void f4(int (*p)[_Generic(1, int: 1, default: ((void)*vp, 2))], int (*q)[0 && (*vp, 1)]);
void f5(int (*p)[_Alignof(*vp)], int (*q)[(__extension__ *vp, 2)], int (*r)[(*tvp, 2)]);
void f6(int (*p)[((*vvp), 2)], int (*q)[(0, *vvp, 2)], int (*r)[(*vvp, *vvp, 2)]);
void f7(int (*p)[(1 ? *vvp : *vvp, 2)], int (*q)[(i ? *vp : *vvp, 2)],
        int (*r)[(i ? *vvp : *vp, 2)]);
void f8(int (*p)[(1 ? *vvp : (void)0, 2)], int (*q)[(*(volatile void *)vp, 2)],
        int (*r)[((void)*vvp, 2)]);
enum { E1 = ((void)*vp, 1), E2 = sizeof((void)*vp, 1) };
struct S { int bf : ((void)*vp, 1); };
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== {{$}}
// CHECK-NEXT: {{.*}}.c:9:25: warning: ISO C does not allow indirection on operand of type 'void *'
// CHECK-NEXT: {{.*}}.c:9:45: warning: ISO C does not allow indirection on operand of type 'const void *'
// CHECK-NEXT: {{.*}}.c:9:45: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:9:66: warning: ISO C does not allow indirection on operand of type 'volatile void *'
// CHECK-NEXT: {{.*}}.c:9:66: warning: expression result unused; assign into a variable to force a volatile load
// CHECK-NEXT: {{.*}}.c:9:87: warning: ISO C does not allow indirection on operand of type 'const volatile void *'
// CHECK-NEXT: {{.*}}.c:9:87: warning: expression result unused; assign into a variable to force a volatile load
// CHECK-NEXT: {{.*}}.c:11:19: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:11:42: warning: ISO C does not allow indirection on operand of type 'void *'
// CHECK-NEXT: {{.*}}.c:11:40: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:11:63: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:12:19: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:13:54: warning: ISO C does not allow indirection on operand of type 'void *'
// CHECK-NEXT: {{.*}}.c:13:80: warning: ISO C does not allow indirection on operand of type 'void *'
// CHECK-NEXT: {{.*}}.c:13:80: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:14:18: warning: '_Alignof' applied to an expression is a GNU extension
// CHECK-NEXT: {{.*}}.c:14:58: warning: ISO C does not allow indirection on operand of type 'void *'
// CHECK-NEXT: {{.*}}.c:14:58: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:14:78: warning: ISO C does not allow indirection on operand of type 'VP' (aka 'void *')
// CHECK-NEXT: {{.*}}.c:14:78: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:15:20: warning: ISO C does not allow indirection on operand of type 'volatile void *'
// CHECK-NEXT: {{.*}}.c:15:20: warning: expression result unused; assign into a variable to force a volatile load
// CHECK-NEXT: {{.*}}.c:15:45: warning: ISO C does not allow indirection on operand of type 'volatile void *'
// CHECK-NEXT: {{.*}}.c:15:42: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:15:45: warning: expression result unused; assign into a variable to force a volatile load
// CHECK-NEXT: {{.*}}.c:15:66: warning: ISO C does not allow indirection on operand of type 'volatile void *'
// CHECK-NEXT: {{.*}}.c:15:72: warning: ISO C does not allow indirection on operand of type 'volatile void *'
// CHECK-NEXT: {{.*}}.c:15:66: warning: expression result unused; assign into a variable to force a volatile load
// CHECK-NEXT: {{.*}}.c:15:72: warning: expression result unused; assign into a variable to force a volatile load
// CHECK-NEXT: {{.*}}.c:16:23: warning: ISO C does not allow indirection on operand of type 'volatile void *'
// CHECK-NEXT: {{.*}}.c:16:30: warning: ISO C does not allow indirection on operand of type 'volatile void *'
// CHECK-NEXT: {{.*}}.c:16:30: warning: expression result unused; assign into a variable to force a volatile load
// CHECK-NEXT: {{.*}}.c:16:55: warning: ISO C does not allow indirection on operand of type 'void *'
// CHECK-NEXT: {{.*}}.c:16:61: warning: ISO C does not allow indirection on operand of type 'volatile void *'
// CHECK-NEXT: {{.*}}.c:16:61: warning: expression result unused; assign into a variable to force a volatile load
// CHECK-NEXT: {{.*}}.c:17:23: warning: ISO C does not allow indirection on operand of type 'volatile void *'
// CHECK-NEXT: {{.*}}.c:17:30: warning: ISO C does not allow indirection on operand of type 'void *'
// CHECK-NEXT: {{.*}}.c:17:30: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:18:23: warning: ISO C does not allow indirection on operand of type 'volatile void *'
// CHECK-NEXT: {{.*}}.c:18:54: warning: ISO C does not allow indirection on operand of type 'volatile void *'
// CHECK-NEXT: {{.*}}.c:18:54: warning: expression result unused; assign into a variable to force a volatile load
// CHECK-NEXT: {{.*}}.c:19:25: warning: ISO C does not allow indirection on operand of type 'volatile void *'
// CHECK-NEXT: {{.*}}.c:20:20: warning: ISO C does not allow indirection on operand of type 'void *'
// CHECK-NEXT: {{.*}}.c:20:20: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:21:28: warning: ISO C does not allow indirection on operand of type 'void *'
// CHECK-NEXT: {{.*}}.c:21:28: error: expression is not an integer constant expression
// CHECK-NEXT: {{^}}== -pedantic-errors{{$}}
// CHECK-NEXT: {{.*}}.c:9:25: error: ISO C does not allow indirection on operand of type 'void *'
// CHECK-NEXT: {{.*}}.c:9:45: error: ISO C does not allow indirection on operand of type 'const void *'
// CHECK-NEXT: {{.*}}.c:9:45: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:9:66: error: ISO C does not allow indirection on operand of type 'volatile void *'
// CHECK-NEXT: {{.*}}.c:9:66: warning: expression result unused; assign into a variable to force a volatile load
// CHECK-NEXT: {{.*}}.c:9:87: error: ISO C does not allow indirection on operand of type 'const volatile void *'
// CHECK-NEXT: {{.*}}.c:9:87: warning: expression result unused; assign into a variable to force a volatile load
// CHECK-NEXT: {{.*}}.c:10:24: error: invalid application of 'sizeof' to a void type
// CHECK-NEXT: {{.*}}.c:11:19: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:11:42: error: ISO C does not allow indirection on operand of type 'void *'
// CHECK-NEXT: {{.*}}.c:11:40: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:11:63: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:12:19: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:13:54: error: ISO C does not allow indirection on operand of type 'void *'
// CHECK-NEXT: {{.*}}.c:13:80: error: ISO C does not allow indirection on operand of type 'void *'
// CHECK-NEXT: {{.*}}.c:13:80: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:14:18: error: '_Alignof' applied to an expression is a GNU extension
// CHECK-NEXT: {{.*}}.c:14:26: error: invalid application of 'alignof' to a void type
// CHECK-NEXT: {{.*}}.c:14:58: error: ISO C does not allow indirection on operand of type 'void *'
// CHECK-NEXT: {{.*}}.c:14:58: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:14:78: error: ISO C does not allow indirection on operand of type 'VP' (aka 'void *')
// CHECK-NEXT: {{.*}}.c:14:78: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:15:20: error: ISO C does not allow indirection on operand of type 'volatile void *'
// CHECK-NEXT: {{.*}}.c:15:20: warning: expression result unused; assign into a variable to force a volatile load
// CHECK-NEXT: {{.*}}.c:15:45: error: ISO C does not allow indirection on operand of type 'volatile void *'
// CHECK-NEXT: {{.*}}.c:15:42: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:15:45: warning: expression result unused; assign into a variable to force a volatile load
// CHECK-NEXT: {{.*}}.c:15:66: error: ISO C does not allow indirection on operand of type 'volatile void *'
// CHECK-NEXT: {{.*}}.c:15:72: error: ISO C does not allow indirection on operand of type 'volatile void *'
// CHECK-NEXT: {{.*}}.c:15:66: warning: expression result unused; assign into a variable to force a volatile load
// CHECK-NEXT: {{.*}}.c:15:72: warning: expression result unused; assign into a variable to force a volatile load
// CHECK-NEXT: {{.*}}.c:16:23: error: ISO C does not allow indirection on operand of type 'volatile void *'
// CHECK-NEXT: {{.*}}.c:16:30: error: ISO C does not allow indirection on operand of type 'volatile void *'
// CHECK-NEXT: {{.*}}.c:16:30: warning: expression result unused; assign into a variable to force a volatile load
// CHECK-NEXT: {{.*}}.c:16:55: error: ISO C does not allow indirection on operand of type 'void *'
// CHECK-NEXT: {{.*}}.c:16:61: error: ISO C does not allow indirection on operand of type 'volatile void *'
// CHECK-NEXT: {{.*}}.c:16:61: warning: expression result unused; assign into a variable to force a volatile load
// CHECK-NEXT: {{.*}}.c:17:23: error: ISO C does not allow indirection on operand of type 'volatile void *'
// CHECK-NEXT: {{.*}}.c:17:30: error: ISO C does not allow indirection on operand of type 'void *'
// CHECK-NEXT: {{.*}}.c:17:30: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:18:23: error: ISO C does not allow indirection on operand of type 'volatile void *'
// CHECK-NEXT: {{.*}}.c:18:54: error: ISO C does not allow indirection on operand of type 'volatile void *'
// CHECK-NEXT: {{.*}}.c:18:54: warning: expression result unused; assign into a variable to force a volatile load
// CHECK-NEXT: {{.*}}.c:19:25: error: ISO C does not allow indirection on operand of type 'volatile void *'
// CHECK-NEXT: {{.*}}.c:20:20: error: ISO C does not allow indirection on operand of type 'void *'
// CHECK-NEXT: {{.*}}.c:20:20: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:21:28: error: ISO C does not allow indirection on operand of type 'void *'
// CHECK-NEXT: {{.*}}.c:21:28: error: expression is not an integer constant expression
// CHECK-NEXT: {{^}}END{{$}}
