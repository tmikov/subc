// RUN: { echo BEGIN; %subc -E %s 2>&1; echo "status=$?"; echo COMPILE; %subc -c %s 2>&1; echo "status=$?"; echo DEBUG; %subc -c --debug %s 2>&1; echo "status=$?"; echo EDEBUG; %subc -E --debug %s 2>&1 >/dev/null; echo END; } | %filecheck %s

// #pragma lines are printed unexpanded, with one space wherever the pragma has white space, each
// on its source line. Compile mode skips them; --debug prints their tokens.
#define N 4
#pragma   pack(push,   N)
int a;
#pragma STDC FP_CONTRACT ON
#pragma weird N things @

int b;
#pragma

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 6 "{{.*}}pp-pragma.check.c"{{$}}
// CHECK-NEXT: {{^}}#pragma pack(push, N){{$}}
// CHECK-NEXT: {{^}}int a;{{$}}
// CHECK-NEXT: {{^}}#pragma STDC FP_CONTRACT ON{{$}}
// CHECK-NEXT: {{^}}#pragma weird N things @{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}int b;{{$}}
// CHECK-NEXT: {{^}}#pragma{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}COMPILE{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}DEBUG{{$}}
// CHECK-NEXT: {{^}}tok PRAGMA   at {{.*}}pp-pragma.check.c:  6:  2: 'pragma'{{$}}
// CHECK-NEXT: {{^}}tok IDENT    at {{.*}}pp-pragma.check.c:  6: 11: 'pack'{{$}}
// CHECK-NEXT: {{^}}tok LPAREN   at {{.*}}pp-pragma.check.c:  6: 15: '('{{$}}
// CHECK-NEXT: {{^}}tok IDENT    at {{.*}}pp-pragma.check.c:  6: 16: 'push'{{$}}
// CHECK-NEXT: {{^}}tok COMMA    at {{.*}}pp-pragma.check.c:  6: 20: ','{{$}}
// CHECK-NEXT: {{^}}tok IDENT    at {{.*}}pp-pragma.check.c:  6: 24: 'N'{{$}}
// CHECK-NEXT: {{^}}tok RPAREN   at {{.*}}pp-pragma.check.c:  6: 25: ')'{{$}}
// CHECK-NEXT: {{^}}tok PRAGMA_END at {{.*}}pp-pragma.check.c:  6: 26: ''{{$}}
// CHECK-NEXT: {{^}}tok IDENT    at {{.*}}pp-pragma.check.c:  7:  1: 'int'{{$}}
// CHECK: {{^}}tok PRAGMA   at {{.*}}pp-pragma.check.c: 12:  2: 'pragma'{{$}}
// CHECK-NEXT: {{^}}tok PRAGMA_END at {{.*}}pp-pragma.check.c: 12:  8: ''{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}EDEBUG{{$}}
// CHECK-NEXT: {{^}}tok PRAGMA   at {{.*}}pp-pragma.check.c:  6:  2: 'pragma'{{$}}
// CHECK-NEXT: {{^}}tok IDENT    at {{.*}}pp-pragma.check.c:  6: 11: 'pack'{{$}}
// CHECK: {{^}}tok PRAGMA_END at {{.*}}pp-pragma.check.c:  6: 26: ''{{$}}
// CHECK-NEXT: {{^}}tok IDENT    at {{.*}}pp-pragma.check.c:  7:  1: 'int'{{$}}
// CHECK: {{^}}tok PRAGMA   at {{.*}}pp-pragma.check.c: 12:  2: 'pragma'{{$}}
// CHECK-NEXT: {{^}}tok PRAGMA_END at {{.*}}pp-pragma.check.c: 12:  8: ''{{$}}
// CHECK-NEXT: {{^}}END{{$}}
