// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// What is said of a condition or of an empty body with an error in it, or around it. The
// diagnostics are Clang 18's, but for one place in their order: a name that is not declared is
// reported where it stands, and by Clang at the end of the condition, after the warning about the
// assignment it is in.
// clang-format off
struct S { int a; const int c; } s, *ps; extern struct Inc inc;
int i, j, foobar, *p, f(int); const int ci; double d;

// A name that is not declared: an assignment is one still, a comparison none.
void a01(void) { if (zzzzzzzz = 1) { } }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:22: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:31: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:31: note: use '==' to turn this assignment into an equality comparison{{$}}
void a02(void) { if (i = zzzzzzzz) { } while (zzzzzzzz |= 1) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:24: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:47: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:56: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:56: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:56: note: use '!=' to turn this compound assignment into an inequality comparison{{$}}
void a03(void) { for (; zzzzzzzz = 1; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:34: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:34: note: use '==' to turn this assignment into an equality comparison{{$}}
void a04(void) { do ; while (zzzzzzzz = 1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:39: note: use '==' to turn this assignment into an equality comparison{{$}}
void a05(void) { if ((zzzzzzzz == 1)) { } if ((i == zzzzzzzz)) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: error: use of undeclared identifier 'zzzzzzzz'{{$}}
void a06(void) { if ((zzzzzzzz = 1)) { } if ((i = zzzzzzzz)) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: error: use of undeclared identifier 'zzzzzzzz'{{$}}
void a07(void) { switch (zzzzzzzz == 1) { } switch (i == zzzzzzzz) { } switch (!zzzzzzzz) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:58: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:81: error: use of undeclared identifier 'zzzzzzzz'{{$}}
void a08(void) { if (i = f(zzzzzzzz)) { } if ((i == f(zzzzzzzz))) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:24: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:55: error: use of undeclared identifier 'zzzzzzzz'{{$}}

// A name with a correction.
void b01(void) { if (foobaz = 1) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-47]]:11: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:29: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:29: note: use '==' to turn this assignment into an equality comparison{{$}}
void b02(void) { if (i = foobaz) { } while (foobaz |= 1) { } for (; foobaz = 1; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-53]]:11: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:24: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:24: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:45: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-58]]:11: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:52: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:52: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:52: note: use '!=' to turn this compound assignment into an inequality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:69: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-63]]:11: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:76: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:76: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:76: note: use '==' to turn this assignment into an equality comparison{{$}}
void b03(void) { do ; while (foobaz = 1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-69]]:11: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:37: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:37: note: use '==' to turn this assignment into an equality comparison{{$}}
void b04(void) { if ((foobaz == 1)) { } if ((i == foobaz)) { } while (((foobaz == 1))) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-75]]:11: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:30: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:30: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:30: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:51: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-80]]:11: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:48: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:48: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:48: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:73: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-85]]:11: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:80: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:80: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:80: note: use '=' to turn this equality comparison into an assignment{{$}}
void b05(void) { do ; while ((foobaz == 1)); for (; (i == foobaz); ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-91]]:11: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:38: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:38: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:38: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:59: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-96]]:11: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:56: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:56: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:56: note: use '=' to turn this equality comparison into an assignment{{$}}
void b06(void) { switch (foobaz == 1) { } switch ((i == foobaz)) { } switch (!foobaz) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-102]]:11: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:18: warning: switch condition has boolean value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:57: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-105]]:11: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:43: warning: switch condition has boolean value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:79: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-108]]:11: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:70: warning: switch condition has boolean value{{$}}

