// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { %subc --target=aarch64-linux-gnu -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { %subc --target=arm64-apple-macos -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { %subc --target=x86_64-apple-macos -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Clang's warning about a value of an enumeration type converted to another one. Where the values
// may be more than the other type has, or lose their sign, Clang has a warning that is off by
// default in its place. The diagnostics are Clang 18's.
// clang-format off
enum E { EA } e; enum __attribute__((packed)) P { PA } p; enum __attribute__((packed)) PN { PNA = -1 } pn; enum HU { HA = 0x1ffffffff } hu;
enum N { NM = -1, NP } n; enum W { WA = 0xffffffff } w; enum HS { HSA = -1, HSB = 0x1ffffffff } hs; typedef enum { AA } anon; anon a; _Atomic enum E ae;
int i, j; unsigned u; enum E e2; void h(enum P); struct { enum E b : 3; enum P c : 3; } s;

// The type has fewer bits than that of the value.
enum P r1(void) { return e; }
void f1(void) { p = e; }
void f2(void) { h(e); }
void f3(void) { (void)(i ? e : p); }
void f4(void) { e = hu; e = hs; n = hs; }
void f5(void) { p = n; pn = n; p = ae; }
void f6(void) { enum P q = e; (void)q; }
void f7(void) { s.c = e; p = i ? e : EA; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:38: warning: implicit conversion from enumeration type 'enum E' to different enumeration type 'enum P'{{$}}

// As many or more.
enum E r2(void) { return p; }
void g1(void) { e = p; hu = e; hs = e; hs = hu; hu = hs; e = n; n = e; w = e; }
void g2(void) { enum P z[2] = { e, EA }; (void)z; }
void g3(void) { s.b = p; e = s.c; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:26: warning: implicit conversion from enumeration type 'enum P' to different enumeration type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:21: warning: implicit conversion from enumeration type 'enum P' to different enumeration type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:29: warning: implicit conversion from enumeration type 'enum E' to different enumeration type 'enum HU'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:37: warning: implicit conversion from enumeration type 'enum E' to different enumeration type 'enum HS'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:45: warning: implicit conversion from enumeration type 'enum HU' to different enumeration type 'enum HS'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:54: warning: implicit conversion from enumeration type 'enum HS' to different enumeration type 'enum HU'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:62: warning: implicit conversion from enumeration type 'enum N' to different enumeration type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:69: warning: implicit conversion from enumeration type 'enum E' to different enumeration type 'enum N'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:76: warning: implicit conversion from enumeration type 'enum E' to different enumeration type 'enum W'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:36: warning: implicit conversion from enumeration type 'enum E' to different enumeration type 'enum P'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:23: warning: implicit conversion from enumeration type 'enum P' to different enumeration type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:32: warning: implicit conversion from enumeration type 'enum P' to different enumeration type 'enum E'{{$}}

// The values are fewer than those of their type: a bit-field, what is assigned.
void v1(void) { p = s.b; }
void v2(void) { e = (hu = i & 7); e = (hu = u >> 3); e = (hu = (i == 1)); p = (n = i & 3); p = (n = i & 300); }
void v3(void) { p = (e = p); p = (e = i > 1); p = (e = (i > 1) + (j > 2)); p = (e = u * 2); p = (e = 0 ? i : 3); }
// For a sum, a difference and a product Clang goes by the types of the operands.
void v4(void) { e = (hu = i + j); e = (hu = i - j); e = (hu = i * j); e = (hu = hu + j); }
void v5(void) { e = (hu = (n = i)); e = (hs = hu & (e2 = i)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:23: warning: implicit conversion from enumeration type 'enum E' to different enumeration type 'enum P'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:25: warning: implicit conversion from enumeration type 'enum HU' to different enumeration type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:43: warning: implicit conversion from enumeration type 'enum HU' to different enumeration type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:62: warning: implicit conversion from enumeration type 'enum HU' to different enumeration type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:82: warning: implicit conversion from enumeration type 'enum N' to different enumeration type 'enum P'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:24: warning: implicit conversion from enumeration type 'enum E' to different enumeration type 'enum P'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:26: warning: implicit conversion from enumeration type 'enum P' to different enumeration type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:37: warning: implicit conversion from enumeration type 'enum E' to different enumeration type 'enum P'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:54: warning: implicit conversion from enumeration type 'enum E' to different enumeration type 'enum P'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:100: warning: implicit conversion from enumeration type 'enum E' to different enumeration type 'enum P'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:25: warning: implicit conversion from enumeration type 'enum HU' to different enumeration type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:43: warning: implicit conversion from enumeration type 'enum HU' to different enumeration type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:61: warning: implicit conversion from enumeration type 'enum HU' to different enumeration type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:25: warning: implicit conversion from enumeration type 'enum HU' to different enumeration type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:30: warning: implicit conversion from enumeration type 'enum N' to different enumeration type 'enum HU'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-16]]:45: warning: implicit conversion from enumeration type 'enum HS' to different enumeration type 'enum E'{{$}}

// Enumeration constants, by their values and their signs.
void c1(void) { p = EA; pn = EA; pn = NM; n = PA; e = AA; e = NP; hs = EA; }
void c2(void) { e = NM; p = NM; w = NM; n = WA; }
void c3(void) { p = WA; e = HA; hs = HA; n = HA; }
void c4(void) { p = i ? EA : PA; p = 0 ? e : EA; s.c = EA; }
// The name of a typedef.
void c5(void) { e = a; e = i ? e : AA; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:21: warning: implicit conversion from enumeration type 'enum E' to different enumeration type 'enum P'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:30: warning: implicit conversion from enumeration type 'enum E' to different enumeration type 'enum PN'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:39: warning: implicit conversion from enumeration type 'enum N' to different enumeration type 'enum PN'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:47: warning: implicit conversion from enumeration type 'enum P' to different enumeration type 'enum N'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:55: warning: implicit conversion from enumeration type 'anon' to different enumeration type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:63: warning: implicit conversion from enumeration type 'enum N' to different enumeration type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:72: warning: implicit conversion from enumeration type 'enum E' to different enumeration type 'enum HS'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:38: warning: implicit conversion from enumeration type 'enum HU' to different enumeration type 'enum HS'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:21: warning: implicit conversion from 'unsigned int' to 'enum P' changes value from 4294967295 to 255{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:29: warning: implicit conversion from 'unsigned long' to 'enum E' changes value from 8589934591 to 4294967295{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:46: warning: implicit conversion from 'unsigned long' to 'enum N' changes value from 8589934591 to -1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:25: warning: implicit conversion from enumeration type 'enum E' to different enumeration type 'enum P'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:46: warning: implicit conversion from enumeration type 'enum E' to different enumeration type 'enum P'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-16]]:56: warning: implicit conversion from enumeration type 'enum E' to different enumeration type 'enum P'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:21: warning: implicit conversion from enumeration type 'anon' to different enumeration type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-16]]:36: warning: implicit conversion from enumeration type 'anon' to different enumeration type 'enum E'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
