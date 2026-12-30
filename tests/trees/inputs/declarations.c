// Declarations of the file scope: storage, linkage, qualifiers, typedefs, functions and pointers to
// them.

typedef __SIZE_TYPE__ size_t;
typedef int Compare(const void *, const void *);
typedef void (*Handler)(int);
typedef const char *Text;
typedef int Row[3];

// Objects: tentative definitions, `extern`, `static`, several in a declaration.
int tentative;
int tentative;
extern int elsewhere;
static int internal = 1, *to_internal = &internal;
extern int with_value;
int with_value = 2;
const volatile int qualified = 3;
Text texts[] = {"a", "b"};
Row rows[2] = {{1}};
const Row constant_row = {1, 2};
int *const constant_pointers[2] = {&internal, 0};
const int *restrict_none;
int *volatile *const deep = 0;

// Constants of type `_Bool` where the compiler needs a value.
enum { TRUE = (_Bool)5, FALSE = (_Bool)0 };
struct Flag {
  int one : (_Bool)1;
};
int chosen = __builtin_choose_expr((_Bool)1, 2, 3);
_Alignas((_Bool)1) char aligned;

// Functions: with and without names of parameters, returning pointers to functions, `inline`.
static int forward(int, Text);
Handler handler(int which, Handler);
void (*direct(int which, void (*)(int)))(int);
static inline int doubled(int x) {
  return x * 2;
}
int uses_forward(void) {
  return forward(1, "a") + doubled(2) + tentative;
}
static int forward(int n, Text t) {
  return n + *t;
}
int arrays(int a[const 3], const Row b, int c[static 2]) {
  return a[0] + b[1] + c[1];
}
size_t spelled_twice(size_t);
__SIZE_TYPE__ spelled_twice(__SIZE_TYPE__ n) {
  return n;
}

// Functions of the library, declared as headers do; what is computed with their results.
void *memcpy(void *restrict to, const void *restrict from, size_t size);
size_t strlen(Text);
void qsort(void *base, size_t count, size_t size, Compare *compare);
int printf(const char *restrict format, ...);
typedef __builtin_va_list List;
int vprintf(const char *restrict format, List arguments);
static int order(const void *a, const void *b) {
  return *(const int *)a - *(const int *)b;
}
void library(int *p, char *q) {
  size_t n = strlen(q) + 1;
  n += strlen(q);
  memcpy(p, q, n ? strlen(q) : 0);
  (memcpy)(p, q, 1);
  qsort(p, 2, sizeof *p, order);
  printf("%zu", n);
  size_t (*length)(Text) = strlen;
  length(q);
}

// Functions that do not return, as values: subc has no such type of a function.
__attribute__((noreturn)) void stop(void);
void go(void);
void (*stopping)(void) = stop;
void (*stopping_too)(void) = &stop;
void pointers(int n) {
  void (*p)(void) = stop;
  p = stop;
  p = n ? stop : go;
  ((void (*)(void))stop)();
  (stop)();
}

// Assertions, and enumerations with a constant outside of `int`, with one that is not negative in
// their type, and with a type written after the name.
_Static_assert(sizeof(Row) == 3 * sizeof(int), "three");
enum Beyond { BEYOND_SMALL = 1, BEYOND_LARGE = 0x80000000 };
unsigned large = BEYOND_LARGE;
long small = BEYOND_SMALL;
enum Beyond beyond = BEYOND_SMALL;
enum Unsigned { UNSIGNED_ALL = ~0u, UNSIGNED_LONG = ~0ul };
enum Fixed : unsigned char { FIXED_ONE = 1, FIXED_LARGE = 255 } fixed = FIXED_LARGE;
enum Announced : const short;
enum Announced : short { ANNOUNCED = -1 };
enum Never : size_t;

// Structures and unions without a name in the parameters of a function.
int unnamed_in_parameters(struct {
  struct {
    int z;
  } q;
  struct NamedInParameter {
    int w;
  } r;
} *a, union { int u; float f; } b, enum { IN_PARAMETER } c) {
  return a->q.z + a->r.w + b.u + (c == IN_PARAMETER);
}
void unnamed_in_prototype(struct { int i; } *);
