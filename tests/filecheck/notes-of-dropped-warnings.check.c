// RUN: { %subc -fsyntax-only --target=x86_64-linux-gnu -isystem %S/Inputs/dropped-notes %s 2>&1; echo status=$?; } | %filecheck %s
// RUN: %subc -w -fsyntax-only --target=x86_64-linux-gnu -isystem %S/Inputs/dropped-notes %s 2>&1 | { ! grep .; }

// The notes of a warning that is dropped, by -w or by its place in a system header, are dropped
// too, though they are reported on their own.

#include <sys.h>
// CHECK-NOT: s_proto
// CHECK-NOT: conflicting prototype
int proto(int, char *);
int proto();
// CHECK: :[[@LINE-1]]:5: warning: a function declaration without a prototype
// CHECK: :[[@LINE-3]]:5: note: conflicting prototype is here
int free(int);
// CHECK: :[[@LINE-1]]:5: warning: incompatible redeclaration of library function 'free'
// CHECK: :[[@LINE-2]]:5: note: 'free' is a builtin with type 'void (void *)'
union __attribute__((transparent_union)) U {
  int a;
  char b[2];
};
// CHECK: :[[@LINE-2]]:8: warning: size of field 'b'
// CHECK: :[[@LINE-4]]:7: note: size of first field is 32 bits
struct T {
  int a;
};
struct __attribute__((packed)) T;
// CHECK: :[[@LINE-1]]:23: warning: attribute declaration must precede definition
// CHECK: :[[@LINE-5]]:8: note: previous definition is here
void defined(void) {}
void defined(void) __attribute__((section("x")));
// CHECK: :[[@LINE-1]]:35: warning: attribute declaration must precede definition
// CHECK: :[[@LINE-3]]:6: note: previous definition is here
// CHECK: status=0
