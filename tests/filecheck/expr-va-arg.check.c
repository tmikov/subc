// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=aarch64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=x86_64-apple-macos -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -w %s 2>&1; } | grep -cE 'non-POD|promotable' | grep -x 5

// The type of `__builtin_va_arg`: an incomplete type is an error; a function type is a warning that
// is an error by default, which `-w` leaves an error, and the expression is a function designator; a
// type that the default argument promotions change is a warning where the expression is evaluated.
// The value may be left unused.
// clang-format off
extern __builtin_va_list ap; extern int n; int f(int, ...);
struct I; union IU; enum IE; struct S { char c; }; struct Flexible { int n; char c[]; };
typedef int Unbound[]; typedef int Function(void); typedef void Void; typedef const short Short;
enum Packed { P0 } __attribute__((packed)); enum Signed { S0 = -1 }; enum Unsigned { U0 };
enum Wide { W0 = 1L << 40 }; typedef short AlignedShort __attribute__((aligned(16)));
int incomplete1 = sizeof(__builtin_va_arg(ap, void));
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:47: error: second argument to 'va_arg' is of incomplete type 'void'{{$}}
int incomplete2 = sizeof(__builtin_va_arg(ap, const Void));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:53: error: second argument to 'va_arg' is of incomplete type 'const Void' (aka 'const void'){{$}}
int incomplete3 = sizeof(__builtin_va_arg(ap, struct I));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: error: second argument to 'va_arg' is of incomplete type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:8: note: forward declaration of 'struct I'{{$}}
int incomplete4 = __builtin_va_arg(ap, union IU);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: second argument to 'va_arg' is of incomplete type 'union IU'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:17: note: forward declaration of 'union IU'{{$}}
int incomplete5 = sizeof(__builtin_va_arg(ap, enum IE));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: error: second argument to 'va_arg' is of incomplete type 'enum IE'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-16]]:26: note: forward declaration of 'enum IE'{{$}}
int incomplete6 = sizeof(__builtin_va_arg(ap, int[]));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: error: second argument to 'va_arg' is of incomplete type 'int[]'{{$}}
int *incomplete7 = __builtin_va_arg(ap, Unbound);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: error: second argument to 'va_arg' is of incomplete type 'Unbound' (aka 'int[]'){{$}}
int incomplete8 = ((void)__builtin_va_arg(ap, void), 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: error: second argument to 'va_arg' is of incomplete type 'void'{{$}}
int function1 = sizeof(__builtin_va_arg(ap, int(void)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: error: second argument to 'va_arg' is of non-POD type 'int (void)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: warning: expression with side effects has no effect in an unevaluated context{{$}}
int function2 = sizeof(*__builtin_va_arg(ap, Function));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: second argument to 'va_arg' is of non-POD type 'Function' (aka 'int (void)'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: warning: expression with side effects has no effect in an unevaluated context{{$}}
int function3 = __builtin_va_arg(ap, Function);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: second argument to 'va_arg' is of non-POD type 'Function' (aka 'int (void)'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'Function' (aka 'int (void)'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:17: error: initializer element is not a compile-time constant{{$}}
int function4 = sizeof(__builtin_va_arg(ap, Function)());
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: error: second argument to 'va_arg' is of non-POD type 'Function' (aka 'int (void)'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: warning: expression with side effects has no effect in an unevaluated context{{$}}
extern __typeof__(&__builtin_va_arg(ap, Function)) function5; extern int (*function5)(void);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: error: second argument to 'va_arg' is of non-POD type 'Function' (aka 'int (void)'){{$}}
int promoted1 = __builtin_va_arg(ap, char);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: warning: second argument to 'va_arg' is of promotable type 'char'; this va_arg has undefined behavior because arguments will be promoted to 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: error: initializer element is not a compile-time constant{{$}}
int promoted2 = __builtin_va_arg(ap, Short);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: warning: second argument to 'va_arg' is of promotable type 'Short' (aka 'const short'); this va_arg has undefined behavior because arguments will be promoted to 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: error: initializer element is not a compile-time constant{{$}}
int promoted3 = __builtin_va_arg(ap, _Bool);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: warning: second argument to 'va_arg' is of promotable type '_Bool'; this va_arg has undefined behavior because arguments will be promoted to 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: error: initializer element is not a compile-time constant{{$}}
int promoted4 = __builtin_va_arg(ap, enum Packed);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: warning: second argument to 'va_arg' is of promotable type 'enum Packed'; this va_arg has undefined behavior because arguments will be promoted to 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: error: initializer element is not a compile-time constant{{$}}
double promoted5 = __builtin_va_arg(ap, volatile float);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:50: warning: second argument to 'va_arg' is of promotable type 'volatile float'; this va_arg has undefined behavior because arguments will be promoted to 'double'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: initializer element is not a compile-time constant{{$}}
int promoted6 = f(1, __builtin_va_arg(ap, unsigned char));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: warning: second argument to 'va_arg' is of promotable type 'unsigned char'; this va_arg has undefined behavior because arguments will be promoted to 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: error: initializer element is not a compile-time constant{{$}}
int promoted7 = __builtin_va_arg(ap, AlignedShort);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: warning: second argument to 'va_arg' is of promotable type 'AlignedShort' (aka 'short'); this va_arg has undefined behavior because arguments will be promoted to 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: error: initializer element is not a compile-time constant{{$}}
int promoted8 = 0 && __builtin_va_arg(ap, unsigned short);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: warning: second argument to 'va_arg' is of promotable type 'unsigned short'; this va_arg has undefined behavior because arguments will be promoted to 'int'{{$}}
int unevaluated1 = sizeof(__builtin_va_arg(ap, char));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: expression with side effects has no effect in an unevaluated context{{$}}
int unevaluated2 = _Generic(__builtin_va_arg(ap, float), float: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: expression with side effects has no effect in an unevaluated context{{$}}
extern __typeof__(__builtin_va_arg(ap, enum Packed)) unevaluated3;
void unevaluated4(int a[(__builtin_va_arg(ap, short), 1)]);
extern __typeof__(__builtin_va_arg(ap, struct S)) valid1;
extern __typeof__(__builtin_va_arg(ap, struct Flexible)) valid2;
int valid3 = 0 && __builtin_va_arg(ap, enum Signed) && __builtin_va_arg(ap, enum Unsigned);
int valid4 = 0 && __builtin_va_arg(ap, enum Wide) && __builtin_va_arg(ap, const long);
int valid5 = 0 && __builtin_va_arg(ap, char[3]) && __builtin_va_arg(ap, _Float16);
int valid6 = 0 && __builtin_va_arg(ap, _Complex float) && __builtin_va_arg(ap, long double);
int valid7 = 0 && __builtin_va_arg(ap, char *) && __builtin_va_arg(ap, __builtin_va_list *);
int valid8 = 1 ? 1 : (__builtin_va_arg(ap, int), __builtin_va_arg(ap, int *), 1);
// CHECK-NEXT: END
