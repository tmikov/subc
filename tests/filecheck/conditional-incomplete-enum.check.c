// RUN: { echo BEGIN; ! %subc --target=x86_64-linux-gnu -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^(BEGIN|END)|^[^ ]+: (error|warning|note): ' | %filecheck %s

// `?:` with an incomplete enumeration on both sides, which has that type, as of a structure; it is
// of no use for most. Another type on a side is an error. The diagnostics are Clang 18's.
// clang-format off
// CHECK: BEGIN
int n; void v(void);
enum E; enum E *pe; const enum E *ce; enum F; enum F *pf;
int takes(enum E);

void a01(void) { (void)(n ? *pe : *pe); (void)(n ? *pe : *ce); (void)(n ? *ce : *ce); }
void a02(void) { n ? *pe : *pe; (void)(n ? *pe : (n ? *ce : *pe)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: warning: expression result unused{{$}}
void a03(void) { __typeof__(n ? *pe : *pe) *q = pe; (void)q; (void)(n ? *pe : v()); }

void b03(void) { (void)(n ? *pe : *pf); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: incompatible operand types ('enum E' and 'enum F'){{$}}
void b05(void) { (void)(n ? *pe : 1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: incompatible operand types ('enum E' and 'int'){{$}}
void b07(void) { (void)(n ? (n, *pe) : *pe); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: incomplete type 'enum E' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:6: note: forward declaration of 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:30: warning: left operand of comma operator has no effect{{$}}
void b08(void) { (void)sizeof(n ? *pe : *pe); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: invalid application of 'sizeof' to an incomplete type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-18]]:6: note: forward declaration of 'enum E'{{$}}
void b09(void) { (void)(*pe ?: *pe); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: used type 'enum E' where arithmetic or pointer type is required{{$}}
void b13(void) { (void)&(n ? *pe : *pe); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: cannot take the address of an rvalue of type 'enum E'{{$}}
void b14(void) { *pe = n ? *pe : *pe; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: incomplete type 'enum E' is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-25]]:6: note: forward declaration of 'enum E'{{$}}
void b15(void) { int k = n ? *pe : *pe; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: initializing 'int' with an expression of incompatible type 'enum E'{{$}}
void b16(void) { *pe; *pe = *pe; n = *pe; *pe = 1; -*pe; *pe + 1; if (*pe) n++; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: incomplete type 'enum E' is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-30]]:6: note: forward declaration of 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:36: error: assigning to 'int' from incompatible type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:47: error: incomplete type 'enum E' is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-33]]:6: note: forward declaration of 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:52: error: invalid argument type 'enum E' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:62: error: invalid operands to binary expression ('enum E' and 'int'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:67: error: statement requires expression of scalar type ('enum E' invalid){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:18: warning: expression result unused{{$}}
void b18(void) { ((enum E)n); (void)(enum E)n; (n ? *pe : *pe) + 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: cast to incomplete type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-40]]:6: note: forward declaration of 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: error: cast to incomplete type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-42]]:6: note: forward declaration of 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:64: error: invalid operands to binary expression ('enum E' and 'int'){{$}}
int b19 = sizeof(n ? *pe : *pf);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: incompatible operand types ('enum E' and 'enum F'){{$}}
// CHECK-NEXT: END
