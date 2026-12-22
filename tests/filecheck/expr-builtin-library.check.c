// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=aarch64-linux-gnu; o --target=arm64-apple-macos; echo END; } | %filecheck %s

// The builtins of Clang's table: a builtin is declared where its name is first used, with
// Clang's type for it (shown by redeclaring arrays sized by calls), and made visible; a library
// function so declared (by any use) is Clang's default error with its type and the note that
// names its header; a library function whose type needs FILE, called, is an implicit declaration
// with Clang's warning about its header; a name not in the table is an unknown builtin.
// Redeclarations: a library function with another type (`incompatible redeclaration of library
// function`, before and after its first use), another builtin with another type (`conflicting
// types`), each with the note that gives the builtin's type.
// clang-format off
int b1[sizeof(__builtin_abs(1))]; int b1[1];
int b2[sizeof(__builtin_fabs(1.0))]; int b2[1];
int b3[sizeof(__builtin_popcountll(1))]; int b3[1];
int b4[sizeof(__builtin_labs(1))]; int b4[1];
int b5[sizeof(__builtin_memcpy((void *)0, (void *)0, 1))]; int b5[1];
int b6[sizeof(__builtin_cabs((_Complex double)1))]; int b6[1];
int b7[sizeof(__builtin_unreachable)];
int b8 = sizeof(__builtin_strlen);
int b9 = sizeof(__builtin_no_such_thing(1));
int l1 = sizeof(abs);
int l2 = sizeof(&strlen);
int l3[sizeof(strlen("x"))]; int l3[1];
int l4[sizeof(fabs(1.0f))]; int l4[1];
int l5 = sizeof(fprintf(0, ""));
int l6 = sizeof(setjmp(0));
int l7[sizeof(abs(1))]; int l7[1];
void exit(int);
long labs(long);
double sqrt(int);
int printf(int);
int l8 = sizeof(strtol("1", 0, 10)); int strtol(int);
int c1 = sizeof(__builtin_inf()); float __builtin_inf(void);
int c2 = sizeof(__builtin_strlen("x")); int __builtin_strlen(int);
float __builtin_huge_valf(int);
double __builtin_nan(const char *);

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:12:39: error: redefinition of 'b1' with a different type: 'int[1]' vs 'int[4]'
// CHECK-NEXT: {{.*}}.c:12:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:13:42: error: redefinition of 'b2' with a different type: 'int[1]' vs 'int[8]'
// CHECK-NEXT: {{.*}}.c:13:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:14:46: error: redefinition of 'b3' with a different type: 'int[1]' vs 'int[4]'
// CHECK-NEXT: {{.*}}.c:14:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:40: error: redefinition of 'b4' with a different type: 'int[1]' vs 'int[8]'
// CHECK-NEXT: {{.*}}.c:15:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:16:64: error: redefinition of 'b5' with a different type: 'int[1]' vs 'int[8]'
// CHECK-NEXT: {{.*}}.c:16:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:57: error: redefinition of 'b6' with a different type: 'int[1]' vs 'int[8]'
// CHECK-NEXT: {{.*}}.c:17:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:18:14: error: builtin functions must be directly called
// CHECK-NEXT: {{.*}}.c:19:16: error: builtin functions must be directly called
// CHECK-NEXT: {{.*}}.c:20:17: error: use of unknown builtin '__builtin_no_such_thing'
// CHECK-NEXT: {{.*}}.c:21:17: error: call to undeclared library function 'abs' with type 'int (int)'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:21:17: note: include the header <stdlib.h> or explicitly provide a declaration for 'abs'
// CHECK-NEXT: {{.*}}.c:22:18: error: call to undeclared library function 'strlen' with type 'unsigned long (const char *)'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:22:18: note: include the header <string.h> or explicitly provide a declaration for 'strlen'
// CHECK-NEXT: {{.*}}.c:23:34: error: redefinition of 'l3' with a different type: 'int[1]' vs 'int[8]'
// CHECK-NEXT: {{.*}}.c:23:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:24:15: error: call to undeclared library function 'fabs' with type 'double (double)'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:24:15: note: include the header <math.h> or explicitly provide a declaration for 'fabs'
// CHECK-NEXT: {{.*}}.c:24:33: error: redefinition of 'l4' with a different type: 'int[1]' vs 'int[8]'
// CHECK-NEXT: {{.*}}.c:24:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:25:17: error: call to undeclared function 'fprintf'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:25:17: warning: declaration of built-in function 'fprintf' requires inclusion of the header <stdio.h>
// CHECK-NEXT: {{.*}}.c:26:17: error: call to undeclared function 'setjmp'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:27:29: error: redefinition of 'l7' with a different type: 'int[1]' vs 'int[4]'
// CHECK-NEXT: {{.*}}.c:27:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:30:8: warning: incompatible redeclaration of library function 'sqrt'
// CHECK-NEXT: {{.*}}.c:30:8: note: 'sqrt' is a builtin with type 'double (double)'
// CHECK-NEXT: {{.*}}.c:31:5: warning: incompatible redeclaration of library function 'printf'
// CHECK-NEXT: {{.*}}.c:31:5: note: 'printf' is a builtin with type 'int (const char *, ...)'
// CHECK-NEXT: {{.*}}.c:32:17: error: call to undeclared library function 'strtol' with type 'long (const char *, char **, int)'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:32:17: note: include the header <stdlib.h> or explicitly provide a declaration for 'strtol'
// CHECK-NEXT: {{.*}}.c:32:42: warning: incompatible redeclaration of library function 'strtol'
// CHECK-NEXT: {{.*}}.c:32:17: note: 'strtol' is a builtin with type 'long (const char *, char **, int)'
// CHECK-NEXT: {{.*}}.c:33:41: error: conflicting types for '__builtin_inf'
// CHECK-NEXT: {{.*}}.c:33:17: note: '__builtin_inf' is a builtin with type 'double (void)'
// CHECK-NEXT: {{.*}}.c:34:45: error: conflicting types for '__builtin_strlen'
// CHECK-NEXT: {{.*}}.c:19:17: note: '__builtin_strlen' is a builtin with type 'unsigned long (const char *)'
// CHECK-NEXT: {{.*}}.c:35:7: error: conflicting types for '__builtin_huge_valf'
// CHECK-NEXT: {{.*}}.c:35:7: note: '__builtin_huge_valf' is a builtin with type 'float (void)'
// CHECK-NEXT: {{^}}== --target=aarch64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:12:39: error: redefinition of 'b1' with a different type: 'int[1]' vs 'int[4]'
// CHECK-NEXT: {{.*}}.c:12:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:13:42: error: redefinition of 'b2' with a different type: 'int[1]' vs 'int[8]'
// CHECK-NEXT: {{.*}}.c:13:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:14:46: error: redefinition of 'b3' with a different type: 'int[1]' vs 'int[4]'
// CHECK-NEXT: {{.*}}.c:14:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:40: error: redefinition of 'b4' with a different type: 'int[1]' vs 'int[8]'
// CHECK-NEXT: {{.*}}.c:15:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:16:64: error: redefinition of 'b5' with a different type: 'int[1]' vs 'int[8]'
// CHECK-NEXT: {{.*}}.c:16:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:57: error: redefinition of 'b6' with a different type: 'int[1]' vs 'int[8]'
// CHECK-NEXT: {{.*}}.c:17:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:18:14: error: builtin functions must be directly called
// CHECK-NEXT: {{.*}}.c:19:16: error: builtin functions must be directly called
// CHECK-NEXT: {{.*}}.c:20:17: error: use of unknown builtin '__builtin_no_such_thing'
// CHECK-NEXT: {{.*}}.c:21:17: error: call to undeclared library function 'abs' with type 'int (int)'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:21:17: note: include the header <stdlib.h> or explicitly provide a declaration for 'abs'
// CHECK-NEXT: {{.*}}.c:22:18: error: call to undeclared library function 'strlen' with type 'unsigned long (const char *)'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:22:18: note: include the header <string.h> or explicitly provide a declaration for 'strlen'
// CHECK-NEXT: {{.*}}.c:23:34: error: redefinition of 'l3' with a different type: 'int[1]' vs 'int[8]'
// CHECK-NEXT: {{.*}}.c:23:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:24:15: error: call to undeclared library function 'fabs' with type 'double (double)'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:24:15: note: include the header <math.h> or explicitly provide a declaration for 'fabs'
// CHECK-NEXT: {{.*}}.c:24:33: error: redefinition of 'l4' with a different type: 'int[1]' vs 'int[8]'
// CHECK-NEXT: {{.*}}.c:24:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:25:17: error: call to undeclared function 'fprintf'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:25:17: warning: declaration of built-in function 'fprintf' requires inclusion of the header <stdio.h>
// CHECK-NEXT: {{.*}}.c:26:17: error: call to undeclared function 'setjmp'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:27:29: error: redefinition of 'l7' with a different type: 'int[1]' vs 'int[4]'
// CHECK-NEXT: {{.*}}.c:27:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:30:8: warning: incompatible redeclaration of library function 'sqrt'
// CHECK-NEXT: {{.*}}.c:30:8: note: 'sqrt' is a builtin with type 'double (double)'
// CHECK-NEXT: {{.*}}.c:31:5: warning: incompatible redeclaration of library function 'printf'
// CHECK-NEXT: {{.*}}.c:31:5: note: 'printf' is a builtin with type 'int (const char *, ...)'
// CHECK-NEXT: {{.*}}.c:32:17: error: call to undeclared library function 'strtol' with type 'long (const char *, char **, int)'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:32:17: note: include the header <stdlib.h> or explicitly provide a declaration for 'strtol'
// CHECK-NEXT: {{.*}}.c:32:42: warning: incompatible redeclaration of library function 'strtol'
// CHECK-NEXT: {{.*}}.c:32:17: note: 'strtol' is a builtin with type 'long (const char *, char **, int)'
// CHECK-NEXT: {{.*}}.c:33:41: error: conflicting types for '__builtin_inf'
// CHECK-NEXT: {{.*}}.c:33:17: note: '__builtin_inf' is a builtin with type 'double (void)'
// CHECK-NEXT: {{.*}}.c:34:45: error: conflicting types for '__builtin_strlen'
// CHECK-NEXT: {{.*}}.c:19:17: note: '__builtin_strlen' is a builtin with type 'unsigned long (const char *)'
// CHECK-NEXT: {{.*}}.c:35:7: error: conflicting types for '__builtin_huge_valf'
// CHECK-NEXT: {{.*}}.c:35:7: note: '__builtin_huge_valf' is a builtin with type 'float (void)'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:12:39: error: redefinition of 'b1' with a different type: 'int[1]' vs 'int[4]'
// CHECK-NEXT: {{.*}}.c:12:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:13:42: error: redefinition of 'b2' with a different type: 'int[1]' vs 'int[8]'
// CHECK-NEXT: {{.*}}.c:13:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:14:46: error: redefinition of 'b3' with a different type: 'int[1]' vs 'int[4]'
// CHECK-NEXT: {{.*}}.c:14:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:40: error: redefinition of 'b4' with a different type: 'int[1]' vs 'int[8]'
// CHECK-NEXT: {{.*}}.c:15:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:16:64: error: redefinition of 'b5' with a different type: 'int[1]' vs 'int[8]'
// CHECK-NEXT: {{.*}}.c:16:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:57: error: redefinition of 'b6' with a different type: 'int[1]' vs 'int[8]'
// CHECK-NEXT: {{.*}}.c:17:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:18:14: error: builtin functions must be directly called
// CHECK-NEXT: {{.*}}.c:19:16: error: builtin functions must be directly called
// CHECK-NEXT: {{.*}}.c:20:17: error: use of unknown builtin '__builtin_no_such_thing'
// CHECK-NEXT: {{.*}}.c:21:17: error: call to undeclared library function 'abs' with type 'int (int)'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:21:17: note: include the header <stdlib.h> or explicitly provide a declaration for 'abs'
// CHECK-NEXT: {{.*}}.c:22:18: error: call to undeclared library function 'strlen' with type 'unsigned long (const char *)'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:22:18: note: include the header <string.h> or explicitly provide a declaration for 'strlen'
// CHECK-NEXT: {{.*}}.c:23:34: error: redefinition of 'l3' with a different type: 'int[1]' vs 'int[8]'
// CHECK-NEXT: {{.*}}.c:23:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:24:15: error: call to undeclared library function 'fabs' with type 'double (double)'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:24:15: note: include the header <math.h> or explicitly provide a declaration for 'fabs'
// CHECK-NEXT: {{.*}}.c:24:33: error: redefinition of 'l4' with a different type: 'int[1]' vs 'int[8]'
// CHECK-NEXT: {{.*}}.c:24:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:25:17: error: call to undeclared function 'fprintf'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:25:17: warning: declaration of built-in function 'fprintf' requires inclusion of the header <stdio.h>
// CHECK-NEXT: {{.*}}.c:26:17: error: call to undeclared function 'setjmp'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:27:29: error: redefinition of 'l7' with a different type: 'int[1]' vs 'int[4]'
// CHECK-NEXT: {{.*}}.c:27:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:30:8: warning: incompatible redeclaration of library function 'sqrt'
// CHECK-NEXT: {{.*}}.c:30:8: note: 'sqrt' is a builtin with type 'double (double)'
// CHECK-NEXT: {{.*}}.c:31:5: warning: incompatible redeclaration of library function 'printf'
// CHECK-NEXT: {{.*}}.c:31:5: note: 'printf' is a builtin with type 'int (const char *, ...)'
// CHECK-NEXT: {{.*}}.c:32:17: error: call to undeclared library function 'strtol' with type 'long (const char *, char **, int)'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:32:17: note: include the header <stdlib.h> or explicitly provide a declaration for 'strtol'
// CHECK-NEXT: {{.*}}.c:32:42: warning: incompatible redeclaration of library function 'strtol'
// CHECK-NEXT: {{.*}}.c:32:17: note: 'strtol' is a builtin with type 'long (const char *, char **, int)'
// CHECK-NEXT: {{.*}}.c:33:41: error: conflicting types for '__builtin_inf'
// CHECK-NEXT: {{.*}}.c:33:17: note: '__builtin_inf' is a builtin with type 'double (void)'
// CHECK-NEXT: {{.*}}.c:34:45: error: conflicting types for '__builtin_strlen'
// CHECK-NEXT: {{.*}}.c:19:17: note: '__builtin_strlen' is a builtin with type 'unsigned long (const char *)'
// CHECK-NEXT: {{.*}}.c:35:7: error: conflicting types for '__builtin_huge_valf'
// CHECK-NEXT: {{.*}}.c:35:7: note: '__builtin_huge_valf' is a builtin with type 'float (void)'
// CHECK-NEXT: {{^}}END{{$}}
