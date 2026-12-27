// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// What the elements of a range have, in operands and bounds that are evaluated or not.

extern int i;

void f(int n, int (*p)[n]) {
  i = sizeof(p[(int[3]){[0 ... 2] = 1 / 0}[0]]);
  i = sizeof(p[(char[3]){[0 ... 2] = 300}[0]]);
  i = sizeof(int[(char[3]){[0 ... 2] = 300}[0]]);
  i = sizeof(int[(char[3]){[0 ... 2] = 1 / 0}[0]]);
  i = sizeof(1 + (char[3]){[0 ... 2] = 300}[0]);
  i = sizeof(1 + (char[3]){[0 ... 2] = 1 / 0}[0]);
  i = sizeof(p[(char[3]){[0 ... 2] = (i, 300)}[0]]);
  i = sizeof(p[(int[2][2]){[0 ... 1] = {(1 / 0, 2), 1.5}}[0][0]]);
  i = sizeof(int[(int[2][2]){[0 ... 1] = {(1 / 0, 2), 1.5}}[0][0]]);
}
// CHECK: {{^}}{{.*}}:[[@LINE-2]]:55: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:55: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:39: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:40: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:40: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:40: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:42: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:39: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:44: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:44: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:46: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:46: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:46: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}END{{$}}
