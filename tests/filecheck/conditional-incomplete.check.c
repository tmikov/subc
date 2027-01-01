// The second and the third operand of `?:` as structures and unions that are not complete: each
// is an error at the end of the full expression, also of a conditional in another; none where
// nothing is evaluated.
//
// RUN: { ! %subc --target=x86_64-linux-gnu -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

struct S;
union U;
extern struct S *p, *q, s;
extern union U *u;
extern const struct S *c;
extern void *v;
int n;

void statements(void) {
  n ? *p : *q;
// CHECK: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-1]]:7: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-11]]:8: note: forward declaration of 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-3]]:12: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-13]]:8: note: forward declaration of 'struct S'{{$}}
  (void)(n ? *u : *u);
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-1]]:14: error: incomplete type 'union U' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-15]]:7: note: forward declaration of 'union U'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-3]]:19: error: incomplete type 'union U' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-17]]:7: note: forward declaration of 'union U'{{$}}
  (void)(n ? (*p) : (n, *q));
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-1]]:23: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-21]]:8: note: forward declaration of 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-3]]:15: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-23]]:8: note: forward declaration of 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-5]]:23: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-25]]:8: note: forward declaration of 'struct S'{{$}}
  (void)(n ? s : p[0]);
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-1]]:19: error: subscript of pointer to incomplete type 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-28]]:8: note: forward declaration of 'struct S'{{$}}
  (void)(n ? (void)0 : *p);
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-1]]:24: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-31]]:8: note: forward declaration of 'struct S'{{$}}
  (void)(n ? *p : (void)0);
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-1]]:14: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-34]]:8: note: forward declaration of 'struct S'{{$}}
  (void)(n ? *v : *p);
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-1]]:14: warning: ISO C does not allow indirection on operand of type 'void *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-2]]:19: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-38]]:8: note: forward declaration of 'struct S'{{$}}
  (void)(n ? *c : *p);
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-1]]:14: error: incomplete type 'const struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-41]]:8: note: forward declaration of 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-3]]:19: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-43]]:8: note: forward declaration of 'struct S'{{$}}
  (n ? *p : *q), n;
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-1]]:8: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-46]]:8: note: forward declaration of 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-3]]:13: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-48]]:8: note: forward declaration of 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-40]]:12: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-31]]:22: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-7]]:13: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-8]]:18: warning: expression result unused{{$}}
}

void nested(void) {
  (void)(n ? n ? *p : *q : s);
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-1]]:14: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-58]]:8: note: forward declaration of 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-3]]:18: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-60]]:8: note: forward declaration of 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-5]]:23: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-62]]:8: note: forward declaration of 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-7]]:28: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-64]]:8: note: forward declaration of 'struct S'{{$}}
  (void)(n ? s : n ? *p : *q);
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-1]]:14: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-67]]:8: note: forward declaration of 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-3]]:18: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-69]]:8: note: forward declaration of 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-5]]:22: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-71]]:8: note: forward declaration of 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-7]]:27: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-73]]:8: note: forward declaration of 'struct S'{{$}}
  (void)(n ? s : (n ? *p : *q));
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-1]]:14: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-76]]:8: note: forward declaration of 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-3]]:19: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-78]]:8: note: forward declaration of 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-5]]:23: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-80]]:8: note: forward declaration of 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-7]]:28: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-82]]:8: note: forward declaration of 'struct S'{{$}}
  (void)((n ? *p : *q), n ? 1 : 2);
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-1]]:15: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-85]]:8: note: forward declaration of 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-3]]:20: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-87]]:8: note: forward declaration of 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-5]]:20: warning: left operand of comma operator has no effect{{$}}
}

void parts(void) {
  for (n ? *p : *q; n; n ? *u : *u)
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-1]]:12: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-94]]:8: note: forward declaration of 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-3]]:17: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-96]]:8: note: forward declaration of 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-5]]:28: error: incomplete type 'union U' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-97]]:7: note: forward declaration of 'union U'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-7]]:33: error: incomplete type 'union U' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-99]]:7: note: forward declaration of 'union U'{{$}}
    ;
  while ((n ? *p : *q), n)
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-1]]:15: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-104]]:8: note: forward declaration of 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-3]]:20: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-106]]:8: note: forward declaration of 'struct S'{{$}}
    ;
  return n ? *p : *q;
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-1]]:3: error: void function 'parts' should not return a value{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-2]]:14: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-111]]:8: note: forward declaration of 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-4]]:19: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-113]]:8: note: forward declaration of 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-22]]:17: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-23]]:33: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-14]]:20: warning: left operand of comma operator has no effect{{$}}
}

int address(void) { return &(n ? *p : *q) == p; }
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-1]]:28: error: cannot take the address of an rvalue of type 'struct S'{{$}}

// For each element that has it.
void initializers(void) {
  int a[3] = {[0 ... 2] = (n ? *p : *q, 1)};
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-1]]:32: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-126]]:8: note: forward declaration of 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-3]]:37: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-128]]:8: note: forward declaration of 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-5]]:32: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-130]]:8: note: forward declaration of 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-7]]:37: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-132]]:8: note: forward declaration of 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-9]]:32: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-134]]:8: note: forward declaration of 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-11]]:37: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-136]]:8: note: forward declaration of 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-13]]:37: warning: left operand of comma operator has no effect{{$}}
  int b[(n ? *p : *q, 1)];
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-1]]:19: warning: left operand of comma operator has no effect{{$}}
  static int size = sizeof(n ? *p : *q, 1);
}

// Whatever else is wrong, where the type of the conditional is known.
void errors(void) {
  (n ? *p : *q) + missing;
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-1]]:19: error: use of undeclared identifier 'missing'{{$}}
  n ? *p : missing;
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-1]]:12: error: use of undeclared identifier 'missing'{{$}}
  (n ? *p : *q) + 1;
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-1]]:17: error: invalid operands to binary expression ('struct S' and 'int'){{$}}
}

// Nothing of these is evaluated.
struct S *unevaluated(void) {
  __typeof__(n ? *p : *q) *r = p;
  (void)sizeof((n ? *p : *q), n);
  (void)_Generic((n ? *p : *q), default: 1);
  return r;
}

// These are pointers.
struct S *pointers(void) {
  (void)*(n ? p : q);
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-1]]:9: error: incomplete type 'struct S' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-incomplete.check.c:[[@LINE-165]]:8: note: forward declaration of 'struct S'{{$}}
  return n ? p : q;
}
// CHECK-NEXT: END
