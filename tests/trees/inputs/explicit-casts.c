// Casts written in the source: each kind, and those that change nothing.

_Bool b;
char c;
int i;
long l;
unsigned u;
float f;
double d;
long double ld;
int *p;
const int *cp;
void *v;
char arr[3];
int fn(int);
int (*fp)(int);
struct S {
  int a;
} s, *sp;
enum E { E1 } e;
union U {
  int i;
  double d;
  struct S s;
  char c;
} un;
typedef int T;
typedef const int CT;
typedef struct S ST;

// Arithmetic types, with typedef names and qualifiers in the type.
void casts(void) {
  (int)i;
  (T) i;
  (CT) i;
  (const int)i;
  (volatile int)i;
  (int)c;
  (char)i;
  (unsigned)i;
  (long)i;
  (int)l;
  (int)d;
  (_Bool) i;
  (_Bool) d;
  (_Bool) p;
  (_Bool) b;
  (double)i;
  (float)d;
  (double)f;
  (double)d;
  (long double)f;
  (float)1;
  (int)1.5;
  (enum E) i;
  (int)e;
  (enum E) e;
  (enum E)1;
  (int)E1;
  (_Bool)1;
  (_Bool)0.5;
  (_Bool) fn;
  (_Bool) arr;
}

// Anything to `void`.
void casts_to_void(void) {
  (void)i;
  (void)s;
  (void)0;
  (void)fn(1);
  (void)(i, 1);
  (void)p;
  (void)arr;
  (void)fn;
  (void)*v;
  (void)(void)i;
  (void)"s";
  (void)*sp;
  (void)sp->a;
}

// Pointers to each other, null pointers, pointers and integers.
void casts_of_pointers(void) {
  (void *)p;
  (int *)v;
  (char *)p;
  (const int *)p;
  (int *)cp;
  (int *)p;
  (void *)0;
  (int *)0;
  (int *)0L;
  (void *)(void *)0;
  (void *)1;
  (int *)i;
  (int *)l;
  (int)p;
  (long)p;
  (char)p;
  (unsigned long)p;
  (void *)fn;
  (void (*)(void)) fn;
  (int (*)(int)) fn;
  (int (*)(int)) v;
  (long)fn;
  (long)arr;
  (char *)arr;
  (int *)arr;
  (const char *)"s";
  (struct S *)v;
  (int *)&s;
  (int *)E1;
  (void *)(long)i;
  (int *)(void *)0;
  (void *)b;
}

// GNU: a value to a union with a member of its type; a structure to its own type.
void casts_to_unions(void) {
  (union U) i;
  (union U) d;
  (union U) s;
  (union U) c;
  (ST) s;
  (struct S) s;
}

// Casts as operands.
void casts_in_expressions(void) {
  *(char *)&i;
  ((struct S *)p)->a;
  (T)(c);
  (int)(char)i;
  (int)(c + 1);
  (char)1 + 1;
  *(int *)v = 1;
  ((void (*)(void))fn)();
  (int)sizeof(int);
  -(int)c;
  (int)-c;
}

// A function that does not return, to a type that does not say so, and to one of another function.
_Noreturn void stop(void);
void go_on(void);
void casts_of_noreturn(void) {
  (void (*)(void)) stop;
  (void (*)(void))(&stop);
  (void (*)(int)) stop;
  (void (*)(void)) go_on;
  void (*implicit)(void) = stop;
  implicit = &stop;
  implicit = go_on;
  (void *)stop;
}
