// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=aarch64-linux-gnu; o --target=arm64-apple-macos; o --target=x86_64-apple-macos; echo END; } | %filecheck %s

// Where `#pragma pack` applies, through the layout of the records after it: between external
// declarations, between members, among specifiers, while a function body is skipped (it
// applies), and while recovery skips a malformed declaration (it does not, as in Clang); and
// `#pragma pack(show)`, Clang's warning.
// clang-format off
void f1(void) {
#pragma pack(1)
}
struct S1 { char c; int i; };
_Static_assert(sizeof(struct S1) == 5, "applied in a skipped function body");
#pragma pack()
int a2 b2
#pragma pack(1)
;
struct S2 { char c; int i; };
_Static_assert(sizeof(struct S2) == 8, "not applied while a malformed declaration is skipped");
#pragma pack(show)
#pragma pack(push, 2)
#pragma pack(show)
struct S3 { char c; int i; };
struct S4 {
  char c;
#pragma pack(push, 1)
  int i;
#pragma pack(pop)
};
#pragma pack(pop)
#pragma pack(show)
_Static_assert(sizeof(struct S3) == 6 && sizeof(struct S4) == 6, "push and pop");
const
#pragma pack(1)
struct S5 { char c; int i; } s5;
#pragma pack()
_Static_assert(sizeof(struct S5) == 5, "among the specifiers");
#pragma pack(4)
struct S6 { char c; double d; struct { char e; long long f; } g; };
#pragma pack()
_Static_assert(sizeof(struct S6) == 24 && _Alignof(struct S6) == 4, "pack(4)");

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:14:7: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:19:9: warning: value of #pragma pack(show) == 8
// CHECK-NEXT: {{.*}}.c:21:9: warning: value of #pragma pack(show) == 2
// CHECK-NEXT: {{.*}}.c:30:9: warning: value of #pragma pack(show) == 8
// CHECK-NEXT: {{^}}== --target=aarch64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:14:7: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:19:9: warning: value of #pragma pack(show) == 8
// CHECK-NEXT: {{.*}}.c:21:9: warning: value of #pragma pack(show) == 2
// CHECK-NEXT: {{.*}}.c:30:9: warning: value of #pragma pack(show) == 8
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:14:7: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:19:9: warning: value of #pragma pack(show) == 8
// CHECK-NEXT: {{.*}}.c:21:9: warning: value of #pragma pack(show) == 2
// CHECK-NEXT: {{.*}}.c:30:9: warning: value of #pragma pack(show) == 8
// CHECK-NEXT: {{^}}== --target=x86_64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:14:7: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:19:9: warning: value of #pragma pack(show) == 8
// CHECK-NEXT: {{.*}}.c:21:9: warning: value of #pragma pack(show) == 2
// CHECK-NEXT: {{.*}}.c:30:9: warning: value of #pragma pack(show) == 8
// CHECK-NEXT: {{^}}END{{$}}
