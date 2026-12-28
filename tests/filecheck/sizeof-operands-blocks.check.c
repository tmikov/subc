// RUN: %subc --target=arm64-apple-macos -fsyntax-only %s 2>&1 | %filecheck %s

// A block pointer to a function that returns a pointer to an array of variable length is variably
// modified for Clang, and runs in `sizeof`.

extern int i;
int x = sizeof(int (*(^)(void))[i / 0]);
// CHECK: {{.*}}:[[@LINE-1]]:35: warning: division by zero is undefined
// CHECK-NOT: {{warning|error}}:
