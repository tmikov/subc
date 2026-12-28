// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Tags of the declaration list of a function definition, visible in its body (C11 6.2.1p4) and not
// after it. Clang 18 does not find them in the body: it calls these valid programs wrong.
// clang-format off
void a01(a) struct S { int x; } a; { struct S b; b.x = a.x; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:20: warning: declaration of 'struct S' will not be visible outside of this function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:6: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void a02(a) struct S { int x; } *a; { struct S b = *a; b.y = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: warning: declaration of 'struct S' will not be visible outside of this function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:58: error: no member named 'y' in 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:6: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void a03(a) enum E3 { X = 3 } a; { int b[X]; a = X; b = 0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: declaration of 'enum E3' will not be visible outside of this function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:55: error: array type 'int[3]' is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:6: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void a04(a) enum E { Y } a; { enum E b = Y; a = b; b = nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: declaration of 'enum E' will not be visible outside of this function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:56: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:6: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void a05(a, b) struct S { int x; } a; struct S *b; { b = &a; b = nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: declaration of 'struct S' will not be visible outside of this function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:66: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:6: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void a06(p, a) struct S { int x; } *p; int a[sizeof(struct S) == 4 ? 1 : -1]; { a = p; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: declaration of 'struct S' will not be visible outside of this function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:83: warning: incompatible pointer types assigning to 'int *' from 'struct S *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:6: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
struct S a07;
int a08 = X;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: use of undeclared identifier 'X'{{$}}
// In a block of the body they can be declared anew, and in the body they are redeclared.
void b01(a) struct S { int x; } a; { { struct S { int y; } c; c.x = 1; } a.y = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: warning: declaration of 'struct S' will not be visible outside of this function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:65: error: no member named 'x' in 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:76: error: no member named 'y' in 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:6: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void b02(a) struct S { int x; } a; { struct S { int y; } c; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: warning: declaration of 'struct S' will not be visible outside of this function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:45: error: redefinition of 'S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:20: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:6: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void b03(a) enum F3 { X } a; { int X; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: declaration of 'enum F3' will not be visible outside of this function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: redefinition of 'X' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:23: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:6: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void b04(a) enum F4 { X } a; { { float X; X = "x"; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: declaration of 'enum F4' will not be visible outside of this function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:45: error: assigning to 'float' from incompatible type 'char[2]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:6: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-23]]:10: error: tentative definition has type 'struct S' that is never completed{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-24]]:8: note: forward declaration of 'struct S'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
