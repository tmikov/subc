// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -pedantic -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -pedantic -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A pointer to an atomic `void`, which GCC has and Clang 18 does not: it is dereferenced,
// subscripted and added to as a `void *`, with the diagnostics Clang gives for that.
// clang-format off
extern _Atomic void *av; extern volatile _Atomic void *vav; extern int ni;
struct S { int a[4]; }; extern struct S s; extern int na[4];
int a1 = sizeof(av + 1);
// CHECK: {{.*}}.c:[[@LINE-1]]:20: warning: arithmetic on a pointer to void is a GNU extension{{$}}
int a2 = sizeof(1 + av);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:19: warning: arithmetic on a pointer to void is a GNU extension{{$}}
int a3 = sizeof(av - 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:20: warning: arithmetic on a pointer to void is a GNU extension{{$}}
int a4 = sizeof(av - av);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:20: warning: arithmetic on pointers to void is a GNU extension{{$}}
int a5 = sizeof(av++);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:19: warning: arithmetic on a pointer to void is a GNU extension{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:16: warning: expression with side effects has no effect in an unevaluated context{{$}}
int a6 = sizeof(av += 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:20: warning: arithmetic on a pointer to void is a GNU extension{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:16: warning: expression with side effects has no effect in an unevaluated context{{$}}
int a7 = __builtin_choose_expr(1, 1, (av[1], 1));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: warning: subscript of a pointer to void is a GNU extension{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:43: warning: left operand of comma operator has no effect{{$}}
int a8 = __builtin_choose_expr(1, 1, ((void)*av, 1));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:45: warning: ISO C does not allow indirection on operand of type '_Atomic(void) *'{{$}}
int a9 = __builtin_choose_expr(1, 1, (*vav, 1));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:39: warning: ISO C does not allow indirection on operand of type 'volatile _Atomic(void) *'{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:39: warning: expression result unused; assign into a variable to force a volatile load{{$}}
int a10 = __builtin_choose_expr(1, 1, (*av, 1));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:40: warning: ISO C does not allow indirection on operand of type '_Atomic(void) *'{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:40: warning: left operand of comma operator has no effect{{$}}
int b1 = __builtin_choose_expr(1, 1, *av = 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:38: warning: ISO C does not allow indirection on operand of type '_Atomic(void) *'{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:42: error: incomplete type '_Atomic(void)' is not assignable{{$}}
int b2 = __builtin_choose_expr(1, 1, *av + 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:38: warning: ISO C does not allow indirection on operand of type '_Atomic(void) *'{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:42: error: invalid operands to binary expression ('_Atomic(void)' and 'int'){{$}}
int b3 = __builtin_choose_expr(1, 1, 1 ? *av : ni);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: warning: ISO C does not allow indirection on operand of type '_Atomic(void) *'{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:42: warning: C99 forbids conditional expressions with only one void side{{$}}
int b4 = *av;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: warning: ISO C does not allow indirection on operand of type '_Atomic(void) *'{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:5: error: initializing 'int' with an expression of incompatible type '_Atomic(void)'{{$}}
int b5 = __builtin_choose_expr(1, 1, &*av == av);
_Static_assert((long)((_Atomic void *)8 + 4) == 12, "");
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: warning: arithmetic on a pointer to void is a GNU extension{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:16: note: this conversion is not allowed in a constant expression{{$}}
_Static_assert((char *)((_Atomic void *)na + 4) == (char *)&na[1], "");
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:44: warning: arithmetic on a pointer to void is a GNU extension{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:25: note: this conversion is not allowed in a constant expression{{$}}
_Atomic void *c1 = (_Atomic void *)na + 4;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:39: warning: arithmetic on a pointer to void is a GNU extension{{$}}
char *c2 = (char *)&((_Atomic void *)na)[17];
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: warning: subscript of a pointer to void is a GNU extension{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:20: warning: ISO C forbids taking the address of an expression of type 'void'{{$}}
int c3 = ((void)&((_Atomic void *)na)[17], 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:38: warning: subscript of a pointer to void is a GNU extension{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:17: warning: ISO C forbids taking the address of an expression of type 'void'{{$}}
int c4 = (*(_Atomic void *)na, 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:11: warning: ISO C does not allow indirection on operand of type '_Atomic(void) *'{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:11: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:30: error: initializer element is not a compile-time constant{{$}}
int c5 = ((void)(((_Atomic void *)na)[17], 1), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:38: warning: subscript of a pointer to void is a GNU extension{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:41: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:35: warning: array index 17 is past the end of the array (that has type 'int[4]', cast to '_Atomic(void) *'){{$}}
// CHECK-NEXT: {{.*}}.c:8:{{[0-9]+}}: note: array 'na' declared here{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-5]]:46: error: initializer element is not a compile-time constant{{$}}
int c6 = ((void)(((_Atomic void *)na)[15], 1), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:38: warning: subscript of a pointer to void is a GNU extension{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:41: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:46: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: END
