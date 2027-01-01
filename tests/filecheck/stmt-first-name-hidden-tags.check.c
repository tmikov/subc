// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The name of a tag without its keyword at the start of a statement, where an object or a function hides
// the tag.
// clang-format off
struct b1 { int m; }; union u1 { int m; }; enum e1 { E1 }; void f1(int b1) { b1 x1; x1.m = 1; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:78: error: must use 'struct' tag to refer to type 'b1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:72: note: struct 'b1' is hidden by a non-type declaration of 'b1' here{{$}}
struct b2 { int m; }; union u2 { int m; }; enum e2 { E2 }; void f2(int b2) { b2 x2[1]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:78: error: must use 'struct' tag to refer to type 'b2'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:72: note: struct 'b2' is hidden by a non-type declaration of 'b2' here{{$}}
struct b3 { int m; }; union u3 { int m; }; enum e3 { E3 }; void f3(int b3) { b3 * x3; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:83: error: use of undeclared identifier 'x3'{{$}}
struct b4 { int m; }; union u4 { int m; }; enum e4 { E4 }; void f4(int b4) { b4 & x4; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:83: error: use of undeclared identifier 'x4'{{$}}
struct b5 { int m; }; union u5 { int m; }; enum e5 { E5 }; int b5(int); void f5(void) { b5 * x5; x5->m = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:89: error: must use 'struct' tag to refer to type 'b5'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:64: note: struct 'b5' is hidden by a non-type declaration of 'b5' here{{$}}
struct b6 { int m; }; union u6 { int m; }; enum e6 { E6 }; int b6(int); void f6(void) { b6 & x6; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:89: error: must use 'struct' tag to refer to type 'b6'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:64: note: struct 'b6' is hidden by a non-type declaration of 'b6' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:92: error: expected identifier or '('{{$}}
struct b7 { int m; }; union u7 { int m; }; enum e7 { E7 }; int b7(int); void f7(void) { b7 x7; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:89: error: must use 'struct' tag to refer to type 'b7'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:64: note: struct 'b7' is hidden by a non-type declaration of 'b7' here{{$}}
struct b8 { int m; }; union u8 { int m; }; enum e8 { E8 }; void f8(int b8) { b8; b8 + 1; b8(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:92: error: called object type 'int' is not a function or function pointer{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:78: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:85: warning: expression result unused{{$}}
struct b9 { int m; }; union u9 { int m; }; enum e9 { E9 }; int u9; void f9(void) { u9 x9; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:84: error: must use 'union' tag to refer to type 'u9'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:64: note: union 'u9' is hidden by a non-type declaration of 'u9' here{{$}}
struct b10 { int m; }; union u10 { int m; }; enum e10 { E10 }; int e10; extern int e10; void f10(void) { e10 x10; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:106: error: must use 'enum' tag to refer to type 'e10'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:84: note: enum 'e10' is hidden by a non-type declaration of 'e10' here{{$}}
struct b11 { int m; }; union u11 { int m; }; enum e11 { E11 }; int e11; void f11(void) { extern int e11; e11 x11; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:106: error: must use 'enum' tag to refer to type 'e11'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:101: note: enum 'e11' is hidden by a non-type declaration of 'e11' here{{$}}
struct b13 { int m; }; union u13 { int m; }; enum e13 { E13 }; void f13(int bb13) { struct bb13 { int m; }; b13 x13; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:109: error: must use 'struct' tag to refer to type 'b13'{{$}}
struct b14 { int m; }; union u14 { int m; }; enum e14 { E14 }; struct taggedd14 { int a14; } taggedd14; void f14(void) { taged14 x14; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:122: error: use of undeclared identifier 'taged14'; did you mean 'taggedd14'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:94: note: 'taggedd14' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:122: error: must use 'struct' tag to refer to type 'taggedd14'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:94: note: struct 'taggedd14' is hidden by a non-type declaration of 'taggedd14' here{{$}}
struct b15 { int m; }; union u15 { int m; }; enum e15 { E15 }; struct taggedd15 { int a15; } taggedd15; void f15(void) { taggd15 x15; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:122: error: use of undeclared identifier 'taggd15'; did you mean 'taggedd15'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:94: note: 'taggedd15' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:122: error: must use 'struct' tag to refer to type 'taggedd15'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:94: note: struct 'taggedd15' is hidden by a non-type declaration of 'taggedd15' here{{$}}
struct b16 { int m; }; union u16 { int m; }; enum e16 { E16 }; struct taggedd16 { int a16; } taggedd16; void f16(void) { taggd16; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:122: error: use of undeclared identifier 'taggd16'; did you mean 'taggedd16'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:94: note: 'taggedd16' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:122: warning: expression result unused{{$}}
struct b17 { int m; }; union u17 { int m; }; enum e17 { E17 }; int g17(int) __attribute__((overloadable)); long g17(long) __attribute__((overloadable)); struct g17 { int m; }; void f17(void) { g17 x17; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:194: error: must use 'struct' tag to refer to type 'g17'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:113: note: struct 'g17' is hidden by a non-type declaration of 'g17' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:68: note: struct 'g17' is hidden by a non-type declaration of 'g17' here{{$}}
struct b18 { int m; }; union u18 { int m; }; enum e18 { E18 }; typedef int t18; struct t18 { int m; }; void f18(void) { t18 x18; x18 = 1; }
struct b19 { int m; }; union u19 { int m; }; enum e19 { E19 }; enum { b19 }; void f19(void) { b19 x19; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:95: error: must use 'struct' tag to refer to type 'b19'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:71: note: struct 'b19' is hidden by a non-type declaration of 'b19' here{{$}}
struct taggedd1 { int a1; } taggedd1; void f1(void) { taggedx1 x1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: conflicting types for 'f1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-59]]:65: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:55: error: use of undeclared identifier 'taggedx1'; did you mean 'taggedd1'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:29: note: 'taggedd1' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:55: error: must use 'struct' tag to refer to type 'taggedd1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:29: note: struct 'taggedd1' is hidden by a non-type declaration of 'taggedd1' here{{$}}
struct taggedd2 { int a2; } taggedd2; void f2(void) { taggedx2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: conflicting types for 'f2'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-63]]:65: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:55: error: use of undeclared identifier 'taggedx2'; did you mean 'taggedd2'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:29: note: 'taggedd2' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:55: warning: expression result unused{{$}}
struct taggedd3 { int a3; }; int taggedd3(void); void f3(void) { taggedx3 * x3; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:55: error: conflicting types for 'f3'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-66]]:65: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:66: error: use of undeclared identifier 'taggedx3'; did you mean 'taggedd3'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:34: note: 'taggedd3' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:66: error: must use 'struct' tag to refer to type 'taggedd3'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:34: note: struct 'taggedd3' is hidden by a non-type declaration of 'taggedd3' here{{$}}
// CHECK-NEXT: {{^}}END{{$}}
