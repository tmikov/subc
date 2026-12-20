// RUN: { ! %subc -Xsubc-token-stream %s 2>&1; } | %filecheck %s

"\xZZ"; // CHECK: {{.*}}.c:[[@LINE]]:2: error: \x used with no following hex digits

// Hex escapes must fit in a byte (C99 6.4.4.4p9); leading zeros don't count.
"\x0000ff"; // CHECK-NOT: {{.*}}.c:[[@LINE]]:
"\x100"; // CHECK: {{.*}}.c:[[@LINE]]:2: error: hex escape sequence out of range in string literal
// CHECK-NEXT: "\x100";
// CHECK-NEXT:  ^~~~~
"a\xabcdef0123"; // CHECK: {{.*}}.c:[[@LINE]]:3: error: hex escape sequence out of range in string literal

// Every escape error is reported at the backslash, with a range over the escape.
"ab\777"; // CHECK: {{.*}}.c:[[@LINE]]:4: error: octal escape sequence out of range in string literal
// CHECK-NEXT: "ab\777";
// CHECK-NEXT:    ^~~~
"ab\u12"; // CHECK: {{.*}}.c:[[@LINE]]:4: error: incomplete universal character name in string literal
// CHECK-NEXT: "ab\u12";
// CHECK-NEXT:    ^~~~
"ab\q"; // CHECK: {{.*}}.c:[[@LINE]]:4: error: unknown escape sequence '\q' in string literal
// CHECK-NEXT: "ab\q";
// CHECK-NEXT:    ^~
