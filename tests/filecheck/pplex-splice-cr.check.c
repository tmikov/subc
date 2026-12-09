// RUN: printf 'int a\\\r\r\nb;\n' > %t && %subc -E %t | %filecheck %s

// Only the CR of CR LF belongs to the new-line, so a backslash followed by CR CR LF is not a
// line splice (gcc and clang agree): "a" and "b" stay on separate lines.
// CHECK: int a{{.*}}
// CHECK-NEXT: b;
