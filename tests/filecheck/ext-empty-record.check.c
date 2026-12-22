// RUN: { o() { echo "== $1"; shift; %subc -fsyntax-only -ferror-limit=0 --target=x86_64-linux-gnu "$@" 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: |^(warning|error|note): '; }; echo BEGIN; o "default" -DX= %s; o "-pedantic" -DX= -pedantic %s; o "-pedantic-errors" -DX= -pedantic-errors %s; o "__extension__" -DX=__extension__ -pedantic %s; o "system header" -DX= -pedantic -isystem %S %S/Inputs/ext/empty-record-sys.c; echo END; } | %filecheck %s
// Empty structures and unions and ones without named members (GNU).

X struct E1 {};
X union E2 {};
X struct E3 {} x;
X struct S1 { int a; struct {} e; };
X struct E4 { int : 3; };
X union E5 { int : 0; };
X struct E6 { ; };
struct E7 {};
X int s = sizeof(struct E7);
X struct E8 { _Static_assert(1, ""); };
X struct S2 { int a;; };
X struct S3 { ; int a; };
X struct S4 { int a };

// CHECK: BEGIN
// CHECK-NEXT: == default
// CHECK-NEXT: {{.*}}ext-empty-record.check.c:[[@LINE-4]]:20: warning: expected ';' at end of declaration list
// CHECK-NEXT: == -pedantic
// CHECK-NEXT: {{.*}}ext-empty-record.check.c:[[@LINE-18]]:3: warning: empty struct is a GNU extension
// CHECK-NEXT: {{.*}}ext-empty-record.check.c:[[@LINE-18]]:3: warning: empty union is a GNU extension
// CHECK-NEXT: {{.*}}ext-empty-record.check.c:[[@LINE-18]]:3: warning: empty struct is a GNU extension
// CHECK-NEXT: {{.*}}ext-empty-record.check.c:[[@LINE-18]]:22: warning: empty struct is a GNU extension
// CHECK-NEXT: {{.*}}ext-empty-record.check.c:[[@LINE-18]]:3: warning: struct without named members is a GNU extension
// CHECK-NEXT: {{.*}}ext-empty-record.check.c:[[@LINE-18]]:3: warning: union without named members is a GNU extension
// CHECK-NEXT: {{.*}}ext-empty-record.check.c:[[@LINE-18]]:15: warning: extra ';' inside a struct
// CHECK-NEXT: {{.*}}ext-empty-record.check.c:[[@LINE-19]]:3: warning: empty struct is a GNU extension
// CHECK-NEXT: {{.*}}ext-empty-record.check.c:[[@LINE-19]]:1: warning: empty struct is a GNU extension
// CHECK-NEXT: {{.*}}ext-empty-record.check.c:[[@LINE-18]]:3: warning: empty struct is a GNU extension
// CHECK-NEXT: {{.*}}ext-empty-record.check.c:[[@LINE-18]]:21: warning: extra ';' inside a struct
// CHECK-NEXT: {{.*}}ext-empty-record.check.c:[[@LINE-18]]:15: warning: extra ';' inside a struct
// CHECK-NEXT: {{.*}}ext-empty-record.check.c:[[@LINE-18]]:20: warning: expected ';' at end of declaration list
// CHECK-NEXT: == -pedantic-errors
// CHECK-NEXT: {{.*}}ext-empty-record.check.c:[[@LINE-32]]:3: error: empty struct is a GNU extension
// CHECK-NEXT: {{.*}}ext-empty-record.check.c:[[@LINE-32]]:3: error: empty union is a GNU extension
// CHECK-NEXT: {{.*}}ext-empty-record.check.c:[[@LINE-32]]:3: error: empty struct is a GNU extension
// CHECK-NEXT: {{.*}}ext-empty-record.check.c:[[@LINE-32]]:22: error: empty struct is a GNU extension
// CHECK-NEXT: {{.*}}ext-empty-record.check.c:[[@LINE-32]]:3: error: struct without named members is a GNU extension
// CHECK-NEXT: {{.*}}ext-empty-record.check.c:[[@LINE-32]]:3: error: union without named members is a GNU extension
// CHECK-NEXT: {{.*}}ext-empty-record.check.c:[[@LINE-32]]:15: error: extra ';' inside a struct
// CHECK-NEXT: {{.*}}ext-empty-record.check.c:[[@LINE-33]]:3: error: empty struct is a GNU extension
// CHECK-NEXT: {{.*}}ext-empty-record.check.c:[[@LINE-33]]:1: error: empty struct is a GNU extension
// CHECK-NEXT: {{.*}}ext-empty-record.check.c:[[@LINE-32]]:3: error: empty struct is a GNU extension
// CHECK-NEXT: {{.*}}ext-empty-record.check.c:[[@LINE-32]]:21: error: extra ';' inside a struct
// CHECK-NEXT: {{.*}}ext-empty-record.check.c:[[@LINE-32]]:15: error: extra ';' inside a struct
// CHECK-NEXT: {{.*}}ext-empty-record.check.c:[[@LINE-32]]:20: error: expected ';' at end of declaration list
// CHECK-NEXT: == __extension__
// CHECK-NEXT: {{.*}}ext-empty-record.check.c:[[@LINE-39]]:1: warning: empty struct is a GNU extension
// CHECK-NEXT: {{.*}}ext-empty-record.check.c:[[@LINE-35]]:20: warning: expected ';' at end of declaration list
// CHECK-NEXT: == system header
// CHECK-NEXT: END
