// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning): ' | %filecheck %s

// An array, a function or the address of an object as a truth value, in parentheses too. Nothing is
// said of one in the text of a macro, nor of an argument of a macro if the operator is in the text
// of one.
// clang-format off
struct S { int a; } s;
int i, arr[3], *p;
int f1(int);
void fv(void);
int x01 = (arr) ? 1 : 2;
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:12: warning: address of array 'arr' will always evaluate to 'true'{{$}}
int x02 = ((arr)) ? 1 : 2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: warning: address of array 'arr' will always evaluate to 'true'{{$}}
int x03 = (fv) ? 1 : 2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: warning: address of function 'fv' will always evaluate to 'true'{{$}}
int x04 = (&i) ? 1 : 2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: warning: address of 'i' will always evaluate to 'true'{{$}}
int x05 = &(i) ? 1 : 2;
int x06 = !(arr);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: warning: address of array 'arr' will always evaluate to 'true'{{$}}
int x07 = (arr) && 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: warning: address of array 'arr' will always evaluate to 'true'{{$}}
int x08 = (arr) == 0;
int x09 = arr == 0;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: warning: comparison of array 'arr' equal to a null pointer is always false{{$}}
int x10 = ("a") ? 1 : 2;
int x11 = (i, arr) ? 1 : 2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: error: initializer element is not a compile-time constant{{$}}
int y01 = 2.5 ? s : 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: incompatible operand types ('struct S' and 'int'){{$}}
int y02 = (arr) ? s : 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: incompatible operand types ('struct S' and 'int'){{$}}
// Macros.
#define BOOL _Bool
#define TRUTH _Bool m01 =
#define ID(x) x
#define NOT !
#define QUESTION ?
#define EQ ==
#define ARR arr
TRUTH arr;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:7: warning: address of array 'arr' will always evaluate to 'true'{{$}}
BOOL m02 = ID((arr));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: address of array 'arr' will always evaluate to 'true'{{$}}
_Bool m03 = ARR;
int m04 = NOT arr;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: warning: address of array 'arr' will always evaluate to 'true'{{$}}
int m05 = NOT ID(arr);
int m06 = arr QUESTION 1 : 2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: warning: address of array 'arr' will always evaluate to 'true'{{$}}
int m07 = arr EQ 0;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: warning: comparison of array 'arr' equal to a null pointer is always false{{$}}
int m08 = ID(arr) EQ 0;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: warning: comparison of array 'arr' equal to a null pointer is always false{{$}}
_Bool m09 = ID(arr);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: address of array 'arr' will always evaluate to 'true'{{$}}
// In bodies.
#define IF if
#define WHILE while
#define DO do
#define RETURN return
void a01(void) { if (arr) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: address of array 'arr' will always evaluate to 'true'{{$}}
void a02(void) { if ((arr)) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: address of array 'arr' will always evaluate to 'true'{{$}}
void a03(void) { if ((fv)) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: address of function 'fv' will always evaluate to 'true'{{$}}
void a04(void) { while ((arr)) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: address of array 'arr' will always evaluate to 'true'{{$}}
void a05(void) { do ; while ((arr)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: warning: address of array 'arr' will always evaluate to 'true'{{$}}
void a06(void) { for (; (arr); ) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: address of array 'arr' will always evaluate to 'true'{{$}}
void a07(void) { IF (arr) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: address of array 'arr' will always evaluate to 'true'{{$}}
void a08(void) { IF ((arr)) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: address of array 'arr' will always evaluate to 'true'{{$}}
void a09(void) { IF (ID(arr)) { } }
void a10(void) { WHILE (arr) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: address of array 'arr' will always evaluate to 'true'{{$}}
void a11(void) { DO ; while (arr); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: address of array 'arr' will always evaluate to 'true'{{$}}
void a12(void) { DO ; while (ID(arr)); }
_Bool b01(void) { RETURN arr; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: address of array 'arr' will always evaluate to 'true'{{$}}
_Bool b02(void) { RETURN (arr); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: address of array 'arr' will always evaluate to 'true'{{$}}
_Bool b03(void) { RETURN ID(arr); }
int b04(void) { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
