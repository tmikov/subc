// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { %subc --target=arm64-apple-macos -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The attributes `flag_enum` and `enum_extensibility`, from which declaration of an enumeration
// they count, and which of several does. The diagnostics are Clang 18's.
// clang-format off

// From a declaration before the definition, and not from one after it.
enum __attribute__((flag_enum)) A1; enum A1 { AA = 1, AB = 8 }; enum A2 { AC = 1, AD = 2 }; enum __attribute__((flag_enum)) A2;
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:113: warning: attribute declaration must precede definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:70: note: previous definition is here{{$}}
void a01(enum A1 a) { switch (a) { case 9: case 2: default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: warning: case value not in enumerated type 'enum A1'{{$}}
void a02(enum A2 a) { switch (a) { case 3: default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: warning: case value not in enumerated type 'enum A2'{{$}}
enum __attribute__((enum_extensibility(open))) A3; enum A3 { AE }; enum A4 { AF }; enum __attribute__((enum_extensibility(open))) A4;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:104: warning: attribute declaration must precede definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:73: note: previous definition is here{{$}}
void a03(enum A3 a, enum A4 b) { switch (a) { case 3: default: ; } switch (b) { case 3: default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:86: warning: case value not in enumerated type 'enum A4'{{$}}
enum A5 { AG = 1, AH = 2 } __attribute__((flag_enum)); enum A6 { AI } __attribute__((enum_extensibility(open)));
void a04(enum A5 a, enum A6 b) { switch (a) { case 3: case 4: default: ; } switch (b) { case 3: default: ; } switch (b) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:60: warning: case value not in enumerated type 'enum A5'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:118: warning: enumeration value 'AI' not handled in switch{{$}}

// The first `enum_extensibility` counts, of one list and of several declarations.
enum __attribute__((enum_extensibility(open), enum_extensibility(closed))) B1 { BA };
enum __attribute__((enum_extensibility(closed), enum_extensibility(open))) B2 { BB };
void b01(enum B1 a, enum B2 b) { switch (a) { case 3: default: ; } switch (b) { case 3: default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:86: warning: case value not in enumerated type 'enum B2'{{$}}
enum __attribute__((enum_extensibility(open))) B3; enum __attribute__((enum_extensibility(closed))) B3 { BC };
enum __attribute__((enum_extensibility(closed))) B4; enum B4 { BD } __attribute__((enum_extensibility(open)));
void b02(enum B3 a, enum B4 b) { switch (a) { case 3: default: ; } switch (b) { case 3: default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:52: warning: case value not in enumerated type 'enum B3'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:86: warning: case value not in enumerated type 'enum B4'{{$}}

// An argument that is no such name leaves nothing, and one of `closed` the enumeration as it is.
enum __attribute__((enum_extensibility(foo))) C1 { CA }; enum __attribute__((enum_extensibility(foo), enum_extensibility(open))) C2 { CB };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: warning: 'enum_extensibility' attribute argument not supported: 'foo'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:78: warning: 'enum_extensibility' attribute argument not supported: 'foo'{{$}}
enum __attribute__((__enum_extensibility__(closed))) C3 { CC }; enum __attribute__((enum_extensibility(__open__))) C4 { CD };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:85: warning: 'enum_extensibility' attribute argument not supported: '__open__'{{$}}
void c01(enum C1 a, enum C2 b) { switch (a) { case 3: default: ; } switch (b) { case 3: default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:52: warning: case value not in enumerated type 'enum C1'{{$}}
void c02(enum C3 a, enum C4 b) { switch (a) { case 3: default: ; } switch (b) { case 3: default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:52: warning: case value not in enumerated type 'enum C3'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:86: warning: case value not in enumerated type 'enum C4'{{$}}

// In a declaration of objects, of a type and of something else.
enum __attribute__((flag_enum)) A2 d1; int d2 __attribute__((flag_enum, enum_extensibility(open)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:62: warning: 'flag_enum' attribute only applies to enums{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:73: warning: 'enum_extensibility' attribute only applies to enums{{$}}
typedef enum { DA = 1, DB = 2 } D3 __attribute__((flag_enum)); struct __attribute__((flag_enum, enum_extensibility(open))) D4 { int a; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: warning: 'flag_enum' attribute only applies to enums{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:86: warning: 'flag_enum' attribute only applies to enums{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:97: warning: 'enum_extensibility' attribute only applies to enums{{$}}
void d01(D3 a) { switch (a) { case 3: default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: warning: case value not in enumerated type 'D3'{{$}}

// A constant that fits in an `int` has the bits of one, whatever the type of the enumeration.
enum __attribute__((flag_enum)) E1 { YA = -2147483647 - 1, YB = 1, YC = -2147483647, YD = 1LL << 40 };
void e01(enum E1 a) { switch (a) { case YD | YB: case YA: case 2: default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:55: warning: case value not in enumerated type 'enum E1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:64: warning: case value not in enumerated type 'enum E1'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
