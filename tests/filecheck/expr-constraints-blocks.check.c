// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=arm64-apple-macos; o --target=x86_64-apple-macos; echo END; } | %filecheck %s

// Block pointers on the Darwin targets: the assignment conversion (compatible blocks, `void *`
// either way, a null pointer constant, everything else an error), comparisons (`comparison of
// distinct block types`), the conditional operator's composite and mismatch, calls of a block
// pointer (`too few arguments to block call`, the arguments converted without a note), and `*`.
// clang-format off
typedef void (^B)(int);
B b; int (^bi)(int); void (^bc)(const int); void (^bk)(); void *v; const void *cv; int *ip;
void (*fp)(int); int i;
int c1 = sizeof(b = bc);
int c2 = sizeof(b = bk);
int c3 = sizeof(b = bi);
int c4 = sizeof(v = b);
int c5 = sizeof(cv = b);
int c6 = sizeof(ip = b);
int c7 = sizeof(fp = b);
int c8 = sizeof(i = b);
int c9 = sizeof(b = v);
int c10 = sizeof(b = cv);
int c11 = sizeof(b = ip);
int c12 = sizeof(b = fp);
int c13 = sizeof(b = 0);
int c14 = sizeof(b = (void *)0);
int c15 = sizeof(b = 1);
_Bool e1 = b;
int d1 = sizeof(b == bc);
int d2 = sizeof(b == 0);
int d3 = sizeof(b == v);
int d4 = sizeof(b == fp);
int d5 = sizeof(b == bi);
int d6 = sizeof(b == ip);
int d7 = sizeof(b < b);
int d8 = sizeof(b + 1);
int d9 = sizeof(b == 1);
int d10 = sizeof(!b);
int d11 = sizeof(b && 1);
int d12 = sizeof(*b);
int d13 = sizeof(b(1));
int d14 = sizeof(bi(2));
int d15 = sizeof(b());
int d16 = sizeof(b(1, 2));
int d17 = sizeof(b(ip));
typedef __typeof__(i ? b : bc) T1; typedef struct Z T1;
typedef __typeof__(i ? b : bi) T2; typedef struct Z T2;
typedef __typeof__(i ? b : v) T3; typedef struct Z T3;
typedef __typeof__(i ? b : 0) T4; typedef struct Z T4;
typedef __typeof__(bi(2)) T5; typedef struct Z T5;
int d18 = sizeof(i ? b : ip);
int d19 = sizeof((long)b);
int d20 = sizeof((B)1);
int d21 = sizeof((double)b);
int d22 = sizeof((B)1.0);
void fb(B); int d23 = sizeof(fb(bi));
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:11:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:12:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:13:19: error: incompatible block pointer types assigning to 'B' (aka 'void (^)(int)') from 'int (^)(int)'
// CHECK-NEXT: {{.*}}.c:14:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:15:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:16:20: error: assigning to 'int *' from incompatible type 'B' (aka 'void (^)(int)')
// CHECK-NEXT: {{.*}}.c:17:20: error: assigning to 'void (*)(int)' from incompatible type 'B' (aka 'void (^)(int)')
// CHECK-NEXT: {{.*}}.c:18:19: error: assigning to 'int' from incompatible type 'B' (aka 'void (^)(int)')
// CHECK-NEXT: {{.*}}.c:19:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:20:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:21:20: error: assigning to 'B' (aka 'void (^)(int)') from incompatible type 'int *'
// CHECK-NEXT: {{.*}}.c:22:20: error: assigning to 'B' (aka 'void (^)(int)') from incompatible type 'void (*)(int)'
// CHECK-NEXT: {{.*}}.c:23:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:24:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:25:20: error: invalid block pointer conversion assigning to 'B' (aka 'void (^)(int)') from 'int'
// CHECK-NEXT: {{.*}}.c:26:7: error: initializing '_Bool' with an expression of incompatible type 'B' (aka 'void (^)(int)')
// CHECK-NEXT: {{.*}}.c:30:19: error: comparison of distinct block types ('B' (aka 'void (^)(int)') and 'void (*)(int)')
// CHECK-NEXT: {{.*}}.c:31:19: error: comparison of distinct block types ('B' (aka 'void (^)(int)') and 'int (^)(int)')
// CHECK-NEXT: {{.*}}.c:32:19: error: comparison of distinct block types ('B' (aka 'void (^)(int)') and 'int *')
// CHECK-NEXT: {{.*}}.c:33:19: error: invalid operands to binary expression ('B' (aka 'void (^)(int)') and 'B')
// CHECK-NEXT: {{.*}}.c:34:19: error: invalid operands to binary expression ('B' (aka 'void (^)(int)') and 'int')
// CHECK-NEXT: {{.*}}.c:35:19: error: invalid operands to binary expression ('B' (aka 'void (^)(int)') and 'int')
// CHECK-NEXT: {{.*}}.c:38:18: error: indirection requires pointer operand ('B' (aka 'void (^)(int)') invalid)
// CHECK-NEXT: {{.*}}.c:41:20: error: too few arguments to block call, expected 1, have 0
// CHECK-NEXT: {{.*}}.c:42:23: error: too many arguments to block call, expected 1, have 2
// CHECK-NEXT: {{.*}}.c:43:20: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'int'; dereference with *
// CHECK-NEXT: {{.*}}.c:44:53: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? b : bc)' (aka 'void (^)(int)'))
// CHECK-NEXT: {{.*}}.c:44:32: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:45:22: warning: pointer type mismatch ('B' (aka 'void (^)(int)') and 'int (^)(int)')
// CHECK-NEXT: {{.*}}.c:45:53: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? b : bi)' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:45:32: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:46:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? b : v)' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:46:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:47:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? b : 0)' (aka 'void (^)(int)'))
// CHECK-NEXT: {{.*}}.c:47:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:48:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (bi(2))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:48:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:49:20: error: incompatible operand types ('B' (aka 'void (^)(int)') and 'int *')
// CHECK-NEXT: {{.*}}.c:52:26: error: pointer cannot be cast to type 'double'
// CHECK-NEXT: {{.*}}.c:53:21: error: operand of type 'double' cannot be cast to a pointer type
// CHECK-NEXT: {{.*}}.c:54:33: error: incompatible block pointer types passing 'int (^)(int)' to parameter of type 'B' (aka 'void (^)(int)')
// CHECK-NEXT: {{.*}}.c:54:10: note: passing argument to parameter here
// CHECK-NEXT: {{^}}== --target=x86_64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:11:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:12:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:13:19: error: incompatible block pointer types assigning to 'B' (aka 'void (^)(int)') from 'int (^)(int)'
// CHECK-NEXT: {{.*}}.c:14:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:15:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:16:20: error: assigning to 'int *' from incompatible type 'B' (aka 'void (^)(int)')
// CHECK-NEXT: {{.*}}.c:17:20: error: assigning to 'void (*)(int)' from incompatible type 'B' (aka 'void (^)(int)')
// CHECK-NEXT: {{.*}}.c:18:19: error: assigning to 'int' from incompatible type 'B' (aka 'void (^)(int)')
// CHECK-NEXT: {{.*}}.c:19:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:20:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:21:20: error: assigning to 'B' (aka 'void (^)(int)') from incompatible type 'int *'
// CHECK-NEXT: {{.*}}.c:22:20: error: assigning to 'B' (aka 'void (^)(int)') from incompatible type 'void (*)(int)'
// CHECK-NEXT: {{.*}}.c:23:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:24:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:25:20: error: invalid block pointer conversion assigning to 'B' (aka 'void (^)(int)') from 'int'
// CHECK-NEXT: {{.*}}.c:26:7: error: initializing '_Bool' with an expression of incompatible type 'B' (aka 'void (^)(int)')
// CHECK-NEXT: {{.*}}.c:30:19: error: comparison of distinct block types ('B' (aka 'void (^)(int)') and 'void (*)(int)')
// CHECK-NEXT: {{.*}}.c:31:19: error: comparison of distinct block types ('B' (aka 'void (^)(int)') and 'int (^)(int)')
// CHECK-NEXT: {{.*}}.c:32:19: error: comparison of distinct block types ('B' (aka 'void (^)(int)') and 'int *')
// CHECK-NEXT: {{.*}}.c:33:19: error: invalid operands to binary expression ('B' (aka 'void (^)(int)') and 'B')
// CHECK-NEXT: {{.*}}.c:34:19: error: invalid operands to binary expression ('B' (aka 'void (^)(int)') and 'int')
// CHECK-NEXT: {{.*}}.c:35:19: error: invalid operands to binary expression ('B' (aka 'void (^)(int)') and 'int')
// CHECK-NEXT: {{.*}}.c:38:18: error: indirection requires pointer operand ('B' (aka 'void (^)(int)') invalid)
// CHECK-NEXT: {{.*}}.c:41:20: error: too few arguments to block call, expected 1, have 0
// CHECK-NEXT: {{.*}}.c:42:23: error: too many arguments to block call, expected 1, have 2
// CHECK-NEXT: {{.*}}.c:43:20: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'int'; dereference with *
// CHECK-NEXT: {{.*}}.c:44:53: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? b : bc)' (aka 'void (^)(int)'))
// CHECK-NEXT: {{.*}}.c:44:32: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:45:22: warning: pointer type mismatch ('B' (aka 'void (^)(int)') and 'int (^)(int)')
// CHECK-NEXT: {{.*}}.c:45:53: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? b : bi)' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:45:32: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:46:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? b : v)' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:46:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:47:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? b : 0)' (aka 'void (^)(int)'))
// CHECK-NEXT: {{.*}}.c:47:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:48:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (bi(2))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:48:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:49:20: error: incompatible operand types ('B' (aka 'void (^)(int)') and 'int *')
// CHECK-NEXT: {{.*}}.c:52:26: error: pointer cannot be cast to type 'double'
// CHECK-NEXT: {{.*}}.c:53:21: error: operand of type 'double' cannot be cast to a pointer type
// CHECK-NEXT: {{.*}}.c:54:33: error: incompatible block pointer types passing 'int (^)(int)' to parameter of type 'B' (aka 'void (^)(int)')
// CHECK-NEXT: {{.*}}.c:54:10: note: passing argument to parameter here
// CHECK-NEXT: {{^}}END{{$}}
