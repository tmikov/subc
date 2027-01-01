// Uses of unavailable declarations: each is an error, at the name, but in a declaration that is
// unavailable itself. The note is at the name of the declaration, not at the attribute.
//
// RUN: { ! %subc --target=x86_64-linux-gnu -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s

#define GONE __attribute__((unavailable))

// Each kind of declaration.
int function(int) GONE;
extern int object __attribute__((unavailable("use another")));
typedef int Name GONE;
struct GONE Record { int m; };
union GONE Union { int m; };
enum GONE Enum { OF_ENUM };
enum { CONSTANT GONE = 1, OTHER };
struct Members {
  int m GONE;
  int plain;
  struct { int inner GONE; };
  union { int inUnion __attribute__((unavailable("say \"no\"\n"))); } u;
};

// Each kind of place.
int calls(struct Members *p, struct Members v) {
  function(object);
// CHECK: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:3: error: 'function' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-18]]:5: note: 'function' has been explicitly marked unavailable here{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-3]]:12: error: 'object' is unavailable: use another{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-19]]:12: note: 'object' has been explicitly marked unavailable here{{$}}
  int (*pointer)(int) = function;
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:25: error: 'function' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-23]]:5: note: 'function' has been explicitly marked unavailable here{{$}}
  p->m = v.inner;
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:6: error: 'm' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-18]]:7: note: 'm' has been explicitly marked unavailable here{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-3]]:12: error: 'inner' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-18]]:16: note: 'inner' has been explicitly marked unavailable here{{$}}
  v.u.inUnion++;
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:7: error: 'inUnion' is unavailable: say "no"{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-20]]:15: note: 'inUnion' has been explicitly marked unavailable here{{$}}
  switch (p->plain) {
  case CONSTANT:
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:8: error: 'CONSTANT' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-29]]:8: note: 'CONSTANT' has been explicitly marked unavailable here{{$}}
    return OTHER;
  case OF_ENUM:
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:8: error: 'OF_ENUM' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-34]]:11: note: 'Enum' has been explicitly marked unavailable here{{$}}
    break;
  }
  return sizeof(Name) + _Alignof(struct Record) + (Name)1 + __alignof__(object);
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:17: error: 'Name' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-42]]:13: note: 'Name' has been explicitly marked unavailable here{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-3]]:41: error: 'Record' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-43]]:13: note: 'Record' has been explicitly marked unavailable here{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-5]]:52: error: 'Name' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-46]]:13: note: 'Name' has been explicitly marked unavailable here{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-7]]:73: error: 'object' is unavailable: use another{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-49]]:12: note: 'object' has been explicitly marked unavailable here{{$}}
}
Name typeOfObject;
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:1: error: 'Name' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-52]]:13: note: 'Name' has been explicitly marked unavailable here{{$}}
struct Record typeOfAnother, *twice;
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:8: error: 'Record' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-54]]:13: note: 'Record' has been explicitly marked unavailable here{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-3]]:8: error: 'Record' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-56]]:13: note: 'Record' has been explicitly marked unavailable here{{$}}
union Union *pointer;
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:7: error: 'Union' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-58]]:12: note: 'Union' has been explicitly marked unavailable here{{$}}
enum Enum enumeration;
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:6: error: 'Enum' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-60]]:11: note: 'Enum' has been explicitly marked unavailable here{{$}}
int size[sizeof(Name)];
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:17: error: 'Name' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-66]]:13: note: 'Name' has been explicitly marked unavailable here{{$}}
__typeof__(object) sameType;
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:12: error: 'object' is unavailable: use another{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-70]]:12: note: 'object' has been explicitly marked unavailable here{{$}}
_Alignas(Name) char aligned;
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:10: error: 'Name' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-72]]:13: note: 'Name' has been explicitly marked unavailable here{{$}}
_Static_assert(sizeof(Name) == sizeof(int), "");
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:23: error: 'Name' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-75]]:13: note: 'Name' has been explicitly marked unavailable here{{$}}
int parameters(Name a, struct Record *b);
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:16: error: 'Name' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-78]]:13: note: 'Name' has been explicitly marked unavailable here{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-3]]:31: error: 'Record' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-79]]:13: note: 'Record' has been explicitly marked unavailable here{{$}}
Name result(void);
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:1: error: 'Name' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-83]]:13: note: 'Name' has been explicitly marked unavailable here{{$}}
int oldStyle(a, b) Name a; struct Record *b; { return a + b->m; }
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:20: error: 'Name' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-86]]:13: note: 'Name' has been explicitly marked unavailable here{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-3]]:35: error: 'Record' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-87]]:13: note: 'Record' has been explicitly marked unavailable here{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-5]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
struct HasMembers { Name a, *b; int width : sizeof(Name); struct { Name c; }; };
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:21: error: 'Name' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-92]]:13: note: 'Name' has been explicitly marked unavailable here{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-3]]:52: error: 'Name' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-94]]:13: note: 'Name' has been explicitly marked unavailable here{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-5]]:68: error: 'Name' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-96]]:13: note: 'Name' has been explicitly marked unavailable here{{$}}
enum { FROM_CONSTANT = CONSTANT, FROM_ENUM = OF_ENUM };
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:24: error: 'CONSTANT' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-95]]:8: note: 'CONSTANT' has been explicitly marked unavailable here{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-3]]:46: error: 'OF_ENUM' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-98]]:11: note: 'Enum' has been explicitly marked unavailable here{{$}}
void block(void) {
  extern Name object2;
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:10: error: 'Name' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-105]]:13: note: 'Name' has been explicitly marked unavailable here{{$}}
  int blockFunction(Name);
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:21: error: 'Name' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-108]]:13: note: 'Name' has been explicitly marked unavailable here{{$}}
  static struct Record s;
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:17: error: 'Record' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-110]]:13: note: 'Record' has been explicitly marked unavailable here{{$}}
  for (Name i = 0; i < object; ++i)
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:8: error: 'Name' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-114]]:13: note: 'Name' has been explicitly marked unavailable here{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-3]]:24: error: 'object' is unavailable: use another{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-117]]:12: note: 'object' has been explicitly marked unavailable here{{$}}
    ;
  (struct Record){1};
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:11: error: 'Record' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-119]]:13: note: 'Record' has been explicitly marked unavailable here{{$}}
  _Generic(0, int: 1, Name *: 2);
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:23: error: 'Name' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-123]]:13: note: 'Name' has been explicitly marked unavailable here{{$}}
  __builtin_offsetof(struct Members, m);
  __builtin_offsetof(struct Record, m);
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:29: error: 'Record' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-126]]:13: note: 'Record' has been explicitly marked unavailable here{{$}}
  __builtin_va_list list;
  __builtin_va_arg(list, Name);
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:26: error: 'Name' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-131]]:13: note: 'Name' has been explicitly marked unavailable here{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-14]]:3: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-12]]:20: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-10]]:3: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-10]]:3: warning: expression result unused{{$}}
}
void clean(int *) GONE;
void cleans(void) { int i __attribute__((cleanup(clean))) = 0; }
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:50: error: 'clean' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-3]]:6: note: 'clean' has been explicitly marked unavailable here{{$}}

