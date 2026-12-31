// Uses of deprecated declarations: Clang warns about each, at the name, where the declaration the
// use is in is neither deprecated nor unavailable itself.
//
// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s
// RUN: { %subc --target=arm64-apple-macos -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s

#define OLD __attribute__((deprecated))

// Each kind of declaration.
int function(int) OLD;
extern int object __attribute__((deprecated("use another")));
typedef int Name OLD;
struct OLD Record { int m; };
union OLD Union { int m; };
enum OLD Enum { OF_ENUM };
enum { CONSTANT OLD = 1, OTHER };
struct Members {
  int m OLD;
  int plain;
  struct { int inner OLD; };
  union { int inUnion __attribute__((deprecated("say \"no\"\n"))); } u;
};

// Each kind of place.
int calls(struct Members *p, struct Members v) {
  function(object);
// CHECK: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:3: warning: 'function' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-18]]:19: note: 'function' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-3]]:12: warning: 'object' is deprecated: use another{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-19]]:34: note: 'object' has been explicitly marked deprecated here{{$}}
  int (*pointer)(int) = function;
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:25: warning: 'function' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-23]]:19: note: 'function' has been explicitly marked deprecated here{{$}}
  p->m = v.inner;
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:6: warning: 'm' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-18]]:9: note: 'm' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-3]]:12: warning: 'inner' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-18]]:22: note: 'inner' has been explicitly marked deprecated here{{$}}
  v.u.inUnion++;
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:7: warning: 'inUnion' is deprecated: say "no"{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-20]]:38: note: 'inUnion' has been explicitly marked deprecated here{{$}}
  switch (p->plain) {
  case CONSTANT:
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:8: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-29]]:17: note: 'CONSTANT' has been explicitly marked deprecated here{{$}}
    return OTHER;
  case OF_ENUM:
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:8: warning: 'OF_ENUM' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-34]]:6: note: 'Enum' has been explicitly marked deprecated here{{$}}
    break;
  }
  return sizeof(Name) + _Alignof(struct Record) + (Name)1 + __alignof__(object);
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:17: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-42]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-3]]:41: warning: 'Record' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-43]]:8: note: 'Record' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-5]]:52: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-46]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-7]]:73: warning: 'object' is deprecated: use another{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-49]]:34: note: 'object' has been explicitly marked deprecated here{{$}}
}
Name typeOfObject;
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:1: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-52]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
struct Record typeOfAnother, *twice;
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:8: warning: 'Record' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-54]]:8: note: 'Record' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-3]]:8: warning: 'Record' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-56]]:8: note: 'Record' has been explicitly marked deprecated here{{$}}
union Union *pointer;
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:7: warning: 'Union' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-58]]:7: note: 'Union' has been explicitly marked deprecated here{{$}}
enum Enum enumeration;
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:6: warning: 'Enum' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-60]]:6: note: 'Enum' has been explicitly marked deprecated here{{$}}
int size[sizeof(Name)];
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:17: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-66]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
__typeof__(object) sameType;
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:12: warning: 'object' is deprecated: use another{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-70]]:34: note: 'object' has been explicitly marked deprecated here{{$}}
_Alignas(Name) char aligned;
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:10: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-72]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
_Static_assert(sizeof(Name) == sizeof(int), "");
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:23: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-75]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
int parameters(Name a, struct Record *b);
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:16: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-78]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-3]]:31: warning: 'Record' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-79]]:8: note: 'Record' has been explicitly marked deprecated here{{$}}
Name result(void);
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:1: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-83]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
int oldStyle(a, b) Name a; struct Record *b; { return a + b->m; }
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:20: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-86]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-3]]:35: warning: 'Record' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-87]]:8: note: 'Record' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-5]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
struct HasMembers { Name a, *b; int width : sizeof(Name); struct { Name c; }; };
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:21: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-92]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-3]]:52: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-94]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-5]]:68: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-96]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
enum { FROM_CONSTANT = CONSTANT, FROM_ENUM = OF_ENUM };
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:24: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-95]]:17: note: 'CONSTANT' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-3]]:46: warning: 'OF_ENUM' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-98]]:6: note: 'Enum' has been explicitly marked deprecated here{{$}}
void block(void) {
  extern Name object2;
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:10: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-105]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
  int blockFunction(Name);
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:21: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-108]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
  static struct Record s;
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:17: warning: 'Record' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-110]]:8: note: 'Record' has been explicitly marked deprecated here{{$}}
  for (Name i = 0; i < object; ++i)
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:8: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-114]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-3]]:24: warning: 'object' is deprecated: use another{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-117]]:34: note: 'object' has been explicitly marked deprecated here{{$}}
    ;
  (struct Record){1};
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:11: warning: 'Record' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-119]]:8: note: 'Record' has been explicitly marked deprecated here{{$}}
  _Generic(0, int: 1, Name *: 2);
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:23: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-123]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
  __builtin_offsetof(struct Members, m);
  __builtin_offsetof(struct Record, m);
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:29: warning: 'Record' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-126]]:8: note: 'Record' has been explicitly marked deprecated here{{$}}
  __builtin_va_list list;
  __builtin_va_arg(list, Name);
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:26: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-131]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-14]]:3: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-12]]:20: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-10]]:3: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-10]]:3: warning: expression result unused{{$}}
}
void clean(int *) OLD;
void cleans(void) { int i __attribute__((cleanup(clean))) = 0; }
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:50: warning: 'clean' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-3]]:19: note: 'clean' has been explicitly marked deprecated here{{$}}

