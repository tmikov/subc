// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Function definitions with an identifier list of the names of library functions and other
// builtins, and `main`: the types are compared with the builtin's.
// clang-format off
double cos(a) double a; { return nope; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:34: error: use of undeclared identifier 'nope'{{$}}
double sin(double); double sin(a) double a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: error: use of undeclared identifier 'nope'{{$}}
double tan(); double tan(a) double a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:8: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition{{$}}
double exp(a) float a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: use of undeclared identifier 'nope'{{$}}
double log(a) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:8: warning: incompatible redeclaration of library function 'log'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:8: note: 'log' is a builtin with type 'double (double)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:31: error: use of undeclared identifier 'nope'{{$}}
float cosf(a) float a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: warning: promoted type 'double' of K&R function parameter is not compatible with the parameter type 'float' declared in a previous prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: error: use of undeclared identifier 'nope'{{$}}
float sinf(float); float sinf(a) float a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: warning: promoted type 'double' of K&R function parameter is not compatible with the parameter type 'float' declared in a previous prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:17: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:52: error: use of undeclared identifier 'nope'{{$}}
float tanf(a) double a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:7: warning: incompatible redeclaration of library function 'tanf'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:7: note: 'tanf' is a builtin with type 'float (float)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:34: error: use of undeclared identifier 'nope'{{$}}
void *malloc(n) unsigned long n; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: use of undeclared identifier 'nope'{{$}}
void *calloc(n, m) unsigned n, m; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:7: warning: incompatible redeclaration of library function 'calloc'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:7: note: 'calloc' is a builtin with type 'void *(unsigned long, unsigned long)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:44: error: use of undeclared identifier 'nope'{{$}}
int printf(s) const char *s; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: use of undeclared identifier 'nope'{{$}}
int puts(s) char *s; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
double floor(a) char *a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:8: warning: incompatible redeclaration of library function 'floor'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:8: note: 'floor' is a builtin with type 'double (double)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:35: error: use of undeclared identifier 'nope'{{$}}
int abs(a) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: use of undeclared identifier 'nope'{{$}}
long labs(a) long a; { return nope; } long labs();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: use of undeclared identifier 'nope'{{$}}
static double fabs(a) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int toupper(a) char a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: use of undeclared identifier 'nope'{{$}}
int tolower(a, b) int a, b; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: incompatible redeclaration of library function 'tolower'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: 'tolower' is a builtin with type 'int (int)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:38: error: use of undeclared identifier 'nope'{{$}}
int isalpha(a) { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: parameter 'a' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: error: use of undeclared identifier 'nope'{{$}}
int __builtin_expect(a) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: conflicting types for '__builtin_expect'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: '__builtin_expect' is a builtin with type 'long (long, long)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}

void calls(void) {
  cos(1); cos(1, 2); cos(); cos("x");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: warning: too many arguments in call to 'cos'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: warning: too few arguments in call to 'cos'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:33: error: passing 'char[2]' to parameter of incompatible type 'double'{{$}}
  sin(1, 2); sin("x");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: warning: too many arguments in call to 'sin'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: error: passing 'char[2]' to parameter of incompatible type 'double'{{$}}
  tan(); tan("x");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:7: warning: too few arguments in call to 'tan'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: error: passing 'char[2]' to parameter of incompatible type 'double'{{$}}
  log(1); log("x"); log();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: incompatible pointer to integer conversion passing 'char[2]' to parameter of type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: warning: too few arguments in call to 'log'{{$}}
  cosf("x"); cosf();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:8: error: passing 'char[2]' to parameter of incompatible type 'float'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: warning: too few arguments in call to 'cosf'{{$}}
  malloc(1); malloc();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: warning: too few arguments in call to 'malloc'{{$}}
  calloc(1); calloc("x", 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: warning: too few arguments in call to 'calloc'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: incompatible pointer to integer conversion passing 'char[2]' to parameter of type 'unsigned int'{{$}}
  floor(1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:9: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'char *'{{$}}
  puts("x", 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: warning: too many arguments in call to 'puts'{{$}}
  abs(1, 2); labs(1, 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: warning: too many arguments in call to 'abs'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: error: too many arguments to function call, expected 1, have 2{{$}}
  fabs();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:8: warning: too few arguments in call to 'fabs'{{$}}
}
int main(argc, argv) int argc; char *argv[]; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:55: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void *memmove(a, b) void *a; const void *b; { return a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:7: warning: incompatible redeclaration of library function 'memmove'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:7: note: 'memmove' is a builtin with type 'void *(void *, const void *, unsigned long)'{{$}}
void *mempcpy(a, b, c, d) void *a; const void *b; unsigned long c; int d; { return a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:7: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}END{{$}}
