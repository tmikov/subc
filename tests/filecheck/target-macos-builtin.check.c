// RUN: { echo BEGIN; %subc -E -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=arm64-apple-macos %s 2>&1; echo "status=$?"; echo X86_64; %subc -E -Wsystem-headers -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=x86_64-apple-macos %s 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// The macros of a macOS target define __STDC_NO_THREADS__, a name the preprocessor reserves. The
// <built-in> buffer is a system header, so that defining it there is not a warning, even with
// -Wsystem-headers.
__STDC_NO_THREADS__ __APPLE__ __MACH__

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# {{[0-9]+}} "{{.*}}target-macos-builtin.check.c"{{$}}
// CHECK-NEXT: {{^}}1 1 1{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}X86_64{{$}}
// CHECK-NEXT: {{^}}# {{[0-9]+}} "{{.*}}target-macos-builtin.check.c"{{$}}
// CHECK-NEXT: {{^}}1 1 1{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
