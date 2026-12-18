// RUN: { echo BEGIN; %subc -nostdinc -E %S/Inputs/import/imp.c 2>&1; echo "status=$?"; echo BEGIN; %subc -nostdinc -E %S/Inputs/import/self.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// First part: imp.c imports one.h by name, imports it again, includes it, and imports it through
// link.h, a symbolic link to it. The header is entered once, at the first #import; the next
// three lines do nothing, and the declaration after them keeps its line (5).
//
// Second part: self.c declares a variable and includes self.h, which imports self.c. The
// top-level buffer has no identity, so the import enters it once; self.h is read again inside it
// (nothing marks it), and its import of self.c then does nothing. The declaration is printed
// twice. Clang does not enter the main file there.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NOT: {{warning:|error:}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/import/imp.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/import/one.h" 1{{$}}
// CHECK-NEXT: {{^}}int one;{{$}}
// CHECK-NEXT: {{^}}# 5 "{{.*}}/import/imp.c" 2{{$}}
// CHECK-NEXT: {{^}}int own;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}BEGIN{{$}}
// CHECK-NOT: {{warning:|error:}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/import/self.c"{{$}}
// CHECK-NEXT: {{^}}int self_decl;{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/import/self.h" 1{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/import/self.c" 1{{$}}
// CHECK-NEXT: {{^}}int self_decl;{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/import/self.h" 2{{$}}
// CHECK-NEXT: {{^}}# 3 "{{.*}}/import/self.c" 2{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
