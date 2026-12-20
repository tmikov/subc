// RUN: { echo AARCH64; %subc -Xsubc-token-stream -c --target=aarch64-linux-gnu %s 2>&1; echo "status=$?"; echo X86_64; %subc -Xsubc-token-stream -c --target=x86_64-linux-gnu %s 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// The limits of the floating types of each target are valid constants of the target, also
// where its long double is not the one of the machine subc runs on (AArch64's binary128 on
// x86-64, x87's extended format on AArch64).
long double ldMax = __LDBL_MAX__;
long double ldMin = __LDBL_MIN__;
long double ldDenormMin = __LDBL_DENORM_MIN__;
long double ldEpsilon = __LDBL_EPSILON__;
double dMax = __DBL_MAX__;
double dDenormMin = __DBL_DENORM_MIN__;
float fMax = __FLT_MAX__;
float fDenormMin = __FLT_DENORM_MIN__;

// CHECK: {{^}}AARCH64{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}X86_64{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
