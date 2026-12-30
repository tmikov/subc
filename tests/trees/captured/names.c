int x;
typedef int T;
T *pointer;
void shadows(void) {
  int x = 0;
  x = 1;
  {
    int x = 0;
    typedef long T;
    x = 2;
    T hidden = 3;
  }
}
