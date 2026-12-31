// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only -isystem %S/Inputs/flow-system %s 2>&1 && echo END && %subc --target=x86_64-linux-gnu -fsyntax-only -isystem %S/Inputs/flow-system -w %s 2>&1 && echo END && %subc --target=x86_64-linux-gnu -fsyntax-only -isystem %S/Inputs/flow-system -Wsystem-headers %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The end of a function whose name or whose `}` is in a system header: with -Wsystem-headers it is
// as that of any other one. With -w nothing is said.

// clang-format off
int in_user(int n) { }
#define NAME_ALONE
#include <no-return.h>
{ }
int macro(int n) { END
// CHECK: {{^}}{{.*}}:[[@LINE-5]]:22: warning: non-void function does not return a value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: warning: non-void function does not return a value{{$}}
// CHECK-NEXT: {{^}}{{.*}}no-return.h:2:13: note: expanded from macro 'END'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
// CHECK-NEXT: {{^}}END{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:22: warning: non-void function does not return a value{{$}}
// CHECK-NEXT: {{^}}{{.*}}no-return.h:1:38: warning: non-void function does not return a value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:3: warning: non-void function does not return a value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:20: warning: non-void function does not return a value{{$}}
// CHECK-NEXT: {{^}}{{.*}}no-return.h:2:13: note: expanded from macro 'END'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
