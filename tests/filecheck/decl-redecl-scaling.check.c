// RUN: { t=$(mktemp "${TMPDIR:-/tmp}/subc-scaling-XXXXXX"); { yes 'void f(void);' | head -n 20000; echo 'void f(void) {}'; echo 'void f(void) {}'; yes 'int x;' | head -n 20000; yes 'void g(int) __attribute__((overloadable));' | head -n 20000; echo 'void g(float) __attribute__((overloadable));'; echo 'void g(int);'; yes 'extern int y;' | head -n 20000; echo 'int y;'; echo 'static int y;'; printf 'typedef int A'; yes '[1]' | head -n 20000 | tr -d '\n'; echo ';'; echo '_Static_assert(sizeof(A) == 4, "");'; echo 'void v;'; yes 'int v;' | head -n 160000; } > "$t.c"; echo BEGIN; %subc -fsyntax-only "$t.c" 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo END; rm -f "$t" "$t.c"; } | %filecheck %s

// Redeclarations and nested derivations in linear time, within the runner's time limit: 20000
// declarations of a function then two definitions, 20000 tentative definitions of an object,
// 20000 declarations of one function of an overload set, 20000 `extern` declarations of an
// object, a typedef of 20000 nested arrays, and 160000 declarations of an object after an invalid
// first one. Each redeclaration finds what it needs on the first declaration (Clang 18 takes 24 s
// on the parts before the last; walks would take minutes).

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:20002:6: error: redefinition of 'f'
// CHECK-NEXT: {{.*}}.c:20001:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:60004:6: error: redeclaration of 'g' must have the 'overloadable' attribute
// CHECK-NEXT: {{.*}}.c:60002:6: note: previous overload of function is here
// CHECK-NEXT: {{.*}}.c:80006:12: error: static declaration of 'y' follows non-static declaration
// CHECK-NEXT: {{.*}}.c:80005:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:80009:6: error: variable has incomplete type 'void'
// CHECK-NEXT: {{^}}END{{$}}
