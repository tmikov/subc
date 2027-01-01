// Arrays declared `register`, which are no pointers as operands: of an operator with two of them
// the first alone gets the error, and only an operator that looks at both by itself gives two.
//
// RUN: { ! %subc --target=x86_64-linux-gnu -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

int n, *p;

void both(void) {
  register int a[2], b[3];
  register int m[2][2];
  p = n ? a : b;
// CHECK: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:11: error: address of register variable requested{{$}}
  n = a == b;
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:7: error: address of register variable requested{{$}}
  n = a != b;
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:7: error: address of register variable requested{{$}}
  n = a < b;
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:7: error: address of register variable requested{{$}}
  n = a >= b;
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:7: error: address of register variable requested{{$}}
  n = a - b;
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:7: error: address of register variable requested{{$}}
  n = a + b;
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:7: error: address of register variable requested{{$}}
  n = a * b;
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:7: error: address of register variable requested{{$}}
  n = a << b;
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:7: error: address of register variable requested{{$}}
  n = a & b;
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:7: error: address of register variable requested{{$}}
  n = a && b;
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:7: error: address of register variable requested{{$}}
  n = a || b;
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:7: error: address of register variable requested{{$}}
  n = a[b];
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:7: error: address of register variable requested{{$}}
  a = b;
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:5: error: array type 'int[2]' is not assignable{{$}}
  a += b;
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:8: error: address of register variable requested{{$}}
  a -= b;
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:8: error: address of register variable requested{{$}}
  a <<= b;
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:3: error: address of register variable requested{{$}}
  p = a ?: b;
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:7: error: address of register variable requested{{$}}
  (void)(a, b);
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:10: error: address of register variable requested{{$}}
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-2]]:13: error: address of register variable requested{{$}}
  n = m[0] == m[1];
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:7: error: address of register variable requested{{$}}
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-2]]:15: error: address of register variable requested{{$}}
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-6]]:10: warning: left operand of comma operator has no effect{{$}}
}

void one(void) {
  register int a[2];
  p = n ? a : p;
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:11: error: address of register variable requested{{$}}
  p = n ? p : a;
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:15: error: address of register variable requested{{$}}
  n = a == p;
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:7: error: address of register variable requested{{$}}
  n = p == a;
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:12: error: address of register variable requested{{$}}
  n = p - a;
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:11: error: address of register variable requested{{$}}
  n = p && a;
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:12: error: address of register variable requested{{$}}
  n = 0 [a];
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:10: error: address of register variable requested{{$}}
  p += a;
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:8: error: address of register variable requested{{$}}
  a += 1;
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:5: error: invalid operands to binary expression ('int[2]' and 'int'){{$}}
  a -= p;
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:5: error: invalid operands to binary expression ('int[2]' and 'int *'){{$}}
  a *= 2;
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:5: error: invalid operands to binary expression ('int[2]' and 'int'){{$}}
  a >>= 2;
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:3: error: address of register variable requested{{$}}
  n = n ? a[0] : *a;
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-1]]:11: error: address of register variable requested{{$}}
// CHECK-NEXT: {{^}}{{.*}}register-arrays.check.c:[[@LINE-2]]:19: error: address of register variable requested{{$}}
  n = sizeof a + sizeof(a);
}
// CHECK-NEXT: END
