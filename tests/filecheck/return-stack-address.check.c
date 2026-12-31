// The address of an object that is gone when the function returns it: Clang's warning, given at
// once at the name in the `return`, with a note for each `const` object whose initializer it goes
// through.
//
// RUN: { %subc --target=x86_64-linux-gnu -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s
// RUN: { %subc --target=arm64-apple-macos -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s

#define NULL ((void *)0)
#define ADDRESS(x) (&(x))
#define RETURN(x) return x
struct S { int a, m[3]; struct { int c; }; int bits : 3; } s;
struct P { int *p; };
union U { int *p; long l; };
typedef int *const ConstPointer;
typedef unsigned long Word;
int i;
int *take(int *);

int *object(void) { int x; return &x; }
// CHECK: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:36: warning: address of stack memory associated with local variable 'x' returned{{$}}
int *parameter(int x) { return &x; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:33: warning: address of stack memory associated with parameter 'x' returned{{$}}
int **adjusted(int a[]) { return &a; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:35: warning: address of stack memory associated with parameter 'a' returned{{$}}
int *constParameter(int *const p) { return p; }
int *array(void) { int a[3]; return a; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:37: warning: address of stack memory associated with local variable 'a' returned{{$}}
int *element(void) { int a[3]; return &a[1]; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:40: warning: address of stack memory associated with local variable 'a' returned{{$}}
int *swapped(void) { int a[3]; return &1[a]; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:42: warning: address of stack memory associated with local variable 'a' returned{{$}}
int *row(void) { int a[2][2]; return a[1]; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:38: warning: address of stack memory associated with local variable 'a' returned{{$}}
int (*whole(void))[3] { int a[3]; return &a; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:43: warning: address of stack memory associated with local variable 'a' returned{{$}}
int *variable(int n) { int a[n]; return a; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:41: warning: address of stack memory associated with local variable 'a' returned{{$}}
int *member(void) { struct S t; return &t.a; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:41: warning: address of stack memory associated with local variable 't' returned{{$}}
int *memberArray(void) { struct S t; return t.m; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:45: warning: address of stack memory associated with local variable 't' returned{{$}}
int *memberElement(void) { struct S t[2]; return &t[1].m[1]; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:51: warning: address of stack memory associated with local variable 't' returned{{$}}
int *anonymous(void) { struct S t; return &t.c; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:44: warning: address of stack memory associated with local variable 't' returned{{$}}
const char *text(void) { char b[] = "x"; return b; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:49: warning: address of stack memory associated with local variable 'b' returned{{$}}
int *sum(void) { int a[3]; return a + 1; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:35: warning: address of stack memory associated with local variable 'a' returned{{$}}
int *sumRight(void) { int a[3]; return 1 + a; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:44: warning: address of stack memory associated with local variable 'a' returned{{$}}
int *difference(void) { int a[3]; return a - 1; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:42: warning: address of stack memory associated with local variable 'a' returned{{$}}
int *cast(void) { int x; return (int *)(void *)&x; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:49: warning: address of stack memory associated with local variable 'x' returned{{$}}
void *converted(void) { int x; return &x; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:40: warning: address of stack memory associated with local variable 'x' returned{{$}}
char *other(void) { int x; return (char *)&x; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:44: warning: address of stack memory associated with local variable 'x' returned{{$}}
int integer(void) { int x; return (int)(long)&x; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:47: warning: address of stack memory associated with local variable 'x' returned{{$}}
int *integerSums(void) { int x; return i ? (int *)((long)&x + 1) : (int *)(1 + (long)&x); }
Word word(void) { int x; return (Word)&x; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:40: warning: address of stack memory associated with local variable 'x' returned{{$}}
int *back(void) { int x; return (int *)(Word)&x; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:47: warning: address of stack memory associated with local variable 'x' returned{{$}}
int *inParens(void) { int x; return ((&(x))); }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:41: warning: address of stack memory associated with local variable 'x' returned{{$}}
int *extension(void) { int x; return __extension__ &x; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:53: warning: address of stack memory associated with local variable 'x' returned{{$}}
int *comma(void) { int x; return (i = 0, &x); }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:43: warning: address of stack memory associated with local variable 'x' returned{{$}}
int *commaInside(void) { int x; return &(*(i = 0, &x)); }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:52: warning: address of stack memory associated with local variable 'x' returned{{$}}
int *both(void) { int x, y; return i ? &x : &y; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:41: warning: address of stack memory associated with local variable 'x' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:46: warning: address of stack memory associated with local variable 'y' returned{{$}}
int *one(void) { int x; return i ? &x : 0; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:37: warning: address of stack memory associated with local variable 'x' returned{{$}}
int *never(void) { int x; return 0 ? &x : 0; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:39: warning: address of stack memory associated with local variable 'x' returned{{$}}
int *nested(void) { int x, y, z; return i ? &x : i ? &y : &z; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:46: warning: address of stack memory associated with local variable 'x' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:55: warning: address of stack memory associated with local variable 'y' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-3]]:60: warning: address of stack memory associated with local variable 'z' returned{{$}}
int *arms(void) { int a[2], b[2]; return i ? a : b; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:46: warning: address of stack memory associated with local variable 'a' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:50: warning: address of stack memory associated with local variable 'b' returned{{$}}
struct S *chosenObject(void) { struct S t; return &*(i ? &t : &s); }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:59: warning: address of stack memory associated with local variable 't' returned{{$}}
int *through(void) { int x; return &*&x; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:39: warning: address of stack memory associated with local variable 'x' returned{{$}}
int *throughElement(void) { int a[2]; return &(&a[0])[1]; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:49: warning: address of stack memory associated with local variable 'a' returned{{$}}
int *throughArrow(void) { struct S t; return (&t)->m; }
int *selected(void) { int x; return _Generic(0, int: &x, default: &i); }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:55: warning: address of stack memory associated with local variable 'x' returned{{$}}
int *notSelected(void) { int x; return _Generic(0, int: &i, default: &x); }
int *chosen(void) { int x; return __builtin_choose_expr(1, &x, 0); }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:61: warning: address of stack memory associated with local variable 'x' returned{{$}}
int *unused(void) { int x; if (0) return &x; return 0; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:43: warning: address of stack memory associated with local variable 'x' returned{{$}}
int *afterReturn(void) { int x; return 0; return &x; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:51: warning: address of stack memory associated with local variable 'x' returned{{$}}
int *block(void) { { int x; { return &x; } } }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:39: warning: address of stack memory associated with local variable 'x' returned{{$}}
int *macro(void) { int x; RETURN(ADDRESS(x)); }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:42: warning: address of stack memory associated with local variable 'x' returned{{$}}
int (*function(void))(void) { int f(void); return f; }
int **pointer(void) { int *p; return &p; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:39: warning: address of stack memory associated with local variable 'p' returned{{$}}

int *isStatic(void) { static int x; return &x; }
int *isExtern(void) { extern int x; return &x; }
int *isGlobal(void) { return &s.a; }
int *value(void) { int x, *p = &x; return p; }
int *decayedParameter(int a[]) { return a; }
int *parameterElement(int a[]) { return &a[1]; }
int *arrow(void) { struct S t, *p = &t; return &p->a; }
int *assigned(void) { int x, *p; return p = &x; }
int *called(void) { int x; return take(&x); }
int *literal(void) { return (int[]){1, 2}; }
int *literalObject(void) { return &(int){1}; }
struct P structure(void) { int x; return (struct P){&x}; }
struct P object2(void) { int x; struct P p = {&x}; return p; }
const char *name(void) { return __func__; }
_Bool truth(void) { int a[3]; int x; return a[0] == x; }
double real(void) { int x; return (Word)&x; }
Word negated(void) { int x; return -(Word)&x; }
Word integerSum(void) { int x; return (Word)&x + 1; }
int logical(void) { int x; return !&x; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:37: warning: address of 'x' will always evaluate to 'true'{{$}}
int *binaryConditional(void) { int x; return &x ?: 0; }
int *binaryConditionalRight(void) { int x; return take(0) ?: &x; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:63: warning: address of stack memory associated with local variable 'x' returned{{$}}
void nothing(void) { int x; return (void)&x; }

int *followed(void) { int x; int *const p = &x; return p; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:56: warning: address of stack memory associated with local variable 'x' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:41: note: via initialization of variable 'p' here{{$}}
int *followedTwice(void) { int x; int *const p = &x; int *const q = p; return q; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:79: warning: address of stack memory associated with local variable 'x' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:65: note: via initialization of variable 'q' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-3]]:46: note: via initialization of variable 'p' here{{$}}
int *followedInParens(void) { int x; int *const p = (&x); return (p); }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:67: warning: address of stack memory associated with local variable 'x' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:49: note: via initialization of variable 'p' here{{$}}
int *followedSum(void) { int a[3]; int *const p = a; return p + 1; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:61: warning: address of stack memory associated with local variable 'a' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:47: note: via initialization of variable 'p' here{{$}}
int *followedInner(void) { int a[3]; int *const p = a + 1; return &p[1]; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:68: warning: address of stack memory associated with local variable 'a' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:49: note: via initialization of variable 'p' here{{$}}
int *followedAliased(void) { int x; ConstPointer p = &x; return p; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:65: warning: address of stack memory associated with local variable 'x' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:50: note: via initialization of variable 'p' here{{$}}
int *followedVolatile(void) { int x; int *const volatile p = &x; return p; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:73: warning: address of stack memory associated with local variable 'x' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:58: note: via initialization of variable 'p' here{{$}}
int *followedBraces(void) { int x; int *const p = {&x}; return p; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:64: warning: address of stack memory associated with local variable 'x' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:47: note: via initialization of variable 'p' here{{$}}
int followedWord(void) { int x; const Word p = (Word)&x; return p; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:65: warning: address of stack memory associated with local variable 'x' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:44: note: via initialization of variable 'p' here{{$}}
int *followedArms(void) { int x; int *const p = &x; return i ? p : p; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:64: warning: address of stack memory associated with local variable 'x' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:45: note: via initialization of variable 'p' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-3]]:68: warning: address of stack memory associated with local variable 'x' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-4]]:45: note: via initialization of variable 'p' here{{$}}
int *followedInArms(void) { int x, y; int *const p = i ? &x : &y; return i ? p : 0; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:78: warning: address of stack memory associated with local variable 'x' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:50: note: via initialization of variable 'p' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-3]]:78: warning: address of stack memory associated with local variable 'y' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-4]]:50: note: via initialization of variable 'p' here{{$}}
int *followedStatic(void) { static int x; int *const p = &x; return p; }
int *followedTwoWays(void) { int x; int *const p = &x; int *const q = i ? p : &x; return q; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:90: warning: address of stack memory associated with local variable 'x' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:67: note: via initialization of variable 'q' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-3]]:48: note: via initialization of variable 'p' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-4]]:90: warning: address of stack memory associated with local variable 'x' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-5]]:67: note: via initialization of variable 'q' here{{$}}
int *followedArray(void) { int x, y; int *const a[] = {&x, &y, [3] = &x}; return a[0]; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:82: warning: address of stack memory associated with local variable 'x' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:49: note: via initialization of variable 'a' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-3]]:82: warning: address of stack memory associated with local variable 'y' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-4]]:49: note: via initialization of variable 'a' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-5]]:82: warning: address of stack memory associated with local variable 'x' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-6]]:49: note: via initialization of variable 'a' here{{$}}
int *followedRange(void) { int x; int *const a[3] = {[0 ... 1] = &x}; return *a; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:79: warning: address of stack memory associated with local variable 'x' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:46: note: via initialization of variable 'a' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-3]]:79: warning: address of stack memory associated with local variable 'x' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-4]]:46: note: via initialization of variable 'a' here{{$}}
int *followedOrder(void) { int x, y; int *const a[2] = {[1] = &x, [0] = &y}; return a[i]; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:85: warning: address of stack memory associated with local variable 'y' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:49: note: via initialization of variable 'a' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-3]]:85: warning: address of stack memory associated with local variable 'x' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-4]]:49: note: via initialization of variable 'a' here{{$}}
int *followedMatrix(void) { int x, y; int *const a[2][2] = {{&x}, {0, &y}}; return a[1][1]; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:84: warning: address of stack memory associated with local variable 'x' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:50: note: via initialization of variable 'a' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-3]]:84: warning: address of stack memory associated with local variable 'y' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-4]]:50: note: via initialization of variable 'a' here{{$}}
int *const *followedArrayItself(void) { int x; int *const a[1] = {&x}; return a; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:79: warning: address of stack memory associated with local variable 'a' returned{{$}}
int *followedPointer(void) { int x; int *const p = &x; int *const *const q = &p; return *q; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:90: warning: address of stack memory associated with local variable 'x' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:74: note: via initialization of variable 'q' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-3]]:48: note: via initialization of variable 'p' here{{$}}
int *const *followedToConst(void) { int x; int *const p = &x; int *const *const q = &p; return q; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:96: warning: address of stack memory associated with local variable 'p' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:81: note: via initialization of variable 'q' here{{$}}
int *followedDeep(void) {
  int x;
  int *const p = &x;
  int *const *const q = &p;
  int *const *const *const r = &q;
  return i ? **r : *&**r;
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:16: warning: address of stack memory associated with local variable 'x' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-3]]:28: note: via initialization of variable 'r' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-5]]:21: note: via initialization of variable 'q' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-7]]:14: note: via initialization of variable 'p' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-5]]:24: warning: address of stack memory associated with local variable 'x' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-7]]:28: note: via initialization of variable 'r' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-9]]:21: note: via initialization of variable 'q' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-11]]:14: note: via initialization of variable 'p' here{{$}}
}
int *followedRead(void) { int x; int *const p = &x; return *&p; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:62: warning: address of stack memory associated with local variable 'x' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:45: note: via initialization of variable 'p' here{{$}}
int *followedArrowless(void) { int x; int *const p = &x; int *const q = *(i ? &p : &p); return q; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:96: warning: address of stack memory associated with local variable 'x' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:69: note: via initialization of variable 'q' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-3]]:50: note: via initialization of variable 'p' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-4]]:96: warning: address of stack memory associated with local variable 'x' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-5]]:69: note: via initialization of variable 'q' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-6]]:50: note: via initialization of variable 'p' here{{$}}
void *followedSelf(void) { void *const p = (void *)&p; return p; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:63: warning: address of stack memory associated with local variable 'p' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:40: note: via initialization of variable 'p' here{{$}}
void *followedSelfRead(void) { int x; void *const p = i ? p : &x; return p; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:74: warning: address of stack memory associated with local variable 'x' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:51: note: via initialization of variable 'p' here{{$}}
void *followedSelfDeep(void) { void *const p = *(void *const *)&p; return p; }

int *notConst(void) { int x; int *p = &x; const int *const *q = 0; return p; }
int *staticConst(void) { static int x; static int *const p = &x; return p; }
int *noInitializer(void) { int *const p; return p; }
int *constStructure(void) { int x; const struct P p = {&x}; return p.p; }
int *constUnion(void) { int x; const union U u = {&x}; return u.p; }
int *constCopied(void) { int x; int *q = &x; int *const p = q; return p; }
int *constAtomic(void) { int x; _Atomic(int *) const p = &x; return p; }
int *constArrayOfStructures(void) { int x; const struct P a[1] = {{&x}}; return a[0].p; }
int *constCall(void) { int x; int *const p = take(&x); return p; }
int *constWhole(void) { int x; struct P q = {&x}; const struct P p = q; return p.p; }

void *oneOfTwoRead(void) {
  int x, y;
  void *const q = &y;
  void *const p = i ? (void *)&x : (void *)&q;
  return *(void *const *)p;
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:26: warning: address of stack memory associated with local variable 'y' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-3]]:15: note: via initialization of variable 'p' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-5]]:15: note: via initialization of variable 'q' here{{$}}
}

