// RUN: { ! %subc -Xsubc-token-stream %s 2>&1; } | %filecheck %s

// A backslash left at the end of a line by splicing "\\" + new-line + new-line (C11 5.1.1.2p1
// phase 2 removes only one backslash-new-line) ends the literal with an error.
// clang-format off

"a\\

// CHECK: {{.*}}.c:[[@LINE-2]]:3: error: unterminated escape sequence
'\\

// CHECK: {{.*}}.c:[[@LINE-2]]:2: error: unterminated escape sequence
int x;
