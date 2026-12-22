// RUN: { echo BEGIN; %subc -E %s 2>&1; echo "status=$?"; echo COMPILE; %subc -c %s 2>&1; echo "status=$?"; echo DEBUG; %subc -c --debug %s 2>&1; echo "status=$?"; echo EDEBUG; %subc -E --debug %s 2>&1 >/dev/null; echo END; } | %filecheck %s

// #pragma lines printed unexpanded, one space wherever the pragma has white space, each on its
// line. Compile mode makes #pragma pack a token (the push warned unterminated), drops the others.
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
// CHECK-NEXT: {{.*}}pp-pragma.check.c:6:11: warning: unterminated '#pragma pack (push, ...)' at end of file
// CHECK-NEXT: {{^}}#pragma   pack(push,   N){{$}}
// CHECK-NEXT: {{^}}          ^{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}DEBUG{{$}}
// CHECK-NEXT: {{^}}ctok PRAGMA_PACK at {{.*}}pp-pragma.check.c:  6: 11: 'pack'{{$}}
// CHECK-NEXT: {{^}}ctok KEYWORD  at {{.*}}pp-pragma.check.c:  7:  1: 'int'{{$}}
// CHECK-NEXT: {{^}}ctok IDENT    at {{.*}}pp-pragma.check.c:  7:  5: 'a'{{$}}
// CHECK-NEXT: {{^}}ctok SEMI     at {{.*}}pp-pragma.check.c:  7:  6: ';'{{$}}
// CHECK-NEXT: {{^}}ctok KEYWORD  at {{.*}}pp-pragma.check.c: 11:  1: 'int'{{$}}
// CHECK-NEXT: {{^}}ctok IDENT    at {{.*}}pp-pragma.check.c: 11:  5: 'b'{{$}}
// CHECK-NEXT: {{^}}ctok SEMI     at {{.*}}pp-pragma.check.c: 11:  6: ';'{{$}}
// CHECK-NEXT: {{.*}}pp-pragma.check.c:6:11: warning: unterminated '#pragma pack (push, ...)' at end of file
// CHECK-NEXT: {{^}}#pragma   pack(push,   N){{$}}
// CHECK-NEXT: {{^}}          ^{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}EDEBUG{{$}}
// CHECK-NEXT: {{^}}tok PRAGMA   at {{.*}}pp-pragma.check.c:  6:  2: 'pragma'{{$}}
// CHECK-NEXT: {{^}}tok IDENT    at {{.*}}pp-pragma.check.c:  6: 11: 'pack'{{$}}
// CHECK: {{^}}tok PRAGMA_END at {{.*}}pp-pragma.check.c:  6: 26: ''{{$}}
// CHECK-NEXT: {{^}}tok IDENT    at {{.*}}pp-pragma.check.c:  7:  1: 'int'{{$}}
// CHECK: {{^}}tok PRAGMA   at {{.*}}pp-pragma.check.c: 12:  2: 'pragma'{{$}}
// CHECK-NEXT: {{^}}tok PRAGMA_END at {{.*}}pp-pragma.check.c: 12:  8: ''{{$}}
// CHECK-NEXT: {{^}}END{{$}}
