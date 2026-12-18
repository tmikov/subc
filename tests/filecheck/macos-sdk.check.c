// RUN: { SDK=%S/Inputs/macos-sdk; BARE=%S/Inputs/macos-bare-sdk; v() { echo "== $1"; shift; %subc -E -v --target=arm64-apple-macos "$@" %s 2>&1; echo "status=$?"; }; n() { echo "== $1"; shift; out=$(%subc -E -v --target=arm64-apple-macos "$@" %s 2>&1); st=$?; echo "$out" | grep -v -x -e ' /usr/local/include' -e ' /usr/include'; echo "status=$st"; }; echo BEGIN; v ISYSROOT -isysroot $SDK; v ISYSROOT_X86_64 --target=x86_64-apple-macos -isysroot $SDK; v SYSROOT --sysroot=$SDK; SDKROOT=$BARE v SYSROOT_SEPARATE --sysroot $SDK; v ISYSROOT_OVER_SYSROOT -isysroot $SDK --sysroot=$BARE; v SYSROOT_THEN_ISYSROOT --sysroot=$BARE -isysroot $SDK; SDKROOT=$SDK v VAR; SDKROOT=$SDK v SYSROOT_OVER_VAR --sysroot=$BARE; SDKROOT=$SDK v ISYSROOT_OVER_VAR -isysroot $BARE; v RUNNER_SDK; v NOSTDLIBINC -isysroot $SDK -nostdlibinc; v NOSTDINC -isysroot $SDK -nostdinc; v ISYSTEM -isysroot $SDK -isystem $BARE/usr/include; ( export DEVELOPER_DIR=/nonexistent; SDKROOT= n EMPTY_VAR; SDKROOT=/nonexistent/sdk n MISSING_VAR; SDKROOT=Inputs n RELATIVE_VAR; SDKROOT=.. n DOTDOT_VAR; SDKROOT=/ n ROOT_VAR; SDKROOT=$SDK/SDKSettings.json n FILE_VAR; SDKROOT= n NOSTDINC -nostdinc; SDKROOT= n NOSTDLIBINC -nostdlibinc; SDKROOT=$SDK n EMPTY_SYSROOT --sysroot=; SDKROOT= n MISSING_SYSROOT --sysroot=/nonexistent/sdk; SDKROOT= n FILE_ISYSROOT -isysroot $SDK/SDKSettings.json; SDKROOT= n MISSING_ISYSROOT -isysroot /nonexistent/sdk; SDKROOT=$SDK n EMPTY_ISYSROOT -isysroot ''; SDKROOT=$SDK n EMPTY_ISYSROOT_OVER_SYSROOT --sysroot=$BARE -isysroot ''; SDKROOT= n MISSING_ISYSROOT_OVER_SYSROOT --sysroot=$BARE -isysroot /nonexistent/sdk; SDKROOT= n MISSING_ISYSROOT_NOSTDINC -isysroot /nonexistent/sdk -nostdinc; SDKROOT= n MISSING_ISYSROOT_NOSTDLIBINC -isysroot /nonexistent/sdk -nostdlibinc; SDKROOT= n MISSING_ISYSROOT_ORDER --target=arm64-apple-macos14 -mmacosx-version-min=12.3 -isysroot /nonexistent/sdk; SDKROOT= n ORDER --target=arm64-apple-macos14 -mmacosx-version-min=12.3; echo COMPILE; SDKROOT= %subc -c --target=arm64-apple-macos %s 2>&1; echo "status=$?" ); ( export DEVELOPER_DIR=/nonexistent SDKROOT=; echo BAD_OPTION; %subc -E -v --target=arm64-apple-macos -mmacosx-version-min=bogus %s 2>&1; echo "status=$?"; echo BAD_OPTION_MISSING_ISYSROOT; %subc -E -v --target=arm64-apple-macos -mmacosx-version-min=bogus -isysroot /nonexistent/sdk %s 2>&1; echo "status=$?"; echo BAD_DATE; SOURCE_DATE_EPOCH=bogus %subc -E -v --target=arm64-apple-macos %s 2>&1; echo "status=$?"; echo BAD_VAR; MACOSX_DEPLOYMENT_TARGET=bogus %subc -E -v --target=arm64-apple-macos %s 2>&1; echo "status=$?"; echo HELP; out=$(%subc --target=arm64-apple-macos -h 2>&1); echo "status=$?"; echo "$out" | sed -n 1p | cut -c1-6; echo "$out" | grep -c Warning; echo NO_SOURCE; %subc -E --target=arm64-apple-macos 2>&1; echo "status=$?"; echo UNKNOWN_OPTION; %subc -E --target=arm64-apple-macos -frobnicate %s 2>&1; echo "status=$?"; echo LINUX; SDKROOT=$SDK %subc -E -v --target=x86_64-linux-gnu --sysroot=%S/Inputs/sysroot %s 2>&1; echo "status=$?"; echo LINUX_NO_SYSROOT; SDKROOT=$SDK %subc -E -v --target=x86_64-linux-gnu %s 2>&1 | grep -c -e Inputs/macos-sdk -e Warning; echo LINUX_MISSING_ISYSROOT; %subc -E -v --target=x86_64-linux-gnu -isysroot /nonexistent/sdk %s 2>&1 | grep -c Warning; echo HEADERS; %subc -E --target=arm64-apple-macos -isysroot $SDK -DWITH_HEADERS %s 2>&1; echo "status=$?" ); echo END; } | %filecheck %s

