// One `sizeof` divided by another with an error in an operand: of what has no type nothing is said.
//
// RUN: { ! %subc --target=x86_64-linux-gnu -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s

struct S { int x; } s;
struct Incomplete *ip;
int a[4], *p;

void right(void) {
  (void)(sizeof(a) / sizeof(s.missing));
// CHECK: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:31: error: no member named 'missing' in 'struct S'{{$}}
  (void)(sizeof(a) / sizeof missing);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:29: error: use of undeclared identifier 'missing'{{$}}
  (void)(sizeof(a) / sizeof(missing[0]));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:29: error: use of undeclared identifier 'missing'{{$}}
  (void)(sizeof(a) / sizeof(*missing));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:30: error: use of undeclared identifier 'missing'{{$}}
  (void)(sizeof(a) / sizeof(ip->x));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:31: error: incomplete definition of type 'struct Incomplete'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-14]]:8: note: forward declaration of 'struct Incomplete'{{$}}
  (void)(sizeof(a) / sizeof(*1));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:29: error: indirection requires pointer operand ('int' invalid){{$}}
  (void)(sizeof(a) / sizeof(a.x));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:30: error: member reference base type 'int[4]' is not a structure or union{{$}}
  (void)(sizeof(a) / sizeof(*ip));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:28: error: invalid application of 'sizeof' to an incomplete type 'struct Incomplete'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-21]]:8: note: forward declaration of 'struct Incomplete'{{$}}
  (void)(sizeof(a) / sizeof(struct Incomplete));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:22: error: invalid application of 'sizeof' to an incomplete type 'struct Incomplete'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-24]]:8: note: forward declaration of 'struct Incomplete'{{$}}
  (void)(sizeof(a) / sizeof(int[missing]));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:33: error: use of undeclared identifier 'missing'{{$}}
  (void)(sizeof(a) / sizeof(a[missing]));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:31: error: use of undeclared identifier 'missing'{{$}}
  (void)(sizeof(a) / sizeof((char)missing));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:35: error: use of undeclared identifier 'missing'{{$}}
  (void)(sizeof(p) / sizeof(s.missing));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:31: error: no member named 'missing' in 'struct S'{{$}}
  (void)(sizeof(p) / sizeof(p[missing]));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:31: error: use of undeclared identifier 'missing'{{$}}
  (void)(sizeof(a) / sizeof __builtin_choose_expr(missing, a, a));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:51: error: use of undeclared identifier 'missing'{{$}}
  (void)(sizeof(a) / sizeof(__builtin_choose_expr(1, (short)missing, a)));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:61: error: use of undeclared identifier 'missing'{{$}}
  short number;
  // The type of an assignment is known.
  (void)(sizeof(a) / sizeof(number = missing));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:38: error: use of undeclared identifier 'missing'{{$}}
  (void)(sizeof(p) / sizeof(a[0] = missing));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:36: error: use of undeclared identifier 'missing'{{$}}
  (void)(sizeof(p) / sizeof(a[0] = s.missing));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:38: error: no member named 'missing' in 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-2]]:20: warning: 'sizeof (p)' will return the size of the pointer, not the array itself{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-47]]:12: note: pointer 'p' declared here{{$}}
  (void)(sizeof(a) / sizeof(_Generic(missing, default: a)));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:38: error: use of undeclared identifier 'missing'{{$}}
}
void left(void) {
  int unknown[missing];
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:15: error: use of undeclared identifier 'missing'{{$}}
  int known[4] = {missing};
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:19: error: use of undeclared identifier 'missing'{{$}}
  (void)(sizeof(s.missing) / sizeof(int));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:19: error: no member named 'missing' in 'struct S'{{$}}
  (void)(sizeof(missing) / sizeof(short));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:17: error: use of undeclared identifier 'missing'{{$}}
  (void)(sizeof(unknown) / sizeof(short));
  (void)(sizeof(known) / sizeof(short));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:24: warning: expression does not compute the number of elements in this array; element type is 'int', not 'short'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-9]]:7: note: array 'known' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-3]]:24: note: place parentheses around the 'sizeof(short)' expression to silence this warning{{$}}
  (void)(sizeof(__builtin_choose_expr(missing, a, a)) / sizeof(short));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:39: error: use of undeclared identifier 'missing'{{$}}
  (void)(sizeof(_Generic(missing, default: a)) / sizeof(short));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:26: error: use of undeclared identifier 'missing'{{$}}
  (void)(sizeof(__builtin_choose_expr(s.missing, a, a)) / sizeof(short));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:41: error: no member named 'missing' in 'struct S'{{$}}
  (void)(sizeof(__builtin_choose_expr(s.missing, p, p)) / sizeof(int));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:41: error: no member named 'missing' in 'struct S'{{$}}
  (void)(sizeof(_Generic(s.missing, default: a)) / sizeof(short));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:28: error: no member named 'missing' in 'struct S'{{$}}
  (void)(sizeof(__builtin_choose_expr(1, a, missing)) / sizeof(short));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:45: error: use of undeclared identifier 'missing'{{$}}
  __typeof__(missing) *pointer, objects[2];
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:14: error: use of undeclared identifier 'missing'{{$}}
  (void)(sizeof(pointer) / sizeof(*pointer));
  (void)(sizeof(objects) / sizeof(objects[0]));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:17: error: use of undeclared identifier 'objects'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-2]]:35: error: use of undeclared identifier 'objects'{{$}}
  (void)(sizeof(objects) / sizeof(short));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:17: error: use of undeclared identifier 'objects'{{$}}
  (void)(sizeof(objects) / sizeof(s.missing));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:17: error: use of undeclared identifier 'objects'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-2]]:37: error: no member named 'missing' in 'struct S'{{$}}
  (void)(sizeof(*ip) / sizeof(short));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-1]]:16: error: invalid application of 'sizeof' to an incomplete type 'struct Incomplete'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division-errors.check.c:[[@LINE-91]]:8: note: forward declaration of 'struct Incomplete'{{$}}
}
// CHECK-NEXT: END
