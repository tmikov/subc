// The order of the diagnostics of uses in one declaration: what waits for its attributes comes when
// it is made, first what its declarator uses, then what its specifiers do. A typedef name that a
// statement starts with does not wait.
//
// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s

#define OLD __attribute__((deprecated))
typedef int Name OLD;
struct OLD Record { int m; };
enum OLD Enum { CONSTANT };
int old(int) OLD;

Name result(Name a, struct Record b);
// CHECK: {{^}}{{.*}}availability-order.check.c:[[@LINE-1]]:13: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-7]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-3]]:28: warning: 'Record' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-8]]:8: note: 'Record' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-5]]:1: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-11]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
Name (*nested(Name (*c)(Name d), Name e))(struct Record f);
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-1]]:15: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-14]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-3]]:25: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-16]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-5]]:34: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-18]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-7]]:50: warning: 'Record' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-19]]:8: note: 'Record' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-9]]:1: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-22]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
struct Record several, *second, third[CONSTANT + 1];
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-1]]:8: warning: 'Record' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-24]]:8: note: 'Record' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-3]]:8: warning: 'Record' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-26]]:8: note: 'Record' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-5]]:39: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-27]]:6: note: 'Enum' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-7]]:8: warning: 'Record' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-30]]:8: note: 'Record' has been explicitly marked deprecated here{{$}}
Name initialized = CONSTANT + sizeof(struct Record), next = CONSTANT;
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-1]]:20: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-32]]:6: note: 'Enum' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-3]]:45: warning: 'Record' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-35]]:8: note: 'Record' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-5]]:1: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-38]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-7]]:61: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-38]]:6: note: 'Enum' has been explicitly marked deprecated here{{$}}
Name divided = 1 / 0 + CONSTANT;
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-1]]:18: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-2]]:22: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-3]]:24: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-43]]:6: note: 'Enum' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-5]]:1: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-47]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
Name definition(Name a) { Name b = a; return b; }
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-1]]:17: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-50]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-3]]:1: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-52]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-5]]:27: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-54]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
Name marked[CONSTANT + 1] OLD, unmarked[CONSTANT + 1];
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-1]]:41: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-55]]:6: note: 'Enum' has been explicitly marked deprecated here{{$}}
void block(void) {
  Name first OLD, second;
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-1]]:3: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-61]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
  const Name third OLD, fourth;
  struct Record fifth = {CONSTANT};
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-1]]:10: warning: 'Record' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-64]]:8: note: 'Record' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-3]]:26: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-65]]:6: note: 'Enum' has been explicitly marked deprecated here{{$}}
  sizeof(struct { Name a; int b[sizeof(struct Record)]; });
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-1]]:19: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-70]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-3]]:47: warning: 'Record' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-71]]:8: note: 'Record' has been explicitly marked deprecated here{{$}}
  for (Name i = CONSTANT; i < CONSTANT; i += CONSTANT)
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-1]]:8: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-75]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-3]]:17: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-75]]:6: note: 'Enum' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-5]]:31: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-77]]:6: note: 'Enum' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-7]]:46: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-79]]:6: note: 'Enum' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-14]]:3: warning: expression result unused{{$}}
    ;
}

// Another declaration within the specifiers, and within a list of parameters.
struct Outer {
  Name a;
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-1]]:3: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-90]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
  struct Inner { Name b; int c[CONSTANT + 1]; } d, e;
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-1]]:18: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-93]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-3]]:32: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-93]]:6: note: 'Enum' has been explicitly marked deprecated here{{$}}
  Name f : sizeof(Name), g;
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-1]]:19: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-98]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-3]]:3: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-100]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
} outer = {CONSTANT}, another;
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-1]]:12: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-101]]:6: note: 'Enum' has been explicitly marked deprecated here{{$}}
enum { A = CONSTANT, B = sizeof(enum { C = CONSTANT }), D = CONSTANT } ofEnum = CONSTANT;
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-1]]:44: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-104]]:6: note: 'Enum' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-3]]:12: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-106]]:6: note: 'Enum' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-5]]:61: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-108]]:6: note: 'Enum' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-7]]:81: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-110]]:6: note: 'Enum' has been explicitly marked deprecated here{{$}}
enum { E = CONSTANT, F } OLD;
enum { G = CONSTANT, H OLD = CONSTANT } ofAnother OLD = CONSTANT;
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-1]]:12: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-114]]:6: note: 'Enum' has been explicitly marked deprecated here{{$}}
int parameters(int a[sizeof(Name)], int (*b)(int c[sizeof(struct Record)])) OLD;
int parameters2(int a[sizeof(Name)], int (*b)(int c[sizeof(struct Record)]));
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-1]]:30: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-120]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-3]]:67: warning: 'Record' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-121]]:8: note: 'Record' has been explicitly marked deprecated here{{$}}

// The object made is what counts: its members' names in a list, its attributes, the function.
struct Members { int m OLD; int n __attribute__((unavailable)); } members OLD = {CONSTANT};
void OLD inBody(void) { extern Name linked; int function(Name); Name own; }
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-1]]:32: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-128]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-3]]:58: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-130]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
extern int aliased(int) __attribute__((alias("old")));
int old(int a) { return a ? old(a - 1) : 0; }

// A warning that waits for the closing brace comes after those that do not.
int waiting(int i) {
  i = i++;
  old(i);
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-1]]:3: warning: 'old' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-136]]:14: note: 'old' has been explicitly marked deprecated here{{$}}
  i = 1 << 40;
  while (1)
    old(1);
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-1]]:5: warning: 'old' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-141]]:14: note: 'old' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-9]]:8: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-order.check.c:[[@LINE-6]]:9: warning: shift count >= width of type{{$}}
}
// CHECK-NEXT: END
