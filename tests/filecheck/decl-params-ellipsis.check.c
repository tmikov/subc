// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o; o -pedantic; echo END; } | %filecheck %s

// `...` right after a parameter: Clang's `C requires a comma prior to the ellipsis in a variadic
// function type`, the function variadic all the same; and in the parenthesized type name of
// `sizeof`, `_Alignof` and `__typeof__` the type is made once the `)` is matched, as in Clang, so
// its diagnostics (`ISO C requires a named parameter before '...'`) come after that `)`'s.
// clang-format off
void f1(int ...);
void f2(int x ...);
void f3(int, char *p ...);
void f4(int (*)(int ...));
void f5(int ...) {}
void f6(int x ..., int y);
void f7(int x[] ...);
void f1(int, ...);
void f2(int, ...);
_Static_assert(sizeof(void (*)(...) 1) == 8, "");
_Static_assert(sizeof(void (*)(... 1)) == 8, "");
_Static_assert(sizeof(void (*)(...) == 8, "");
_Static_assert(_Alignof(void (*)(...] ) == 8, "");
__typeof__(int (*)(...) x) y;
_Alignas(void (*)(...) x) int a;
_Static_assert(sizeof(void (*)(...)) == 8 && sizeof(int (*)(int ...)) == 8, "");

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== {{$}}
// CHECK-NEXT: {{.*}}.c:8:13: error: C requires a comma prior to the ellipsis in a variadic function type
// CHECK-NEXT: {{.*}}.c:9:15: error: C requires a comma prior to the ellipsis in a variadic function type
// CHECK-NEXT: {{.*}}.c:10:22: error: C requires a comma prior to the ellipsis in a variadic function type
// CHECK-NEXT: {{.*}}.c:11:21: error: C requires a comma prior to the ellipsis in a variadic function type
// CHECK-NEXT: {{.*}}.c:12:13: error: C requires a comma prior to the ellipsis in a variadic function type
// CHECK-NEXT: {{.*}}.c:12:13: warning: omitting the parameter name in a function definition is a C23 extension
// CHECK-NEXT: {{.*}}.c:13:15: error: C requires a comma prior to the ellipsis in a variadic function type
// CHECK-NEXT: {{.*}}.c:13:18: error: expected ')'
// CHECK-NEXT: {{.*}}.c:13:8: note: to match this '('
// CHECK-NEXT: {{.*}}.c:14:17: error: C requires a comma prior to the ellipsis in a variadic function type
// CHECK-NEXT: {{.*}}.c:17:37: error: expected ')'
// CHECK-NEXT: {{.*}}.c:17:22: note: to match this '('
// CHECK-NEXT: {{.*}}.c:17:32: error: ISO C requires a named parameter before '...'
// CHECK-NEXT: {{.*}}.c:18:36: error: expected ')'
// CHECK-NEXT: {{.*}}.c:18:31: note: to match this '('
// CHECK-NEXT: {{.*}}.c:18:32: error: ISO C requires a named parameter before '...'
// CHECK-NEXT: {{.*}}.c:19:37: error: expected ')'
// CHECK-NEXT: {{.*}}.c:19:22: note: to match this '('
// CHECK-NEXT: {{.*}}.c:19:32: error: ISO C requires a named parameter before '...'
// CHECK-NEXT: {{.*}}.c:19:46: error: expected ','
// CHECK-NEXT: {{.*}}.c:20:37: error: expected ')'
// CHECK-NEXT: {{.*}}.c:20:33: note: to match this '('
// CHECK-NEXT: {{.*}}.c:20:37: error: expected ')'
// CHECK-NEXT: {{.*}}.c:20:24: note: to match this '('
// CHECK-NEXT: {{.*}}.c:20:34: error: ISO C requires a named parameter before '...'
// CHECK-NEXT: {{.*}}.c:20:37: error: expected ','
// CHECK-NEXT: {{.*}}.c:20:39: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:21:25: error: expected ')'
// CHECK-NEXT: {{.*}}.c:21:11: note: to match this '('
// CHECK-NEXT: {{.*}}.c:21:20: error: ISO C requires a named parameter before '...'
// CHECK-NEXT: {{.*}}.c:22:19: error: ISO C requires a named parameter before '...'
// CHECK-NEXT: {{.*}}.c:22:24: error: expected ')'
// CHECK-NEXT: {{.*}}.c:22:9: note: to match this '('
// CHECK-NEXT: {{.*}}.c:23:32: error: ISO C requires a named parameter before '...'
// CHECK-NEXT: {{.*}}.c:23:65: error: C requires a comma prior to the ellipsis in a variadic function type
// CHECK-NEXT: {{^}}== -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:8:13: error: C requires a comma prior to the ellipsis in a variadic function type
// CHECK-NEXT: {{.*}}.c:9:15: error: C requires a comma prior to the ellipsis in a variadic function type
// CHECK-NEXT: {{.*}}.c:10:22: error: C requires a comma prior to the ellipsis in a variadic function type
// CHECK-NEXT: {{.*}}.c:11:21: error: C requires a comma prior to the ellipsis in a variadic function type
// CHECK-NEXT: {{.*}}.c:12:13: error: C requires a comma prior to the ellipsis in a variadic function type
// CHECK-NEXT: {{.*}}.c:12:13: warning: omitting the parameter name in a function definition is a C23 extension
// CHECK-NEXT: {{.*}}.c:13:15: error: C requires a comma prior to the ellipsis in a variadic function type
// CHECK-NEXT: {{.*}}.c:13:18: error: expected ')'
// CHECK-NEXT: {{.*}}.c:13:8: note: to match this '('
// CHECK-NEXT: {{.*}}.c:14:17: error: C requires a comma prior to the ellipsis in a variadic function type
// CHECK-NEXT: {{.*}}.c:17:37: error: expected ')'
// CHECK-NEXT: {{.*}}.c:17:22: note: to match this '('
// CHECK-NEXT: {{.*}}.c:17:32: error: ISO C requires a named parameter before '...'
// CHECK-NEXT: {{.*}}.c:18:36: error: expected ')'
// CHECK-NEXT: {{.*}}.c:18:31: note: to match this '('
// CHECK-NEXT: {{.*}}.c:18:32: error: ISO C requires a named parameter before '...'
// CHECK-NEXT: {{.*}}.c:19:37: error: expected ')'
// CHECK-NEXT: {{.*}}.c:19:22: note: to match this '('
// CHECK-NEXT: {{.*}}.c:19:32: error: ISO C requires a named parameter before '...'
// CHECK-NEXT: {{.*}}.c:19:46: error: expected ','
// CHECK-NEXT: {{.*}}.c:20:37: error: expected ')'
// CHECK-NEXT: {{.*}}.c:20:33: note: to match this '('
// CHECK-NEXT: {{.*}}.c:20:37: error: expected ')'
// CHECK-NEXT: {{.*}}.c:20:24: note: to match this '('
// CHECK-NEXT: {{.*}}.c:20:34: error: ISO C requires a named parameter before '...'
// CHECK-NEXT: {{.*}}.c:20:37: error: expected ','
// CHECK-NEXT: {{.*}}.c:20:39: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:21:25: error: expected ')'
// CHECK-NEXT: {{.*}}.c:21:11: note: to match this '('
// CHECK-NEXT: {{.*}}.c:21:20: error: ISO C requires a named parameter before '...'
// CHECK-NEXT: {{.*}}.c:22:19: error: ISO C requires a named parameter before '...'
// CHECK-NEXT: {{.*}}.c:22:24: error: expected ')'
// CHECK-NEXT: {{.*}}.c:22:9: note: to match this '('
// CHECK-NEXT: {{.*}}.c:23:32: error: ISO C requires a named parameter before '...'
// CHECK-NEXT: {{.*}}.c:23:65: error: C requires a comma prior to the ellipsis in a variadic function type
// CHECK-NEXT: {{^}}END{{$}}
