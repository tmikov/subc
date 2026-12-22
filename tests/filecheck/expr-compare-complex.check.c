// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1; } | %filecheck %s

// Complex values have no order: `<`, `>`, `<=` and `>=` with a complex common type are invalid
// operands, named as written, evaluated or not; `==` and `!=` compare them.
// clang-format off
_Complex float cf; _Complex double cd; double d; int i; _Complex int ci;
int z1 = sizeof(cf < cf);
int z2 = sizeof(cd > 1.0);
int z3 = sizeof(1.0 <= cd);
int z4 = sizeof(cf >= d);
int z5 = sizeof(ci < 1);
int z6 = sizeof(i > ci);
int z7 = sizeof(cf == cf);
int z8 = sizeof(cf != 1.0);
int z9 = sizeof(ci < ci);
int z10 = (cf < cf);

// CHECK: {{.*}}.c:7:20: error: invalid operands to binary expression ('_Complex float' and '_Complex float')
// CHECK-NEXT: int z1 = sizeof(cf < cf);
// CHECK-NEXT: {{^ *}}^
// CHECK: {{.*}}.c:8:20: error: invalid operands to binary expression ('_Complex double' and 'double')
// CHECK: {{.*}}.c:9:21: error: invalid operands to binary expression ('double' and '_Complex double')
// CHECK: {{.*}}.c:10:20: error: invalid operands to binary expression ('_Complex float' and 'double')
// CHECK: {{.*}}.c:11:20: error: invalid operands to binary expression ('_Complex int' and 'int')
// CHECK: {{.*}}.c:12:19: error: invalid operands to binary expression ('int' and '_Complex int')
// CHECK-NOT: :13:
// CHECK-NOT: :14:
// CHECK: {{.*}}.c:15:20: error: invalid operands to binary expression ('_Complex int' and '_Complex int')
// CHECK: {{.*}}.c:16:15: error: invalid operands to binary expression ('_Complex float' and '_Complex float')
// CHECK-NOT: error
