// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=aarch64-linux-gnu -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=x86_64-apple-macos -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The order of the warnings about the operands of an atomic builtin: those of `__c11_atomic_*` and
// `__atomic_*` are in an order of their own (the address, the memory order, the first value, the
// order after a failure, the second value, whether it may fail), those of the other builtins, which
// are calls, as written. The diagnostics are Clang 18's.
// clang-format off
int ov(int) __attribute__((overloadable)); float ov(float) __attribute__((overloadable));
int f1(int);

// Converted values, the last operand first.
void c1(signed char *p, signed char *q, _Atomic signed char *a, _Bool b) {
  __atomic_fetch_add(p, 300, b ? 0x500000000 : 5);
  __atomic_store_n(p, 301, 0x500000000);
  __atomic_exchange_n(p, 302, 0x500000000);
  __atomic_exchange(p, q + (int)0x500000001 + (signed char)400, q + f1(0x500000002), f1(0x500000003));
  __c11_atomic_compare_exchange_strong(a, q + f1(0x500000001), 303, 0x500000005, 0x600000002);
  __atomic_compare_exchange_n(p, q + f1(0x500000001), 304, f1(0x500000002), 0x500000005, 0x600000002);
  __atomic_compare_exchange(p, q + f1(0x500000001), q + f1(0x500000002), f1(0x500000003), 0x500000005, 0x600000002);
  __c11_atomic_init(a + f1(0x500000001), 305);
  __c11_atomic_load(a + f1(0x500000001), 0x500000005);
  __atomic_load(p, q + f1(0x500000001), 0x500000005);
}
// CHECK: {{^}}{{.*}}:[[@LINE-11]]:25: warning: implicit conversion from 'int' to 'signed char' changes value from 300 to 44{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:34: warning: implicit conversion from 'long' to 'int' changes value from 21474836480 to 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:23: warning: implicit conversion from 'int' to 'signed char' changes value from 301 to 45{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:28: warning: implicit conversion from 'long' to 'int' changes value from 21474836480 to 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:26: warning: implicit conversion from 'int' to 'signed char' changes value from 302 to 46{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:31: warning: implicit conversion from 'long' to 'int' changes value from 21474836480 to 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:72: warning: implicit conversion from 'long' to 'int' changes value from 21474836482 to 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:89: warning: implicit conversion from 'long' to 'int' changes value from 21474836483 to 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:64: warning: implicit conversion from 'int' to 'signed char' changes value from 303 to 47{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-16]]:82: warning: implicit conversion from 'long' to 'int' changes value from 25769803778 to 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-17]]:50: warning: implicit conversion from 'long' to 'int' changes value from 21474836481 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-18]]:69: warning: implicit conversion from 'long' to 'int' changes value from 21474836485 to 5{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-18]]:63: warning: implicit conversion from 'long' to 'int' changes value from 21474836482 to 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-19]]:55: warning: implicit conversion from 'int' to 'signed char' changes value from 304 to 48{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-20]]:90: warning: implicit conversion from 'long' to 'int' changes value from 25769803778 to 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-21]]:41: warning: implicit conversion from 'long' to 'int' changes value from 21474836481 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-22]]:77: warning: implicit conversion from 'long' to 'int' changes value from 21474836485 to 5{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-22]]:77: warning: implicit conversion from 'long' to 'int' changes value from 21474836483 to 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-23]]:60: warning: implicit conversion from 'long' to 'int' changes value from 21474836482 to 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-24]]:104: warning: implicit conversion from 'long' to 'int' changes value from 25769803778 to 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-25]]:39: warning: implicit conversion from 'long' to 'int' changes value from 21474836481 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-26]]:91: warning: implicit conversion from 'long' to 'int' changes value from 21474836485 to 5{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-26]]:42: warning: implicit conversion from 'int' to 'signed char' changes value from 305 to 49{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-27]]:28: warning: implicit conversion from 'long' to 'int' changes value from 21474836481 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-27]]:42: warning: implicit conversion from 'long' to 'int' changes value from 21474836485 to 5{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-28]]:28: warning: implicit conversion from 'long' to 'int' changes value from 21474836481 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-28]]:27: warning: implicit conversion from 'long' to 'int' changes value from 21474836481 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-29]]:41: warning: implicit conversion from 'long' to 'int' changes value from 21474836485 to 5{{$}}
void c2(signed char *p) {
  __atomic_test_and_set(p + f1(0x500000001), 0x500000005);
  __sync_fetch_and_add(p + f1(0x500000001), 300, 0x500000002, f1(0x500000003));
  __sync_val_compare_and_swap(p, 301, 302, f1(0x500000003));
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:46: warning: implicit conversion from 'long' to 'int' changes value from 21474836485 to 5{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:32: warning: implicit conversion from 'long' to 'int' changes value from 21474836481 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:66: warning: implicit conversion from 'long' to 'int' changes value from 21474836483 to 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:45: warning: implicit conversion from 'int' to 'signed char' changes value from 300 to 44{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:31: warning: implicit conversion from 'long' to 'int' changes value from 21474836481 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:47: warning: implicit conversion from 'long' to 'int' changes value from 21474836483 to 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:39: warning: implicit conversion from 'int' to 'signed char' changes value from 302 to 46{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:34: warning: implicit conversion from 'int' to 'signed char' changes value from 301 to 45{{$}}
struct S { int a[2]; };
// What follows the value of a `__sync_*` is not converted.
void s1(int *p, int i, long double ld, struct S s) {
  register int r[3];
  __sync_fetch_and_add(p, 1, ov, r, ld, s, s.a, s1, "a", *(struct S *)p);
  __sync_lock_release(p, ov, (void)0);
}
void s2(int *p) { __sync_fetch_and_add(p, 1, __builtin_abs, 1, (__builtin_labs)); }
void s3(int *p) { __sync_fetch_and_add(1.5, 1, __builtin_abs); __sync_lock_release(__builtin_abs, __builtin_abs); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: error: builtin functions must be directly called{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:64: error: builtin functions must be directly called{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:48: error: builtin functions must be directly called{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:84: error: builtin functions must be directly called{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:99: error: builtin functions must be directly called{{$}}
// CHECK-NEXT: {{^}}END{{$}}
