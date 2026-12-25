// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// `__builtin_va_arg` of an atomic type or of an array of atomic elements, which no argument has:
// Clang's error, though GCC accepts it. The expression is then a value of the wrapped type. A
// pointer to an atomic type, or a structure with an atomic member, is an argument like others.
// clang-format off
extern __builtin_va_list ap; struct Incomplete;
typedef _Atomic int Int; struct Holder { _Atomic char c; };
int atomic1 = sizeof(__builtin_va_arg(ap, _Atomic int));
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:51: error: second argument to 'va_arg' is of non-POD type '_Atomic(int)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: warning: expression with side effects has no effect in an unevaluated context{{$}}
int atomic2 = sizeof(__builtin_va_arg(ap, const Int));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: error: second argument to 'va_arg' is of non-POD type 'const Int' (aka 'const _Atomic(int)'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: warning: expression with side effects has no effect in an unevaluated context{{$}}
int atomic3 = sizeof(__builtin_va_arg(ap, _Atomic(struct Holder)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: error: second argument to 'va_arg' is of non-POD type '_Atomic(struct Holder)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: warning: expression with side effects has no effect in an unevaluated context{{$}}
int atomic4 = sizeof(__builtin_va_arg(ap, _Atomic(int *)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: error: second argument to 'va_arg' is of non-POD type '_Atomic(int *)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: warning: expression with side effects has no effect in an unevaluated context{{$}}
int atomic5 = sizeof(__builtin_va_arg(ap, _Atomic char[3]));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: error: second argument to 'va_arg' is of non-POD type '_Atomic(char)[3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: warning: expression with side effects has no effect in an unevaluated context{{$}}
int atomic6 = sizeof(__builtin_va_arg(ap, Int[2][3]));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: second argument to 'va_arg' is of non-POD type 'Int[2][3]' (aka '_Atomic(int)[2][3]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: warning: expression with side effects has no effect in an unevaluated context{{$}}
int atomic7 = ((void)__builtin_va_arg(ap, _Atomic char), 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: error: second argument to 'va_arg' is of non-POD type '_Atomic(char)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:56: error: initializer element is not a compile-time constant{{$}}
int atomic8 = ((void)__builtin_va_arg(ap, _Atomic(float)), 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: error: second argument to 'va_arg' is of non-POD type '_Atomic(float)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:58: error: initializer element is not a compile-time constant{{$}}
int incomplete1 = sizeof(__builtin_va_arg(ap, Int[]));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: error: second argument to 'va_arg' is of incomplete type 'Int[]' (aka '_Atomic(int)[]'){{$}}
int valid1 = 0 && __builtin_va_arg(ap, _Atomic char *) && __builtin_va_arg(ap, _Atomic(int)(*)[]);
extern __typeof__(__builtin_va_arg(ap, struct Holder)) valid2;
extern __typeof__(__builtin_va_arg(ap, _Atomic int)) value; extern int value;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: error: second argument to 'va_arg' is of non-POD type '_Atomic(int)'{{$}}
int incomplete2 = sizeof(__builtin_va_arg(ap, _Atomic(struct Incomplete)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:55: error: second argument to 'va_arg' is of incomplete type '_Atomic(struct Incomplete)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:8:37: note: forward declaration of 'struct Incomplete'{{$}}
int incomplete3 = sizeof(__builtin_va_arg(ap, _Atomic(void)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:55: error: second argument to 'va_arg' is of incomplete type '_Atomic(void)'{{$}}
// CHECK-NEXT: END
