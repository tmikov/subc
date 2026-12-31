// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only -isystem %S/Inputs/condition-warnings %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s
// RUN: { %subc --target=arm64-apple-macos -fsyntax-only -isystem %S/Inputs/condition-warnings %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s

// A `;` on the line of the `)` before it as the body of an `if`, a `switch` or a loop. The
// diagnostics are Clang 18's.
// clang-format off
#include <system-conditions.h>
int i, j, *p, f(int), f0(void);

// `if`.
void a01(void) { if (i) ; if (i); if (i)/* */; if (i) /* */ ; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:25: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:33: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:33: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:46: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:46: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:61: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:61: note: put the semicolon on a separate line to silence this warning{{$}}
void a02(void) { if (i)
  ;
  if (i) \
 ;
  if (i) /*
*/ ;
  if (i) // ;
    ;
}
void a03(void) { if (i) ; else j = 1; if (i) j = 1; else ;
  if (i) { } else ; if (i) ; else ; if (i) { } }
void a04(void) { if (i) L: ; if (i) { ; } }
void a05(void) { if (i) if (j) ; if (i) j = 1; else if (j) ; if (i) while (j) if (i) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:60: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:60: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:86: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:86: note: put the semicolon on a separate line to silence this warning{{$}}
void a06(void) { if (f(1),
      i) ; if (f(1)
  ) ; if (f(
  1)) ;
  if
  (i) ; if (i
  )
  ;
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:10: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:10: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:5: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:5: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:7: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:7: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:7: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:7: note: put the semicolon on a separate line to silence this warning{{$}}

// `switch`: the line is that of the last token before the `)`.
void b01(void) { switch (i) ; switch (i); switch (i) { } switch (i) L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: switch statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: warning: switch statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:41: note: put the semicolon on a separate line to silence this warning{{$}}
void b02(void) { switch (i)
  ;
  switch (i
  ) ;
  switch (i
  + 1) ;
  switch (f(1
  )) ;
  switch (i + sizeof "a"
  "b") ;
  switch (i /*
  */ ) ;
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:8: warning: switch statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:8: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:6: warning: switch statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:6: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:8: warning: switch statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:8: note: put the semicolon on a separate line to silence this warning{{$}}
void b03(void) { if (i) switch (j) ; while (i) switch (j) ;
  L: switch (i) ; do switch (i) ; while (j); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: warning: switch statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:36: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:59: warning: switch statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:59: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:17: warning: switch statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:17: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:33: warning: switch statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:33: note: put the semicolon on a separate line to silence this warning{{$}}

// Loops: only with a block, or a statement that starts further to the right, after them.
void c01(void) { while (i) ; { j = 1; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: note: put the semicolon on a separate line to silence this warning{{$}}
void c02(void) { while (i) ;
{ j = 1; } while (i) ;
  { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:28: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:28: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:22: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:22: note: put the semicolon on a separate line to silence this warning{{$}}
void c03(void) {
  while (i) ;
    j = 1;
  while (i) ;
  j = 1;
  while (i) ;
 j = 1;
  while (i) ; j = 1;
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:13: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:13: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:13: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:13: note: put the semicolon on a separate line to silence this warning{{$}}
void c04(void) {
  while (i)
    ;
  { j = 1; }
  while (i)
  ; j = 1;
  while (i
  ) ; j = 1;
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: put the semicolon on a separate line to silence this warning{{$}}
void c05(void) { for (; i; ) ; { j = 1; } for (; i; ) ;
                      j = 1;
                 for (; i; ) ;
                 j = 1;
                 for (int k = 0; k < 1; ++k) ; for (;;) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:30: warning: for loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:30: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:46: warning: for loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:46: note: put the semicolon on a separate line to silence this warning{{$}}
void c06(void) { while (i) ; ; while (i) ; int k; while (i) ; L: j = 1; while (i) ; if (j) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:42: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:42: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:61: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:61: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:83: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:83: note: put the semicolon on a separate line to silence this warning{{$}}
void c07(void) { while (i) ; while (j) ; while (i) ; do { } while (j);
  while (i) ; for (; j; ) { } while (i) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:28: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:40: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:40: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:52: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:52: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:13: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:13: note: put the semicolon on a separate line to silence this warning{{$}}
void c08(void) { while (i) ; f(1); while (i) ; (j = 1); while (i) ; ++j;
  while (i) ; *p = 1; while (i) ; return; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:28: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:46: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:46: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:67: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:67: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:13: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:13: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:33: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:33: note: put the semicolon on a separate line to silence this warning{{$}}
void c09(void) { L: while (i) ; { }
  if (j) while (i) ; { } while (j) while (i) ; { } do ; while (i) ; { } }
void c10(void) { while (i) L: ; { } while (i) { ; } { }
  while (i) { } { } while (i) f(1); { } while (i) ; }
void c11(void) { switch (i) { case 1: while (i) ; { } } switch (i) { while (i) ; case 1: { } } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:80: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:80: note: put the semicolon on a separate line to silence this warning{{$}}
void c12(void) {
  switch (i) {
    while (i) ;
  case 1: { }
    while (i) ;
    default: ;
  }
}
void c13(void) { { while (i) ; } { } if (j) { while (i) ; j = 1; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:57: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:57: note: put the semicolon on a separate line to silence this warning{{$}}
void c14(void) {
  while (i) ; __extension__ (j = 1);
  while (i) ;
  __extension__ (j = 1);
  while (i) ;
      __extension__ j = 1;
  while (i) ;
      __extension__ int k;
  while (i) ;
  __extension__ int m;
  while (i) ;
__extension__ int n;
  while (i) ;
  __attribute__((unused)) int o;
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:13: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:13: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:13: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:13: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:13: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:13: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:13: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:13: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:13: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:13: note: put the semicolon on a separate line to silence this warning{{$}}
void c15(void) {
  while (i) ;
  __attribute__((nomerge)) { f0(); }
  while (i) ;
  __attribute__((nomerge)) while (j) f0();
  while (i) ;
    __attribute__((nomerge)) while (j) f0();
  __attribute__((nomerge)) while (f0()) ; { }
  while (i) ;
    __attribute__((unused)) int k;
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:13: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:13: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:13: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:13: note: put the semicolon on a separate line to silence this warning{{$}}
void c16(void) {
	while (i) ;
        j = 1;
        while (i) ;
	j = 1;
	while (i) ;
	 j = 1;
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:12: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:12: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:12: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:12: note: put the semicolon on a separate line to silence this warning{{$}}
void c17(void) {
  while (i) ;
    _Static_assert(1, "");
  while (i) ;
    struct T { int a; };
  while (i) ;
    typedef int T;
  while (i) ;
    extern int g(int);
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:13: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:13: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:13: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:13: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:13: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:13: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:13: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:13: note: put the semicolon on a separate line to silence this warning{{$}}

// The order: loops at the end of their block.
void d01(void) { while (i) ; if (j) ; while (i) ; { while (i) ; { } } if (i = 1) ; switch (i) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:63: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:63: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:77: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:77: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:77: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:82: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:82: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:95: warning: switch statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:95: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:28: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:28: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:49: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:49: note: put the semicolon on a separate line to silence this warning{{$}}

// In macros. Nothing is said of a `;` after a macro without a token in it.
#define NOTHING
#define NOTHING_OF(x)
#define NOTHING_OF_NONE()
#define ID(x) x
#define SEMI ;
#define NOTHING_SEMI NOTHING ;
#define TWICE_NOTHING NOTHING NOTHING
#define CALLS_NOTHING NOTHING_OF_NONE()
#define ARGS(...) __VA_ARGS__
#define PASTE(x, y) x##y
#define IF if (i)
#define IF_EMPTY if (i) ;
#define IF_NOTHING if (i) NOTHING ;
#define LOOP while (i) ;
#define LOOP_OF(x) while (x)
#define PAREN(x) (x)
void e01(void) { if (i) NOTHING; if (i) NOTHING ; if (i) NOTHING_OF(1);
  if (i) NOTHING_OF_NONE(); if (i) NOTHING /* */ ; }
void e02(void) { if (i) ID(); if (i) ID(NOTHING) ; if (i) ID(TWICE_NOTHING) ;
  if (i) ARGS(); if (i) PASTE(,); }
void e03(void) { if (i) TWICE_NOTHING; if (i) CALLS_NOTHING;
  if (i) NOTHING TWICE_NOTHING; if (i) TWICE_NOTHING NOTHING; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:38: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:60: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:60: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:31: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:31: note: put the semicolon on a separate line to silence this warning{{$}}
void e04(void) { if (i) SEMI if (i) NOTHING_SEMI IF_EMPTY IF_NOTHING }
void e05(void) { if (i) ID(;) if (i) ID(NOTHING ;) IF ; IF NOTHING ;
  ID(if (i) ;) ID(if (i) NOTHING ;) ID(if (i)) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:28: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:49: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:49: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:55: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:55: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:13: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:13: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:34: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:34: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:48: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:48: note: put the semicolon on a separate line to silence this warning{{$}}
void e06(void) { if NOTHING (i) ; if (i NOTHING) ; if (NOTHING i NOTHING) NOTHING ;
  if (PAREN(i)) ; if PAREN(i) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:33: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:50: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:50: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:17: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:17: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:31: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:31: note: put the semicolon on a separate line to silence this warning{{$}}
void e07(void) { if (i)
  NOTHING ; if (i) NOTHING
  ; if (i)
  ID(;) ID(if (i)
  ;) if (i) ID(
  ;) }
void e08(void) { while (i) NOTHING ; { } while (i) ; NOTHING { }
  while (i) TWICE_NOTHING ; { } for (;;) NOTHING; { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:52: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:52: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:27: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:27: note: put the semicolon on a separate line to silence this warning{{$}}
void e09(void) { switch (i) NOTHING ; switch (i NOTHING) ; switch (ID(i)) ;
  switch PAREN(i) ; switch (i) TWICE_NOTHING ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:58: warning: switch statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:58: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:75: warning: switch statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:75: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:19: warning: switch statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:19: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:46: warning: switch statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:46: note: put the semicolon on a separate line to silence this warning{{$}}
void e10(void) { LOOP { } LOOP_OF(i) ; { } LOOP_OF(i) NOTHING ; { }
  ID(while (i) ; { }) ID(while (i) ;) { } while (i) ; ID({ }) }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:38: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:16: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:16: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:36: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:36: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:53: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:53: note: put the semicolon on a separate line to silence this warning{{$}}
void e11(void) {
  while (i) ;
    ID(j) = 1;
  while (i) ;
  ID(j) = 1;
  ID(while (i)) ;
    j = 1;
  ID(while) (i) ;
 ID( j = 1);
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:13: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:13: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:17: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:17: note: put the semicolon on a separate line to silence this warning{{$}}
void e12(void) { if (i) _Pragma("nothing") ; if (i) NOTHING _Pragma("nothing") ;
  if (i) _Pragma("nothing") NOTHING ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:44: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:80: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:80: note: put the semicolon on a separate line to silence this warning{{$}}
void e13(void) { SYS_IF_EMPTY(i) SYS_IF(i) ; SYS_IF(i) SYS_NOTHING ;
  if (i) SYS_SEMI if (SYS_PAREN(i)) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:44: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:37: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}END{{$}}
