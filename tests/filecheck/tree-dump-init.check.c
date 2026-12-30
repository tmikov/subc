// RUN: %subc --target=x86_64-linux-gnu -w -fsyntax-only -Xsubc-dump-trees %s | tr '\t' '|' | %filecheck --match-full-lines %s
//
// The dump of the initializers (TreeDump.h), as Clang's semantic form has them: the holes, the runs
// of an array, the member of a union, updates and strings. The tabs are shown as `|`.
#line 1 "t.c"

struct P { int a, b; };
struct S {
  int a, : 3;
  struct { int b; };
  union { int c; float d; };
  struct P p;
  int e[2], f[];
};
union U { struct P p; float f; };
struct A { _Atomic(struct P) p; };
// CHECK: trees
// CHECK-NEXT: 0|RecordDecl|name=P|file=t.c|decl=10|tag=struct|complete=1
// CHECK-NEXT: 1|FieldDecl|name=a|type=int|decl=11
// CHECK-NEXT: 1|FieldDecl|name=b|type=int|decl=12
// CHECK-NEXT: 0|RecordDecl|name=S|file=t.c|decl=13|tag=struct|complete=1
// CHECK-NEXT: 1|FieldDecl|name=a|type=int|decl=14
// CHECK-NEXT: 1|FieldDecl|type=int|decl=15|width=3
// CHECK-NEXT: 1|RecordDecl|type=struct (unnamed struct at t.c:{{[0-9]+}}:3)|decl=16|tag=struct|complete=1
// CHECK-NEXT: 2|FieldDecl|name=b|type=int|decl=17
// CHECK-NEXT: 1|FieldDecl|type=struct (unnamed struct at t.c:{{[0-9]+}}:3)|desugared=struct (unnamed at t.c:{{[0-9]+}}:3)|decl=18
// CHECK-NEXT: 1|RecordDecl|type=union (unnamed union at t.c:{{[0-9]+}}:3)|decl=19|tag=union|complete=1
// CHECK-NEXT: 2|FieldDecl|name=c|type=int|decl=20
// CHECK-NEXT: 2|FieldDecl|name=d|type=float|decl=21
// CHECK-NEXT: 1|FieldDecl|type=union (unnamed union at t.c:{{[0-9]+}}:3)|desugared=union (unnamed at t.c:{{[0-9]+}}:3)|decl=22
// CHECK-NEXT: 1|FieldDecl|name=p|type=struct P|decl=23
// CHECK-NEXT: 1|FieldDecl|name=e|type=int[2]|decl=24
// CHECK-NEXT: 1|FieldDecl|name=f|type=int[]|decl=25
// CHECK-NEXT: 0|RecordDecl|name=U|file=t.c|decl=26|tag=union|complete=1
// CHECK-NEXT: 1|FieldDecl|name=p|type=struct P|decl=27
// CHECK-NEXT: 1|FieldDecl|name=f|type=float|decl=5
// CHECK-NEXT: 0|RecordDecl|name=A|file=t.c|decl=28|tag=struct|complete=1
// CHECK-NEXT: 1|FieldDecl|name=p|type=_Atomic(struct P)|decl=29

