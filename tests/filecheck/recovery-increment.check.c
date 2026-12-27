// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -w -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// `++` or `--` before what no expression starts with: the error is at the operator, the first one
// of several, which then is the token that what skips the rest skips first, whatever it is.
// clang-format off
struct S { int a; } s;
int i, arr[3], *p;
int f1(int);
void fv(void);
typedef int T;
int x01 = ++;
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:11: error: expected expression{{$}}
int x02 = ++ --;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: expected expression{{$}}
int x03 = -++;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: expected expression{{$}}
int x04 = ++ -;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: expected expression{{$}}
int x05 = ++ const int;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: expected expression{{$}}
int x06 = ++ struct S;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: expected expression{{$}}
int x07 = ++ int;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: expected expression{{$}}
int x08 = ++ _Bool;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: expected expression{{$}}
int x09 = ++ T;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: unexpected type name 'T': expected expression{{$}}
int x10 = (++);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: expected expression{{$}}
int x11 = (int)++;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: expected expression{{$}}
int x12 = ++(int);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: expected expression{{$}}
int x13 = ++();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: expected expression{{$}}
int x14 = sizeof ++;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: expected expression{{$}}
int x15 = i = ++;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: expected expression{{$}}
int x16 = i ? ++ : 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: error: expected ':'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:13: note: to match this '?'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:15: error: expected expression{{$}}
int x17 = i ? 1 : ++;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected expression{{$}}
int x18 = f1(++);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: expected expression{{$}}
int x19 = f1(++, nope);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: error: use of undeclared identifier 'nope'{{$}}
int x20 = arr[++];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: error: expected ']'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:14: note: to match this '['{{$}}
int x21 = (int[2]){++, nope};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expected expression{{$}}
int y01[++];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:9: error: expected expression{{$}}
int y02[] = {++, nope};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: expected expression{{$}}
int y03[] = {++ }; int y04 = nope;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: use of undeclared identifier 'nope'{{$}}
int y05 = (++ }; int y06 = nope;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: error: use of undeclared identifier 'nope'{{$}}
struct A { int b : ++; int c : nope; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: error: use of undeclared identifier 'nope'{{$}}
enum E { EA = ++, EB = nope };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: use of undeclared identifier 'nope'{{$}}
_Static_assert(++, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: expected expression{{$}}
_Static_assert(1, ++);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected string literal for diagnostic message in static_assert{{$}}
int y07 __attribute__((aligned(++)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: expected expression{{$}}
_Alignas(++) int y08;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: expected expression{{$}}
int y10 = _Generic(++, int: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expected expression{{$}}
int y11 = _Generic(1, int: ++);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: expected expression{{$}}
// In bodies.
void a01(void) { ++; nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: error: use of undeclared identifier 'nope'{{$}}
void a02(void) { ++ ) nope; nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: use of undeclared identifier 'nope'{{$}}
void a03(void) { ++ } nope; nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:35: error: extraneous closing brace ('}'){{$}}
void a04(void) { if (++) nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expected expression{{$}}
void a05(void) { if (++ nope; nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: to match this '('{{$}}
void a06(void) { if (++ } nope; } i = nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:33: error: extraneous closing brace ('}'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:35: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:39: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:45: error: extraneous closing brace ('}'){{$}}
void a07(void) { { if (i) { while (++ } nope; } i.x; } i = nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:50: error: member reference base type 'int' is not a structure or union{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:56: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:56: error: redefinition of 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:35: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:66: error: extraneous closing brace ('}'){{$}}
void a08(void) { while (++ } nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:36: error: extraneous closing brace ('}'){{$}}
void a09(void) { do ; while (++ } nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:32: error: expected ';' after do/while statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:35: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:41: error: extraneous closing brace ('}'){{$}}
void a10(void) { do ++ while (i); nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: expected expression{{$}}
void a11(void) { for (++; ++; ++) nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:31: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:31: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:22: note: to match this '('{{$}}
void a12(void) { return ++; nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected expression{{$}}
void a13(void) { ++ break; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: expected expression{{$}}
void a14(void) { i = 1 + ++ { nope; } nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expected expression{{$}}
// CHECK-NEXT: {{^}}END{{$}}
