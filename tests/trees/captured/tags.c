typedef void Takes(struct InTypedef *);
int (*pointer)(struct InPointer { int x; } *, enum { ONE });
struct Outer { int (*member)(struct InMember *); };
void function(struct Own *, void (*)(struct InParameter *));
struct Ordered {
  enum { FIRST = sizeof(struct One { enum { WITHIN = sizeof(struct Two *) } e; }) } first;
  enum { SECOND = sizeof(struct Three *) } second;
};
enum { BOOL_CONSTANT = (_Bool)5 };
struct BoolWidth { int one : (_Bool)1; };
int bool_choice = __builtin_choose_expr((_Bool)0, 2, 3);
_Alignas((_Bool)1) char bool_alignment;
