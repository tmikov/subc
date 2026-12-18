// RUN: { echo BEGIN; %subc -E -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=arm64-apple-macos %s 2>&1; echo "status=$?"; echo X86_64; %subc -E -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=x86_64-apple-macos %s 2>&1; echo "status=$?"; echo DUMP; %subc -E -dM -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=arm64-apple-macos %s 2>&1; echo "status=$?"; echo DUMP_X86_64; %subc -E -dM -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=x86_64-apple-macos %s 2>&1; echo "status=$?"; echo LINUX; %subc -E -dM --target=x86_64-linux-gnu %s 2>&1; echo "status=$?"; echo UNDEF; %subc -E -undef -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=arm64-apple-macos %s 2>&1; echo "status=$?"; echo END; } | %filecheck %s
__APPLE__ __MACH__ __GNUC__ __GNUC_MINOR__ __GNUC_PATCHLEVEL__ __APPLE_CC__ __LP64__
__SIZEOF_LONG_DOUBLE__ __WINT_TYPE__ __INT64_TYPE__ __STDC_NO_THREADS__
__arm64__ __arm64 __aarch64__ __AARCH64EL__ __x86_64__ __x86_64 __amd64__ __amd64
#if 'a' - 'b' < 0
signed
#else
unsigned
#endif
__linux__ __clang__

// The predefined macros of the two macOS targets: subc stands for GCC 4.2.1, char is signed,
// each architecture has its own names and long double, and Linux and Clang are not named.
// __STDC_NO_THREADS__ is defined in the <built-in> buffer without a warning.
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-target.check.c"{{$}}
// CHECK-NEXT: {{^}}1 1 4 2 1 6000 1{{$}}
// CHECK-NEXT: {{^}}8 int long long int 1{{$}}
// CHECK-NEXT: {{^}}1 1 1 1 __x86_64__ __x86_64 __amd64__ __amd64{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}signed{{$}}
// CHECK-NOT: {{.}}
// CHECK: {{^}}__linux__ __clang__{{$}}
// CHECK-NOT: {{.}}
// CHECK: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}X86_64{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-target.check.c"{{$}}
// CHECK-NEXT: {{^}}1 1 4 2 1 6000 1{{$}}
// CHECK-NEXT: {{^}}16 int long long int 1{{$}}
// CHECK-NEXT: {{^}}__arm64__ __arm64 __aarch64__ __AARCH64EL__ 1 1 1 1{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}signed{{$}}
// CHECK-NOT: {{.}}
// CHECK: {{^}}__linux__ __clang__{{$}}
// CHECK-NOT: {{.}}
// CHECK: {{^}}status=0{{$}}

// -dM shows the default deployment target and __STDC_NO_THREADS__, and nothing is printed to
// stderr.
// CHECK-NEXT: {{^}}DUMP{{$}}
// CHECK-NEXT: {{^}}#define {{.*}}
// CHECK-NOT: {{warning|error|Warning|Error}}
// CHECK: {{^}}#define __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ 110000{{$}}
// CHECK-NEXT: {{^}}#define __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__ 110000{{$}}
// CHECK-NOT: {{warning|error|Warning|Error}}
// CHECK: {{^}}#define __STDC_NO_THREADS__ 1{{$}}
// CHECK-NOT: {{warning|error|Warning|Error}}
// CHECK: {{^}}status=0{{$}}

// The same for x86-64, which has its own architecture macros and none of AArch64.
// CHECK-NEXT: {{^}}DUMP_X86_64{{$}}
// CHECK-NEXT: {{^}}#define {{.*}}
// CHECK-NOT: {{warning|error|Warning|Error|__aarch64__}}
// CHECK: {{^}}#define __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ 110000{{$}}
// CHECK-NEXT: {{^}}#define __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__ 110000{{$}}
// CHECK-NOT: {{warning|error|Warning|Error|__aarch64__}}
// CHECK: {{^}}#define __STDC_NO_THREADS__ 1{{$}}
// CHECK-NOT: {{warning|error|Warning|Error|__aarch64__}}
// CHECK: {{^}}#define __x86_64__ 1{{$}}
// CHECK-NOT: {{warning|error|Warning|Error|__aarch64__}}
// CHECK: {{^}}status=0{{$}}

// A Linux target defines none of the names of macOS.
// CHECK-NEXT: {{^}}LINUX{{$}}
// CHECK-NOT: __APPLE__
// CHECK-NOT: __GNUC__
// CHECK-NOT: __STDC_NO_THREADS__
// CHECK: {{^}}status=0{{$}}

// -undef: the macros of the target are not defined.
// CHECK-NEXT: {{^}}UNDEF{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-target.check.c"{{$}}
// CHECK-NEXT: {{^}}__APPLE__ __MACH__ __GNUC__ __GNUC_MINOR__ __GNUC_PATCHLEVEL__ __APPLE_CC__ __LP64__{{$}}
// CHECK-NEXT: {{^}}__SIZEOF_LONG_DOUBLE__ __WINT_TYPE__ __INT64_TYPE__ __STDC_NO_THREADS__{{$}}
// CHECK: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
