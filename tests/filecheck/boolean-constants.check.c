// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { %subc --target=aarch64-linux-gnu -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { %subc --target=arm64-apple-macos -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { %subc --target=x86_64-apple-macos -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Clang's warnings about `?:` and `<<` between constants as a truth value: a constant is a literal,
// or `-` and one, alone. And about a `!` on the left of `&`, where the value of an atomic object is
// not known to be a truth value. The diagnostics are Clang 18's.
// clang-format off
int i; _Bool b; _Atomic _Bool ab; _Atomic int ai; const _Bool cb = 1; struct { _Bool c : 1; } s;

void f1(void) { (void)(i || (i ? 2 : 3)); (void)(i || (i ? -2 : 3)); (void)(i || (i ? 2 : -3)); b = __extension__ (i ? 2 : 3); }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:30: warning: converting the result of '?:' with integer constants to a boolean always evaluates to 'true'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:56: warning: converting the result of '?:' with integer constants to a boolean always evaluates to 'true'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:83: warning: converting the result of '?:' with integer constants to a boolean always evaluates to 'true'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:116: warning: converting the result of '?:' with integer constants to a boolean always evaluates to 'true'{{$}}
// In parentheses, converted, another sign, or a character.
void f2(void) { (void)(i || (i ? 2 : 3u)); (void)(i || (i ? 2u : 3)); (void)(i || (i ? 2 : (3))); (void)(i || (i ? (2) : 3)); (void)(i || (i ? 2L : 3)); }
void f3(void) { (void)(i || (i ? +2 : 3)); (void)(i || (i ? -(2) : 3)); (void)(i || (i ? 'a' : 3)); b = i ? __extension__ 2 : 3; b = 2 ?: 3; }
// 0 and 1.
void f4(void) { (void)(i || (i ? 0 : 2)); (void)(i || (i ? 1 : 1)); (void)(i || (i ? -1 : 1)); (void)(i || (i ? 1 : 2)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:109: warning: converting the result of '?:' with integer constants to a boolean always evaluates to 'true'{{$}}
void g1(void) { (void)(i || (0 << 1)); (void)(i || (0 << i)); (void)(i || (1 << 1)); (void)(i || (1 << 1L)); (void)(i || (1L << 1)); (void)(i || (-0 << i)); }
void g2(void) { (void)(i || (1u << 31)); (void)(i || (2u << 31)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: warning: converting the result of '<<' to a boolean always evaluates to false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:55: warning: converting the result of '<<' to a boolean always evaluates to false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:72: warning: use of logical '||' with constant operand{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:72: note: use '|' for a bitwise operation{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:78: warning: converting the result of '<<' to a boolean always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:95: warning: use of logical '||' with constant operand{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:95: note: use '|' for a bitwise operation{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:101: warning: converting the result of '<<' to a boolean always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:119: warning: use of logical '||' with constant operand{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:119: note: use '|' for a bitwise operation{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:126: warning: converting the result of '<<' to a boolean always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:150: warning: converting the result of '<<' to a boolean always evaluates to false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:26: warning: use of logical '||' with constant operand{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:26: note: use '|' for a bitwise operation{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:33: warning: converting the result of '<<' to a boolean always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-16]]:58: warning: converting the result of '<<' to a boolean always evaluates to false{{$}}
void g3(void) { (void)(i || ((0) << 1)); (void)(i || (1 << (1))); (void)(i || ('a' << 1)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: warning: use of logical '||' with constant operand{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: note: use '|' for a bitwise operation{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:76: warning: use of logical '||' with constant operand{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:76: note: use '|' for a bitwise operation{{$}}
// The count is negative.
void g4(void) { (void)(i || (1 << -1)); (void)(i || (1 << 0x80000000u)); (void)(i || (1 << 0xffffffffffffffffu)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: warning: converting the result of '<<' to a boolean always evaluates to false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:50: warning: use of logical '||' with constant operand{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:50: note: use '|' for a bitwise operation{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:83: warning: use of logical '||' with constant operand{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:83: note: use '|' for a bitwise operation{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:32: warning: shift count is negative{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:56: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:89: warning: shift count >= width of type{{$}}

void n1(void) { (void)(!i & ab); (void)(!i & (ab)); (void)(!ab & ab); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: logical not is only applied to the left hand side of this bitwise operator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: note: add parentheses after the '!' to evaluate the bitwise operator first{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: note: add parentheses around left hand side expression to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:41: warning: logical not is only applied to the left hand side of this bitwise operator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:41: note: add parentheses after the '!' to evaluate the bitwise operator first{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:41: note: add parentheses around left hand side expression to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:60: warning: logical not is only applied to the left hand side of this bitwise operator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:60: note: add parentheses after the '!' to evaluate the bitwise operator first{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:60: note: add parentheses around left hand side expression to silence this warning{{$}}
void n2(void) { (void)(!i == ab); (void)(!i & (ab = 1)); (void)(!i & (i ? ab : ab)); (void)(!ab & b); (void)(!i & b); (void)(!i & cb); (void)(!i & s.c); }
void n3(void) { (void)(!ab & i); (void)(!ab == i); (void)(!i & ai); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: logical not is only applied to the left hand side of this bitwise operator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: note: add parentheses after the '!' to evaluate the bitwise operator first{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: note: add parentheses around left hand side expression to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:41: warning: logical not is only applied to the left hand side of this comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:41: note: add parentheses after the '!' to evaluate the comparison first{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:41: note: add parentheses around left hand side expression to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:59: warning: logical not is only applied to the left hand side of this bitwise operator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:59: note: add parentheses after the '!' to evaluate the bitwise operator first{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:59: note: add parentheses around left hand side expression to silence this warning{{$}}
// CHECK-NEXT: {{^}}END{{$}}
