// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// What is in the operand of a `sizeof` whose type is variably modified runs, also in the bound of a
// constant context, but not in an operand that does not run. Clang builds the operand that runs
// again, and gives the warnings about unused values again.

struct S { int a; int d[4]; char c; };
extern int i, n, *p;
extern void *q;

// Bounds of the type names of casts and of builtins, an enumerator.
void casts(int (*vp)[n], __builtin_va_list ap) {
  (void)(int (*)[sizeof(int[i / 0])])q;
  (void)_Alignof(int[sizeof(int[i / 0])]);
  (void)(int (*[1])[sizeof(int[i / 0])]){0};
  (void)_Generic((int (*)[sizeof(int[i / 0])])0, default: 1);
  (void)__builtin_va_arg(ap, int (*)[sizeof(int[i / 0])]);
  (void)__builtin_types_compatible_p(int (*)[sizeof(int[i / 0])], int);
  (void)(enum { K = sizeof(int[i / 0]) })1;
  (void)(int (*)[sizeof(vp[i / 0])])q;
}
// CHECK: {{^}}{{.*}}:[[@LINE-3]]:21: error: expression is not an integer constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:31: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:35: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:34: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:40: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:51: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:59: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:34: warning: division by zero is undefined{{$}}

// Commas, and a bound that is folded.
void commas(int (*vp)[n], __builtin_va_list ap) {
  (void)(int (*)[sizeof(int[(i, n)])])q;
  (void)(int (*)[sizeof(vp[(i, n)])])q;
  (void)(int (*)[sizeof(vp[(i, i / 0)])])q;
  (void)(int (*)[sizeof(int[n] )+ 1 / 0])q;
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:30: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:30: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:29: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:29: warning: left operand of comma operator has no effect{{$}}

// Operands in each other.
void nested(int (*vp)[n], __builtin_va_list ap) {
  (void)sizeof(sizeof(int[i / 0]));
  (void)sizeof(sizeof(vp[i / 0]));
  (void)_Alignof(int[i / 0]);
  (void)_Alignof(vp[i / 0]);
  (void)sizeof(vp[sizeof(int[i / 0])]);
  (void)sizeof(int[sizeof(int[i / 0])]);
  (void)sizeof(int[sizeof(vp[i / 0])]);
  (void)sizeof(vp[sizeof(vp[i / 0])]);
  (void)sizeof(vp[_Alignof(int[sizeof(int[i / 0])])]);
  (void)sizeof((int (*)[i / 0])q);
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:9: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:32: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:33: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:33: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:32: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:31: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:45: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:45: warning: division by zero is undefined{{$}}

// A cast in the operand.
void operands(int (*vp)[n], __builtin_va_list ap) {
  (void)sizeof((int (*)[sizeof(int[i / 0])])q);
  (void)sizeof(*(int (*)[i / 0])q);
  (void)sizeof(int[(int)_Generic(i / 0, int: 1)]);
  (void)sizeof(int[i + _Generic(i / 0, int: 1)]);
  (void)sizeof(int[i + _Alignof(int[i / 0])]);
  (void)sizeof(int[-3][n]);
  (void)sizeof(int[(n, -3)][n]);
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:38: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:28: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:35: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:39: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:21: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:21: warning: left operand of comma operator has no effect{{$}}

// The operand of `typeof`.
void typeof_operand(int (*vp)[n], __builtin_va_list ap) {
  (void)sizeof(__typeof__(vp[i / 0]));
  (void)(int)(long)(__typeof__(vp[i / 0]) *)0;
  (void)(int)(long)(__typeof__(vp[(i, 0)]) *)0;
  (void)(int)(long)(__typeof__(p[i / 0]) *)0;
  (void)(int)(long)(__typeof__((int (*)[i / 0])q))0;
  (void)(int)(long)(__typeof__(vp + i / 0))0;
  (void)(int)(long)(__typeof__(*vp) *)(q + 1 / 0);
  (void)(int)(long)(__typeof__(int[i / 0]) *)0;
  (void)sizeof(__typeof__(int[i / 0]) *);
  (void)sizeof(__typeof__(vp[i << 40])[i / 0]);
  (void)(int)(long)(int (*)[sizeof(__typeof__(vp[i << 40]))])0;
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:32: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:37: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:36: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:43: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:39: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:46: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:33: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:32: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:42: warning: division by zero is undefined{{$}}

// The result and the parameters of functions.
void functions(int (*vp)[n], __builtin_va_list ap) {
  (void)sizeof(int (*(void))[i / 0]);
  (void)sizeof(int (*(*)(void))[i / 0]);
  (void)sizeof(int (*(*)(int [i << 40]))[i / 0]);
  (void)sizeof(int (*(*)(int [i << 40], int[i >> 41]))[n]);
  (void)sizeof(int (*)(int [i << 40]));
  (void)sizeof(int (*(*)[i])(int [i / 0]));
  (void)_Generic(vp, __typeof__(vp[i / 0]) *: 1, default: 2);
  (void)sizeof(_Atomic(__typeof__(vp[i / 0]) *));
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:22: error: type 'typeof (vp[i / 0]) *' (aka 'int (*)[n]') in generic association is a variably modified type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:32: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:35: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:44: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:33: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:33: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:47: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:37: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:38: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:40: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}END{{$}}