#ifdef WITH_HEADERS
#include <sdk.h>
#include <local.h>
#endif

// How subc chooses the SDK of a macOS target, seen in the search list of -v: -isysroot, then
// --sysroot, then SDKROOT if it names a directory that exists (an absolute path other than /).
// The SDK's usr/local/include comes before subc's own directory and its usr/include after.
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== ISYSROOT{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/macos-sdk/usr/local/include{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/macos-sdk/usr/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== ISYSROOT_X86_64{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/macos-sdk/usr/local/include{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/macos-sdk/usr/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== SYSROOT{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/macos-sdk/usr/local/include{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/macos-sdk/usr/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// --sysroot with its directory as the next argument names the SDK too, over SDKROOT.
// CHECK-NEXT: {{^}}== SYSROOT_SEPARATE{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/macos-sdk/usr/local/include{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/macos-sdk/usr/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// -isysroot wins over --sysroot whatever their order.
// CHECK-NEXT: {{^}}== ISYSROOT_OVER_SYSROOT{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/macos-sdk/usr/local/include{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/macos-sdk/usr/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== SYSROOT_THEN_ISYSROOT{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/macos-sdk/usr/local/include{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/macos-sdk/usr/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// SDKROOT names the SDK when no option does; either option wins over it. The bare SDK has no
// usr/local/include.
// CHECK-NEXT: {{^}}== VAR{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/macos-sdk/usr/local/include{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/macos-sdk/usr/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== SYSROOT_OVER_VAR{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/macos-bare-sdk/usr/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== ISYSROOT_OVER_VAR{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/macos-bare-sdk/usr/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// The test runner's SDKROOT names the bare SDK.
// CHECK-NEXT: {{^}}== RUNNER_SDK{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/macos-bare-sdk/usr/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// -nostdlibinc keeps only subc's own directory, -nostdinc none; the -isystem directories come
// before the default ones.
// CHECK-NEXT: {{^}}== NOSTDLIBINC{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== NOSTDINC{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== ISYSTEM{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/macos-bare-sdk/usr/include{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/macos-sdk/usr/local/include{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/macos-sdk/usr/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// Without an SDK (and with DEVELOPER_DIR naming a directory that does not exist, so that xcrun
// fails on a Mac) the sysroot is empty: the list has subc's own directory and the machine's
// /usr/local/include and /usr/include where they exist, which n() leaves out of the output.
// A SDKROOT that is empty, does not exist, is relative (also when it names a directory that
// exists, as .. does), is / or is a file names no SDK. The warning is given once, before the
// search list.
// CHECK-NEXT: {{^}}== EMPTY_VAR{{$}}
// CHECK-NEXT: {{^}}Warning: no macOS SDK found; use -isysroot or set SDKROOT{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== MISSING_VAR{{$}}
// CHECK-NEXT: {{^}}Warning: no macOS SDK found; use -isysroot or set SDKROOT{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== RELATIVE_VAR{{$}}
// CHECK-NEXT: {{^}}Warning: no macOS SDK found; use -isysroot or set SDKROOT{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== DOTDOT_VAR{{$}}
// CHECK-NEXT: {{^}}Warning: no macOS SDK found; use -isysroot or set SDKROOT{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== ROOT_VAR{{$}}
// CHECK-NEXT: {{^}}Warning: no macOS SDK found; use -isysroot or set SDKROOT{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== FILE_VAR{{$}}
// CHECK-NEXT: {{^}}Warning: no macOS SDK found; use -isysroot or set SDKROOT{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// No warning when the default directories were not asked for.
// CHECK-NEXT: {{^}}== NOSTDINC{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== NOSTDLIBINC{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// An option that was given is the choice whatever its directory is: one that does not exist
// gives no directory, an empty one an empty sysroot, and SDKROOT is not looked at. A --sysroot
// that does not exist, or names a file, gets no warning, nor does an -isysroot that names a
// file.
// CHECK-NEXT: {{^}}== EMPTY_SYSROOT{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== MISSING_SYSROOT{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== FILE_ISYSROOT{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// An -isysroot at whose path nothing exists (the empty path included) is warned about, also
// when it wins over --sysroot, with -nostdinc and with -nostdlibinc; the warning follows the
// deployment target's own.
// CHECK-NEXT: {{^}}== MISSING_ISYSROOT{{$}}
// CHECK-NEXT: {{^}}Warning: no such sysroot directory: '/nonexistent/sdk'{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== EMPTY_ISYSROOT{{$}}
// CHECK-NEXT: {{^}}Warning: no such sysroot directory: ''{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== EMPTY_ISYSROOT_OVER_SYSROOT{{$}}
// CHECK-NEXT: {{^}}Warning: no such sysroot directory: ''{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== MISSING_ISYSROOT_OVER_SYSROOT{{$}}
// CHECK-NEXT: {{^}}Warning: no such sysroot directory: '/nonexistent/sdk'{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== MISSING_ISYSROOT_NOSTDINC{{$}}
// CHECK-NEXT: {{^}}Warning: no such sysroot directory: '/nonexistent/sdk'{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== MISSING_ISYSROOT_NOSTDLIBINC{{$}}
// CHECK-NEXT: {{^}}Warning: no such sysroot directory: '/nonexistent/sdk'{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== MISSING_ISYSROOT_ORDER{{$}}
// CHECK-NEXT: {{^}}Warning: overriding '-mmacosx-version-min=12.3' option with '--target=arm64-apple-macos14'{{$}}
// CHECK-NEXT: {{^}}Warning: no such sysroot directory: '/nonexistent/sdk'{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// The deployment target's warning comes before the warning about the SDK; -c warns as -E does.
// CHECK-NEXT: {{^}}== ORDER{{$}}
// CHECK-NEXT: {{^}}Warning: overriding '-mmacosx-version-min=12.3' option with '--target=arm64-apple-macos14'{{$}}
// CHECK-NEXT: {{^}}Warning: no macOS SDK found; use -isysroot or set SDKROOT{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}COMPILE{{$}}
// CHECK-NEXT: {{^}}Warning: no macOS SDK found; use -isysroot or set SDKROOT{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// An error of the command line, of the deployment target or of SOURCE_DATE_EPOCH ends the run
// before any SDK is looked for: no warning about an SDK or a sysroot, and no search list.
// CHECK-NEXT: {{^}}BAD_OPTION{{$}}
// CHECK-NEXT: {{^}}Error: invalid version number in '-mmacosx-version-min=bogus'{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}BAD_OPTION_MISSING_ISYSROOT{{$}}
// CHECK-NEXT: {{^}}Error: invalid version number in '-mmacosx-version-min=bogus'{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}BAD_DATE{{$}}
// CHECK-NEXT: {{^}}Error: environment variable 'SOURCE_DATE_EPOCH' ('bogus') must be a non-negative decimal integer <= 253402300799{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}BAD_VAR{{$}}
// CHECK-NEXT: {{^}}Error: invalid version number in 'MACOSX_DEPLOYMENT_TARGET=bogus'{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}HELP{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}Usage:{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}NO_SOURCE{{$}}
// CHECK-NEXT: {{^}}Error: source file not specified{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}UNKNOWN_OPTION{{$}}
// CHECK-NEXT: {{^}}Unknown option -frobnicate{{$}}
// CHECK-NEXT: {{^}}Use -h for help{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}

// For a Linux target SDKROOT means nothing: the sysroot is what the options say.
// CHECK-NEXT: {{^}}LINUX{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/sysroot/usr/local/include{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/sysroot/usr/include/x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/sysroot/usr/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// CHECK-NEXT: {{^}}LINUX_NO_SYSROOT{{$}}
// CHECK-NEXT: {{^}}0{{$}}

// For a Linux target an -isysroot that does not exist is not warned about.
// CHECK-NEXT: {{^}}LINUX_MISSING_ISYSROOT{{$}}
// CHECK-NEXT: {{^}}0{{$}}

// The headers of the SDK's usr/include and usr/local/include are found, as system headers.
// CHECK-NEXT: {{^}}HEADERS{{$}}
// CHECK-NEXT: {{^}}# {{[0-9]+}} "{{.*}}macos-sdk.check.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/macos-sdk/usr/include/sdk.h" 1 3{{$}}
// CHECK-NEXT: {{^}}int sdk_usr_include_sdk;{{$}}
// CHECK-NEXT: {{^}}# {{[0-9]+}} "{{.*}}macos-sdk.check.c" 2{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/macos-sdk/usr/local/include/local.h" 1 3{{$}}
// CHECK-NEXT: {{^}}int sdk_usr_local_include_local;{{$}}
// CHECK-NEXT: {{^}}# {{[0-9]+}} "{{.*}}macos-sdk.check.c" 2{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