int *hidden(void) {
  int x;
  int *const p = &x;
  { int *const p = &i; (void)p; }
  { int y; int *const p = &y; return p; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:38: warning: address of stack memory associated with local variable 'y' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:23: note: via initialization of variable 'p' here{{$}}
}
char *incompatible(void) { int x; return &x; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:42: warning: incompatible pointer types returning 'int *' from a function with result type 'char *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:43: warning: address of stack memory associated with local variable 'x' returned{{$}}
__attribute__((returns_nonnull)) int *nonNull(void) { int x; return i ? &x : 0; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:74: warning: address of stack memory associated with local variable 'x' returned{{$}}
// Bit-fields and structures read as something else, casts to a union.
struct Bits { long b : 64; long w; };
int *readAsBits(void) {
  int x;
  int *const p = &x;
  const struct Bits c = *(struct Bits *)&p;
  return i ? (int *)(long)c.b : (int *)(long)c.w;
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:46: warning: address of stack memory associated with local variable 'x' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-3]]:21: note: via initialization of variable 'c' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-5]]:14: note: via initialization of variable 'p' here{{$}}
}
int *readAsUnion(void) { int x; int *const p = &x; const union U u = *(union U *)&p; return u.p; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:93: warning: address of stack memory associated with local variable 'x' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:66: note: via initialization of variable 'u' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-3]]:44: note: via initialization of variable 'p' here{{$}}
union U toUnion(void) { int x; return (union U)&x; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:49: warning: address of stack memory associated with local variable 'x' returned{{$}}
int *toUnionMember(void) { int x; return ((union U)&x).p; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:53: warning: address of stack memory associated with local variable 'x' returned{{$}}
union U toUnionKept(void) { int x; const union U u = (union U)&x; return u; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:74: warning: address of stack memory associated with local variable 'x' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:50: note: via initialization of variable 'u' here{{$}}

// The arrays of structures that are values: not those of what a function gives.
struct S give(void);
int *ofValue(void) { struct S t; return (i, t).m; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:45: warning: address of stack memory associated with local variable 't' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:42: warning: left operand of comma operator has no effect{{$}}
int *ofElement(void) { struct S t; return &(i, t).m[1]; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:48: warning: address of stack memory associated with local variable 't' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:45: warning: left operand of comma operator has no effect{{$}}
int *ofChoice(void) { struct S t; return (i ? t : give()).m; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:47: warning: address of stack memory associated with local variable 't' returned{{$}}
int *ofAssignment(void) { struct S t; return (t = give()).m; }

__attribute__((returns_nonnull)) int *nullToo(void) { int x; return 1 ? 0 : &x; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-1]]:78: warning: address of stack memory associated with local variable 'x' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address.check.c:[[@LINE-2]]:62: warning: null returned from function that requires a non-null return value{{$}}
int sizes(void) { return sizeof(ADDRESS(s)); }
// CHECK-NEXT: END
