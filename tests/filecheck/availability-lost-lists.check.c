// A list with braces that gives an unavailable member a value: it is lost as a whole, but that of
// the object itself, so that an array does not get its bound from it and what follows in it is
// still checked.
//
// RUN: { ! %subc --target=x86_64-linux-gnu -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

struct T { int a; int b __attribute__((unavailable)); int c; };
struct Outer { struct T t; int d; };

struct T own = {1, 2, 3};
// CHECK: {{^}}{{.*}}availability-lost-lists.check.c:[[@LINE-1]]:20: error: 'b' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-lost-lists.check.c:[[@LINE-5]]:23: note: 'b' has been explicitly marked unavailable here{{$}}
struct T designated = {.b = 1, .c = "text"};
// CHECK-NEXT: {{^}}{{.*}}availability-lost-lists.check.c:[[@LINE-1]]:37: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'char[5]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-lost-lists.check.c:[[@LINE-2]]:37: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-lost-lists.check.c:[[@LINE-3]]:25: error: 'b' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-lost-lists.check.c:[[@LINE-10]]:23: note: 'b' has been explicitly marked unavailable here{{$}}
struct Outer nested = {{1, 2, 3}, 4};
// CHECK-NEXT: {{^}}{{.*}}availability-lost-lists.check.c:[[@LINE-1]]:28: error: 'b' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-lost-lists.check.c:[[@LINE-13]]:23: note: 'b' has been explicitly marked unavailable here{{$}}
struct Outer elided = {1, 2, 3, 4};
// CHECK-NEXT: {{^}}{{.*}}availability-lost-lists.check.c:[[@LINE-1]]:27: error: 'b' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-lost-lists.check.c:[[@LINE-16]]:23: note: 'b' has been explicitly marked unavailable here{{$}}
struct T array[] = {{1, 2}, {3}};
// CHECK-NEXT: {{^}}{{.*}}availability-lost-lists.check.c:[[@LINE-1]]:25: error: 'b' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-lost-lists.check.c:[[@LINE-19]]:23: note: 'b' has been explicitly marked unavailable here{{$}}
int size[sizeof(array) == 24 ? 1 : -1];
// CHECK-NEXT: {{^}}{{.*}}availability-lost-lists.check.c:[[@LINE-1]]:16: error: invalid application of 'sizeof' to an incomplete type 'struct T[]'{{$}}
struct T elidedArray[] = {1, 2, 3, 4};
// CHECK-NEXT: {{^}}{{.*}}availability-lost-lists.check.c:[[@LINE-1]]:30: error: 'b' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-lost-lists.check.c:[[@LINE-24]]:23: note: 'b' has been explicitly marked unavailable here{{$}}
int size2[sizeof(elidedArray) == 24 ? 1 : -1];
struct T notNamed[] = {{1}, {2}, {.c = 3}};
_Static_assert(sizeof(notNamed) == 36, "three elements");
void block(void) {
  struct T *literal = &(struct T){1, 2, 3};
// CHECK-NEXT: {{^}}{{.*}}availability-lost-lists.check.c:[[@LINE-1]]:38: error: 'b' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-lost-lists.check.c:[[@LINE-31]]:23: note: 'b' has been explicitly marked unavailable here{{$}}
  struct Outer nested2 = {.t = {.b = 1}, .t.a = 2};
// CHECK-NEXT: {{^}}{{.*}}availability-lost-lists.check.c:[[@LINE-1]]:34: error: 'b' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-lost-lists.check.c:[[@LINE-34]]:23: note: 'b' has been explicitly marked unavailable here{{$}}
  (void)sizeof((struct T){.b = 1});
// CHECK-NEXT: {{^}}{{.*}}availability-lost-lists.check.c:[[@LINE-1]]:28: error: 'b' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-lost-lists.check.c:[[@LINE-37]]:23: note: 'b' has been explicitly marked unavailable here{{$}}
}
// CHECK-NEXT: END