// A structure: each member but the unnamed bit-field, those nothing is written for too.
struct S s = {.b = 1, .d = 2};
struct S all = {1, {2}, {3}, {4, 5}, {6, 7}, {8}};
// CHECK-NEXT: 0|VarDecl|name=s|file=t.c|type=struct S|decl=30
// CHECK-NEXT: 1|InitListExpr|type=struct S|category=prvalue
// CHECK-NEXT: 2|ImplicitValueInitExpr|type=int|category=prvalue
// CHECK-NEXT: 2|InitListExpr|type=struct (unnamed struct at t.c:{{[0-9]+}}:3)|desugared=struct (unnamed at t.c:{{[0-9]+}}:3)|category=prvalue
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=1
// CHECK-NEXT: 2|InitListExpr|type=union (unnamed union at t.c:{{[0-9]+}}:3)|desugared=union (unnamed at t.c:{{[0-9]+}}:3)|category=prvalue|field=d|decl=21
// CHECK-NEXT: 3|ImplicitCastExpr|type=float|category=prvalue|cast=IntegralToFloating
// CHECK-NEXT: 4|IntegerLiteral|type=int|category=prvalue|value=2
// CHECK-NEXT: 2|ImplicitValueInitExpr|type=struct P|category=prvalue
// CHECK-NEXT: 2|ImplicitValueInitExpr|type=int[2]|category=prvalue
// CHECK-NEXT: 2|ImplicitValueInitExpr|type=int[]|category=prvalue
// CHECK-NEXT: 0|VarDecl|name=all|file=t.c|type=struct S|decl=31
// CHECK-NEXT: 1|InitListExpr|type=struct S|category=prvalue
// CHECK-NEXT: 2|IntegerLiteral|type=int|category=prvalue|value=1
// CHECK-NEXT: 2|InitListExpr|type=struct (unnamed struct at t.c:{{[0-9]+}}:3)|desugared=struct (unnamed at t.c:{{[0-9]+}}:3)|category=prvalue
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=2
// CHECK-NEXT: 2|InitListExpr|type=union (unnamed union at t.c:{{[0-9]+}}:3)|desugared=union (unnamed at t.c:{{[0-9]+}}:3)|category=prvalue|field=c|decl=20
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=3
// CHECK-NEXT: 2|InitListExpr|type=struct P|category=prvalue
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=4
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=5
// CHECK-NEXT: 2|InitListExpr|type=int[2]|category=prvalue
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=6|first=0|last=0
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=7|first=1|last=1
// CHECK-NEXT: 2|InitListExpr|type=int[1]|category=prvalue
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=8|first=0|last=0

// An array: gaps before, between and after what is set, in a dense list and in a sparse one.
int gaps[9] = {[2] = 1, 2, [6] = 3};
int none[4] = {};
int far[1000000] = {1, [500000] = 2};
// CHECK-NEXT: 0|VarDecl|name=gaps|file=t.c|type=int[9]|decl=32
// CHECK-NEXT: 1|InitListExpr|type=int[9]|category=prvalue
// CHECK-NEXT: 2|ImplicitValueInitExpr|type=int|category=prvalue|first=0|last=1
// CHECK-NEXT: 2|IntegerLiteral|type=int|category=prvalue|value=1|first=2|last=2
// CHECK-NEXT: 2|IntegerLiteral|type=int|category=prvalue|value=2|first=3|last=3
// CHECK-NEXT: 2|ImplicitValueInitExpr|type=int|category=prvalue|first=4|last=5
// CHECK-NEXT: 2|IntegerLiteral|type=int|category=prvalue|value=3|first=6|last=6
// CHECK-NEXT: 2|ImplicitValueInitExpr|type=int|category=prvalue|first=7|last=8
// CHECK-NEXT: 0|VarDecl|name=none|file=t.c|type=int[4]|decl=33
// CHECK-NEXT: 1|InitListExpr|type=int[4]|category=prvalue
// CHECK-NEXT: 2|ImplicitValueInitExpr|type=int|category=prvalue|first=0|last=3
// CHECK-NEXT: 0|VarDecl|name=far|file=t.c|type=int[1000000]|decl=34
// CHECK-NEXT: 1|InitListExpr|type=int[1000000]|category=prvalue
// CHECK-NEXT: 2|IntegerLiteral|type=int|category=prvalue|value=1|first=0|last=0
// CHECK-NEXT: 2|ImplicitValueInitExpr|type=int|category=prvalue|first=1|last=499999
// CHECK-NEXT: 2|IntegerLiteral|type=int|category=prvalue|value=2|first=500000|last=500000
// CHECK-NEXT: 2|ImplicitValueInitExpr|type=int|category=prvalue|first=500001|last=999999

