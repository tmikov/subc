// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -w -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// `#pragma pack` in a body: applied wherever a statement may start.
// clang-format off
int i;
// Before a statement; the value stays after the body.
void a01(void) {
#pragma pack(1)
  i = 1;
}
struct A { char c; int i; }; _Static_assert(sizeof(struct A) == 5, "");
// Between `if (i)` or `else` and its statement, which is still wanted.
void a02(void) {
  if (i)
#pragma pack(4)
    i = 1;
  else
#pragma pack(2)
    i = 2;
}
struct B { char c; int i; }; _Static_assert(sizeof(struct B) == 6, "");
void a03(void) {
  if (i)
#pragma pack(4)
}
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:1: error: expected statement{{$}}
// Before the `}`.
void a04(void) {
  { i = 1;
#pragma pack(1)
  }
#pragma pack(push, 2)
}
struct C { char c; int i; }; _Static_assert(sizeof(struct C) == 6, "");
#pragma pack(pop)
struct D { char c; int i; }; _Static_assert(sizeof(struct D) == 5, "");
// In an expression it ends the statement, and is applied before the next one.
void a05(void) {
  i = 1
#pragma pack(4)
  + 2;
}
struct E { char c; double d; }; _Static_assert(sizeof(struct E) == 12, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:8: error: expected ';' after expression{{$}}
// In parentheses it is skipped, and not applied.
void a06(void) {
  i = (1
#pragma pack(1)
  + 2);
}
struct F { char c; double d; }; _Static_assert(sizeof(struct F) == 12, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:9: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:7: note: to match this '('{{$}}
// Between `do` and its statement, and after it, where no statement may start.
void a07(void) {
  do
#pragma pack(1)
    i = 1;
#pragma pack(2)
  while (i);
}
struct G { char c; double d; }; _Static_assert(sizeof(struct G) == 9, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:9: error: expected 'while' in do/while loop{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:3: note: to match this 'do'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
