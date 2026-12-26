// RUN: { e() { echo "== $1"; %subc -E -nostdinc --target=$1 %s 2>&1 | grep -v -e '^# [0-9]' -e '^ *$'; echo "status=${PIPESTATUS[0]}"; }; echo BEGIN; e x86_64-linux-gnu; e aarch64-linux-gnu; e arm64-apple-macos; e x86_64-apple-macos; echo END; } | %filecheck %s

// The macros that <stdatomic.h> needs of a target. The least and fast types are those of the C
// library of the target: GCC's on Linux, Clang's on macOS.

#ifdef __STDC_NO_ATOMICS__
no atomics
#endif
orders: __ATOMIC_RELAXED __ATOMIC_CONSUME __ATOMIC_ACQUIRE
orders: __ATOMIC_RELEASE __ATOMIC_ACQ_REL __ATOMIC_SEQ_CST
#if __GCC_ATOMIC_BOOL_LOCK_FREE == 2 && __GCC_ATOMIC_CHAR_LOCK_FREE == 2 && \
    __GCC_ATOMIC_CHAR16_T_LOCK_FREE == 2 && __GCC_ATOMIC_CHAR32_T_LOCK_FREE == 2 && \
    __GCC_ATOMIC_WCHAR_T_LOCK_FREE == 2 && __GCC_ATOMIC_SHORT_LOCK_FREE == 2 && \
    __GCC_ATOMIC_INT_LOCK_FREE == 2 && __GCC_ATOMIC_LONG_LOCK_FREE == 2 && \
    __GCC_ATOMIC_LLONG_LOCK_FREE == 2 && __GCC_ATOMIC_POINTER_LOCK_FREE == 2
always lock free
#endif
least: __INT_LEAST8_TYPE__, __INT_LEAST16_TYPE__, __INT_LEAST32_TYPE__, __INT_LEAST64_TYPE__
unsigned: __UINT_LEAST8_TYPE__, __UINT_LEAST16_TYPE__, __UINT_LEAST32_TYPE__, __UINT_LEAST64_TYPE__
fast: __INT_FAST8_TYPE__, __INT_FAST16_TYPE__, __INT_FAST32_TYPE__, __INT_FAST64_TYPE__
unsigned: __UINT_FAST8_TYPE__, __UINT_FAST16_TYPE__, __UINT_FAST32_TYPE__, __UINT_FAST64_TYPE__

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}orders: 0 1 2{{$}}
// CHECK-NEXT: {{^}}orders: 3 4 5{{$}}
// CHECK-NEXT: {{^}}always lock free{{$}}
// CHECK-NEXT: {{^}}least: signed char, short, int, long int{{$}}
// CHECK-NEXT: {{^}}unsigned: unsigned char, unsigned short, unsigned int, long unsigned int{{$}}
// CHECK-NEXT: {{^}}fast: signed char, long int, long int, long int{{$}}
// CHECK-NEXT: {{^}}unsigned: unsigned char, long unsigned int, long unsigned int, long unsigned int{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== aarch64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}orders: 0 1 2{{$}}
// CHECK-NEXT: {{^}}orders: 3 4 5{{$}}
// CHECK-NEXT: {{^}}always lock free{{$}}
// CHECK-NEXT: {{^}}least: signed char, short, int, long int{{$}}
// CHECK-NEXT: {{^}}unsigned: unsigned char, unsigned short, unsigned int, long unsigned int{{$}}
// CHECK-NEXT: {{^}}fast: signed char, long int, long int, long int{{$}}
// CHECK-NEXT: {{^}}unsigned: unsigned char, long unsigned int, long unsigned int, long unsigned int{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== arm64-apple-macos{{$}}
// CHECK-NEXT: {{^}}orders: 0 1 2{{$}}
// CHECK-NEXT: {{^}}orders: 3 4 5{{$}}
// CHECK-NEXT: {{^}}always lock free{{$}}
// CHECK-NEXT: {{^}}least: signed char, short, int, long long int{{$}}
// CHECK-NEXT: {{^}}unsigned: unsigned char, unsigned short, unsigned int, long long unsigned int{{$}}
// CHECK-NEXT: {{^}}fast: signed char, short, int, long long int{{$}}
// CHECK-NEXT: {{^}}unsigned: unsigned char, unsigned short, unsigned int, long long unsigned int{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== x86_64-apple-macos{{$}}
// CHECK-NEXT: {{^}}orders: 0 1 2{{$}}
// CHECK-NEXT: {{^}}orders: 3 4 5{{$}}
// CHECK-NEXT: {{^}}always lock free{{$}}
// CHECK-NEXT: {{^}}least: signed char, short, int, long long int{{$}}
// CHECK-NEXT: {{^}}unsigned: unsigned char, unsigned short, unsigned int, long long unsigned int{{$}}
// CHECK-NEXT: {{^}}fast: signed char, short, int, long long int{{$}}
// CHECK-NEXT: {{^}}unsigned: unsigned char, unsigned short, unsigned int, long long unsigned int{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
