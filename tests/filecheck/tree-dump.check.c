// RUN: %subc --target=x86_64-linux-gnu -w -fsyntax-only -Xsubc-dump-trees %s | tr '\t' '|' | %filecheck --match-full-lines %s
//
// The dump of the trees: every kind of statement, expression and declaration, each line whole; the
// tabs between the parts of a line are shown as `|`. The kinds, the types and the categories are
// those of `clang -Xclang -ast-dump=json`, but where TreeDump.h says otherwise.
#line 1 "t.c"

// Tags: the members and what is declared among them, the attributes before them; a redeclaration.
struct Later;
enum { ONE = 1, HUGE_ONE = 0xffffffff, LESS = -2 };
struct __attribute__((packed, aligned(8))) Later {
  int n;
  struct Inner { const char *name; } in[2];
  union { int i; float f; };
  unsigned b : 3, : 2;
  _Alignas(16) char c __attribute__((packed));
  _Static_assert(1, "");
};
// CHECK: trees
// CHECK-NEXT: 0|RecordDecl|name=Later|file=t.c|decl=38|tag=struct
// CHECK-NEXT: 0|EnumDecl|file=t.c|type=enum (unnamed enum at t.c:{{[0-9]+}}:1)|decl=39|complete=1
// CHECK-NEXT: 1|EnumConstantDecl|name=ONE|type=long|decl=15|value=1
// CHECK-NEXT: 1|EnumConstantDecl|name=HUGE_ONE|type=long|decl=40|value=4294967295
// CHECK-NEXT: 1|EnumConstantDecl|name=LESS|type=long|decl=41|value=-2
// CHECK-NEXT: 0|RecordDecl|name=Later|file=t.c|decl=38|previous=1|tag=struct|complete=1
// CHECK-NEXT: 1|Attr|name=packed
// CHECK-NEXT: 1|Attr|name=aligned|value=8
// CHECK-NEXT: 1|FieldDecl|name=n|type=int|decl=42
// CHECK-NEXT: 1|RecordDecl|name=Inner|decl=43|tag=struct|complete=1
// CHECK-NEXT: 2|FieldDecl|name=name|type=const char *|decl=44
// CHECK-NEXT: 1|FieldDecl|name=in|type=struct Inner[2]|decl=45
// CHECK-NEXT: 1|RecordDecl|type=union (unnamed union at t.c:{{[0-9]+}}:3)|decl=46|tag=union|complete=1
// CHECK-NEXT: 2|FieldDecl|name=i|type=int|decl=47
// CHECK-NEXT: 2|FieldDecl|name=f|type=float|decl=21
// CHECK-NEXT: 1|FieldDecl|type=union (unnamed union at t.c:{{[0-9]+}}:3)|desugared=union (unnamed at t.c:{{[0-9]+}}:3)|decl=22
// CHECK-NEXT: 1|FieldDecl|name=b|type=unsigned int|decl=48|width=3
// CHECK-NEXT: 1|FieldDecl|type=unsigned int|decl=49|width=2
// CHECK-NEXT: 1|FieldDecl|name=c|type=char|decl=50
// CHECK-NEXT: 2|Attr|name=_Alignas|value=16
// CHECK-NEXT: 2|Attr|name=packed
// CHECK-NEXT: 1|StaticAssertDecl
// CHECK-NEXT: 2|ImplicitCastExpr|type=_Bool|category=prvalue|cast=IntegralToBoolean
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=1

// Declarations: the type of a typedef name, storage classes, attributes, labels of the assembler.
typedef struct { int a[2]; } Pair;
typedef const Pair *PairPtr;
extern _Thread_local int tls;
static PairPtr pairs __attribute__((section("s\\1"), aligned(32)));
extern int tls_not __asm__("other"), tls_not;
static inline void clean(int *p) {}
_Noreturn void stop(int, ...) __attribute__((cold));
// CHECK-NEXT: 0|RecordDecl|file=t.c|type=struct Pair|decl=51|tag=struct|complete=1
// CHECK-NEXT: 1|FieldDecl|name=a|type=int[2]|decl=19
// CHECK-NEXT: 0|TypedefDecl|name=Pair|file=t.c|type=struct Pair|desugared=Pair|decl=52
// CHECK-NEXT: 0|TypedefDecl|name=PairPtr|file=t.c|type=const Pair *|decl=53
// CHECK-NEXT: 0|VarDecl|name=tls|file=t.c|type=int|storage=extern|tls=1|decl=54
// CHECK-NEXT: 1|null
// CHECK-NEXT: 0|VarDecl|name=pairs|file=t.c|type=PairPtr|desugared=const Pair *|storage=static|decl=55
// CHECK-NEXT: 1|null
// CHECK-NEXT: 1|Attr|name=section|argument=s\\1
// CHECK-NEXT: 1|Attr|name=aligned|value=32
// CHECK-NEXT: 0|VarDecl|name=tls_not|file=t.c|type=int|storage=extern|decl=56
// CHECK-NEXT: 1|null
// CHECK-NEXT: 1|Attr|name=asm|argument=other
// CHECK-NEXT: 0|VarDecl|name=tls_not|file=t.c|type=int|storage=extern|decl=56|previous=1
// CHECK-NEXT: 1|null
// CHECK-NEXT: 0|FunctionDecl|name=clean|file=t.c|type=void (int *)|storage=static|inline=1|decl=11
// CHECK-NEXT: 1|ParmVarDecl|name=p|type=int *|decl=57
// CHECK-NEXT: 1|CompoundStmt
// CHECK-NEXT: 0|FunctionDecl|name=stop|file=t.c|type=void (int, ...)|noreturn=1|decl=3
// CHECK-NEXT: 1|ParmVarDecl|type=int|decl=58
// CHECK-NEXT: 1|null
// CHECK-NEXT: 1|Attr|name=cold

