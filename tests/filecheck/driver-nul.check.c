// RUN: printf '"a\0b";\n' > %t && %subc -E %t | tr '\0' @ | %filecheck %s

// -E prints the whole spelling of a token, even with a NUL character in it.
// CHECK: {{^}}"a@b";{{$}}
