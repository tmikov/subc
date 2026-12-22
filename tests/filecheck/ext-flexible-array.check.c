// RUN: { o() { echo "== $1"; shift; %subc -fsyntax-only -ferror-limit=0 --target=x86_64-linux-gnu "$@" 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: |^(warning|error|note): '; }; echo BEGIN; o "default" -DX= %s; o "-pedantic" -DX= -pedantic %s; o "-pedantic-errors" -DX= -pedantic-errors %s; o "__extension__" -DX=__extension__ -pedantic %s; o "system header" -DX= -pedantic -isystem %S %S/Inputs/ext/flexible-array-sys.c; echo END; } | %filecheck %s
// A structure ending in a flexible array member inside another: an extension where it ends the
// outer one or is an array element, a default warning where it does not end it (GNU).

struct F { int n; int a[]; };
X struct S1 { int x; struct F f; };
X struct S2 { struct F f; int x; };
X struct F a1[2];
X extern struct F a2[];
X typedef struct F T[2];
X union U1 { struct F f; int x; };
X struct S3 { union U1 u; int y; };
X union U1 a3[2];
X struct S4 { struct F f; };
X struct S5 { struct S4 s; int y; };
X union U2 { int n; int a[]; };
X struct S6 { int a[]; };
X struct S7 { int : 3; int a[]; };
X union U3 { int a[]; };
X struct S8 { int a[]; int n; };
struct G { int n; int a[]; };
X struct G g1 = {1, {2, 3}};
X struct G g2 = {1, {}};
X struct G g3 = {1, 2, 3};
X struct G g4 = {.a = {2}};
struct H { int n; char a[]; };
X struct H h1 = {1, "ab"};
X struct S4 s4 = {{1, {2}}};
X int sz = sizeof(struct G);

