// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// What is said of a `switch` over an enumeration, or one that selects by a constant, with an error
// in it. The diagnostics are Clang 18's.
// clang-format off
enum E { EA, EB, EC = 5 } e; enum F { FA = 1, FB = 2 } f; int i; char c; struct S { int a; } s;

// A constant that is there twice, or two `default`s: only what the labels themselves are warned of.
void a01(void) { switch (e) { case EA: ; case EA: ; } switch (e) { case 7: ; case 7: ; case EB: ; } switch (3) { case 1: ; case 1: ; } }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:47: error: duplicate case value 'EA'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:83: error: duplicate case value '7'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:73: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:129: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:119: note: previous case defined here{{$}}
void a02(void) { switch (c) { case 256: ; case 0: ; case 257: ; } switch (e) { case (enum F)0: ; case EA: ; } switch (e) { default: ; case 7: ; default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: warning: overflow converting case value to switch condition type (257 to 1){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: warning: overflow converting case value to switch condition type (256 to 0){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:85: warning: comparison of different enumeration types in switch statement ('enum E' and 'enum F'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:103: error: duplicate case value: '0' and 'EA' both equal '0'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:85: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:124: error: multiple default labels in one switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:145: note: previous case defined here{{$}}

// A constant with an error: nothing of the constants of the `switch`, nor of the labels before it.
void b01(void) { switch (e) { case nope: ; case 9: ; } switch (c) { case 256: ; case nope: ; case 257: ; } switch (3) { case nope: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:86: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:99: warning: overflow converting case value to switch condition type (257 to 1){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:74: warning: overflow converting case value to switch condition type (256 to 0){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:126: error: use of undeclared identifier 'nope'{{$}}
void b02(void) { switch (e) { case i: ; case 9: ; } switch (c) { case 256: ; case i: ; case 257: ; } switch (3) { case i: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: expression is not an integer constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:83: error: expression is not an integer constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:93: warning: overflow converting case value to switch condition type (257 to 1){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:71: warning: overflow converting case value to switch condition type (256 to 0){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:120: error: expression is not an integer constant expression{{$}}
void b03(void) { switch (e) { case : ; case 9: ; } switch (c) { case 256: ; case : ; case 257: ; } switch (3) { case : ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:82: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:91: warning: overflow converting case value to switch condition type (257 to 1){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:70: warning: overflow converting case value to switch condition type (256 to 0){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:118: error: expected expression{{$}}
void b04(void) { switch (e) { case ; case 9: ; } switch (3) { case ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: warning: case value not in enumerated type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:26: warning: enumeration values 'EA', 'EB', and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:68: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:58: warning: no case matching constant switch condition '3'{{$}}
void b05(void) { switch (e) { case s: ; case 9: ; } switch (e) { case 1.5: ; case EA: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: integer constant expression must have integer type, not 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:71: error: integer constant expression must have integer type, not 'double'{{$}}
void b06(void) { switch (e) { case EA; case 9: ; } switch (e) { 9: ; } switch (e) { default ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: expected ':' after 'case'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:45: warning: case value not in enumerated type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:26: warning: enumeration values 'EB' and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:65: error: expected 'case' keyword before expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:65: warning: case value not in enumerated type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:60: warning: enumeration values 'EA', 'EB', and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:93: error: expected ':' after 'default'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:95: warning: label at end of compound statement is a C23 extension{{$}}

// An operand with an error.
void c01(void) { switch (nope) { case EA: ; } switch (s) { case EA: ; } switch (s.b) { case 256: ; } switch () { } switch (e nope) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: statement requires expression of integer type ('struct S' invalid){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:83: error: no member named 'b' in 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:110: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:126: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:123: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:124: warning: enumeration values 'EA', 'EB', and 'EC' not handled in switch{{$}}

// An error in another statement of the body.
void d01(void) { switch (e) { case EA: nope; } switch (3) { nope; } switch (e) { nope; case 9: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: warning: enumeration values 'EB' and 'EC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:61: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:56: warning: no case matching constant switch condition '3'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:82: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:93: warning: case value not in enumerated type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:77: warning: enumeration values 'EA', 'EB', and 'EC' not handled in switch{{$}}

// One of the constants was not declared.
enum G { GA, GB = nope, GC, GA = 7, GD } g;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: redefinition of enumerator 'GA'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:10: note: previous definition is here{{$}}
void f01(void) { switch (g) { } switch (g) { case GA: case GD: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: enumeration values 'GA', 'GB', and 'GC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:60: error: duplicate case value: 'GA' and 'GD' both equal '0'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:51: note: previous case defined here{{$}}
enum H h; void f02(void) { switch (h) { case EA: ; } switch (*(enum H *)&i) { case EA: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: statement requires expression of integer type ('enum H' invalid){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: error: statement requires expression of integer type ('enum H' invalid){{$}}

// Arguments of `enum_extensibility` that are no name leave the enumeration as it is.
enum __attribute__((enum_extensibility(3))) K1 { KA }; enum __attribute__((enum_extensibility("open"))) K2 { KB }; enum __attribute__((enum_extensibility)) K3 { KC };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: 'enum_extensibility' attribute requires parameter 0 to be an identifier{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:76: error: 'enum_extensibility' attribute requires parameter 0 to be an identifier{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:136: error: 'enum_extensibility' attribute takes one argument{{$}}
enum __attribute__((enum_extensibility(open, closed))) K4 { KD }; enum __attribute__((flag_enum(1))) K5 { KE = 1, KF = 2 };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: use of undeclared identifier 'closed'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:87: error: 'flag_enum' attribute takes no arguments{{$}}
void k01(enum K1 a, enum K2 b, enum K3 c) { switch (a) { case 3: default: ; } switch (b) { case 3: default: ; } switch (c) { case 3: default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:63: warning: case value not in enumerated type 'enum K1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:97: warning: case value not in enumerated type 'enum K2'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:131: warning: case value not in enumerated type 'enum K3'{{$}}
void k02(enum K4 a, enum K5 b) { switch (a) { case 3: default: ; } switch (b) { case 3: default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:52: warning: case value not in enumerated type 'enum K4'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:86: warning: case value not in enumerated type 'enum K5'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-19]]:8: error: tentative definition has type 'enum H' that is never completed{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-20]]:6: note: forward declaration of 'enum H'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
