// RUN: { SDK=%S/Inputs/macos-sdk; BARE=%S/Inputs/macos-bare-sdk; BAD=%S/Inputs/macos-sdk-bad; s() { echo "== $1"; shift; %subc -E -nostdinc --target=arm64-apple-macos "$@" %s 2>&1; echo "status=$?"; }; echo BEGIN; s ISYSROOT -isysroot $SDK; s SYSROOT --sysroot=$SDK; SDKROOT=$SDK s VAR; s NO_SETTINGS -isysroot $BARE; s NESTED_ONLY -isysroot $BAD; s MALFORMED -isysroot %S/Inputs/macos-sdk-malformed; s DIRECTORY -isysroot %S/Inputs/macos-sdk-unreadable; d=%t.fifo-sdk; rm -rf $d; mkdir $d; mkfifo $d/SDKSettings.json; s FIFO -isysroot $d; rm -rf $d; s BAD_SLASH -isysroot $BAD/; d=%t.big-sdk; rm -rf $d; mkdir $d; { printf '{"DefaultDeploymentTarget":"25.3"}'; head -c 4194270 /dev/zero | tr '\0' ' '; } > $d/SDKSettings.json; s AT_LIMIT -isysroot $d; printf ' ' >> $d/SDKSettings.json; s OVER_LIMIT -isysroot $d; { printf '{"DefaultDeploymentTarget":"25.3"}'; head -c 5000000 /dev/zero | tr '\0' ' '; } > $d/SDKSettings.json; s LARGE -isysroot $d; rm -rf $d; s OPTION -isysroot $BAD -mmacosx-version-min=12.3; MACOSX_DEPLOYMENT_TARGET=13.1 s VAR_OVER_SDK -isysroot $SDK; MACOSX_DEPLOYMENT_TARGET=13.1 s VAR_OVER_BAD -isysroot $BAD; s NAME_OVER_BAD --target=arm64-apple-macos14 -isysroot $BAD; s UNDEF -isysroot $SDK -undef; s UNDEF_BAD -isysroot $BAD -undef; echo NOSTDLIBINC; %subc -E -nostdlibinc --target=arm64-apple-macos -isysroot $SDK %s 2>&1; echo "status=$?"; SDKROOT= DEVELOPER_DIR=/nonexistent s NO_SDK; echo LINUX; %subc -E -nostdinc --target=x86_64-linux-gnu --sysroot=$BAD %s 2>&1; echo "status=$?"; echo END; } | %filecheck %s
__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__

// The default deployment target of a macOS target comes from the member
// "DefaultDeploymentTarget" of the top-level object of the SDK's SDKSettings.json (25.3 in the
// constructed SDK, which also has 13.1 in a nested object), when neither the target name, the
// option nor MACOSX_DEPLOYMENT_TARGET names one. Without the file it is 11.0; with a file that
// cannot be used, 11.0 after a warning.
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== ISYSROOT{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-sdk-settings.check.c"{{$}}
// CHECK-NEXT: {{^}}250300{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== SYSROOT{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-sdk-settings.check.c"{{$}}
// CHECK-NEXT: {{^}}250300{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== VAR{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-sdk-settings.check.c"{{$}}
// CHECK-NEXT: {{^}}250300{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== NO_SETTINGS{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-sdk-settings.check.c"{{$}}
// CHECK-NEXT: {{^}}110000{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// Settings with the member only nested, cut off, or a directory in place of the file.
// CHECK-NEXT: {{^}}== NESTED_ONLY{{$}}
// CHECK-NEXT: {{^}}Warning: SDK settings were ignored: '{{.*}}/Inputs/macos-sdk-bad/SDKSettings.json' could not be parsed{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-sdk-settings.check.c"{{$}}
// CHECK-NEXT: {{^}}110000{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== MALFORMED{{$}}
// CHECK-NEXT: {{^}}Warning: SDK settings were ignored: '{{.*}}/Inputs/macos-sdk-malformed/SDKSettings.json' could not be parsed{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-sdk-settings.check.c"{{$}}
// CHECK-NEXT: {{^}}110000{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== DIRECTORY{{$}}
// CHECK-NEXT: {{^}}Warning: SDK settings were ignored: '{{.*}}/Inputs/macos-sdk-unreadable/SDKSettings.json' could not be parsed{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-sdk-settings.check.c"{{$}}
// CHECK-NEXT: {{^}}110000{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// A FIFO of that name is not waited for.
// CHECK-NEXT: {{^}}== FIFO{{$}}
// CHECK-NEXT: {{^}}Warning: SDK settings were ignored: '{{.*}}.fifo-sdk/SDKSettings.json' could not be parsed{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-sdk-settings.check.c"{{$}}
// CHECK-NEXT: {{^}}110000{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// A sysroot that ends in '/' gives one '/' before the name of the file.
// CHECK-NEXT: {{^}}== BAD_SLASH{{$}}
// CHECK-NEXT: {{^}}Warning: SDK settings were ignored: '{{.*}}/Inputs/macos-sdk-bad/SDKSettings.json' could not be parsed{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-sdk-settings.check.c"{{$}}
// CHECK-NEXT: {{^}}110000{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// A file of 4 MiB is read; one byte larger, or of 5,000,000 bytes, cannot be read.
// CHECK-NEXT: {{^}}== AT_LIMIT{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-sdk-settings.check.c"{{$}}
// CHECK-NEXT: {{^}}250300{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== OVER_LIMIT{{$}}
// CHECK-NEXT: {{^}}Warning: SDK settings were ignored: '{{.*}}.big-sdk/SDKSettings.json' could not be parsed{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-sdk-settings.check.c"{{$}}
// CHECK-NEXT: {{^}}110000{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== LARGE{{$}}
// CHECK-NEXT: {{^}}Warning: SDK settings were ignored: '{{.*}}.big-sdk/SDKSettings.json' could not be parsed{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-sdk-settings.check.c"{{$}}
// CHECK-NEXT: {{^}}110000{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// When another source names the deployment target the file is not read.
// CHECK-NEXT: {{^}}== OPTION{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-sdk-settings.check.c"{{$}}
// CHECK-NEXT: {{^}}120300{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== VAR_OVER_SDK{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-sdk-settings.check.c"{{$}}
// CHECK-NEXT: {{^}}130100{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== VAR_OVER_BAD{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-sdk-settings.check.c"{{$}}
// CHECK-NEXT: {{^}}130100{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== NAME_OVER_BAD{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-sdk-settings.check.c"{{$}}
// CHECK-NEXT: {{^}}140000{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// -undef does not keep the deployment target from being decided.
// CHECK-NEXT: {{^}}== UNDEF{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-sdk-settings.check.c"{{$}}
// CHECK-NEXT: {{^}}__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== UNDEF_BAD{{$}}
// CHECK-NEXT: {{^}}Warning: SDK settings were ignored: '{{.*}}/Inputs/macos-sdk-bad/SDKSettings.json' could not be parsed{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-sdk-settings.check.c"{{$}}
// CHECK-NEXT: {{^}}__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// The options of the default directories do not change the deployment target; without an SDK
// it is 11.0, and -nostdinc keeps the warning about the SDK away.
// CHECK-NEXT: {{^}}NOSTDLIBINC{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-sdk-settings.check.c"{{$}}
// CHECK-NEXT: {{^}}250300{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== NO_SDK{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-sdk-settings.check.c"{{$}}
// CHECK-NEXT: {{^}}110000{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// A Linux target has no deployment target and reads no settings.
// CHECK-NEXT: {{^}}LINUX{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-sdk-settings.check.c"{{$}}
// CHECK-NEXT: {{^}}__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
