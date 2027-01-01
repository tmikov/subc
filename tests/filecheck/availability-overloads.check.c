// Which of the functions of an overload set is used is known when it is called: that one is judged,
// at the name. As in Clang nothing is said where the address of one of them is taken.
//
// RUN: { ! %subc --target=x86_64-linux-gnu -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

#define OVERLOADED __attribute__((overloadable))
int OVERLOADED f(int) __attribute__((deprecated("use long")));
int OVERLOADED f(long);
int OVERLOADED f(double) __attribute__((unavailable));

int calls(void) {
  return f(1) + f(1L) + (f)(1);
// CHECK: {{^}}{{.*}}availability-overloads.check.c:[[@LINE-1]]:10: warning: 'f' is deprecated: use long{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-overloads.check.c:[[@LINE-7]]:38: note: 'f' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-overloads.check.c:[[@LINE-3]]:26: warning: 'f' is deprecated: use long{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-overloads.check.c:[[@LINE-9]]:38: note: 'f' has been explicitly marked deprecated here{{$}}
}
int (*address)(int) = f;
int (*explicitly)(int) = &f;
int size = sizeof(f(1)) + sizeof(f(1.0));
// CHECK-NEXT: {{^}}{{.*}}availability-overloads.check.c:[[@LINE-1]]:19: warning: 'f' is deprecated: use long{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-overloads.check.c:[[@LINE-15]]:38: note: 'f' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-overloads.check.c:[[@LINE-3]]:34: error: 'f' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-overloads.check.c:[[@LINE-15]]:16: note: 'f' has been explicitly marked unavailable here{{$}}
int inDeprecated __attribute__((deprecated)) = sizeof(f(1));
int inUnavailable __attribute__((unavailable)) = sizeof(f(1.0));
// CHECK-NEXT: END
