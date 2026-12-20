// RUN: { o() { echo "== $*"; %subc -fsyntax-only "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o; o -pedantic; echo END; } | %filecheck %s

// The operand of `_Alignas` at file scope: an integer constant expression, with the overflow
// warnings of its evaluated operations and no folding ('aligned' attribute requires integer
// constant, with the evaluator's note, or at the operand that is not a constant).
// clang-format off
_Alignas((int)(1.0 + 1.0)) int al1;
_Alignas(0) int al3;
_Alignas(2147483647 + 1) int al5;
_Alignas(1 / 0) int al6;
_Alignas((-2147483647 - 1) / -1) int al7;
_Alignas(4294967296) int al10;
_Alignas(1.5) int al12;
_Alignas((int)1e10) int al13;
_Alignas(sizeof(int[(int)(1.0 + 1.0)])) int al14;
_Alignas(16) int al15;
_Alignas((1 << 32) + 1 / 0) int al16;
_Alignas((int)1e10 + (2147483647 + 1)) int al17;
_Alignas(1 ? 8 : 1 / 0) int al18;
_Alignas(8 + 0 * sizeof(int[(int)(1.0 + 1.0)])) int al19;
_Alignas(2 << 31) char al20;

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== {{$}}
// CHECK-NEXT: {{.*}}.c:7:10: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}.c:9:21: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:10:10: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}.c:10:12: note: division by zero
// CHECK-NEXT: {{.*}}.c:11:10: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}.c:11:28: note: value 2147483648 is outside the range of representable values of type 'int'
// CHECK-NEXT: {{.*}}.c:13:10: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}.c:14:10: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}.c:14:10: note: value 1.0E+10 is outside the range of representable values of type 'int'
// CHECK-NEXT: {{.*}}.c:15:10: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}.c:17:10: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}.c:17:24: note: division by zero
// CHECK-NEXT: {{.*}}.c:18:10: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}.c:18:10: note: value 1.0E+10 is outside the range of representable values of type 'int'
// CHECK-NEXT: {{.*}}.c:20:18: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}.c:21:12: warning: signed shift result (0x100000000) requires 34 bits to represent, but 'int' only has 32 bits
// CHECK-NEXT: {{^}}== -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:7:10: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}.c:9:21: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:10:10: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}.c:10:12: note: division by zero
// CHECK-NEXT: {{.*}}.c:11:10: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}.c:11:28: note: value 2147483648 is outside the range of representable values of type 'int'
// CHECK-NEXT: {{.*}}.c:13:10: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}.c:14:10: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}.c:14:10: note: value 1.0E+10 is outside the range of representable values of type 'int'
// CHECK-NEXT: {{.*}}.c:15:10: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}.c:17:10: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}.c:17:24: note: division by zero
// CHECK-NEXT: {{.*}}.c:18:10: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}.c:18:10: note: value 1.0E+10 is outside the range of representable values of type 'int'
// CHECK-NEXT: {{.*}}.c:20:18: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}.c:21:12: warning: signed shift result (0x100000000) requires 34 bits to represent, but 'int' only has 32 bits
// CHECK-NEXT: {{^}}END{{$}}
