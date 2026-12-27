// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A keyword suggested in an index of `__builtin_offsetof` does not wait for the end of it.
// clang-format off
struct S { int a; int d[3]; };
void f301(int n) { n = __builtin_offsetof(struct S, d[whlie + 1]); }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:55: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:55: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:65: error: expected expression{{$}}
void f302(int n) { n = __builtin_offsetof(struct S, d[whlie]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:55: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:55: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:61: error: expected expression{{$}}
void f303(int n) { n = __builtin_offsetof(struct S, d[szeof 1]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:55: error: use of undeclared identifier 'szeof'; did you mean 'sizeof'?{{$}}
void f304(int n) { n = __builtin_offsetof(struct S, d[(imt)1]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:56: error: use of undeclared identifier 'imt'; did you mean 'int'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:60: error: expected ']'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:54: note: to match this '['{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:55: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
void f305(int n) { n = __builtin_offsetof(struct S, d[(imt)]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:56: error: use of undeclared identifier 'imt'; did you mean 'int'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:55: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
void f306(int n) { n = __builtin_offsetof(struct S, d[(imt + 1)]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:56: error: use of undeclared identifier 'imt'; did you mean 'int'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:56: error: expected expression{{$}}
int n = __builtin_offsetof(struct S, d[szeof 1]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: use of undeclared identifier 'szeof'; did you mean 'sizeof'?{{$}}
int n = __builtin_offsetof(struct S, d[sizeof(imt *)]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: error: use of undeclared identifier 'imt'; did you mean 'int'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: expected expression{{$}}
// CHECK-NEXT: {{^}}END{{$}}
