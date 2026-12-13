// RUN: { ! %subc -D %s && ! %subc -x %s && ! %subc %s %s && ! %subc -E && %subc -h && ! %subc '-DG(' -DH=1 -E %s; } 2>&1 | %filecheck %s

// Command-line errors: the exit code is not 0.
// CHECK: Error: -D requires an argument
// CHECK-NEXT: Unknown option -x
// CHECK-NEXT: Use -h for help
// CHECK-NEXT: Error: multiple source files specified
// CHECK-NEXT: Error: source file not specified

// -h prints the usage and succeeds.
// CHECK-NEXT: Usage: {{.*}}subc [-c | -E] [-D<macro>[=<value>]] [--debug] <source-file>
// CHECK-NEXT: Options:
// CHECK: --debug
// CHECK: SOURCE_DATE_EPOCH

// A malformed -D is an error at its own "<command-line>" buffer; the other ones still work.
// CHECK: <command-line>:1:12: error: expected identifier or '...' in macro parameter list
// CHECK-NEXT: #define G( 1
// CHECK: {{^}}[1]{{$}}
[H]
