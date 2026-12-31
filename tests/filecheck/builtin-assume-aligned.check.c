// RUN: { ! %subc -ferror-limit=0 -fsyntax-only --target=x86_64-linux-gnu %s 2>&1; } | grep -E 'error:|warning:' | %filecheck %s
//
// The arguments of `__builtin_assume_aligned`.

// CHECK-NOT: {{error|warning}}
struct I;
void g(int i, char *p, const void *c, volatile int *vp, float fl, int n) {
  int arr[4]; const int k = 16; struct S { int a; } s; enum { A = 32 };
  __builtin_assume_aligned();
// CHECK: {{.*}}.c:[[@LINE-1]]:28: error: too few arguments to function call, expected 2, have 0
  __builtin_assume_aligned(p);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:29: error: too few arguments to function call, expected 2, have 1
  __builtin_assume_aligned(p, 16, 1, 2);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:39: error: too many arguments to function call, expected at most 3, have 4
  __builtin_assume_aligned(i, 16);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'const void *'
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:3: warning: ignoring return value of function declared with const attribute
  __builtin_assume_aligned(fl, 16);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: error: passing 'float' to parameter of incompatible type 'const void *'
  __builtin_assume_aligned(s, 16);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: error: passing 'struct S' to parameter of incompatible type 'const void *'
  __builtin_assume_aligned(p, i);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: error: argument to '__builtin_assume_aligned' must be a constant integer
  __builtin_assume_aligned(p, k);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: error: argument to '__builtin_assume_aligned' must be a constant integer
  __builtin_assume_aligned(p, 3);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: error: requested alignment is not a power of 2
  __builtin_assume_aligned(p, 0);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: error: requested alignment is not a power of 2
  __builtin_assume_aligned(p, -8);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: error: requested alignment is not a power of 2
  __builtin_assume_aligned(p, 1.0);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: error: argument to '__builtin_assume_aligned' must be a constant integer
  __builtin_assume_aligned(p, s);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: error: argument to '__builtin_assume_aligned' must be a constant integer
  __builtin_assume_aligned(p, 1ull << 33);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: warning: requested alignment must be 4294967296 bytes or smaller; maximum alignment assumed
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:3: warning: ignoring return value of function declared with const attribute
  __builtin_assume_aligned(p, 4294967296);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: warning: ignoring return value of function declared with const attribute
  __builtin_assume_aligned(p, 8589934592);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: warning: requested alignment must be 4294967296 bytes or smaller; maximum alignment assumed
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:3: warning: ignoring return value of function declared with const attribute
  __builtin_assume_aligned(p, 16, s);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:35: error: passing 'struct S' to parameter of incompatible type 'unsigned long'
  __builtin_assume_aligned(p, 16, p);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:35: error: incompatible pointer to integer conversion passing 'char *' to parameter of type 'unsigned long'
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:3: warning: ignoring return value of function declared with const attribute
  __builtin_assume_aligned(p, 16, fl);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: warning: ignoring return value of function declared with const attribute
  __builtin_assume_aligned(vp, 16);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: warning: passing 'volatile int *' to parameter of type 'const void *' discards qualifiers
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:3: warning: ignoring return value of function declared with const attribute
  __builtin_assume_aligned(c, A, i);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: warning: ignoring return value of function declared with const attribute
  __builtin_assume_aligned(0, 16);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: warning: ignoring return value of function declared with const attribute
  __builtin_assume_aligned(1, 16);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'const void *'
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:3: warning: ignoring return value of function declared with const attribute
  __builtin_assume_aligned(arr, 16);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: warning: ignoring return value of function declared with const attribute
  __builtin_assume_aligned(p, undeclared);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:31: error: use of undeclared identifier 'undeclared'
  __builtin_assume_aligned(undeclared, 16);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: error: use of undeclared identifier 'undeclared'
  __builtin_assume_aligned(p, sizeof(int));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: warning: ignoring return value of function declared with const attribute
  __builtin_assume_aligned(p, 'a');
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: error: requested alignment is not a power of 2
  __builtin_assume_aligned(p, (char)64, 1.5);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: warning: ignoring return value of function declared with const attribute
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:41: warning: implicit conversion from 'double' to 'unsigned long' changes value from 1.5 to 1
  __builtin_assume_aligned(g, 16);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: warning: ignoring return value of function declared with const attribute
  __builtin_assume_aligned((void)0, 16);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: error: passing 'void' to parameter of incompatible type 'const void *'
  __builtin_assume_aligned(p, (void)0);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: error: argument to '__builtin_assume_aligned' must be a constant integer
  __builtin_assume_aligned(p, 16, (void)0);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:35: error: passing 'void' to parameter of incompatible type 'unsigned long'
}
void *file = __builtin_assume_aligned(&file, 16);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:14: error: initializer element is not a compile-time constant
int e[__builtin_assume_aligned(0, 16) ? 1 : 2];
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:5: error: variable length array declaration not allowed at file scope
void h(int n, struct I *in, _Atomic(int *) atomic) {
  struct I *q = __builtin_assume_aligned(in, 16);
  int(*v)[n] = __builtin_assume_aligned(v, 4);
  __builtin_assume_aligned(*in, 16);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: error: passing 'struct I' to parameter of incompatible type 'const void *'
  __builtin_assume_aligned(atomic, 4);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: warning: ignoring return value of function declared with const attribute
  _Bool b = __builtin_assume_aligned(n, 4) != 0;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:38: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'const void *'
}
struct T { int a; };
// The type in the text is that of the argument as it is written: with its qualifiers, atomic, an
// array that has not decayed.
void as_written(volatile char *const vp, volatile char *restrict rp, volatile char *volatile vvp,
                _Atomic(volatile char *) avp, _Atomic int ai, const int ci, const float cf,
                const struct T cs, _Atomic struct T as) {
  volatile int arr[3], two[2][3];
  struct { volatile int m[2]; } *in;
  __builtin_assume_aligned(vp, 16);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: warning: passing 'volatile char *const' to parameter of type 'const void *' discards qualifiers
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:3: warning: ignoring return value of function declared with const attribute
  __builtin_assume_aligned(rp, 16);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: warning: passing 'volatile char *restrict' to parameter of type 'const void *' discards qualifiers
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:3: warning: ignoring return value of function declared with const attribute
  __builtin_assume_aligned(vvp, 16);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: warning: passing 'volatile char *volatile' to parameter of type 'const void *' discards qualifiers
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:3: warning: ignoring return value of function declared with const attribute
  __builtin_assume_aligned(avp, 16);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: warning: passing '_Atomic(volatile char *)' to parameter of type 'const void *' discards qualifiers
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:3: warning: ignoring return value of function declared with const attribute
  __builtin_assume_aligned(ai, 16);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: error: incompatible integer to pointer conversion passing '_Atomic(int)' to parameter of type 'const void *'
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:3: warning: ignoring return value of function declared with const attribute
  __builtin_assume_aligned(ci, 16);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: error: incompatible integer to pointer conversion passing 'const int' to parameter of type 'const void *'
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:3: warning: ignoring return value of function declared with const attribute
  __builtin_assume_aligned(cf, 16);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: error: passing 'const float' to parameter of incompatible type 'const void *'
  __builtin_assume_aligned(cs, 16);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: error: passing 'const struct T' to parameter of incompatible type 'const void *'
  __builtin_assume_aligned(as, 16);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: error: passing '_Atomic(struct T)' to parameter of incompatible type 'const void *'
  __builtin_assume_aligned(arr, 16);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: warning: passing 'volatile int[3]' to parameter of type 'const void *' discards qualifiers
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:3: warning: ignoring return value of function declared with const attribute
  __builtin_assume_aligned(two, 16);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: warning: passing 'volatile int[2][3]' to parameter of type 'const void *' discards qualifiers
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:3: warning: ignoring return value of function declared with const attribute
  __builtin_assume_aligned(in->m, 16);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: warning: passing 'volatile int[2]' to parameter of type 'const void *' discards qualifiers
}
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:3: warning: ignoring return value of function declared with const attribute
// A power of 2 is one bit of the type, its sign too; the maximum is compared as the type is.
void powers(char *p) {
  __builtin_assume_aligned(p, 1 << 31);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: warning: ignoring return value of function declared with const attribute
  __builtin_assume_aligned(p, -2147483647 - 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: warning: ignoring return value of function declared with const attribute
  __builtin_assume_aligned(p, -9223372036854775807LL - 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: warning: ignoring return value of function declared with const attribute
  __builtin_assume_aligned(p, (char)-128);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: warning: ignoring return value of function declared with const attribute
  __builtin_assume_aligned(p, (char)-64);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: error: requested alignment is not a power of 2
  __builtin_assume_aligned(p, (__int128)1 << 127);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: warning: ignoring return value of function declared with const attribute
  __builtin_assume_aligned(p, (unsigned __int128)1 << 127);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: warning: requested alignment must be 4294967296 bytes or smaller; maximum alignment assumed
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:3: warning: ignoring return value of function declared with const attribute
  __builtin_assume_aligned(p, (__int128)1 << 126);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: warning: requested alignment must be 4294967296 bytes or smaller; maximum alignment assumed
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:3: warning: ignoring return value of function declared with const attribute
  __builtin_assume_aligned(p, 1u << 31);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: warning: ignoring return value of function declared with const attribute
  __builtin_assume_aligned(p, 1ull << 63);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: warning: requested alignment must be 4294967296 bytes or smaller; maximum alignment assumed
}
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:3: warning: ignoring return value of function declared with const attribute
// The call starts at the parentheses around the callee.
void parentheses(char *p, volatile char *vp, int n) {
  (__builtin_assume_aligned)(p, 3);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: error: requested alignment is not a power of 2
  ((__builtin_assume_aligned))(p, n);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: error: argument to '__builtin_assume_aligned' must be a constant integer
  (__builtin_assume_aligned)(p, 1ull << 33);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: warning: requested alignment must be 4294967296 bytes or smaller; maximum alignment assumed
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:3: warning: ignoring return value of function declared with const attribute
  (__builtin_assume_aligned)(vp, 16);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:30: warning: passing 'volatile char *' to parameter of type 'const void *' discards qualifiers
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:3: warning: ignoring return value of function declared with const attribute
  (__builtin_assume_aligned)(p);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:31: error: too few arguments to function call, expected 2, have 1
}
// CHECK-NOT: {{error|warning}}
