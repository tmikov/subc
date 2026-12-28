// RUN: { echo BEGIN; %subc --target=x86_64-linux-gnu -w -fsyntax-only -Xsubc-parse-bodies %s 2>&1 && echo END; } | %filecheck %s
// RUN: { echo BEGIN; %subc --target=x86_64-linux-gnu -w -fsyntax-only %s 2>&1 && echo END; } | %filecheck %s

// A program as they were written before prototypes: nothing is wrong with it, with the bodies and
// without.
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}END{{$}}

typedef unsigned char uch;
typedef unsigned short ush;
typedef unsigned long ulg;
typedef struct ct_data { ush freq; ush code; } ct_data;
struct node { struct node *next, *prev; char name[16]; int count; double weight; };
struct buf { uch *base; unsigned used, size; int (*flush)(); };
#define local static
#define max_match 258
extern int printf(const char *, ...);
extern char *malloc();
extern int errflag;
local int longest(), compare();
local void insert();
char *copy();
double average();
ulg crc();

char *copy(to, from, n) register char *to; register const char *from; unsigned n;
{
  char *start = to;
  while (n-- && (*to++ = *from++) != 0) ;
  return start;
}

int length(s) const char *s; { register const char *p = s; while (*p) p++; return p - s; }

local int compare(a, b)
  char *a, *b;
{
  for (; *a == *b; a++, b++)
    if (!*a) return 0;
  return (uch)*a - (uch)*b;
}

ulg crc(c, buf, len) ulg c; uch *buf; unsigned len;
{
  register int k;
  while (len--) {
    c ^= *buf++;
    for (k = 0; k < 8; k++) c = c & 1 ? (c >> 1) ^ 0xedb88320UL : c >> 1;
  }
  return c;
}

local int longest(window, start, best, tree)
  uch *window; ush start; short best; struct ct_data *tree;
{
  register uch *scan = window + start, *match = window;
  register int len = best;
  uch end = scan[best];
  do {
    if (match[best] != end || *match != *scan) continue;
    while (scan[len] == match[len] && len < max_match) ++len;
    tree[len & 255].freq++;
  } while (++match < scan);
  return len;
}

local void insert(list, n) struct node **list, *n;
{ n->next = *list; n->prev = 0; if (*list) (*list)->prev = n; *list = n; }

struct node *find(list, name) struct node *list; char name[];
{ for (; list; list = list->next) if (compare(list->name, name) == 0) return list; return 0; }

double average(v, n) float v[]; int n;
{ double sum = 0; int i; for (i = 0; i < n; i++) sum += v[i]; return n ? sum / n : 0; }

float scale(x, f) float x, f; { return x * f; }

void sort(v, n, size, cmp) char *v; int n; unsigned size; int (*cmp)();
{
  int gap, i, j; unsigned k; char t;
  for (gap = n / 2; gap > 0; gap /= 2)
    for (i = gap; i < n; i++)
      for (j = i - gap; j >= 0; j -= gap) {
        char *a = v + j * size, *b = v + (j + gap) * size;
        if ((*cmp)(a, b) <= 0) break;
        for (k = 0; k < size; k++) { t = a[k]; a[k] = b[k]; b[k] = t; }
      }
}

int apply(f, x) int (*f)(), x; { return (*f)(x) + f(x, 1); }
int twice(x) int x; { return 2 * x; }
int (*choose(which))() int which; { return which ? twice : length; }
char *(*table(n))[4] int n; { static char *t[2][4]; return &t[n]; }

int put(b, c) struct buf *b; char c;
{ if (b->used == b->size && (*b->flush)(b)) return -1; return b->base[b->used++] = c; }

int state(c, s) register int c; register int s;
{
  switch (s) {
  case 0: if (c == '/') return 1; break;
  case 1: return c == '*' ? 2 : 0;
  case 2: if (c == '*') return 3; return 2;
  case 3: return c == '/' ? 0 : c == '*' ? 3 : 2;
  default: errflag = 1; goto bad;
  }
  return 0;
bad:
  return -1;
}

ct_data make(freq, code) ush freq, code; { ct_data d; d.freq = freq; d.code = code; return d; }
int sum(d) ct_data d; { return d.freq + d.code; }
int trace(m, rows) int m[][3], rows; { int i, s = 0; for (i = 0; i < rows; i++) s += m[i][i]; return s; }
void swap(a, b) int *a, *b; { int t; t = *a; *a = *b; *b = t; }
unsigned bits(v) unsigned v; { return v ? (v & 1) + bits(v >> 1) : 0; }
int upper(c) char c; { return c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c; }
int isodd(n) unsigned n; { extern int iseven(); return n == 0 ? 0 : iseven(n - 1); }
int iseven(n) unsigned n; { return n == 0 ? 1 : isodd(n - 1); }
long gcd(a, b) long a, b; { return b == 0 ? a : gcd(b, a % b); }
void clear(p, n) char *p; int n; { while (n > 0) p[--n] = 0; }
char *save(s) char *s; { char *p = malloc((unsigned)length(s) + 1); return p ? copy(p, s, length(s) + 1) : p; }
void usage() { printf("usage: old [-v] file ...\n"); }

int main(argc, argv, envp) int argc; char **argv, *envp[];
{
  struct node *list = 0, one;
  static float v[] = { 1, 2, 3 };
  int m[3][3], i;
  ct_data d;
  if (argc < 2) { usage(); return 1; }
  while (--argc > 0) {
    copy(one.name, *++argv, (unsigned)sizeof one.name);
    insert(&list, &one);
  }
  for (i = 0; i < 9; i++) m[i / 3][i % 3] = i;
  d = make(3, 4);
  sort((char *)v, 3, (unsigned)sizeof *v, compare);
  printf("%d %d %f %f\n", trace(m, 3), sum(d), average(v, 3), scale(1.5, 2.0));
  printf("%d %ld\n", (*choose(1))(4) + apply(twice, 3), gcd(12L, 18L));
  return find(list, envp[0]) != 0;
}
