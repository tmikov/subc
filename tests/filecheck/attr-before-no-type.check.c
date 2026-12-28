// RUN: { echo BEGIN; ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo END; } | %filecheck %s

// A name that is no type after an attribute that is not a statement's: a function that is called is
// declared, then `expected identifier or '('`. The expectations are Clang 18's.

void a1(void) { __attribute__((unused)) unknown6(1); }
void a2(void) { __attribute__((unused)) __builtin_trap(); }
void a3(void) { __attribute__((unused)) unknown7; }
void a4(void) { __attribute__((unused)) unknown8 x; }
void a5(void) { __attribute__((unused)) unknown9 = 1; }
void a6(void) { __attribute__((unused)) unknown_a * x; }
void a7(void) { __attribute__((unused)) unknown_b(x); }
void a8(void) { __attribute__((unused)) printf("x"); }
void a9(void) { __attribute__((unused)) __builtin_abs(1); }
void b1(void) { __attribute__((unused)) __builtin_abs; }
void b2(void) { __attribute__((unused)) __builtin_abs x; }
void b3(void) { __attribute__((unused)) unknown_c[1]; }
void b4(void) { __attribute__((unused)) unknown_d->x; }
void b5(void) { __attribute__((unused)) unknown_e.x; }
void b6(void) { __attribute__((unused)) unknown_f(1), unknown_g(2); }
void b7(void) { __attribute__((unused)) unknown_h(int x); }
void b8(void) { __attribute__((unused)) unknown_i(); }
void b9(void) { __attribute__((unused)) abs(1); }
void c1(void) { __attribute__((unused)) unknown_j + 1; }
void c2(void) { __attribute__((unused)) (unknown_k)(1); }
void c3(void) { __attribute__((unused)) unknown_l(1) + 2; int z; }
void c4(void) { __attribute__((unused)) unknown_m(1) { } }
struct S { int m; }; void c5(void) { __attribute__((unused)) S x;
  __attribute__((unused)) S(1); }
void c6(void) { __attribute__((unused)) __builtin_va_start(1);
  __attribute__((unused)) __builtin_offsetof(int, x);
  __attribute__((unused)) __builtin_types_compatible_p(int, int); }
void c7(void) { __attribute__((unused)) unknown_n(1; }
void c8(void) { __attribute__((unused)) sizeof(int); __attribute__((unused)) 1;
  __attribute__((unused)) return; }
int c8x(int); void c9(void) { __attribute__((unused)) c8x(1);
  __attribute__((unused)) c8y(1); }
void d1(void) { __attribute__((unused)) unknown_o(1) }
void d2(void) { if (1) __attribute__((unused)) unknown_p(1); }
void d3(void) { __attribute__((unknown_attr)) unknown_q(1); 
  __attribute__((aligned(4))) unknown_r(1);  }
void d4(void) { __attribute__((unused)) unknown6(1); __attribute__((unused)) unknown6(2); }

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:6:41: error: call to undeclared function 'unknown6'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:6:41: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:7:41: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:8:41: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:9:41: error: unknown type name 'unknown8'
// CHECK-NEXT: {{.*}}.c:10:41: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:11:41: error: unknown type name 'unknown_a'
// CHECK-NEXT: {{.*}}.c:12:41: error: call to undeclared function 'unknown_b'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:12:41: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:13:41: error: call to undeclared library function 'printf' with type 'int (const char *, ...)'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:13:41: note: include the header <stdio.h> or explicitly provide a declaration for 'printf'
// CHECK-NEXT: {{.*}}.c:13:41: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:14:41: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:15:41: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:16:41: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:17:41: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:18:41: error: unknown type name 'unknown_d'
// CHECK-NEXT: {{.*}}.c:18:50: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:19:41: error: unknown type name 'unknown_e'
// CHECK-NEXT: {{.*}}.c:19:50: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:20:41: error: call to undeclared function 'unknown_f'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:20:41: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:21:41: error: call to undeclared function 'unknown_h'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:21:41: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:22:41: error: call to undeclared function 'unknown_i'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:22:41: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:23:41: error: call to undeclared library function 'abs' with type 'int (int)'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:23:41: note: include the header <stdlib.h> or explicitly provide a declaration for 'abs'
// CHECK-NEXT: {{.*}}.c:23:41: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:24:41: error: unknown type name 'unknown_j'
// CHECK-NEXT: {{.*}}.c:24:51: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:25:53: error: expected parameter declarator
// CHECK-NEXT: {{.*}}.c:25:53: error: expected ')'
// CHECK-NEXT: {{.*}}.c:25:52: note: to match this '('
// CHECK-NEXT: {{.*}}.c:25:42: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:26:41: error: call to undeclared function 'unknown_l'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:26:41: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:27:41: error: call to undeclared function 'unknown_m'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:27:41: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:28:62: error: must use 'struct' tag to refer to type 'S'
// CHECK-NEXT: {{.*}}.c:29:27: error: call to undeclared function 'S'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:29:27: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:30:41: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:31:27: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:32:27: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:33:41: error: call to undeclared function 'unknown_n'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:33:41: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:34:41: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:34:78: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:35:18: error: 'unused' attribute cannot be applied to a statement
// CHECK-NEXT: {{.*}}.c:36:55: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:37:27: error: call to undeclared function 'c8y'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:37:27: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:38:41: error: call to undeclared function 'unknown_o'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:38:41: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:39:48: error: call to undeclared function 'unknown_p'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:39:48: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:40:47: error: call to undeclared function 'unknown_q'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:40:47: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:41:31: error: call to undeclared function 'unknown_r'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:41:31: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:42:41: error: call to undeclared function 'unknown6'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:42:41: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:42:78: error: expected identifier or '('
// CHECK-NEXT: {{^}}END{{$}}
