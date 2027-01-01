// Warnings about the operand of a `sizeof` inside the operand of another one that is evaluated,
// which Clang builds twice: it gives them twice.
//
// RUN: { %subc --target=x86_64-linux-gnu -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s
// RUN: { %subc --target=arm64-apple-macos -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s

int ints[4], *p;
unsigned long size;

void again(int n, int array[3]) {
  size = sizeof(int[n + sizeof(array)]);
// CHECK: {{^}}{{.*}}sizeof-again.check.c:[[@LINE-1]]:31: warning: sizeof on array function parameter will return size of 'int *' instead of 'int[3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-again.check.c:[[@LINE-3]]:23: note: declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-again.check.c:[[@LINE-3]]:31: warning: sizeof on array function parameter will return size of 'int *' instead of 'int[3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-again.check.c:[[@LINE-5]]:23: note: declared here{{$}}
  size = sizeof(int[n + sizeof(ints + 1)]);
// CHECK-NEXT: {{^}}{{.*}}sizeof-again.check.c:[[@LINE-1]]:37: warning: sizeof on pointer operation will return size of 'int *' instead of 'int[4]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-again.check.c:[[@LINE-2]]:37: warning: sizeof on pointer operation will return size of 'int *' instead of 'int[4]'{{$}}
  size = sizeof(int[n + sizeof(1 + ints)]);
// CHECK-NEXT: {{^}}{{.*}}sizeof-again.check.c:[[@LINE-1]]:34: warning: sizeof on pointer operation will return size of 'int *' instead of 'int[4]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-again.check.c:[[@LINE-2]]:34: warning: sizeof on pointer operation will return size of 'int *' instead of 'int[4]'{{$}}
  size = sizeof(int[n + sizeof(ints) / sizeof(short)]);
// CHECK-NEXT: {{^}}{{.*}}sizeof-again.check.c:[[@LINE-1]]:38: warning: expression does not compute the number of elements in this array; element type is 'int', not 'short'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-again.check.c:[[@LINE-17]]:5: note: array 'ints' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-again.check.c:[[@LINE-3]]:38: note: place parentheses around the 'sizeof(short)' expression to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-again.check.c:[[@LINE-4]]:38: warning: expression does not compute the number of elements in this array; element type is 'int', not 'short'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-again.check.c:[[@LINE-20]]:5: note: array 'ints' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-again.check.c:[[@LINE-6]]:38: note: place parentheses around the 'sizeof(short)' expression to silence this warning{{$}}
  size = sizeof(int[n + sizeof(p) / sizeof(*p)]);
// CHECK-NEXT: {{^}}{{.*}}sizeof-again.check.c:[[@LINE-1]]:35: warning: 'sizeof (p)' will return the size of the pointer, not the array itself{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-again.check.c:[[@LINE-24]]:15: note: pointer 'p' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-again.check.c:[[@LINE-3]]:35: warning: 'sizeof (p)' will return the size of the pointer, not the array itself{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-again.check.c:[[@LINE-26]]:15: note: pointer 'p' declared here{{$}}
  size = sizeof(int[n + *(int *)0]);
  __typeof__(int[n + sizeof(array)]) once;
// CHECK-NEXT: {{^}}{{.*}}sizeof-again.check.c:[[@LINE-1]]:28: warning: sizeof on array function parameter will return size of 'int *' instead of 'int[3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-again.check.c:[[@LINE-27]]:23: note: declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-again.check.c:[[@LINE-4]]:25: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-again.check.c:[[@LINE-5]]:25: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  (void)once;
}

void notAgain(int n, int array[3]) {
  int bound[n + sizeof(array)];
// CHECK-NEXT: {{^}}{{.*}}sizeof-again.check.c:[[@LINE-1]]:23: warning: sizeof on array function parameter will return size of 'int *' instead of 'int[3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-again.check.c:[[@LINE-3]]:26: note: declared here{{$}}
  size = sizeof(sizeof(array));
// CHECK-NEXT: {{^}}{{.*}}sizeof-again.check.c:[[@LINE-1]]:23: warning: sizeof on array function parameter will return size of 'int *' instead of 'int[3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-again.check.c:[[@LINE-6]]:26: note: declared here{{$}}
  size = sizeof(int[sizeof(ints + 1)]);
// CHECK-NEXT: {{^}}{{.*}}sizeof-again.check.c:[[@LINE-1]]:33: warning: sizeof on pointer operation will return size of 'int *' instead of 'int[4]'{{$}}
  size = sizeof(sizeof(p) / sizeof(*p));
// CHECK-NEXT: {{^}}{{.*}}sizeof-again.check.c:[[@LINE-1]]:27: warning: 'sizeof (p)' will return the size of the pointer, not the array itself{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-again.check.c:[[@LINE-47]]:15: note: pointer 'p' declared here{{$}}
  (void)bound;
}
// CHECK-NEXT: END
