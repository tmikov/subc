// RUN: for first in STDINT STDATOMIC; do out=$(env -u SDKROOT %subc -fsyntax-only -D${first}_FIRST %s 2>&1) && test -z "$out" || { echo "$first: $out"; exit 1; }; done
// RUN: { ! env -u SDKROOT %subc -fsyntax-only -DWRONG %s 2>&1; } | %filecheck %s

// The types of subc's stdatomic.h are the atomic versions of those of the host's own <stdint.h>,
// whichever is included first. own-stdatomic-macos.check.c does the same for both macOS targets.
// clang-format off
#ifdef STDATOMIC_FIRST
#include <stdatomic.h>
#include <stdint.h>
#else
#include <stdint.h>
#include <stdatomic.h>
#endif
#include <stddef.h>

#define TYPE(name) \
  _Static_assert(_Generic((atomic_##name *)0, _Atomic(name) *: 1, default: 0), #name)
TYPE(int_least8_t);
TYPE(uint_least8_t);
TYPE(int_least16_t);
TYPE(uint_least16_t);
TYPE(int_least32_t);
TYPE(uint_least32_t);
TYPE(int_least64_t);
TYPE(uint_least64_t);
TYPE(int_fast8_t);
TYPE(uint_fast8_t);
TYPE(int_fast16_t);
TYPE(uint_fast16_t);
TYPE(int_fast32_t);
TYPE(uint_fast32_t);
TYPE(int_fast64_t);
TYPE(uint_fast64_t);
TYPE(intptr_t);
TYPE(uintptr_t);
TYPE(intmax_t);
TYPE(uintmax_t);
TYPE(size_t);
TYPE(ptrdiff_t);
TYPE(wchar_t);

#ifdef WRONG
#undef TYPE
#define TYPE(name, other) \
  _Static_assert(_Generic((atomic_##name *)0, _Atomic(other) *: 1, default: 0), #name)
TYPE(int_fast32_t, char);
// CHECK: own-stdatomic-stdint.check.c:[[@LINE-1]]:1: error: static assertion failed{{.*}}: int_fast32_t{{$}}
#endif
