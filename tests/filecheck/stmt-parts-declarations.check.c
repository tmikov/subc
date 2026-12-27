// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A declaration is not a statement: Clang 23 says so where another statement wants one, for a type
// name like any other, and after it corrects one. (Clang 18 takes the declaration.)
// clang-format off
typedef int Count; struct Tagged { int a; };
void keyword(int n) { if (n) int x; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:30: error: expected expression{{$}}
void name(int n) { if (n) Count x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: expected expression{{$}}
void nameAlone(int n) { while (n) Count; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: expected expression{{$}}
void pointer(int n) { if (n) ; else Count *x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: expected expression{{$}}
void star(int n) { do Count * n; while (n); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected expression{{$}}
void corrected(int n) { if (n) intt x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: use of undeclared identifier 'intt'; did you mean 'int'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: error: expected expression{{$}}
void correctedAlone(int n) { if (n) intt; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: use of undeclared identifier 'intt'; did you mean 'int'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: expected expression{{$}}
void correctedName(int n) { if (n) Countt x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: unknown type name 'Countt'; did you mean 'Count'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-19]]:13: note: 'Count' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:36: error: expected expression{{$}}
void tag(int n) { if (n) Tagged x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: must use 'struct' tag to refer to type 'Tagged'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: expected expression{{$}}
void tagAlone(int n) { if (n) Tagged; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: must use 'struct' tag to refer to type 'Tagged'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: expected expression{{$}}
void next(int n) { if (n) Count x; n = 1.0 + ""; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
// CHECK-NEXT: {{^}}END{{$}}
