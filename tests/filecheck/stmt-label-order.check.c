// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Labels from macros and included files: of equal ones, those in the file itself count as the first,
// then those in included files, then those in macro expansions, of which the ones the macro has come
// before those of its arguments. Labels that no statement has are reported in that order. The
// diagnostics are Clang's.
// clang-format off
#define X(n) case n: ;
#define LIST X(1) X(2)
#define WRAP(x) x case 7: ;
#define GO(l) goto l;
void a01(int i) { switch (i) { LIST case 2: ; case 1: ; } }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:32: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:16: note: expanded from macro 'LIST'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:52: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:32: error: duplicate case value '2'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:21: note: expanded from macro 'LIST'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:42: note: previous case defined here{{$}}
void a02(int i) {
  switch (i) {
  case 1: ;
#include "Inputs/label-order/labels.inc"
  case 2: ; case 3: ; goto l1;
// CHECK-NEXT: {{^}}{{.*}}labels.inc:1:6: error: duplicate case value '2'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:8: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}labels.inc:2:6: error: duplicate case value '3'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:18: note: previous case defined here{{$}}
  X(3) GO(l2) goto l3;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: duplicate case value '3'{{$}}
// CHECK-NEXT: {{^}}{{.*}}labels.inc:2:6: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}labels.inc:2:35: error: duplicate case value '5'{{$}}
// CHECK-NEXT: {{^}}{{.*}}labels.inc:2:16: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:28: error: use of undeclared label 'l1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:20: error: use of undeclared label 'l3'{{$}}
// CHECK-NEXT: {{^}}{{.*}}labels.inc:1:16: error: use of undeclared label 'l4'{{$}}
// CHECK-NEXT: {{^}}{{.*}}labels.inc:2:26: error: use of undeclared label 'l5'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:11: error: use of undeclared label 'l2'{{$}}
  }
}
void a03(int i) { switch (i) { X(2) X(2) X(1) X(1) } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: error: duplicate case value '2'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:34: note: previous case defined here{{$}}
void a04(int i) { switch (i) { WRAP(case 7: ;) } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: duplicate case value '7'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-38]]:24: note: expanded from macro 'WRAP'{{$}}
void a05(int i) { switch (i) { WRAP(X(7)) } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: duplicate case value '7'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-42]]:24: note: expanded from macro 'WRAP'{{$}}
// Lines that are joined are in their file.
void a06(int i) { switch (i) { X(1) ca\
se 1: ; case 1: ; ca\
se 1: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:4: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:4: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:14: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:34: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:4: note: previous case defined here{{$}}
void a07(int i) { switch (i) { WRAP(X(7)) WRAP(case 7: ;) X(7) case 7: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: duplicate case value '7'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-55]]:24: note: expanded from macro 'WRAP'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:69: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:39: error: duplicate case value '7'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:32: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-59]]:24: note: expanded from macro 'WRAP'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:43: error: duplicate case value '7'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-61]]:24: note: expanded from macro 'WRAP'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:39: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:53: error: duplicate case value '7'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:43: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-65]]:24: note: expanded from macro 'WRAP'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:61: error: duplicate case value '7'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:53: note: previous case defined here{{$}}
void a08(void) { GO(m2) goto m1; GO(m3) GO(m1) go\
to m4; goto m5; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: use of undeclared label 'm1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:4: error: use of undeclared label 'm4'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:13: error: use of undeclared label 'm5'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:21: error: use of undeclared label 'm2'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:37: error: use of undeclared label 'm3'{{$}}
void a09(void) { go\
to m6;
goto m7; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:4: error: use of undeclared label 'm6'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:6: error: use of undeclared label 'm7'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