// The members a list gives a value, with a designator and without one.
struct Members positional = {1, 2, 3, 4};
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:30: error: 'm' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-139]]:7: note: 'm' has been explicitly marked unavailable here{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-3]]:36: error: 'inner' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-139]]:16: note: 'inner' has been explicitly marked unavailable here{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-5]]:39: error: 'inUnion' is unavailable: say "no"{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-140]]:15: note: 'inUnion' has been explicitly marked unavailable here{{$}}
struct Members designated = {.m = 1, .inner = 2, .u.inUnion = 3};
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:31: error: 'm' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-146]]:7: note: 'm' has been explicitly marked unavailable here{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-3]]:39: error: 'inner' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-146]]:16: note: 'inner' has been explicitly marked unavailable here{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-5]]:53: error: 'inUnion' is unavailable: say "no"{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-147]]:15: note: 'inUnion' has been explicitly marked unavailable here{{$}}
struct Members element[2] = {[1].m = 1, [0] = {1}};
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:34: error: 'm' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-153]]:7: note: 'm' has been explicitly marked unavailable here{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-3]]:48: error: 'm' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-155]]:7: note: 'm' has been explicitly marked unavailable here{{$}}

// A typedef name of an unavailable type is unavailable, one of another unavailable name is not.
typedef struct Record Second;
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:16: error: 'Record' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-165]]:13: note: 'Record' has been explicitly marked unavailable here{{$}}
Second second;
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:1: error: 'Second' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-168]]:13: note: 'Record' has been explicitly marked unavailable here{{$}}
typedef Name NameAgain;
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:9: error: 'Name' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-172]]:13: note: 'Name' has been explicitly marked unavailable here{{$}}
NameAgain nameAgain;
typedef struct GONE { int m; } OfAnonymous;
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:9: error: 'OfAnonymous' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-2]]:9: note: 'OfAnonymous' has been explicitly marked unavailable here{{$}}
OfAnonymous ofAnonymous;
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:1: error: 'OfAnonymous' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-5]]:9: note: 'OfAnonymous' has been explicitly marked unavailable here{{$}}

