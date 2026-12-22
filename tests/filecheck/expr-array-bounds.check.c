// RUN: { ! %subc -fsyntax-only -ferror-limit=0 %s 2>&1; } | grep -E '^[^ ]+:[0-9]+:[0-9]+: ' | %filecheck %s

// Every expression form as the bound of an array at file scope, with Clang's diagnostics: a
// bound that is not a constant is a variable length array, one of another type than an integer
// type an error; the errors of the operands, each reported once, and the declarations after
// them parsed; an undeclared identifier called is declared (`y[2]` then subscripts a function).
// A compound literal of a scalar type is folded (GNU folding, Clang's extension warning).
// clang-format off
int x;
int f(int);
int a1[x];
int a2[x + 1];
int a4[*&x];
int a5[x++];
int a6[++x];
int a7[x = 1];
int a8[1 = 2];
int a9[(int){1}];
int a11[_Generic(1, int: 2)];
int a12[__builtin_constant_p(1)];
int a13[({ 1; })];
int a15[sizeof(x)];
int a16[f(1)];
int a17[(1)(2)];
int a18[1[&x]];
int a19[y];
int a20[y(1)];
__typeof__(x + 1) a21;
_Alignas(&x) int a22;
int a23[(x)];
int a24[x.m];
int a25[x->m];
int a26[x--];
int a27[--x];
int a28[x += 1];
int a29[sizeof x + 1];
int a30[(float)1];
int a31[(void)0];
int a32[__builtin_offsetof(struct S, m)];
int a33[__builtin_va_arg(x, int)];
int a34[1 ? 2 : (x, 3)];
int a35[1 + (x = 2, 3)];
int a36[y[2] + 1];
int after;

// CHECK: {{.*}}.c:11:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:12:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:13:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:14:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:15:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:16:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:17:10: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:18:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:21:9: error: statement expression not allowed at file scope
// CHECK-NEXT: {{.*}}.c:23:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:24:12: error: called object type 'int' is not a function or function pointer
// CHECK-NEXT: {{.*}}.c:25:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:26:9: error: use of undeclared identifier 'y'
// CHECK-NEXT: {{.*}}.c:27:9: error: call to undeclared function 'y'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:27:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:29:10: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}.c:30:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:31:10: error: member reference base type 'int' is not a structure or union
// CHECK-NEXT: {{.*}}.c:32:12: error: member reference type 'int' is not a pointer
// CHECK-NEXT: {{.*}}.c:33:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:34:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:35:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:37:9: error: size of array has non-integer type 'float'
// CHECK-NEXT: {{.*}}.c:38:9: error: size of array has non-integer type 'void'
// CHECK-NEXT: {{.*}}.c:39:9: error: offsetof of incomplete type 'struct S'
// CHECK-NEXT: {{.*}}.c:39:35: note: forward declaration of 'struct S'
// CHECK-NEXT: {{.*}}.c:40:26: error: first argument to 'va_arg' is of type 'int' and not 'va_list'
// CHECK-NEXT: {{.*}}.c:41:18: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:41:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:42:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:43:9: error: subscript of pointer to function type 'int ()'
