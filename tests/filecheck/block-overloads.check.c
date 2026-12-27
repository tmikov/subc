// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Functions with the attribute `overloadable` in blocks: a set is of one scope, and a declaration is also
// compared with that of a closed block.
// clang-format off
#define O __attribute__((overloadable))
void f1(void) { int over1(int) O; float over1(float) O; _Static_assert(_Generic(over1(1), int: 1, default: 0), ""); _Static_assert(_Generic(over1(1.0f), float: 1, default: 0), ""); over1("a"); }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:182: error: no matching function for call to 'over1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: candidate function not viable: no known conversion from 'char[2]' to 'int' for 1st argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: note: candidate function not viable: no known conversion from 'char[2]' to 'float' for 1st argument{{$}}
void f2(void) { int over2(int) O; int over2(int) O; int over2(int); float over2(float) O; float over2(float) O; over2(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:57: error: redeclaration of 'over2' must have the 'overloadable' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: note: previous overload of function is here{{$}}
int over3(int) O; void f3(void) { float over3(float) O; over3(1); _Static_assert(_Generic(over3(1), int: 1, default: 0), ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:82: error: static assertion failed: {{$}}
int over4(int) O; float over4(float) O; void f4(void) { { char *over4(char *) O; over4("a"); over4(1); over4(1.0f); } over4("a"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:100: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'char *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:77: note: passing argument to parameter here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:110: error: passing 'float' to parameter of incompatible type 'char *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:77: note: passing argument to parameter here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:119: error: no matching function for call to 'over4'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:5: note: candidate function not viable: no known conversion from 'char[2]' to 'int' for 1st argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:25: note: candidate function not viable: no known conversion from 'char[2]' to 'float' for 1st argument{{$}}
void f5(void) { int over5(int) O; float over5(float) O; { char *over5(char *) O; over5(1); over5("a"); { float over5(float) O; over5(1.0); } } over5(1.0); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:88: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'char *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:77: note: passing argument to parameter here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:144: error: call to 'over5' is ambiguous{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:21: note: candidate function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:41: note: candidate function{{$}}
int over6(int) O; float over6(float) O; void f6(void) { int over6 = 1; over6(1); { int over6(int) O; over6(1); over6(1.0f); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:77: error: called object type 'int' is not a function or function pointer{{$}}
void f7(void) { int over7(int) O; float over7(float) O; over7(1); } void g7(void) { over7(1); int over7(int) O; over7("a"); float over7(float) O; over7("a"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:85: error: call to undeclared function 'over7'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:119: error: incompatible pointer to integer conversion passing 'char[2]' to parameter of type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:108: note: passing argument to parameter here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:147: error: no matching function for call to 'over7'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:99: note: candidate function not viable: no known conversion from 'char[2]' to 'int' for 1st argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:131: note: candidate function not viable: no known conversion from 'char[2]' to 'float' for 1st argument{{$}}
void f8(void) { int over8(int) O; } void g8(void) { float over8(float) O; over8(1); } void h8(void) { char *over8(char *) O; over8(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:132: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'char *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:121: note: passing argument to parameter here{{$}}
void f9(void) { int over9(int) O; } void g9(void) { float over9(int) O; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:59: error: conflicting types for 'over9'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: previous declaration is here{{$}}
void f10(void) { int over10(int) O; } void g10(void) { int over10(int); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:60: error: redeclaration of 'over10' must have the 'overloadable' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: previous overload of function is here{{$}}
void f11(void) { int over11(int) O; } void g11(void) { int over11(float); }
void f12(void) { int over12(int); } void g12(void) { int over12(float) O; }
void f13(void) { int over13(int); } void g13(void) { int over13(int) O; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: error: redeclaration of 'over13' must not have the 'overloadable' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: previous unmarked overload of function is here{{$}}
void f14(void) { int over14(int); int over14(float) O; int over14(char); over14(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:60: error: conflicting types for 'over14'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: previous declaration is here{{$}}
void f15(void) { int over15(int) O; float over15(float) O; } int over15(int) O; float over15(float) O; int k15 = sizeof(over15(1.0f)); int x15 = sizeof(over15("a"));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:153: error: no matching function for call to 'over15'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:66: note: candidate function not viable: no known conversion from 'char[2]' to 'int' for 1st argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:87: note: candidate function not viable: no known conversion from 'char[2]' to 'float' for 1st argument{{$}}
void f16(void) { int over16(int) O; float over16(float) O; } int over16(int); float over16(float);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:66: error: redeclaration of 'over16' must have the 'overloadable' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: previous overload of function is here{{$}}
void f17(void) { int over17(int) O; } float over17(int) O;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: error: conflicting types for 'over17'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: previous declaration is here{{$}}
void f18(void) { int over18(int) O; } int over18;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: redefinition of 'over18' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: previous definition is here{{$}}
int over19; void f19(void) { int over19(int) O; float over19(float) O; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: redefinition of 'over19' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous definition is here{{$}}
int over20(int) O; float over20(float) O; void f20(void) { extern int over20; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:71: error: redefinition of 'over20' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: note: previous definition is here{{$}}
int over21(int) O; float over21(float) O; void f21(void) { int (*p)(int) = over21; float (*q)(float) = over21; over21; (over21)(1); { char over21(char) O; int (*r)(int) = over21; char (*s)(char) = over21; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:112: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:162: error: incompatible function pointer types initializing 'int (*)(int)' with an expression of type 'char (char)'{{$}}
int over22(int); void f22(void) { int over22(int) O; int over22(float) O; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: redeclaration of 'over22' must not have the 'overloadable' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous unmarked overload of function is here{{$}}
int over23(int) O; void f23(void) { int over23(int); over23(1.0); } void g23(void) { int over23(float) O; int over23(float); over23(1.0f); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: error: redeclaration of 'over23' must have the 'overloadable' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous overload of function is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:111: error: redeclaration of 'over23' must have the 'overloadable' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:90: note: previous overload of function is here{{$}}
void f24(void) { int over24(int) O, over24(float) O; for (int over24(char) O; ; ) { over24('a'); break; } over24(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:63: error: non-variable declaration in 'for' loop{{$}}
void f25(int over25(int)) { int over25(float) O; { int over25(float) O; int over25(int) O; over25(1); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: redefinition of 'over25' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: note: previous definition is here{{$}}
static int over26(int) O; void f26(void) { int over26(int) O; float over26(float) O; over26(1); } static int over26(int) O { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:120: warning: omitting the parameter name in a function definition is a C23 extension{{$}}
// CHECK-NEXT: {{^}}END{{$}}
