// The attributes `nonnull` and `returns_nonnull` where they are written, as Clang takes them: the
// arguments of `nonnull` are integer constants, each the number of a parameter that is a pointer.
//
// RUN: { ! %subc --target=x86_64-linux-gnu -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s

int n, g(int);
#define NONNULL __attribute__((nonnull))
#define NONNULL1 __attribute__((nonnull(1)))
typedef union { int *p; long l; } Transparent __attribute__((transparent_union));
typedef union { long l; double d; } NoPointer __attribute__((transparent_union));
typedef union { int *p; long l; } Union;
int right(int *p, int q, int *r) __attribute__((nonnull, nonnull(1), nonnull(3, 1), nonnull()));

// The numbers.
int bounds1(int *p, int *q) __attribute__((nonnull(1, 3)));
// CHECK: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:44: error: 'nonnull' attribute parameter 2 is out of bounds{{$}}
int bounds2(int *p) __attribute__((nonnull(0)));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:36: error: 'nonnull' attribute parameter 1 is out of bounds{{$}}
int bounds3(int *p) __attribute__((nonnull(-1)));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:36: error: 'nonnull' attribute parameter 1 is out of bounds{{$}}
int bounds4(int *p) __attribute__((nonnull(4294967297LL)));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:36: error: 'nonnull' attribute parameter 1 is out of bounds{{$}}
int bounds5(int *p) __attribute__((nonnull(1), nonnull(1, 2), nonnull(3)));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:48: error: 'nonnull' attribute parameter 2 is out of bounds{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-2]]:63: error: 'nonnull' attribute parameter 1 is out of bounds{{$}}
int bounds6(int *p) __attribute__((nonnull(2147483647 + 1)));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:36: error: 'nonnull' attribute parameter 1 is out of bounds{{$}}
int bounds7(int *p, ...) __attribute__((nonnull(3, 4294967295, -1), nonnull(0)));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:69: error: 'nonnull' attribute parameter 1 is out of bounds{{$}}
int constant1(int *p) __attribute__((nonnull(n)));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:38: error: 'nonnull' attribute requires parameter 1 to be an integer constant{{$}}
int constant2(int *p) __attribute__((nonnull(1, 1.0)));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:38: error: 'nonnull' attribute requires parameter 2 to be an integer constant{{$}}
int constant3(int *p) __attribute__((nonnull("x")));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:38: error: 'nonnull' attribute requires parameter 1 to be an integer constant{{$}}
int constant4(int *p) __attribute__((nonnull(1 / 0)));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:38: error: 'nonnull' attribute requires parameter 1 to be an integer constant{{$}}
int constant5(int *p) __attribute__((nonnull((int *)0)));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:38: error: 'nonnull' attribute requires parameter 1 to be an integer constant{{$}}
int constant6(int *p) __attribute__((nonnull(1 + 0 * n)));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:38: error: 'nonnull' attribute requires parameter 1 to be an integer constant{{$}}
int constant7(int *p) __attribute__((nonnull(undeclared)));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:46: error: use of undeclared identifier 'undeclared'{{$}}
int constant8(int *p) __attribute__((nonnull(1 + g(1, 2))));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:55: error: too many arguments to function call, expected 1, have 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-40]]:8: note: 'g' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-3]]:38: error: 'nonnull' attribute requires parameter 1 to be an integer constant{{$}}
int constant9(int *p) __attribute__((nonnull(sizeof(g(1, 2)))));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:58: error: too many arguments to function call, expected 1, have 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-44]]:8: note: 'g' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-3]]:38: error: 'nonnull' attribute requires parameter 1 to be an integer constant{{$}}
int constant10(int *p) __attribute__((nonnull(1 ? 1 : 2, sizeof(char), (int)1.5)));
// This one subc cannot compute.
int unknown(int *p) __attribute__((nonnull(__builtin_bitreverse8(128))));

