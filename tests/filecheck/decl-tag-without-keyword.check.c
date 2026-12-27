// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The name of a structure, a union or an enumeration without its keyword, in a declaration.
// clang-format off
struct S1 { int a1; }; S1 x1; int y1 = x1.a;
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:24: error: must use 'struct' tag to refer to type 'S1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: error: no member named 'a' in 'struct S1'{{$}}
struct S2 { int a2; }; const S2 x2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: must use 'struct' tag to refer to type 'S2'{{$}}
struct S3 { int a3; }; S3 f3(int);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: must use 'struct' tag to refer to type 'S3'{{$}}
struct S4 { int a4; }; int f4(S4 x4);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: must use 'struct' tag to refer to type 'S4'{{$}}
struct S5 { int a5; }; struct T5 { S5 x5; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: must use 'struct' tag to refer to type 'S5'{{$}}
struct S6 { int a6; }; int a6 = sizeof(S6);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: use of undeclared identifier 'S6'{{$}}
struct S7 { int a7; }; int S7; S7 x7;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: must use 'struct' tag to refer to type 'S7'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: note: struct 'S7' is hidden by a non-type declaration of 'S7' here{{$}}
struct S8 { int a8; }; static S8 *x8;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: must use 'struct' tag to refer to type 'S8'{{$}}
struct S9 { int a9; }; S9;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
struct S10 { int a10; }; void f10(void) { const S10 x10 = { 1 }; static S10 y10; static S10 *z10 = &y10; for (S10 i10; ;) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: error: must use 'struct' tag to refer to type 'S10'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:73: error: must use 'struct' tag to refer to type 'S10'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:89: error: must use 'struct' tag to refer to type 'S10'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:111: error: use of undeclared identifier 'S10'{{$}}
enum E11 { A11 }; E11 x11 = A11; E11 f11(E11 y11, E11 z11); static E11; const E11; E11 * p11;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: must use 'enum' tag to refer to type 'E11'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: must use 'enum' tag to refer to type 'E11'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:42: error: must use 'enum' tag to refer to type 'E11'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:51: error: must use 'enum' tag to refer to type 'E11'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:68: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:79: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:79: error: redefinition of 'E11' with a different type: 'const int' vs 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:68: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:84: error: must use 'enum' tag to refer to type 'E11'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:68: note: enum 'E11' is hidden by a non-type declaration of 'E11' here{{$}}
struct S13 { int a13; }; S13 { int b13; } x13;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: expected ';' after top level declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:43: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
struct S14 { int a14; }; const S14 { int b14; } x14;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: expected ';' after top level declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:49: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
struct S15 { int a15; }; S15 x15, y15; S15 z15[2]; typedef S15 T15; T15 t15 = { 1 };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: must use 'struct' tag to refer to type 'S15'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: must use 'struct' tag to refer to type 'S15'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:60: error: must use 'struct' tag to refer to type 'S15'{{$}}
struct S16 { int a16; }; S16 typedef T16; T16 t16;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: must use 'struct' tag to refer to type 'S16'{{$}}
struct S17 { int a17; }; S17 S17;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: must use 'struct' tag to refer to type 'S17'{{$}}
struct S18 { int a18; }; S18; S18 = 1; S18(1); S18[2];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:44: error: expected parameter declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:44: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:43: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:40: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:40: error: redefinition of 'S18' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:31: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:48: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:48: error: redefinition of 'S18' with a different type: 'int[2]' vs 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:31: note: previous definition is here{{$}}
struct S19 { int a19; }; int S19 = 1, a19 = 2; const S19 x19; S19 *p19;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:54: error: must use 'struct' tag to refer to type 'S19'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: note: struct 'S19' is hidden by a non-type declaration of 'S19' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:63: error: must use 'struct' tag to refer to type 'S19'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:30: note: struct 'S19' is hidden by a non-type declaration of 'S19' here{{$}}
struct S20 { int a20; }; int S20(int); int S20(int); static S20 x20; S20 S20(int);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:61: error: must use 'struct' tag to refer to type 'S20'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: note: struct 'S20' is hidden by a non-type declaration of 'S20' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:70: error: must use 'struct' tag to refer to type 'S20'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:44: note: struct 'S20' is hidden by a non-type declaration of 'S20' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:74: error: conflicting types for 'S20'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:44: note: previous declaration is here{{$}}
struct S21 { int a21; }; unsigned S21 x21; int S21 y21;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: expected ';' after top level declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: error: redefinition of 'S21' with a different type: 'int' vs 'unsigned int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:35: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:51: error: expected ';' after top level declarator{{$}}
struct S22 { int a22; }; _Alignas(S22) int x22; _Atomic(S22) y22; __typeof__(S22) z22;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: use of undeclared identifier 'S22'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:57: error: must use 'struct' tag to refer to type 'S22'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:78: error: use of undeclared identifier 'S22'{{$}}
struct S24 { int a24; }; int x24 = (S24){ 1 }.a; int y24 = (S24)1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: use of undeclared identifier 'S24'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:61: error: use of undeclared identifier 'S24'{{$}}
struct S25 { int a25; }; int f25(S25, S25 *); int f25(int S25, S25 x25);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: redefinition of parameter 'S25'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:33: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:34: error: a parameter list without types is only allowed in a function definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:64: error: must use 'struct' tag to refer to type 'S25'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:59: note: struct 'S25' is hidden by a non-type declaration of 'S25' here{{$}}
struct S26 { int a26; }; enum E26 : S26 { A26 };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: must use 'struct' tag to refer to type 'S26'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: redefinition of 'S26'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:8: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:43: error: unknown type name 'A26'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:47: error: expected member name or ';' after declaration specifiers{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:46: warning: expected ';' at end of declaration list{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:37: error: non-integral type 'struct (unnamed struct at {{.*}}:[[@LINE-7]]:37)' is an invalid underlying type{{$}}
struct S27 { int a27; }; struct S27 f27(a27) S27 a27; { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: expected function body after function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:55: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}END{{$}}
