// Where a tag is declared: in the parameters of a type, in the value of an enumerator, in a member.

// Those in the parameters of a declared function are nowhere in Clang's tree.
void own(struct Own *, struct Own *);
void own_and_other(struct A { int i; } * a, void (*p)(struct Other *));

// Those in the parameters of a type are declared at file scope, though not visible there.
typedef void Takes(struct InTypedef *);
int (*pointer)(struct InPointer { int x; } *, enum {ONE});
void (*returned(struct Own *))(struct InResult *);
int size = sizeof(int (*)(struct InTypeName *));
struct Outer {
  int (*member)(struct InMember *);
  struct In {
    int i;
  } in;
};

// One in the value of an enumerator.
enum Values { FIRST = sizeof(struct One { int m; }), SECOND = sizeof(union Two *), THIRD };
struct Ordered {
  enum { INNER = sizeof(struct Three *) } first;
  enum { INNER2 = sizeof(struct Four *) } second;
};

// Declared before it is defined, and again after it.
struct Late;
struct Late *late;
struct Late {
  struct Late *next;
};
struct Late;
union Late2 {
  int i;
};
enum Early { EARLY = 3 };
enum Early early = EARLY;

// In a body.
int body(struct Parameter { int a, b; } * p) {
  struct Local {
    int (*of)(struct InLocal *);
  } l;
  void (*f)(struct InBlock *) = 0;
  enum { X = sizeof(struct Hidden { int m; }) };
  sizeof(struct InSizeof { int m; });
  return p->b + X + (l.of == 0) + (f == 0);
}
