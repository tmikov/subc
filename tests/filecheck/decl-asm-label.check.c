// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o; o -pedantic; o -pedantic-errors; o --target=aarch64-linux-gnu -pedantic-errors; o --target=arm64-apple-macos -pedantic-errors; o --target=x86_64-apple-macos -pedantic-errors; echo END; } | %filecheck %s

// Asm labels (`__asm__("name")`, `__asm("name")`; `asm` is an identifier) after a declarator,
// before its GNU attributes, and after the attributes of a function declarator: adjacent string
// literals joined, a conflicting label on a redeclaration, a label added after the definition,
// a label on a typedef (ignored, as in Clang) and on a parameter, the forms of the macOS SDK,
// and Clang's syntax errors with its recovery (after an error the declaration is dropped, its
// `;` left for an empty declaration).
// clang-format off
int f1(void) __asm__("ff");
int f1(void) __asm__("gg");
int f2(void) __asm("gg2");
int f2(void) { return 0; }
int f3(void) { return 0; }
int f3(void) __asm__("hh");
extern int v1 __asm__("vv");
extern int v1 __asm__("ww");
extern int v2 __asm__("a" "b");
extern int v2 __asm__("ab");
extern int v3 __asm__("v3");
extern int v3;
extern int v3 __asm__("v4");
int f4(void);
int f4(void) __asm__("f4x");
int f5(void) { return 0; }
int f5(void) __asm__("f5x") __attribute__((unused));
void f6(void) __attribute__((unused)) __asm__("renamed");
void f7(void) __attribute__((unused)) __asm__("r7") __attribute__((noreturn));
int x1 __attribute__((unused)) __asm__("x2");
int a1, f8(void) __attribute__((unused)) __asm__("y8");
int f9(void) __asm__("q") { return 0; }
typedef int T1 __asm__("T1");
void f10(int p __asm__("p"));
int fstat(int, char *) __asm("_" "fstat" "$INODE64");
extern long timezone __asm("_" "timezone" );
int b1 __asm__(foo);
int b2 __asm__(L"x");
int b3 __asm__(u8"x");
int b4 __asm__(u"x");
int b5 __asm__("a" U"b");
int b6 __asm__("");
int b7 __asm__;
int b8 __asm__ "x";
int b9 __asm__("c";
int b10, b11 __asm__(L"y"), b12;
int asm;
int q1(void) __asm__ volatile ("x1");
int q2(void) __asm__ inline ("x2");
int q3(void) __asm__ goto ("x3");
int q4(void) __asm__ volatile volatile ("x4");
int q5(void) __asm__ __volatile__ ("x5");
int q6 __asm__ volatile("q6");
int q1(void) __asm__("x2");

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== {{$}}
// CHECK-NEXT: {{.*}}.c:11:5: error: conflicting asm label
// CHECK-NEXT: {{.*}}.c:10:22: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:15:22: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:14:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:12: error: conflicting asm label
// CHECK-NEXT: {{.*}}.c:16:23: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:22:12: error: conflicting asm label
// CHECK-NEXT: {{.*}}.c:20:23: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:26:22: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:25:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:26:44: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:25:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:29:31: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:30:41: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:31:26: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:33:16: error: expected ')'
// CHECK-NEXT: {{.*}}.c:33:9: note: to match this '('
// CHECK-NEXT: {{.*}}.c:36:16: error: expected string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:37:20: error: cannot use wide string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:38:21: error: cannot use unicode string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:39:20: error: cannot use unicode string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:40:24: error: cannot use unicode string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:41:18: error: cannot use an empty string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:42:15: error: expected '(' after 'asm'
// CHECK-NEXT: {{.*}}.c:43:16: error: expected '(' after 'asm'
// CHECK-NEXT: {{.*}}.c:44:19: error: expected ')'
// CHECK-NEXT: {{.*}}.c:44:15: note: to match this '('
// CHECK-NEXT: {{.*}}.c:45:26: error: cannot use wide string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:47:22: error: meaningless 'volatile' on asm outside function
// CHECK-NEXT: {{.*}}.c:48:22: error: meaningless 'inline' on asm outside function
// CHECK-NEXT: {{.*}}.c:49:22: error: meaningless 'goto' on asm outside function
// CHECK-NEXT: {{.*}}.c:50:22: error: meaningless 'volatile' on asm outside function
// CHECK-NEXT: {{.*}}.c:50:31: error: expected '(' after 'asm'
// CHECK-NEXT: {{.*}}.c:51:22: error: meaningless 'volatile' on asm outside function
// CHECK-NEXT: {{.*}}.c:52:16: error: meaningless 'volatile' on asm outside function
// CHECK-NEXT: {{.*}}.c:53:5: error: conflicting asm label
// CHECK-NEXT: {{.*}}.c:47:32: note: previous declaration is here
// CHECK-NEXT: {{^}}== -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:11:5: error: conflicting asm label
// CHECK-NEXT: {{.*}}.c:10:22: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:15:22: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:14:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:12: error: conflicting asm label
// CHECK-NEXT: {{.*}}.c:16:23: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:22:12: error: conflicting asm label
// CHECK-NEXT: {{.*}}.c:20:23: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:26:22: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:25:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:26:44: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:25:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:29:31: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:30:41: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:31:26: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:33:16: error: expected ')'
// CHECK-NEXT: {{.*}}.c:33:9: note: to match this '('
// CHECK-NEXT: {{.*}}.c:36:16: error: expected string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:36:20: warning: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:37:20: error: cannot use wide string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:37:21: warning: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:38:21: error: cannot use unicode string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:38:22: warning: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:39:20: error: cannot use unicode string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:39:21: warning: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:40:24: error: cannot use unicode string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:40:25: warning: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:41:18: error: cannot use an empty string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:41:19: warning: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:42:15: error: expected '(' after 'asm'
// CHECK-NEXT: {{.*}}.c:42:15: warning: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:43:16: error: expected '(' after 'asm'
// CHECK-NEXT: {{.*}}.c:43:19: warning: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:44:19: error: expected ')'
// CHECK-NEXT: {{.*}}.c:44:15: note: to match this '('
// CHECK-NEXT: {{.*}}.c:45:26: error: cannot use wide string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:47:22: error: meaningless 'volatile' on asm outside function
// CHECK-NEXT: {{.*}}.c:48:22: error: meaningless 'inline' on asm outside function
// CHECK-NEXT: {{.*}}.c:49:22: error: meaningless 'goto' on asm outside function
// CHECK-NEXT: {{.*}}.c:50:22: error: meaningless 'volatile' on asm outside function
// CHECK-NEXT: {{.*}}.c:50:31: error: expected '(' after 'asm'
// CHECK-NEXT: {{.*}}.c:50:46: warning: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:51:22: error: meaningless 'volatile' on asm outside function
// CHECK-NEXT: {{.*}}.c:52:16: error: meaningless 'volatile' on asm outside function
// CHECK-NEXT: {{.*}}.c:53:5: error: conflicting asm label
// CHECK-NEXT: {{.*}}.c:47:32: note: previous declaration is here
// CHECK-NEXT: {{^}}== -pedantic-errors{{$}}
// CHECK-NEXT: {{.*}}.c:11:5: error: conflicting asm label
// CHECK-NEXT: {{.*}}.c:10:22: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:15:22: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:14:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:12: error: conflicting asm label
// CHECK-NEXT: {{.*}}.c:16:23: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:22:12: error: conflicting asm label
// CHECK-NEXT: {{.*}}.c:20:23: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:26:22: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:25:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:26:44: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:25:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:29:31: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:30:41: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:31:26: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:33:16: error: expected ')'
// CHECK-NEXT: {{.*}}.c:33:9: note: to match this '('
// CHECK-NEXT: {{.*}}.c:36:16: error: expected string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:36:20: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:37:20: error: cannot use wide string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:37:21: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:38:21: error: cannot use unicode string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:38:22: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:39:20: error: cannot use unicode string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:39:21: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:40:24: error: cannot use unicode string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:40:25: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:41:18: error: cannot use an empty string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:41:19: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:42:15: error: expected '(' after 'asm'
// CHECK-NEXT: {{.*}}.c:42:15: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:43:16: error: expected '(' after 'asm'
// CHECK-NEXT: {{.*}}.c:43:19: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:44:19: error: expected ')'
// CHECK-NEXT: {{.*}}.c:44:15: note: to match this '('
// CHECK-NEXT: {{.*}}.c:45:26: error: cannot use wide string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:47:22: error: meaningless 'volatile' on asm outside function
// CHECK-NEXT: {{.*}}.c:48:22: error: meaningless 'inline' on asm outside function
// CHECK-NEXT: {{.*}}.c:49:22: error: meaningless 'goto' on asm outside function
// CHECK-NEXT: {{.*}}.c:50:22: error: meaningless 'volatile' on asm outside function
// CHECK-NEXT: {{.*}}.c:50:31: error: expected '(' after 'asm'
// CHECK-NEXT: {{.*}}.c:50:46: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:51:22: error: meaningless 'volatile' on asm outside function
// CHECK-NEXT: {{.*}}.c:52:16: error: meaningless 'volatile' on asm outside function
// CHECK-NEXT: {{.*}}.c:53:5: error: conflicting asm label
// CHECK-NEXT: {{.*}}.c:47:32: note: previous declaration is here
// CHECK-NEXT: {{^}}== --target=aarch64-linux-gnu -pedantic-errors{{$}}
// CHECK-NEXT: {{.*}}.c:11:5: error: conflicting asm label
// CHECK-NEXT: {{.*}}.c:10:22: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:15:22: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:14:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:12: error: conflicting asm label
// CHECK-NEXT: {{.*}}.c:16:23: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:22:12: error: conflicting asm label
// CHECK-NEXT: {{.*}}.c:20:23: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:26:22: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:25:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:26:44: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:25:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:29:31: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:30:41: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:31:26: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:33:16: error: expected ')'
// CHECK-NEXT: {{.*}}.c:33:9: note: to match this '('
// CHECK-NEXT: {{.*}}.c:36:16: error: expected string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:36:20: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:37:20: error: cannot use wide string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:37:21: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:38:21: error: cannot use unicode string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:38:22: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:39:20: error: cannot use unicode string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:39:21: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:40:24: error: cannot use unicode string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:40:25: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:41:18: error: cannot use an empty string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:41:19: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:42:15: error: expected '(' after 'asm'
// CHECK-NEXT: {{.*}}.c:42:15: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:43:16: error: expected '(' after 'asm'
// CHECK-NEXT: {{.*}}.c:43:19: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:44:19: error: expected ')'
// CHECK-NEXT: {{.*}}.c:44:15: note: to match this '('
// CHECK-NEXT: {{.*}}.c:45:26: error: cannot use wide string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:47:22: error: meaningless 'volatile' on asm outside function
// CHECK-NEXT: {{.*}}.c:48:22: error: meaningless 'inline' on asm outside function
// CHECK-NEXT: {{.*}}.c:49:22: error: meaningless 'goto' on asm outside function
// CHECK-NEXT: {{.*}}.c:50:22: error: meaningless 'volatile' on asm outside function
// CHECK-NEXT: {{.*}}.c:50:31: error: expected '(' after 'asm'
// CHECK-NEXT: {{.*}}.c:50:46: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:51:22: error: meaningless 'volatile' on asm outside function
// CHECK-NEXT: {{.*}}.c:52:16: error: meaningless 'volatile' on asm outside function
// CHECK-NEXT: {{.*}}.c:53:5: error: conflicting asm label
// CHECK-NEXT: {{.*}}.c:47:32: note: previous declaration is here
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic-errors{{$}}
// CHECK-NEXT: {{.*}}.c:11:5: error: conflicting asm label
// CHECK-NEXT: {{.*}}.c:10:22: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:15:22: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:14:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:12: error: conflicting asm label
// CHECK-NEXT: {{.*}}.c:16:23: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:22:12: error: conflicting asm label
// CHECK-NEXT: {{.*}}.c:20:23: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:26:22: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:25:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:26:44: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:25:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:29:31: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:30:41: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:31:26: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:33:16: error: expected ')'
// CHECK-NEXT: {{.*}}.c:33:9: note: to match this '('
// CHECK-NEXT: {{.*}}.c:36:16: error: expected string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:36:20: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:37:20: error: cannot use wide string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:37:21: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:38:21: error: cannot use unicode string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:38:22: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:39:20: error: cannot use unicode string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:39:21: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:40:24: error: cannot use unicode string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:40:25: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:41:18: error: cannot use an empty string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:41:19: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:42:15: error: expected '(' after 'asm'
// CHECK-NEXT: {{.*}}.c:42:15: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:43:16: error: expected '(' after 'asm'
// CHECK-NEXT: {{.*}}.c:43:19: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:44:19: error: expected ')'
// CHECK-NEXT: {{.*}}.c:44:15: note: to match this '('
// CHECK-NEXT: {{.*}}.c:45:26: error: cannot use wide string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:47:22: error: meaningless 'volatile' on asm outside function
// CHECK-NEXT: {{.*}}.c:48:22: error: meaningless 'inline' on asm outside function
// CHECK-NEXT: {{.*}}.c:49:22: error: meaningless 'goto' on asm outside function
// CHECK-NEXT: {{.*}}.c:50:22: error: meaningless 'volatile' on asm outside function
// CHECK-NEXT: {{.*}}.c:50:31: error: expected '(' after 'asm'
// CHECK-NEXT: {{.*}}.c:50:46: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:51:22: error: meaningless 'volatile' on asm outside function
// CHECK-NEXT: {{.*}}.c:52:16: error: meaningless 'volatile' on asm outside function
// CHECK-NEXT: {{.*}}.c:53:5: error: conflicting asm label
// CHECK-NEXT: {{.*}}.c:47:32: note: previous declaration is here
// CHECK-NEXT: {{^}}== --target=x86_64-apple-macos -pedantic-errors{{$}}
// CHECK-NEXT: {{.*}}.c:11:5: error: conflicting asm label
// CHECK-NEXT: {{.*}}.c:10:22: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:15:22: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:14:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:12: error: conflicting asm label
// CHECK-NEXT: {{.*}}.c:16:23: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:22:12: error: conflicting asm label
// CHECK-NEXT: {{.*}}.c:20:23: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:26:22: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:25:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:26:44: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:25:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:29:31: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:30:41: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:31:26: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:33:16: error: expected ')'
// CHECK-NEXT: {{.*}}.c:33:9: note: to match this '('
// CHECK-NEXT: {{.*}}.c:36:16: error: expected string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:36:20: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:37:20: error: cannot use wide string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:37:21: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:38:21: error: cannot use unicode string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:38:22: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:39:20: error: cannot use unicode string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:39:21: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:40:24: error: cannot use unicode string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:40:25: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:41:18: error: cannot use an empty string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:41:19: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:42:15: error: expected '(' after 'asm'
// CHECK-NEXT: {{.*}}.c:42:15: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:43:16: error: expected '(' after 'asm'
// CHECK-NEXT: {{.*}}.c:43:19: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:44:19: error: expected ')'
// CHECK-NEXT: {{.*}}.c:44:15: note: to match this '('
// CHECK-NEXT: {{.*}}.c:45:26: error: cannot use wide string literal in 'asm'
// CHECK-NEXT: {{.*}}.c:47:22: error: meaningless 'volatile' on asm outside function
// CHECK-NEXT: {{.*}}.c:48:22: error: meaningless 'inline' on asm outside function
// CHECK-NEXT: {{.*}}.c:49:22: error: meaningless 'goto' on asm outside function
// CHECK-NEXT: {{.*}}.c:50:22: error: meaningless 'volatile' on asm outside function
// CHECK-NEXT: {{.*}}.c:50:31: error: expected '(' after 'asm'
// CHECK-NEXT: {{.*}}.c:50:46: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:51:22: error: meaningless 'volatile' on asm outside function
// CHECK-NEXT: {{.*}}.c:52:16: error: meaningless 'volatile' on asm outside function
// CHECK-NEXT: {{.*}}.c:53:5: error: conflicting asm label
// CHECK-NEXT: {{.*}}.c:47:32: note: previous declaration is here
// CHECK-NEXT: {{^}}END{{$}}