// An attribute counts from the declaration it is on; the note is at the name of the last one, with
// an attribute or without.
int later(void);
int before = sizeof(later());
int later(void) GONE;
int after = sizeof(later());
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:20: error: 'later' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-3]]:5: note: 'later' has been explicitly marked unavailable here{{$}}
int later(void) __attribute__((unavailable("again")));
int later(void);
int atLast = sizeof(later());
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:21: error: 'later' is unavailable: again{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-3]]:5: note: 'later' has been explicitly marked unavailable here{{$}}

// Nothing is said in a declaration that is unavailable itself, wherever its attribute is.
int inUnavailable(Name a) GONE;
GONE Name inFront;
Name behind GONE, notBehind;
Name notFirst, second2 GONE;
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:1: error: 'Name' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-201]]:13: note: 'Name' has been explicitly marked unavailable here{{$}}
void GONE body(Name a) {
  Name b = function(object);
  body(b);
  { struct Record c; for (Name d;;) ; }
}
struct GONE Holder {
  Name a;
  struct { Name b; } c;
  struct Tagged { Name d; } e;
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:19: error: 'Name' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-212]]:13: note: 'Name' has been explicitly marked unavailable here{{$}}
};
struct { Name a GONE; Name b __attribute__((deprecated)); } eachMember;
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:23: error: 'Name' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-216]]:13: note: 'Name' has been explicitly marked unavailable here{{$}}
enum GONE { IN_OLD = CONSTANT };
enum { MARKED GONE = CONSTANT, NOT_MARKED = CONSTANT };
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:45: error: 'CONSTANT' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-216]]:8: note: 'CONSTANT' has been explicitly marked unavailable here{{$}}
typedef Name Renamed GONE;
void inDeprecated(Name a) __attribute__((deprecated));
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:19: error: 'Name' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-224]]:13: note: 'Name' has been explicitly marked unavailable here{{$}}
int initialized GONE = CONSTANT;
void parameterMarked(Name a GONE, Name b);
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:22: error: 'Name' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-228]]:13: note: 'Name' has been explicitly marked unavailable here{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-3]]:35: error: 'Name' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-230]]:13: note: 'Name' has been explicitly marked unavailable here{{$}}
void __attribute__((deprecated)) deprecatedBody(void) { function(object); }
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:57: error: 'function' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-235]]:5: note: 'function' has been explicitly marked unavailable here{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-3]]:66: error: 'object' is unavailable: use another{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-236]]:12: note: 'object' has been explicitly marked unavailable here{{$}}

// Of both attributes the error counts.
int both(void) __attribute__((deprecated("old"), unavailable("gone")));
int useBoth = sizeof(both());
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:22: error: 'both' is unavailable: gone{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-3]]:5: note: 'both' has been explicitly marked unavailable here{{$}}

// The use of an expression with an error is what it would be without.
extern struct Plain { char c[3]; } plain GONE;
_Static_assert(sizeof(plain) == 3, "the size is known");
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:23: error: 'plain' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-3]]:36: note: 'plain' has been explicitly marked unavailable here{{$}}
char *notConverted = &plain;
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-1]]:7: warning: incompatible pointer types initializing 'char *' with an expression of type 'struct Plain *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-2]]:23: error: 'plain' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}unavailable.check.c:[[@LINE-7]]:36: note: 'plain' has been explicitly marked unavailable here{{$}}
// CHECK-NEXT: END
