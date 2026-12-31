// The attribute `sentinel` where it is written, as Clang takes it: its arguments are integer
// constants, and it is only for what is called with more arguments than parameters.
//
// RUN: { ! %subc --target=x86_64-linux-gnu -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s

int n, g(int);
int right(int a, ...) __attribute__((sentinel, sentinel(1), sentinel(3, 1), sentinel()));

int first1(int a, ...) __attribute__((sentinel(-1)));
// CHECK: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-1]]:39: error: 'sentinel' parameter 1 less than zero{{$}}
int first2(int a, ...) __attribute__((sentinel(4294967296LL), sentinel(4294967295U)));
int first3(int a, ...) __attribute__((sentinel(n)));
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-1]]:39: error: 'sentinel' attribute requires parameter 1 to be an integer constant{{$}}
int first4(int a, ...) __attribute__((sentinel(1.0)));
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-1]]:39: error: 'sentinel' attribute requires parameter 1 to be an integer constant{{$}}
int first5(int a, ...) __attribute__((sentinel("x")));
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-1]]:39: error: 'sentinel' attribute requires parameter 1 to be an integer constant{{$}}
int first6(int a, ...) __attribute__((sentinel((char)-1)));
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-1]]:39: error: 'sentinel' parameter 1 less than zero{{$}}
int first7(int a, ...) __attribute__((sentinel(1 / 0)));
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-1]]:39: error: 'sentinel' attribute requires parameter 1 to be an integer constant{{$}}
int first8(int a, ...) __attribute__((sentinel(g(1, 2))));
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-1]]:53: error: too many arguments to function call, expected 1, have 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-18]]:8: note: 'g' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-3]]:39: error: 'sentinel' attribute requires parameter 1 to be an integer constant{{$}}
int first9(int a, ...) __attribute__((sentinel(undeclared)));
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-1]]:48: error: use of undeclared identifier 'undeclared'{{$}}
int second1(int a, ...) __attribute__((sentinel(1, 2)));
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-1]]:40: error: 'sentinel' parameter 2 not 0 or 1{{$}}
int second2(int a, ...) __attribute__((sentinel(1, -1)));
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-1]]:40: error: 'sentinel' parameter 2 not 0 or 1{{$}}
int second3(int a, ...) __attribute__((sentinel(-1, 2)));
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-1]]:40: error: 'sentinel' parameter 1 less than zero{{$}}
int second4(int a, ...) __attribute__((sentinel(1, n)));
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-1]]:40: error: 'sentinel' attribute requires parameter 2 to be an integer constant{{$}}
int second5(int a, ...) __attribute__((sentinel(0, 4294967296LL), sentinel(0, 4294967298LL)));
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-1]]:67: error: 'sentinel' parameter 2 not 0 or 1{{$}}
int third(int a, ...) __attribute__((sentinel(1, 0, 1)));
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-1]]:38: error: 'sentinel' attribute takes no more than 2 arguments{{$}}
// This one subc cannot compute.
int unknown(int a, ...) __attribute__((sentinel(__builtin_bitreverse8(1))));

int notVariadic(int a) __attribute__((sentinel));
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-1]]:39: warning: 'sentinel' attribute only supported for variadic functions{{$}}
int noPrototype() __attribute__((sentinel));
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-1]]:34: warning: 'sentinel' attribute requires named arguments{{$}}
int __attribute__((sentinel)) identifiers(p) int *p; { return 0; }
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-1]]:20: warning: 'sentinel' attribute only supported for variadic functions{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-2]]:31: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int (*object1)(int, ...) __attribute__((sentinel(1)));
int (*object2)(int) __attribute__((sentinel));
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-1]]:36: warning: 'sentinel' attribute only supported for variadic functions{{$}}
int object3 __attribute__((sentinel));
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-1]]:28: warning: 'sentinel' attribute only applies to functions, methods and blocks{{$}}
int (*object4[2])(int, ...) __attribute__((sentinel));
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-1]]:44: warning: 'sentinel' attribute only applies to functions, methods and blocks{{$}}
int parameters(
    int (*p)(int, ...) __attribute__((sentinel)),
    int (*q)(int) __attribute__((sentinel)),
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-1]]:34: warning: 'sentinel' attribute only supported for variadic functions{{$}}
    int r __attribute__((sentinel)));
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-1]]:26: warning: 'sentinel' attribute only applies to functions, methods and blocks{{$}}
typedef int Function(int, ...) __attribute__((sentinel));
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-1]]:47: warning: 'sentinel' attribute only applies to functions, methods and blocks{{$}}
struct Members {
  int (*m)(int, ...) __attribute__((sentinel));
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-1]]:37: warning: 'sentinel' attribute only applies to functions, methods and blocks{{$}}
};
struct __attribute__((sentinel)) Tag { int m; };
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-1]]:23: warning: 'sentinel' attribute only applies to functions, methods and blocks{{$}}
enum { CONSTANT __attribute__((sentinel)) };
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-1]]:32: warning: 'sentinel' attribute only applies to functions, methods and blocks{{$}}
void block(void) {
  extern int inBlock(int) __attribute__((sentinel));
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-1]]:42: warning: 'sentinel' attribute only supported for variadic functions{{$}}
  int (*local)(int, ...) __attribute__((sentinel));
  int other __attribute__((sentinel));
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-1]]:28: warning: 'sentinel' attribute only applies to functions, methods and blocks{{$}}
}
int defined(int a, ...) { return a; }
int defined(int a, ...) __attribute__((sentinel));
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-1]]:40: warning: attribute declaration must precede definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel-declarations.check.c:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: END
