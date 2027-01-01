// RUN: %subc -fsyntax-only -Xsubc-dump-trees --target=x86_64-linux-gnu %s 2>&1 | grep -E 'warning|note|Attr|name=(w|x|y|z|f|g|S|T|local|many)[^a-z]' | tr '\t' '|' | %filecheck %s

// The arguments of attributes read after the external declaration they were written in, the memory
// of whose expressions has been given back and used again by then: by a later declaration of the
// same name and by the dump of the trees after the parse, for the body of a function while it is
// there.
// clang-format off

// Expressions of a declaration of their own.
#define FILL(N) \
  enum { F##N = (((1 + 2) * 3 - (int)sizeof(int[4])) ^ (N << 2)) + 'a', G##N = F##N ? -F##N : 1, \
    H##N = sizeof((const struct { int a, b[2]; }){.b[1] = N, .a = 2}) + sizeof("a string") };

enum { SIXTEEN = 4 * 4 };
extern int x __attribute__((section("one" "_section"), aligned(SIXTEEN + 16)));
void f(void) __attribute__((deprecated("use " "another", "g"), unavailable("gone")));
extern int y __attribute__((alias("tar" "get")));
typedef int T __attribute__((aligned(SIXTEEN / 2), unavailable("no " "type")));
struct __attribute__((unavailable("no " "structure"))) S;
const char *many(const char *, int *) __attribute__((nonnull(1, 1 + 1), format_arg(1)));
_Alignas(SIXTEEN / 2 + 8) int w;
FILL(1)
extern int x __attribute__((section("two")));
void f(void);
extern int y;
typedef int T;
struct S { int m; };
FILL(2)
static void clean(int *p) { *p = 0; }
void g(void) {
  int local __attribute__((cleanup(clean), aligned(SIXTEEN * 4), unavailable("a " "local"))) = 1;
  enum { IN_BLOCK = 1 + 2 };
}
FILL(3)
void f(void) {}
extern int z __attribute__((alias("tar" "get"), section("one" "_section")));
FILL(4)

// CHECK: {{.*}}decl-arena-attributes.check.c:23:29: warning: section does not match previous declaration{{$}}
// CHECK-NEXT: {{.*}}decl-arena-attributes.check.c:15:29: note: previous attribute is here{{$}}
// CHECK-NEXT: 1|EnumConstantDecl|name=SIXTEEN|type=int|decl={{[0-9]+}}|value=16{{$}}
// CHECK-NEXT: 0|VarDecl|name=x|file={{.*}}decl-arena-attributes.check.c|type=int|storage=extern|decl={{[0-9]+}}{{$}}
// CHECK-NEXT: 1|Attr|name=section|argument=one_section{{$}}
// CHECK-NEXT: 1|Attr|name=aligned|value=32{{$}}
// CHECK-NEXT: 0|FunctionDecl|name=f|file={{.*}}decl-arena-attributes.check.c|type=void (void)|decl={{[0-9]+}}{{$}}
// CHECK-NEXT: 1|Attr|name=deprecated|argument=use another{{$}}
// CHECK-NEXT: 1|Attr|name=unavailable|argument=gone{{$}}
// CHECK-NEXT: 0|VarDecl|name=y|file={{.*}}decl-arena-attributes.check.c|type=int|storage=extern|decl={{[0-9]+}}{{$}}
// CHECK-NEXT: 1|Attr|name=alias|argument=target{{$}}
// CHECK-NEXT: 0|TypedefDecl|name=T|file={{.*}}decl-arena-attributes.check.c|type=int|decl={{[0-9]+}}{{$}}
// CHECK-NEXT: 1|Attr|name=aligned|value=8{{$}}
// CHECK-NEXT: 1|Attr|name=unavailable|argument=no type{{$}}
// CHECK-NEXT: 0|RecordDecl|name=S|file={{.*}}decl-arena-attributes.check.c|decl={{[0-9]+}}|tag=struct{{$}}
// CHECK-NEXT: 1|Attr|name=unavailable|argument=no structure{{$}}
// CHECK-NEXT: 0|FunctionDecl|name=many|file={{.*}}decl-arena-attributes.check.c|type=const char *(const char *, int *)|decl={{[0-9]+}}{{$}}
// CHECK-NEXT: 1|Attr|name=nonnull{{$}}
// CHECK-NEXT: 1|Attr|name=format_arg{{$}}
// CHECK-NEXT: 0|VarDecl|name=w|file={{.*}}decl-arena-attributes.check.c|type=int|decl={{[0-9]+}}{{$}}
// CHECK-NEXT: 1|Attr|name=_Alignas|value=16{{$}}
// CHECK-NEXT: 0|VarDecl|name=x|file={{.*}}decl-arena-attributes.check.c|type=int|storage=extern|decl={{[0-9]+}}|previous=1{{$}}
// CHECK-NEXT: 1|Attr|name=section|argument=two{{$}}
// CHECK-NEXT: 0|FunctionDecl|name=f|file={{.*}}decl-arena-attributes.check.c|type=void (void)|decl={{[0-9]+}}|previous=1{{$}}
// CHECK-NEXT: 0|VarDecl|name=y|file={{.*}}decl-arena-attributes.check.c|type=int|storage=extern|decl={{[0-9]+}}|previous=1{{$}}
// CHECK-NEXT: 0|TypedefDecl|name=T|file={{.*}}decl-arena-attributes.check.c|type=int|decl={{[0-9]+}}|previous=1{{$}}
// CHECK-NEXT: 0|RecordDecl|name=S|file={{.*}}decl-arena-attributes.check.c|decl={{[0-9]+}}|previous=1|tag=struct|complete=1{{$}}
// CHECK-NEXT: 0|FunctionDecl|name=g|file={{.*}}decl-arena-attributes.check.c|type=void (void)|decl={{[0-9]+}}{{$}}
// CHECK-NEXT: 3|VarDecl|name=local|type=int|decl={{[0-9]+}}{{$}}
// CHECK-NEXT: 4|Attr|name=cleanup|function=clean|decl={{[0-9]+}}{{$}}
// CHECK-NEXT: 4|Attr|name=aligned|value=64{{$}}
// CHECK-NEXT: 4|Attr|name=unavailable|argument=a local{{$}}
// CHECK-NEXT: 0|FunctionDecl|name=f|file={{.*}}decl-arena-attributes.check.c|type=void (void)|decl={{[0-9]+}}|previous=1{{$}}
// CHECK-NEXT: 0|VarDecl|name=z|file={{.*}}decl-arena-attributes.check.c|type=int|storage=extern|decl={{[0-9]+}}{{$}}
// CHECK-NEXT: 1|Attr|name=alias|argument=target{{$}}
// CHECK-NEXT: 1|Attr|name=section|argument=one_section{{$}}
