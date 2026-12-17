// RUN: { ! %subc %s -D && ! %subc -x %s && ! %subc %s %s && ! %subc -E && %subc -h && ! %subc '-DG(' -DH=1 -E %s && %subc -h | head -n 1 | grep -o '\[-I<dir>\]\.\.\. .*$'; } 2>&1 | %filecheck %s

// Command-line errors: the exit code is not 0.
// CHECK: Error: -D requires an argument
// CHECK-NEXT: Unknown option -x
// CHECK-NEXT: Use -h for help
// CHECK-NEXT: Error: multiple source files specified
// CHECK-NEXT: Error: source file not specified

// -h prints the usage and succeeds.
// The usage line, whose end is checked last.
// CHECK-NEXT: Usage: {{.*}}subc [-c | -E] [-dM] [-D<macro>[=<value>]] [-U<macro>] [-I<dir>]...
// CHECK-NEXT: Options:
// The macro and target options.
// CHECK: {{^}}  -dM                 With -E, print a #define for every macro defined at the end
// CHECK-NEXT: {{^}}                      of the input, sorted by name, instead of the preprocessed
// CHECK-NEXT: {{^}}                      text{{$}}
// CHECK: {{^}}  -D<macro>, -D <macro>{{$}}
// CHECK-NEXT: {{^}}                      Define a macro as 1{{$}}
// CHECK-NEXT: {{^}}  -D<macro>=<value>, -D <macro>=<value>{{$}}
// CHECK-NEXT: {{^}}                      Define a macro as <value> (empty if <value> is empty){{$}}
// CHECK-NEXT: {{^}}  -U<macro>, -U <macro>{{$}}
// CHECK-NEXT: {{^}}                      Undefine a macro; -D and -U take effect in their order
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
// CHECK-NEXT: {{^}}  --target=<name>     Preprocess for the target <name> (x86_64-linux-gnu,{{$}}
// CHECK-NEXT: {{^}}                      aarch64-linux-gnu); the default is the host, or no target
// CHECK-NEXT: {{^}}                      on a host subc has no description of{{$}}
// CHECK-NEXT: {{^}}  -undef              Do not predefine the macros of the target and __subc__
// CHECK-NEXT: --debug
// CHECK: SOURCE_DATE_EPOCH

// A malformed -D is an error at its own "<command-line>" buffer; the other ones still work.
// CHECK: <command-line>:1:12: error: expected identifier or '...' in macro parameter list
// CHECK-NEXT: #define G( 1
// CHECK: {{^}}[1]{{$}}
[H]
// The end of the usage line.
// CHECK: {{^}}[-I<dir>]... [--target=<name>] [-undef] [--debug] <source-file>{{$}}
