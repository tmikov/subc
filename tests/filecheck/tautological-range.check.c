// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s
// RUN: { %subc --target=aarch64-linux-gnu -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s
// RUN: { %subc --target=arm64-apple-macos -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s
// RUN: { %subc --target=x86_64-apple-macos -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s

// Clang's warnings about a comparison with a constant that the type of the other operand does not
// have, or that any truth value is on one side of, but for those with `char`, which
// tautological-range-char*.check.c have. They wait for the end of the function. The diagnostics are
// Clang 18's.
// clang-format off
typedef unsigned char u8; enum E { EA, EC = 5 } e; enum N { NM = -1 } en; enum BIG { B0 = 300, B1 = 1, B2 = 0 };
struct S { unsigned bf : 3; int sbf : 3; _Bool bb : 1; unsigned one : 1; signed char sc; long lb : 40; } s, *ps;
u8 uc; signed char sc, *sp; short sh; unsigned short us; int i, j, i1, *p; unsigned u; long l; unsigned long ul; __int128 i128; unsigned __int128 u128;
_Bool b, *bp; _Atomic int ai; _Atomic unsigned char auc; _Atomic _Bool ab; _Atomic enum E ae; volatile int vi; const u8 cu; double d; int f0(void), f1(int); unsigned char fu(void); _Complex int zi;
#define FITS(x) ((x) <= 0xffffffff)
#define SMALL(x) ((x) < 256)
#define EQ(a, b) ((a) == (b))
#define ID(x) x
#define ID2(x) ID(x)
#define false 0
#define true 1
#define FALSE 0
#define YES 1
#define NEVER 300
#define NO ID(0)
#define WRAP(x) ID(0)
#define WRAPF(x) ID(false)
#define NOT_FALSE ID2(FALSE)

