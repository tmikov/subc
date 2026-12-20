// RUN: { ! %subc %s -D && ! %subc -x %s && ! %subc %s %s && ! %subc -E && ! %subc %s -isysroot && ! %subc %s -resource-dir && ! %subc %s -resource-dir= && ! %subc %s --sysroot && %subc -h && ! %subc '-DG(' -DH=1 -E %s && h=$(%subc -h) && echo "$h" | sed -n 1p | grep -o '\[-I<dir>\]\.\.\. .*$' | awk '{ i = index($0, " [-resource-dir"); print substr($0, 1, i - 1); print substr($0, i + 1) }'; } 2>&1 | %filecheck %s

// Command-line errors: the exit code is not 0.
// CHECK: Error: -D requires an argument
// CHECK-NEXT: Unknown option -x
// CHECK-NEXT: Use -h for help
// CHECK-NEXT: Error: multiple source files specified
// CHECK-NEXT: Error: source file not specified
// CHECK-NEXT: Error: -isysroot requires an argument
// CHECK-NEXT: Error: -resource-dir requires an argument
// CHECK-NEXT: Error: -resource-dir requires an argument
// CHECK-NEXT: Error: --sysroot requires an argument

// -h prints the usage and succeeds.
// The usage line, whose end is checked last.
// CHECK-NEXT: Usage: {{.*}}subc [-c | -E | -fsyntax-only] [-dM] [-D<macro>[=<value>]] [-U<macro>] [-I<dir>]...
// CHECK-NEXT: Options:
// The modes, the macro and target options.
// CHECK: {{^}}  -fsyntax-only       Check the source file and produce no output; it overrides{{$}}
// CHECK-NEXT: {{^}}                      -c, and is ignored with -E, with a warning{{$}}
// CHECK-NEXT: {{^}}  -dM                 With -E, print a #define for every macro defined at the end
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
// The options of the diagnostics.
// CHECK-NEXT: {{^}}  -pedantic           Warn about every extension, also those not warned about by{{$}}
// CHECK-NEXT: {{^}}                      default{{$}}
// CHECK-NEXT: {{^}}  -pedantic-errors    Like -pedantic, but the extensions are errors{{$}}
// CHECK-NEXT: {{^}}  -w                  Report no warnings, nor the errors of -pedantic-errors{{$}}
// CHECK-NEXT: {{^}}  -ferror-limit=<n>   After <n> errors, report a fatal error and nothing more{{$}}
// CHECK-NEXT: {{^}}                      (default 19; 0: no limit){{$}}
// The options of the default directories.
// CHECK-NEXT: {{^}}  -nostdinc           Do not search the default directories (subc's own headers
// CHECK-NEXT: {{^}}                      and the C library's){{$}}
// CHECK-NEXT: {{^}}  -nostdlibinc        Of the default directories, search only subc's own headers
// CHECK-NEXT: {{^}}  --sysroot=<dir>, --sysroot <dir>{{$}}
// CHECK-NEXT: {{^}}                      Search the C library's default directories under <dir>;{{$}}
// CHECK-NEXT: {{^}}                      for a macOS target, <dir> is the SDK{{$}}
// CHECK-NEXT: {{^}}  -isysroot<dir>, -isysroot <dir>{{$}}
// CHECK-NEXT: {{^}}                      Like --sysroot, which it overrides; for a macOS target, a{{$}}
// CHECK-NEXT: {{^}}                      <dir> at which nothing exists gets a warning{{$}}
// CHECK-NEXT: {{^}}  -resource-dir <dir>, -resource-dir=<dir>{{$}}
// CHECK-NEXT: {{^}}                      Find subc's own headers in <dir>/include instead of{{$}}
// CHECK-NEXT: {{^}}                      ../lib/subc/include relative to the directory of subc{{$}}
// CHECK-NEXT: {{^}}  --target=<name>     Preprocess for the target <name> (x86_64-linux-gnu,{{$}}
// CHECK-NEXT: {{^}}                      aarch64-linux-gnu, arm64-apple-macos, x86_64-apple-macos);{{$}}
// CHECK-NEXT: {{^}}                      the default is the host, or no target on a host subc has{{$}}
// CHECK-NEXT: {{^}}                      no description of. A macOS name may end in a version, the{{$}}
// CHECK-NEXT: {{^}}                      deployment target (arm64-apple-macos14.2){{$}}
// CHECK-NEXT: {{^}}  -mmacosx-version-min=<version>, -mmacos-version-min=<version>{{$}}
// CHECK-NEXT: {{^}}                      The deployment target of a macOS target, the oldest version{{$}}
// CHECK-NEXT: {{^}}                      of macOS the code is for, unless the target name has one;{{$}}
// CHECK-NEXT: {{^}}                      by default the one the SDK's SDKSettings.json names, or{{$}}
// CHECK-NEXT: {{^}}                      11.0. Ignored, with a warning, for another target or none{{$}}
// CHECK-NEXT: {{^}}  -undef              Do not predefine the macros of the target and __subc__
// CHECK-NEXT: {{^}}  -v                  Print the directories #include searches to stderr{{$}}
// CHECK-NEXT: {{^}}  --debug             Print each token (except white space and new-lines) and its{{$}}
// CHECK-NEXT: {{^}}                      location to stderr{{$}}
// CHECK-NEXT: {{^}}Environment:{{$}}
// CHECK-NEXT: {{^}}  SOURCE_DATE_EPOCH   Seconds since 1970-01-01 00:00:00 UTC: sets __DATE__ and{{$}}
// CHECK-NEXT: {{^}}                      __TIME__, in UTC; an invalid value is an error{{$}}
// CHECK-NEXT: {{^}}  MACOSX_DEPLOYMENT_TARGET{{$}}
// CHECK-NEXT: {{^}}                      The deployment target of a macOS target when neither the{{$}}
// CHECK-NEXT: {{^}}                      target name nor -mmacosx-version-min= gives one; ignored if{{$}}
// CHECK-NEXT: {{^}}                      empty, and for another target{{$}}
// CHECK-NEXT: {{^}}  SDKROOT             The SDK of a macOS target when neither --sysroot nor{{$}}
// CHECK-NEXT: {{^}}                      -isysroot is given, if it is an absolute path other than /{{$}}
// CHECK-NEXT: {{^}}                      to a directory; otherwise, on a macOS host, the one that{{$}}
// CHECK-NEXT: {{^}}                      xcrun --show-sdk-path names. Ignored for another target{{$}}

// A malformed -D is an error at its own "<command-line>" buffer; the other ones still work.
// CHECK: <command-line>:1:12: error: expected identifier or '...' in macro parameter list
// CHECK-NEXT: #define G( 1
// CHECK: {{^}}[1]{{$}}
[H]
// The end of the usage line.
// CHECK: {{^}}[-I<dir>]... [-nostdinc] [-nostdlibinc] [--sysroot <dir>] [-isysroot <dir>]{{$}}
// CHECK-NEXT: [-resource-dir <dir>] [--target=<name>] [-mmacosx-version-min=<version>] [-undef] [-pedantic] [-pedantic-errors] [-w] [-ferror-limit=<n>] [-v] [--debug] <source-file>{{$}}
