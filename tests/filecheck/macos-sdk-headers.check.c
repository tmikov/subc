// RUN: { SDK=%S/Inputs/macos-sdk; h() { echo "== $1"; shift; %subc -E "$@" %s 2>&1; echo "status=$?"; }; echo BEGIN; h ARM64 --target=arm64-apple-macos -isysroot $SDK; h X86_64 --target=x86_64-apple-macos -isysroot $SDK; echo LINUX; %subc -E --target=x86_64-linux-gnu --sysroot=$SDK -I $SDK/usr/include %s 2>&1 >/dev/null; echo "status=$?"; echo END; } | %filecheck %s
#include <sys/like_sdk.h>

// A header of the constructed SDK written the way the SDK writes its own: it requires GCC 4 or
// later, asks the feature tests before and after its own fallback for __has_attribute, imports
// a header twice and has a #pragma mark. Every feature test answers no, the deployment target
// comes from the SDK's settings, the imported header is read once and the pragma is consumed.
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== ARM64{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-sdk-headers.check.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/macos-sdk/usr/include/sys/like_sdk.h" 1 3{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/macos-sdk/usr/include/sdk.h" 1 3{{$}}
// CHECK-NEXT: {{^}}int sdk_usr_include_sdk;{{$}}
// CHECK-NEXT: {{^}}# 37 "{{.*}}/Inputs/macos-sdk/usr/include/sys/like_sdk.h" 2 3{{$}}
// CHECK-NEXT: {{^}}int min_required = 250300, os_mac = 1;{{$}}
// CHECK-NEXT: {{^}}# 3 "{{.*}}macos-sdk-headers.check.c" 2{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== X86_64{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-sdk-headers.check.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/macos-sdk/usr/include/sys/like_sdk.h" 1 3{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/macos-sdk/usr/include/sdk.h" 1 3{{$}}
// CHECK-NEXT: {{^}}int sdk_usr_include_sdk;{{$}}
// CHECK-NEXT: {{^}}# 37 "{{.*}}/Inputs/macos-sdk/usr/include/sys/like_sdk.h" 2 3{{$}}
// CHECK-NEXT: {{^}}int min_required = 250300, os_mac = 1;{{$}}
// CHECK-NEXT: {{^}}# 3 "{{.*}}macos-sdk-headers.check.c" 2{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// A Linux target does not say it is GCC.
// CHECK-NEXT: {{^}}LINUX{{$}}
// CHECK-NEXT: {{^}}In file included from {{.*}}macos-sdk-headers.check.c:2:{{$}}
// CHECK-NEXT: {{^}}{{.*}}/Inputs/macos-sdk/usr/include/sys/like_sdk.h:4:2: error: unsupported compiler{{$}}
// CHECK-NEXT: {{^}}#error unsupported compiler{{$}}
// CHECK-NEXT: {{^}} ^{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}END{{$}}
