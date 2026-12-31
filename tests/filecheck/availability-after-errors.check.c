// Uses in declarations with an error. As in Clang nothing is said of what an invalid declaration
// uses, and the next valid one of the same specifiers takes it; what waits is gone at the end.
//
// RUN: { ! %subc --target=x86_64-linux-gnu -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s

#define OLD __attribute__((deprecated))
typedef int Name OLD;
struct OLD Record { int m; };
enum { CONSTANT OLD = 1 };

Name negative[-1];
// CHECK: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:15: error: 'negative' declared as an array with a negative size{{$}}
int separate;
Name negative2[-CONSTANT], valid;
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:16: error: 'negative2' declared as an array with a negative size{{$}}
Name valid2, negative3[-CONSTANT], valid3[CONSTANT];
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:1: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-11]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-3]]:24: error: 'negative3' declared as an array with a negative size{{$}}
Name negative4[-CONSTANT], negative5[-CONSTANT] OLD, valid4 OLD;
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:16: error: 'negative4' declared as an array with a negative size{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-2]]:48: error: expected ';' after top level declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-3]]:52: error: expected identifier or '('{{$}}
struct Members {
  Name a[-1];
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:10: error: 'a' declared as an array with a negative size{{$}}
  Name b, c[-CONSTANT], d;
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:3: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-22]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-3]]:13: error: 'c' declared as an array with a negative size{{$}}
  int e[-CONSTANT], f;
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:9: error: 'e' declared as an array with a negative size{{$}}
  struct Record g : 3;
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:17: error: bit-field 'g' has non-integral type 'struct Record'{{$}}
};
int undeclared[unknownThing + CONSTANT];
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:16: error: use of undeclared identifier 'unknownThing'{{$}}
int initialized = unknownThing + CONSTANT;
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:19: error: use of undeclared identifier 'unknownThing'{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-2]]:34: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-32]]:17: note: 'CONSTANT' has been explicitly marked deprecated here{{$}}
int unfinished = CONSTANT + ;
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:29: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-2]]:18: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-36]]:17: note: 'CONSTANT' has been explicitly marked deprecated here{{$}}
Name afterUnfinished;
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:1: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-41]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
Name twice(Name), (*twice)(Name), after;
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:12: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-44]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-3]]:1: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-46]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-5]]:21: error: redefinition of 'twice' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-6]]:6: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-7]]:28: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-50]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
void body(Name a) {
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:11: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-53]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
  Name negative[-1];
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:3: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-56]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-3]]:17: error: 'negative' declared as an array with a negative size{{$}}
  const Name negative2[-1];
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:24: error: 'negative2' declared as an array with a negative size{{$}}
  Name b = unknownThing + CONSTANT, c = CONSTANT;
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:3: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-62]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-3]]:12: error: use of undeclared identifier 'unknownThing'{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-4]]:27: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-63]]:17: note: 'CONSTANT' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-6]]:41: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-65]]:17: note: 'CONSTANT' has been explicitly marked deprecated here{{$}}
  (Name *)unknownThing;
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:4: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-70]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-3]]:11: error: use of undeclared identifier 'unknownThing'{{$}}
  (struct Record *)*1;
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:20: error: indirection requires pointer operand ('int' invalid){{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-2]]:11: warning: 'Record' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-74]]:8: note: 'Record' has been explicitly marked deprecated here{{$}}
  (struct Record *)(1 + );
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:25: error: expected expression{{$}}
  CONSTANT + unknownThing;
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:3: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-78]]:17: note: 'CONSTANT' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-3]]:14: error: use of undeclared identifier 'unknownThing'{{$}}
}
// A declaration with an error is used where a statement starts with its name, but not by a label.
int wrong[-1] OLD;
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:11: error: 'wrong' declared as an array with a negative size{{$}}
void starts(void) {
  wrong;
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:3: warning: 'wrong' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-5]]:15: note: 'wrong' has been explicitly marked deprecated here{{$}}
  wrong[0] = 1;
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:3: warning: 'wrong' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-8]]:15: note: 'wrong' has been explicitly marked deprecated here{{$}}
  (wrong);
  1 + wrong[0];
wrong:;
}
typedef int WrongName[-1] __attribute__((unavailable));
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:23: error: 'WrongName' declared as an array with a negative size{{$}}
void startsWithName(void) {
  WrongName a;
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:3: error: 'WrongName' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-5]]:13: note: 'WrongName' has been explicitly marked unavailable here{{$}}
  WrongName *b, c;
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:3: error: 'WrongName' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-8]]:13: note: 'WrongName' has been explicitly marked unavailable here{{$}}
WrongName:;
}
struct OLD Keyless { int m; };
void keyless(void) {
  Keyless = 1;
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:3: error: must use 'struct' tag to refer to type 'Keyless'{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-2]]:3: warning: 'Keyless' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-5]]:8: note: 'Keyless' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-4]]:11: error: expected identifier or '('{{$}}
  Keyless;
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:3: error: must use 'struct' tag to refer to type 'Keyless'{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-2]]:3: warning: 'Keyless' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-10]]:8: note: 'Keyless' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-4]]:3: warning: declaration does not declare anything{{$}}
  Keyless a, b;
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:3: error: must use 'struct' tag to refer to type 'Keyless'{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-2]]:3: warning: 'Keyless' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-15]]:8: note: 'Keyless' has been explicitly marked deprecated here{{$}}
L:
  Keyless.m = 1;
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:3: error: must use 'struct' tag to refer to type 'Keyless'{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-2]]:3: warning: 'Keyless' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-20]]:8: note: 'Keyless' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-4]]:10: error: expected identifier or '('{{$}}
}
int comma(int i) { return (i, Name); }
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:31: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-133]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-3]]:29: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-4]]:27: note: to match this '('{{$}}
int identifiers(a, Name) int a; { return a; }
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:20: error: unexpected type name 'Name': expected identifier{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-2]]:20: error: parameter 'Name' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-3]]:20: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-140]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-5]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int missing Name missed;
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:12: error: expected ';' after top level declarator{{$}}
int malformed = sizeof(struct Record[1 +]) + sizeof(struct Record *[*]);
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:41: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-2]]:68: error: star modifier used outside of function prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-3]]:60: warning: 'Record' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-147]]:8: note: 'Record' has been explicitly marked deprecated here{{$}}
void missingInBlock(void) {
  int first Name second;
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:12: error: expected ';' at end of declaration{{$}}
}
int separate2;
enum { INVALID = unknownThing + CONSTANT, NEXT = CONSTANT };
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:18: error: use of undeclared identifier 'unknownThing'{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-2]]:33: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-155]]:17: note: 'CONSTANT' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-4]]:50: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-157]]:17: note: 'CONSTANT' has been explicitly marked deprecated here{{$}}
_Static_assert(CONSTANT == 2, "");
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:16: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-160]]:17: note: 'CONSTANT' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-3]]:16: error: static assertion failed due to requirement 'CONSTANT == 2': {{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-4]]:25: note: expression evaluates to '1 == 2'{{$}}
_Static_assert(sizeof(Name) == unknownThing, "");
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:23: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-167]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-3]]:32: error: use of undeclared identifier 'unknownThing'{{$}}
int parameters(Name a, unknownThing b, Name c);
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:24: error: unknown type name 'unknownThing'{{$}}
int unclosed(Name a
int last;
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-1]]:1: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-3]]:13: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-4]]:14: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-after-errors.check.c:[[@LINE-176]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: END