// More attributes: of a tag, of a typedef name, with the alignment of a type or of the target, with
// two arguments; a redeclaration has none of those before it.
struct __attribute__((unused, may_alias, warn_unused_result, deprecated("old"))) Marked {
  int m __attribute__((aligned, unused));
};
enum __attribute__((mode(QI))) Small { SMALL };
typedef int Long __attribute__((mode(DI)));
_Alignas(double) _Alignas(4 * 4) int two;
int weak(const char *p __attribute__((unused)), ...) __attribute__((weak, pure));
int weak(const char *, ...) __attribute__((format(printf, 1, 2)));
int target __attribute__((visibility("hidden")));
extern int other __attribute__((alias("target")));
// CHECK-NEXT: 0|RecordDecl|name=Marked|file=t.c|decl=59|tag=struct|complete=1
// CHECK-NEXT: 1|Attr|name=deprecated|argument=old
// CHECK-NEXT: 1|Attr|name=unused
// CHECK-NEXT: 1|Attr|name=may_alias
// CHECK-NEXT: 1|Attr|name=warn_unused_result
// CHECK-NEXT: 1|FieldDecl|name=m|type=int|decl=60
// CHECK-NEXT: 2|Attr|name=aligned|value=16
// CHECK-NEXT: 2|Attr|name=unused
// CHECK-NEXT: 0|EnumDecl|name=Small|file=t.c|decl=61|complete=1
// CHECK-NEXT: 1|Attr|name=mode
// CHECK-NEXT: 1|EnumConstantDecl|name=SMALL|type=int|decl=62|value=0
// CHECK-NEXT: 0|TypedefDecl|name=Long|file=t.c|type=long|decl=63
// CHECK-NEXT: 1|Attr|name=mode
// CHECK-NEXT: 0|VarDecl|name=two|file=t.c|type=int|decl=64
// CHECK-NEXT: 1|null
// CHECK-NEXT: 1|Attr|name=_Alignas|value=8
// CHECK-NEXT: 1|Attr|name=_Alignas|value=16
// CHECK-NEXT: 0|FunctionDecl|name=weak|file=t.c|type=int (const char *, ...)|decl=65
// CHECK-NEXT: 1|ParmVarDecl|name=p|type=const char *|decl=66
// CHECK-NEXT: 2|Attr|name=unused
// CHECK-NEXT: 1|null
// CHECK-NEXT: 1|Attr|name=weak
// CHECK-NEXT: 1|Attr|name=pure
// CHECK-NEXT: 0|FunctionDecl|name=weak|file=t.c|type=int (const char *, ...)|decl=65|previous=1
// CHECK-NEXT: 1|ParmVarDecl|type=const char *|decl=67
// CHECK-NEXT: 1|null
// CHECK-NEXT: 1|Attr|name=format
// CHECK-NEXT: 0|VarDecl|name=target|file=t.c|type=int|decl=68
// CHECK-NEXT: 1|null
// CHECK-NEXT: 1|Attr|name=visibility
// CHECK-NEXT: 0|VarDecl|name=other|file=t.c|type=int|storage=extern|decl=69
// CHECK-NEXT: 1|null
// CHECK-NEXT: 1|Attr|name=alias|argument=target