// Equal elements of a range are one entry, dense or sparse; the same value written twice is two.
int range[6] = {[1 ... 3] = 5, 5};
int longRange[300] = {[100 ... 199] = 5};
struct P pairs[4] = {[0 ... 2] = {1}, [1].b = 2};
// CHECK-NEXT: 0|VarDecl|name=range|file=t.c|type=int[6]|decl=35
// CHECK-NEXT: 1|InitListExpr|type=int[6]|category=prvalue
// CHECK-NEXT: 2|ImplicitValueInitExpr|type=int|category=prvalue|first=0|last=0
// CHECK-NEXT: 2|IntegerLiteral|type=int|category=prvalue|value=5|first=1|last=3
// CHECK-NEXT: 2|IntegerLiteral|type=int|category=prvalue|value=5|first=4|last=4
// CHECK-NEXT: 2|ImplicitValueInitExpr|type=int|category=prvalue|first=5|last=5
// CHECK-NEXT: 0|VarDecl|name=longRange|file=t.c|type=int[300]|decl=36
// CHECK-NEXT: 1|InitListExpr|type=int[300]|category=prvalue
// CHECK-NEXT: 2|ImplicitValueInitExpr|type=int|category=prvalue|first=0|last=99
// CHECK-NEXT: 2|IntegerLiteral|type=int|category=prvalue|value=5|first=100|last=199
// CHECK-NEXT: 2|ImplicitValueInitExpr|type=int|category=prvalue|first=200|last=299
// CHECK-NEXT: 0|VarDecl|name=pairs|file=t.c|type=struct P[4]|decl=37
// CHECK-NEXT: 1|InitListExpr|type=struct P[4]|category=prvalue
// CHECK-NEXT: 2|InitListExpr|type=struct P|category=prvalue|first=0|last=0
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=1
// CHECK-NEXT: 3|ImplicitValueInitExpr|type=int|category=prvalue
// CHECK-NEXT: 2|InitListExpr|type=struct P|category=prvalue|first=1|last=1
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=1
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=2
// CHECK-NEXT: 2|InitListExpr|type=struct P|category=prvalue|first=2|last=2
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=1
// CHECK-NEXT: 3|ImplicitValueInitExpr|type=int|category=prvalue
// CHECK-NEXT: 2|ImplicitValueInitExpr|type=struct P|category=prvalue|first=3|last=3

// Unions: the first member, one by its name, the member of an anonymous one.
union U first = {1, 2};
union U named = {.f = 1};
union U empty = {};
// CHECK-NEXT: 0|VarDecl|name=first|file=t.c|type=union U|decl=38
// CHECK-NEXT: 1|InitListExpr|type=union U|category=prvalue|field=p|decl=27
// CHECK-NEXT: 2|InitListExpr|type=struct P|category=prvalue
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=1
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=2
// CHECK-NEXT: 0|VarDecl|name=named|file=t.c|type=union U|decl=39
// CHECK-NEXT: 1|InitListExpr|type=union U|category=prvalue|field=f|decl=5
// CHECK-NEXT: 2|ImplicitCastExpr|type=float|category=prvalue|cast=IntegralToFloating
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=1
// CHECK-NEXT: 0|VarDecl|name=empty|file=t.c|type=union U|decl=40
// CHECK-NEXT: 1|InitListExpr|type=union U|category=prvalue|field=p|decl=27

