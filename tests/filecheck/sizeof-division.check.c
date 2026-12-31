// The size of an array divided by that of something else than its elements, and that of a pointer
// divided by that of what it points to: Clang's warnings, given at once.
//
// RUN: { %subc --target=x86_64-linux-gnu -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s
// RUN: { %subc --target=arm64-apple-macos -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s

#define LENGTH(a) (sizeof(a) / sizeof((a)[0]))
#define SHORTS(a) (sizeof(a) / sizeof(short))
typedef int Array[4];
typedef const int Constant;
struct S { int m[4]; int *p; short *q; } s, *sp;
enum E { NONE } enumerators[4];
int ints[4], matrix[4][3], *p, **pp, i;
const int constants[4];
char chars[4];
unsigned char bytes[4];
_Bool flags[4];
struct S records[4];
float reals[4];
const int *cp;
void *vp;
int (*ap)[4];
Array named;
_Atomic int atomics[4];
extern int unknown[];
unsigned long size;

typedef unsigned short Half;
Half halves[4];
const Half constantHalves[4];

void elementsWithNames(void) {
  size = sizeof(halves) / sizeof(Array);
// CHECK: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:25: warning: expression does not compute the number of elements in this array; element type is 'Half' (aka 'unsigned short'), not 'Array' (aka 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-6]]:6: note: array 'halves' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:25: note: place parentheses around the 'sizeof(Array)' expression to silence this warning{{$}}
  size = sizeof(constantHalves) / sizeof(int);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:33: warning: expression does not compute the number of elements in this array; element type is 'const Half' (aka 'const unsigned short'), not 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-9]]:12: note: array 'constantHalves' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:33: note: place parentheses around the 'sizeof(int)' expression to silence this warning{{$}}
  size = sizeof(halves) / sizeof(short);
  size = sizeof(chars) / sizeof(void);
  size = sizeof(ints) / sizeof(void);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:23: warning: expression does not compute the number of elements in this array; element type is 'int', not 'void'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-32]]:5: note: array 'ints' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:23: note: place parentheses around the 'sizeof(void)' expression to silence this warning{{$}}
}

