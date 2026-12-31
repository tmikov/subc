// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -isystem %S/Inputs/flow-system %s 2>&1 && echo END && ! %subc --target=x86_64-linux-gnu -fsyntax-only -isystem %S/Inputs/flow-system -w %s 2>&1 && echo END && ! %subc --target=x86_64-linux-gnu -fsyntax-only -isystem %S/Inputs/flow-system -Wsystem-headers %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The warnings that wait are dropped in a function whose name is in a system header, also after an
// error; with -Wsystem-headers it is as any other one, and with -w each function is as one there.
// What a macro of the header has in a function of the user is given.

#include <in-header.h>

// clang-format off
void f1(int n) { n = SHIFT(n); return; n = SHIFT(n); }
FIXED
#define NAME_ALONE
#include <in-header.h>
{ n = n << 40; return; n = n << 41; }
int bad = nowhere;
void f2(int n) { return; n = SHIFT(n); }
#define AFTER_ERROR
#include <in-header.h>
// CHECK-NOT: in-header.h:
// CHECK: {{^}}{{.*}}:[[@LINE-10]]:22: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}in-header.h:5:21: note: expanded from macro 'SHIFT'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:1: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}in-header.h:6:41: note: expanded from macro 'FIXED'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:11: error: use of undeclared identifier 'nowhere'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:30: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}in-header.h:5:21: note: expanded from macro 'SHIFT'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:11: error: use of undeclared identifier 'nowhere'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
// CHECK-NEXT: {{^}}{{.*}}in-header.h:8:9: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-21]]:22: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}in-header.h:5:21: note: expanded from macro 'SHIFT'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-22]]:1: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}in-header.h:6:41: note: expanded from macro 'FIXED'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-21]]:9: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-21]]:11: error: use of undeclared identifier 'nowhere'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-21]]:30: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}in-header.h:5:21: note: expanded from macro 'SHIFT'{{$}}
// CHECK-NEXT: {{^}}{{.*}}in-header.h:14:9: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}in-header.h:16:9: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}END{{$}}
