// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Functions and objects of the file scope with the name of a builtin that are none of it: a
// `static` one, an overload, an object; and an incomplete type named as it is, without its typedef
// name.
// clang-format off
static int strlen(int); int k1 = sizeof(strlen(1));
static float __builtin_abs(int); int k2 = sizeof(__builtin_abs(1));
int k3 = sizeof(strcmp); static int strcmp(int);
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:17: error: call to undeclared library function 'strcmp' with type 'int (const char *, const char *)'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: note: include the header <string.h> or explicitly provide a declaration for 'strcmp'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: error: static declaration of 'strcmp' follows non-static declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:17: note: 'strcmp' is a builtin with type 'int (const char *, const char *)'{{$}}
int k4 = sizeof(strcpy); static char *strcpy(char *, const char *);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: call to undeclared library function 'strcpy' with type 'char *(char *, const char *)'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: note: include the header <string.h> or explicitly provide a declaration for 'strcpy'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: error: static declaration of 'strcpy' follows non-static declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:17: note: 'strcpy' is a builtin with type 'char *(char *, const char *)'{{$}}
int k5 = sizeof(abs(1)); int abs(int) __attribute__((overloadable)); int abs(int);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: call to undeclared library function 'abs' with type 'int (int)'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: note: include the header <stdlib.h> or explicitly provide a declaration for 'abs'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:74: error: redeclaration of 'abs' must have the 'overloadable' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:30: note: previous overload of function is here{{$}}
int k6 = sizeof(labs(1)); int labs(float) __attribute__((overloadable)); int labs(int); int labs(char);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: call to undeclared library function 'labs' with type 'long (long)'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: note: include the header <stdlib.h> or explicitly provide a declaration for 'labs'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:78: error: at most one overload for a given name may lack the 'overloadable' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:17: note: previous unmarked overload of function is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:93: error: at most one overload for a given name may lack the 'overloadable' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:17: note: previous unmarked overload of function is here{{$}}
int k9 = sizeof(__builtin_llabs(1)); int __builtin_llabs(int) __attribute__((overloadable)); int __builtin_llabs(int);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:98: error: redeclaration of '__builtin_llabs' must have the 'overloadable' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: note: previous overload of function is here{{$}}
int k10 = sizeof(strcat); static char *strcat(int) __attribute__((overloadable));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared library function 'strcat' with type 'char *(char *, const char *)'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: note: include the header <string.h> or explicitly provide a declaration for 'strcat'{{$}}
int k11 = sizeof(undeclared(1)); int undeclared(int) __attribute__((overloadable)); int undeclared(char) __attribute__((overloadable));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared function 'undeclared'; ISO C99 and later do not support implicit function declarations{{$}}
int strncmp; int __builtin_fabs;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: redefinition of 'strncmp' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: unguarded header; consider using #ifdef guards or #pragma once{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:18: error: redefinition of '__builtin_fabs' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:18: note: unguarded header; consider using #ifdef guards or #pragma once{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:18: note: previous definition is here{{$}}
typedef struct Later Later; Later *lp; int k12 = sizeof(lp->a), k13 = sizeof((*lp).a);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:59: error: incomplete definition of type 'struct Later'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: note: forward declaration of 'struct Later'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:83: error: incomplete definition of type 'struct Later'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:16: note: forward declaration of 'struct Later'{{$}}
struct Tag { int a; }; enum Tag wrong1; enum Tag *wrong2; int k14 = sizeof(*wrong2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: use of 'Tag' with tag type that does not match previous declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:8: note: previous use is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: error: use of 'Tag' with tag type that does not match previous declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:8: note: previous use is here{{$}}
// CHECK-NEXT: {{^}}END{{$}}
