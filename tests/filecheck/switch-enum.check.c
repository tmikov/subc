// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only -isystem %S/Inputs/switch-enum %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s
// RUN: { %subc --target=arm64-apple-macos -fsyntax-only -isystem %S/Inputs/switch-enum %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s

// A `switch` over an enumeration that leaves out constants or has values that are none, one that
// selects by a constant no `case` has, and labels of another enumeration. The diagnostics are
// Clang 18's.
// clang-format off
#include <system-switch.h>
enum E { EA, EB, EC = 5 } e; enum F { FA = 1, FB = 2, FC = 4 } f; int i, j; long l; char c; unsigned u;
enum T { TA, TB, TC, TD, TE } t; enum One { O1 } one; enum Dup { D1, D2 = 0, D3 } dup;
typedef enum { AN1, AN2 } An; An an; enum { U1, U2 } un; typedef enum E Et; Et et; typedef Et const Ect; Ect ect = 1;
enum Neg { NC = 3, NA = -1, NB } ng; struct S { enum E e; enum E bit : 4; enum Neg nb : 4; An abit : 3; } s, *ps;
const enum E ce = 9; volatile enum E ve; _Atomic enum E ae; enum E fe(void), *pe, arr[2];

// What is left out, by value, and of equal values the first declared.
void a01(void) { switch (e) { } switch (e) { case EA: ; } switch (e) { case EA: case EB: ; } switch (e) { default: ; } }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:26: warning: enumeration values 'EA', 'EB', and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: warning: enumeration values 'EB' and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:67: warning: enumeration value 'EC' not handled in switch{{$}}
void a02(void) { switch (t) { } switch (t) { case TA: ; } switch (t) { case 1: case TA: ; } switch (one) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: 5 enumeration values not handled in switch: 'TA', 'TB', 'TC'...{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: warning: 4 enumeration values not handled in switch: 'TB', 'TC', 'TD'...{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:67: warning: enumeration values 'TC', 'TD', and 'TE' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:101: warning: enumeration value 'O1' not handled in switch{{$}}
void a03(void) { switch (dup) { case D1: ; } switch (dup) { case D3: ; } switch (dup) { } switch (dup) { case D2: case D3: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: enumeration value 'D3' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: warning: enumeration value 'D1' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:82: warning: enumeration values 'D1' and 'D3' not handled in switch{{$}}
void a04(void) { switch (ng) { } switch (ng) { case 0: ; } switch (ng) { case 3: case -1: ; } switch (ng) { case 0: case 3: case -1: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: enumeration values 'NA', 'NB', and 'NC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: warning: enumeration values 'NA' and 'NC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:68: warning: enumeration value 'NB' not handled in switch{{$}}
void a05(void) { switch (e) case EA: ; switch (e) default: ; switch (e) case 3: ; switch (e) i = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: enumeration values 'EB' and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:78: warning: case value not in enumerated type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:70: warning: enumeration values 'EA', 'EB', and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:91: warning: enumeration values 'EA', 'EB', and 'EC' not handled in switch{{$}}

// Values that are no constant, by value, before what is left out; also with a `default`.
void b01(void) { switch (e) { case 2: ; default: ; } switch (e) { case 7: case EA: case 6: case EB: case EC: case -1: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: warning: case value not in enumerated type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:89: warning: case value not in enumerated type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:72: warning: case value not in enumerated type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:115: warning: case value not in enumerated type 'enum E'{{$}}
void b02(void) { switch (e) { case 7: case 6: ; } switch (f) { case 3: case 0: ; default: ; } switch (one) { default: case 1: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: warning: case value not in enumerated type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: warning: case value not in enumerated type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:26: warning: enumeration values 'EA', 'EB', and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:77: warning: case value not in enumerated type 'enum F'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:69: warning: case value not in enumerated type 'enum F'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:124: warning: case value not in enumerated type 'enum One'{{$}}
void b03(void) { switch (e) { case (3): ; default: ; } switch (e) { case 1 + 2: ; default: ; } switch (e) { case (int)3: ; default: ; } switch (e) { case (enum E)3: ; default: ; } switch (e) { case -7: ; default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: warning: case value not in enumerated type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:74: warning: case value not in enumerated type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:114: warning: case value not in enumerated type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:155: warning: case value not in enumerated type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:199: warning: case value not in enumerated type 'enum E'{{$}}
void b04(void) { switch (e) { case TA: case TB: case TC: ; default: ; } switch (an) { case AN1: case 7: ; } switch (un) { case 9: ; } switch (et) { case 9: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:54: warning: case value not in enumerated type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:102: warning: case value not in enumerated type 'An'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:81: warning: enumeration value 'AN2' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:128: warning: case value not in enumerated type 'enum (unnamed enum at {{.*}}switch-enum.check.c:{{[0-9]+}}:38)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:117: warning: enumeration values 'U1' and 'U2' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:154: warning: case value not in enumerated type 'Et' (aka 'enum E'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:143: warning: enumeration values 'EA', 'EB', and 'EC' not handled in switch{{$}}

// What the operand is: the enumeration under implicit conversions and parentheses.
void c01(void) { switch ((e)) { case EA: ; } switch ((enum E)i) { case EA: ; } switch (e = EA) { case EA: ; } switch ((i = 0, e)) { case EA: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: enumeration values 'EB' and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: warning: enumeration values 'EB' and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:88: warning: enumeration values 'EB' and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:119: warning: enumeration values 'EB' and 'EC' not handled in switch{{$}}
void c02(void) { switch (*pe) { case EA: ; } switch (ps->e) { case EA: ; } switch (s.bit) { case EA: case 3: ; } switch (arr[1]) { case EA: ; } switch (fe()) { case EA: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: enumeration values 'EB' and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: warning: enumeration values 'EB' and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:107: warning: case value not in enumerated type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:84: warning: enumeration values 'EB' and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:122: warning: enumeration values 'EB' and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:153: warning: enumeration values 'EB' and 'EC' not handled in switch{{$}}
void c03(void) { switch (ve) { case EA: ; } switch (ae) { case EA: ; } switch (ect) { case EA: ; } switch (*(const enum E *)pe) { case EA: ; } switch (s.nb) { case NB: case -8: ; } switch (s.abit) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: enumeration values 'EB' and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: warning: enumeration values 'EB' and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:80: warning: no case matching constant switch condition '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:108: warning: enumeration values 'EB' and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:174: warning: case value not in enumerated type 'enum Neg'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:152: warning: enumeration values 'NA' and 'NC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:190: warning: enumeration values 'AN1' and 'AN2' not handled in switch{{$}}
void c04(void) { switch (+e) { case EA: ; } switch ((int)e) { case EA: ; } switch (e + 0) { case EA: ; } switch (i ? e : e) { case EA: ; } switch (e & 1) { case EA: ; } switch (i) { case EA: ; } switch (e == EB) { default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:196: warning: switch condition has boolean value{{$}}
void c05(void) { switch (__extension__ e) { case EA: ; } switch (_Generic(1, int: e)) { case EA: ; } switch (__builtin_choose_expr(1, e, i)) { case EA: ; } switch ((Et)i) { case EA: case 8: ; } switch (e |= EB) { } switch (e++) { } switch (--e) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: enumeration values 'EB' and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:66: warning: enumeration values 'EB' and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:110: warning: enumeration values 'EB' and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:188: warning: case value not in enumerated type 'Et' (aka 'enum E'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:165: warning: enumeration values 'EB' and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:203: warning: enumeration values 'EA', 'EB', and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:224: warning: enumeration values 'EA', 'EB', and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:241: warning: enumeration values 'EA', 'EB', and 'EC' not handled in switch{{$}}
#define SW(x) switch (x)
#define SWB(x) switch (x) { case EA: ; }
#define NUM 77
void c06(void) { SW(e) { } SWB(e) SWB((e)) SW(e) { case NUM: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: warning: enumeration values 'EA', 'EB', and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: warning: enumeration values 'EB' and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: warning: enumeration values 'EB' and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:57: warning: case value not in enumerated type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:47: warning: enumeration values 'EA', 'EB', and 'EC' not handled in switch{{$}}

// Enumerations of other widths and signs, and constants that need no `case`.
enum Big { B0, BL = 0x100000000, BM = 0x200000001 } big; enum BigN { M0 = -1, ML = 0x100000000 } bign; enum UL { UL0, UL1 = 0xffffffffffffffff } ul;
enum UI { UI0, UI1 = 0xffffffff } ui; enum __attribute__((packed)) P { P0, P1 = 200 } p; enum __attribute__((packed)) PN { PN0 = -1, PN1 } pn;
void d01(void) { switch (big) { } switch (big) { case B0: case 1: case BL: ; } switch (bign) { } switch (ul) { case -1: ; } switch (ul) { case 1: ; } switch (ui) { } switch (ui) { case -1: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: enumeration values 'B0', 'BL', and 'BM' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:64: warning: case value not in enumerated type 'enum Big'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:43: warning: enumeration value 'BM' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:88: warning: enumeration values 'M0' and 'ML' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:106: warning: enumeration value 'UL0' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:144: warning: case value not in enumerated type 'enum UL'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:133: warning: enumeration values 'UL0' and 'UL1' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:159: warning: enumeration values 'UI0' and 'UI1' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:175: warning: enumeration value 'UI0' not handled in switch{{$}}
void d02(void) { switch (p) { } switch (p) { case 256: ; } switch (p) { case P0: case 200: case -1: ; } switch (pn) { case 255: ; } switch (pn) { case -1: case 0: case 128: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: enumeration values 'P0' and 'P1' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: warning: overflow converting case value to switch condition type (256 to 0){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:51: warning: case value not in enumerated type 'enum P'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:41: warning: enumeration values 'P0' and 'P1' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:97: warning: overflow converting case value to switch condition type (-1 to 255){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:97: warning: case value not in enumerated type 'enum P'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:124: warning: overflow converting case value to switch condition type (255 to -1){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:124: warning: case value not in enumerated type 'enum PN'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:113: warning: enumeration values 'PN0' and 'PN1' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:169: warning: overflow converting case value to switch condition type (128 to -128){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:169: warning: case value not in enumerated type 'enum PN'{{$}}
enum Un { X0 __attribute__((unavailable)), X1, X2 __attribute__((deprecated)), X3 __attribute__((unused)), X4 } un2;
void d03(void) { switch (un2) { } switch (un2) { case X1: case X4: ; } switch (un2) { case X4: ; } switch (un2) { case 9: ; default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: enumeration values 'X1' and 'X4' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:80: warning: enumeration value 'X1' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:120: warning: case value not in enumerated type 'enum Un'{{$}}
enum SameUn { Y0, Y1 __attribute__((unavailable)) = 0, Y2 __attribute__((unused)), Y3 = 1 } sun;
void d04(void) { switch (sun) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: enumeration value 'Y0' not handled in switch{{$}}

// Flags, open enumerations and names of constant objects.
enum __attribute__((flag_enum)) FL { X_1 = 1, X_2 = 2, X_4 = 4, X_7 = 7 } fl; enum FN { FN0 = -2147483647 - 1, FN1 = 1 } __attribute__((flag_enum)) fn;
void e01(void) { switch (fl) { case 3: case 0: case 7: case 8: case ~1: case 9: ; default: ; } switch (fl) { case 1: ; } switch (fn) { case -2147483647: case 0: case 2: case -1: ; default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:61: warning: case value not in enumerated type 'enum FL'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:78: warning: case value not in enumerated type 'enum FL'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:69: warning: case value not in enumerated type 'enum FL'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:104: warning: enumeration values 'X_2', 'X_4', and 'X_7' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:175: warning: case value not in enumerated type 'enum FN'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:167: warning: case value not in enumerated type 'enum FN'{{$}}
enum __attribute__((enum_extensibility(open))) OP { OP0, OP1 } op; enum __attribute__((enum_extensibility(closed))) CL { CL0 } cl;
enum __attribute__((enum_extensibility(open), flag_enum)) OF { OF1 = 1 } of; enum __attribute__((enum_extensibility(open))) FW; enum FW { FW0 } fw;
void e02(void) { switch (op) { case 5: ; } switch (cl) { case 5: ; default: ; } switch (of) { case 5: ; } switch (fw) { case 5: ; default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: enumeration values 'OP0' and 'OP1' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:63: warning: case value not in enumerated type 'enum CL'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:89: warning: enumeration value 'OF1' not handled in switch{{$}}
extern const enum E ce; static const enum F cf = 8; const int ci = 8; const Et cet = 8;
void e03(void) { const enum E loc = 7; static const enum E sloc = 8; switch (e) { case loc: case sloc: case ce: ; default: ; } switch (e) { case cet: ; default: ; } switch (e) { case (ce): ; default: ; }
  switch (e) { case ci: ; default: ; } switch (e) { case cf: ; default: ; } switch (e) { case (int)ce: ; default: ; } switch (e) { case ce + 0: ; default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:88: warning: case value not in enumerated type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: warning: case value not in enumerated type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:58: warning: comparison of different enumeration types in switch statement ('enum E' and 'enum F'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:58: warning: case value not in enumerated type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:95: warning: case value not in enumerated type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:137: warning: case value not in enumerated type 'enum E'{{$}}

// Constants as operands.
void f01(void) { switch (3) { } switch (3) { case 1: case 2: ; } switch (3) { case 3: ; } switch (3) { default: ; } switch (3) { case 1: ; default: ; } switch (-1) { } switch (3u) { } switch (-1L) { case 0: ; } switch (0xffffffffffffffff) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: no case matching constant switch condition '3'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: warning: no case matching constant switch condition '3'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:161: warning: no case matching constant switch condition '-1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:177: warning: no case matching constant switch condition '3'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:193: warning: no case matching constant switch condition '-1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:220: warning: no case matching constant switch condition '18446744073709551615'{{$}}
void f02(void) { switch (EA) { case EB: ; } switch ((enum E)7) { } switch ((enum E)7) { case 8: ; } switch ((enum E)7) { default: ; case 8: ; } switch (1 + 1) { } switch ((i = 1, 2)) { } switch (sizeof(int)) { case 8: ; } switch ('a') { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: no case matching constant switch condition '0'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: warning: no case matching constant switch condition '7'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:76: warning: no case matching constant switch condition '7'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:138: warning: case value not in enumerated type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:155: warning: no case matching constant switch condition '2'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:172: warning: no case matching constant switch condition '2'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:196: warning: no case matching constant switch condition '4'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:231: warning: no case matching constant switch condition '97'{{$}}
void f03(void) { const enum E k = EB; const int n = 2; switch (k) { } switch (k) { case EB: ; } switch (n) { case 3: ; } switch (ci) { } switch (2147483647 + 1) { } switch (1 / 0) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:64: warning: no case matching constant switch condition '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:105: warning: no case matching constant switch condition '2'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:130: warning: no case matching constant switch condition '8'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:157: warning: overflow in expression; result is -2147483648 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:157: warning: no case matching constant switch condition '-2147483648'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:176: warning: division by zero is undefined{{$}}

// Values the operand cannot have, from the last label to the first; and other enumerations.
void g01(void) { switch (c) { case 256: ; case 128: ; case -129: ; case 'a': ; case 255u: ; } switch (i) { case 0x100000001: ; case 4294967295: ; case -5000000000: ; } switch (u) { case -1: ; case 0x100000000: ; case -2L: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:85: warning: overflow converting case value to switch condition type (255 to 4294967295){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:60: warning: overflow converting case value to switch condition type (-129 to 127){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:48: warning: overflow converting case value to switch condition type (128 to -128){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:36: warning: overflow converting case value to switch condition type (256 to 0){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:152: warning: overflow converting case value to switch condition type (-5000000000 to -705032704){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:133: warning: overflow converting case value to switch condition type (4294967295 to -1){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:113: warning: overflow converting case value to switch condition type (4294967297 to 1){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:218: warning: overflow converting case value to switch condition type (-2 to 4294967294){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:198: warning: overflow converting case value to switch condition type (4294967296 to 0){{$}}
void g02(void) { _Bool b = i; switch (b) { case 2: ; case 1: ; default: ; } switch (l) { case 0xffffffffffffffff: ; } switch ((short)i) { case 65537: ; case 65536: ; } switch (e) { case 300000000000: ; default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: warning: switch condition has boolean value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: warning: overflow converting case value to switch condition type (2 to 0){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:158: warning: overflow converting case value to switch condition type (65536 to 0){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:144: warning: overflow converting case value to switch condition type (65537 to 1){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:187: warning: overflow converting case value to switch condition type (300000000000 to 3647256576){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:187: warning: case value not in enumerated type 'enum E'{{$}}
void g03(void) { switch (e) { case (enum F)0: ; case (enum E)1: ; case (enum F)5: ; } switch (i) { case (enum F)1: ; } switch (un) { case (enum F)0: ; default: ; } switch (an) { case (enum F)0: ; default: ; } switch (e) { case (An)0: ; default: ; } switch (et) { case (enum E)0: ; default: ; } switch (e) { case FA: ; default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:72: warning: comparison of different enumeration types in switch statement ('enum E' and 'enum F'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: warning: comparison of different enumeration types in switch statement ('enum E' and 'enum F'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:184: warning: comparison of different enumeration types in switch statement ('An' and 'enum F'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:228: warning: comparison of different enumeration types in switch statement ('enum E' and 'An'){{$}}
void g04(void) { switch (p) { case 256: ; case (enum E)257: ; case 0x100000000: ; default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:68: warning: overflow converting case value to switch condition type (4294967296 to 0){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: warning: overflow converting case value to switch condition type (257 to 1){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:48: warning: comparison of different enumeration types in switch statement ('enum P' and 'enum E'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:36: warning: overflow converting case value to switch condition type (256 to 0){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:36: warning: case value not in enumerated type 'enum P'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:48: warning: case value not in enumerated type 'enum P'{{$}}

// The order among the diagnostics of a body, and code control never comes to.
void h01(void) { switch (e) ; switch (3) ; i; switch (e) { case 9: j; } i == 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: enumeration values 'EA', 'EB', and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: warning: switch statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:39: warning: no case matching constant switch condition '3'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:42: warning: switch statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:42: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:65: warning: case value not in enumerated type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:55: warning: enumeration values 'EA', 'EB', and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:75: warning: equality comparison result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:75: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:44: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:68: warning: expression result unused{{$}}
void h02(void) { return; switch (e) { case 9: ; } switch (3) { } if (0) switch (e) { case EA: switch (t) { case (enum E)8: ; } } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: warning: case value not in enumerated type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: warning: enumeration values 'EA', 'EB', and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:59: warning: no case matching constant switch condition '3'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:113: warning: comparison of different enumeration types in switch statement ('enum T' and 'enum E'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:113: warning: case value not in enumerated type 'enum T'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:103: warning: 5 enumeration values not handled in switch: 'TA', 'TB', 'TC'...{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:81: warning: enumeration values 'EB' and 'EC' not handled in switch{{$}}
int h03(void) { switch (e) { case EA: return 1; case EB: return 2; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: enumeration value 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:70: warning: non-void function does not return a value in all control paths{{$}}
int h04(void) { switch (e) { case EA: return 1; case EB: return 2; case 5: return 3; case 7: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:91: warning: case value not in enumerated type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:98: warning: non-void function does not return a value in all control paths{{$}}
void h05(void) { switch (e) { case EA: switch (f) { case FA: ; } case 9: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: warning: enumeration values 'FB' and 'FC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:71: warning: case value not in enumerated type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:26: warning: enumeration values 'EB' and 'EC' not handled in switch{{$}}

// Where the enumeration is defined.
void k01(enum In { IN1, IN2 } x) { switch (x) { case IN1: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: warning: declaration of 'enum In' will not be visible outside of this function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: warning: enumeration value 'IN2' not handled in switch{{$}}
void k02(void) { enum E { LA = 3 } le; switch (le) { case 3: ; case EA: ; } switch (e) { case LA: ; default: ; } { enum E { LB } lf; switch (lf) { } } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:69: warning: case value not in enumerated type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:95: warning: case value not in enumerated type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:142: warning: enumeration value 'LB' not handled in switch{{$}}
enum Later *pl; enum Later { LT1, LT2 }; void k03(void) { switch (*pl) { case LT2: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:67: warning: enumeration value 'LT1' not handled in switch{{$}}
void k04(void) { switch (sys) { case SYS_A: ; } switch (sys) { case 8: ; default: ; } SYS_SWITCH(sys) SYS_SWITCH(e) switch (SYS_VAR) { } switch (e) { case SYS_NUM: ; default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: enumeration value 'SYS_B' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:69: warning: case value not in enumerated type 'enum Sys'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:87: warning: case value not in enumerated type 'enum Sys'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:98: warning: enumeration values 'SYS_A' and 'SYS_B' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:103: warning: case value not in enumerated type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:114: warning: enumeration values 'EA', 'EB', and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:125: warning: enumeration values 'SYS_A' and 'SYS_B' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:156: warning: case value not in enumerated type 'enum E'{{$}}

// Constants that cannot be the bits of a set.
enum __attribute__((flag_enum)) V1 { VA = 1, VB = 8, VC = 3, VD = 4, VE = 16 | 1, VF = ~1, VG = ~3, VH = -1, VI = 0 };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:54: warning: enumeration value 'VC' is out of range of flags in enumeration type 'V1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:70: warning: enumeration value 'VE' is out of range of flags in enumeration type 'V1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:92: warning: enumeration value 'VG' is out of range of flags in enumeration type 'V1'{{$}}
enum { WA = 1, WB = 3 } __attribute__((flag_enum)); typedef enum { WC = 6 } __attribute__((flag_enum)) Wt; enum __attribute__((flag_enum, enum_extensibility(open))) W2 { WD = 3 };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: enumeration value 'WB' is out of range of flags in enumeration type 'enum (unnamed at {{.*}}switch-enum.check.c:{{[0-9]+}}:1)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:68: warning: enumeration value 'WC' is out of range of flags in enumeration type 'enum (unnamed at {{.*}}switch-enum.check.c:{{[0-9]+}}:61)'{{$}}
void m01(void) { enum __attribute__((flag_enum)) W3 { WE = 3, WF = 0x300000000 } w; switch (w) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:55: warning: enumeration value 'WE' is out of range of flags in enumeration type 'W3'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:63: warning: enumeration value 'WF' is out of range of flags in enumeration type 'W3'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:93: warning: enumeration values 'WE' and 'WF' not handled in switch{{$}}

// A constant of an enumeration that needs more than an `int`, named by itself, is one all the same if
// its value fits.
enum X1 { XA = 0x80000000, XB = 128, XC = 0x100000000 }; enum X2 { XD = -1, XE = 300, XF = 0x100000001 };
void n01(void) { switch (c) { case XB: case (XA): case XC: default: ; } switch (c) { case XE: case XF: default: ; } switch (i) { case XB: case XD: case XC: default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:56: warning: overflow converting case value to switch condition type (4294967296 to 0){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:45: warning: overflow converting case value to switch condition type (2147483648 to 0){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:36: warning: overflow converting case value to switch condition type (128 to -128){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:100: warning: overflow converting case value to switch condition type (4294967297 to 1){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:91: warning: overflow converting case value to switch condition type (300 to 44){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:153: warning: overflow converting case value to switch condition type (4294967296 to 0){{$}}
// CHECK-NEXT: {{^}}END{{$}}
