// RUN: %subc --debug -Xsubc-parse %s 2>&1 | %filecheck %s

// With -Xsubc-parse, --debug prints the token stream's tokens as the parser consumes them, a
// `#pragma pack` token included.
// CHECK: {{^}}ctok KEYWORD  at {{.*}}parse-debug.check.c: 10:  1: 'int'
// CHECK-NEXT: {{^}}ctok IDENT    at {{.*}}parse-debug.check.c: 10:  5: 'x'
// CHECK-NEXT: {{^}}ctok SEMI     at {{.*}}parse-debug.check.c: 10:  6: ';'
// CHECK-NEXT: {{^}}ctok PRAGMA_PACK at {{.*}}parse-debug.check.c: 11:  9: 'pack'
// CHECK-NEXT: {{^}}ctok KEYWORD  at {{.*}}parse-debug.check.c: 12:  1: 'char'
int x;
#pragma pack(1)
char y;