// The members a list gives a value, with a designator and without one.
struct Members positional = {1, 2, 3, 4};
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:30: warning: 'm' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-139]]:9: note: 'm' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-3]]:36: warning: 'inner' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-139]]:22: note: 'inner' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-5]]:39: warning: 'inUnion' is deprecated: say "no"{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-140]]:38: note: 'inUnion' has been explicitly marked deprecated here{{$}}
struct Members designated = {.m = 1, .inner = 2, .u.inUnion = 3};
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:31: warning: 'm' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-146]]:9: note: 'm' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-3]]:39: warning: 'inner' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-146]]:22: note: 'inner' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-5]]:53: warning: 'inUnion' is deprecated: say "no"{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-147]]:38: note: 'inUnion' has been explicitly marked deprecated here{{$}}
struct Members element[2] = {[1].m = 1, [0] = {1}};
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:34: warning: 'm' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-153]]:9: note: 'm' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-3]]:48: warning: 'm' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-155]]:9: note: 'm' has been explicitly marked deprecated here{{$}}

// A typedef name of a deprecated type is deprecated, one of another deprecated name is not.
typedef struct Record Second;
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:16: warning: 'Record' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-165]]:8: note: 'Record' has been explicitly marked deprecated here{{$}}
Second second;
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:1: warning: 'Second' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-168]]:8: note: 'Record' has been explicitly marked deprecated here{{$}}
typedef Name NameAgain;
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:9: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-172]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
NameAgain nameAgain;
typedef struct OLD { int m; } OfAnonymous;
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:9: warning: 'OfAnonymous' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-2]]:16: note: 'OfAnonymous' has been explicitly marked deprecated here{{$}}
OfAnonymous ofAnonymous;
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:1: warning: 'OfAnonymous' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-5]]:16: note: 'OfAnonymous' has been explicitly marked deprecated here{{$}}

// An attribute counts from the declaration it is on; the last with one is that of the note.
int later(void);
int before = sizeof(later());
int later(void) OLD;
int after = sizeof(later());
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:20: warning: 'later' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-3]]:17: note: 'later' has been explicitly marked deprecated here{{$}}
int later(void) __attribute__((deprecated("again")));
int later(void);
int atLast = sizeof(later());
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:21: warning: 'later' is deprecated: again{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-4]]:32: note: 'later' has been explicitly marked deprecated here{{$}}

// Nothing is said in a declaration that is deprecated itself, wherever its attribute is.
int inDeprecated(Name a) OLD;
OLD Name inFront;
Name behind OLD, notBehind;
Name notFirst, second2 OLD;
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:1: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-200]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
void OLD body(Name a) {
  Name b = function(object);
  body(b);
  { struct Record c; for (Name d;;) ; }
}
struct OLD Holder {
  Name a;
  struct { Name b; } c;
  struct Tagged { Name d; } e;
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:19: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-211]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
};
struct { Name a OLD; Name b __attribute__((unavailable)); } eachMember;
enum OLD { IN_OLD = CONSTANT };
enum { MARKED OLD = CONSTANT, NOT_MARKED = CONSTANT };
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:44: warning: 'CONSTANT' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-213]]:17: note: 'CONSTANT' has been explicitly marked deprecated here{{$}}
typedef Name Renamed OLD;
void inUnavailable(Name a) __attribute__((unavailable));
int initialized OLD = CONSTANT;
void parameterMarked(Name a OLD, Name b);
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-1]]:22: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-223]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-3]]:34: warning: 'Name' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}deprecated.check.c:[[@LINE-225]]:18: note: 'Name' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: END
