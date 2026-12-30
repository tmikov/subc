typedef int Number;
typedef Number *Pointer;
struct Point { int x, y : 5; Pointer p; struct { int in; }; union { int i; float f; } u; };
struct Point;
enum Color { RED, GREEN = 5, BLUE };
extern int counter, counter;
static _Thread_local int threaded __attribute__((aligned(16)));
_Static_assert(sizeof(int) == 4, "size");
struct Aligned { char c; int packed __attribute__((packed)); int aligned __attribute__((aligned(32))); };
typedef int Wide __attribute__((aligned(64)));
int variadic(const char *text, ...) __attribute__((format(printf, 1, 2)));
inline _Noreturn void stop(void);
void clean(int *);
int definition(int shadowed, Pointer q, struct Point *s) {
  int cleaned __attribute__((cleanup(clean))) = 'a', bound[shadowed];
  typedef int Row[shadowed];
  static const int *register_;
  extern int counter;
  struct Local { Number n; } local = {counter};
  return stop(), local.n;
}
