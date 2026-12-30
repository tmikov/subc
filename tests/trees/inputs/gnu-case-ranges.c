// Ranges of `case`. subc
// does not support them yet: no list has this file.

int g(int);
void ranges(int n, unsigned char uc) {
  switch (n) {
  case 1 ... 3:;
  case 'a' ... 'z':
    g(1);
    break;
  case -5 ... - 1:;
  }
  switch (uc) {
  case 0 ... 9:;
  case 200 ... 255:;
  }
}
