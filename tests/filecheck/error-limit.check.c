// RUN: { o() { echo "== $*"; %subc -I %S/Inputs/error-limit "$@" %s 2>&1; echo "status=$?"; }; echo BEGIN; o -fsyntax-only; o -fsyntax-only -ferror-limit=3; o -fsyntax-only -ferror-limit=0; o -fsyntax-only -ferror-limit=x; echo "== -E -ferror-limit=2"; %subc -I %S/Inputs/error-limit -E -ferror-limit=2 %s 2>/dev/null; echo "status=$?"; echo STDERR; %subc -I %S/Inputs/error-limit -E -ferror-limit=2 %s 2>&1 >/dev/null; echo END; } | %filecheck %s

// The error limit, 19 by default: the 20th error is replaced by a fatal error without a
// location, and nothing is reported after it, as in Clang. Warnings do not count; the one after
// the 19th error is reported. The work goes on, silenced: the header after the limit is entered
// and a macro defined after it takes effect (seen with -E). 0 means no limit.
// clang-format off
int before;
#warning w1
#error e1
#error e2
#error e3
#error e4
#error e5
#error e6
#error e7
#error e8
#error e9
#error e10
#error e11
#error e12
#error e13
#error e14
#error e15
#error e16
#error e17
#error e18
#error e19
#warning w2
#error e20
#include "after.h"
#error e21
#error e22
#error e23
#error e24
#error e25
#define LATE 1
int after = LATE;
#include "error-limit-missing.h"

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== -fsyntax-only{{$}}
// CHECK-NEXT: {{.*}}error-limit.check.c:{{[0-9]+}}:2: warning: w1{{$}}
// CHECK: {{.*}}error-limit.check.c:{{[0-9]+}}:2: error: e1{{$}}
// CHECK: {{.*}}error-limit.check.c:{{[0-9]+}}:2: error: e2{{$}}
// CHECK: {{.*}}error-limit.check.c:{{[0-9]+}}:2: error: e3{{$}}
// CHECK: {{.*}}error-limit.check.c:{{[0-9]+}}:2: error: e4{{$}}
// CHECK: {{.*}}error-limit.check.c:{{[0-9]+}}:2: error: e5{{$}}
// CHECK: {{.*}}error-limit.check.c:{{[0-9]+}}:2: error: e6{{$}}
// CHECK: {{.*}}error-limit.check.c:{{[0-9]+}}:2: error: e7{{$}}
// CHECK: {{.*}}error-limit.check.c:{{[0-9]+}}:2: error: e8{{$}}
// CHECK: {{.*}}error-limit.check.c:{{[0-9]+}}:2: error: e9{{$}}
// CHECK: {{.*}}error-limit.check.c:{{[0-9]+}}:2: error: e10{{$}}
// CHECK: {{.*}}error-limit.check.c:{{[0-9]+}}:2: error: e11{{$}}
// CHECK: {{.*}}error-limit.check.c:{{[0-9]+}}:2: error: e12{{$}}
// CHECK: {{.*}}error-limit.check.c:{{[0-9]+}}:2: error: e13{{$}}
// CHECK: {{.*}}error-limit.check.c:{{[0-9]+}}:2: error: e14{{$}}
// CHECK: {{.*}}error-limit.check.c:{{[0-9]+}}:2: error: e15{{$}}
// CHECK: {{.*}}error-limit.check.c:{{[0-9]+}}:2: error: e16{{$}}
// CHECK: {{.*}}error-limit.check.c:{{[0-9]+}}:2: error: e17{{$}}
// CHECK: {{.*}}error-limit.check.c:{{[0-9]+}}:2: error: e18{{$}}
// CHECK: {{.*}}error-limit.check.c:{{[0-9]+}}:2: error: e19{{$}}
// CHECK: {{.*}}error-limit.check.c:{{[0-9]+}}:2: warning: w2{{$}}
// CHECK-NEXT: {{^}}#warning w2{{$}}
// CHECK-NEXT: {{^}} ^{{$}}
// CHECK-NEXT: {{^}}fatal error: too many errors emitted, stopping now{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}== -fsyntax-only -ferror-limit=3{{$}}
// CHECK-NEXT: {{.*}}error-limit.check.c:{{[0-9]+}}:2: warning: w1{{$}}
// CHECK: {{.*}}error-limit.check.c:{{[0-9]+}}:2: error: e1{{$}}
// CHECK: {{.*}}error-limit.check.c:{{[0-9]+}}:2: error: e2{{$}}
// CHECK: {{.*}}error-limit.check.c:{{[0-9]+}}:2: error: e3{{$}}
// CHECK-NEXT: {{^}}#error e3{{$}}
// CHECK-NEXT: {{^}} ^{{$}}
// CHECK-NEXT: {{^}}fatal error: too many errors emitted, stopping now{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}== -fsyntax-only -ferror-limit=0{{$}}
// CHECK-NOT: too many errors
// CHECK: {{.*}}error-limit.check.c:{{[0-9]+}}:2: error: e20{{$}}
// CHECK: {{.*}}after.h:2:2: warning: in header{{$}}
// CHECK: {{.*}}error-limit.check.c:{{[0-9]+}}:2: error: e25{{$}}
// CHECK: {{.*}}error-limit.check.c:{{[0-9]+}}:10: fatal error: 'error-limit-missing.h' file not found{{$}}
// CHECK-NEXT: {{^}}#include "error-limit-missing.h"{{$}}
// CHECK-NEXT: {{^}}         ^~~~~~~~~~~~~~~~~~~~~~~{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}== -fsyntax-only -ferror-limit=x{{$}}
// CHECK-NEXT: {{^}}Error: invalid integral value 'x' in '-ferror-limit=x'{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}== -E -ferror-limit=2{{$}}
// CHECK: {{^}}int before;{{$}}
// CHECK: {{^}}int in_header;{{$}}
// CHECK: {{^}}int after = 1;{{$}}
// CHECK: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}STDERR{{$}}
// CHECK-NEXT: {{.*}}error-limit.check.c:{{[0-9]+}}:2: warning: w1{{$}}
// CHECK: {{.*}}error-limit.check.c:{{[0-9]+}}:2: error: e1{{$}}
// CHECK: {{.*}}error-limit.check.c:{{[0-9]+}}:2: error: e2{{$}}
// CHECK-NEXT: {{^}}#error e2{{$}}
// CHECK-NEXT: {{^}} ^{{$}}
// CHECK-NEXT: {{^}}fatal error: too many errors emitted, stopping now{{$}}
// CHECK-NEXT: {{^}}END{{$}}
