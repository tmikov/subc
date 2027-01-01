// A null pointer constant that `*` dereferences, where the object is read or assigned to: Clang's
// warning, which waits for the end of the body.
//
// RUN: { %subc --target=x86_64-linux-gnu -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s
// RUN: { %subc --target=arm64-apple-macos -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s

#define NULL ((void *)0)
#define ZERO 0
#define TRAP() (*(int *)0 = 0)
struct S { int a, b; } s;
union U { int i; };
enum { NONE };
typedef volatile int VolatileInt;
int i, *ip;
void sink(int, ...);

void statements(void) {
  *(int *)0;
  (*(int *)0);
  (void)*(int *)0;
  (void)(*(int *)0, i);
  *(struct S *)0;
  *(void *)0;
// CHECK: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:3: warning: ISO C does not allow indirection on operand of type 'void *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-7]]:3: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-8]]:3: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-9]]:3: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-9]]:4: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-10]]:4: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-11]]:4: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-11]]:9: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-12]]:9: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-12]]:10: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-13]]:10: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-14]]:10: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-14]]:3: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-15]]:3: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-16]]:3: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-16]]:3: warning: expression result unused{{$}}
  *(volatile int *)0;
  *(VolatileInt *)0;
  __extension__ *(int *)0;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:17: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:17: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-3]]:17: warning: expression result unused{{$}}
}

void assignments(void) {
  *(int *)0 = 1;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:3: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:3: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  *(int *)NULL = 1;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:3: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:3: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  *((int *)0) = 1;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:3: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:3: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  *(int *)ZERO = 1;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:3: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:3: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  *(int *)(void *)0 = 1;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:3: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:3: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  *(int *)(1 - 1) = 1;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:3: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:3: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  *(int *)NONE = 1;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:3: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:3: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  *(int *)0L = 1;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:3: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:3: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  *(int *)(char)0 = 1;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:3: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:3: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  *(int *)(long)(char *)0 = 1;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:3: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:3: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  (*(int *)0) = 1;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:4: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:4: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  *(int *)0 += 1;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:3: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:3: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  *(int *)0 <<= 1;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:3: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:3: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-3]]:3: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-4]]:3: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  *(int *)0 = *(int *)0;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:15: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:15: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-3]]:3: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-4]]:3: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  *(struct S *)0 = s;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:3: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:3: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  TRAP();
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:3: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:3: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
}

void silentAssignments(void) {
  *(volatile int *)0 = 1;
  *(volatile int *)0 += 1;
  *(int *)1 = 1;
  *(int *)(long)(i - i) = 1;
  ((struct S *)0)->a = 1;
  (*(struct S *)0).a = 1;
  ((int *)0)[0] = 1;
  *((int *)0 + 0) = 1;
  **(int **)1 = 1;
  *ip = 1;
}

void reads(void) {
  i = *(int *)0;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:7: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:7: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  i = (*(int *)0);
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:8: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:8: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  i = (int)*(int *)0;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:12: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:12: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  i = (long)(*(int *)0);
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:14: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:14: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  i = *(const int *)0;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:7: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:7: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  i = *(_Atomic int *)0;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:7: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:7: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  i = *(_Bool *)0;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:7: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:7: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  i = -*(int *)0;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:8: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:8: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  i = !*(int *)0;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:8: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:8: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  i = *(int *)0 + *(int *)0;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:7: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:7: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-3]]:19: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-4]]:19: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  i = *(int *)0 == 1;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:7: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:7: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  i = i ? *(int *)0 : *(int *)0;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:11: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:11: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-3]]:23: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-4]]:23: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  i = (i, *(int *)0);
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:8: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:11: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-3]]:11: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  i = (*(int *)0, i);
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:8: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:8: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-3]]:8: warning: left operand of comma operator has no effect{{$}}
  i = **(int **)0;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:8: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:8: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  i = ip[*(int *)0];
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:10: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:10: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  i = *(int *)((void *)0);
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:7: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:7: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  i = (*(union U *)0).i;
  i = _Generic(0, int: *(int *)0);
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:24: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:24: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  i = __builtin_choose_expr(1, *(int *)0, 0);
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:32: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:32: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  s = *(struct S *)0;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:7: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:7: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  sink(*(int *)0, *(int *)0);
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:8: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:8: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-3]]:19: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-4]]:19: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  struct S t = *(struct S *)0;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:16: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:16: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  int k = *(int *)0;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:11: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:11: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  int list[] = {*(int *)0};
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:17: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:17: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  if (*(int *)0)
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:7: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:7: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
    i = 1;
  while (*(int *)0)
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:10: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:10: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
    i = 1;
  switch (*(int *)0) {
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:11: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:11: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  default:
    break;
  }
}

void silent(void) {
  i = *(volatile int *)0;
  ip = &*(int *)0;
  i = ((struct S *)0)->a;
  i = (*(struct S *)0).a;
  i = ((int *)0)[1];
  i = *((int *)0 + 1);
  ++*(int *)0;
  (*(int *)0)--;
  i = sizeof(*(int *)0);
  i = sizeof(*(int *)0 + 1);
  i = _Alignof(__typeof__(*(int *)0));
  i = _Generic(*(int *)0, int: 1);
  i = __builtin_choose_expr(1, 0, *(int *)0);
  (*(void (*)(void))0)();
  i = (*(int (*)[2])0)[1];
  i = ((int *)(long)i)[0];
}

void notReached(void) {
  if (0)
    *(int *)0 = 1;
  i = 0 && *(int *)0;
  i = 1 ? 0 : *(int *)0;
  while (1) {
    if (i)
      break;
    *(int *)0 = 1;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:5: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:5: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  }
  return;
  *(int *)0 = 1;
}

void variable(int n) {
  int a[n + *(int *)0];
  i = sizeof(int[*(int *)0]);
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:18: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:18: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
  (void)a;
}

int returned(void) {
  return *(int *)0;
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-1]]:10: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}null-dereference.check.c:[[@LINE-2]]:10: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
}

int atFileScope[sizeof(*(int *)0)];
// CHECK-NEXT: END