void arrays(void) {
  size = sizeof(ints) / sizeof(short);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:23: warning: expression does not compute the number of elements in this array; element type is 'int', not 'short'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-39]]:5: note: array 'ints' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:23: note: place parentheses around the 'sizeof(short)' expression to silence this warning{{$}}
  size = sizeof ints / sizeof(short);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:22: warning: expression does not compute the number of elements in this array; element type is 'int', not 'short'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-43]]:5: note: array 'ints' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:22: note: place parentheses around the 'sizeof(short)' expression to silence this warning{{$}}
  size = sizeof(ints) / sizeof(char);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:23: warning: expression does not compute the number of elements in this array; element type is 'int', not 'char'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-47]]:5: note: array 'ints' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:23: note: place parentheses around the 'sizeof(char)' expression to silence this warning{{$}}
  size = sizeof((ints)) / sizeof(short);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:25: warning: expression does not compute the number of elements in this array; element type is 'int', not 'short'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-51]]:5: note: array 'ints' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:25: note: place parentheses around the 'sizeof(short)' expression to silence this warning{{$}}
  size = sizeof(ints)/sizeof(long);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:22: warning: expression does not compute the number of elements in this array; element type is 'int', not 'long'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-55]]:5: note: array 'ints' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:22: note: place parentheses around the 'sizeof(long)' expression to silence this warning{{$}}
  size = sizeof(ints) / sizeof(struct S);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:23: warning: expression does not compute the number of elements in this array; element type is 'int', not 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-59]]:5: note: array 'ints' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:23: note: place parentheses around the 'sizeof(struct S)' expression to silence this warning{{$}}
  size = sizeof(ints) / sizeof(void);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:23: warning: expression does not compute the number of elements in this array; element type is 'int', not 'void'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-63]]:5: note: array 'ints' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:23: note: place parentheses around the 'sizeof(void)' expression to silence this warning{{$}}
  size = sizeof(ints) / sizeof(arrays);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:23: warning: expression does not compute the number of elements in this array; element type is 'int', not 'void (void)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-67]]:5: note: array 'ints' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:23: note: place parentheses around the 'sizeof (arrays)' expression to silence this warning{{$}}
  size = sizeof(ints) / sizeof(int[2]);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:23: warning: expression does not compute the number of elements in this array; element type is 'int', not 'int[2]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-71]]:5: note: array 'ints' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:23: note: place parentheses around the 'sizeof(int[2])' expression to silence this warning{{$}}
  size = sizeof(ints) / sizeof(ints);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:23: warning: expression does not compute the number of elements in this array; element type is 'int', not 'int[4]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-75]]:5: note: array 'ints' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:23: note: place parentheses around the 'sizeof (ints)' expression to silence this warning{{$}}
  size = sizeof(ints) / sizeof p;
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:23: warning: expression does not compute the number of elements in this array; element type is 'int', not 'int *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-79]]:5: note: array 'ints' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:23: note: place parentheses around the 'sizeof p' expression to silence this warning{{$}}
  size = sizeof(ints) / sizeof(chars[0]);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:23: warning: expression does not compute the number of elements in this array; element type is 'int', not 'char'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-83]]:5: note: array 'ints' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:23: note: place parentheses around the 'sizeof (chars[0])' expression to silence this warning{{$}}
  size = sizeof(ints) / sizeof(size + 1);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:23: warning: expression does not compute the number of elements in this array; element type is 'int', not 'unsigned long'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-87]]:5: note: array 'ints' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:23: note: place parentheses around the 'sizeof (size + 1)' expression to silence this warning{{$}}
  size = sizeof(constants) / sizeof(short);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:28: warning: expression does not compute the number of elements in this array; element type is 'const int', not 'short'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-90]]:11: note: array 'constants' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:28: note: place parentheses around the 'sizeof(short)' expression to silence this warning{{$}}
  size = sizeof(flags) / sizeof(int);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:24: warning: expression does not compute the number of elements in this array; element type is '_Bool', not 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-91]]:7: note: array 'flags' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:24: note: place parentheses around the 'sizeof(int)' expression to silence this warning{{$}}
  size = sizeof(records) / sizeof(int);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:26: warning: expression does not compute the number of elements in this array; element type is 'struct S', not 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-94]]:10: note: array 'records' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:26: note: place parentheses around the 'sizeof(int)' expression to silence this warning{{$}}
  size = sizeof(enumerators) / sizeof(char);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:30: warning: expression does not compute the number of elements in this array; element type is 'enum E', not 'char'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-104]]:17: note: array 'enumerators' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:30: note: place parentheses around the 'sizeof(char)' expression to silence this warning{{$}}
  size = sizeof(atomics) / sizeof(char);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:26: warning: expression does not compute the number of elements in this array; element type is '_Atomic(int)', not 'char'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-96]]:13: note: array 'atomics' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:26: note: place parentheses around the 'sizeof(char)' expression to silence this warning{{$}}
  size = sizeof(named) / sizeof(char);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:24: warning: expression does not compute the number of elements in this array; element type is 'int', not 'char'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-101]]:7: note: array 'named' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:24: note: place parentheses around the 'sizeof(char)' expression to silence this warning{{$}}
  size = sizeof(s.m) / sizeof(char);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:22: warning: expression does not compute the number of elements in this array; element type is 'int', not 'char'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-2]]:22: note: place parentheses around the 'sizeof(char)' expression to silence this warning{{$}}
  size = sizeof(sp->m) / sizeof(char);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:24: warning: expression does not compute the number of elements in this array; element type is 'int', not 'char'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-2]]:24: note: place parentheses around the 'sizeof(char)' expression to silence this warning{{$}}
  size = sizeof(*ap) / sizeof(char);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:22: warning: expression does not compute the number of elements in this array; element type is 'int', not 'char'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-2]]:22: note: place parentheses around the 'sizeof(char)' expression to silence this warning{{$}}
  size = sizeof((int[]){1, 2}) / sizeof(char);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:32: warning: expression does not compute the number of elements in this array; element type is 'int', not 'char'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-2]]:32: note: place parentheses around the 'sizeof(char)' expression to silence this warning{{$}}
  size = sizeof(ints) / sizeof(short) / sizeof(char);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:23: warning: expression does not compute the number of elements in this array; element type is 'int', not 'short'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-127]]:5: note: array 'ints' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:23: note: place parentheses around the 'sizeof(short)' expression to silence this warning{{$}}
  size = 2 * (sizeof(ints) / sizeof(short));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:28: warning: expression does not compute the number of elements in this array; element type is 'int', not 'short'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-131]]:5: note: array 'ints' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:28: note: place parentheses around the 'sizeof(short)' expression to silence this warning{{$}}
  size = SHORTS(ints);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:10: warning: expression does not compute the number of elements in this array; element type is 'int', not 'short'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-135]]:5: note: array 'ints' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:10: note: place parentheses around the 'sizeof(short)' expression to silence this warning{{$}}
}

