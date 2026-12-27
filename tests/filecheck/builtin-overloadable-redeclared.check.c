// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A function of the name of a builtin with the attribute overloadable: another one if its parameters
// are others.
// clang-format off
long abs(char *) __attribute__((overloadable));
void f1(void) { long labs(char *) __attribute__((overloadable)); }
long llabs(int) __attribute__((overloadable));
long strlen(char *);
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:6: warning: incompatible redeclaration of library function 'strlen'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:6: note: 'strlen' is a builtin with type 'unsigned long (const char *)'{{$}}
char *strcat(char *, char *) __attribute__((overloadable));
void f2(void) { long putchar(int) __attribute__((overloadable)); }
void f3(void) { (void)strcmp; long strcmp(int) __attribute__((overloadable)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: call to undeclared library function 'strcmp' with type 'int (const char *, const char *)'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: note: include the header <string.h> or explicitly provide a declaration for 'strcmp'{{$}}
static long strncmp(int) __attribute__((overloadable));
int printf(char *, ...) __attribute__((overloadable));
int puts() __attribute__((overloadable));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: 'overloadable' function 'puts' must have a prototype{{$}}
// CHECK-NEXT: {{^}}END{{$}}
