// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -isystem %S/Inputs/body-waiting/sys -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^In file|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=x86_64-linux-gnu -w -fsyntax-only -isystem %S/Inputs/body-waiting/sys -Xsubc-parse-bodies %s 2>&1; } | { ! grep 'warning:\|declared here\|expanded'; }

#include <sys.h>

// What the place of a warning decides, a system header, an included file, a macro, is decided when
// the warning is reported, at the end of the body. Here the last one ends with the file.
// clang-format off
int arr[4];
#define SHIFT(x) ((x) << 40)

void f(int i) {
  i = SYS_SHIFT(i);
  i = SHIFT(i);
#include "Inputs/body-waiting/part.h"
  i = 1.5;
}
// CHECK: {{.*}}:[[@LINE-2]]:7: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{.*}}:[[@LINE-6]]:7: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{.*}}/Inputs/body-waiting/sys/sys.h:3:27: note: expanded from macro 'SYS_SHIFT'{{$}}
// CHECK-NEXT: {{.*}}:[[@LINE-7]]:7: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{.*}}:[[@LINE-12]]:23: note: expanded from macro 'SHIFT'{{$}}
// CHECK-NEXT: In file included from {{.*}}:[[@LINE-8]]:{{$}}
// CHECK-NEXT: {{.*}}/Inputs/body-waiting/part.h:1:7: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{.*}}/Inputs/body-waiting/part.h:2:1: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{.*}}:[[@LINE-17]]:1: note: array 'arr' declared here{{$}}
// And of the next function, which has no end.
// CHECK-NEXT: {{.*}}:[[@LINE+6]]:13: error: expected '}'{{$}}
// CHECK-NEXT: {{.*}}:[[@LINE+4]]:15: note: to match this '{'{{$}}
// CHECK-NEXT: {{.*}}:[[@LINE+4]]:9: warning: remainder by zero is undefined{{$}}
// CHECK-NEXT: {{^}}END{{$}}

void g(int i) {
  i = i % 0;
