// The statements of C11 6.8, each kind in each place where a statement may be.

int c, d, *p;
long l;
int g(int);

// A body without a statement, and one with the empty one.
void nothing(void) {}
void null(void) {
  ;
}

// Expression statements: values that are read and those that are not.
void expressions(void) {
  c;
  c + 1;
  g(c);
  c = d;
  (void)c;
  1;
  "s";
  nothing;
  p;
  g;
}

// Blocks in blocks.
void blocks(void) {
  {}
  { ; }
  {
    { int x; }
  }
}

// `if`: which `else` belongs to which, and conditions of each type.
void ifs(void) {
  if (c)
    ;
  if (c)
    g(1);
  else
    g(2);
  if (c) {
  } else {
  }
  if (c)
    if (d)
      g(1);
    else
      g(2);
  if (c)
    g(1);
  else if (d)
    g(2);
  else if (p)
    g(3);
  else
    ;
  if (p)
    ;
  if (1.5)
    ;
  if (l)
    ;
  if (c == d)
    ;
  if ((c = d))
    ;
  if (c && !p)
    ;
  if (nothing)
    ;
  if (*p)
    ;
}

// The loops, with each part of `for` left out, and the jumps out of them.
void loops(void) {
  while (c)
    ;
  while (p)
    g(1);
  while (c) {
    if (d)
      break;
    if (l)
      continue;
  }
  do
    ;
  while (c);
  do
    g(1);
  while (p);
  do {
    break;
    continue;
  } while (0);
  for (;;)
    break;
  for (c = 0; c < 10; c++)
    g(c);
  for (c = 0;;)
    break;
  for (; c;)
    continue;
  for (;; c++)
    break;
  for (int i = 0; i < 3; i++)
    ;
  for (int i = 0, j = 1; i < j; i++, j--) {
    int i = 2;
    g(i);
  }
  for (int *q = p; q; q = 0)
    ;
  for (; p;)
    ;
  for (nothing();; nothing())
    break;
  for (register int i = 0; i;)
    ;
}
enum E { A, B, C = 10 };

// `switch`: labels anywhere in its body, several on one statement, constants converted to the
// promoted type of the condition, a `switch` in another and in a loop.
void switches(signed char sc, unsigned u, long long ll, enum E e, _Bool b) {
  switch (c) {}
  switch (c)
    ;
  switch (c)
  case 1:;
    switch (c) {
    case 1:
      g(1);
      break;
    case 2:
    case 3:
      g(2);
    default:
      g(3);
    }
  switch (c) {
  default:;
  case 1 + 2 * 3:;
  case -1:;
  case 'a':;
  case A:;
  case (C):;
  case (char)300:;
  }
  switch (sc) {
  case 1:;
  case 2L:;
  case 127:;
  }
  switch (u) {
  case 1:;
  case -1:;
  case 0xfffffff0u:
    break;
  }
  switch (ll) {
  case 1:;
  case 0x7fffffffffffffff:;
  case sizeof(int):;
  }
  switch (e) {
  case A:;
  case B:;
  case C:;
  }
  switch (b) {
  case 0:;
  case 1:;
  }
  switch (c) {
    int x;
  case 1:
    x = 1;
    g(x);
    { case 2:; }
    while (c) {
    case 3:;
    }
    if (d)
    case 4:;
      else default :;
  }
  switch (c) {
  case 1:
    switch (d) {
    case 1:
      break;
    default:
      break;
    }
    break;
  case 2:;
  }
  while (c)
    switch (d) {
    case 1:
      continue;
    case 2:
      break;
    }
  switch (sizeof(int)) { case 1:; }
}

// Labels: before each other, before and after their `goto`, in a block, under `if` and `case`.
void labels(void) {
a:
  g(1);
b:
c1:;
  goto a;
  goto b;
  goto after;
  {
  inner:
    g(2);
    goto inner;
  }
  if (c)
  in_if:
    g(3);
  switch (c) {
  case 1:
  in_case:
    g(1);
  in_case2:
  case 2:;
  }
  goto c1;
  goto in_if;
  goto in_case;
  goto in_case2;
after:;
}
void unused_label(void) {
unused:;
}

// `return`, with the conversion to the type of the function.
void returns_nothing(void) {
  return;
}
void returns_void_expression(void) {
  return nothing();
}
int returns_int(void) {
  return 1;
}
int returns_converted(void) {
  return 1.5;
}
char returns_char(void) {
  return c;
}
int *returns_null(void) {
  return 0;
}
const int *returns_qualified(void) {
  return p;
}
_Bool returns_bool(void) {
  return p;
}
struct S {
  int a;
} s;
struct S returns_struct(void) {
  return s;
}
int (*returns_function(void))(int) {
  return g;
}
const int returns_const(void) {
  return c;
}
int returns_paren(void) {
  return (c);
}

// Functions that end without `return`.
int falls_off(void) {}
int main() {}
