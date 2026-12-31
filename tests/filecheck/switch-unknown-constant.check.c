// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { %subc --target=aarch64-linux-gnu -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A `switch` that selects by a constant that subc does not compute: a call that only Clang folds, or
// a `long double` that the host has no type of. Each has the `case` it selects, so that Clang says
// nothing; nor is anything said of what the `case`s leave out or cannot have, nor of the end of the
// function. The diagnostics, of what is no constant, are Clang 18's.
// clang-format off
enum G { GA, GB = 4, GC = 0x80 } g; int i; unsigned long strlen(const char *);

// Not constants.
int d01(void) { switch ((enum G)__builtin_bitreverse8(i)) { case GC: return 1; case 7: ; } }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:85: warning: case value not in enumerated type 'enum G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: warning: enumeration values 'GA' and 'GB' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:92: warning: non-void function does not return a value in all control paths{{$}}
int d02(long double d) { switch ((enum G)(d + 4.0L)) { case GB: return 1; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: enumeration values 'GA' and 'GC' not handled in switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:77: warning: non-void function does not return a value in all control paths{{$}}
int d03(const char *s) { switch (strlen(s)) { case 4: return 1; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:67: warning: non-void function does not return a value in all control paths{{$}}
int d04(void) { switch (1 ? g : (enum G)__builtin_bitreverse8(1)) { case GC: return 1; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:90: warning: non-void function does not return a value in all control paths{{$}}

// Constants.
void a01(void) { switch ((enum G)__builtin_bitreverse8(1)) { case GC: ; } switch ((enum G)__builtin_clzs(0x0800)) { case GB: ; case 7: ; } }
void a02(void) { switch ((enum G)4.0L) { case GB: ; case 7: ; } switch ((enum G)(i++, 4.0L)) { case GB: ; } switch ((enum G)strlen("four")) { case GB: ; } }
void a03(void) { const enum G k = (enum G)__builtin_bitreverse8(1); switch (0 ? g : (enum G)__builtin_bitreverse8(1)) { case GC: ; } switch (k) { case GC: ; } switch ((enum G)(4.0L > 3)) { case 1: ; } }

// Control comes to the `case` that is selected, and to no other one.
int b01(void) { switch ((enum G)__builtin_bitreverse8(1)) { case GC: return 1; } }
int b02(void) { switch ((enum G)__builtin_bitreverse8(1)) { case GC: return 1; default: ; } }
int b03(void) { switch (__builtin_bitreverse8(1)) { case 0x80: return 1; } }
int b04(void) { switch (__builtin_bitreverse8(1)) { case 1: i = i << 40; case 0x80: return 1; default: ; } }
int b05(void) { switch ((int)4.0L) { case 4: return 1; } }
int b06(void) { switch ((int)4.0L) { default: i = i << 40; break; case 4: return 1; } }

// With a `default` the values are looked at, as in Clang.
void c01(void) { switch ((enum G)__builtin_bitreverse8(1)) { case GC: case 7: default: ; } switch ((enum G)4.0L) { case 7: default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:76: warning: case value not in enumerated type 'enum G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:121: warning: case value not in enumerated type 'enum G'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
