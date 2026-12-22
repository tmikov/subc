// RUN: { o() { echo "== $1"; shift; %subc -fsyntax-only -ferror-limit=0 --target=x86_64-linux-gnu "$@" 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: |^(warning|error|note): '; }; echo BEGIN; o "default" -DX= %s; o "-pedantic" -DX= -pedantic %s; o "-pedantic-errors" -DX= -pedantic-errors %s; o "__extension__" -DX=__extension__ -pedantic %s; o "system header" -DX= -pedantic -isystem %S %S/Inputs/ext/binary-sys.c; echo END; } | %filecheck %s
// Binary integer constants (GNU): silent by default, Clang's warning under -pedantic (an error
// under -pedantic-errors) at the constant, in #if, through a macro, silent in __extension__.

X int b1 = 0b111;
X int b2 = 0B1u;
X unsigned long long b3 = 0b1ULL;
#if 0b1
int b4;
#endif
#if 0 && 0b1
#elif 1 || 0b11
#endif
#if 0
int skipped = 0b1;
#elif 0b10
#endif
#define M 0b11
X int b5 = M;
#define F(x) x
X int b6 = F(0b1);
X int b7 = sizeof(0b1) + _Generic(1, int: 1, default: 0b1);
X int b8[0b11];
_Static_assert(__extension__ 0b1 + 0b1, "");
#pragma pack(0b10)
struct S { X int bf : 0b1; } __attribute__((aligned(0b100)));

// CHECK: BEGIN
// CHECK-NEXT: == default
// CHECK-NEXT: == -pedantic
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-26]]:12: warning: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-26]]:12: warning: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-26]]:27: warning: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-26]]:5: warning: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-24]]:10: warning: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-24]]:12: warning: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-21]]:7: warning: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-19]]:12: warning: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-21]]:11: note: expanded from macro 'M'
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-19]]:14: warning: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-19]]:19: warning: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-20]]:55: warning: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-20]]:10: warning: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-20]]:36: warning: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-20]]:14: warning: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-20]]:23: warning: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-21]]:53: warning: binary integer literals are a GNU extension
// CHECK-NEXT: == -pedantic-errors
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-44]]:12: error: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-44]]:12: error: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-44]]:27: error: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-44]]:5: error: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-42]]:10: error: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-42]]:12: error: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-39]]:7: error: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-37]]:12: error: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-39]]:11: note: expanded from macro 'M'
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-37]]:14: error: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-37]]:19: error: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-38]]:55: error: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-38]]:10: error: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-38]]:36: error: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-38]]:14: error: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-38]]:23: error: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-39]]:53: error: binary integer literals are a GNU extension
// CHECK-NEXT: == __extension__
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-56]]:10: warning: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-56]]:12: warning: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-53]]:7: warning: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-46]]:36: warning: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-46]]:14: warning: binary integer literals are a GNU extension
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-46]]:53: warning: binary integer literals are a GNU extension
// CHECK-NEXT: == system header
// CHECK-NEXT: {{.*}}binary-sys.c:2:10: warning: the current #pragma pack alignment value is modified in the included file
// CHECK-NEXT: {{.*}}ext-binary.check.c:[[@LINE-50]]:9: note: previous '#pragma pack' directive that modifies alignment is here
// CHECK-NEXT: END