// Braces around a scalar, nothing in them, and a complex value.
int braced = {1};
int nothing = {};
_Complex double both = {1, 2};
// CHECK-NEXT: 0|VarDecl|name=braced|file=t.c|type=int|decl=41
// CHECK-NEXT: 1|InitListExpr|type=int|category=prvalue
// CHECK-NEXT: 2|IntegerLiteral|type=int|category=prvalue|value=1
// CHECK-NEXT: 0|VarDecl|name=nothing|file=t.c|type=int|decl=42
// CHECK-NEXT: 1|InitListExpr|type=int|category=prvalue
// CHECK-NEXT: 0|VarDecl|name=both|file=t.c|type=_Complex double|decl=43
// CHECK-NEXT: 1|InitListExpr|type=_Complex double|category=prvalue
// CHECK-NEXT: 2|ImplicitCastExpr|type=double|category=prvalue|cast=IntegralToFloating|first=0|last=0
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=1
// CHECK-NEXT: 2|ImplicitCastExpr|type=double|category=prvalue|cast=IntegralToFloating|first=1|last=1
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=2

// Strings: the array they initialize; in parentheses, in braces, with other code units.
char text[] = "ab";
char texts[3][4] = {"a", {("bc")}};
int wide[4] = L"xy";
const char *pointer = "z";
// CHECK-NEXT: 0|VarDecl|name=text|file=t.c|type=char[3]|decl=44
// CHECK-NEXT: 1|StringLiteral|type=char[3]|category=lvalue|units=61 62|init=char[3]
// CHECK-NEXT: 0|VarDecl|name=texts|file=t.c|type=char[3][4]|decl=45
// CHECK-NEXT: 1|InitListExpr|type=char[3][4]|category=prvalue
// CHECK-NEXT: 2|StringLiteral|type=char[2]|category=lvalue|units=61|first=0|last=0|init=char[4]
// CHECK-NEXT: 2|ParenExpr|type=char[3]|category=lvalue|first=1|last=1|init=char[4]
// CHECK-NEXT: 3|StringLiteral|type=char[3]|category=lvalue|units=62 63
// CHECK-NEXT: 2|ImplicitValueInitExpr|type=char[4]|category=prvalue|first=2|last=2
// CHECK-NEXT: 0|VarDecl|name=wide|file=t.c|type=int[4]|decl=46
// CHECK-NEXT: 1|StringLiteral|type=int[3]|category=lvalue|units=78 79|prefix=L|init=int[4]
// CHECK-NEXT: 0|VarDecl|name=pointer|file=t.c|type=const char *|decl=47
// CHECK-NEXT: 1|ImplicitCastExpr|type=const char *|category=prvalue|cast=NoOp
// CHECK-NEXT: 2|ImplicitCastExpr|type=char *|category=prvalue|cast=ArrayToPointerDecay
// CHECK-NEXT: 3|StringLiteral|type=char[2]|category=lvalue|units=7a

