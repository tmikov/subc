// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A type with an error in one of its bounds in a type name, in an attribute and in a typedef, as
// Clang.
// clang-format off
struct S { int a; int b[3]; } s; int i; double d; __builtin_va_list ap;
int bad[nope];
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:9: error: use of undeclared identifier 'nope'{{$}}
#define G _Generic(1, int: 7, default: (1 = 2))
// A cast to it is not checked, nor is the value it gives.
int a01 = (struct S[(1 = 2)])1 + s; int a02 = (int (*)[(1 = 2)])s + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:59: error: expression is not assignable{{$}}
int a03 = (int (*)(int [(1 = 2)]))d + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: expression is not assignable{{$}}
double *a04 = (double (*)[(1 = 2)])1.0;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: expression is not assignable{{$}}
// `__builtin_va_arg` of it is not checked, and has no known type.
int a10 = __builtin_va_arg(ap, char[(1 = 2)]) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: expression is not assignable{{$}}
int a11 = __builtin_va_arg(ap, char (*)[(1 = 2)]) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: expression is not assignable{{$}}
int a12 = __builtin_va_arg(ap, void (*)(char [(1 = 2)])) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:50: error: expression is not assignable{{$}}
int a13 = __builtin_va_arg(ap, _Atomic(int)[(1 = 2)]) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: error: expression is not assignable{{$}}
int a14 = __builtin_va_arg(ap, void(int[(1 = 2)])) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: expression is not assignable{{$}}
// Whether it is the type of the operand of `_Generic` is not known: nothing is selected, and it is
// neither compared nor checked.
int a20 = _Generic(1, int[(1 = 2)]: 1, int[(1 = 2)]: 2, int: 3, int (*)(int[(1 = 2)]): 4,
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:80: error: expression is not assignable{{$}}
     void(int[(1 = 2)]): 5) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: expression is not assignable{{$}}
int a21 = _Generic(1, int[(1 = 2)]: 1, int: 2, int: 3);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: error: type 'int' in generic association compatible with previously specified type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:40: note: compatible type 'int' specified here{{$}}
int a22 = _Generic(1, void: 1, int[(1 = 2)]: 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: type 'void' in generic association incomplete{{$}}
// Of `__builtin_offsetof` only the indexes are checked.
int a30 = __builtin_offsetof(int[(1 = 2)], a.b[s].c) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: error: array subscript is not an integer{{$}}
int a31 = __builtin_offsetof(int[(1 = 2)], a.b[i].c);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: expression is not assignable{{$}}
int a32 = __builtin_offsetof(int[(1 = 2)], a) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: invalid operands to binary expression ('unsigned long' and 'struct S'){{$}}
// `mode` leaves it alone.
int a40[(1 = 2)] __attribute__((mode(DI))); int (*a41)[(1 = 2)] __attribute__((mode(QI)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:59: error: expression is not assignable{{$}}
// An alignment that is not known, on a typedef of a type that is.
typedef __typeof__(bad) T1 __attribute__((aligned((1 = 2))));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:54: error: expression is not assignable{{$}}
typedef __typeof__((int)bad) T2 __attribute__((aligned((1 = 2))));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:59: error: expression is not assignable{{$}}
typedef __typeof__(G) T3 __attribute__((aligned((1 = 2))));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-55]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:52: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:41: error: requested alignment is dependent but declaration is not dependent{{$}}
typedef int T4[(1 = 2)] __attribute__((aligned((3 = 4))));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: error: expression is not assignable{{$}}
typedef int T5 __attribute__((aligned((1 = 2))));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: requested alignment is dependent but declaration is not dependent{{$}}
// A typedef of a variable length array whose bound can be folded is folded, but not if another bound
// has an error, nor if its element type depends on one; a value is no dependence.
typedef int T10[(int)(1.5 + 2)][(1 = 2)]; typedef int T11[(1 = 2)][(int)(1.5 + 2)];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: error: variable length array declaration not allowed at file scope{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:62: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:55: error: variably modified type declaration not allowed at file scope{{$}}
typedef __typeof__((int)bad) T12[(int)(1.5 + 2)]; typedef __typeof__(bad) *T13[(int)(1.5 + 2)];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: variable length array declaration not allowed at file scope{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:76: error: variable length array declaration not allowed at file scope{{$}}
typedef __typeof__(G) T14[(int)(1.5 + 2)]; T14 a50; int a51 = sizeof a50 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-76]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:23: warning: variable length array folded to constant array as an extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:74: error: invalid operands to binary expression ('unsigned long' and 'struct S'){{$}}
_Static_assert(sizeof(T14) == 12, "");
typedef __typeof__(G) T15[i]; typedef __typeof__(int[(1 = 2)]) T16[i];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-82]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:23: error: variable length array declaration not allowed at file scope{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:57: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:64: error: variable length array declaration not allowed at file scope{{$}}
const int k = (1 = 2); typedef int T17[k]; typedef __typeof__(int[k]) T18[i];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: variable length array declaration not allowed at file scope{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:71: error: variable length array declaration not allowed at file scope{{$}}
int a52[(int)(1.5 + 2)][(1 = 2)]; int (*a53)[(int)(1.5 + 2)][(1 = 2)];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: error: variable length array declaration not allowed at file scope{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:65: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:41: error: variably modified type declaration not allowed at file scope{{$}}
int a54[(1 = 2)][(int)(1.5 + 2)];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: error: variably modified type declaration not allowed at file scope{{$}}
struct { int m[(1 = 2)][(int)(1.5 + 2)]; int n[(int)(1.5 + 2)][(1 = 2)]; } a55;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:67: error: expression is not assignable{{$}}
// The type of a bound is checked, if it is known, although its value is not.
int a60[(double)(1 = 2)]; int a61[(double)bad]; struct { int m[(double)bad]; } a62;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:9: error: size of array has non-integer type 'double'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:35: error: size of array has non-integer type 'double'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:64: error: size of array has non-integer type 'double'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