// Statements.
int statements(int n) {
  ;
  if (n)
    n;
  if (n)
    ;
  else {
  }
  switch (n) {
  case 'a':
    break;
  default:;
  }
  switch ((unsigned __int128)n) {
  case -1:;
  }
  while (n)
    continue;
  do
    ;
  while (n);
  for (;;)
    break;
  for (int i = 0; i < n; ++i)
    __attribute__((nomerge)) stop(1);
  goto out;
out:
  return n;
}
void leave(void) { return; }
// CHECK-NEXT: 0|FunctionDecl|name=statements|file=t.c|type=int (int)|decl=7
// CHECK-NEXT: 1|ParmVarDecl|name=n|type=int|decl=1
// CHECK-NEXT: 1|CompoundStmt
// CHECK-NEXT: 2|NullStmt
// CHECK-NEXT: 2|IfStmt
// CHECK-NEXT: 3|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 4|DeclRefExpr|type=int|category=lvalue|decl=1|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 3|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 4|DeclRefExpr|type=int|category=lvalue|decl=1|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 3|null
// CHECK-NEXT: 2|IfStmt
// CHECK-NEXT: 3|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 4|DeclRefExpr|type=int|category=lvalue|decl=1|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 3|NullStmt
// CHECK-NEXT: 3|CompoundStmt
// CHECK-NEXT: 2|SwitchStmt
// CHECK-NEXT: 3|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 4|DeclRefExpr|type=int|category=lvalue|decl=1|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 3|CompoundStmt
// CHECK-NEXT: 4|CaseStmt|constant=97
// CHECK-NEXT: 5|CharacterLiteral|type=int|category=prvalue|value=97
// CHECK-NEXT: 5|null
// CHECK-NEXT: 5|BreakStmt
// CHECK-NEXT: 4|DefaultStmt
// CHECK-NEXT: 5|NullStmt
// CHECK-NEXT: 2|SwitchStmt
// CHECK-NEXT: 3|CStyleCastExpr|type=unsigned __int128|category=prvalue|cast=IntegralCast
// CHECK-NEXT: 4|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 5|DeclRefExpr|type=int|category=lvalue|decl=1|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 3|CompoundStmt
// CHECK-NEXT: 4|CaseStmt|constant=340282366920938463463374607431768211455
// CHECK-NEXT: 5|ImplicitCastExpr|type=unsigned __int128|category=prvalue|cast=IntegralCast
// CHECK-NEXT: 6|UnaryOperator|type=int|category=prvalue|op=-
// CHECK-NEXT: 7|IntegerLiteral|type=int|category=prvalue|value=1
// CHECK-NEXT: 5|null
// CHECK-NEXT: 5|NullStmt
// CHECK-NEXT: 2|WhileStmt
// CHECK-NEXT: 3|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 4|DeclRefExpr|type=int|category=lvalue|decl=1|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 3|ContinueStmt
// CHECK-NEXT: 2|DoStmt
// CHECK-NEXT: 3|NullStmt
// CHECK-NEXT: 3|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 4|DeclRefExpr|type=int|category=lvalue|decl=1|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 2|ForStmt
// CHECK-NEXT: 3|null
// CHECK-NEXT: 3|null
// CHECK-NEXT: 3|null
// CHECK-NEXT: 3|BreakStmt
// CHECK-NEXT: 2|ForStmt
// CHECK-NEXT: 3|DeclStmt
// CHECK-NEXT: 4|VarDecl|name=i|type=int|decl=2
// CHECK-NEXT: 5|IntegerLiteral|type=int|category=prvalue|value=0
// CHECK-NEXT: 3|BinaryOperator|type=int|category=prvalue|op=<
// CHECK-NEXT: 4|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 5|DeclRefExpr|type=int|category=lvalue|decl=2|declkind=VarDecl|name=i|decltype=int
// CHECK-NEXT: 4|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 5|DeclRefExpr|type=int|category=lvalue|decl=1|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 3|UnaryOperator|type=int|category=prvalue|op=++
// CHECK-NEXT: 4|DeclRefExpr|type=int|category=lvalue|decl=2|declkind=VarDecl|name=i|decltype=int
// CHECK-NEXT: 3|AttributedStmt
// CHECK-NEXT: 4|Attr|name=nomerge
// CHECK-NEXT: 4|CallExpr|type=void|category=prvalue
// CHECK-NEXT: 5|ImplicitCastExpr|type=void (*)(int, ...)|category=prvalue|cast=FunctionToPointerDecay
// CHECK-NEXT: 6|DeclRefExpr|type=void (int, ...)|category=prvalue|decl=3|declkind=FunctionDecl|name=stop|decltype=void (int, ...)
// CHECK-NEXT: 5|IntegerLiteral|type=int|category=prvalue|value=1
// CHECK-NEXT: 2|GotoStmt|label=4|name=out
// CHECK-NEXT: 2|LabelStmt|label=4|name=out
// CHECK-NEXT: 3|ReturnStmt
// CHECK-NEXT: 4|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 5|DeclRefExpr|type=int|category=lvalue|decl=1|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 0|FunctionDecl|name=leave|file=t.c|type=void (void)|decl=70
// CHECK-NEXT: 1|CompoundStmt
// CHECK-NEXT: 2|ReturnStmt
// CHECK-NEXT: 3|null

// The storage of a block; `cleanup` has the number of the function.
void block(void) {
  auto int a;
  register int r;
  extern int statements(int);
  static int s = 1;
  int c __attribute__((cleanup(clean), unused));
  struct Local { int x; } l;
}
// CHECK-NEXT: 0|FunctionDecl|name=block|file=t.c|type=void (void)|decl=71
// CHECK-NEXT: 1|CompoundStmt
// CHECK-NEXT: 2|DeclStmt
// CHECK-NEXT: 3|VarDecl|name=a|type=int|storage=auto|decl=5
// CHECK-NEXT: 4|null
// CHECK-NEXT: 2|DeclStmt
// CHECK-NEXT: 3|VarDecl|name=r|type=int|storage=register|decl=6
// CHECK-NEXT: 4|null
// CHECK-NEXT: 2|DeclStmt
// CHECK-NEXT: 3|FunctionDecl|name=statements|type=int (int)|storage=extern|decl=7|previous=1
// CHECK-NEXT: 4|ParmVarDecl|type=int|decl=8
// CHECK-NEXT: 4|null
// CHECK-NEXT: 2|DeclStmt
// CHECK-NEXT: 3|VarDecl|name=s|type=int|storage=static|decl=9
// CHECK-NEXT: 4|IntegerLiteral|type=int|category=prvalue|value=1
// CHECK-NEXT: 2|DeclStmt
// CHECK-NEXT: 3|VarDecl|name=c|type=int|decl=10
// CHECK-NEXT: 4|null
// CHECK-NEXT: 4|Attr|name=cleanup|function=clean|decl=11
// CHECK-NEXT: 4|Attr|name=unused
// CHECK-NEXT: 2|DeclStmt
// CHECK-NEXT: 3|RecordDecl|name=Local|decl=12|tag=struct|complete=1
// CHECK-NEXT: 4|FieldDecl|name=x|type=int|decl=13
// CHECK-NEXT: 3|VarDecl|name=l|type=struct Local|decl=14
// CHECK-NEXT: 4|null

