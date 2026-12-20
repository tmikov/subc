// RUN: { o() { echo "== $*"; %subc -fsyntax-only -isystem %S/Inputs/pedantic "$@" %s 2>&1; echo "status=$?"; }; echo BEGIN; o; o -pedantic; o -pedantic-errors; o -w; o -w -pedantic-errors; o -pedantic-errors -Wsystem-headers; echo END; } | %filecheck %s

// One warning of each kind, as Clang has them: an extension (off by default, a warning under
// -pedantic, an error under -pedantic-errors), an extension warning (on by default, an error
// under -pedantic-errors) and a plain warning (never an error). -w drops them all, the errors of
// -pedantic-errors included. In a system header every one is dropped, unless -Wsystem-headers.
// clang-format off
#include <pedantic-sys.h>
#define V __VA_ARGS__
#define A 1
#define A 2
#if 0x7fffffffffffffff + 1
#endif
int x;

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== {{$}}
// CHECK-NEXT: {{.*}}pedantic.check.c:11:9: warning: 'A' macro redefined{{$}}
// CHECK-NEXT: {{^}}#define A 2{{$}}
// CHECK-NEXT: {{^}}        ^{{$}}
// CHECK-NEXT: {{.*}}pedantic.check.c:10:9: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}#define A 1{{$}}
// CHECK-NEXT: {{^}}        ^{{$}}
// CHECK-NEXT: {{.*}}pedantic.check.c:12:24: warning: integer overflow in preprocessor expression{{$}}
// CHECK-NEXT: {{^}}#if 0x7fffffffffffffff + 1{{$}}
// CHECK-NEXT: {{^}}                       ^{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// CHECK-NEXT: {{^}}== -pedantic{{$}}
// CHECK-NEXT: {{.*}}pedantic.check.c:9:11: warning: __VA_ARGS__ can only appear in the expansion of a variadic macro{{$}}
// CHECK-NEXT: {{^}}#define V __VA_ARGS__{{$}}
// CHECK-NEXT: {{^}}          ^{{$}}
// CHECK-NEXT: {{.*}}pedantic.check.c:11:9: warning: 'A' macro redefined{{$}}
// CHECK: {{.*}}pedantic.check.c:12:24: warning: integer overflow in preprocessor expression{{$}}
// CHECK-NEXT: {{^}}#if 0x7fffffffffffffff + 1{{$}}
// CHECK-NEXT: {{^}}                       ^{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// CHECK-NEXT: {{^}}== -pedantic-errors{{$}}
// CHECK-NEXT: {{.*}}pedantic.check.c:9:11: error: __VA_ARGS__ can only appear in the expansion of a variadic macro{{$}}
// CHECK-NEXT: {{^}}#define V __VA_ARGS__{{$}}
// CHECK-NEXT: {{^}}          ^{{$}}
// CHECK-NEXT: {{.*}}pedantic.check.c:11:9: error: 'A' macro redefined{{$}}
// CHECK: {{.*}}pedantic.check.c:12:24: warning: integer overflow in preprocessor expression{{$}}
// CHECK-NEXT: {{^}}#if 0x7fffffffffffffff + 1{{$}}
// CHECK-NEXT: {{^}}                       ^{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}

// CHECK-NEXT: {{^}}== -w{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== -w -pedantic-errors{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// CHECK-NEXT: {{^}}== -pedantic-errors -Wsystem-headers{{$}}
// CHECK-NEXT: {{^}}In file included from {{.*}}pedantic.check.c:8:{{$}}
// CHECK-NEXT: {{.*}}pedantic-sys.h:1:12: error: __VA_ARGS__ can only appear in the expansion of a variadic macro{{$}}
// CHECK: {{.*}}pedantic-sys.h:3:9: error: 'SA' macro redefined{{$}}
// CHECK: {{.*}}pedantic-sys.h:4:24: warning: integer overflow in preprocessor expression{{$}}
// CHECK: {{.*}}pedantic.check.c:9:11: error: __VA_ARGS__ can only appear in the expansion of a variadic macro{{$}}
// CHECK: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}END{{$}}
