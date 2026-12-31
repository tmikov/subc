// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A constant expression that reads a compound literal of a function evaluates its whole initializer:
// the error is where that fails, with the note of the problem found there.

extern int i, n, arr[4];
extern const int ca[2];
int f1(char);
struct P { int x; int y; };
struct B { int m : 3; int k; };
struct T { struct B b; int z; };
extern const struct B cb;

void r1(void) { (void)__builtin_choose_expr((const int){1 / 0}, 1, 2); }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:45: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:59: note: division by zero{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:59: warning: division by zero is undefined{{$}}
void r2(void) { (void)__builtin_choose_expr((const int){1 + i}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:61: error: '__builtin_choose_expr' requires a constant expression{{$}}
void r3(void) { (void)__builtin_choose_expr((const int){i + 1}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:57: error: '__builtin_choose_expr' requires a constant expression{{$}}
void r4(void) { (void)__builtin_choose_expr((const int){-n}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: error: '__builtin_choose_expr' requires a constant expression{{$}}
void r5(void) { (void)__builtin_choose_expr((const int){(int)n}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:62: error: '__builtin_choose_expr' requires a constant expression{{$}}
void r6(void) { (void)__builtin_choose_expr((const int){(i, 3)}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:58: warning: left operand of comma operator has no effect{{$}}
void r7(void) { (void)__builtin_choose_expr((const int){(3, i)}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:61: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:58: warning: left operand of comma operator has no effect{{$}}
void r8(void) { (void)__builtin_choose_expr((const int){f1(3)}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:57: error: '__builtin_choose_expr' requires a constant expression{{$}}
void r9(void) { (void)__builtin_choose_expr((const int){i ? 1 : 2}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:57: error: '__builtin_choose_expr' requires a constant expression{{$}}
void r10(void) { (void)__builtin_choose_expr((const int){1 ? i : 2}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:62: error: '__builtin_choose_expr' requires a constant expression{{$}}
void r11(void) { (void)__builtin_choose_expr((const int){2147483647 + 1}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:69: note: value 2147483648 is outside the range of representable values of type 'int'{{$}}
void r12(void) { (void)__builtin_choose_expr((const struct P){1, 2 + n}.y, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:70: error: '__builtin_choose_expr' requires a constant expression{{$}}
void r13(void) { (void)__builtin_choose_expr((const struct P){1 + n, 2}.y, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:67: error: '__builtin_choose_expr' requires a constant expression{{$}}
void r14(void) { (void)__builtin_choose_expr((const int[]){1, 1 / 0}[1], 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:65: note: division by zero{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:65: warning: division by zero is undefined{{$}}
void r15(void) { (void)__builtin_choose_expr((const int[]){1, 1 / 0}[0], 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:65: note: division by zero{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:65: warning: division by zero is undefined{{$}}
void r16(void) { (void)__builtin_choose_expr((const int){(const int){1 / 0}}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:72: note: division by zero{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:72: warning: division by zero is undefined{{$}}
void r17(void) { (void)__builtin_choose_expr((const int){1 << 40}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:60: note: shift count 40 >= width of type 'int' (32 bits){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:60: warning: shift count >= width of type{{$}}
void r18(void) { (void)__builtin_choose_expr((const int){n = 3}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:60: error: '__builtin_choose_expr' requires a constant expression{{$}}
void r19(void) { (void)__builtin_choose_expr((const int){sizeof(int[n])}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: error: '__builtin_choose_expr' requires a constant expression{{$}}
void r20(void) { (void)__builtin_choose_expr(1 + (const int){1 / 0}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:64: note: division by zero{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:64: warning: division by zero is undefined{{$}}
void r21(void) { (void)__builtin_choose_expr((int){1 / 0}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: note: division by zero{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:54: warning: division by zero is undefined{{$}}
void r22(void) { (void)__builtin_choose_expr((const int){(i)}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: error: '__builtin_choose_expr' requires a constant expression{{$}}
void r23(void) { (void)__builtin_choose_expr((const int){*&i}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: error: '__builtin_choose_expr' requires a constant expression{{$}}
void r24(void) { (void)__builtin_choose_expr((const int){!i}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:59: error: '__builtin_choose_expr' requires a constant expression{{$}}
void r25(void) { (void)__builtin_choose_expr((const int){1.5 / 0}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:62: note: division by zero{{$}}
void r26(void) { (void)__builtin_choose_expr((const int){(1 / 0, 2)}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:61: note: division by zero{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:61: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:61: warning: left operand of comma operator has no effect{{$}}
void r27(void) { (void)__builtin_choose_expr((const int){0 && i}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
void r28(void) { (void)__builtin_choose_expr((const int){1 && i}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:63: error: '__builtin_choose_expr' requires a constant expression{{$}}
void r29(void) { (void)__builtin_choose_expr((const int){5 % 0 + i}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:60: note: division by zero{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:60: warning: remainder by zero is undefined{{$}}
void r30(void) { (void)__builtin_choose_expr((const int){i + 5 % 0}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:64: warning: remainder by zero is undefined{{$}}
void r31(void) { (void)sizeof(enum { E1 = (const int){1 / 0} }); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:54: error: initializer element is not a compile-time constant{{$}}
void r32(void) { (void)sizeof(struct { int m : (const int){1 / 0}; }); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:59: error: initializer element is not a compile-time constant{{$}}
void r33(void) { (void)sizeof(struct { _Static_assert((const int){1 << 33}, ""); int a; }); }
void r34(void) { (void)__builtin_choose_expr((const int[2]){1 / 0, 2}[1], 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:63: note: division by zero{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:63: warning: division by zero is undefined{{$}}
void r35(void) { (void)__builtin_choose_expr((const int[2]){1 / 0, i}[1], 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:63: note: division by zero{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:63: warning: division by zero is undefined{{$}}
void r36(void) { (void)__builtin_choose_expr((const int[2]){2147483647 + 1, i}[1], 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:77: error: '__builtin_choose_expr' requires a constant expression{{$}}
void r37(void) { (void)__builtin_choose_expr((const int[2]){2147483647 + 1, 1 / 0}[1], 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:79: note: division by zero{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:79: warning: division by zero is undefined{{$}}
void r38(void) { (void)__builtin_choose_expr((const struct B){1 / 0, 2}.k, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:65: note: division by zero{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:65: warning: division by zero is undefined{{$}}
void r39(void) { (void)__builtin_choose_expr((const struct B){(long)&i, 2}.k, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:63: note: this conversion is not allowed in a constant expression{{$}}
void r40(void) { (void)__builtin_choose_expr((const struct T){cb, i}.b.k, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:63: note: initializer of 'cb' is unknown{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-115]]:23: note: declared here{{$}}
void r41(void) { (void)__builtin_choose_expr((const struct T){.b = cb, .b.k = 1 / 0}.b.k, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:74: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:68: note: previous initialization is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:68: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:81: warning: division by zero is undefined{{$}}
void r42(void) { (void)__builtin_choose_expr((const struct T){1 / 0, .b = {1, 2}}.b.k, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:75: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:63: note: previous initialization is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:65: warning: division by zero is undefined{{$}}
void r43(void) { arr[(const int){1 / 0}]; arr[(const int){2147483647 + 8}]; arr[(const int){9}]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:70: warning: overflow in expression; result is -2147483641 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:40: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:74: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:43: warning: array index -2147483641 is before the beginning of the array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-138]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:95: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:77: warning: array index 9 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-141]]:1: note: array 'arr' declared here{{$}}
void r44(void) { i = 1 / (const int){0}; i = 1 / (const int){0 * i}; i = i << (const int){1 << 33}; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:93: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:76: warning: shift count is negative{{$}}
void r45(void) { (void)__builtin_choose_expr((const int){1 / 0} + 2 / 0, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:60: note: division by zero{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:60: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:69: warning: division by zero is undefined{{$}}
void r46(void) { (void)__builtin_choose_expr(3 / 0 + (const int){1 / 0}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: note: division by zero{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:48: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:68: warning: division by zero is undefined{{$}}
void r47(void) { (void)__builtin_choose_expr((2147483647 + 1) + (const int){1 / 0}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:79: note: division by zero{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:79: warning: division by zero is undefined{{$}}
void r48(void) { (void)__builtin_choose_expr((const int){2147483647 + 1} + (1 << 33), 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:69: note: value 2147483648 is outside the range of representable values of type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:79: warning: shift count >= width of type{{$}}
void r49(void) { (void)__builtin_choose_expr(1 || (const int){1 / 0}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:65: warning: division by zero is undefined{{$}}
void r50(void) { (void)__builtin_choose_expr((const int){i} + (const int){n + 1}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: error: '__builtin_choose_expr' requires a constant expression{{$}}
void r51(void) { (void)__builtin_choose_expr(*&(const int){1 / 0}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:62: note: division by zero{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:62: warning: division by zero is undefined{{$}}
void r52(void) { (void)__builtin_choose_expr((const _Complex int){1 / 0, 2} == 3, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:69: note: division by zero{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:69: warning: division by zero is undefined{{$}}
void r53(void) { (void)__builtin_choose_expr((const int){5000000000 * 5000000000}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:69: note: value 25000000000000000000 is outside the range of representable values of type 'long'{{$}}
void r54(void) { (void)__builtin_choose_expr((const int[3]){[0 ... 1] = 1 / 0}[2], 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:75: note: division by zero{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:75: warning: division by zero is undefined{{$}}
void r55(void) { (void)__builtin_choose_expr((const int){(int)1e30}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:58: note: value 1.0E+30 is outside the range of representable values of type 'int'{{$}}
void r56(void) { (void)__builtin_choose_expr((const int){arr[2]}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: error: '__builtin_choose_expr' requires a constant expression{{$}}
void r57(void) { (void)__builtin_choose_expr((const int){arr == 0}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: warning: comparison of array 'arr' equal to a null pointer is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
void r58(void) { (void)__builtin_choose_expr((const int){"abc"[5]}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:58: note: cannot refer to element 5 of array of 4 elements in a constant expression{{$}}
void r59(void) { (void)__builtin_choose_expr((const int){0} == (const int){sizeof(arr[i])}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
void r60(void) { (void)__builtin_choose_expr((int)(long)&i, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: note: this conversion is not allowed in a constant expression{{$}}
void r61(void) { (void)__builtin_choose_expr("abc"[5], 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: note: cannot refer to element 5 of array of 4 elements in a constant expression{{$}}
void r62(void) { (void)__builtin_choose_expr((const int){(int)(long)&i}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:63: note: this conversion is not allowed in a constant expression{{$}}
void r63(void) { (void)__builtin_choose_expr((const int[2]){1, 2}[3], 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: note: cannot refer to element 3 of array of 2 elements in a constant expression{{$}}
void r64(void) { (void)__builtin_choose_expr((const int[2]){1, 2}[2], 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
void r65(void) { (void)__builtin_choose_expr((const int){(const int[2]){1, 2}[3]}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:58: note: cannot refer to element 3 of array of 2 elements in a constant expression{{$}}
void r66(void) { (void)__builtin_choose_expr((const int){"abc"[5] + 1}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:58: note: cannot refer to element 5 of array of 4 elements in a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:58: warning: array index 5 is past the end of the array (that has type 'char[4]'){{$}}
void r68(void) { (void)__builtin_choose_expr("abc"[5] + 1, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: note: cannot refer to element 5 of array of 4 elements in a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:46: warning: array index 5 is past the end of the array (that has type 'char[4]'){{$}}
void r71(void) { (void)__builtin_choose_expr((const char){"abc"[5]}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:59: note: cannot refer to element 5 of array of 4 elements in a constant expression{{$}}
void r72(void) { (void)__builtin_choose_expr((const int[2]){"abc"[5]}[0], 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:61: note: cannot refer to element 5 of array of 4 elements in a constant expression{{$}}
void r73(void) { (void)__builtin_choose_expr((const int){(const int){"abc"[5]}}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:70: note: cannot refer to element 5 of array of 4 elements in a constant expression{{$}}
void r74(void) { (void)__builtin_choose_expr((const int){ca[5]}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:58: note: cannot refer to element 5 of array of 2 elements in a constant expression{{$}}
void r75(void) { (void)__builtin_choose_expr(ca[5], 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: note: cannot refer to element 5 of array of 2 elements in a constant expression{{$}}
void r76(void) { (void)__builtin_choose_expr((const int){(long)&i}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:58: note: this conversion is not allowed in a constant expression{{$}}
void r78(void) { (void)__builtin_choose_expr((const long){(long)&i}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:59: note: this conversion is not allowed in a constant expression{{$}}
void r79(void) { (void)__builtin_choose_expr((long)&i, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: note: this conversion is not allowed in a constant expression{{$}}
void r80(void) { (void)__builtin_choose_expr((const int){(2147483647 + 1) + i}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:77: error: '__builtin_choose_expr' requires a constant expression{{$}}
void r81(void) { (void)__builtin_choose_expr((2147483647 + 1) + i, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:65: error: '__builtin_choose_expr' requires a constant expression{{$}}
void r82(void) { (void)__builtin_choose_expr((const int){(1 << 33) + i}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:70: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:61: warning: shift count >= width of type{{$}}
void r83(void) { (void)__builtin_choose_expr((const int){(1 << 33) + 1 / 0}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:72: note: division by zero{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:61: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:72: warning: division by zero is undefined{{$}}
void r84(void) { (void)__builtin_choose_expr((1 << 33) + 1 / 0, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:60: note: division by zero{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:49: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:60: warning: division by zero is undefined{{$}}
void r85(void) { (void)__builtin_choose_expr((const int){1} + (const int){(1 << 33) + 1 / 0}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:89: note: division by zero{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:78: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:89: warning: division by zero is undefined{{$}}
void r86(void) { (void)__builtin_choose_expr((1 << 33) + (const int){1 / 0}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:72: note: division by zero{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:49: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:72: warning: division by zero is undefined{{$}}
void r87(void) { (void)__builtin_choose_expr((1 << 33) + (const int){i}, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:70: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: warning: shift count >= width of type{{$}}

// What later items with elided braces have replaced does not count.
struct RS { int a, b; };
struct RT { struct RS s; int c; };
extern const struct RS es;
void replaced(void) {
  i = 1 << (const struct RT){.s = (struct RS){1 / 0, 2}, .s = 77, 1}.s.a;
  i = 1 << (const struct RT){.s = (struct RS){2147483647 + 1, 2}, .s = 77, 1}.s.a;
  i = 1 << (const struct RT){.s = es, .s = 77, 1}.s.a;
  i = 1 / (const struct RT){.s = (struct RS){1 / 0, 4}, .s = 0, 0}.s.a;
  i = 1 / (const struct RT){.s = es, .s = 0, 0}.s.a;
  i = 1 << (const struct RT){.s = es, .s = 77}.s.a;
  i = 1 << (const struct RT){.s = es, .s = 77, .c = 99}.c;
  i = 1 << (const struct RT){.s = es, .s.a = 77, .c = 99}.c;
  i = __builtin_choose_expr((const struct RT){.s = es, .s = 77}.s.a, 1, 2);
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:63: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:35: note: previous initialization is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:72: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:35: note: previous initialization is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:44: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:35: note: previous initialization is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:62: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:34: note: previous initialization is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:43: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:34: note: previous initialization is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:44: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-16]]:35: note: previous initialization is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-16]]:44: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-17]]:35: note: previous initialization is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-17]]:41: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-18]]:35: note: previous initialization is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-18]]:61: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-19]]:52: note: previous initialization is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-20]]:29: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-29]]:49: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-30]]:9: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-30]]:9: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-30]]:9: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-30]]:48: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:9: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:9: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:9: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:9: warning: shift count >= width of type{{$}}

// An address in a bit-field or in a complex number is no constant value.
struct RB { int k; long m : 40; };
struct RC { int k; _Complex long z; };
struct RL { int k; long l; };
void addresses(void) {
  i = 1 << (const struct RB){77, (long)&i}.k;
  i = 1 << (const struct RB){77, 5}.k;
  i = 1 << (const struct RC){77, {(long)&i, 1}}.k;
  i = 1 << (const struct RC){77, {5, 1}}.k;
  i = 1 << (const struct RL){77, (long)&i}.k;
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:9: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:9: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:9: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}END{{$}}