// Literals and references. The value of `1.5L` is unknown on a host without x87's format, and only
// there: test_tree_dump.c has that.
void primary(int n) {
  1u;
  0xffffffffffffffff;
  -1;
  'a';
  L'b';
  u'c';
  U'd';
  1.5f;
  1.5;
  1.5L;
  "ab";
  u8"c";
  L"de";
  u"f";
  U"g";
  ONE;
  n;
  (n);
  __func__;
}
// CHECK-NEXT: 0|FunctionDecl|name=primary|file=t.c|type=void (int)|decl=72
// CHECK-NEXT: 1|ParmVarDecl|name=n|type=int|decl=16
// CHECK-NEXT: 1|CompoundStmt
// CHECK-NEXT: 2|IntegerLiteral|type=unsigned int|category=prvalue|value=1
// CHECK-NEXT: 2|IntegerLiteral|type=unsigned long|category=prvalue|value=18446744073709551615
// CHECK-NEXT: 2|UnaryOperator|type=int|category=prvalue|op=-
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=1
// CHECK-NEXT: 2|CharacterLiteral|type=int|category=prvalue|value=97
// CHECK-NEXT: 2|CharacterLiteral|type=int|category=prvalue|value=98|prefix=L
// CHECK-NEXT: 2|CharacterLiteral|type=unsigned short|category=prvalue|value=99|prefix=u
// CHECK-NEXT: 2|CharacterLiteral|type=unsigned int|category=prvalue|value=100|prefix=U
// CHECK-NEXT: 2|FloatingLiteral|type=float|category=prvalue|bits=3fc00000
// CHECK-NEXT: 2|FloatingLiteral|type=double|category=prvalue|bits=3ff8000000000000
// CHECK-NEXT: 2|FloatingLiteral|type=long double|category=prvalue|bits={{(3fffc000000000000000|unknown)}}
// CHECK-NEXT: 2|ImplicitCastExpr|type=char *|category=prvalue|cast=ArrayToPointerDecay
// CHECK-NEXT: 3|StringLiteral|type=char[3]|category=lvalue|units=61 62
// CHECK-NEXT: 2|ImplicitCastExpr|type=char *|category=prvalue|cast=ArrayToPointerDecay
// CHECK-NEXT: 3|StringLiteral|type=char[2]|category=lvalue|units=63|prefix=u8
// CHECK-NEXT: 2|ImplicitCastExpr|type=int *|category=prvalue|cast=ArrayToPointerDecay
// CHECK-NEXT: 3|StringLiteral|type=int[3]|category=lvalue|units=64 65|prefix=L
// CHECK-NEXT: 2|ImplicitCastExpr|type=unsigned short *|category=prvalue|cast=ArrayToPointerDecay
// CHECK-NEXT: 3|StringLiteral|type=unsigned short[2]|category=lvalue|units=66|prefix=u
// CHECK-NEXT: 2|ImplicitCastExpr|type=unsigned int *|category=prvalue|cast=ArrayToPointerDecay
// CHECK-NEXT: 3|StringLiteral|type=unsigned int[2]|category=lvalue|units=67|prefix=U
// CHECK-NEXT: 2|DeclRefExpr|type=long|category=prvalue|decl=15|declkind=EnumConstantDecl|name=ONE|decltype=long
// CHECK-NEXT: 2|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 3|DeclRefExpr|type=int|category=lvalue|decl=16|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 2|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 3|ParenExpr|type=int|category=lvalue
// CHECK-NEXT: 4|DeclRefExpr|type=int|category=lvalue|decl=16|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 2|ImplicitCastExpr|type=const char *|category=prvalue|cast=ArrayToPointerDecay
// CHECK-NEXT: 3|PredefinedExpr|type=const char[8]|category=lvalue|name=__func__
// CHECK-NEXT: 4|StringLiteral|type=const char[8]|category=lvalue|units=70 72 69 6d 61 72 79

