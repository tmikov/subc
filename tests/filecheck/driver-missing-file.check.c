// RUN: { ! %subc %s.missing 2>&1; } | %filecheck %s
// RUN: { ! %subc -E %s.missing 2>&1; } | %filecheck %s

// A source file that cannot be read is an error: the exit code is not 0.
// CHECK: Error: cannot read file '{{.*}}driver-missing-file.check.c.missing'
