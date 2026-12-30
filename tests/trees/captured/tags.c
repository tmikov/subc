typedef void Takes(struct InTypedef *);
int (*pointer)(struct InPointer { int x; } *, enum { ONE });
struct Outer { int (*member)(struct InMember *); };
void function(struct Own *, void (*)(struct InParameter *));
struct Ordered {
  enum { FIRST = sizeof(struct One { enum { WITHIN = sizeof(struct Two *) } e; }) } first;
  enum { SECOND = sizeof(struct Three *) } second;
};
