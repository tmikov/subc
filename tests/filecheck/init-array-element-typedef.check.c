// RUN: %subc --target=x86_64-linux-gnu -fsyntax-only -Xsubc-dump-decls %s 2>&1 | %filecheck %s

// An array whose length its initializer gives, or the end of the translation unit, keeps the
// typedef names of its element type in the messages, as in Clang.

typedef unsigned long size_t;
typedef char C;
typedef struct { int a; } T;
typedef const size_t Sizes[];

static const size_t list[] = {1, 2};
Sizes named = {1};
const C string[] = "ab";
T records[] = {{1}};
C literal[] = (C[]){1, 2};
size_t tentative[];

// CHECK: [[@LINE+1]]:6: warning: incompatible pointer types initializing 'int *' with an expression of type 'const size_t (*)[2]' (aka 'const unsigned long (*)[2]')
int *plist = &list;
// CHECK: [[@LINE+1]]:6: warning: incompatible pointer types initializing 'int *' with an expression of type 'const size_t (*)[1]' (aka 'const unsigned long (*)[1]')
int *pnamed = &named;
// CHECK: [[@LINE+1]]:6: warning: incompatible pointer types initializing 'int *' with an expression of type 'const C (*)[3]' (aka 'const char (*)[3]')
int *pstring = &string;
// CHECK: [[@LINE+1]]:6: warning: incompatible pointer types initializing 'int *' with an expression of type 'T (*)[1]'
int *precords = &records;
// CHECK: [[@LINE+1]]:6: warning: incompatible pointer types initializing 'int *' with an expression of type 'C (*)[2]' (aka 'char (*)[2]')
int *pliteral = &literal;
// CHECK: var tentative 'size_t[1]' (aka 'unsigned long[1]') external tentative
