// Compound literals in every place, and what is initialized in them.

struct P {
  int x, y;
};
union U {
  int i;
  double d;
};
int i;
struct P *gp = &(struct P){1, 2};
int *ga = (int[]){1, 2, 3};
int gi = (int){1};
struct P gs = (struct P){1};
int holes[4] = (int[4]){[1] = 2};
int range[4] = (int[4]){[0 ... 2] = 3, 4};
int few[5] = (int[5]){1};
struct P ranges[5] = (struct P[5]){[0 ... 2] = {1}, {2, 3}};
struct P literals[4] = (struct P[4]){[0 ... 2] = (struct P){1, 2}, {3}};
int (*rows)[2] = (int[4][2]){[0 ... 1] = {1}, [3] = {2}};
void take(struct P);
void takep(const struct P *);
void takea(int *);

// Of each type, as operands of each operator that takes an lvalue, as arguments and initializers.
void uses(int n) {
  (int){1};
  (int){i};
  (int){1.5};
  (struct P){1, 2};
  (struct P){.y = i};
  (struct P){1}.x;
  (&(struct P){1, 2})->y;
  (int[]){1, 2, 3};
  (int[]){1, 2}[1];
  (int[5]){1};
  (char[]){"abc"};
  (char[10]){"abc"};
  (const char *){"abc"};
  (union U){.d = 1};
  (const struct P){1, 2};
  (int *){0};
  (struct P[]){{1}, {2, 3}};
  (int[][2]){1, 2, 3};
  (struct { int a; }){1};
  (struct P){};
  &(int){1};
  (int){1} = 2;
  (int) {
    1
  }
  ++;
  sizeof(int[]){1, 2};
  sizeof((int[]){1, 2});
  _Alignof(int);
  struct P a = (struct P){1, 2};
  struct P *b = &(struct P){1, 2};
  int *c = (int[]){1, 2};
  struct P d = {(int){1}, 2};
  take((struct P){1, 2});
  takep(&(struct P){1, 2});
  takea((int[]){1, 2});
  int f[] = (int[]){1, 2, 3};
  ((struct P){1, 2});
  (int){(int){1}};
  for (int *q = (int[2]){1}; q; q = 0)
    ;
  if ((int){1})
    ;
  (int){(n, 1)};
}

// As the result of a function.
struct P returned(void) {
  return (struct P){1, 2};
}
