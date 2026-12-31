// The attributes `nonnull` and `sentinel` with block pointers, which are pointers for the one and
// may be variadic for the other.
//
// RUN: { %subc --target=arm64-apple-macos -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

int f(void (^p)(void), int q) __attribute__((nonnull(1, 2)));
// CHECK: {{^}}{{.*}}call-attributes-blocks.check.c:[[@LINE-1]]:46: warning: 'nonnull' attribute only applies to pointer arguments{{$}}
int g(void (^p)(int *, int) __attribute__((nonnull(1, 2))));
// CHECK-NEXT: {{^}}{{.*}}call-attributes-blocks.check.c:[[@LINE-1]]:44: warning: 'nonnull' attribute only applies to pointer arguments{{$}}
int h(void (^p)(void) __attribute__((nonnull)));
void (^object1)(int, ...) __attribute__((sentinel));
void (^object2)(int) __attribute__((sentinel));
// CHECK-NEXT: {{^}}{{.*}}call-attributes-blocks.check.c:[[@LINE-1]]:37: warning: 'sentinel' attribute only supported for variadic blocks{{$}}
// CHECK-NEXT: END