// Integer types.
void a01(void) { (void)(sc == 128); (void)(sc == -129); (void)(sc < 128); (void)(sc != 1000L); (void)(sc == 1000u); (void)(128 > sc); (void)(-129 <= sc); (void)(-129 > sc); }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:28: warning: result of comparison of constant 128 with expression of type 'signed char' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: warning: result of comparison of constant -129 with expression of type 'signed char' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:67: warning: result of comparison of constant 128 with expression of type 'signed char' is always true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:85: warning: result of comparison of constant 1000 with expression of type 'signed char' is always true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:106: warning: result of comparison of constant 1000 with expression of type 'signed char' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:128: warning: result of comparison of constant 128 with expression of type 'signed char' is always true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:147: warning: result of comparison of constant -129 with expression of type 'signed char' is always true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:167: warning: result of comparison of constant -129 with expression of type 'signed char' is always false{{$}}
void a02(void) { (void)(uc == 300); (void)(uc == -1); (void)(uc < 256); (void)(uc > 1000); (void)(uc <= 300ull); (void)(uc >= -5); (void)(cu == 256); (void)(auc == 256); (void)(fu() == 256); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: warning: result of comparison of constant 300 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: warning: result of comparison of constant -1 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:65: warning: result of comparison of constant 256 with expression of type 'u8' (aka 'unsigned char') is always true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:83: warning: result of comparison of constant 1000 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:102: warning: result of comparison of constant 300 with expression of type 'u8' (aka 'unsigned char') is always true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:124: warning: result of comparison of constant -5 with expression of type 'u8' (aka 'unsigned char') is always true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:142: warning: result of comparison of constant 256 with expression of type 'const u8' (aka 'const unsigned char') is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:162: warning: result of comparison of constant 256 with expression of type 'unsigned char' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:183: warning: result of comparison of constant 256 with expression of type 'unsigned char' is always false{{$}}
void a03(void) { (void)(sh == 40000); (void)(us == 65536); (void)(us == -1); (void)(us == 5000000000); (void)((short)l == 70000); (void)((u8)i == 300); (void)(*sp == 128); (void)(ps->sc == 200); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: warning: result of comparison of constant 40000 with expression of type 'short' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: warning: result of comparison of constant 65536 with expression of type 'unsigned short' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:70: warning: result of comparison of constant -1 with expression of type 'unsigned short' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:88: warning: result of comparison of constant 5000000000 with expression of type 'unsigned short' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:120: warning: result of comparison of constant 70000 with expression of type 'short' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:144: warning: result of comparison of constant 300 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:164: warning: result of comparison of constant 128 with expression of type 'signed char' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:187: warning: result of comparison of constant 200 with expression of type 'signed char' is always false{{$}}
void a04(void) { (void)(i == 5000000000); (void)(i != 5000000000); (void)(i > 5000000000); (void)(5000000000 == i); (void)(i < 2147483648); (void)(u == 5000000000); (void)(u > -1L); (void)(vi == 5000000000); (void)(ai == 5000000000); (void)(i == -5000000000); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: result of comparison of constant 5000000000 with expression of type 'int' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:52: warning: result of comparison of constant 5000000000 with expression of type 'int' is always true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:77: warning: result of comparison of constant 5000000000 with expression of type 'int' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:110: warning: result of comparison of constant 5000000000 with expression of type 'int' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:126: warning: result of comparison of constant 2147483648 with expression of type 'int' is always true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:150: warning: result of comparison of constant 5000000000 with expression of type 'unsigned int' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:175: warning: result of comparison of constant -1 with expression of type 'unsigned int' is always true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:193: warning: result of comparison of constant 5000000000 with expression of type 'volatile int' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:219: warning: result of comparison of constant 5000000000 with expression of type 'int' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:244: warning: result of comparison of constant -5000000000 with expression of type 'int' is always false{{$}}
void a05(void) { (void)(l == (__int128)1 << 64); (void)(l < ((__int128)1 << 100)); (void)(ul == (__int128)-1); (void)(ul != ((unsigned __int128)1 << 127)); (void)(i > (__int128)-1 << 90); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: result of comparison of constant 18446744073709551616 with expression of type 'long' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:59: warning: result of comparison of constant 1267650600228229401496703205376 with expression of type 'long' is always true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:94: warning: result of comparison of constant -1 with expression of type 'unsigned long' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:122: warning: result of comparison of constant 170141183460469231731687303715884105728 with expression of type 'unsigned long' is always true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:181: warning: shifting a negative signed value is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:166: warning: result of comparison of constant -1237940039285380274899124224 with expression of type 'int' is always true{{$}}
void a06(void) { (void)(e == 5000000000); (void)(en == 5000000000); (void)(e == -1L); (void)(ae == 5000000000); (void)(e == (enum E)5000000000 + 5000000000); (void)(uc == B0); (void)(b == EC); (void)(uc == (enum BIG)300); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: result of comparison of constant 5000000000 with expression of type 'enum E' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: warning: result of comparison of constant 5000000000 with expression of type 'enum N' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:78: warning: result of comparison of constant -1 with expression of type 'enum E' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:97: warning: result of comparison of constant 5000000000 with expression of type 'enum E' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:122: warning: result of comparison of constant 5705032704 with expression of type 'enum E' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:169: warning: result of comparison of constant 'B0' (300) with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:186: warning: result of comparison of constant 'EC' (5) with expression of type '_Bool' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:204: warning: result of comparison of constant 300 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
void a07(void) { (void)(sc == 299 + 1); (void)(uc++ == 300); (void)((uc = i) == 300); (void)((uc += 1) == 300); (void)(uc == sizeof(int[100])); (void)(uc == NEVER); (void)(uc == (i, 300)); (void)(uc == __builtin_constant_p(i) - 1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: warning: result of comparison of constant 300 with expression of type 'signed char' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: warning: result of comparison of constant 300 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:78: warning: result of comparison of constant 300 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:104: warning: result of comparison of constant 300 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:123: warning: result of comparison of constant 400 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:155: warning: result of comparison of constant 300 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:180: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:200: warning: result of comparison of constant -1 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
void a08(void) { (void)EQ(uc, 300); (void)FITS(i); (void)FITS(uc); (void)FITS(l); (void)SMALL(uc); (void)ID((uc == 300)); (void)(ID(uc) == ID(300)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: result of comparison of constant 300 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:58: warning: result of comparison of constant 4294967295 with expression of type 'u8' (aka 'unsigned char') is always true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:89: warning: result of comparison of constant 256 with expression of type 'u8' (aka 'unsigned char') is always true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:113: warning: result of comparison of constant 300 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:137: warning: result of comparison of constant 300 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}

// Truth values: `_Bool`, and what is 0 or 1 of another type.
void b01(void) { (void)(b == 2); (void)(b == -1); (void)(b < 2); (void)(b != 5000000000); (void)(b > 1); (void)(b < 0); (void)(b >= 0); (void)(b <= 1); (void)(1 < b); (void)(0 <= b); (void)(*bp == 2); (void)(b > 1u); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: result of comparison of constant 2 with expression of type '_Bool' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: warning: result of comparison of constant -1 with expression of type '_Bool' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:60: warning: result of comparison of constant 2 with expression of type '_Bool' is always true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:75: warning: result of comparison of constant 5000000000 with expression of type '_Bool' is always true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:100: warning: result of comparison of constant 1 with expression of type '_Bool' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:115: warning: result of comparison of constant 0 with expression of type '_Bool' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:130: warning: result of comparison of constant 0 with expression of type '_Bool' is always true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:146: warning: result of comparison of constant 1 with expression of type '_Bool' is always true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:162: warning: result of comparison of constant 1 with expression of type '_Bool' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:177: warning: result of comparison of constant 0 with expression of type '_Bool' is always true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:195: warning: result of comparison of constant 2 with expression of type '_Bool' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:211: warning: result of comparison of constant 1 with expression of type '_Bool' is always false{{$}}
void b02(void) { (void)(s.bb == 2); (void)(s.bb > 1); (void)((_Bool)i == 2); (void)((_Bool)i < 0); (void)(ab == 2); (void)(ab > 1); (void)(ab < 0); (void)((b = i) == 2); (void)((int)b == 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: result of comparison of constant 2 with expression of type '_Bool' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: warning: result of comparison of constant 1 with expression of type '_Bool' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:71: warning: result of comparison of constant 2 with expression of type '_Bool' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:94: warning: result of comparison of constant 0 with expression of type '_Bool' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:110: warning: result of comparison of constant 2 with expression of type '_Bool' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:164: warning: result of comparison of constant 2 with expression of type '_Bool' is always false{{$}}
void b03(void) { (void)((i < j) == 5); (void)((i && j) == 2); (void)((i < j) > 1); (void)((i < j) < 0); (void)((i == j) >= 0); (void)(!(i) == 2); (void)(i < j < 3); (void)((d < 1) == 2); (void)((p == 0) == -1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:135: warning: logical not is only applied to the left hand side of this comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:135: note: add parentheses after the '!' to evaluate the comparison first{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:135: note: add parentheses around left hand side expression to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:33: warning: result of comparison of constant 5 with boolean expression is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:56: warning: result of comparison of constant 2 with boolean expression is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:78: warning: result of comparison of constant 1 with boolean expression is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:99: warning: result of comparison of constant 0 with boolean expression is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:121: warning: result of comparison of constant 0 with boolean expression is always true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:140: warning: result of comparison of constant 2 with boolean expression is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:160: warning: result of comparison of constant 3 with boolean expression is always true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:181: warning: result of comparison of constant 2 with boolean expression is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:204: warning: result of comparison of constant -1 with boolean expression is always false{{$}}
void b04(void) { (void)((b & b) == 2); (void)((b | (i < j)) == 2); (void)((i, b) == 2); (void)((i ? b : i < j) == 2); (void)(+b == 2); (void)((i = i < j) == 2); (void)((i ? b : 2) == 3); (void)((i ?: b) == 2); (void)(-b == 2); (void)((b ?: b) == 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: warning: result of comparison of constant 2 with boolean expression is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:61: warning: result of comparison of constant 2 with boolean expression is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:76: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:82: warning: result of comparison of constant 2 with expression of type '_Bool' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:112: warning: result of comparison of constant 2 with boolean expression is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:129: warning: result of comparison of constant 2 with boolean expression is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:155: warning: result of comparison of constant 2 with boolean expression is always false{{$}}
void b05(void) { (void)(b >= false); (void)(b > true); (void)(b > YES); (void)(b >= FALSE); (void)(b >= ID(0)); (void)(b >= ID(false)); (void)(b >= ID2(false)); (void)(b >= ID2(0)); (void)(b < WRAP(false)); (void)(b < WRAPF(0)); (void)(b >= NOT_FALSE); (void)(b >= B2); (void)(b > B1); (void)(b == B0); (void)(b > (true)); (void)(b > true + 0); (void)(b == NEVER); (void)(b < NO); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: result of comparison of constant 0 with expression of type '_Bool' is always true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: warning: result of comparison of constant 1 with expression of type '_Bool' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:65: warning: result of comparison of constant 1 with expression of type '_Bool' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:122: warning: result of comparison of constant 0 with expression of type '_Bool' is always true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:146: warning: result of comparison of constant 0 with expression of type '_Bool' is always true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:217: warning: result of comparison of constant 0 with expression of type '_Bool' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:296: warning: result of comparison of constant 'B0' (300) with expression of type '_Bool' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:313: warning: result of comparison of constant 1 with expression of type '_Bool' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:333: warning: result of comparison of constant 1 with expression of type '_Bool' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:355: warning: result of comparison of constant 300 with expression of type '_Bool' is always false{{$}}

// What a type has, or has alone on one side; a bit-field; the range of an expression.
void c01(void) { (void)(sc > 127); (void)(sc >= -128); (void)(uc > 255); (void)(uc >= 0); (void)(uc < 0); (void)(us > 65535); (void)(us <= 65535); (void)(uc == 255); (void)(sc == -128); }
void c02(void) { (void)(u < 0); (void)(u >= 0); (void)(0 > u); (void)(u == -1); (void)(i > 2147483647); (void)(l > 9223372036854775807); (void)(ul < 0); (void)(ul == -1); (void)(u <= 0xffffffff); (void)(i < 0u); (void)(i == 0xffffffff); (void)(i == 3000000000u); }
void c03(void) { (void)(b == 1); (void)(b == 0); (void)(b != 0); (void)(b < 1); (void)(b > 0); (void)(i < j < 1); (void)((i < j) == 0); }
void c04(void) { (void)((i & 1) == 2); (void)((i & 3) == 8); (void)((i & 0xff) > 255); (void)((i % 4) == 5); (void)((u % 4) > 4); (void)((u >> 28) > 16); (void)((uc >> 4) > 15); (void)((uc + uc) > 600); (void)(-uc == 300); (void)(~uc == 5); (void)((i ? uc : uc) == 300); }
void c05(void) { (void)(s.bf == 8); (void)(s.bf > 7); (void)(s.bf >= 0); (void)(s.bf < 0); (void)(s.sbf == 4); (void)(s.sbf > 3); (void)(s.one == 2); (void)(s.one > 1); (void)(s.lb == 1L << 50); (void)(s.bf == -1); (void)(s.bf > -1); }
void c06(void) { (void)(e == 7); (void)(e == -1); (void)(e < 0); (void)(e >= 0); (void)(en < 0); (void)(e == EA); (void)(e == (enum E)700); (void)(EA == 5); (void)(i == EC); (void)(uc == EC); (void)(e < EA); (void)(e == (enum E)5000000000); (void)((e = i < j) == (enum E)5); }
void c07(void) { (void)(sizeof(int) < 0); (void)(sizeof i == -1); (void)(300 == 300); (void)(i1 == 5); (void)((long)i == 5000000000); (void)(d < 0); (void)(uc == 300.0); (void)(uc != uc + 300); (void)(f0() == 300); (void)(p == (int *)300); (void)(zi == 5); }
// A value outside of the range of the type for Clang's way to measure it.
void c08(void) { (void)((1 << i) == 3000000000); (void)((us * us) == 3000000000); (void)((i ? 1 << j : i) == 3000000000); (void)((sc &= uc) == 200); (void)((i = 1 << j) == 3000000000); (void)((1 << i | j) == 3000000000); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:206: warning: result of comparison of constant 3000000000 with expression of type 'int' is always false{{$}}
void c09(void) { (void)((1 << i) == -5000000000); (void)(((1 << i) >> 4) == 3000000000); (void)((sc &= uc) == 300); (void)(((sc &= uc) >> 1) == 5000000000); (void)((i ? 1 << j : 5) == 5000000000); (void)((1 << i | 1) == 5000000000); (void)((us * us / 4) == 3000000000); (void)((0 ? 1 << j : i) == 3000000000); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: result of comparison of constant -5000000000 with expression of type 'int' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:74: warning: result of comparison of constant 3000000000 with expression of type 'int' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:108: warning: result of comparison of constant 300 with expression of type 'signed char' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:142: warning: result of comparison of constant 5000000000 with expression of type 'int' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:182: warning: result of comparison of constant 5000000000 with expression of type 'int' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:218: warning: result of comparison of constant 5000000000 with expression of type 'int' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:255: warning: result of comparison of constant 3000000000 with expression of type 'int' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:295: warning: result of comparison of constant 3000000000 with expression of type 'int' is always false{{$}}

// In an operand that is not evaluated and in constant expressions; where control does not come.
int g01[sizeof(uc == 300)], g02[(u8)1 == 300 ? 1 : 2]; _Static_assert((u8)1 != 300, ""); static int g03 = (u8)1 == 300, g04 = sizeof(int) == 5000000000;
void d01(int k) { (void)sizeof(uc == 300); int x[(u8)1 < 300]; (void)x; switch (i) { case (u8)1 == 300: ; } (void)_Generic(uc == 300, int: 1); (void)_Alignof(int[sizeof(uc == 300)]); }
void d02(int k) { (void)sizeof(int[uc == 300]); int v[uc < 300]; (void)sizeof(v[0]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: warning: result of comparison of constant 300 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
void d03(void) { if (0) (void)(uc == 300); if (0 && uc == 301) ; (void)(1 || uc == 302); return; (void)(uc == 303); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:64: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:64: note: put the semicolon on a separate line to silence this warning{{$}}
void d04(void) { if (uc == 300) ; while (uc != 300) { } for (; uc < 300; ) { } do ; while (uc == 300); switch (uc == 300) { default: ; } (void)(uc == 300 ? 1 : 2); int x = uc == 300; static int y = sizeof(uc == 300); (void)x, (void)y; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:104: warning: switch condition has boolean value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:25: warning: result of comparison of constant 300 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:45: warning: result of comparison of constant 300 with expression of type 'u8' (aka 'unsigned char') is always true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:67: warning: result of comparison of constant 300 with expression of type 'u8' (aka 'unsigned char') is always true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:95: warning: result of comparison of constant 300 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:115: warning: result of comparison of constant 300 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:148: warning: result of comparison of constant 300 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:176: warning: result of comparison of constant 300 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
void d05(void) { (void)(uc == 300 && uc == 301); (void)(uc == 300 || uc == 301); (void)(uc == uc == 300); (void)((uc == 300) == (uc == 301)); (void)(EQ(EQ(uc, 300), 2)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:92: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: warning: result of comparison of constant 301 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:28: warning: result of comparison of constant 300 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:73: warning: result of comparison of constant 301 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:60: warning: result of comparison of constant 300 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:98: warning: result of comparison of constant 300 with boolean expression is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:118: warning: result of comparison of constant 300 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:133: warning: result of comparison of constant 301 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:150: warning: result of comparison of constant 2 with boolean expression is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:153: warning: result of comparison of constant 300 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}

// Among the other warnings of a comparison and of its operands.
void e01(void) { (void)(!uc == 300); (void)(!i == 1); (void)(i << 40 == 5000000000); (void)((sc = 300) == 300); (void)((i, uc) == 300); (void)(300 == (sc = 200)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: logical not is only applied to the left hand side of this comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: note: add parentheses after the '!' to evaluate the comparison first{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:25: note: add parentheses around left hand side expression to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:45: warning: logical not is only applied to the left hand side of this comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:45: note: add parentheses after the '!' to evaluate the comparison first{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:45: note: add parentheses around left hand side expression to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:29: warning: result of comparison of constant 300 with boolean expression is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:64: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:70: warning: result of comparison of constant 5000000000 with expression of type 'int' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:104: warning: result of comparison of constant 300 with expression of type 'signed char' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:99: warning: implicit conversion from 'int' to 'signed char' changes value from 300 to 44{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:121: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:128: warning: result of comparison of constant 300 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:148: warning: result of comparison of constant 300 with expression of type 'signed char' is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:157: warning: implicit conversion from 'int' to 'signed char' changes value from 200 to -56{{$}}
void e02(void) { uc == 300; (void)(uc == 300 & 1); (void)((uc == 300) + (sc = 300)); (void)((sc = 300) + (uc == 300)); (void)f1(uc == 300); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: warning: equality comparison result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:46: warning: & has lower precedence than ==; == will be evaluated first{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:46: note: place parentheses around the '==' expression to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:46: note: place parentheses around the & expression to evaluate it first{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:21: warning: result of comparison of constant 300 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:39: warning: result of comparison of constant 300 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:79: warning: implicit conversion from 'int' to 'signed char' changes value from 300 to 44{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:63: warning: result of comparison of constant 300 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:110: warning: result of comparison of constant 300 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:99: warning: implicit conversion from 'int' to 'signed char' changes value from 300 to 44{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:132: warning: result of comparison of constant 300 with expression of type 'u8' (aka 'unsigned char') is always false{{$}}
int e03 = 1 == 1 == 5, e04[2] = { [0] = sizeof(int) == 4 == 7, 1 == 2 == 7 };
// CHECK-NEXT: {{^}}END{{$}}
