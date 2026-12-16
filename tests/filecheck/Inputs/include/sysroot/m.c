#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <assert.h>

struct pos {
  int32_t line;
  uint64_t offset;
};

int main(void) {
  int32_t x = INT32_MAX;
  uint64_t big = UINT64_C(1) << 40;
  int64_t neg = -INT64_C(5);
  char buf[BUFSIZ];
  size_t at = offsetof(struct pos, offset);
  assert(x > 0);
  putchar('a');
  return x == EOF ? 1 : (int)(big + (uint64_t)neg + at);
}

#define NDEBUG
#include <assert.h>

void check(int8_t y) {
  assert(y);
  static_assert(sizeof(int8_t) == 1, "int8_t");
  if (stdin == NULL)
    return;
  fprintf(stderr, "%d %u\n", y, UINT32_MAX);
}
