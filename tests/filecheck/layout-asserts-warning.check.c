// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only -Xsubc-layout-asserts %s 2>&1 && echo "exit status 0"; } | %filecheck %s

// A warning does not stop the layout assertions, nor change the exit status.

struct S { int a; };
int t[];
// CHECK: :[[@LINE-1]]:5: warning: tentative array definition assumed to have one element
// CHECK: # 1 "subc-assertions"
// CHECK-NEXT: _Static_assert(sizeof(struct S) == 4, "sizeof struct S");
// CHECK-NEXT: _Static_assert(_Alignof(struct S) == 4, "_Alignof struct S");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct S, a) == 0, "offsetof struct S a");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct S *)0)->a), int), "type struct S a");
// CHECK-NEXT: extern __typeof__(int[1]) t; /* type t */
// CHECK-NEXT: exit status 0