// Operators.
void operators(int n, float f, PairPtr p, struct Later *l) {
  n++;
  --n;
  &n;
  *&n;
  __extension__ n;
  n * f;
  n = 2;
  n += f;
  n ? n : 1;
  n ?: 1.0;
  (n, 1);
  (short)n;
  p->a[1];
  1 [p->a];
  p[0].a;
  l->f;
  clean(&n);
}
// CHECK-NEXT: 0|FunctionDecl|name=operators|file=t.c|type=void (int, float, PairPtr, struct Later *)|decl=73
// CHECK-NEXT: 1|ParmVarDecl|name=n|type=int|decl=17
// CHECK-NEXT: 1|ParmVarDecl|name=f|type=float|decl=18
// CHECK-NEXT: 1|ParmVarDecl|name=p|type=PairPtr|desugared=const Pair *|decl=20
// CHECK-NEXT: 1|ParmVarDecl|name=l|type=struct Later *|decl=23
// CHECK-NEXT: 1|CompoundStmt
// CHECK-NEXT: 2|UnaryOperator|type=int|category=prvalue|op=++|postfix=1
// CHECK-NEXT: 3|DeclRefExpr|type=int|category=lvalue|decl=17|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 2|UnaryOperator|type=int|category=prvalue|op=--
// CHECK-NEXT: 3|DeclRefExpr|type=int|category=lvalue|decl=17|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 2|UnaryOperator|type=int *|category=prvalue|op=&
// CHECK-NEXT: 3|DeclRefExpr|type=int|category=lvalue|decl=17|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 2|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 3|UnaryOperator|type=int|category=lvalue|op=*
// CHECK-NEXT: 4|UnaryOperator|type=int *|category=prvalue|op=&
// CHECK-NEXT: 5|DeclRefExpr|type=int|category=lvalue|decl=17|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 2|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 3|UnaryOperator|type=int|category=lvalue|op=__extension__
// CHECK-NEXT: 4|DeclRefExpr|type=int|category=lvalue|decl=17|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 2|BinaryOperator|type=float|category=prvalue|op=*
// CHECK-NEXT: 3|ImplicitCastExpr|type=float|category=prvalue|cast=IntegralToFloating
// CHECK-NEXT: 4|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 5|DeclRefExpr|type=int|category=lvalue|decl=17|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 3|ImplicitCastExpr|type=float|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 4|DeclRefExpr|type=float|category=lvalue|decl=18|declkind=ParmVarDecl|name=f|decltype=float
// CHECK-NEXT: 2|BinaryOperator|type=int|category=prvalue|op==
// CHECK-NEXT: 3|DeclRefExpr|type=int|category=lvalue|decl=17|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=2
// CHECK-NEXT: 2|CompoundAssignOperator|type=int|category=prvalue|op=+=|compute=float
// CHECK-NEXT: 3|DeclRefExpr|type=int|category=lvalue|decl=17|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 3|ImplicitCastExpr|type=float|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 4|DeclRefExpr|type=float|category=lvalue|decl=18|declkind=ParmVarDecl|name=f|decltype=float
// CHECK-NEXT: 2|ConditionalOperator|type=int|category=prvalue
// CHECK-NEXT: 3|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 4|DeclRefExpr|type=int|category=lvalue|decl=17|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 3|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 4|DeclRefExpr|type=int|category=lvalue|decl=17|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=1
// CHECK-NEXT: 2|BinaryConditionalOperator|type=double|category=prvalue
// CHECK-NEXT: 3|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 4|DeclRefExpr|type=int|category=lvalue|decl=17|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 3|ImplicitCastExpr|type=double|category=prvalue|cast=IntegralToFloating
// CHECK-NEXT: 4|OpaqueValueExpr|type=int|category=prvalue
// CHECK-NEXT: 3|FloatingLiteral|type=double|category=prvalue|bits=3ff0000000000000
// CHECK-NEXT: 2|ParenExpr|type=int|category=prvalue
// CHECK-NEXT: 3|BinaryOperator|type=int|category=prvalue|op=,
// CHECK-NEXT: 4|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 5|DeclRefExpr|type=int|category=lvalue|decl=17|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 4|IntegerLiteral|type=int|category=prvalue|value=1
// CHECK-NEXT: 2|CStyleCastExpr|type=short|category=prvalue|cast=IntegralCast
// CHECK-NEXT: 3|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 4|DeclRefExpr|type=int|category=lvalue|decl=17|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 2|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 3|ArraySubscriptExpr|type=const int|category=lvalue
// CHECK-NEXT: 4|ImplicitCastExpr|type=const int *|category=prvalue|cast=ArrayToPointerDecay
// CHECK-NEXT: 5|MemberExpr|type=const int[2]|category=lvalue|name=a|arrow=1|index=0|decl=19
// CHECK-NEXT: 6|ImplicitCastExpr|type=PairPtr|desugared=const Pair *|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 7|DeclRefExpr|type=PairPtr|desugared=const Pair *|category=lvalue|decl=20|declkind=ParmVarDecl|name=p|decltype=PairPtr
// CHECK-NEXT: 4|IntegerLiteral|type=int|category=prvalue|value=1
// CHECK-NEXT: 2|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 3|ArraySubscriptExpr|type=const int|category=lvalue
// CHECK-NEXT: 4|IntegerLiteral|type=int|category=prvalue|value=1
// CHECK-NEXT: 4|ImplicitCastExpr|type=const int *|category=prvalue|cast=ArrayToPointerDecay
// CHECK-NEXT: 5|MemberExpr|type=const int[2]|category=lvalue|name=a|arrow=1|index=0|decl=19
// CHECK-NEXT: 6|ImplicitCastExpr|type=PairPtr|desugared=const Pair *|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 7|DeclRefExpr|type=PairPtr|desugared=const Pair *|category=lvalue|decl=20|declkind=ParmVarDecl|name=p|decltype=PairPtr
// CHECK-NEXT: 2|ImplicitCastExpr|type=const int *|category=prvalue|cast=ArrayToPointerDecay
// CHECK-NEXT: 3|MemberExpr|type=const int[2]|category=lvalue|name=a|index=0|decl=19
// CHECK-NEXT: 4|ArraySubscriptExpr|type=const Pair|category=lvalue
// CHECK-NEXT: 5|ImplicitCastExpr|type=PairPtr|desugared=const Pair *|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 6|DeclRefExpr|type=PairPtr|desugared=const Pair *|category=lvalue|decl=20|declkind=ParmVarDecl|name=p|decltype=PairPtr
// CHECK-NEXT: 5|IntegerLiteral|type=int|category=prvalue|value=0
// CHECK-NEXT: 2|ImplicitCastExpr|type=float|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 3|MemberExpr|type=float|category=lvalue|name=f|index=1|decl=21
// CHECK-NEXT: 4|MemberExpr|type=union (unnamed union at t.c:{{[0-9]+}}:3)|desugared=union (unnamed at t.c:{{[0-9]+}}:3)|category=lvalue|name=|arrow=1|index=2|decl=22
// CHECK-NEXT: 5|ImplicitCastExpr|type=struct Later *|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 6|DeclRefExpr|type=struct Later *|category=lvalue|decl=23|declkind=ParmVarDecl|name=l|decltype=struct Later *
// CHECK-NEXT: 2|CallExpr|type=void|category=prvalue
// CHECK-NEXT: 3|ImplicitCastExpr|type=void (*)(int *)|category=prvalue|cast=FunctionToPointerDecay
// CHECK-NEXT: 4|DeclRefExpr|type=void (int *)|category=prvalue|decl=11|declkind=FunctionDecl|name=clean|decltype=void (int *)
// CHECK-NEXT: 3|UnaryOperator|type=int *|category=prvalue|op=&
// CHECK-NEXT: 4|DeclRefExpr|type=int|category=lvalue|decl=17|declkind=ParmVarDecl|name=n|decltype=int

