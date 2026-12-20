// RUN: { ! %subc -Xsubc-token-stream %s 2>&1; echo ARM64_MACOS; %subc -Xsubc-token-stream -c --target=arm64-apple-macos -DARM64_MACOS %s 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// Floating constant diagnostics (C99 6.4.4.2, 6.4.4p2), with Clang's texts for the values out of
// range.
// clang-format off

#ifndef ARM64_MACOS
1.5; 0x1.8p1; 1e-310; 1.7976931348623157e308; 1e-40f; 2.4703282292062328e-324;
// CHECK-NOT: {{.*}}.c:[[@LINE-1]]:

// The error range ends at the offending character, not at the end of the source line.
1.5x + 1;
// CHECK: {{.*}}.c:[[@LINE-1]]:1: error: invalid floating-point constant
// CHECK-NEXT: 1.5x + 1;
// CHECK-NEXT: ^~~~{{$}}

// Hex floats need a binary exponent. (0xef, where e and f are hex digits, is an integer constant;
// classifying it is the lexer's job.)
0x1.8;
// CHECK: {{.*}}.c:[[@LINE-1]]:1: error: hexadecimal floating constant requires an exponent

// Overflow is a warning, and so is a value rounded to zero; a subnormal value is silent.
1e999;
// CHECK: {{.*}}.c:[[@LINE-1]]:1: warning: magnitude of floating-point constant too large for type 'double'; maximum is 1.7976931348623157E+308
// CHECK-NEXT: 1e999;
// CHECK-NEXT: ^~~~~{{$}}
1e39f;
// CHECK: {{.*}}.c:[[@LINE-1]]:1: warning: magnitude of floating-point constant too large for type 'float'; maximum is 3.40282347E+38
0x1p99999;
// CHECK: {{.*}}.c:[[@LINE-1]]:1: warning: magnitude of floating-point constant too large for type 'double'; maximum is 1.7976931348623157E+308
1e-400;
// CHECK: {{.*}}.c:[[@LINE-1]]:1: warning: magnitude of floating-point constant too small for type 'double'; minimum is 4.9406564584124654E-324
2.4703282292062327e-324;
// CHECK: {{.*}}.c:[[@LINE-1]]:1: warning: magnitude of floating-point constant too small for type 'double'; minimum is 4.9406564584124654E-324
1e-50f;
// CHECK: {{.*}}.c:[[@LINE-1]]:1: warning: magnitude of floating-point constant too small for type 'float'; minimum is 1.40129846E-45
#else
// The long double of arm64 macOS is binary64: its range is double's, whatever the host's long
// double, and the warnings name long double.
1e-310L; 1.00000000000000011102230246251565404236316680908203125000001L;
1e999L;
1e-400L;
#endif

// CHECK: {{^}}ARM64_MACOS{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-5]]:1: warning: magnitude of floating-point constant too large for type 'long double'; maximum is 1.7976931348623157E+308
// CHECK-NEXT: 1e999L;
// CHECK-NEXT: ^~~~~~{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-7]]:1: warning: magnitude of floating-point constant too small for type 'long double'; minimum is 4.9406564584124654E-324
// CHECK-NEXT: 1e-400L;
// CHECK-NEXT: ^~~~~~~{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
