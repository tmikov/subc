// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// String literals that are joined end where the last one does: what is missing after them is reported
// there. The diagnostics are Clang's.
// clang-format off
#define TAIL "c"
const char *a1 = "aa" "bb"
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:27: error: expected ';' after top level declarator{{$}}
const char *a2 = "aa"
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: warning: incompatible pointer types initializing 'const char *' with an expression of type 'int[8]'{{$}}
  "bb" L"" "ccc"
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: expected ';' after top level declarator{{$}}
const char *a3 = "aa" TAIL "b"
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: expected ';' after top level declarator{{$}}
int f1(const char *);
const char *a4[2] = { "aa" "bb", "c" "d"; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: error: unexpected ';' before '}'{{$}}
const char *f2(void) { return "HPE_" "ABC" }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: expected ';' after return statement{{$}}
int f3(void) { return f1("x" "yy"; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: note: to match this '('{{$}}
int f4(void) { f1("x" "yy") return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: expected ';' after expression{{$}}
int f5(void) { return f1("x"
  TAIL "zz"
  "y" }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:7: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:25: note: to match this '('{{$}}
int f6(void) { return sizeof "x" "yy" }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: expected ';' after return statement{{$}}
int f7(void) { return "x" "yy" [0] }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: expected ';' after return statement{{$}}
int f8(void) { return "x" "yy" 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: incompatible pointer to integer conversion returning 'char[4]' from a function with result type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: expected ';' after return statement{{$}}
// CHECK-NEXT: {{^}}END{{$}}