// `sizeof` and its relatives: the bounds of the arrays that are written there.
void traits(int n, int m) {
  sizeof n;
  sizeof(int[n][2][m]);
  sizeof(int[2][n]);
  sizeof(int[sizeof(int[n]) + 1][m]);
  sizeof(int(*)[n]);
  sizeof(int(*[2])[n]);
  typedef int Rows[n + 1][m];
  sizeof(Rows);
  sizeof(__typeof__(int[n]));
  typedef Rows *Pointers[m];
  typedef int (*(*Inside)(void))[n];
  _Alignof(int[n]);
  __alignof__(n);
}
// CHECK-NEXT: 0|FunctionDecl|name=traits|file=t.c|type=void (int, int)|decl=74
// CHECK-NEXT: 1|ParmVarDecl|name=n|type=int|decl=24
// CHECK-NEXT: 1|ParmVarDecl|name=m|type=int|decl=25
// CHECK-NEXT: 1|CompoundStmt
// CHECK-NEXT: 2|UnaryExprOrTypeTraitExpr|type=unsigned long|category=prvalue|name=sizeof
// CHECK-NEXT: 3|DeclRefExpr|type=int|category=lvalue|decl=24|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 2|UnaryExprOrTypeTraitExpr|type=unsigned long|category=prvalue|name=sizeof|argtype=int[n][2][m]
// CHECK-NEXT: 3|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 4|DeclRefExpr|type=int|category=lvalue|decl=24|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=2
// CHECK-NEXT: 3|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 4|DeclRefExpr|type=int|category=lvalue|decl=25|declkind=ParmVarDecl|name=m|decltype=int
// CHECK-NEXT: 2|UnaryExprOrTypeTraitExpr|type=unsigned long|category=prvalue|name=sizeof|argtype=int[2][n]
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=2
// CHECK-NEXT: 3|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 4|DeclRefExpr|type=int|category=lvalue|decl=24|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 2|UnaryExprOrTypeTraitExpr|type=unsigned long|category=prvalue|name=sizeof|argtype=int[sizeof(int[n]) + 1][m]
// CHECK-NEXT: 3|BinaryOperator|type=unsigned long|category=prvalue|op=+
// CHECK-NEXT: 4|UnaryExprOrTypeTraitExpr|type=unsigned long|category=prvalue|name=sizeof|argtype=int[n]
// CHECK-NEXT: 5|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 6|DeclRefExpr|type=int|category=lvalue|decl=24|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 4|ImplicitCastExpr|type=unsigned long|category=prvalue|cast=IntegralCast
// CHECK-NEXT: 5|IntegerLiteral|type=int|category=prvalue|value=1
// CHECK-NEXT: 3|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 4|DeclRefExpr|type=int|category=lvalue|decl=25|declkind=ParmVarDecl|name=m|decltype=int
// CHECK-NEXT: 2|UnaryExprOrTypeTraitExpr|type=unsigned long|category=prvalue|name=sizeof|argtype=int (*)[n]
// CHECK-NEXT: 2|UnaryExprOrTypeTraitExpr|type=unsigned long|category=prvalue|name=sizeof|argtype=int (*[2])[n]
// CHECK-NEXT: 2|DeclStmt
// CHECK-NEXT: 3|TypedefDecl|name=Rows|type=int[n + 1][m]|decl=26
// CHECK-NEXT: 4|BinaryOperator|type=int|category=prvalue|op=+
// CHECK-NEXT: 5|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 6|DeclRefExpr|type=int|category=lvalue|decl=24|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 5|IntegerLiteral|type=int|category=prvalue|value=1
// CHECK-NEXT: 4|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 5|DeclRefExpr|type=int|category=lvalue|decl=25|declkind=ParmVarDecl|name=m|decltype=int
// CHECK-NEXT: 2|UnaryExprOrTypeTraitExpr|type=unsigned long|category=prvalue|name=sizeof|argtype=Rows
// CHECK-NEXT: 2|UnaryExprOrTypeTraitExpr|type=unsigned long|category=prvalue|name=sizeof|argtype=typeof(int[n])
// CHECK-NEXT: 2|DeclStmt
// CHECK-NEXT: 3|TypedefDecl|name=Pointers|type=Rows *[m]|decl=27
// CHECK-NEXT: 4|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 5|DeclRefExpr|type=int|category=lvalue|decl=25|declkind=ParmVarDecl|name=m|decltype=int
// CHECK-NEXT: 2|DeclStmt
// CHECK-NEXT: 3|TypedefDecl|name=Inside|type=int (*(*)(void))[n]|decl=28
// CHECK-NEXT: 4|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 5|DeclRefExpr|type=int|category=lvalue|decl=24|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 2|UnaryExprOrTypeTraitExpr|type=unsigned long|category=prvalue|name=alignof|argtype=int[n]
// CHECK-NEXT: 3|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 4|DeclRefExpr|type=int|category=lvalue|decl=24|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 2|UnaryExprOrTypeTraitExpr|type=unsigned long|category=prvalue|name=__alignof
// CHECK-NEXT: 3|ParenExpr|type=int|category=lvalue
// CHECK-NEXT: 4|DeclRefExpr|type=int|category=lvalue|decl=24|declkind=ParmVarDecl|name=n|decltype=int

