// The operands of `?:`: which are errors, and what is said of the others then, as Clang orders it:
// the names of overload sets first, then the condition, then the values of the arms.
//
// RUN: { ! %subc --target=x86_64-linux-gnu -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s

int over(int) __attribute__((overloadable));
int over(char) __attribute__((overloadable));
struct Z { int a; } z;
int n;
void *v;

void voidCondition(void) { *v ? *(int *)0 : 1; }
// CHECK: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-1]]:28: warning: ISO C does not allow indirection on operand of type 'void *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-2]]:31: error: used type 'void' where arithmetic or pointer type is required{{$}}
void structureCondition(void) { z ? *(int *)0 : 1; }
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-1]]:35: error: used type 'struct Z' where arithmetic or pointer type is required{{$}}
void setAsArm(void) { n ? *(int *)0 : over; }
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-1]]:39: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-12]]:5: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-14]]:5: note: possible target for call{{$}}
void setAsFirstArm(void) { n ? over : *(int *)0; }
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-1]]:32: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-16]]:5: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-18]]:5: note: possible target for call{{$}}
void structureAsArm(void) { n ? *(int *)0 : z; }
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-1]]:31: error: incompatible operand types ('int' and 'struct Z'){{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-2]]:33: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-3]]:33: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
void undeclared(void) { n ? *(int *)0 : bad; }
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-1]]:41: error: use of undeclared identifier 'bad'{{$}}
void setAsCondition(void) { over ? *(int *)0 : 1; }
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-1]]:29: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-26]]:5: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-28]]:5: note: possible target for call{{$}}
void setsAlone(void) { over ? over : over; }
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-1]]:31: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-30]]:5: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-32]]:5: note: possible target for call{{$}}
void setAndStructure(void) { z ? over : n; }
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-1]]:34: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-34]]:5: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-36]]:5: note: possible target for call{{$}}
void omitted(void) { *v ?: *(int *)0; }
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-1]]:22: warning: ISO C does not allow indirection on operand of type 'void *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-2]]:25: error: used type 'void' where arithmetic or pointer type is required{{$}}
void structureOmitted(void) { z ?: *(int *)0; }
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-1]]:33: error: used type 'struct Z' where arithmetic or pointer type is required{{$}}
void setOmitted(void) { n ?: over; over ?: over; z ?: over; }
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-1]]:30: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-43]]:5: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-45]]:5: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-4]]:36: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-46]]:5: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-48]]:5: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-7]]:55: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-49]]:5: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-51]]:5: note: possible target for call{{$}}
void valid(void) { n ? *(int *)0 : *(int *)0; n ?: *(int *)0; *(int *)0 ? n : n; }
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-1]]:24: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-2]]:24: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-3]]:36: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-4]]:36: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-5]]:36: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-6]]:52: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-7]]:52: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-8]]:52: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-9]]:63: warning: indirection of non-volatile null pointer will be deleted, not trap{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-10]]:63: note: consider using __builtin_trap() or qualifying pointer with 'volatile'{{$}}
// CHECK-NEXT: {{^}}{{.*}}conditional-operands.check.c:[[@LINE-11]]:79: warning: expression result unused{{$}}
// CHECK-NEXT: END