void silentArrays(void) {
  size = LENGTH(ints);
  size = sizeof(ints) / sizeof(int);
  size = sizeof(ints) / sizeof(unsigned);
  size = sizeof(ints) / sizeof(float);
  size = sizeof(ints) / sizeof(char[4]);
  size = sizeof(ints) / (sizeof(short));
  size = (sizeof(ints)) / sizeof(short);
  size = sizeof(ints) / (int)sizeof(short);
  size = sizeof(ints) / 2;
  size = sizeof(ints) / _Alignof(short);
  size = sizeof(ints) * sizeof(short);
  size = sizeof(ints) % sizeof(short);
  size = sizeof(Array) / sizeof(short);
  size = sizeof(matrix) / sizeof(int);
  size = sizeof(matrix) / sizeof(short);
  size = sizeof(matrix[0]) / sizeof(int);
  size = sizeof(chars) / sizeof(int);
  size = sizeof(bytes) / sizeof(int);
  size = sizeof(int) / sizeof(short);
  size = sizeof("text") / sizeof(int);
  size = sizeof(s) / sizeof(int);
}

void pointers(int array[4], const char *text, int (*rows)[4], void *raw, void (*fn)(void)) {
  size = sizeof(p) / sizeof(*p);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:20: warning: 'sizeof (p)' will return the size of the pointer, not the array itself{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-166]]:29: note: pointer 'p' declared here{{$}}
  size = sizeof(p) / sizeof(p[0]);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:20: warning: 'sizeof (p)' will return the size of the pointer, not the array itself{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-169]]:29: note: pointer 'p' declared here{{$}}
  size = sizeof p / sizeof *p;
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:19: warning: 'sizeof p' will return the size of the pointer, not the array itself{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-172]]:29: note: pointer 'p' declared here{{$}}
  size = sizeof p / sizeof(int);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:19: warning: 'sizeof p' will return the size of the pointer, not the array itself{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-175]]:29: note: pointer 'p' declared here{{$}}
  size = sizeof(p) / sizeof(const int);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:20: warning: 'sizeof (p)' will return the size of the pointer, not the array itself{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-178]]:29: note: pointer 'p' declared here{{$}}
  size = sizeof((p)) / sizeof(Constant);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:22: warning: 'sizeof ((p))' will return the size of the pointer, not the array itself{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-181]]:29: note: pointer 'p' declared here{{$}}
  size = sizeof(cp) / sizeof(int);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:21: warning: 'sizeof (cp)' will return the size of the pointer, not the array itself{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-177]]:12: note: pointer 'cp' declared here{{$}}
  size = sizeof(array) / sizeof(array[0]);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:16: warning: sizeof on array function parameter will return size of 'int *' instead of 'int[4]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-24]]:19: note: declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:24: warning: 'sizeof (array)' will return the size of the pointer, not the array itself{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-26]]:19: note: pointer 'array' declared here{{$}}
  size = sizeof(text) / sizeof(char);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:23: warning: 'sizeof (text)' will return the size of the pointer, not the array itself{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-29]]:41: note: pointer 'text' declared here{{$}}
  size = sizeof(raw) / sizeof(void);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:22: warning: 'sizeof (raw)' will return the size of the pointer, not the array itself{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-32]]:69: note: pointer 'raw' declared here{{$}}
  size = sizeof(rows) / sizeof(int[4]);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:23: warning: 'sizeof (rows)' will return the size of the pointer, not the array itself{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-35]]:53: note: pointer 'rows' declared here{{$}}
  size = sizeof(rows) / sizeof(*rows);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:23: warning: 'sizeof (rows)' will return the size of the pointer, not the array itself{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-38]]:53: note: pointer 'rows' declared here{{$}}
  size = sizeof(fn) / sizeof(*fn);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:21: warning: 'sizeof (fn)' will return the size of the pointer, not the array itself{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-41]]:81: note: pointer 'fn' declared here{{$}}
  size = sizeof(s.p) / sizeof(int);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:22: warning: 'sizeof (s.p)' will return the size of the pointer, not the array itself{{$}}
  size = sizeof(p + 1) / sizeof(int);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:24: warning: 'sizeof (p + 1)' will return the size of the pointer, not the array itself{{$}}
  size = sizeof(&i) / sizeof(int);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:21: warning: 'sizeof (&i)' will return the size of the pointer, not the array itself{{$}}
  size = sizeof(&ints[1]) / sizeof(int);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:27: warning: 'sizeof (&ints[1])' will return the size of the pointer, not the array itself{{$}}
  size = LENGTH(p);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:10: warning: 'sizeof (p)' will return the size of the pointer, not the array itself{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-215]]:29: note: pointer 'p' declared here{{$}}
  size = LENGTH(array);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:10: warning: sizeof on array function parameter will return size of 'int *' instead of 'int[4]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-55]]:19: note: declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:10: warning: 'sizeof (array)' will return the size of the pointer, not the array itself{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-57]]:19: note: pointer 'array' declared here{{$}}
}

