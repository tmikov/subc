// RUN: { o() { echo "== $*"; %subc -fsyntax-only "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o; o -pedantic; echo END; } | %filecheck %s

// Array sizes at file scope, by default and under -pedantic: an integer constant expression
// gives a constant array, with the overflow warnings of its evaluated operations, Clang's error
// for a negative size and the zero-size extension; any other size is a variable length array,
// which a declaration at file scope folds to a constant (Clang's warning at the name) unless
// the fold fails, meets undefined behaviour or gives a negative size (Clang's error at the
// name). The shift-overflow warning is given wherever the shift is, evaluated or not.
// clang-format off
int a1[2147483647 + 1];
int a2[(2147483647 + 1) + (2147483647 + 1)];
int a3[(int)(1.0 + 1.0)];
int a4[(int)1e10];
int a5[1 / 0];
int a6[(int)(1.0 + 1.0) - 5];
int a7[0 && 1 / 0];
int a8[1 ? 2 : 1 / 0];
int a9[(1, 2)];
int a10[-1];
int a11[0];
int a12[(int)(0.5 + 0.5) - 1];
typedef int T1[(int)(1.0 + 1.0)];
typedef int T2[(int)(1.0 + 1.0) - 5];
typedef int T3[1 / 0];
int (*p1)[(int)(1.0 + 1.0)];
int (*p2)[1 / 0];
int a13[2][(int)(1.0 + 1.0)];
int a14[(int)(1.0 + 1.0)][(int)(1.0 + 1.0)];
int (*f1(void))[1 / 0];
int a15[1.5];
int a16[2 << 31];
int a17[(int)(1.0 + 1.0) + (4 << 31)];
extern int r1[2];
int r1[(int)(1.0 + 1.0)];
int a18[sizeof(int[(int)(1.0 + 1.0)])];
int a19[1 << 32];
int a20[0 ? 2147483647 + 1 : 3];
int a21[(2147483647 + 1) ? 1 : 2];
int a22[2][1 / 0];
int (*a23[2])[1 / 0];
int a24[sizeof(2 << 31)];
int a25[0 && (2 << 31) ? 1 : 2];

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== {{$}}
// CHECK-NEXT: {{.*}}.c:10:19: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:10:8: error: 'a1' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:11:20: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:11:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:11:25: warning: overflow in expression; result is 0 with type 'int'
// CHECK-NEXT: {{.*}}.c:12:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:13:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:14:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:15:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:18:9: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:18:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:19:9: error: 'a10' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:21:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:22:13: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:23:13: error: array size is negative
// CHECK-NEXT: {{.*}}.c:24:13: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:25:7: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:26:7: error: variably modified type declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:27:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:28:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:29:7: error: function declaration cannot have variably modified type
// CHECK-NEXT: {{.*}}.c:30:9: error: size of array has non-integer type 'double'
// CHECK-NEXT: {{.*}}.c:31:11: warning: signed shift result (0x100000000) requires 34 bits to represent, but 'int' only has 32 bits
// CHECK-NEXT: {{.*}}.c:32:31: warning: signed shift result (0x200000000) requires 35 bits to represent, but 'int' only has 32 bits
// CHECK-NEXT: {{.*}}.c:32:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:34:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:35:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:36:9: error: 'a19' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:38:21: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:39:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:40:7: error: variably modified type declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:41:18: warning: signed shift result (0x100000000) requires 34 bits to represent, but 'int' only has 32 bits
// CHECK-NEXT: {{.*}}.c:42:17: warning: signed shift result (0x100000000) requires 34 bits to represent, but 'int' only has 32 bits
// CHECK-NEXT: {{^}}== -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:10:19: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:10:8: error: 'a1' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:11:20: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:11:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:11:25: warning: overflow in expression; result is 0 with type 'int'
// CHECK-NEXT: {{.*}}.c:11:8: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}.c:12:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:13:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:14:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:15:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:16:8: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}.c:18:9: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:18:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:19:9: error: 'a10' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:20:9: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}.c:21:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:22:13: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:23:13: error: array size is negative
// CHECK-NEXT: {{.*}}.c:24:13: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:25:7: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:26:7: error: variably modified type declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:27:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:28:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:29:7: error: function declaration cannot have variably modified type
// CHECK-NEXT: {{.*}}.c:30:9: error: size of array has non-integer type 'double'
// CHECK-NEXT: {{.*}}.c:31:11: warning: signed shift result (0x100000000) requires 34 bits to represent, but 'int' only has 32 bits
// CHECK-NEXT: {{.*}}.c:31:9: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}.c:32:31: warning: signed shift result (0x200000000) requires 35 bits to represent, but 'int' only has 32 bits
// CHECK-NEXT: {{.*}}.c:32:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:34:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:35:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:36:9: error: 'a19' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:38:21: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:39:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:40:7: error: variably modified type declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:41:18: warning: signed shift result (0x100000000) requires 34 bits to represent, but 'int' only has 32 bits
// CHECK-NEXT: {{.*}}.c:42:17: warning: signed shift result (0x100000000) requires 34 bits to represent, but 'int' only has 32 bits
// CHECK-NEXT: {{^}}END{{$}}
