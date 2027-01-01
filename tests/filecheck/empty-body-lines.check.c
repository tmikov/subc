// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only -I%S/Inputs/empty-body %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// `#line` and an empty body: as in Clang 18, whose diagnostics these are, the number that `#line`
// gives the line of the `)` is compared with the number the line of the `;` has in the file.
// clang-format off
int i, j;
#define NOTHING
#define TWICE_NOTHING NOTHING NOTHING
void a01(void) {
#line 100
  if (i) ;
  while (i) ; { }
}
#line 15
void a02(void) {
  if (i) ;
  if (i)
    ;
#line 22
  if (i)

    ;
#line 100 "other.c"
  if (i) ;
#line 28
  if (i)
#line 200
    ;
#line 32
  switch (i)

    ;
  switch (
#line 37
    i
#line 7
  ) ;
#line 41
  while (i)

    ;
  { }
}
#line 45
void a03(void) {
#line 49
  while (i)
#line 300
    ;
#line 51
    j = 1;
}
#line 54
// A directive after a macro without tokens: the macro is no longer what is before the `;`.
void a04(void) {
#line 59
  if (i) NOTHING

    ;
#line 63
  if (i) NOTHING
#define OTHER
    ;
#line 67
  if (i) NOTHING
#
    ;
#line 71
  if (i) NOTHING
#pragma nothing
    ;
#line 76
  if (i) NOTHING
#if 0
#endif
    ;
#line 80
  if (i) NOTHING
#include "nothing.h"
    ;
#line 84
  if (i)
#include "macro-of-nothing.h"
    ;
#line 88
  if (i)
#include "macro-and-directive.h"
    ;
#line 92
  if (i) NOTHING
#include "macro-and-directive.h"
    ;
#line 96
  if (i)
#if NOTHING 1
    ;
#endif
}
// CHECK: {{^}}{{.*}}empty-body-lines.check.c:16:10: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}empty-body-lines.check.c:16:10: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}empty-body-lines.check.c:24:5: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}empty-body-lines.check.c:24:5: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}other.c:200:5: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}other.c:200:5: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}other.c:34:5: warning: switch statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}other.c:34:5: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}other.c:7:5: warning: switch statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}other.c:7:5: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}other.c:43:5: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}other.c:43:5: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}other.c:300:5: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}other.c:300:5: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}other.c:65:5: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}other.c:65:5: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}other.c:69:5: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}other.c:69:5: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}other.c:73:5: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}other.c:73:5: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}other.c:79:5: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}other.c:79:5: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}other.c:82:5: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}other.c:82:5: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}other.c:90:5: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}other.c:90:5: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}other.c:94:5: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}other.c:94:5: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}other.c:98:5: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}other.c:98:5: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}END{{$}}
