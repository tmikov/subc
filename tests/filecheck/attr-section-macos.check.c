// RUN: { echo BEGIN; ! %subc --target=arm64-apple-macos14 -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo END; } | %filecheck %s

// The section names of Mach-O: a segment, a comma and a section of 1 to 16 characters, with spaces
// around them; a name with an error is no section. The expectations are Clang 18's.
// clang-format off
int a1 __attribute__((section(" __DATA , x "))); int a2 __attribute__((section("__DATA,   ")));
  int a3 __attribute__((section("\t__DATA\n,\tsixteen_letters_\n,regular ")));
int a4 __attribute__((section("__DATA,seventeen_letters")));
  extern int a5 __attribute__((section("nocomma"))); int a5 = 1;
  extern int a5 __attribute__((section("nocomma")));
int a6 __attribute__((section("__DATA,a"))) = 1; extern int a6 __attribute__((section("__DATA,b")));
int a7 = 1; extern int a7 __attribute__((section("nocomma")));
void b1(void) { register int a __attribute__((section("__DATA,x")));
  int c __attribute__((section("__DATA,x")));
  static const int d __attribute__((section("__DATA,x"))) = 1;
  static int e __attribute__((section("__DATA,x"))) = 1; }
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:6:80: error: argument to 'section' attribute is not valid for this target: mach-o section specifier requires a segment and section separated by a comma
// CHECK-NEXT: {{.*}}.c:8:31: error: argument to 'section' attribute is not valid for this target: mach-o section specifier requires a section whose length is between 1 and 16 characters
// CHECK-NEXT: {{.*}}.c:9:40: error: argument to 'section' attribute is not valid for this target: mach-o section specifier requires a segment and section separated by a comma
// CHECK-NEXT: {{.*}}.c:10:40: error: argument to 'section' attribute is not valid for this target: mach-o section specifier requires a segment and section separated by a comma
// CHECK-NEXT: {{.*}}.c:11:79: warning: section does not match previous declaration
// CHECK-NEXT: {{.*}}.c:11:23: note: previous attribute is here
// CHECK-NEXT: {{.*}}.c:12:50: error: argument to 'section' attribute is not valid for this target: mach-o section specifier requires a segment and section separated by a comma
// CHECK-NEXT: {{.*}}.c:13:47: error: 'section' attribute only applies to functions, global variables, Objective-C methods, and Objective-C properties
// CHECK-NEXT: {{.*}}.c:14:24: error: 'section' attribute only applies to functions, global variables, Objective-C methods, and Objective-C properties
// CHECK-NEXT: {{.*}}.c:16:14: error: 'e' causes a section type conflict with 'd'
// CHECK-NEXT: {{.*}}.c:15:20: note: declared here
// CHECK-NEXT: {{^}}END{{$}}
