// RUN: { echo BEGIN; echo DEFAULT; %subc -E -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=arm64-apple-macos %s 2>&1; echo "status=$?"; echo NAME; %subc -E -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=arm64-apple-macos14.2 %s 2>&1; echo "status=$?"; echo NAME_10_9_5; %subc -E -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=x86_64-apple-macosx10.9.5 %s 2>&1; echo "status=$?"; echo OPTION; %subc -E -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=arm64-apple-macos -mmacosx-version-min=12.3 %s 2>&1; echo "status=$?"; echo OPTION_LAST; %subc -E -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=arm64-apple-macos -mmacosx-version-min=12.3 -mmacos-version-min=13 %s 2>&1; echo "status=$?"; echo OPTION_EARLIER_NOT_CHECKED; %subc -E -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=arm64-apple-macos -mmacosx-version-min=bogus -mmacos-version-min=13 %s 2>&1; echo "status=$?"; echo NAME_OVER_OPTION; %subc -E -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=arm64-apple-macos14 -mmacosx-version-min=12.3 %s 2>&1; echo "status=$?"; echo NAME_OVER_BAD_OPTION; %subc -E -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=arm64-apple-macos14 -mmacosx-version-min=bogus %s 2>&1; echo "status=$?"; echo NAME_EQUAL_OPTION; %subc -E -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=arm64-apple-macos14 -mmacosx-version-min=14 %s 2>&1; echo "status=$?"; echo NAME_EQUAL_OPTION_3; %subc -E -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=arm64-apple-macos14 -mmacosx-version-min=14.0.0 %s 2>&1; echo "status=$?"; echo VAR; MACOSX_DEPLOYMENT_TARGET=13.1 %subc -E -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=arm64-apple-macos %s 2>&1; echo "status=$?"; echo OPTION_OVER_VAR; MACOSX_DEPLOYMENT_TARGET=13.1 %subc -E -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=arm64-apple-macos -mmacosx-version-min=12.3 %s 2>&1; echo "status=$?"; echo NAME_OVER_VAR; MACOSX_DEPLOYMENT_TARGET=13.1 %subc -E -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=arm64-apple-macos14 %s 2>&1; echo "status=$?"; echo VAR_EMPTY; MACOSX_DEPLOYMENT_TARGET= %subc -E -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=arm64-apple-macos %s 2>&1; echo "status=$?"; echo VAR_BAD; MACOSX_DEPLOYMENT_TARGET=bogus %subc -E -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=arm64-apple-macos %s 2>&1; echo "status=$?"; echo OPTION_OVER_BAD_VAR; MACOSX_DEPLOYMENT_TARGET=bogus %subc -E -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=arm64-apple-macos -mmacosx-version-min=12 %s 2>&1; echo "status=$?"; echo OPTION_BAD; %subc -E -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=arm64-apple-macos -mmacosx-version-min=bogus %s 2>&1; echo "status=$?"; echo OPTION_EMPTY; %subc -E -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=arm64-apple-macos -mmacosx-version-min= %s 2>&1; echo "status=$?"; echo UNDEF_OPTION_BAD; %subc -E -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=arm64-apple-macos -undef -mmacosx-version-min=bogus %s 2>&1; echo "status=$?"; echo LINUX_BAD_VAR; MACOSX_DEPLOYMENT_TARGET=bogus %subc -E --target=x86_64-linux-gnu -mmacosx-version-min=12.3 %s 2>&1; echo "status=$?"; echo LINUX_BAD_OPTION; %subc -E --target=x86_64-linux-gnu -mmacosx-version-min=bogus %s 2>&1; echo "status=$?"; echo LINUX_EMPTY_OPTION; %subc -E --target=x86_64-linux-gnu -mmacosx-version-min= %s 2>&1; echo "status=$?"; echo LINUX_UNDEF; %subc -E --target=aarch64-linux-gnu -undef -mmacosx-version-min=12.3 %s 2>&1; echo "status=$?"; echo NO_SOURCE; %subc -E --target=x86_64-linux-gnu -mmacosx-version-min=12.3 2>&1; echo "status=$?"; echo BEFORE_PP_WARNINGS; %subc -E -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=arm64-apple-macos14 -mmacosx-version-min=12.3 -D__STDC__=2 %s 2>&1; echo "status=$?"; echo BAD_NAME_FOO; %subc -E -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=arm64-apple-macosfoo %s 2>&1; echo "status=$?"; echo BAD_NAME_DARWIN23; %subc -E -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=arm64-apple-darwin23 %s 2>&1; echo "status=$?"; echo BAD_NAME_FOUR_NUMBERS; %subc -E -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=arm64-apple-macos14.2.1.3 %s 2>&1; echo "status=$?"; echo BAD_NAME_MACOS9; %subc -E -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=arm64-apple-macos9 %s 2>&1; echo "status=$?"; echo DARWIN; %subc -E -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=arm64-apple-darwin %s 2>&1; echo "status=$?"; echo LAST_TARGET; %subc -E -nostdinc -isysroot %S/Inputs/macos-bare-sdk --target=arm64-apple-macos14 --target=arm64-apple-macos -mmacosx-version-min=12.3 %s 2>&1; echo "status=$?"; echo END; } | %filecheck %s
__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__