// Updates: what a later designator leaves of a value; the rest is the base's.
struct Q { struct P p; union U u; int z; };
struct P get(void);
union U getU(void);
void updates(void) {
  struct Q q = {.p = get(), .p.a = 3};
  struct Q e[1] = {{.p = get(), .p = 3}};
  struct Q r = {.u = getU(), .u.p.a = 3, .u.f = 4};
}
// CHECK-NEXT: 0|RecordDecl|name=Q|file=t.c|decl=48|tag=struct|complete=1
// CHECK-NEXT: 1|FieldDecl|name=p|type=struct P|decl=49
// CHECK-NEXT: 1|FieldDecl|name=u|type=union U|decl=50
// CHECK-NEXT: 1|FieldDecl|name=z|type=int|decl=51
// CHECK-NEXT: 0|FunctionDecl|name=get|file=t.c|type=struct P (void)|decl=2
// CHECK-NEXT: 1|null
// CHECK-NEXT: 0|FunctionDecl|name=getU|file=t.c|type=union U (void)|decl=52
// CHECK-NEXT: 1|null
// CHECK-NEXT: 0|FunctionDecl|name=updates|file=t.c|type=void (void)|decl=53
// CHECK-NEXT: 1|CompoundStmt
// CHECK-NEXT: 2|DeclStmt
// CHECK-NEXT: 3|VarDecl|name=q|type=struct Q|decl=1
// CHECK-NEXT: 4|InitListExpr|type=struct Q|category=prvalue
// CHECK-NEXT: 5|DesignatedInitUpdateExpr|type=struct P|category=prvalue
// CHECK-NEXT: 6|CallExpr|type=struct P|category=prvalue
// CHECK-NEXT: 7|ImplicitCastExpr|type=struct P (*)(void)|category=prvalue|cast=FunctionToPointerDecay
// CHECK-NEXT: 8|DeclRefExpr|type=struct P (void)|category=prvalue|decl=2|declkind=FunctionDecl|name=get|decltype=struct P (void)
// CHECK-NEXT: 6|InitListExpr|type=struct P|category=prvalue
// CHECK-NEXT: 7|IntegerLiteral|type=int|category=prvalue|value=3
// CHECK-NEXT: 7|NoInitExpr|type=int|category=prvalue
// CHECK-NEXT: 5|ImplicitValueInitExpr|type=union U|category=prvalue
// CHECK-NEXT: 5|ImplicitValueInitExpr|type=int|category=prvalue
// CHECK-NEXT: 2|DeclStmt
// CHECK-NEXT: 3|VarDecl|name=e|type=struct Q[1]|decl=3
// CHECK-NEXT: 4|InitListExpr|type=struct Q[1]|category=prvalue
// CHECK-NEXT: 5|InitListExpr|type=struct Q|category=prvalue|first=0|last=0
// CHECK-NEXT: 6|DesignatedInitUpdateExpr|type=struct P|category=prvalue|elided=1
// CHECK-NEXT: 7|CallExpr|type=struct P|category=prvalue
// CHECK-NEXT: 8|ImplicitCastExpr|type=struct P (*)(void)|category=prvalue|cast=FunctionToPointerDecay
// CHECK-NEXT: 9|DeclRefExpr|type=struct P (void)|category=prvalue|decl=2|declkind=FunctionDecl|name=get|decltype=struct P (void)
// CHECK-NEXT: 7|InitListExpr|type=struct P|category=prvalue
// CHECK-NEXT: 8|IntegerLiteral|type=int|category=prvalue|value=3
// CHECK-NEXT: 8|NoInitExpr|type=int|category=prvalue
// CHECK-NEXT: 6|ImplicitValueInitExpr|type=union U|category=prvalue
// CHECK-NEXT: 6|ImplicitValueInitExpr|type=int|category=prvalue
// CHECK-NEXT: 2|DeclStmt
// CHECK-NEXT: 3|VarDecl|name=r|type=struct Q|decl=4
// CHECK-NEXT: 4|InitListExpr|type=struct Q|category=prvalue
// CHECK-NEXT: 5|ImplicitValueInitExpr|type=struct P|category=prvalue
// CHECK-NEXT: 5|InitListExpr|type=union U|category=prvalue|field=f|decl=5|overridden=1
// CHECK-NEXT: 6|ImplicitCastExpr|type=float|category=prvalue|cast=IntegralToFloating
// CHECK-NEXT: 7|IntegerLiteral|type=int|category=prvalue|value=4
// CHECK-NEXT: 5|ImplicitValueInitExpr|type=int|category=prvalue

// An atomic structure in braces, which Clang rejects.
struct A atomic = {.p = {1}};
// CHECK-NEXT: 0|VarDecl|name=atomic|file=t.c|type=struct A|decl=54
// CHECK-NEXT: 1|InitListExpr|type=struct A|category=prvalue
// CHECK-NEXT: 2|AtomicInitExpr|type=_Atomic(struct P)|category=prvalue
// CHECK-NEXT: 3|InitListExpr|type=struct P|category=prvalue
// CHECK-NEXT: 4|IntegerLiteral|type=int|category=prvalue|value=1
// CHECK-NEXT: 4|ImplicitValueInitExpr|type=int|category=prvalue

