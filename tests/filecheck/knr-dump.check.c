// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only -Xsubc-parse-bodies -Xsubc-dump-decls %s 2>/dev/null; echo "== $?"; %subc --target=x86_64-linux-gnu -fsyntax-only -Xsubc-dump-decls %s 2>/dev/null; echo "== $?"; } | %filecheck %s

// Function definitions with an identifier list in the dump, with their bodies and without: the type
// is the prototype made of the promoted types of the parameters, or of an earlier declaration that
// the types of the parameters match; the parameters have their own types, in the order of the
// identifier list. The types are Clang's.
// clang-format off
int f01(a) float a; { return f01(1); }
int f02(a) char a; { return a; }
int f03(b, a) int a[3], *b; { return a[*b]; }
int f04(float); int f04(a) float a; { return 1; }
int f05(a) const char a; { return 1; }
int f06(a) int a; { return a; } int f06();
int f07(int, ...); int f07(a) int a; { return 1; }
int f08(); int f08(a, b) unsigned short a; long double b; { return 1; }
int f09(char (*)[]); int f09(a) char (*a)[3]; { return 1; }
int f10(a) int a(char); { return a(1); }

// CHECK: {{^}}function f01 'int (double)' external definition 8:5{{$}}
// CHECK-NEXT: {{^}}  param a 'float'{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    return f01(1) 'int'{{$}}
// CHECK-NEXT: {{^}}function f02 'int (int)' external definition 9:5{{$}}
// CHECK-NEXT: {{^}}  param a 'char'{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    return a 'char' <LValueToRValue 'char'> <IntegralCast 'int'>{{$}}
// CHECK-NEXT: {{^}}function f03 'int (int *, int *)' external definition 10:5{{$}}
// CHECK-NEXT: {{^}}  param b 'int *'{{$}}
// CHECK-NEXT: {{^}}  param a 'int *'{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    return a[*b] 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}function f04 'int (float)' external 11:5{{$}}
// CHECK-NEXT: {{^}}  param (unnamed) 'float'{{$}}
// CHECK-NEXT: {{^}}function f04 'int (float)' external definition 11:21{{$}}
// CHECK-NEXT: {{^}}  param a 'float'{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    return 1 'int'{{$}}
// CHECK-NEXT: {{^}}function f05 'int (int)' external definition 12:5{{$}}
// CHECK-NEXT: {{^}}  param a 'const char'{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    return 1 'int'{{$}}
// CHECK-NEXT: {{^}}function f06 'int (int)' external definition 13:5{{$}}
// CHECK-NEXT: {{^}}  param a 'int'{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    return a 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}function f06 'int (int)' external 13:37{{$}}
// CHECK-NEXT: {{^}}  param (unnamed) 'int'{{$}}
// CHECK-NEXT: {{^}}function f07 'int (int, ...)' external 14:5{{$}}
// CHECK-NEXT: {{^}}  param (unnamed) 'int'{{$}}
// CHECK-NEXT: {{^}}function f07 'int (int, ...)' external definition 14:24{{$}}
// CHECK-NEXT: {{^}}  param a 'int'{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    return 1 'int'{{$}}
// CHECK-NEXT: {{^}}function f08 'int ()' external 15:5{{$}}
// CHECK-NEXT: {{^}}function f08 'int (int, long double)' external definition 15:16{{$}}
// CHECK-NEXT: {{^}}  param a 'unsigned short'{{$}}
// CHECK-NEXT: {{^}}  param b 'long double'{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    return 1 'int'{{$}}
// CHECK-NEXT: {{^}}function f09 'int (char (*)[])' external 16:5{{$}}
// CHECK-NEXT: {{^}}  param (unnamed) 'char (*)[]'{{$}}
// CHECK-NEXT: {{^}}function f09 'int (char (*)[3])' external definition 16:26{{$}}
// CHECK-NEXT: {{^}}  param a 'char (*)[3]'{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    return 1 'int'{{$}}
// CHECK-NEXT: {{^}}function f10 'int (int (*)(char))' external definition 17:5{{$}}
// CHECK-NEXT: {{^}}  param a 'int (*)(char)'{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    return a(1) 'int'{{$}}
// CHECK-NEXT: {{^}}== 0{{$}}
// CHECK-NEXT: {{^}}function f01 'int (double)' external definition 8:5{{$}}
// CHECK-NEXT: {{^}}  param a 'float'{{$}}
// CHECK-NEXT: {{^}}function f02 'int (int)' external definition 9:5{{$}}
// CHECK-NEXT: {{^}}  param a 'char'{{$}}
// CHECK-NEXT: {{^}}function f03 'int (int *, int *)' external definition 10:5{{$}}
// CHECK-NEXT: {{^}}  param b 'int *'{{$}}
// CHECK-NEXT: {{^}}  param a 'int *'{{$}}
// CHECK-NEXT: {{^}}function f04 'int (float)' external 11:5{{$}}
// CHECK-NEXT: {{^}}  param (unnamed) 'float'{{$}}
// CHECK-NEXT: {{^}}function f04 'int (float)' external definition 11:21{{$}}
// CHECK-NEXT: {{^}}  param a 'float'{{$}}
// CHECK-NEXT: {{^}}function f05 'int (int)' external definition 12:5{{$}}
// CHECK-NEXT: {{^}}  param a 'const char'{{$}}
// CHECK-NEXT: {{^}}function f06 'int (int)' external definition 13:5{{$}}
// CHECK-NEXT: {{^}}  param a 'int'{{$}}
// CHECK-NEXT: {{^}}function f06 'int (int)' external 13:37{{$}}
// CHECK-NEXT: {{^}}  param (unnamed) 'int'{{$}}
// CHECK-NEXT: {{^}}function f07 'int (int, ...)' external 14:5{{$}}
// CHECK-NEXT: {{^}}  param (unnamed) 'int'{{$}}
// CHECK-NEXT: {{^}}function f07 'int (int, ...)' external definition 14:24{{$}}
// CHECK-NEXT: {{^}}  param a 'int'{{$}}
// CHECK-NEXT: {{^}}function f08 'int ()' external 15:5{{$}}
// CHECK-NEXT: {{^}}function f08 'int (int, long double)' external definition 15:16{{$}}
// CHECK-NEXT: {{^}}  param a 'unsigned short'{{$}}
// CHECK-NEXT: {{^}}  param b 'long double'{{$}}
// CHECK-NEXT: {{^}}function f09 'int (char (*)[])' external 16:5{{$}}
// CHECK-NEXT: {{^}}  param (unnamed) 'char (*)[]'{{$}}
// CHECK-NEXT: {{^}}function f09 'int (char (*)[3])' external definition 16:26{{$}}
// CHECK-NEXT: {{^}}  param a 'char (*)[3]'{{$}}
// CHECK-NEXT: {{^}}function f10 'int (int (*)(char))' external definition 17:5{{$}}
// CHECK-NEXT: {{^}}  param a 'int (*)(char)'{{$}}
// CHECK-NEXT: {{^}}== 0{{$}}
