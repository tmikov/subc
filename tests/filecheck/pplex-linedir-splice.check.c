// RUN: %subc -E %s | %filecheck %s

// A #line directive followed by a spliced line maps the lines after the splice too.
// clang-format off

#line 10 "f1.c"
int a\
b;
int c;
// CHECK: # 10 "f1.c"
// CHECK-NEXT: int ab
// CHECK-NEXT: ;
// CHECK-NEXT: int c;

#line 100
int d\
e;
int f;
// CHECK-NEXT: # 100
// CHECK-NEXT: int de
// CHECK-NEXT: ;
// CHECK-NEXT: int f;
