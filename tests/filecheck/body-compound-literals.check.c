// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A compound literal in a function has automatic storage duration: any initializer, and an address
// that is no constant. What constant expressions read of it is what they read of one at file scope,
// if all of its initializer has a value.
// clang-format off
struct S { int a, b; } s; const struct S cs = {40, 1}; union U { int a; char *p; };
extern int arr[4], g, *p; const int ci = 7;
int f1(int), fp(int *), fs(struct S); void fv(void);

// Any initializer.
void a01(int i) {
  p = (int[]){i, f1(i), g}; fs((struct S){i, i++}); p = &(int){i}; fp((int[3]){[1] = i});
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: warning: unsequenced modification and access to 'i'{{$}}
void a02(int i) {
  (struct S){.b = i}.b = 3; (int){i}++; i = (int[]){i, 2}[1]; p = (int[2]){[0 ... 1] = f1(i)};
}
void a03(int i, struct S t) {
  t = (struct S){i}; fs((struct S){t.a, t.b}); (union U){.p = (char[2]){i}};
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: warning: expression result unused{{$}}
void a04(int i) {
  (int[]){fv()}; (struct S){1, 2, 3}; (int){}; (struct S){.c = i}; (int[-1]){i}; (int[i]){1};
}
// CHECK: {{^}}{{.*}}:[[@LINE-2]]:11: error: initializing 'int' with an expression of incompatible type 'void'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:35: warning: excess elements in struct initializer{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:60: error: field designator 'c' does not refer to any field in type 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:73: error: array size is negative{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:82: error: variable-sized object may not be initialized{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:18: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:39: warning: expression result unused{{$}}
int *a05(int i) { p = (int *){&i}; p = (int[]){i}; return p; }
// At file scope still constants.
int *b01 = (int[]){1, 2}, *b02 = &(int){3};
int *b03 = (int[]){g, 2};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: initializer element is not a compile-time constant{{$}}
struct S *b04 = &(struct S){1, f1(1)};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: initializer element is not a compile-time constant{{$}}

// The values read of one, for what waits, and the elements of an array only if they are const.
void c01(int i) {
  arr[(int){5}]; arr[(struct S){.b = 6}.b]; arr[(const int[]){7, 8}[1]]; arr[(int[]){7, 8}[1]];
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:3: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-39]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:42: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:18: warning: array index 6 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-42]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:71: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:45: warning: array index 8 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-45]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:94: warning: expression result unused{{$}}
void c02(int i) {
  i / (int){0}; i << (struct S){40}.a; i % (const int[2]){1}[1]; c02((long){5000000000});
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:19: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:19: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:42: warning: remainder by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:42: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:70: warning: implicit conversion from 'long' to 'int' changes value from 5000000000 to 705032704{{$}}
void c03(int i) {
  arr[(struct S){i, 6}.b]; arr[(struct S){6, i}.a]; arr[(const int[]){9, i}[0]]; arr[(int){i}];
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:50: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:79: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:94: warning: expression result unused{{$}}
void c04(int i) {
  arr[(struct S){cs.a, ci}.b]; arr[((struct S){(struct S){8, 9}.b}).a];
  arr[((const struct S[]){cs, {3, 4}})[0].a];
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:3: warning: array index 7 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-70]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:70: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:32: warning: array index 9 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-73]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:44: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:3: warning: array index 40 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-76]]:1: note: array 'arr' declared here{{$}}
void c05(int i) {
  arr[((struct S){(int){10}, (struct S){11, i}.b}).a]; arr[(union U){.a = 12}.a];
  arr[(union U){.p = 0}.a];
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:53: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:80: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:56: warning: array index 12 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-84]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:26: warning: expression result unused{{$}}
void c06(int i) {
  arr[*(int *){&(int){13}}]; arr[*&(int){14}]; arr[(struct S){2147483647 + 1, 15}.b];
  arr[(struct S){1 / 0, 15}.b];
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:27: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:3: warning: array index 13 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-92]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:45: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:30: warning: array index 14 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-95]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:84: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:48: warning: array index 15 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-98]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:20: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:30: warning: expression result unused{{$}}
void c07(int i) {
  arr[((const int *[]){&ci, &i}[0] == &ci) * 16]; arr[*(const int *const[]){&ci, &i}[0]];
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:88: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:51: warning: array index 7 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-107]]:1: note: array 'arr' declared here{{$}}
void c08(int i) {
  arr[(const int[4]){[0 ... 2] = 17}[2]]; arr[(const int[4]){[0 ... 2] = i, 18}[3]];
  arr[(volatile int){19}];
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:40: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:3: warning: array index 17 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-114]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:83: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:25: warning: expression result unused{{$}}
void c09(int i) {
  arr[(const struct S[1]){(const struct S){20, 1}}[0].a];
  arr[(const struct S[1]){(const struct S){21, i}}[0].a];
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:56: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:3: warning: array index 20 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-123]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:56: warning: expression result unused{{$}}

// Constant expressions: an index that is none, or its value if it is not 0.
void d01(int i) {
  (int[1]){[(int){5}] = 0}; (int[1]){[(struct S){6}.b] = 0};
  (int[1]){[(const int[]){7, 8}[1]] = 0}; (int[1]){[(int[]){7, 8}[1]] = 0};
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:13: error: array designator index (5) exceeds array bounds (1){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:13: error: array designator index (8) exceeds array bounds (1){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:53: error: expression is not an integer constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:53: note: subexpression not valid in a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:53: note: declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:29: warning: expression result unused{{$}}
void d02(int i) {
  (int[1]){[(int){i}] = 0}; (int[1]){[(struct S){6, i}.a] = 0};
  (int[1]){[&(int){1} == &(int){1}] = 0}; (int[1]){[&(int){1} != 0] = 0};
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:19: error: expression is not an integer constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:53: error: expression is not an integer constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:13: error: expression is not an integer constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:23: note: comparison of addresses of literals has unspecified value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:53: error: array designator index (1) exceeds array bounds (1){{$}}
void d03(int i) {
  (int[1]){[((int[4]){0} + 3) - (int[4]){0}] = 0}; (int[1]){[(int){-5}] = 0};
  (int[1]){[(struct S){-6, 1}.a] = 0};
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:31: error: expression is not an integer constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:62: error: array designator value '-5' is negative{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:13: error: array designator value '-6' is negative{{$}}
// In a structure defined in a function Clang takes one for a static one.
void d05(int i) {
  (void)sizeof(struct { int a : (int){3}; }); (void)sizeof(struct { int a : (int){i}; });
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:82: error: initializer element is not a compile-time constant{{$}}
void d04(int i) {
  (int[1]){[&((int[4]){0})[3] - &((int[4]){0})[1]] = 0};
  (int[1]){[&(struct S){1}.a == &(struct S){1}.b] = 0};
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:31: error: expression is not an integer constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:13: error: expression is not an integer constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:30: note: comparison of addresses of literals has unspecified value{{$}}
// CHECK-NEXT: {{^}}END{{$}}
