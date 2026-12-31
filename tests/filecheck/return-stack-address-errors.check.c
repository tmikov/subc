// The address of a local object returned, where something of the function has an error: nothing is
// followed through a cast of what depends on one, such as an array whose length its initializer,
// which is wrong, does not give.
//
// RUN: { ! %subc --target=x86_64-linux-gnu -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s

int i;

int *cast(void) { int x; int *const a[] = {(&1)}; return (int *)(i ? a : &x); }
// CHECK: {{^}}{{.*}}return-stack-address-errors.check.c:[[@LINE-1]]:45: error: cannot take the address of an rvalue of type 'int'{{$}}
int *castOfAddress(void) { int x; int *const a[] = {(&1)}; return (int *)&a; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address-errors.check.c:[[@LINE-1]]:54: error: cannot take the address of an rvalue of type 'int'{{$}}
int *castOfArray(void) { int x; int *const a[] = {(&1)}; return (int *)a; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address-errors.check.c:[[@LINE-1]]:52: error: cannot take the address of an rvalue of type 'int'{{$}}
int *castKept(void) {
  int x;
  int *const a[] = {(&1)};
// CHECK-NEXT: {{^}}{{.*}}return-stack-address-errors.check.c:[[@LINE-1]]:22: error: cannot take the address of an rvalue of type 'int'{{$}}
  int *const p = (int *)(i ? a : &x);
  return p;
}
int *castElement(void) {
  int x;
  int *const a[] = {(&1)};
// CHECK-NEXT: {{^}}{{.*}}return-stack-address-errors.check.c:[[@LINE-1]]:22: error: cannot take the address of an rvalue of type 'int'{{$}}
  int *const b[] = {(int *)(i ? a : &x)};
  return b[0];
}
int *noCast(void) { int x; int *const a[] = {(&1)}; return i ? (int *)a : (int *)&x; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address-errors.check.c:[[@LINE-1]]:47: error: cannot take the address of an rvalue of type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address-errors.check.c:[[@LINE-2]]:83: warning: address of stack memory associated with local variable 'x' returned{{$}}
int *known(void) { int x; int *const a[1] = {(&1)}; return (int *)(i ? a : &x); }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address-errors.check.c:[[@LINE-1]]:47: error: cannot take the address of an rvalue of type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address-errors.check.c:[[@LINE-2]]:70: warning: pointer type mismatch ('int *const *' and 'int *'){{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address-errors.check.c:[[@LINE-3]]:72: warning: address of stack memory associated with local variable 'a' returned{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address-errors.check.c:[[@LINE-4]]:77: warning: address of stack memory associated with local variable 'x' returned{{$}}
int *index(void) { int x[2]; const int k = nope; return (int *)&x[k]; }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address-errors.check.c:[[@LINE-1]]:44: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}return-stack-address-errors.check.c:[[@LINE-2]]:65: warning: address of stack memory associated with local variable 'x' returned{{$}}
int *undeclared(void) { int x; return (int *)(nope, &x); }
// CHECK-NEXT: {{^}}{{.*}}return-stack-address-errors.check.c:[[@LINE-1]]:47: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: END