void silentPointers(void) {
  size = sizeof(p) / sizeof(unsigned);
  size = sizeof(p) / sizeof(char);
  size = sizeof(p) / sizeof(p);
  size = sizeof(pp) / sizeof(*pp);
  size = sizeof(pp) / sizeof(int *);
  size = sizeof(p) / (sizeof(int));
  size = (sizeof(p)) / sizeof(int);
  size = sizeof(int *) / sizeof(int);
  size = sizeof(p) / 4;
  size = sizeof(s.q) / sizeof(int);
}

void notEvaluated(int n) {
  int v[n];
  size = sizeof(sizeof(ints) / sizeof(short));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:30: warning: expression does not compute the number of elements in this array; element type is 'int', not 'short'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-240]]:5: note: array 'ints' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:30: note: place parentheses around the 'sizeof(short)' expression to silence this warning{{$}}
  if (0)
    size = sizeof(ints) / sizeof(short);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:25: warning: expression does not compute the number of elements in this array; element type is 'int', not 'short'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-245]]:5: note: array 'ints' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:25: note: place parentheses around the 'sizeof(short)' expression to silence this warning{{$}}
  size = sizeof(v) / sizeof(short);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:20: warning: expression does not compute the number of elements in this array; element type is 'int', not 'short'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-12]]:7: note: array 'v' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:20: note: place parentheses around the 'sizeof(short)' expression to silence this warning{{$}}
  size = sizeof(v) / sizeof(int);
  size = sizeof(ints) / sizeof(v);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:23: warning: expression does not compute the number of elements in this array; element type is 'int', not 'int[n]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-254]]:5: note: array 'ints' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:23: note: place parentheses around the 'sizeof (v)' expression to silence this warning{{$}}
  size = sizeof(int[n][sizeof(ints) / sizeof(short)]);
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:37: warning: expression does not compute the number of elements in this array; element type is 'int', not 'short'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-258]]:5: note: array 'ints' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:37: note: place parentheses around the 'sizeof(short)' expression to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-4]]:37: warning: expression does not compute the number of elements in this array; element type is 'int', not 'short'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-261]]:5: note: array 'ints' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-6]]:37: note: place parentheses around the 'sizeof(short)' expression to silence this warning{{$}}
  size = sizeof(*(&v + sizeof(p) / sizeof(int)));
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:34: warning: 'sizeof (p)' will return the size of the pointer, not the array itself{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-265]]:29: note: pointer 'p' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:34: warning: 'sizeof (p)' will return the size of the pointer, not the array itself{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-267]]:29: note: pointer 'p' declared here{{$}}
}

int bound[sizeof(ints) / sizeof(short)];
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:24: warning: expression does not compute the number of elements in this array; element type is 'int', not 'short'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-272]]:5: note: array 'ints' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:24: note: place parentheses around the 'sizeof(short)' expression to silence this warning{{$}}
enum { SIZE = sizeof(p) / sizeof(*p) };
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:25: warning: 'sizeof (p)' will return the size of the pointer, not the array itself{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-276]]:29: note: pointer 'p' declared here{{$}}
_Static_assert(sizeof(ints) / sizeof(short) == 8, "");
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-1]]:29: warning: expression does not compute the number of elements in this array; element type is 'int', not 'short'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-279]]:5: note: array 'ints' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sizeof-division.check.c:[[@LINE-3]]:29: note: place parentheses around the 'sizeof(short)' expression to silence this warning{{$}}
// CHECK-NEXT: END
