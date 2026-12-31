// RUN: { %subc --target=arm64-apple-macos -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v "values 'BB', 'BC', and 'BD' not handled" > %t
// RUN: %filecheck %s < %t
// RUN: %subc --target=x86_64-linux-gnu -fsyntax-only %s 2>&1 | grep -c "26: warning: enumeration values 'BB', 'BC', and 'BD' not handled in switch" | grep -x 1

// Where the warnings about a `switch` over an enumeration are not those of Clang 18.
// clang-format off

// On macOS `availability` may say that a constant needs no `case`; as it is not evaluated, nothing
// is said to be left out where one with it is. Clang names there BB and BD. On Linux it says nothing
// and all three are named.
enum A3 { BA, BB __attribute__((availability(macos, introduced=99.0))), BC __attribute__((availability(macos, unavailable))), BD } a3;
void b01(void) { switch (a3) { case BA: ; } switch (a3) { case BA: case BB: case BC: ; } switch (a3) { case BA: case BB: case BC: case BD: ; } }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:53: warning: enumeration value 'BD' not handled in switch{{$}}

// The flags of `flag_enum` above bit 31 are flags wherever they are written. Clang 18 forgets them
// after a constant of fewer bits, and warns of the first `case`; Clang 23 does not.
enum __attribute__((flag_enum)) A1 { AA = 1LL << 40, AB = 1 } a1;
enum __attribute__((flag_enum)) A2 { AC = 1, AD = 1LL << 40, AE = 1LL << 40 | 1 } a2;
void a01(void) { switch (a1) { case AA | AB: case 1LL << 41: default: ; } switch (a2) { case AC | AD: default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: warning: case value not in enumerated type 'enum A1'{{$}}

// A `switch` without a label over constants that need none: Clang warns of the end of the function
// only if another statement follows the `switch`.
enum A4 { CA __attribute__((unavailable)), CB __attribute__((unavailable)) } a4;
int c01(void) { switch (a4) { } }
int c02(int i) { switch (a4) { } i = 1; }
// CHECK-NEXT: {{^}}END{{$}}