// Selections, what takes types, and variable arguments.
void selections(int n, ...) {
  _Generic(n, int: -n, default: 2);
  _Generic(int, Pair: 1, default: 2);
  __builtin_choose_expr(0, 1, n);
  __builtin_offsetof(struct Later, in[n].name);
  __builtin_types_compatible_p(int, const Pair);
  __builtin_va_list ap;
  __builtin_va_arg(ap, int);
}
// CHECK-NEXT: 0|FunctionDecl|name=selections|file=t.c|type=void (int, ...)|decl=75
// CHECK-NEXT: 1|ParmVarDecl|name=n|type=int|decl=29
// CHECK-NEXT: 1|CompoundStmt
// CHECK-NEXT: 2|GenericSelectionExpr|type=int|category=prvalue
// CHECK-NEXT: 3|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 4|DeclRefExpr|type=int|category=lvalue|decl=29|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 3|Association|type=int|selected=1
// CHECK-NEXT: 4|UnaryOperator|type=int|category=prvalue|op=-
// CHECK-NEXT: 5|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 6|DeclRefExpr|type=int|category=lvalue|decl=29|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 3|Association
// CHECK-NEXT: 4|IntegerLiteral|type=int|category=prvalue|value=2
// CHECK-NEXT: 2|GenericSelectionExpr|type=int|category=prvalue|controltype=int
// CHECK-NEXT: 3|null
// CHECK-NEXT: 3|Association|type=Pair
// CHECK-NEXT: 4|IntegerLiteral|type=int|category=prvalue|value=1
// CHECK-NEXT: 3|Association|selected=1
// CHECK-NEXT: 4|IntegerLiteral|type=int|category=prvalue|value=2
// CHECK-NEXT: 2|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 3|ChooseExpr|type=int|category=lvalue|chosen=2
// CHECK-NEXT: 4|IntegerLiteral|type=int|category=prvalue|value=0
// CHECK-NEXT: 4|IntegerLiteral|type=int|category=prvalue|value=1
// CHECK-NEXT: 4|DeclRefExpr|type=int|category=lvalue|decl=29|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 2|OffsetOfExpr|type=unsigned long|category=prvalue|of=struct Later, in[n].name
// CHECK-NEXT: 3|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 4|DeclRefExpr|type=int|category=lvalue|decl=29|declkind=ParmVarDecl|name=n|decltype=int
// CHECK-NEXT: 2|TypeTraitExpr|type=int|category=prvalue|types=int, const Pair
// CHECK-NEXT: 2|DeclStmt
// CHECK-NEXT: 3|VarDecl|name=ap|type=__builtin_va_list|desugared=struct __va_list_tag[1]|decl=30
// CHECK-NEXT: 4|null
// CHECK-NEXT: 2|VAArgExpr|type=int|category=prvalue
// CHECK-NEXT: 3|ImplicitCastExpr|type=struct __va_list_tag *|category=prvalue|cast=ArrayToPointerDecay
// CHECK-NEXT: 4|DeclRefExpr|type=__builtin_va_list|desugared=struct __va_list_tag[1]|category=lvalue|decl=30|declkind=VarDecl|name=ap|decltype=__builtin_va_list