// What is a pointer.
int pointer1(int *p, int q) __attribute__((nonnull(2)));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:44: warning: 'nonnull' attribute only applies to pointer arguments{{$}}
int pointer2(int p) __attribute__((nonnull));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:36: warning: 'nonnull' attribute applied to function with no pointer arguments{{$}}
int pointer3(int p, int q) __attribute__((nonnull(1, 2)));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:43: warning: 'nonnull' attribute only applies to pointer arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-2]]:43: warning: 'nonnull' attribute only applies to pointer arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-3]]:43: warning: 'nonnull' attribute applied to function with no pointer arguments{{$}}
int pointer4(void) __attribute__((nonnull));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:35: warning: 'nonnull' attribute applied to function with no pointer arguments{{$}}
int pointer5(int p, ...) __attribute__((nonnull));
int pointer6(int p) NONNULL;
int pointer7(int p) NONNULL1;
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:21: warning: 'nonnull' attribute only applies to pointer arguments{{$}}
int pointer8(Transparent u, NoPointer v, Union w) __attribute__((nonnull(1, 2, 3)));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:66: warning: 'nonnull' attribute only applies to pointer arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-2]]:66: warning: 'nonnull' attribute only applies to pointer arguments{{$}}
int pointer9(NoPointer u, Union v) __attribute__((nonnull));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:51: warning: 'nonnull' attribute applied to function with no pointer arguments{{$}}
int pointer10(int p[3], int q(void)) __attribute__((nonnull(1, 2)));
int __attribute__((nonnull)) pointer11(int *p), pointer12(int p);
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:20: warning: 'nonnull' attribute applied to function with no pointer arguments{{$}}

// Parameters.
int parameter1(int *p __attribute__((nonnull)), int q __attribute__((nonnull)));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:70: warning: 'nonnull' attribute only applies to pointer arguments{{$}}
int parameter2(int *p __attribute__((nonnull(1))), int *q __attribute__((nonnull(n))));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:38: warning: 'nonnull' attribute when used on parameters takes no arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-2]]:74: warning: 'nonnull' attribute when used on parameters takes no arguments{{$}}
int parameter3(int (*p)(int *, int) __attribute__((nonnull(1), nonnull(2), nonnull(3))));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:64: warning: 'nonnull' attribute only applies to pointer arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-2]]:76: error: 'nonnull' attribute parameter 1 is out of bounds{{$}}
int parameter4(int p(int) __attribute__((nonnull(1))), int (*q)() __attribute__((nonnull(1))));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:42: warning: 'nonnull' attribute only applies to pointer arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-2]]:42: warning: 'nonnull' attribute applied to function with no pointer arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-3]]:82: error: 'nonnull' attribute parameter 1 is out of bounds{{$}}
int parameter5(int p[2] __attribute__((nonnull)), int q(void) __attribute__((nonnull)));
int parameter6(int (**p)(int *) __attribute__((nonnull(1))), Transparent q NONNULL, Union r NONNULL);
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:48: warning: 'nonnull' attribute when used on parameters takes no arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-2]]:93: warning: 'nonnull' attribute only applies to pointer arguments{{$}}

// What else it can be on.
int noPrototype() __attribute__((nonnull));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:34: warning: 'nonnull' attribute only applies to functions, methods, and parameters{{$}}
typedef int Function(int *) __attribute__((nonnull));
int (*object)(int *) __attribute__((nonnull(5)));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:37: error: 'nonnull' attribute parameter 1 is out of bounds{{$}}
struct Members {
  int (*m)(int *) __attribute__((nonnull));
};
struct __attribute__((nonnull)) Tag { int m; };
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:23: warning: 'nonnull' attribute only applies to functions, methods, and parameters{{$}}
int __attribute__((nonnull(1))) identifiers1(p) int *p; { return 0; }
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:33: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int __attribute__((nonnull(2))) identifiers2(p) int *p; { return 0; }
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:20: error: 'nonnull' attribute parameter 1 is out of bounds{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-2]]:33: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int __attribute__((nonnull)) identifiers3(p) int p; { return 0; }
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:20: warning: 'nonnull' attribute applied to function with no pointer arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-2]]:30: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void block(void) {
  extern int inBlock(int) __attribute__((nonnull));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:42: warning: 'nonnull' attribute applied to function with no pointer arguments{{$}}
}

int *result1(void) __attribute__((returns_nonnull));
int result2(void) __attribute__((returns_nonnull));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:34: warning: 'returns_nonnull' attribute only applies to return values that are pointers{{$}}
Transparent result3(void) __attribute__((returns_nonnull));
Union result4(void) __attribute__((returns_nonnull));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:36: warning: 'returns_nonnull' attribute only applies to return values that are pointers{{$}}
int *(*result5)(void) __attribute__((returns_nonnull));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:38: warning: 'returns_nonnull' attribute only applies to Objective-C methods and functions{{$}}
int *result6(void) __attribute__((returns_nonnull(1)));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:35: error: 'returns_nonnull' attribute takes no arguments{{$}}
int *defined(int *p) { return p; }
int *defined(int *p) __attribute__((nonnull, returns_nonnull, nonnull(1)));
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-1]]:37: warning: attribute declaration must precede definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-3]]:6: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-3]]:46: warning: attribute declaration must precede definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-5]]:6: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-5]]:63: warning: attribute declaration must precede definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-declarations.check.c:[[@LINE-7]]:6: note: previous definition is here{{$}}
// CHECK-NEXT: END
