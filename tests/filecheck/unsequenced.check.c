// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { %subc --target=aarch64-linux-gnu -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { %subc --target=arm64-apple-macos -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { %subc --target=x86_64-apple-macos -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Clang's warnings about an object that an expression modifies and uses, or modifies twice, without
// a sequence point between: one for an object in each full expression, at the modification, given
// at the end of the function. The diagnostics are Clang 18's.
// clang-format off
struct S { int a, b; };
struct D { struct S s; int c; };
typedef int (*FP)(int, int);
int f0(void); int f1(int); int f2(int, int); int f3(int, int, int);
_Noreturn void die(void);

// Modified twice.
void m1(int i, int j, int k, int *p, int *arr, struct S *ps, volatile int vi, _Atomic int ai, _Bool b) {
  i = i++; i = ++i; i = i--; k = i++ + i++; k = i++ * i++ * i++; k = (i = 1) + (i = 2);
  i = (i = 1); i = i = 1; i = i = i; i = i = i++; k = (i++, 1) + (i++, 2);
  f1(i++) + f1(i++); f2(i++, i++); arr[i++] += i++; *p++ = *p++; p = p++; k = *p++ + *p++; ps = ps++;
  vi = vi++; ai = ai++; i = (1, i++); i = i++ + 1; i = i ? i++ : 0; i = j && i++; i = !i++; i = arr[i++];
  b = b++; k = f2((i++, 1), (i++, 2)); i += i++ + 1; (i) = (i)++; (void)(i = i++); k = i++ + i++ + j++ + j++;
}
// CHECK: {{^}}{{.*}}:[[@LINE-6]]:8: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:16: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:26: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:35: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:50: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:73: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:10: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:22: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:33: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:47: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:57: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:11: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-16]]:7: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-17]]:26: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-18]]:41: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-19]]:55: warning: multiple unsequenced modifications to 'p'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-20]]:71: warning: multiple unsequenced modifications to 'p'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-21]]:81: warning: multiple unsequenced modifications to 'p'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-22]]:99: warning: multiple unsequenced modifications to 'ps'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-22]]:10: warning: multiple unsequenced modifications to 'vi'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-23]]:21: warning: multiple unsequenced modifications to 'ai'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-24]]:30: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-25]]:34: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-26]]:44: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-27]]:61: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-28]]:79: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-29]]:89: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-30]]:102: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-30]]:8: warning: multiple unsequenced modifications to 'b'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:21: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-32]]:46: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-33]]:63: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-34]]:79: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-35]]:89: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-36]]:101: warning: multiple unsequenced modifications to 'j'{{$}}
// Modified and used.
void u1(int i, int j, int k, int *p, int *arr, struct S *ps, char *cp, struct S s, FP *fpa, FP fp2) {
  k = i++ + i; k = i + i++; k = i + ++i; k = (i = 1) + i; i += i++; i += i += 1;
  k = (i++ && j) + i; k = (1 && i++) + i; k = (j && i++) + (j && i); k = (j ? i++ : 0) + i; k = (j ? i++ : i--) + i;
  k = (i++, i) + i; k = f1(i++) + i; f2(i, i++); f2(i++, i); k = f2(j, i) + i++; fp2(i++, i); (i++, fp2)(i, 1); fpa[i++](i, 0);
  arr[i] = i++; arr[i++] = i; arr[i++] = arr[i]; arr[i] = i = 1; k = arr[i++] + i; k = i[arr] + i++; *p++ = *p; *p = *p++;
  ps->a = (ps = 0, 1); ps++->a = ps->b; k = *p++ + (*p)++; k = _Generic(i++, int: i) + i++;
  k = __builtin_choose_expr(1, i++, 0) + i; k = __extension__ (i++) + i; k = (int)i++ + (int)i; k = -i++ + -i; k = ~(i = 1) + i;
  s = (struct S){ i++, i };
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:74: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:8: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:25: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:37: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:49: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:65: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:76: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:9: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:34: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-16]]:54: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-17]]:80: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-18]]:109: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-18]]:9: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-19]]:29: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-20]]:45: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-21]]:54: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-22]]:78: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-23]]:87: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-24]]:97: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-25]]:118: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-25]]:13: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-26]]:22: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-27]]:36: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-28]]:61: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-29]]:75: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-30]]:98: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:104: warning: unsequenced modification and access to 'p'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-32]]:120: warning: unsequenced modification and access to 'p'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-32]]:15: warning: unsequenced modification and access to 'ps'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-33]]:26: warning: unsequenced modification and access to 'ps'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-34]]:47: warning: unsequenced modification and access to 'p'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-35]]:89: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-35]]:33: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-36]]:65: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-37]]:84: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-38]]:103: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-39]]:120: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-39]]:20: warning: unsequenced modification and access to 'i'{{$}}
void u2(int i, int j, int k, char *cp) {
  if (i++ + i) { }
  while (i++ < i) { }
  do ; while (i++ + i);
  switch (i = i++) { }
  for (i = i++; i = i++, 1; i = i++) { }
  k = i++ + i + i + i++; k = i + i + i++ + i++; k = i++ < i; k = i++ == i; k = i++ << i; k = f0() + i++ + i;
  i = f2(i++, 1) + i; i ^= i = 1; i ^= j ^= i ^= j; k = (i++ + 1) + ((i) + 1); k = !(i++) + !i; cp = cp + (cp++, 1);
  k = __builtin_expect(i++, 1) + i; k = f2((i++, 1), i); k = (i = j) + (j = i); k = (i, i++) + i; k = f3(i++, j, i) + j++;
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:8: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:11: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:16: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:16: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:13: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:22: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:34: warning: multiple unsequenced modifications to 'i'{{$}}
int r1(int i) { return i = i++, (void)0, i++ + i; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: multiple unsequenced modifications to 'i'{{$}}
// Nothing.
void n1(int i, int j, int k, int *arr, int *p, struct S s, struct S *ps, struct S st[2], __builtin_va_list ap) {
  k = i++ && i++; k = i++ || i; k = i++ && i++ && i; k = (0 && i++) + i; k = (1 || i++) + i; k = i++ ? i : i++; k = (0 ? i++ : 0) + i;
  k = (i++, i); (void)(i++, i++); f1(i++), f1(i); arr[i] = i; arr[i]++, i++; k = i++, k = i++;
  s.a = s.a++; s.a = s.b++; k = s.a++ + s.a; k = s.a++ + s.b++; k = ps->a++ + ps->a; k = arr[0]++ + arr[0]; k = (*p)++ + *p;
  k = sizeof(int) + i++; i = f1(i++); i = f1(i = 1); i = (i++, 1); i = (i++, i); i = arr[i]++; i = *p++; p = &p[i++], i;
  k = __builtin_va_arg(ap, int) + __builtin_va_arg(ap, int); s = s; i = i; i = i + 1;
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:119: warning: expression result unused{{$}}
void n2(int i, int j, int k, int *p, int *arr) {
  int x = x++;
  int y = i++, z = i++ + y;
  k = __builtin_object_size(p++, 0) + *p; k = __builtin_constant_p(i++) + i; k = arr[i++ && 0] + (long)&i; k = i++ + (&i != p);
  k = (i++ ?: 0) + i; i = i++ ?: 2; k = i++ ?: i; k = (i ?: 0) + i++;
}
// The operand of a `sizeof` that does not run is not looked at, nor a control of `_Generic`.
void n3(int i, int k, int n) {
  int vla[n];
  k = sizeof(i++) + i++; k = sizeof(i++) + i; k = _Generic(i++, int: 1) + i; k = i++ + _Alignof(int); k = i++ + sizeof(int[i++]); k = i++ + sizeof(int[i]);
  k = i++ + sizeof(vla[i++]); k = i++ + sizeof(vla[(i, 0)]); k = __builtin_choose_expr(1, i++, i) + k;
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:13: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:36: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:61: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:19: warning: expression with side effects has no effect in an unevaluated context{{$}}

// The operands that may not run: by a constant, by one within, by the address of an object.
void o1(int i, int j, int k) {
  static int st; int au;
  k = (1 ? i++ : 0) + i; k = (1 || j ? i++ : 0) + (1 || j ? 0 : i); k = (0 || i++) + i; k = (j && 0 && i++) + i; k = (0 && j || i++) + i;
  k = (&st ? 0 : i++) + i; k = (&au ? 0 : i++) + i; k = ((j, 0) && i++) + i; k = ((j ? 1 : 1) ? 0 : i++) + i; k = (j++ ? 0 : 0 && i++) + i;
  k = ((void *)0 ? i++ : 0) + i; k = ((void *)0 ? 0 : i++) + i; k = i++ + ((void *)0 ? --i : i); k = ("a" ? i++ : 0) + i;
  k = ((j && 1) || 1 ? 0 : i++) + i; k = ((1 && 1) || j ? 0 : i++) + i; k = 0.5 ? i++ + 0 : i; k = (0.0 ? i++ : 0) + i;
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:9: warning: address of 'st' will always evaluate to 'true'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:34: warning: address of 'au' will always evaluate to 'true'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:77: warning: implicit conversion from 'double' to '_Bool' changes value from 0.5 to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:13: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:80: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:130: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:44: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:59: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:102: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:56: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:70: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:110: warning: unsequenced modification and access to 'i'{{$}}
// Code that does not run.
void o2(int i, int n) {
  n = 0 ? n++ : n; n = 0 ? n++ + n : n;
  if (0) n = n++;
  n = (n = 1) + (die(), n);
  n = n++;
}
void o3(int i, int n) { n = n++; die(); n = n++; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: multiple unsequenced modifications to 'n'{{$}}

// Initializers: the elements are not sequenced; a compound literal is part of its expression.
void l1(int i, int j, int k) {
  int x = i++ + i, y = i++;
  int a1[2] = { i++, i++ }, a2[2] = { i++ + i++ }, a3[2] = { i++, i }, a4[] = { i, j, i++ };
  struct S s1 = { i++, i++ }, s2 = { .a = i++ + i++, .b = i }, s3 = { .b = i++, .a = i }, s4 = (struct S){ i++, i };
  struct D d1 = { { i++, 1 }, i }, d2 = { i++, 1, i }, d3 = { .s.b = i++, .c = i };
  k = (struct S){ i++, 1 }.a + i; k = (int[]){ i++, 2 }[i]; (void)&(struct S){ i++, i }; f1((int){ i++ } + (int){ i });
  int b1[2] = { (i++, 1), i }, b2[2] = { (i++, i) }, b3[2] = { f1(i++), 2 }; int b4 = { i++ + i };
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:12: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:18: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:40: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:63: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:88: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:20: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:44: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:77: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:109: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:22: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:44: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:71: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:20: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-16]]:49: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-17]]:81: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-18]]:101: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-18]]:19: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-19]]:90: warning: unsequenced modification and access to 'i'{{$}}
// Overridden, and what an update keeps.
void l2(int i, struct S s0) {
  struct D t1 = { { i++, 2 }, .s.a = 1 };
  struct D t2 = { { i++, 2 }, .c = i };
  struct D t3 = { .s = (i++, s0), .s.b = i };
  struct D t5 = { .s = (i++, s0), .s = 1, .c = i };
  struct D t4 = { .s = s0, .s.b = i, .c = i++ };
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:38: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:21: note: previous initialization with side effects is here (side effects will not occur at run time){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:37: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:24: note: previous initialization is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:40: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:24: note: previous initialization with side effects is here (side effects will not occur at run time){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:30: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:24: note: previous initialization is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:22: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:26: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:44: warning: unsequenced modification and access to 'i'{{$}}
// The elements of a range share one initializer.
void l3(int i, int j) {
  int a[3] = { [0 ... 2] = i++ };
  int b[3] = { [0 ... 2] = i++ + i };
  int c[3] = { [0 ... 2] = i, [1] = i++ };
  int d[3] = { [0 ... 1] = i, [2] = j++ };
  struct S e[3] = { [0 ... 2] = { i++, j } };
  struct S f[3] = { [0 ... 2] = { 1, j }, [1].a = i++, [2].b = j++ };
  int g[1] = { [0 ... 0] = i++ };
  int h[2][2] = { [0 ... 1] = { [0 ... 1] = ((int[2]){ [0 ... 1] = i }[0], i++) } };
  int m[2] = { [0 ... 1] = ((int[2]){ [0 ... 1] = i }[0], i++, 1) };
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:37: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:28: note: previous initialization is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:51: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:35: note: previous initialization is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:64: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:38: note: previous initialization is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-16]]:29: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-16]]:29: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-16]]:38: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:36: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:65: warning: unsequenced modification and access to 'j'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:73: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:77: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:56: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-16]]:60: warning: unsequenced modification and access to 'i'{{$}}
// `a[i] = i++, 0;` modifies on the left of a comma; what is modified and not evaluated is beside.
void s1(int i, int k, int *a) { a[i] = i++, 0; k = sizeof(i++) + (i++ + i); k = sizeof(i = i++) + i; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:87: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:68: warning: unsequenced modification and access to 'i'{{$}}
// The bound of an array in an operand of `sizeof` is evaluated, that of a declaration is no
// expression of its own here.
void v1(int i) { (void)sizeof(int[i++ + i]); int a[i++ + i]; (void)(int (*)[i++ + i])0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: warning: unsequenced modification and access to 'i'{{$}}
// The operations of `__c11_atomic_*` and `__atomic_*` are no calls: nothing is sequenced at their
// end, and their operands are in another order, the memory orders before the values.
void at1(int i, int j, int k, int *p, int *q, _Atomic int *a) {
  i = __c11_atomic_load(&a[i++], 5); i = __c11_atomic_fetch_add(a, i++, 5); i = __c11_atomic_exchange(a, i++, 5); __c11_atomic_store(a, i++, i);
  __c11_atomic_init(a, i++), k = i; __c11_atomic_init(&a[i++], i); __c11_atomic_init(&a[i], i++); __c11_atomic_store(&a[i++], 1, i++);
  i = __atomic_load_n(p, i++); __atomic_load(p, q + i++, i++); __atomic_store_n(p, i++, i++); __atomic_store(p, q + i, i++); k = __atomic_add_fetch(p, i++, 5) + i;
  __atomic_exchange(p, q + i++, q + i, 5); __atomic_exchange(p, q + i++, q + i++, 5); __atomic_exchange(p, q + i, q, i++); __atomic_exchange(p, q, q + i++, i++);
  i = __c11_atomic_compare_exchange_strong(a, q, i++, 5, i = 5); i = __c11_atomic_compare_exchange_weak(a, q + i++, i++, i++, i++);
  i = __atomic_compare_exchange_n(p, q, i++, i, 5, i = 5); i = __atomic_compare_exchange(p, q, q, i++, i++, 5); __atomic_compare_exchange_n(p, q + i, 1, i++, 5, i);
  k = (__c11_atomic_load(&a[i++], 5), i); k = (__atomic_load_n(p + i++, 5) && i) + j; k = __atomic_load_n(p, 5) + i++ + i;
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:29: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:69: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:107: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:138: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:59: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:94: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:122: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:27: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:59: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:90: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-16]]:121: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-17]]:153: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-17]]:29: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-18]]:70: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-19]]:119: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-20]]:158: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-20]]:60: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-21]]:123: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-21]]:54: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-22]]:105: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-23]]:155: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-23]]:116: warning: unsequenced modification and access to 'i'{{$}}
// The others are calls.
void at2(int i, int j, int *p, char *c, void (*fp)(int)) {
  i = __atomic_test_and_set(c + i++, 5); i = __c11_atomic_is_lock_free(i++); i = __atomic_is_lock_free(i++, p); i = __sync_fetch_and_add(p, i++); i = __sync_val_compare_and_swap(p, i++, 1);
  __atomic_clear(c + i++, i); __atomic_thread_fence(i++ + i); __sync_lock_release(p + i++), i = 1; __sync_fetch_and_add(p, i++, 1 + i); f1(__atomic_load_n(p, 5) + i++) + i;
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:54: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:125: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:169: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:165: warning: unsequenced modification and access to 'i'{{$}}
// What follows the value of a `__sync_*` is not read, whatever it is.
void at3(int i, int j, int *p) {
  j = __sync_fetch_and_add(p, i++, i); j = __sync_fetch_and_add(p, i, i++, i++); j = __sync_val_compare_and_swap(p, i++, 1, i); __sync_lock_release(p, i, i++); __sync_lock_release(p + i++, i, i + 0);
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:72: warning: unsequenced modification and access to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:186: warning: unsequenced modification and access to 'i'{{$}}
int fs = 0 ? fs++ + fs : 1;
// CHECK-NEXT: {{^}}END{{$}}
