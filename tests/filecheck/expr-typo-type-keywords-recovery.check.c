// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// What is parsed after a type specifier that a correction put in an expression.
// clang-format off
void f124(int n) { n = (imt + 1); zz = 1; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:25: error: use of undeclared identifier 'imt'; did you mean 'int'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:35: error: use of undeclared identifier 'zz'{{$}}
void f125(int n) { n = (imt n); zz = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: use of undeclared identifier 'imt'; did you mean 'int'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:33: error: use of undeclared identifier 'zz'{{$}}
void f126(int n) { n = (imt)1; zz = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: use of undeclared identifier 'imt'; did you mean 'int'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: error: assigning to 'int' from incompatible type '<overloaded function type>'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:32: error: use of undeclared identifier 'zz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:29: warning: expression result unused{{$}}
void f127(int n) { n = (imt 1) + zz; zz = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: use of undeclared identifier 'imt'; did you mean 'int'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:34: error: use of undeclared identifier 'zz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:38: error: use of undeclared identifier 'zz'{{$}}
void f128(int n) { n = (strct S)1; zz = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: use of undeclared identifier 'strct'; did you mean 'struct'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:36: error: use of undeclared identifier 'zz'{{$}}
void f129(int n) { n = sizeof(imt *); zz = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: use of undeclared identifier 'imt'; did you mean 'int'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: error: use of undeclared identifier 'zz'{{$}}
void f130(int n) { n = sizeof(imt[3]); zz = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: use of undeclared identifier 'imt'; did you mean 'int'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:40: error: use of undeclared identifier 'zz'{{$}}
int n131 = (imt + 1), m131 = zz;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: use of undeclared identifier 'imt'; did you mean 'int'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:30: error: use of undeclared identifier 'zz'{{$}}
int n132 = sizeof(imt *), m132 = zz;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: use of undeclared identifier 'imt'; did you mean 'int'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:34: error: use of undeclared identifier 'zz'{{$}}
int n133[(imt + 1)], m133 = zz;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: use of undeclared identifier 'imt'; did you mean 'int'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:26: error: expected ';' after top level declarator{{$}}
int n134 = sizeof(unsigne long);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: use of undeclared identifier 'unsigne'; did you mean 'unsigned'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: expected expression{{$}}
int n135 = sizeof(strut S);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: use of undeclared identifier 'strut'; did you mean 'struct'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: expected expression{{$}}
int n136 = (enm E)1, m136 = zz;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: use of undeclared identifier 'enm'; did you mean 'enum'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: error: use of undeclared identifier 'zz'{{$}}
void f137(int n) { n = f137(sizeof(imt *), zz); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: use of undeclared identifier 'imt'; did you mean 'int'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:44: error: use of undeclared identifier 'zz'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