// The deployment target of a macOS target, in its two macros, from the target name, the
// option, MACOSX_DEPLOYMENT_TARGET and the default, with each run's stderr and status.
// CHECK: {{^}}BEGIN{{$}}

// Without a version anywhere the deployment target is 11.0.
// CHECK-NEXT: {{^}}DEFAULT{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-deployment-target.check.c"{{$}}
// CHECK-NEXT: {{^}}110000 110000{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// The version in the target name; before 10.10 the value has four digits.
// CHECK-NEXT: {{^}}NAME{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-deployment-target.check.c"{{$}}
// CHECK-NEXT: {{^}}140200 140200{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}NAME_10_9_5{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-deployment-target.check.c"{{$}}
// CHECK-NEXT: {{^}}1095 1095{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// The option; the last one counts, and an earlier one is not checked.
// CHECK-NEXT: {{^}}OPTION{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-deployment-target.check.c"{{$}}
// CHECK-NEXT: {{^}}120300 120300{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}OPTION_LAST{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-deployment-target.check.c"{{$}}
// CHECK-NEXT: {{^}}130000 130000{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}OPTION_EARLIER_NOT_CHECKED{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-deployment-target.check.c"{{$}}
// CHECK-NEXT: {{^}}130000 130000{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// A version in the name wins over an option with another value, with a warning, also when the
// option is malformed.
// CHECK-NEXT: {{^}}NAME_OVER_OPTION{{$}}
// CHECK-NEXT: {{^}}Warning: overriding '-mmacosx-version-min=12.3' option with '--target=arm64-apple-macos14'{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-deployment-target.check.c"{{$}}
// CHECK-NEXT: {{^}}140000 140000{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}NAME_OVER_BAD_OPTION{{$}}
// CHECK-NEXT: {{^}}Warning: overriding '-mmacosx-version-min=bogus' option with '--target=arm64-apple-macos14'{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-deployment-target.check.c"{{$}}
// CHECK-NEXT: {{^}}140000 140000{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// An option with the name's version, in one number or in three, gets no warning.
// CHECK-NEXT: {{^}}NAME_EQUAL_OPTION{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-deployment-target.check.c"{{$}}
// CHECK-NEXT: {{^}}140000 140000{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}NAME_EQUAL_OPTION_3{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-deployment-target.check.c"{{$}}
// CHECK-NEXT: {{^}}140000 140000{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// MACOSX_DEPLOYMENT_TARGET decides after the name and the option; empty, it is not set.
// CHECK-NEXT: {{^}}VAR{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-deployment-target.check.c"{{$}}
// CHECK-NEXT: {{^}}130100 130100{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}OPTION_OVER_VAR{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-deployment-target.check.c"{{$}}
// CHECK-NEXT: {{^}}120300 120300{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}NAME_OVER_VAR{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-deployment-target.check.c"{{$}}
// CHECK-NEXT: {{^}}140000 140000{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}VAR_EMPTY{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-deployment-target.check.c"{{$}}
// CHECK-NEXT: {{^}}110000 110000{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// A malformed version is an error only in the source that decides.
// CHECK-NEXT: {{^}}VAR_BAD{{$}}
// CHECK-NEXT: {{^}}Error: invalid version number in 'MACOSX_DEPLOYMENT_TARGET=bogus'{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}OPTION_OVER_BAD_VAR{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-deployment-target.check.c"{{$}}
// CHECK-NEXT: {{^}}120000 120000{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}OPTION_BAD{{$}}
// CHECK-NEXT: {{^}}Error: invalid version number in '-mmacosx-version-min=bogus'{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}OPTION_EMPTY{{$}}
// CHECK-NEXT: {{^}}Error: missing version number in '-mmacosx-version-min='{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}

