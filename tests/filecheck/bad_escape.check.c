// RUN: { ! %subc %s 2>&1; } | %filecheck %s

"\xZZ"; // CHECK: {{.*}}.c:[[@LINE]]:2: error: \x used with no following hex digits

// Hex escapes must fit in a byte (C99 6.4.4.4p9); leading zeros don't count.
"\x0000ff"; // CHECK-NOT: {{.*}}.c:[[@LINE]]:
"\x100"; // CHECK: {{.*}}.c:[[@LINE]]:2: error: hex escape sequence out of range in string literal
// CHECK-NEXT: "\x100";
// CHECK-NEXT:  ^~~~~
"a\xabcdef0123"; // CHECK: {{.*}}.c:[[@LINE]]:3: error: hex escape sequence out of range in string literal
