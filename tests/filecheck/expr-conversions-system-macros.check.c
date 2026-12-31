// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -isystem %S/Inputs/system-macros %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v "note: expanded from" | %filecheck %s

// Clang says nothing about most conversions whose context, the operator or the brace around the
// value, is in a macro of a system header, even if the value is an argument the user wrote.

#include <system-macros.h>

#define USER_LITERAL(e) (char){e}
#define USER_PASTE(a, b) a##b
#define THROUGH_USER(a) USER_PASTE(f, a)
#define THROUGH_SYSTEM(a) PASTE(f, a)

extern int i;
extern char c;
extern float fl;
enum E { A };
enum F { B };
extern enum E en;
struct S { char a; int k; int b : 3; };
extern struct S s;
int f1(char);
int fe(enum E);
int ff(float);

void literals(void) {
  c = LITERAL(300);
  c = USER_LITERAL(301);
  c = (char){302};
  c = LITERAL_SUM(303);
  c = LITERAL_300;
  c = LITERAL(1.5);
  i = LITERAL(i = 1.5);
  i = LITERAL(f1(304));
  i = ENUM_LITERAL(B);
  i = BOOL_LITERAL(1.5);
}
// CHECK: {{^}}{{.*}}:[[@LINE-5]]:19: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:20: warning: implicit conversion from 'int' to 'char' changes value from 301 to 45{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:14: warning: implicit conversion from 'int' to 'char' changes value from 302 to 46{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:17: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:18: warning: implicit conversion from 'int' to 'char' changes value from 304 to 48{{$}}

void operators(void) {
  c = ITSELF(300);
  c = ITSELF(1.5);
  en = ITSELF(B);
  i = ASSIGN(301);
  i = ASSIGN(1.5);
  i = ASSIGN_OP(=, 302);
  i = ASSIGN_ENUM(B);
  i = SUM(c = 303, 1);
  c = SUM(304, 1);
  c = SELECT(305, 2);
  i = NOT(1.5);
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:14: warning: implicit conversion from 'double' to 'char' changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:15: warning: implicit conversion from enumeration type 'enum F' to different enumeration type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:14: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:20: warning: implicit conversion from 'int' to 'char' changes value from 302 to 46{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:15: warning: implicit conversion from 'int' to 'char' changes value from 303 to 47{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:7: warning: implicit conversion from 'int' to 'char' changes value from 305 to 49{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:14: warning: implicit conversion from 'int' to 'char' changes value from 305 to 49{{$}}

void calls(void) {
  i = CALL_F(300);
  i = CALL_F(255);
  i = CALL(f1, 301);
  i = CALL(fe, B);
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: warning: implicit conversion from enumeration type 'enum F' to different enumeration type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:16: warning: implicit conversion from 'int' to 'char' changes value from 301 to 45{{$}}

// Not these.
void others(void) {
  i = ASSIGN_BITS(9);
  fl = FLOAT_LITERAL(16777217);
  i = BOOL_LITERAL(f1);
  i = NOT(f1);
  i = BOOL_LITERAL(2 << 3);
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:7: warning: implicit truncation from 'int' to bit-field changes value from 9 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:22: warning: converting the result of '<<' to a boolean always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:22: warning: implicit conversion from 'int' to 'float' changes value from 16777217 to 16777216{{$}}

// What `##` makes is where the `##` is.
void pasted(void) {
  i = PASTE(f, 1)(300);
  i = PASTE(f1, )(301);
  i = USER_PASTE(f, 1)(302);
  i = THROUGH_USER(1)(303);
  i = THROUGH_SYSTEM(1)(304);
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:19: warning: implicit conversion from 'int' to 'char' changes value from 301 to 45{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:24: warning: implicit conversion from 'int' to 'char' changes value from 302 to 46{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:23: warning: implicit conversion from 'int' to 'char' changes value from 303 to 47{{$}}

char g1 = ITSELF(300);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44{{$}}
char g2 = BRACED(301);
char g3[] = BRACED(302);
struct S g4 = BRACED(303);
struct S g5 = {BRACED(304), BRACED(1.5), 9};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: braces around scalar initializer{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: warning: braces around scalar initializer{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:42: warning: implicit truncation from 'int' to bit-field changes value from 9 to 1{{$}}
struct S g6 = {.b = ITSELF(9), .a = ITSELF(305)};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: warning: implicit truncation from 'int' to bit-field changes value from 9 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: warning: implicit conversion from 'int' to 'char' changes value from 305 to 49{{$}}
enum E g7 = BRACED(B);
enum E g8 = ITSELF(B);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: warning: implicit conversion from enumeration type 'enum F' to different enumeration type 'enum E'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
