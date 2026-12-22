// RUN: { ! %subc -fsyntax-only -ferror-limit=0 %s 2>&1; } | grep -E '^[^ ]+:[0-9]+:[0-9]+: ' | %filecheck %s

// "invalid operands to binary expression" names the types of the operands as written, before
// their implicit conversions: an array, a function, a short, a const or bit-field operand.
// clang-format off
int a[2]; short sh; const int ci = 1; int *p; enum E { X } en; char ch; void fn(void);
struct S { int b : 3; } st; float fl; _Bool bo; const char cs[3];
int x1 = sizeof(a * 2);
int x2 = sizeof(sh * p);
int x3 = sizeof(ci * p);
int x4 = sizeof(en * p);
int x5 = sizeof(ch < st);
int x6 = sizeof(fn * 2);
int x7 = sizeof(st.b * p);
int x8 = sizeof(fl % 2);
int x9 = sizeof(bo << 1.0);
int x10 = sizeof(cs * 2);
int x11 = sizeof(p < 1.0);
int x12 = sizeof(a == 1.0);
int x13 = sizeof((a) * 2);
int x14 = sizeof("ab" && st);
int x15 = sizeof(a & 1);
int x16 = sizeof(p * p);
int x17 = sizeof(sh + st);
int y1 = sizeof(p *= p);
int y2 = sizeof(sh %= 1.0);
int y3 = sizeof(fl <<= 1);
int y4 = sizeof(st += 1);
int y5 = sizeof(sh += st);

// CHECK: {{.*}}.c:8:19: error: invalid operands to binary expression ('int[2]' and 'int')
// CHECK-NEXT: {{.*}}.c:9:20: error: invalid operands to binary expression ('short' and 'int *')
// CHECK-NEXT: {{.*}}.c:10:20: error: invalid operands to binary expression ('const int' and 'int *')
// CHECK-NEXT: {{.*}}.c:11:20: error: invalid operands to binary expression ('enum E' and 'int *')
// CHECK-NEXT: {{.*}}.c:12:20: error: invalid operands to binary expression ('char' and 'struct S')
// CHECK-NEXT: {{.*}}.c:13:20: error: invalid operands to binary expression ('void (void)' and 'int')
// CHECK-NEXT: {{.*}}.c:14:22: error: invalid operands to binary expression ('int' and 'int *')
// CHECK-NEXT: {{.*}}.c:15:20: error: invalid operands to binary expression ('float' and 'int')
// CHECK-NEXT: {{.*}}.c:16:20: error: invalid operands to binary expression ('_Bool' and 'double')
// CHECK-NEXT: {{.*}}.c:17:21: error: invalid operands to binary expression ('const char[3]' and 'int')
// CHECK-NEXT: {{.*}}.c:18:20: error: invalid operands to binary expression ('int *' and 'double')
// CHECK-NEXT: {{.*}}.c:19:20: error: invalid operands to binary expression ('int[2]' and 'double')
// CHECK-NEXT: {{.*}}.c:20:22: error: invalid operands to binary expression ('int[2]' and 'int')
// CHECK-NEXT: {{.*}}.c:21:23: error: invalid operands to binary expression ('char[3]' and 'struct S')
// CHECK-NEXT: {{.*}}.c:22:20: error: invalid operands to binary expression ('int[2]' and 'int')
// CHECK-NEXT: {{.*}}.c:23:20: error: invalid operands to binary expression ('int *' and 'int *')
// CHECK-NEXT: {{.*}}.c:24:21: error: invalid operands to binary expression ('short' and 'struct S')
// CHECK-NEXT: {{.*}}.c:25:19: error: invalid operands to binary expression ('int *' and 'int *')
// CHECK-NEXT: {{.*}}.c:26:20: error: invalid operands to binary expression ('short' and 'double')
// CHECK-NEXT: {{.*}}.c:27:20: error: invalid operands to binary expression ('float' and 'int')
// CHECK-NEXT: {{.*}}.c:28:20: error: invalid operands to binary expression ('struct S' and 'int')
// CHECK-NEXT: {{.*}}.c:29:20: error: invalid operands to binary expression ('short' and 'struct S')
