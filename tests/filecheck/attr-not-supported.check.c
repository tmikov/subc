// RUN: { echo BEGIN; ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo END; } | %filecheck %s

// Attributes on what subc does not support yet, and on blocks.

// What Clang accepts and subc does not support yet: an error, once, and none about it where there
// is another error already. An attribute list before `asm` is an error of Clang's.

int f(int);
int g(int i) { __attribute__((musttail)) return f(i); }
__attribute__((naked)) void n1(void) { }
__attribute__((naked)) void n2(void) { ; }
__attribute__((naked)) void n3(void) { undeclared; }
void h(void) { __attribute__((nomerge)) __asm__(""); }

// The types of blocks.
int (^b1)(void) __attribute__((alloc_size(1)));
int (^b2)() __attribute__((alloc_size(1)));
void (^b3)(void) __attribute__((warn_unused_result));

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:9:31: error: 'musttail' attribute is not supported yet
// CHECK-NEXT: {{.*}}.c:10:16: error: 'naked' attribute is not supported yet
// CHECK-NEXT: {{.*}}.c:11:16: error: 'naked' attribute is not supported yet
// CHECK-NEXT: {{.*}}.c:12:40: error: use of undeclared identifier 'undeclared'
// CHECK-NEXT: {{.*}}.c:13:16: error: an attribute list cannot appear here
// CHECK-NEXT: {{.*}}.c:13:41: error: 'asm' is not supported yet
// CHECK-NEXT: {{.*}}.c:16:6: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:16:32: warning: 'alloc_size' attribute only applies to return values that are pointers
// CHECK-NEXT: {{.*}}.c:17:6: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:17:28: warning: 'alloc_size' attribute only applies to non-K&R-style functions
// CHECK-NEXT: {{.*}}.c:18:7: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:18:33: warning: 'warn_unused_result' attribute only applies to Objective-C methods, enums, structs, unions, classes, functions, function pointers, and typedefs
// CHECK-NEXT: {{^}}END{{$}}
