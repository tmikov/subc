// RUN: { ! %subc '-DA=x\' -DB=2 '-DC=/*' -DD=3 -E %s 2>&1; } | %filecheck %s

// Each -D is a directive of its own: a value ending in a backslash does not splice the next -D
// into it, and an unterminated comment does not swallow it (but is still an error).
// CHECK: <command-line>:1:{{[0-9]+}}: error: unterminated comment
// CHECK: {{^}}[x \] [2] [] [3]{{$}}
[A] [B] [C] [D]
