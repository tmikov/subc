// REQUIRES: macos
// RUN: { echo BEGIN; sdk=$(env -u SDKROOT /usr/bin/xcrun --show-sdk-path); echo "xcrun=$?"; out=$(env -u SDKROOT %subc -E -v -DWITH_STDIO %s 2>&1); echo "status=$?"; echo "$out" | grep -F -x " $sdk/usr/include"; echo "sdk-line=$?"; echo "$out" | grep -c 'Warning:'; echo "$out" | grep '^int host_declaration_after_stdio;$'; echo NO_SDK; out=$(env -u SDKROOT DEVELOPER_DIR=/nonexistent %subc -E -v %s 2>&1); echo "status=$?"; echo "$out" | grep 'Warning:'; echo "$out" | grep -c '\.sdk/usr/include$'; echo XCRUN_NOT_DIRECTORY; out=$(SDKROOT=/nonexistent/sdk %subc -E -v %s 2>&1); echo "status=$?"; echo "$out" | grep 'Warning:'; echo "$out" | grep -c '\.sdk/usr/include$'; echo VERSION; want=$(env -u SDKROOT python3 -c 'import json,sys; v=(json.load(open(sys.argv[1]))["DefaultDeploymentTarget"].split(".")+["0","0"])[:3]; print("want=%d%02d%02d" % tuple(map(int,v)))' "$sdk/SDKSettings.json"); got=$(env -u SDKROOT %subc -E -nostdinc -DWITH_VERSION %s 2>&1); echo "$got" | grep -c 'Warning:'; w=$(echo "$want" | sed -n 's/^want=//p'); g=$(echo "$got" | sed -n 's/^got=//p'); [ -n "$w" ] && [ "$w" = "$g" ]; echo "same=$?"; echo END; } | %filecheck %s

#if defined(WITH_STDIO)
#include <stdio.h>
int host_declaration_after_stdio;
#elif defined(WITH_VERSION)
got=__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__
#endif

// On a Mac, with nothing naming the SDK, subc asks xcrun: it searches the usr/include of the SDK
// that xcrun names, finds stdio.h there and gives no warning.
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}xcrun=0{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}} /{{.*}}/usr/include{{$}}
// CHECK-NEXT: {{^}}sdk-line=0{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}int host_declaration_after_stdio;{{$}}

// With DEVELOPER_DIR naming a directory that does not exist, xcrun fails: subc warns and
// searches no SDK.
// CHECK-NEXT: {{^}}NO_SDK{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}Warning: no macOS SDK found; use -isysroot or set SDKROOT{{$}}
// CHECK-NEXT: {{^}}0{{$}}

// With SDKROOT naming a directory that does not exist, xcrun prints that path and succeeds:
// subc checks that it is a directory, warns and searches no SDK.
// CHECK-NEXT: {{^}}XCRUN_NOT_DIRECTORY{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}Warning: no macOS SDK found; use -isysroot or set SDKROOT{{$}}
// CHECK-NEXT: {{^}}0{{$}}

// The default deployment target is the one the SDK's settings name.
// CHECK-NEXT: {{^}}VERSION{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}same=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