// -undef does not keep the deployment target from being decided.
// CHECK-NEXT: {{^}}UNDEF_OPTION_BAD{{$}}
// CHECK-NEXT: {{^}}Error: invalid version number in '-mmacosx-version-min=bogus'{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}

// For a target that is not macOS the variable is not read and the option is not checked: it
// is only warned about, also under -undef.
// CHECK-NEXT: {{^}}LINUX_BAD_VAR{{$}}
// CHECK-NEXT: {{^}}Warning: argument unused during compilation: '-mmacosx-version-min=12.3'{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-deployment-target.check.c"{{$}}
// CHECK-NEXT: {{^}}__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}LINUX_BAD_OPTION{{$}}
// CHECK-NEXT: {{^}}Warning: argument unused during compilation: '-mmacosx-version-min=bogus'{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-deployment-target.check.c"{{$}}
// CHECK-NEXT: {{^}}__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}LINUX_EMPTY_OPTION{{$}}
// CHECK-NEXT: {{^}}Warning: argument unused during compilation: '-mmacosx-version-min='{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-deployment-target.check.c"{{$}}
// CHECK-NEXT: {{^}}__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}LINUX_UNDEF{{$}}
// CHECK-NEXT: {{^}}Warning: argument unused during compilation: '-mmacosx-version-min=12.3'{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-deployment-target.check.c"{{$}}
// CHECK-NEXT: {{^}}__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// After an error of the command line nothing is said about the option.
// CHECK-NEXT: {{^}}NO_SOURCE{{$}}
// CHECK-NEXT: {{^}}Error: source file not specified{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}

// The deployment target's warning comes before the preprocessor's diagnostics.
// CHECK-NEXT: {{^}}BEFORE_PP_WARNINGS{{$}}
// CHECK-NEXT: {{^}}Warning: overriding '-mmacosx-version-min=12.3' option with '--target=arm64-apple-macos14'{{$}}
// CHECK-NEXT: {{^}}<command-line>:1:9: warning: redefining builtin macro{{$}}
// CHECK-NEXT: {{^}}#define __STDC__ 2 {{$}}
// CHECK-NEXT: {{^}}        ^{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-deployment-target.check.c"{{$}}
// CHECK-NEXT: {{^}}140000 140000{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// A name with anything but a well-formed macOS version is not a known target; darwin has
// none.
// CHECK-NEXT: {{^}}BAD_NAME_FOO{{$}}
// CHECK-NEXT: {{^}}Error: unknown target 'arm64-apple-macosfoo'{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}BAD_NAME_DARWIN23{{$}}
// CHECK-NEXT: {{^}}Error: unknown target 'arm64-apple-darwin23'{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}BAD_NAME_FOUR_NUMBERS{{$}}
// CHECK-NEXT: {{^}}Error: unknown target 'arm64-apple-macos14.2.1.3'{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}BAD_NAME_MACOS9{{$}}
// CHECK-NEXT: {{^}}Error: unknown target 'arm64-apple-macos9'{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}DARWIN{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-deployment-target.check.c"{{$}}
// CHECK-NEXT: {{^}}110000 110000{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// The last --target= decides, with or without a version.
// CHECK-NEXT: {{^}}LAST_TARGET{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}macos-deployment-target.check.c"{{$}}
// CHECK-NEXT: {{^}}120300 120300{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
