// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The scope an implicit declaration is in: the innermost block, not the scope of a condition or of
// a prototype; the file's for a builtin.
// clang-format off
void ia1(void) { { callee1(); callee1(); } callee1(); { callee1(); } }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:20: error: call to undeclared function 'callee1'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: error: call to undeclared function 'callee1'; ISO C99 and later do not support implicit function declarations{{$}}
void ia2(void) { if (callee2()) { callee2(); } callee2(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: call to undeclared function 'callee2'; ISO C99 and later do not support implicit function declarations{{$}}
void ia3(void) { while (callee3()) ; do { callee3(); } while (callee3()); for (callee3(); callee3(); callee3()) { callee3(); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: call to undeclared function 'callee3'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:36: note: put the semicolon on a separate line to silence this warning{{$}}
void ia4(void) { if (1) { callee4(); } else { callee4(); } for (int i = callee4(); ; ) { callee4(); } callee4(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: call to undeclared function 'callee4'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: call to undeclared function 'callee4'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:73: error: call to undeclared function 'callee4'; ISO C99 and later do not support implicit function declarations{{$}}
void ia5(void) { { callee5(); } int callee5; { callee5(); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: call to undeclared function 'callee5'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:55: error: called object type 'int' is not a function or function pointer{{$}}
void ia6(void) { callee6(1); { float callee6(int); } } char callee6(int);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared function 'callee6'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: error: conflicting types for 'callee6'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:18: note: previous implicit declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:61: error: conflicting types for 'callee6'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:18: note: previous implicit declaration is here{{$}}
void ia7(void) { callee7(1); { int callee7(int); callee7(); } callee7(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared function 'callee7'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: note: did you mean 'callee6'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:61: note: 'callee6' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:58: error: too few arguments to function call, expected 1, have 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:36: note: 'callee7' declared here{{$}}
void ia8(void) { { int callee8(int); } callee8(); } void ic8(void) { callee8(1, 2); { callee8("a"); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: call to undeclared function 'callee8'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: error: too few arguments to function call, expected 1, have 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: note: 'callee8' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:70: error: call to undeclared function 'callee8'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:81: error: too many arguments to function call, expected 1, have 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:24: note: 'callee8' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:95: error: incompatible pointer to integer conversion passing 'char[2]' to parameter of type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:35: note: passing argument to parameter here{{$}}
void ia9(void) { { extern int callee9; } callee9(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: warning: use of out-of-scope declaration of 'callee9'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:49: error: called object type 'int' is not a function or function pointer{{$}}
void ia10(int a, int (*p)[callee10() + 1]) { callee10(); { callee10(); } int callee10; } int callee10(int, char);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: call to undeclared function 'callee10'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: note: did you mean 'callee6'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-28]]:61: note: 'callee6' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:94: error: conflicting types for 'callee10'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:27: note: previous implicit declaration is here{{$}}
void ia11(void) { int h11(int (*p)[callee11()]); callee11(); { callee11(); } } void ic11(void) { callee11(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: call to undeclared function 'callee11'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:98: error: call to undeclared function 'callee11'; ISO C99 and later do not support implicit function declarations{{$}}
void ia12(void) { (void)sizeof(struct { int a; int b[sizeof(callee12())]; }); callee12(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:61: error: call to undeclared function 'callee12'; ISO C99 and later do not support implicit function declarations{{$}}
void ia13(void) { (void)__builtin_abs(1); int __builtin_abs; } void ic13(void) { (void)__builtin_abs(2); }
void ia14(void) { (void)__builtin_labs(1); int __builtin_labs; } int __builtin_labs;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:70: error: redefinition of '__builtin_labs' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: note: previous definition is here{{$}}
void ia15(void) { (void)labs(1); int labs; { long labs(long); (void)labs(2); } } void ic15(void) { (void)labs(2); } int labs;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: call to undeclared library function 'labs' with type 'long (long)'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: note: include the header <stdlib.h> or explicitly provide a declaration for 'labs'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:121: error: redefinition of 'labs' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:25: note: previous definition is here{{$}}
void ia16(void) { { strcmp("a", "b"); } strcmp("a", "b"); } void ic16(void) { int strcmp(const char *, const char *); strcmp("", ""); { strcmp(""); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: call to undeclared library function 'strcmp' with type 'int (const char *, const char *)'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: include the header <string.h> or explicitly provide a declaration for 'strcmp'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:146: error: too few arguments to function call, expected 2, have 1{{$}}
void ia17(void) { int strcpy(int); strcpy(1); } void ic17(void) { strcpy(1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: incompatible redeclaration of library function 'strcpy'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: note: 'strcpy' is a builtin with type 'char *(char *, const char *)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:74: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'char *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:77: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'const char *'{{$}}
void ia18(int strcat) { strcat = 1; { extern char *strcat(char *, const char *); strcat(0, ""); } }
void ia19(void) { extern int strncmp; { strncmp("", "", 1); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: redefinition of 'strncmp' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: note: unguarded header; consider using #ifdef guards or #pragma once{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:30: note: previous definition is here{{$}}
void ia20(void) { fprintf(0, ""); { fprintf(0, ""); } int fprintf(int, ...); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: call to undeclared function 'fprintf'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: warning: declaration of built-in function 'fprintf' requires inclusion of the header <stdio.h>{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:59: error: conflicting types for 'fprintf'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:19: note: previous implicit declaration is here{{$}}
// CHECK-NEXT: {{^}}END{{$}}
