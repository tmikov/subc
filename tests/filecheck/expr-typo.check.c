// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; echo END; } | %filecheck %s

// Typo correction, with Clang's measured rules: an undeclared identifier of at least 3
// characters, a candidate of a length not too far from it (`int abc; ... sizeof(abcde)` gets
// none), at an edit distance of at most (len+2)/3, the closest if no other is as close; the
// objects, functions and enumeration constants, not typedef names nor tags; the keywords `sizeof`
// and `_Alignof`, and where a type name may start (the first token in parentheses) the type
// specifiers, Clang's recovery then making a reference to an empty overload set before `)` or
// taking the keyword in place of the identifier; the reference made to the suggestion; an
// undeclared function called, the notes with a function it may have meant (the stricter rule);
// members (the stricter rule: the typo at least three times as long as the distance); none for
// `__builtin_offsetof`. Each occurrence is corrected again.
// clang-format off
int foo; int count; struct Sx { int m; } sx; typedef int Tint; enum { Alpha }; void func(int);
int abcdefgh; int ab; int x1y2z3; int abc; int abd; int abe; int xyzw; int counter;
int u1 = sizeof(fooo);
int u2 = sizeof(fo);
int u3 = sizeof(Foo);
int u4 = sizeof(xyz);
int u5 = sizeof(counte);
int u6 = sizeof(cnt);
int u7 = sizeof(intt);
int u8 = sizeof(sizeoff);
int u9 = sizeof(a);
int u10 = cnt;
int u11 = sizeof(Tintt);
int u12 = Alphaa;
int u13 = sizeof(Sxx);
int u14 = (cnt);
int u15 = sizeof(1 + cnt);
int u16 = sizeof cnt;
int u17[sizeof(cnt)];
int u18 = _Alignof(cnt);
int u19 = sizeof(intt + 1);
int u20 = sizeof(voidd);
int u21 = sizof;
int u22 = statc;
int v1 = sizeof(abcdefgX);
int v2 = sizeof(abcdeXYh);
int v3 = sizeof(abcXYZgh);
int v4 = sizeof(abcXYZgX);
int v5 = sizeof(aX);
int v6 = sizeof(x1y2z);
int v7 = sizeof(x1y2);
int v8 = sizeof(abcdefghij);
int v9 = sizeof(abcde);
int v10 = sizeof(abf);
int v11 = sizeof(xyw);
int v12 = sizeof(ABCDEFGH);
int w1 = sizeof(countr);
int w2 = sizeof(countr + countr);
int c1 = sizeof(funx(1));
int c2 = sizeof(fnuc(1));
int c3 = sizeof(fooo1(1));
int c4 = sizeof(strlem("a"));
struct S { int abcdefgh; int abcd; int bar; struct { int inner; }; } s, *ps;
int m1 = sizeof(s.abcXYZgh);
int m2 = sizeof(s.abcdX);
int m3 = sizeof(s.abcdefg);
int m4 = sizeof(s.abc);
int m5 = sizeof(s.ab);
int m6 = sizeof(s.baz);
int m7 = sizeof(ps->Bar);
int m8 = sizeof(s.innr);
typedef __typeof__(s.baz) T1; typedef struct Z T1;
int o1 = __builtin_offsetof(struct S, abcdX);
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:16:17: error: use of undeclared identifier 'fooo'; did you mean 'foo'?
// CHECK-NEXT: {{.*}}.c:14:5: note: 'foo' declared here
// CHECK-NEXT: {{.*}}.c:17:17: error: use of undeclared identifier 'fo'
// CHECK-NEXT: {{.*}}.c:18:17: error: use of undeclared identifier 'Foo'; did you mean 'foo'?
// CHECK-NEXT: {{.*}}.c:14:5: note: 'foo' declared here
// CHECK-NEXT: {{.*}}.c:19:17: error: use of undeclared identifier 'xyz'; did you mean 'xyzw'?
// CHECK-NEXT: {{.*}}.c:15:66: note: 'xyzw' declared here
// CHECK-NEXT: {{.*}}.c:20:17: error: use of undeclared identifier 'counte'
// CHECK-NEXT: {{.*}}.c:21:17: error: use of undeclared identifier 'cnt'; did you mean 'int'?
// CHECK-NEXT: {{.*}}.c:21:16: error: reference to overloaded function could not be resolved; did you mean to call it?
// CHECK-NEXT: {{.*}}.c:22:17: error: use of undeclared identifier 'intt'; did you mean 'int'?
// CHECK-NEXT: {{.*}}.c:22:16: error: reference to overloaded function could not be resolved; did you mean to call it?
// CHECK-NEXT: {{.*}}.c:23:17: error: use of undeclared identifier 'sizeoff'; did you mean 'sizeof'?
// CHECK-NEXT: {{.*}}.c:23:16: error: reference to overloaded function could not be resolved; did you mean to call it?
// CHECK-NEXT: {{.*}}.c:24:17: error: use of undeclared identifier 'a'
// CHECK-NEXT: {{.*}}.c:25:11: error: use of undeclared identifier 'cnt'
// CHECK-NEXT: {{.*}}.c:26:18: error: use of undeclared identifier 'Tintt'
// CHECK-NEXT: {{.*}}.c:27:11: error: use of undeclared identifier 'Alphaa'; did you mean 'Alpha'?
// CHECK-NEXT: {{.*}}.c:14:71: note: 'Alpha' declared here
// CHECK-NEXT: {{.*}}.c:28:18: error: use of undeclared identifier 'Sxx'
// CHECK-NEXT: {{.*}}.c:29:12: error: use of undeclared identifier 'cnt'; did you mean 'int'?
// CHECK-NEXT: {{.*}}.c:29:5: error: initializing 'int' with an expression of incompatible type '<overloaded function type>'
// CHECK-NEXT: {{.*}}.c:30:22: error: use of undeclared identifier 'cnt'
// CHECK-NEXT: {{.*}}.c:31:18: error: use of undeclared identifier 'cnt'
// CHECK-NEXT: {{.*}}.c:32:16: error: use of undeclared identifier 'cnt'; did you mean 'int'?
// CHECK-NEXT: {{.*}}.c:32:15: error: reference to overloaded function could not be resolved; did you mean to call it?
// CHECK-NEXT: {{.*}}.c:33:20: error: use of undeclared identifier 'cnt'; did you mean 'int'?
// CHECK-NEXT: {{.*}}.c:33:11: warning: '_Alignof' applied to an expression is a GNU extension
// CHECK-NEXT: {{.*}}.c:33:19: error: reference to overloaded function could not be resolved; did you mean to call it?
// CHECK-NEXT: {{.*}}.c:34:18: error: use of undeclared identifier 'intt'; did you mean 'int'?
// CHECK-NEXT: {{.*}}.c:34:18: error: expected expression
// CHECK-NEXT: {{.*}}.c:35:18: error: use of undeclared identifier 'voidd'; did you mean 'void'?
// CHECK-NEXT: {{.*}}.c:35:17: error: reference to overloaded function could not be resolved; did you mean to call it?
// CHECK-NEXT: {{.*}}.c:36:11: error: use of undeclared identifier 'sizof'; did you mean 'sizeof'?
// CHECK-NEXT: {{.*}}.c:36:16: error: expected expression
// CHECK-NEXT: {{.*}}.c:37:11: error: use of undeclared identifier 'statc'
// CHECK-NEXT: {{.*}}.c:38:17: error: use of undeclared identifier 'abcdefgX'; did you mean 'abcdefgh'?
// CHECK-NEXT: {{.*}}.c:15:5: note: 'abcdefgh' declared here
// CHECK-NEXT: {{.*}}.c:39:17: error: use of undeclared identifier 'abcdeXYh'; did you mean 'abcdefgh'?
// CHECK-NEXT: {{.*}}.c:15:5: note: 'abcdefgh' declared here
// CHECK-NEXT: {{.*}}.c:40:17: error: use of undeclared identifier 'abcXYZgh'; did you mean 'abcdefgh'?
// CHECK-NEXT: {{.*}}.c:15:5: note: 'abcdefgh' declared here
// CHECK-NEXT: {{.*}}.c:41:17: error: use of undeclared identifier 'abcXYZgX'
// CHECK-NEXT: {{.*}}.c:42:17: error: use of undeclared identifier 'aX'
// CHECK-NEXT: {{.*}}.c:43:17: error: use of undeclared identifier 'x1y2z'; did you mean 'x1y2z3'?
// CHECK-NEXT: {{.*}}.c:15:27: note: 'x1y2z3' declared here
// CHECK-NEXT: {{.*}}.c:44:17: error: use of undeclared identifier 'x1y2'; did you mean 'u12'?
// CHECK-NEXT: {{.*}}.c:27:5: note: 'u12' declared here
// CHECK-NEXT: {{.*}}.c:45:17: error: use of undeclared identifier 'abcdefghij'; did you mean 'abcdefgh'?
// CHECK-NEXT: {{.*}}.c:15:5: note: 'abcdefgh' declared here
// CHECK-NEXT: {{.*}}.c:46:17: error: use of undeclared identifier 'abcde'
// CHECK-NEXT: {{.*}}.c:47:18: error: use of undeclared identifier 'abf'
// CHECK-NEXT: {{.*}}.c:48:18: error: use of undeclared identifier 'xyw'; did you mean 'xyzw'?
// CHECK-NEXT: {{.*}}.c:15:66: note: 'xyzw' declared here
// CHECK-NEXT: {{.*}}.c:49:18: error: use of undeclared identifier 'ABCDEFGH'
// CHECK-NEXT: {{.*}}.c:50:17: error: use of undeclared identifier 'countr'
// CHECK-NEXT: {{.*}}.c:51:17: error: use of undeclared identifier 'countr'
// CHECK-NEXT: {{.*}}.c:51:26: error: use of undeclared identifier 'countr'
// CHECK-NEXT: {{.*}}.c:52:17: error: call to undeclared function 'funx'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:52:17: note: did you mean 'func'?
// CHECK-NEXT: {{.*}}.c:14:85: note: 'func' declared here
// CHECK-NEXT: {{.*}}.c:53:17: error: call to undeclared function 'fnuc'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:54:17: error: call to undeclared function 'fooo1'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:55:17: error: call to undeclared function 'strlem'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:57:19: error: no member named 'abcXYZgh' in 'struct S'
// CHECK-NEXT: {{.*}}.c:58:19: error: no member named 'abcdX' in 'struct S'; did you mean 'abcd'?
// CHECK-NEXT: {{.*}}.c:56:30: note: 'abcd' declared here
// CHECK-NEXT: {{.*}}.c:59:19: error: no member named 'abcdefg' in 'struct S'; did you mean 'abcdefgh'?
// CHECK-NEXT: {{.*}}.c:56:16: note: 'abcdefgh' declared here
// CHECK-NEXT: {{.*}}.c:60:19: error: no member named 'abc' in 'struct S'; did you mean 'abcd'?
// CHECK-NEXT: {{.*}}.c:56:30: note: 'abcd' declared here
// CHECK-NEXT: {{.*}}.c:61:19: error: no member named 'ab' in 'struct S'
// CHECK-NEXT: {{.*}}.c:62:19: error: no member named 'baz' in 'struct S'; did you mean 'bar'?
// CHECK-NEXT: {{.*}}.c:56:40: note: 'bar' declared here
// CHECK-NEXT: {{.*}}.c:63:21: error: no member named 'Bar' in 'struct S'; did you mean 'bar'?
// CHECK-NEXT: {{.*}}.c:56:40: note: 'bar' declared here
// CHECK-NEXT: {{.*}}.c:64:19: error: no member named 'innr' in 'struct S'; did you mean 'inner'?
// CHECK-NEXT: {{.*}}.c:56:58: note: 'inner' declared here
// CHECK-NEXT: {{.*}}.c:65:22: error: no member named 'baz' in 'struct S'; did you mean 'bar'?
// CHECK-NEXT: {{.*}}.c:56:40: note: 'bar' declared here
// CHECK-NEXT: {{.*}}.c:65:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (s.bar)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:65:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:66:10: error: no member named 'abcdX' in 'S'
// CHECK-NEXT: {{^}}END{{$}}
