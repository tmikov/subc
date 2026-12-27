// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// What Clang looks at for the side effects of an operand that is not evaluated: not that of
// `_Alignof` if it is a member, whose declaration alone counts, and where it points for `_Generic`.

extern int i; struct S { int a, b[2]; };
extern struct S s, *ps, fs(int); extern struct T *pt;
extern int arr[3];
struct A { _Atomic int k; };

void f(void) {
  i = _Alignof(ps[i++].a);
  i = _Alignof((ps[i++].a));
  i = _Alignof(ps[i++].b[1]);
  i = _Alignof(__extension__ ps[i++].a);
  i = _Alignof(arr[i++]);
  i = _Alignof((fs(i++).a));
  i = _Alignof((ps + i++)->a);
  i = _Alignof(i++);
  i = _Alignof(_Generic(1, int: ps[i++].a));
  i = sizeof(ps[i++].a);
  i = sizeof((ps + i++)->a);
  i = sizeof(ps[i++].b[1]);
  i = _Generic(ps[i++].a, int: 1);
  i = _Generic((ps[i++].a), int: 1);
  i = _Generic(ps[i++].b, int *: 1);
  i = _Generic(ps[i++].b[0], int: 1);
  i = _Generic(fs(i++).a, int: 1);
  i = _Generic((ps + i++)->a, int: 1);
  i = _Generic(*(ps + i++), struct S: 1);
  i = _Generic(((ps + i++)->a)++, int: 1);
  i = _Generic(((ps + i++)->a) + 1, int: 1);
  i = _Generic((char)i++, char: 1);
  i = _Generic((1, i++), int: 1);
  i = _Generic((i ? i++ : 2), int: 1);
  i = _Generic(((struct A *)ps + i++)->k, int: 1);
  i = _Generic(1 + i++, int: 1);
  i = _Generic(i = 2, int: 1);
}
// CHECK: {{^}}{{.*}}:[[@LINE-28]]:7: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-28]]:7: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-28]]:7: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-29]]:15: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-29]]:7: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-29]]:7: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-30]]:15: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-30]]:7: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-30]]:7: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-30]]:7: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:15: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:7: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:13: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:13: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:13: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:16: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:16: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:16: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:16: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:24: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:16: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:16: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:31: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:32: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:16: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:16: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:16: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:16: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:18: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:18: warning: expression with side effects has no effect in an unevaluated context{{$}}
int x1 = _Alignof(ps[i++].a), x2 = _Generic(ps[i++].a, int: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:45: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}END{{$}}
