// Structures, unions and enumerations declared more than once with `deprecated` or `unavailable`:
// an attribute after the definition changes nothing and is warned about, one before it counts from
// there on, also for the definition.
//
// RUN: { ! %subc --target=x86_64-linux-gnu -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s

#define OLD __attribute__((deprecated))
#define GONE __attribute__((unavailable))

// After the definition.
struct S { int m; };
struct GONE S;
// CHECK: {{^}}{{.*}}availability-tags.check.c:[[@LINE-1]]:8: warning: attribute declaration must precede definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-3]]:8: note: previous definition is here{{$}}
struct OLD S;
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-1]]:8: warning: attribute declaration must precede definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-6]]:8: note: previous definition is here{{$}}
struct S *s;
union V { int m; };
union GONE V;
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-1]]:7: warning: attribute declaration must precede definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-3]]:7: note: previous definition is here{{$}}
union V v;
enum E { A };
enum GONE E;
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-1]]:6: warning: attribute declaration must precede definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-3]]:6: note: previous definition is here{{$}}
enum E e = A;

// Declared only.
struct Forward;
struct GONE Forward;
struct Forward;
struct Forward *forward;
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-1]]:8: error: 'Forward' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-3]]:8: note: 'Forward' has been explicitly marked unavailable here{{$}}
union OLD Union;
union Union *onlyDeclared;
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-1]]:7: warning: 'Union' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-3]]:7: note: 'Union' has been explicitly marked deprecated here{{$}}

// Then defined, with a use before its attribute.
struct Later;
struct Later *before;
struct OLD Later;
struct Later *between;
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-1]]:8: warning: 'Later' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-3]]:8: note: 'Later' has been explicitly marked deprecated here{{$}}
struct Later { struct Later *next; };
struct Later later;
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-1]]:8: warning: 'Later' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-7]]:8: note: 'Later' has been explicitly marked deprecated here{{$}}

// The attribute of a definition counts in it already, for a structure that is not in it.
struct Again;
typedef struct Again AgainName;
struct OLD Again {
  struct Inside { struct Again *next; AgainName *named; } inside;
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-1]]:26: warning: 'Again' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-3]]:8: note: 'Again' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-3]]:39: warning: 'AgainName' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-5]]:8: note: 'Again' has been explicitly marked deprecated here{{$}}
  AgainName *next;
};

// The definition has the one attribute, a declaration after it the other.
struct OLD Both { int m; };
struct GONE Both;
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-1]]:8: warning: attribute declaration must precede definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-3]]:12: note: previous definition is here{{$}}
struct Both both;
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-1]]:8: warning: 'Both' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-6]]:8: note: 'Both' has been explicitly marked deprecated here{{$}}

// A definition uses itself, and another of the same name in a block.
struct OLD Own { struct Own *next; struct { struct Own *inner; }; };
struct GONE GoneOwn { struct GoneOwn *next; };
struct GoneOwn *afterDefinition;
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-1]]:8: error: 'GoneOwn' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-3]]:13: note: 'GoneOwn' has been explicitly marked unavailable here{{$}}
void block(void) {
  struct Own { int m; } mine;
  struct Own again;
}
struct Own afterBlock;
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-1]]:8: warning: 'Own' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-11]]:8: note: 'Own' has been explicitly marked deprecated here{{$}}
struct OLD WithObject { int m; } object, *second;
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-1]]:12: warning: 'WithObject' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-2]]:8: note: 'WithObject' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-3]]:12: warning: 'WithObject' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-4]]:8: note: 'WithObject' has been explicitly marked deprecated here{{$}}
struct GONE { int m; } anonymous;
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-1]]:1: error: 'struct (unnamed at {{.*}}availability-tags.check.c:[[@LINE-1]]:1)' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-2]]:1: note: 'struct (unnamed at {{.*}}availability-tags.check.c:[[@LINE-2]]:1)' has been explicitly marked unavailable here{{$}}
struct { struct OLD { int m; } inner; union GONE { int n; }; } holder;
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-1]]:10: warning: 'struct (unnamed at {{.*}}availability-tags.check.c:[[@LINE-1]]:10)' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-2]]:17: note: 'struct (unnamed at {{.*}}availability-tags.check.c:[[@LINE-2]]:10)' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-3]]:39: error: 'union (anonymous at {{.*}}availability-tags.check.c:[[@LINE-3]]:39)' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-tags.check.c:[[@LINE-4]]:39: note: 'union (anonymous at {{.*}}availability-tags.check.c:[[@LINE-4]]:39)' has been explicitly marked unavailable here{{$}}
// CHECK-NEXT: END