// CHECK: BEGIN
// CHECK-NEXT: == default
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-26]]:24: warning: field 'f' with variable sized type 'struct F' not at the end of a struct or class is a GNU extension
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-22]]:24: warning: field 'u' with variable sized type 'union U1' not at the end of a struct or class is a GNU extension
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-20]]:25: warning: field 's' with variable sized type 'struct S4' not at the end of a struct or class is a GNU extension
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-20]]:25: error: flexible array member 'a' in a union is not allowed
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-20]]:19: error: flexible array member 'a' not allowed in otherwise empty struct
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-20]]:28: error: flexible array member 'a' not allowed in otherwise empty struct
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-20]]:18: error: flexible array member 'a' in a union is not allowed
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-20]]:19: error: flexible array member 'a' with type 'int[]' is not at the end of struct
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-21]]:28: note: next field declaration is here
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-14]]:23: error: initialization of flexible array member is not allowed
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-38]]:23: note: initialized flexible array member 'a' is here
// CHECK-NEXT: == -pedantic
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-39]]:31: warning: 'f' may not be nested in a struct due to flexible array member
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-39]]:24: warning: field 'f' with variable sized type 'struct F' not at the end of a struct or class is a GNU extension
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-39]]:14: warning: 'struct F' may not be used as an array element due to flexible array member
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-39]]:21: warning: 'struct F' may not be used as an array element due to flexible array member
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-39]]:21: warning: 'struct F' may not be used as an array element due to flexible array member
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-38]]:24: warning: field 'u' with variable sized type 'union U1' not at the end of a struct or class is a GNU extension
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-38]]:14: warning: 'union U1' may not be used as an array element due to flexible array member
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-38]]:24: warning: 'f' may not be nested in a struct due to flexible array member
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-38]]:25: warning: field 's' with variable sized type 'struct S4' not at the end of a struct or class is a GNU extension
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-38]]:25: error: flexible array member 'a' in a union is not allowed
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-38]]:19: error: flexible array member 'a' not allowed in otherwise empty struct
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-38]]:28: error: flexible array member 'a' not allowed in otherwise empty struct
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-38]]:18: error: flexible array member 'a' in a union is not allowed
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-38]]:19: error: flexible array member 'a' with type 'int[]' is not at the end of struct
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-39]]:28: note: next field declaration is here
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-38]]:21: warning: flexible array initialization is a GNU extension
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-40]]:23: note: initialized flexible array member 'a' is here
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-39]]:21: warning: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-40]]:21: warning: flexible array initialization is a GNU extension
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-43]]:23: note: initialized flexible array member 'a' is here
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-42]]:21: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-42]]:21: warning: flexible array initialization is a GNU extension
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-46]]:23: note: initialized flexible array member 'a' is here
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-43]]:23: warning: flexible array initialization is a GNU extension
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-48]]:23: note: initialized flexible array member 'a' is here
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-43]]:21: warning: flexible array initialization is a GNU extension
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-45]]:24: note: initialized flexible array member 'a' is here
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-44]]:23: error: initialization of flexible array member is not allowed
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-68]]:23: note: initialized flexible array member 'a' is here
// CHECK-NEXT: == -pedantic-errors
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-69]]:31: error: 'f' may not be nested in a struct due to flexible array member
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-69]]:24: error: field 'f' with variable sized type 'struct F' not at the end of a struct or class is a GNU extension
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-69]]:14: error: 'struct F' may not be used as an array element due to flexible array member
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-69]]:21: error: 'struct F' may not be used as an array element due to flexible array member
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-69]]:21: error: 'struct F' may not be used as an array element due to flexible array member
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-68]]:24: error: field 'u' with variable sized type 'union U1' not at the end of a struct or class is a GNU extension
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-68]]:14: error: 'union U1' may not be used as an array element due to flexible array member
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-68]]:24: error: 'f' may not be nested in a struct due to flexible array member
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-68]]:25: error: field 's' with variable sized type 'struct S4' not at the end of a struct or class is a GNU extension
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-68]]:25: error: flexible array member 'a' in a union is not allowed
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-68]]:19: error: flexible array member 'a' not allowed in otherwise empty struct
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-68]]:28: error: flexible array member 'a' not allowed in otherwise empty struct
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-68]]:18: error: flexible array member 'a' in a union is not allowed
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-68]]:19: error: flexible array member 'a' with type 'int[]' is not at the end of struct
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-69]]:28: note: next field declaration is here
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-68]]:21: error: flexible array initialization is a GNU extension
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-70]]:23: note: initialized flexible array member 'a' is here
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-69]]:21: error: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-70]]:21: error: flexible array initialization is a GNU extension
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-73]]:23: note: initialized flexible array member 'a' is here
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-72]]:21: error: zero size arrays are an extension
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-72]]:21: error: flexible array initialization is a GNU extension
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-76]]:23: note: initialized flexible array member 'a' is here
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-73]]:23: error: flexible array initialization is a GNU extension
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-78]]:23: note: initialized flexible array member 'a' is here
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-73]]:21: error: flexible array initialization is a GNU extension
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-75]]:24: note: initialized flexible array member 'a' is here
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-74]]:23: error: initialization of flexible array member is not allowed
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-98]]:23: note: initialized flexible array member 'a' is here
// CHECK-NEXT: == __extension__
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-98]]:24: warning: field 'f' with variable sized type 'struct F' not at the end of a struct or class is a GNU extension
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-94]]:24: warning: field 'u' with variable sized type 'union U1' not at the end of a struct or class is a GNU extension
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-92]]:25: warning: field 's' with variable sized type 'struct S4' not at the end of a struct or class is a GNU extension
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-92]]:25: error: flexible array member 'a' in a union is not allowed
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-92]]:19: error: flexible array member 'a' not allowed in otherwise empty struct
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-92]]:28: error: flexible array member 'a' not allowed in otherwise empty struct
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-92]]:18: error: flexible array member 'a' in a union is not allowed
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-92]]:19: error: flexible array member 'a' with type 'int[]' is not at the end of struct
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-93]]:28: note: next field declaration is here
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-86]]:23: error: initialization of flexible array member is not allowed
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-110]]:23: note: initialized flexible array member 'a' is here
// CHECK-NEXT: == system header
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-101]]:25: error: flexible array member 'a' in a union is not allowed
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-101]]:19: error: flexible array member 'a' not allowed in otherwise empty struct
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-101]]:28: error: flexible array member 'a' not allowed in otherwise empty struct
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-101]]:18: error: flexible array member 'a' in a union is not allowed
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-101]]:19: error: flexible array member 'a' with type 'int[]' is not at the end of struct
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-102]]:28: note: next field declaration is here
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-95]]:23: error: initialization of flexible array member is not allowed
// CHECK-NEXT: {{.*}}ext-flexible-array.check.c:[[@LINE-119]]:23: note: initialized flexible array member 'a' is here
// CHECK-NEXT: END
