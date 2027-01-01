// RUN: { echo BEGIN; %subc --target=x86_64-linux-gnu -fsyntax-only %s 2>&1 && echo END; } | grep -E '^(BEGIN|END)|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { echo BEGIN; %subc --target=arm64-apple-macos -fsyntax-only %s 2>&1 && echo END; } | grep -E '^(BEGIN|END)|^[^ ]+: (error|warning|note): ' | %filecheck %s

// What depends on the size of an array whose bound is a constant for Clang and not computed by
// subc, but for the values of `sizeof` themselves: addresses, builtins, null pointer constants,
// operands that run, annotations. Each is followed by the same of an array of variable length, or
// of a value of the run, which keeps its warnings. The diagnostics are Clang 18's.
// clang-format off
// CHECK: BEGIN
unsigned long strlen(const char *); void sink(int, ...); int gi; int *gp;
void last(int, ...) __attribute__((sentinel)); void fn(void);
#define LEN (strlen("abc") + 1)

// Addresses in such arrays and the differences between them.
int a01(void) { char b[LEN]; if (&b[1] - &b[0]) return 1; }
int a02(int n) { char b[n]; if (&b[1] - &b[0]) return 1; }
int a03(void) { char b[LEN]; if (&b[4] == (char *)(&b + 1)) return 1; }
int a04(int n) { char b[n]; if (&b[4] == (char *)(&b + 1)) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:70: warning: non-void function does not return a value in all control paths{{$}}
int a05(void) { char b[2][LEN]; if (b[1] - b[0] == 4) return 1; }
int a06(int n) { char b[2][n]; if (b[1] - b[0] == 4) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:64: warning: non-void function does not return a value in all control paths{{$}}
int a07(void) { if ((char (*)[LEN])0 + 1) return 1; }
int a08(int n) { if ((char (*)[n])0 + 1) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:52: warning: non-void function does not return a value in all control paths{{$}}
// Clang has the warning of a10 for a09 too: what is one past the end of `b` may be `c`.
int a09(void) { char b[LEN], c[4]; if (b + 4 == c) return 1; }
int a10(int n) { char b[n], c[4]; if (b + 4 == c) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:61: warning: non-void function does not return a value in all control paths{{$}}
int a11(void) { char b[LEN]; if (b + 1 > b) return 1; }
int a12(int n) { char b[n]; if (b + 1 > b) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:54: warning: non-void function does not return a value in all control paths{{$}}
// Two objects do not start at the same place: Clang has `non-void function does not return a value`
// for a13. Which one is first in memory it does not know.
int a13(void) { char b[LEN], c[4]; if ((void *)b == c) return 1; }
int a14(int n) { char b[n], c[4]; if ((void *)b == c) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:65: warning: non-void function does not return a value in all control paths{{$}}
int a15(void) { char b[LEN]; static char c[4]; if (c != (void *)b) return 1; else gi = 1; }
int a16(void) { char b[LEN]; if ((void *)&b == b) return 1; }
int a17(void) { char b[LEN], c[4]; if ((void *)b < (void *)c) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:73: warning: non-void function does not return a value in all control paths{{$}}

// The builtin functions that are given such addresses, or such sizes.
int b01(void) { char b[LEN]; if (__builtin_object_size(b, 0) == 4) return 1; }
int b02(int n) { char b[n]; if (__builtin_object_size(b, 0) == 4) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:77: warning: non-void function does not return a value in all control paths{{$}}
int b03(void) { char b[LEN]; if (__builtin_constant_p(sizeof b)) return 1; }
int b04(int n) { char b[n]; if (__builtin_constant_p(sizeof b)) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:75: warning: non-void function does not return a value in all control paths{{$}}
// Clang has the warning of b06 for b05 too: it knows no such alignment of `b`.
int b05(void) { char b[LEN]; if (__builtin_is_aligned(b, 32)) return 1; }
int b06(int n) { char b[n]; if (__builtin_is_aligned(b, 32)) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:72: warning: non-void function does not return a value in all control paths{{$}}

// An integer that may be a null pointer constant.
void p01(void) { char b[LEN]; if (gp == sizeof b - 4) gi = 1; }
void p02(int n) { char b[n]; if (gp == sizeof b - 4) gi = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: warning: comparison between pointer and integer ('int *' and 'unsigned long'){{$}}
void p03(void) { if (gp == strlen("abc") - 3) gi = 1; }
void p04(const char *s) { if (gp == strlen(s) - 3) gi = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: comparison between pointer and integer ('int *' and 'unsigned long'){{$}}
void p05(void) { if (gp < strlen("abc") - 3) gi = 1; }
int *p06(int n) { return n ? gp : strlen("abc") - 3; }
int *p07(int n, const char *s) { return n ? gp : strlen(s) - 3; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: warning: pointer/integer type mismatch in conditional expression ('int *' and 'unsigned long'){{$}}
void p08(void) { last(1, (void *)(strlen("abc") - 3)); }
void p09(const char *s) { last(1, (void *)(strlen(s) - 3)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-58]]:6: note: function has been explicitly marked sentinel here{{$}}
void p10(void) { if ("a" == (void *)(strlen("abc") - 3)) gi = 1; }
void p11(const char *s) { if ("a" == (void *)(strlen(s) - 3)) gi = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: warning: result of comparison against a string literal is unspecified (use an explicit string comparison function instead){{$}}
// Clang has its warning about `||` with a constant operand here.
int p12(void) { if ((1 || strlen("abc")) > 4) return 1; else return 2; }

// What `__builtin_constant_p` of such a constant is.
int p13(void) { return (gi || gp) < __builtin_constant_p(strlen("abc")); }
int p14(const char *s) { return (gi || gp) < __builtin_constant_p(strlen(s)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: warning: result of comparison of constant 0 with boolean expression is always false{{$}}
// A factor that is zero. Clang has `non-void function does not return a value` for p15.
int p15(void) { if (gi * ((strlen("abc") || 16) == 0)) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: warning: use of logical '||' with constant operand{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: note: use '|' for a bitwise operation{{$}}
int p16(const char *s) { if (gi * ((strlen(s) || gi) == 0)) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:71: warning: non-void function does not return a value in all control paths{{$}}

// A quotient of sizes.
// Clang has the warning of q03 for q01 too, and none for q02.
int q01(void) { int k[LEN]; return sizeof k / sizeof(short); }
int q02(void) { int k[5]; return sizeof k / sizeof(char[LEN]); }
int q03(int n) { int k[n]; return sizeof k / sizeof(short); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: warning: expression does not compute the number of elements in this array; element type is 'int', not 'short'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: array 'k' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:44: note: place parentheses around the 'sizeof(short)' expression to silence this warning{{$}}
int q04(int n) { int k[5]; return sizeof k / sizeof(char[n]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: warning: expression does not compute the number of elements in this array; element type is 'int', not 'char[n]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: array 'k' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:44: note: place parentheses around the 'sizeof(char[n])' expression to silence this warning{{$}}

// The operand of `sizeof` or `typeof` runs if its type is of variable length alone.
int o01(void) { char b[LEN]; return sizeof(*(gi << 40, &b)); }
int o02(int n) { char b[n]; return sizeof(*(gi << 40, &b)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: warning: left operand of comma operator has no effect{{$}}
void o03(void) { char b[LEN]; __typeof__(*(gi << 40, &b)) k; sink(1, k); }
void o04(int n) { char b[n]; __typeof__(*(gi << 40, &b)) k; sink(1, k); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: warning: left operand of comma operator has no effect{{$}}
int o05(void) { return sizeof(int[strlen("abc") + sizeof(gi << 40)]); }
enum { E0, E1 __attribute__((deprecated)) };
int o06(void) { return sizeof(int[E1 & strlen("abc")]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: warning: 'E1' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:30: note: 'E1' has been explicitly marked deprecated here{{$}}
int o07(int n) { return sizeof(int[E1 & n]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: warning: 'E1' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:30: note: 'E1' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:36: warning: 'E1' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:30: note: 'E1' has been explicitly marked deprecated here{{$}}
// The bound of an array in one of variable length, which is built again with that.
int o08(int n) { return sizeof(int[n][strlen("abc") + _Generic(gi << 40, int: 1)]); }
int o09(int n) { return sizeof(int[n][gi + _Generic(gi << 40, int: 1)]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:56: warning: shift count >= width of type{{$}}
int o10(int n) { return sizeof(int[n][strlen("abc") + E1]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:55: warning: 'E1' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:30: note: 'E1' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:55: warning: 'E1' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-17]]:30: note: 'E1' has been explicitly marked deprecated here{{$}}

// An object is at no null pointer and at no number, whatever its size.
int n01(void) { char b[LEN]; if (b == 0) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: comparison of array 'b' equal to a null pointer is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:52: warning: non-void function does not return a value{{$}}
int n02(void) { char b[LEN]; if (b != 0) return 1; else gi = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: comparison of array 'b' not equal to a null pointer is always true{{$}}
int n03(void) { char b[LEN]; if (b != 0) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: comparison of array 'b' not equal to a null pointer is always true{{$}}
int n04(void) { char b[LEN]; if (&b == 0) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: warning: comparison of address of 'b' equal to a null pointer is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: warning: non-void function does not return a value{{$}}
int n05(void) { char b[LEN]; if (&b != 0) return 1; else gi = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: warning: comparison of address of 'b' not equal to a null pointer is always true{{$}}
int n06(void) { char b[LEN]; if (&b[0] == 0) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:56: warning: non-void function does not return a value{{$}}
int n07(void) { char b[LEN]; if (&b[0] != 0) return 1; }
int n08(void) { char b[LEN]; if (b == (char *)0) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:60: warning: non-void function does not return a value{{$}}
int n09(void) { char b[LEN]; if ((void *)0 == b) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: warning: comparison of array 'b' equal to a null pointer is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:60: warning: non-void function does not return a value{{$}}
int n10(void) { char b[LEN]; if (b == (char *)8) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:60: warning: non-void function does not return a value in all control paths{{$}}
int n11(void) { char b[LEN]; if (!b) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: warning: address of array 'b' will always evaluate to 'true'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: warning: non-void function does not return a value{{$}}
int n12(void) { char b[LEN]; if (b && 1) return 1; else gi = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: address of array 'b' will always evaluate to 'true'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:65: warning: non-void function does not return a value in all control paths{{$}}
// Which of the two comes first is not known.
int n13(void) { char b[LEN]; if (b < (char *)0) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:59: warning: non-void function does not return a value in all control paths{{$}}
int n14(void) { char b[LEN]; if ((char *)0 < b) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:59: warning: non-void function does not return a value in all control paths{{$}}
void n15(void) { char b[LEN]; if (b == 0) ; else gi << 40; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: warning: comparison of array 'b' equal to a null pointer is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:53: warning: expression result unused{{$}}
// Clang has `non-void function does not return a value` for n16 to n19 too, and `array index 9 is
// past the end of the array` for n17: whether there is such an element is not known.
int n16(void) { char b[LEN]; if (&b[1] == 0) return 1; }
int n17(void) { char b[LEN]; if (&b[9] == 0) return 1; }
int n18(void) { char b[LEN]; if (b + 4 == 0) return 1; }
int n19(void) { char b[2][LEN]; if (b[0] == 0) return 1; }
// Of two such objects, only what does not go by their sizes is said: Clang has the warning of n16 for
// n20 too.
int n20(void) { char b[LEN], c[LEN]; if ((void *)b == c) return 1; }
int n21(void) { char b[LEN], c[LEN]; if ((void *)&b != &c) return 1; }
// CHECK-NEXT: END
