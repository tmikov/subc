// Uses in an expression that Clang builds twice are reported twice: that of a `sizeof` whose type
// has a variable size, and the elements of a GNU range. One that is selected or not is built once.
//
// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s

#define OLD __attribute__((deprecated))
typedef int Name OLD;
struct OLD Record { int m; };
enum { CONSTANT OLD = 1 };
struct Members { int m OLD; int n[2]; };
extern int object OLD;
int old(int) OLD;

void sizes(int n, int vla[n][n], struct Members *p) {
  (void)sizeof(vla[old(n)]);
// CHECK: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-1]]:20: warning: 'old' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-5]]:14: note: 'old' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-3]]:20: warning: 'old' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-7]]:14: note: 'old' has been explicitly marked deprecated here{{$}}
  (void)sizeof(vla[p->m]);
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-1]]:23: warning: 'm' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-12]]:24: note: 'm' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-3]]:23: warning: 'm' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-14]]:24: note: 'm' has been explicitly marked deprecated here{{$}}
  (void)sizeof(vla[object + CONSTANT]);
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-1]]:20: warning: 'object' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-16]]:19: note: 'object' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-3]]:29: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-20]]:17: note: 'CONSTANT' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-5]]:20: warning: 'object' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-20]]:19: note: 'object' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-7]]:29: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-24]]:17: note: 'CONSTANT' has been explicitly marked deprecated here{{$}}
  (void)sizeof(vla[sizeof(Name)]);
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-1]]:27: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-29]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
  (void)sizeof(vla[(Name)1]);
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-1]]:21: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-32]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
  (void)sizeof(int[old(n)]);
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-1]]:20: warning: 'old' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-30]]:14: note: 'old' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-3]]:20: warning: 'old' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-32]]:14: note: 'old' has been explicitly marked deprecated here{{$}}
  (void)sizeof(p->m);
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-1]]:19: warning: 'm' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-37]]:24: note: 'm' has been explicitly marked deprecated here{{$}}
  __typeof__(vla[old(n)]) *copy;
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-1]]:18: warning: 'old' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-38]]:14: note: 'old' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-3]]:18: warning: 'old' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-40]]:14: note: 'old' has been explicitly marked deprecated here{{$}}
  int waits = sizeof(vla[old(n)]);
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-1]]:26: warning: 'old' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-43]]:14: note: 'old' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-3]]:26: warning: 'old' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-45]]:14: note: 'old' has been explicitly marked deprecated here{{$}}
  int silent OLD = sizeof(vla[old(n)]);
  extern struct Record record;
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-1]]:17: warning: 'Record' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-53]]:8: note: 'Record' has been explicitly marked deprecated here{{$}}
  (void)sizeof(vla[sizeof(__typeof__(record))]);
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-1]]:37: warning: 'Record' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-56]]:8: note: 'Record' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-3]]:37: warning: 'Record' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-58]]:8: note: 'Record' has been explicitly marked deprecated here{{$}}
  (void)sizeof(vla[sizeof(__typeof__(struct Record))]);
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-1]]:45: warning: 'Record' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-61]]:8: note: 'Record' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-3]]:27: warning: 'Record' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-63]]:8: note: 'Record' has been explicitly marked deprecated here{{$}}
  // A range in such an operand.
  (void)sizeof(vla[((struct Members[3]){[0 ... 2].m = 1})[0].n[0]]);
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-1]]:51: warning: 'm' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-65]]:24: note: 'm' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-3]]:51: warning: 'm' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-67]]:24: note: 'm' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-5]]:51: warning: 'm' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-69]]:24: note: 'm' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-7]]:51: warning: 'm' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-71]]:24: note: 'm' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-9]]:51: warning: 'm' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-73]]:24: note: 'm' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-11]]:51: warning: 'm' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-75]]:24: note: 'm' has been explicitly marked deprecated here{{$}}
  (void)sizeof(vla[((int[2]){[0 ... 1] = CONSTANT})[0]]);
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-1]]:42: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-79]]:17: note: 'CONSTANT' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-3]]:42: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-81]]:17: note: 'CONSTANT' has been explicitly marked deprecated here{{$}}
}

struct Members ranges[4] = {[0 ... 2].m = CONSTANT, [3] = {1, {CONSTANT}}};
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-1]]:43: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-86]]:17: note: 'CONSTANT' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-3]]:64: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-88]]:17: note: 'CONSTANT' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-5]]:39: warning: 'm' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-89]]:24: note: 'm' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-7]]:39: warning: 'm' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-91]]:24: note: 'm' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-9]]:39: warning: 'm' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-93]]:24: note: 'm' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-11]]:60: warning: 'm' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-95]]:24: note: 'm' has been explicitly marked deprecated here{{$}}
struct Members bracedRange[4] = {[1 ... 3] = {.m = CONSTANT}};
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-1]]:52: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-99]]:17: note: 'CONSTANT' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-3]]:48: warning: 'm' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-100]]:24: note: 'm' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-5]]:48: warning: 'm' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-102]]:24: note: 'm' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-7]]:48: warning: 'm' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-104]]:24: note: 'm' has been explicitly marked deprecated here{{$}}
int numbers[4] = {[0 ... 3] = CONSTANT};
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-1]]:31: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-108]]:17: note: 'CONSTANT' has been explicitly marked deprecated here{{$}}
struct Members silentRange[4] OLD = {[0 ... 2].m = CONSTANT};
void block(void) {
  struct Members inBlock[3] = {[0 ... 2].m = object};
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-1]]:46: warning: 'object' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-111]]:19: note: 'object' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-3]]:42: warning: 'm' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-114]]:24: note: 'm' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-5]]:42: warning: 'm' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-116]]:24: note: 'm' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-7]]:42: warning: 'm' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-118]]:24: note: 'm' has been explicitly marked deprecated here{{$}}
}

int selected = _Generic(object, int: CONSTANT, char: sizeof(Name), default: old(1));
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-1]]:25: warning: 'object' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-122]]:19: note: 'object' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-3]]:38: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-126]]:17: note: 'CONSTANT' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-5]]:61: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-130]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-7]]:77: warning: 'old' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-127]]:14: note: 'old' has been explicitly marked deprecated here{{$}}
int chosen = __builtin_choose_expr(CONSTANT, CONSTANT, sizeof(Name));
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-1]]:36: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-133]]:17: note: 'CONSTANT' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-3]]:46: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-135]]:17: note: 'CONSTANT' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-5]]:63: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-139]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
void unevaluated(int n) {
  if (0)
    old(1);
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-1]]:5: warning: 'old' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-139]]:14: note: 'old' has been explicitly marked deprecated here{{$}}
  (void)(1 || old(CONSTANT));
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-1]]:15: warning: 'old' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-142]]:14: note: 'old' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-3]]:19: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-147]]:17: note: 'CONSTANT' has been explicitly marked deprecated here{{$}}
  (void)__builtin_constant_p(old(1));
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-1]]:30: warning: 'old' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-repeated.check.c:[[@LINE-147]]:14: note: 'old' has been explicitly marked deprecated here{{$}}
}
// CHECK-NEXT: END
