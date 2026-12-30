// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|: warning: overflow' | %filecheck %s

// Where an initializer is updated by later items, no overflow in it is looked for, neither in what
// it was nor in what changed; but for an update by an item with elided braces, of which only what
// changed is there. The arguments of an atomic builtin are not looked at either.
#define BIG (2147483647 + 1)
struct S {
  int a, b;
};
struct W {
  struct S s;
  int z;
};
struct S s(int);
int i(int);
_Atomic int k;

void f(void) {
  struct W none = {.s = s(BIG)};
  // CHECK: :[[@LINE-1]]:27: warning: overflow in expression; result is -2147483648 with type 'int'
  struct W base = {.s = s(BIG), .s.a = 1};
  struct W updater = {.s = s(1), .s.a = i(BIG)};
  struct S element[2] = {[0] = s(BIG), [0].a = i(BIG)};
  struct W elidedBase = {.s = s(BIG), .s = 1};
  struct W elidedUpdater = {.s = s(1), .s = i(BIG)};
  // CHECK-NEXT: :[[@LINE-1]]:47: warning: overflow in expression; result is -2147483648 with type 'int'
  __c11_atomic_store(&k, i(BIG), 5);
  i(i(BIG));
  // CHECK-NEXT: :[[@LINE-1]]:7: warning: overflow in expression; result is -2147483648 with type 'int'
}
// CHECK-NEXT: END
