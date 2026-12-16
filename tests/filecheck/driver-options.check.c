// RUN: { ! %subc -D %s && ! %subc -x %s && ! %subc %s %s && ! %subc -E && %subc -h && ! %subc '-DG(' -DH=1 -E %s; } 2>&1 | %filecheck %s

// Command-line errors: the exit code is not 0.
// CHECK: Error: -D requires an argument
// CHECK-NEXT: Unknown option -x
// CHECK-NEXT: Use -h for help
// CHECK-NEXT: Error: multiple source files specified
// CHECK-NEXT: Error: source file not specified

// -h prints the usage and succeeds.
// CHECK-NEXT: Usage: {{.*}}subc [-c | -E] [-D<macro>[=<value>]] [-I<dir>]... [--debug] <source-file>
// CHECK-NEXT: Options:
// The directory options, with both spellings, and -Wsystem-headers.
// CHECK: {{^}}  -I<dir>, -I <dir>   Search <dir> for #include "..." and #include <...>{{$}}
// CHECK-NEXT: {{^}}  -iquote<dir>, -iquote <dir>{{$}}
// CHECK-NEXT: {{^}}                      Search <dir> for #include "..." only, before the -I{{$}}
// CHECK-NEXT: {{^}}                      directories{{$}}
// CHECK-NEXT: {{^}}  -isystem<dir>, -isystem <dir>{{$}}
// CHECK-NEXT: {{^}}                      Search <dir> after the -I directories; its headers are
// CHECK-NEXT: {{^}}                      system headers{{$}}
// CHECK-NEXT: {{^}}  -idirafter<dir>, -idirafter <dir>{{$}}
// CHECK-NEXT: {{^}}                      Search <dir> last; its headers are system headers{{$}}
// CHECK-NEXT: {{^}}  -Wsystem-headers    Report warnings in system headers{{$}}
// CHECK-NEXT: --debug
// CHECK: SOURCE_DATE_EPOCH

// A malformed -D is an error at its own "<command-line>" buffer; the other ones still work.
// CHECK: <command-line>:1:12: error: expected identifier or '...' in macro parameter list
// CHECK-NEXT: #define G( 1
// CHECK: {{^}}[1]{{$}}
[H]
