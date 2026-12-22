// RUN: { o() { echo "== $1"; shift; %subc -fsyntax-only -ferror-limit=0 --target=x86_64-linux-gnu "$@" 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: |^(warning|error|note): '; }; echo BEGIN; o "default" -DX= %s; o "-pedantic" -DX= -pedantic %s; o "-pedantic-errors" -DX= -pedantic-errors %s; o "__extension__" -DX=__extension__ -pedantic %s; o "system header" -DX= -pedantic -isystem %S %S/Inputs/ext/attributes-sys.c; echo END; } | %filecheck %s
// GNU attribute lists in every position: silent, but where Clang warns that one is ignored.

X __attribute__((unused)) int a1;
X static __attribute__((unused)) int a2;
X int __attribute__((unused)) a3;
X int * __attribute__((unused)) a4;
X int (__attribute__((unused)) *a5)(void);
X int a6 __attribute__((unused));
X int a7 __attribute__((unused)) = 1;
X int a8, __attribute__((unused)) a9;
X struct __attribute__((packed)) S1 { char c; int i; };
X struct S2 { char c; int i; } __attribute__((packed));
X union __attribute__((packed)) U1 { char c; int i; };
X union U2 { char c; int i; } __attribute__((packed));
X enum __attribute__((packed)) E1 { A1 };
X enum E2 { A2 } __attribute__((packed));
X struct S3 { __attribute__((aligned(8))) int i; };
X struct S4 { int __attribute__((aligned(8))) i; };
X struct S5 { int i __attribute__((aligned(8))); };
X struct S6 { int i : 3 __attribute__((packed)); };
X enum { A3 __attribute__((unused)) = 1 };
X void f1(__attribute__((unused)) int a);
X void f2(int a __attribute__((unused)));
X void f3(int * __attribute__((unused)) a);
X int s1 = sizeof(int __attribute__((unused)) *);
X int s2 = sizeof(__attribute__((unused)) int);
X int s3 = sizeof((int __attribute__((aligned(8))))1);
X __attribute__((unused)) static void f4(void) {}
X static void __attribute__((unused)) f5(void) {}
X static void f6(void) __attribute__((unused)) {}
X void (*p1)(void) __attribute__((noreturn));
X struct __attribute__((unused)) S7;
X typedef int T1 __attribute__((aligned(8)));
X typedef __attribute__((aligned(8))) int T2;
X int a10[2] __attribute__((aligned(16)));
X __attribute__((unused));
X int a11 __attribute__((no_such_attribute));
X int a12 __attribute__((noreturn));
X __attribute__((unused)) struct S8 { int a; };
X int a13 __attribute((unused));
X int a14 __attribute__(());
X enum __attribute__((packed)) E3;

// CHECK: BEGIN
// CHECK-NEXT: == default
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-21]]:38: warning: 'unused' attribute ignored when parsing type
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-21]]:34: warning: 'unused' attribute ignored when parsing type
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-21]]:39: warning: 'aligned' attribute ignored when parsing type
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-19]]:39: warning: GCC does not allow 'unused' attribute in this position on a function definition
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-13]]:26: warning: unknown attribute 'no_such_attribute' ignored
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-13]]:26: warning: 'noreturn' only applies to function types; type here is 'int'
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-13]]:18: warning: attribute 'unused' is ignored, place it after "struct" to apply attribute to type declaration
// CHECK-NEXT: == -pedantic
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-29]]:38: warning: 'unused' attribute ignored when parsing type
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-29]]:34: warning: 'unused' attribute ignored when parsing type
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-29]]:39: warning: 'aligned' attribute ignored when parsing type
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-27]]:39: warning: GCC does not allow 'unused' attribute in this position on a function definition
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-22]]:26: warning: extra ';' outside of a function
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-22]]:26: warning: unknown attribute 'no_such_attribute' ignored
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-22]]:26: warning: 'noreturn' only applies to function types; type here is 'int'
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-22]]:18: warning: attribute 'unused' is ignored, place it after "struct" to apply attribute to type declaration
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-20]]:32: warning: ISO C forbids forward references to 'enum' types
// CHECK-NEXT: == -pedantic-errors
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-39]]:38: warning: 'unused' attribute ignored when parsing type
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-39]]:34: warning: 'unused' attribute ignored when parsing type
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-39]]:39: warning: 'aligned' attribute ignored when parsing type
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-37]]:39: warning: GCC does not allow 'unused' attribute in this position on a function definition
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-32]]:26: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-32]]:26: warning: unknown attribute 'no_such_attribute' ignored
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-32]]:26: warning: 'noreturn' only applies to function types; type here is 'int'
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-32]]:18: warning: attribute 'unused' is ignored, place it after "struct" to apply attribute to type declaration
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-30]]:32: error: ISO C forbids forward references to 'enum' types
// CHECK-NEXT: == __extension__
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-49]]:38: warning: 'unused' attribute ignored when parsing type
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-49]]:34: warning: 'unused' attribute ignored when parsing type
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-49]]:39: warning: 'aligned' attribute ignored when parsing type
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-47]]:39: warning: GCC does not allow 'unused' attribute in this position on a function definition
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-42]]:3: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-42]]:26: warning: unknown attribute 'no_such_attribute' ignored
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-42]]:26: warning: 'noreturn' only applies to function types; type here is 'int'
// CHECK-NEXT: {{.*}}ext-attributes.check.c:[[@LINE-42]]:18: warning: attribute 'unused' is ignored, place it after "struct" to apply attribute to type declaration
// CHECK-NEXT: == system header
// CHECK-NEXT: END
