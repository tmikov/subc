// The operands of `,`: which are errors, and what is said of the left one, in the order of Clang.
//
// RUN: { ! %subc --target=x86_64-linux-gnu -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s

int over(int) __attribute__((overloadable));
int over(char) __attribute__((overloadable));
int i;

void placeholders(void) {
  over, i;
// CHECK: {{^}}{{.*}}comma-operands.check.c:[[@LINE-1]]:3: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}comma-operands.check.c:[[@LINE-6]]:5: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}comma-operands.check.c:[[@LINE-8]]:5: note: possible target for call{{$}}
  i, over;
// CHECK-NEXT: {{^}}{{.*}}comma-operands.check.c:[[@LINE-1]]:6: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}comma-operands.check.c:[[@LINE-10]]:5: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}comma-operands.check.c:[[@LINE-12]]:5: note: possible target for call{{$}}
  over, over;
// CHECK-NEXT: {{^}}{{.*}}comma-operands.check.c:[[@LINE-1]]:3: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}comma-operands.check.c:[[@LINE-14]]:5: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}comma-operands.check.c:[[@LINE-16]]:5: note: possible target for call{{$}}
  __builtin_abs, i;
// CHECK-NEXT: {{^}}{{.*}}comma-operands.check.c:[[@LINE-1]]:3: error: builtin functions must be directly called{{$}}
  i, __builtin_abs;
// CHECK-NEXT: {{^}}{{.*}}comma-operands.check.c:[[@LINE-1]]:6: error: builtin functions must be directly called{{$}}
  __builtin_abs, __builtin_abs;
// CHECK-NEXT: {{^}}{{.*}}comma-operands.check.c:[[@LINE-1]]:3: error: builtin functions must be directly called{{$}}
  i, i;
// CHECK-NEXT: {{^}}{{.*}}comma-operands.check.c:[[@LINE-1]]:3: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}comma-operands.check.c:[[@LINE-2]]:6: warning: expression result unused{{$}}
}

void registers(void) {
  register int r[2];
  i, r;
// CHECK-NEXT: {{^}}{{.*}}comma-operands.check.c:[[@LINE-1]]:6: error: address of register variable requested{{$}}
  r, i;
// CHECK-NEXT: {{^}}{{.*}}comma-operands.check.c:[[@LINE-1]]:3: error: address of register variable requested{{$}}
  r;
// CHECK-NEXT: {{^}}{{.*}}comma-operands.check.c:[[@LINE-1]]:3: error: address of register variable requested{{$}}
  (r);
  (void)r;
// CHECK-NEXT: {{^}}{{.*}}comma-operands.check.c:[[@LINE-1]]:9: error: address of register variable requested{{$}}
  for (;; r)
// CHECK-NEXT: {{^}}{{.*}}comma-operands.check.c:[[@LINE-1]]:11: error: address of register variable requested{{$}}
// CHECK-NEXT: {{^}}{{.*}}comma-operands.check.c:[[@LINE-11]]:3: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}comma-operands.check.c:[[@LINE-10]]:3: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}comma-operands.check.c:[[@LINE-11]]:6: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}comma-operands.check.c:[[@LINE-10]]:3: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}comma-operands.check.c:[[@LINE-9]]:4: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}comma-operands.check.c:[[@LINE-7]]:11: warning: expression result unused{{$}}
    i = 1;
}

void order(void) {
  (i, *(int *)0), i;
// CHECK-NEXT: {{^}}{{.*}}comma-operands.check.c:[[@LINE-1]]:4: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}comma-operands.check.c:[[@LINE-2]]:7: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}comma-operands.check.c:[[@LINE-3]]:7: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
// CHECK-NEXT: {{^}}{{.*}}comma-operands.check.c:[[@LINE-4]]:7: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}comma-operands.check.c:[[@LINE-5]]:19: warning: expression result unused{{$}}
}
// CHECK-NEXT: END