// Nothing written, and an expression for the whole.
void whole(struct P p) {
  struct P no, copy = p;
  int (*a)[2] = &(int[]){[1] = 1};
}
// CHECK-NEXT: 0|FunctionDecl|name=whole|file=t.c|type=void (struct P)|decl=55
// CHECK-NEXT: 1|ParmVarDecl|name=p|type=struct P|decl=8
// CHECK-NEXT: 1|CompoundStmt
// CHECK-NEXT: 2|DeclStmt
// CHECK-NEXT: 3|VarDecl|name=no|type=struct P|decl=6
// CHECK-NEXT: 4|null
// CHECK-NEXT: 3|VarDecl|name=copy|type=struct P|decl=7
// CHECK-NEXT: 4|ImplicitCastExpr|type=struct P|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 5|DeclRefExpr|type=struct P|category=lvalue|decl=8|declkind=ParmVarDecl|name=p|decltype=struct P
// CHECK-NEXT: 2|DeclStmt
// CHECK-NEXT: 3|VarDecl|name=a|type=int (*)[2]|decl=9
// CHECK-NEXT: 4|UnaryOperator|type=int (*)[2]|category=prvalue|op=&
// CHECK-NEXT: 5|CompoundLiteralExpr|type=int[2]|category=lvalue
// CHECK-NEXT: 6|InitListExpr|type=int[2]|category=prvalue
// CHECK-NEXT: 7|ImplicitValueInitExpr|type=int|category=prvalue|first=0|last=0
// CHECK-NEXT: 7|IntegerLiteral|type=int|category=prvalue|value=1|first=1|last=1

// An entry of several elements has its own holes once: those after its last item, all of them,
// those of an array, and in a list that is sparse.
struct P repeated[3] = {[0 ... 2] = {1}};
int zeros[3][2] = {[0 ... 2] = {}};
int nested[2][3] = {[0 ... 1] = {[0 ... 1] = 7}};
struct P sparse[400] = {[100 ... 299] = {1}};
// CHECK-NEXT: 0|VarDecl|name=repeated|file=t.c|type=struct P[3]|decl=56
// CHECK-NEXT: 1|InitListExpr|type=struct P[3]|category=prvalue
// CHECK-NEXT: 2|InitListExpr|type=struct P|category=prvalue|first=0|last=2
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=1
// CHECK-NEXT: 3|ImplicitValueInitExpr|type=int|category=prvalue
// CHECK-NEXT: 0|VarDecl|name=zeros|file=t.c|type=int[3][2]|decl=57
// CHECK-NEXT: 1|InitListExpr|type=int[3][2]|category=prvalue
// CHECK-NEXT: 2|InitListExpr|type=int[2]|category=prvalue|first=0|last=2
// CHECK-NEXT: 3|ImplicitValueInitExpr|type=int|category=prvalue|first=0|last=1
// CHECK-NEXT: 0|VarDecl|name=nested|file=t.c|type=int[2][3]|decl=58
// CHECK-NEXT: 1|InitListExpr|type=int[2][3]|category=prvalue
// CHECK-NEXT: 2|InitListExpr|type=int[3]|category=prvalue|first=0|last=1
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=7|first=0|last=1
// CHECK-NEXT: 3|ImplicitValueInitExpr|type=int|category=prvalue|first=2|last=2
// CHECK-NEXT: 0|VarDecl|name=sparse|file=t.c|type=struct P[400]|decl=59
// CHECK-NEXT: 1|InitListExpr|type=struct P[400]|category=prvalue
// CHECK-NEXT: 2|ImplicitValueInitExpr|type=struct P|category=prvalue|first=0|last=99
// CHECK-NEXT: 2|InitListExpr|type=struct P|category=prvalue|first=100|last=299
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=1
// CHECK-NEXT: 3|ImplicitValueInitExpr|type=int|category=prvalue
// CHECK-NEXT: 2|ImplicitValueInitExpr|type=struct P|category=prvalue|first=300|last=399

// CHECK-NEXT: end|functions=2|declarations=32|nodes=209
// CHECK-NOT: {{.}}
