// RUN: test -z "$(%subc --target=x86_64-linux-gnu -w -fsyntax-only -ferror-limit=0 -DNOT_COMPUTED %s 2>&1 | grep -e failed -e warning)"
// RUN: test -z "$(%subc --target=aarch64-linux-gnu -w -fsyntax-only -ferror-limit=0 -DNOT_COMPUTED %s 2>&1 | grep failed)"
// RUN: test -z "$(%subc --target=arm64-apple-macos -w -fsyntax-only -ferror-limit=0 -DNOT_COMPUTED %s 2>&1 | grep failed)"
// RUN: test -z "$(%subc --target=x86_64-apple-macos -w -fsyntax-only -ferror-limit=0 -DNOT_COMPUTED %s 2>&1 | grep failed)"
// RUN: test -z "$(%subc --target=x86_64-linux-gnu -w -fsyntax-only %s 2>&1)"
// RUN: test -z "$(%subc --target=aarch64-linux-gnu -w -fsyntax-only %s 2>&1)"
// RUN: test -z "$(%subc --target=x86_64-linux-gnu -fsyntax-only -DWARNED %s 2>&1 | grep -e error -e 'shift count' -e 'array index 7')"
// The size of an object whose address subc does not compute, as Clang 18 does: with a builtin
// function that it does not fold, or a `long double` this host has no format for. There is none
// then, not the one of an unknown object. Every assertion holds in Clang, on the four targets.

typedef __SIZE_TYPE__ size_t;
struct R {
  int a;
};
int arr[4], g(void);
char buf[8];
const char text[] = "abcdef";
void *malloc(size_t);
void *memcpy(void *, const void *, size_t);
char *strchr(const char *, int);
size_t strlen(const char *);
void *mine(size_t) __attribute__((alloc_size(1)));

#define B(x, t) __builtin_object_size(x, t)
#define N(x, t, v) _Static_assert(B(x, t) == (v), "")
#define NONE ((size_t)-1)

#ifdef NOT_COMPUTED
void notComputed(void) {
  const struct R l = {__builtin_ctzs(4)};
  const int w = __builtin_ctzs(4);
  N((g(), arr + __builtin_ctzs(2)), 0, 12);
  N((g(), arr + __builtin_ctzs(2)), 2, 12);
  N((g(), &arr[__builtin_clzs(1) - 14]), 0, 12);
  N((g(), arr + __builtin_rotateleft8(1, 1)), 0, 8);
  N((g(), arr + strlen("ab")), 0, 8);
  N((g(), arr + __builtin_strlen("ab" + 1)), 0, 12);
  N((g(), arr + __builtin_strlen(text + 4)), 0, 8);
  N((g(), arr + (int){__builtin_ctzs(2)}), 0, 12);
  N((g(), arr + ((struct R){__builtin_ctzs(2)}).a), 0, 12);
  N((g(), arr + w), 0, 8);
  N((g(), arr + l.a), 0, 8);
  N((g(), arr + (__builtin_ctzs(2) ? 1 : 2)), 0, 12);
  N((g(), arr + (g(), __builtin_ctzs(2))), 0, 12);
  N((g(), arr + (__builtin_ctzs(2) || g())), 0, 12);
  N((g(), 1 ? arr + __builtin_ctzs(2) : arr), 0, 12);
  N((g(), arr + __builtin_popcount(__builtin_ctzs(2))), 0, 12);
  N((g(), arr + B((g(), arr + __builtin_ctzs(2)), 0) / 12), 0, 12);
  N(strchr(text, 'c'), 0, 5);
  N(__builtin_strchr("abc", 'c'), 1, 2);
  N(__builtin_launder(arr), 0, 16);
  N(__builtin_memcpy(arr, "ab", 0), 0, 16);
  N(malloc(4), 0, 4);
  N(mine(4), 0, 4);
  N((g(), arr + (1.0L / 3 > 0)), 0, 12);
  N((g(), &arr[(int)1.0L]), 0, 12);
}
#elif defined(WARNED)
// Of a wrong size these would warn.
int warned(int n) {
  const int w = __builtin_ctzs(2);
  n = n << (B((g(), &arr[__builtin_ctzs(2)]), 0) & 63);
  n = arr[B((g(), &arr[__builtin_ctzs(2)]), 0) & 7];
  n = arr[B((g(), &arr[1 + __builtin_ctzs(2) + 0 + 0 + 0 + 0]), 0) & 7];
  n = arr[B(&arr[__builtin_ctzs(2) + (g(), 1)], 0) & 7];
  n = arr[B((g(), &arr[w]), 0) & 7];
  return arr[B((g(), &arr[(int){w}]), 0) & 7];
}
#else
// What is not known in Clang either.
void unknown(int n, char *q) {
  N((g(), arr + g()), 0, NONE);
  N((g(), arr + g()), 2, 0);
  N(strchr(q, 'c'), 0, NONE);
  N(strchr(buf, 'c'), 0, NONE);
  N(strchr(buf + 1, 'c'), 0, NONE);
  N(__builtin_strchr(text, n), 0, NONE);
  N(__builtin_memcpy(arr, q, 4), 0, NONE);
  N(memcpy(arr, q, 4), 0, NONE);
  N((__builtin_ctzs(2), q++), 0, NONE);
  N((malloc(4), q++), 0, NONE);
  N(1 ? q++ : (char *)arr + __builtin_ctzs(2), 0, NONE);
  N(q++ + __builtin_ctzs(2), 0, NONE);
  N((g(), arr + (n ? 1 : __builtin_ctzs(2))), 0, NONE);
  N((g(), arr + __builtin_ctzs(g())), 0, NONE);
  N((g(), arr + __builtin_ctzs(2) / 0), 0, NONE);
  N((g(), arr + (int){g()}), 0, NONE);
  N((g(), "abc"), 0, NONE);
  N(__builtin_memcpy(arr, q, 0), 0, NONE);
}
#endif
