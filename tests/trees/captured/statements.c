int variadic(const char *text, ...);
int statements(int x, int *q) {
  char text[4];
  if (x > 1 && q)
    goto end;
  else
    ;
  while (x--)
    break;
  do
    continue;
  while (0);
  for (int i = 0; i < 4; i++)
    text[i] = (char)i;
  for (;;)
    break;
  switch (x) {
  case 1:
    q = &x;
    __attribute__((fallthrough));
  case 'c':
    x += 2.0;
  default:
    variadic("%s", __func__, -1L, text);
  }
end:
  return x;
}
