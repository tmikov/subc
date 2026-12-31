// Vectors: types with the attribute `vector_size`, and the operators on them. subc
// does not support them yet: no list has this file.

int i;
typedef int V4 __attribute__((vector_size(16)));
typedef float VF __attribute__((vector_size(16)));
V4 v, w;
VF vf;
void vectors(void) {
  v + w;
  v * 2;
  v[1];
  v[1] = 2;
  v = (V4){1, 2};
  v == w;
  -v;
  ~v;
  (VF) v;
  v << 1;
  __builtin_convertvector(v, VF);
  __builtin_shufflevector(v, w, 0, 1, 4, 5);
  i ? v : w;
  V4 a = {1, 2, 3, 4};
  v += w;
  vf < vf;
}
