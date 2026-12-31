// `typeof` of types and of expressions, in every place where a type may be.

int i;
const int ci = 1;
volatile int vi;
int arr[3];
int fn(int);
struct S {
  int a;
} s;
double d;

// Declarations: objects, typedefs, members; arrays of variable length.
void declarations(int n) {
  __typeof__(int) a;
  __typeof__(i) b = 1;
  __typeof__(i + d) c;
  __typeof__(arr) e;
  __typeof__(fn) f;
  __typeof__(&arr[0]) g = arr;
  __typeof__(ci) h = 2;
  __typeof__(vi) j;
  __typeof__(*&s) k = s;
  __typeof__(s.a) l;
  __typeof__("abc") m = "abc";
  __typeof__(1 ? i : d) o;
  __typeof__((struct S){1}) q;
  __typeof__(int *) r, t;
  const __typeof__(i) u = 1;
  __typeof__(i) *v = &i;
  __typeof__(i) w[3];
  __typeof__(__typeof__(i)) x;
  __typeof__(fn(1)) y;
  __typeof__(sizeof(int)) z;
  __typeof__(i++) nn;
  __typeof__(struct { int q; }) st;
  int vla[n];
  __typeof__(vla) v1;
  __typeof__(int[n++]) v2;
  __typeof__(vla[0]) v3;
  __typeof__(&vla) v4 = &vla;
  __typeof__(*(int(*)[n])0) v5;
  typedef __typeof__(i + 1) T;
  T t1 = 1;
  typedef __typeof__(vla) TV;
  TV t2;
  typedef __typeof__(int[n]) TV2;
  typedef __typeof__(T) T3;
  typedef __typeof__(i) *TP;
  typedef __typeof__(fn) TF;
  extern __typeof__(i) i;
  extern __typeof__(fn) fn;
  static __typeof__(i) sti = 3;
  struct {
    __typeof__(i + 1) m;
    __typeof__(arr) n;
  } rec;
}

// Casts, `sizeof`, compound literals, associations.
void expressions(int n) {
  (__typeof__(i))d;
  (__typeof__(&i))0;
  sizeof(__typeof__(i));
  sizeof(__typeof__(i++));
  (__typeof__(s)){1};
  (__typeof__(arr)){1};
  _Alignof(__typeof__(d));
  _Generic(i, __typeof__(i): 1, default: 2);
  __builtin_types_compatible_p(__typeof__(i), int);
  int v[n];
  sizeof(__typeof__(v));
  (__typeof__(v) *)0;
  __builtin_offsetof(__typeof__(s), a);
  __builtin_va_list ap;
  __builtin_va_arg(ap, __typeof__(i));
}

// Parameters, and the result of a function.
void parameters(int n, __typeof__(n) a, int b[sizeof(__typeof__(a))]) {
  a;
  b;
}
__typeof__(i) returned(void) {
  return 1;
}
__typeof__(i) file_scope = 1;
typedef __typeof__(i + 2) FT;
FT file_scope_t;