// Other errors.
void c01(void) { if (ci = 1) { } if (s = s) { } if (1 = i) { } if (inc = inc) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: cannot assign to variable 'ci' with const-qualified type 'const int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-114]]:41: note: variable 'ci' declared const here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:40: error: cannot assign to variable 's' with const-qualified data member 'c'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-117]]:29: note: data member 'c' declared const here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:55: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:72: error: incomplete type 'struct Inc' is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-120]]:56: note: forward declaration of 'struct Inc'{{$}}
void c02(void) { if (i = s) { } if (p = d) { } if (i |= p) { } if (ci |= 1) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: assigning to 'int' from incompatible type 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: error: assigning to 'int *' from incompatible type 'double'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:54: error: invalid operands to binary expression ('int' and 'int *'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:71: error: cannot assign to variable 'ci' with const-qualified type 'const int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-125]]:41: note: variable 'ci' declared const here{{$}}
void c03(void) { if ((s == 1)) { } if ((i == s)) { } if ((i == f(1, 2))) { } if ((s.b == 1)) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: invalid operands to binary expression ('struct S' and 'int'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:69: error: too many arguments to function call, expected 1, have 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-130]]:23: note: 'f' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:85: error: no member named 'b' in 'struct S'{{$}}
void c04(void) { if (i = f(1, 2)) { } if (s.b = 1) { } if (i = (1, 2)(3)) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: too many arguments to function call, expected 1, have 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-134]]:23: note: 'f' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:24: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:24: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:45: error: no member named 'b' in 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:47: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:47: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:47: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:70: error: called object type 'int' is not a function or function pointer{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:62: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:62: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:62: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:65: warning: left operand of comma operator has no effect{{$}}
void c05(void) { if (i = ) { } if ((i == )) { } if (= 1) { } if () { } if (i = 1)) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:53: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:66: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:78: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:78: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:78: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:82: error: extraneous ')' after condition, expected a statement{{$}}
void c06(void) { if ((i == 1); { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:25: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:30: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:21: note: to match this '('{{$}}
void c07(void) { if (i = 1 { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:28: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:21: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:32: error: expected statement{{$}}
void c08(void) { if (i = 1;) { } if ((i == 1) j) { } switch (i == 1;) { } switch (i == 1)) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:27: error: unexpected ';' before ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:41: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:41: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:41: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:47: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:37: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:68: error: unexpected ';' before ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:54: warning: switch condition has boolean value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:90: error: extraneous ')' after condition, expected a statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:75: warning: switch condition has boolean value{{$}}
void c09(void) { switch (s == 1) { } switch (d == 1) { } switch (i == 1 { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: invalid operands to binary expression ('struct S' and 'int'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: warning: switch condition has boolean value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:73: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:65: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:58: warning: switch condition has boolean value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:77: error: expected statement{{$}}
void c10(void) { do { zzzzzzzz; } while (i = 1); do zzzzzzzz; while (i = 1); do zzzzzzzz;
  while ((i == 1)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:44: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:44: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:44: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:53: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:81: error: use of undeclared identifier 'zzzzzzzz'{{$}}
void c11(void) { do ; while (i = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:32: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:32: note: use '==' to turn this assignment into an equality comparison{{$}}
void c12(void) { if (i = 1) zzzzzzzz; if ((i == 1)) zzzzzzzz; switch (i == 1) zzzzzzzz; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:29: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:46: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:46: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:46: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:53: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:63: warning: switch condition has boolean value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:79: error: use of undeclared identifier 'zzzzzzzz'{{$}}

// Empty bodies.
void d01(void) { if (zzzzzzzz) ; if (foobaz) ; if () ; if (i = ) ; if (s) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:38: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-222]]:11: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:46: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:46: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:52: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:54: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:54: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:64: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:66: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:66: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:68: error: statement requires expression of scalar type ('struct S' invalid){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:75: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-16]]:75: note: put the semicolon on a separate line to silence this warning{{$}}
void d02(void) { if (i)) ; if (i;) ; if (i j) ; if (i)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: extraneous ')' after condition, expected a statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:26: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:33: error: unexpected ';' before ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:36: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:36: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:44: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:41: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:47: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:47: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:55: error: extraneous ')' after condition, expected a statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:56: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:56: note: put the semicolon on a separate line to silence this warning{{$}}
void d03(void) { if (i ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: to match this '('{{$}}
void d04(void) { if (i)
  ; if (i)) ; if (i
  ) ; if (i j
  ) ; if (i
  )) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:11: error: extraneous ')' after condition, expected a statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:13: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:13: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:5: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:5: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:13: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:10: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:5: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:5: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:4: error: extraneous ')' after condition, expected a statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:6: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:6: note: put the semicolon on a separate line to silence this warning{{$}}
void d05(void) { switch (zzzzzzzz) ; switch (foobaz) ; switch () ; switch (i = ) ; switch (s) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: warning: switch statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:36: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:46: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-273]]:11: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:54: warning: switch statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:54: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:64: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:66: warning: switch statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:66: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:80: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:82: warning: switch statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:82: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:84: error: statement requires expression of integer type ('struct S' invalid){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:95: warning: switch statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-16]]:95: note: put the semicolon on a separate line to silence this warning{{$}}
void d06(void) { switch (i)) ; switch (i;) ; switch (i j) ; switch (i)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: extraneous ')' after condition, expected a statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: warning: switch statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:30: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:41: error: unexpected ';' before ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:44: warning: switch statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:44: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:56: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:53: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:59: warning: switch statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:59: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:71: error: extraneous ')' after condition, expected a statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:72: warning: switch statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:72: note: put the semicolon on a separate line to silence this warning{{$}}
void d07(void) { switch (i ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:28: warning: switch statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:28: note: put the semicolon on a separate line to silence this warning{{$}}
void d08(void) { switch (i
  ) ; switch (i;
  ) ; switch (i j
  ) ; switch (i
  )) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:16: error: unexpected ';' before ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:17: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:14: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:4: error: extraneous ')' after condition, expected a statement{{$}}
void d09(void) { while (zzzzzzzz) ; { } while (foobaz) ; { } while () ; { } while (i = ) ; { }
  while (s) ; { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:48: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-317]]:11: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:69: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:88: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:3: error: statement requires expression of scalar type ('struct S' invalid){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:35: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:35: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:56: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:56: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:71: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:71: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:90: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:90: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:13: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-16]]:13: note: put the semicolon on a separate line to silence this warning{{$}}
void d10(void) { while (i)) ; { } while (i;) ; { } while (i j) ; { } while (i)); { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: extraneous ')' after condition, expected a statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: error: unexpected ';' before ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:61: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:58: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:79: error: extraneous ')' after condition, expected a statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:29: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:29: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:46: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:46: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:64: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:64: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:80: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:80: note: put the semicolon on a separate line to silence this warning{{$}}
void d11(void) { while (i ; { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: note: to match this '('{{$}}
void d12(void) { for (;zzzzzzzz;) ; { } for (;foobaz;) ; { } for (zzzzzzzz;;) ; { }
  for (;;zzzzzzzz) ; { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:47: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-352]]:11: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:67: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:10: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:35: warning: for loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:35: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:56: warning: for loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:56: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:79: warning: for loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:79: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:20: warning: for loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:20: note: put the semicolon on a separate line to silence this warning{{$}}
void d13(void) { for (i) ; { } for (;;;) ; { } for (i;i) ; { } for (;s;) ; { } for (;i = ;) ; { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expected ';' in 'for' statement specifier{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: expected ';' in 'for' statement specifier{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:39: error: unexpected ';' before ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:56: error: expected ';' in 'for' statement specifier{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:64: error: statement requires expression of scalar type ('struct S' invalid){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:90: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:26: warning: for loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:26: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:42: warning: for loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:42: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:58: warning: for loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:58: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:74: warning: for loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:74: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-16]]:23: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-17]]:53: warning: expression result unused{{$}}
void d14(void) { while (i) ; zzzzzzzz; { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:28: note: put the semicolon on a separate line to silence this warning{{$}}
void d15(void) { while (i) ; i = ; { } while (i) ; ) ; while (i) ; if ) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:52: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:71: error: expected '(' after 'if'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:28: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:28: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:50: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:50: note: put the semicolon on a separate line to silence this warning{{$}}
void d16(void) { while (i) ; int zz = zzzzzzzz; while (i) ; int; while (i) ; return zzzzzzzz; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:61: warning: declaration does not declare anything{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:85: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:28: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:28: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:59: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:59: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:76: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:76: note: put the semicolon on a separate line to silence this warning{{$}}
void d17(void) { if (i) __attribute__((unused)) ; while (i) __attribute__((unused)) ; { }
  if (i) __attribute__((fallthrough)) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: 'unused' attribute cannot be applied to a statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:49: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:49: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:76: error: 'unused' attribute cannot be applied to a statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:25: error: fallthrough annotation is outside switch statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:39: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:39: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:85: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:85: note: put the semicolon on a separate line to silence this warning{{$}}
void d18(void) { if (i) case 1: ; if (i) default: ; while (i) case 1: ; { } while (i) ;
  case 1: { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: error: 'case' statement not in switch statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:33: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:33: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:42: error: 'default' statement not in switch statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:51: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:51: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:63: error: 'case' statement not in switch statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:3: error: 'case' statement not in switch statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:71: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:71: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:87: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:87: note: put the semicolon on a separate line to silence this warning{{$}}
void d19(void) { switch (i) { case zzzzzzzz: while (i) ; { } case 1: case 1: ; }
  switch (i) default: default: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:56: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:56: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:75: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:67: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:23: error: multiple default labels in one switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:14: note: previous case defined here{{$}}

// A dangling `else`.
void e01(void) { if (i) if (zzzzzzzz) ; else ; if (zzzzzzzz) if (i) ; else ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: warning: add explicit braces to avoid dangling else{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:52: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:71: warning: add explicit braces to avoid dangling else{{$}}
void e02(void) { if (i) if (j) zzzzzzzz; else ; if (i) if (j) ; else zzzzzzzz; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: warning: add explicit braces to avoid dangling else{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:70: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:65: warning: add explicit braces to avoid dangling else{{$}}
void e03(void) { if (i) if (j) zzzzzzzz; else zzzzzzzz; if () if (j) ; else ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:42: warning: add explicit braces to avoid dangling else{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:61: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:72: warning: add explicit braces to avoid dangling else{{$}}
void e04(void) { if (i) for (;zzzzzzzz;) if (j) ; else ; if (i) for (;s;) if (j) ; else ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: warning: add explicit braces to avoid dangling else{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:65: error: statement requires expression of scalar type ('struct S' invalid){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:84: warning: add explicit braces to avoid dangling else{{$}}
void e05(void) { if (i) case 1: if (j) ; else ; if (i) while (j) case 1: if (j) ; else ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: 'case' statement not in switch statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:66: error: 'case' statement not in switch statement{{$}}
void e06(void) { if (i) __attribute__((unused)) if (j) ; else ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: 'unused' attribute cannot be applied to a statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:58: warning: add explicit braces to avoid dangling else{{$}}
void e07(void) { if (i) if (j) ; else ; else zzzzzzzz; if (i) if (j) ; else if (zzzzzzzz) ; else ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:81: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:72: warning: add explicit braces to avoid dangling else{{$}}
// CHECK-NEXT: {{^}}END{{$}}
