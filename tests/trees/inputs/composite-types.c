// The types that two declarations of one thing make together, and those of two operands: the bound
// that one of them has, the parameters that one of them has, whichever comes first.

typedef int Three[3];
typedef int Open[];
struct S {
  int a;
};
typedef struct S First;
typedef struct S Second;

// Objects: each later use has the bound, which the last declaration may not have.
int bound_first[3];
extern int bound_first[];
extern int bound_later[];
extern int bound_later[4];
extern int bound_later[];
extern Open bound_by_name;
extern Three bound_by_name;
extern int (*to_array)[];
extern int (*to_array)[5];
extern int (*to_array)[];
extern int (*pointer)(int (*)[], int (*)[2]);
extern int (*pointer)(int (*)[3], int (*)[]);
extern int rows[][2];
extern int rows[3][2];
void objects(void) {
  bound_first;
  sizeof bound_first;
  &bound_first;
  sizeof bound_later;
  &bound_later;
  &bound_by_name;
  sizeof bound_by_name;
  pointer;
  &pointer;
  *to_array;
  sizeof *to_array;
  &rows;
  sizeof rows;
}

// Functions: with and without a prototype, pointers in the result and in the parameters.
int (*returns_array(int))[];
int (*returns_array(int))[4];
int (*returns_array(int))[];
int takes_function(int (*)());
int takes_function(int (*)(int));
int takes_function(int (*)());
int takes_arrays(int (*)[], int (*)[2]);
int takes_arrays(int (*)[3], int (*)[]);
int (*from_both(int (*)[3]))[];
int (*from_both(int (*)[]))[2];
int unknown();
int unknown(long, char *);
int unknown();
int qualified_parameter(const int);
int qualified_parameter(int);
int names(First);
int names(Second);
void functions(int (*pf)(int), int (*pa)[3], First x) {
  returns_array(1);
  sizeof *returns_array(1);
  takes_function(pf);
  takes_function;
  takes_arrays(pa, 0);
  &takes_arrays;
  from_both(pa);
  sizeof *from_both(pa);
  unknown(1, 0);
  unknown;
  qualified_parameter(1);
  qualified_parameter;
  names(x);
}

// Declarations in blocks, of what the file scope has and of what it has not.
void blocks(void) {
  extern int bound_first[];
  sizeof bound_first;
  extern int in_block[];
  {
    extern int in_block[7];
    sizeof in_block;
  }
  &in_block;
  int unknown();
  unknown(1, 0);
  int (*returns_array(int))[];
  sizeof *returns_array(1);
}

// The declaration of a closed block, and one that is hidden, tell nothing about the bound here.
void closed(void) {
  extern int in_closed[3];
  in_closed;
}
void hidden(void) {
  extern int in_closed[];
  in_closed;
  extern int in_hidden[5];
  {
    int in_hidden;
    {
      extern int in_hidden[];
      in_hidden;
      &in_hidden;
    }
  }
}

// `?:` and comparisons of pointers to arrays and to functions, and of two names of one type.
void operands(int n, int (*pa)[3], int (*po)[], const int (*pc)[3], int (*old)(), int (*proto)(int)) {
  n ? pa : po;
  n ? po : pa;
  sizeof *(n ? po : pa);
  n ? pc : pa;
  n ? po : pc;
  n ? old : proto;
  n ? proto : old;
  (n ? old : proto)(1);
  n ? &old : &old;
  pa == po;
  po == pa;
  old == proto;
  pa = po;
  po = pa;
  old = proto;
  proto = old;
}
void names_of_one(int n, First x1, Second x2, struct S x3, Three *t, int (*a)[3]) {
  n ? x1 : x2;
  n ? x2 : x1;
  n ? x1 : x1;
  n ? x1 : x3;
  (n ? x1 : x2).a;
  n ? &x1 : &x2;
  n ? &x3 : &x2;
  n ? t : a;
  n ? a : t;
  x1 = x2;
  x1 = x3;
}

// Integers with typedef names: the common type of two of one type.
typedef int Int;
typedef Int Other;
typedef unsigned long Size;
typedef char Char;
void integers(Int i, Other o, int n, Size z, unsigned long ul, Char c, char d) {
  i + o;
  o + i;
  i + n;
  n + i;
  z + 1;
  1 + z;
  z + ul;
  ul + z;
  c + d;
  -i;
  +c;
  ~z;
  i << z;
  n ? i : o;
  n ? i : n;
  n ? z : ul;
  n ? c : d;
  i++;
  i += c;
  i = o;
  c += z;
}
void pointers_to_names(int n, Int *pi, Other *po, int *p, const Int *ci) {
  n ? pi : po;
  n ? p : pi;
  n ? pi : p;
  n ? ci : p;
  n ? p : ci;
  pi - po;
  *pi;
  *ci + 1;
  pi + 1;
  pi == p;
}
