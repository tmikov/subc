// RUN: ! %c99 -c %s 2>&1 | %filecheck %s

char* s1 = "\xZZ";  // CHECK: [[@LINE]]:13: error: invalid hex escape sequence
char* s2 = "\099";  // CHECK: [[@LINE]]:13: error: invalid octal escape sequence
