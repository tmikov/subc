// RUN: { ! %subc -fsyntax-only -ferror-limit=0 %s 2>&1; } | grep -E '^[^ ]+:[0-9]+:[0-9]+: ' | %filecheck %s

// Each expression form outside the subset subc evaluates is reported once, at its start, and
// skipped as a unit: nothing else is said about it, and the declarations after it are parsed.
// An undeclared identifier is Clang's error, and the postfix operators after it are skipped
// silently; called, it is a call, not supported yet.
// clang-format off
int x;
int f(int);
int a1[x];
int a2[x + 1];
int a3[1 ? &x : 2];
int a4[*&x];
int a5[x++];
int a6[++x];
int a7[x = 1];
int a8[1 = 2];
int a9[(int){1}];
int a10["abc"[0]];
int a11[_Generic(1, int: 2)];
int a12[__builtin_constant_p(1)];
int a13[({ 1; })];
int a14[(long)(char *)0];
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

// CHECK: {{.*}}.c:10:8: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:11:8: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:12:12: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:13:8: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:14:8: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:15:8: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:16:8: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:17:8: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:18:8: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:19:9: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:20:9: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:21:9: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:22:9: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:23:15: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:24:16: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:25:9: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:26:12: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:27:10: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:28:9: error: use of undeclared identifier 'y'
// CHECK-NEXT: {{.*}}.c:29:9: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:30:12: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:31:10: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:32:10: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:33:9: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:34:9: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:35:9: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:36:9: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:37:9: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:38:16: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:39:9: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:40:9: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:41:9: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:42:9: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:43:18: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:44:14: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:45:9: error: use of undeclared identifier 'y'
// CHECK-NOT: {{.}}