// Overloaded functions, an argument that initializes a transparent union, a compound literal.
typedef union { int *i; float *f; } Either __attribute__((transparent_union));
void either(Either);
__attribute__((overloadable)) void over(int);
__attribute__((overloadable)) void over(float);
void calls(float *f, int *n) {
  either(f);
  over(1);
  __builtin_choose_expr(1, 1, over);
  (Pair){{1}};
  __atomic_load_n(n, 0);
}
// CHECK-NEXT: 0|RecordDecl|file=t.c|type=union Either|decl=76|tag=union|complete=1
// CHECK-NEXT: 1|Attr|name=transparent_union
// CHECK-NEXT: 1|FieldDecl|name=i|type=int *|decl=77
// CHECK-NEXT: 1|FieldDecl|name=f|type=float *|decl=32
// CHECK-NEXT: 0|TypedefDecl|name=Either|file=t.c|type=union Either|desugared=Either|decl=78
// CHECK-NEXT: 0|FunctionDecl|name=either|file=t.c|type=void (Either)|decl=31
// CHECK-NEXT: 1|ParmVarDecl|type=Either|decl=79
// CHECK-NEXT: 1|null
// CHECK-NEXT: 0|FunctionDecl|name=over|file=t.c|type=void (int)|decl=34
// CHECK-NEXT: 1|ParmVarDecl|type=int|decl=80
// CHECK-NEXT: 1|null
// CHECK-NEXT: 1|Attr|name=overloadable
// CHECK-NEXT: 0|FunctionDecl|name=over|file=t.c|type=void (float)|decl=81
// CHECK-NEXT: 1|ParmVarDecl|type=float|decl=82
// CHECK-NEXT: 1|null
// CHECK-NEXT: 1|Attr|name=overloadable
// CHECK-NEXT: 0|FunctionDecl|name=calls|file=t.c|type=void (float *, int *)|decl=83
// CHECK-NEXT: 1|ParmVarDecl|name=f|type=float *|decl=33
// CHECK-NEXT: 1|ParmVarDecl|name=n|type=int *|decl=36
// CHECK-NEXT: 1|CompoundStmt
// CHECK-NEXT: 2|CallExpr|type=void|category=prvalue
// CHECK-NEXT: 3|ImplicitCastExpr|type=void (*)(Either)|category=prvalue|cast=FunctionToPointerDecay
// CHECK-NEXT: 4|DeclRefExpr|type=void (Either)|category=prvalue|decl=31|declkind=FunctionDecl|name=either|decltype=void (Either)
// CHECK-NEXT: 3|CompoundLiteralExpr|type=Either|category=prvalue
// CHECK-NEXT: 4|InitListExpr|type=Either|category=prvalue|field=f|decl=32
// CHECK-NEXT: 5|ImplicitCastExpr|type=float *|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 6|DeclRefExpr|type=float *|category=lvalue|decl=33|declkind=ParmVarDecl|name=f|decltype=float *
// CHECK-NEXT: 2|CallExpr|type=void|category=prvalue
// CHECK-NEXT: 3|ImplicitCastExpr|type=void (*)(int)|category=prvalue|cast=FunctionToPointerDecay
// CHECK-NEXT: 4|DeclRefExpr|type=void (int)|category=prvalue|decl=34|declkind=FunctionDecl|name=over|decltype=void (int)
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=1
// CHECK-NEXT: 2|ChooseExpr|type=int|category=prvalue|chosen=1
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=1
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=1
// CHECK-NEXT: 3|UnresolvedLookupExpr|name=over
// CHECK-NEXT: 2|ImplicitCastExpr|type=Pair|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 3|CompoundLiteralExpr|type=Pair|category=lvalue
// CHECK-NEXT: 4|InitListExpr|type=Pair|category=prvalue
// CHECK-NEXT: 5|InitListExpr|type=int[2]|category=prvalue
// CHECK-NEXT: 6|IntegerLiteral|type=int|category=prvalue|value=1|first=0|last=0
// CHECK-NEXT: 6|ImplicitValueInitExpr|type=int|category=prvalue|first=1|last=1
// CHECK-NEXT: 2|CallExpr|type=int|category=prvalue
// CHECK-NEXT: 3|ImplicitCastExpr|type=void (*)()|category=prvalue|cast=BuiltinFnToFnPtr
// CHECK-NEXT: 4|DeclRefExpr|type=void ()|category=prvalue|decl=35|declkind=FunctionDecl|name=__atomic_load_n|decltype=void ()
// CHECK-NEXT: 3|ImplicitCastExpr|type=int *|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 4|DeclRefExpr|type=int *|category=lvalue|decl=36|declkind=ParmVarDecl|name=n|decltype=int *
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=0

// A declaration after its definition, and a definition with an identifier list.
int listed(a, b) float a; char b; { return b; }
int listed();
// CHECK-NEXT: 0|FunctionDecl|name=listed|file=t.c|type=int (double, int)|decl=84
// CHECK-NEXT: 1|ParmVarDecl|name=a|type=float|decl=85
// CHECK-NEXT: 1|ParmVarDecl|name=b|type=char|decl=37
// CHECK-NEXT: 1|CompoundStmt
// CHECK-NEXT: 2|ReturnStmt
// CHECK-NEXT: 3|ImplicitCastExpr|type=int|category=prvalue|cast=IntegralCast
// CHECK-NEXT: 4|ImplicitCastExpr|type=char|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 5|DeclRefExpr|type=char|category=lvalue|decl=37|declkind=ParmVarDecl|name=b|decltype=char
// CHECK-NEXT: 0|FunctionDecl|name=listed|file=t.c|type=int (double, int)|decl=84|previous=1
// CHECK-NEXT: 1|null

// CHECK-NEXT: end|functions=10|declarations=35|nodes=435
// CHECK-NOT: {{.}}
