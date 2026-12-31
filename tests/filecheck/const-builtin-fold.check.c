// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=aarch64-linux-gnu; o --target=arm64-apple-macos; o --target=x86_64-apple-macos; o --target=x86_64-linux-gnu -pedantic; echo END; } | %filecheck %s

// The builtins Clang's evaluator folds from the values of their arguments: integer constant
// expressions when their value is an integer, the classifications of the value as written
// (before its promotion), only the first argument of `__builtin_expect` and the selected one of
// `__builtin_fpclassify` evaluated, strings compared through the evaluator with Clang's notes;
// a clz or ctz of 0 is not a constant, nor are `__builtin_signbit` and the comparisons.
// clang-format off
int g; double dg; float fg; char gc[4]; const char cc[3] = "ab";
static const char cs[] = "abc"; static const int ci[2] = {1, 2};
static const struct { char n[4]; int k; } st = {"ab", 3};
_Static_assert(__builtin_clz(1) == 31, "");
_Static_assert(__builtin_clzl(1) == 63, "");
_Static_assert(__builtin_clzll(1ULL << 32) == 31, "");
_Static_assert(__builtin_ctz(8) == 3, "");
_Static_assert(__builtin_ctzl(1UL << 40) == 40, "");
_Static_assert(__builtin_ctzll(1ULL << 63) == 63, "");
_Static_assert(__builtin_popcount(-1) == 32, "");
_Static_assert(__builtin_popcountl(~0UL) == 64, "");
_Static_assert(__builtin_popcount((signed char)-1) == 32, "");
_Static_assert(__builtin_parity(7) == 1 && __builtin_parityll(3) == 0, "");
_Static_assert(__builtin_ffs(0) == 0, "");
_Static_assert(__builtin_ffs(8) == 4, "");
_Static_assert(__builtin_ffsl(-1L << 40) == 41, "");
_Static_assert(__builtin_clrsb(0) == 31, "");
_Static_assert(__builtin_clrsb(-1) == 31, "");
_Static_assert(__builtin_clrsb(1) == 30, "");
_Static_assert(__builtin_clrsbll(0) == 63, "");
_Static_assert(__builtin_bswap16(0x1234) == 0x3412, "");
_Static_assert(__builtin_bswap32(0x12345678) == 0x78563412, "");
_Static_assert(__builtin_bswap64(0x0102030405060708ULL) == 0x0807060504030201ULL, "");
_Static_assert(__builtin_expect(5, g) == 5, "");
_Static_assert(__builtin_expect_with_probability(3, 1, 0.5) == 3, "");
_Static_assert(__builtin_constant_p(__builtin_bswap32(1)), "");
_Static_assert(!__builtin_constant_p(__builtin_clz(0)), "");
_Static_assert(__builtin_isnan(__builtin_nan("")), "");
_Static_assert(!__builtin_isnan(1.0), "");
_Static_assert(__builtin_isinf(-__builtin_inff()), "");
_Static_assert(__builtin_isfinite(0.0), "");
_Static_assert(!__builtin_isfinite(__builtin_inf()), "");
_Static_assert(!__builtin_isnormal(1e-40f), "");
_Static_assert(__builtin_isnormal(1e-40), "");
_Static_assert(__builtin_isinf_sign(-__builtin_inf()) == -1 && __builtin_isinf_sign(1.0) == 0, "");
_Static_assert(__builtin_fpclassify(0, 1, 2, 3, 4, 1e-40f) == 3, "");
_Static_assert(__builtin_fpclassify(0, 1, 2, 3, 4, -0.0) == 4, "");
_Static_assert(__builtin_fpclassify(g, g, 12, 1 / 0, g, 1.0) == 12, "");
_Static_assert(__builtin_fabs(-2.0) == 2, "");
_Static_assert(__builtin_copysign(1.0, -0.0) == -1, "");
_Static_assert(__builtin_copysignf(3.0f, -1) == -3, "");
_Static_assert(__builtin_fmax(1, 2) == 2, "");
_Static_assert(__builtin_fmin(1, 2) == 1, "");
_Static_assert(__builtin_fmax(__builtin_nan(""), 1) == 1, "");
_Static_assert(__builtin_copysign(1, __builtin_fmax(-0.0, 0.0)) == 1, "");
_Static_assert(__builtin_copysign(1, __builtin_fmin(0.0, -0.0)) == -1, "");
_Static_assert(__builtin_strcmp("abc", "abd") == -1, "");
_Static_assert(__builtin_strcmp("\xff", "a") == 1, "");
_Static_assert(__builtin_strcmp("a\0b", "a\0c") == 0, "");
_Static_assert(__builtin_strcmp(cs, "abc") == 0, "");
_Static_assert(__builtin_strcmp("abc" + 1, "bc") == 0, "");
_Static_assert(__builtin_strcmp(st.n, "abc") == -1, "");
_Static_assert(__builtin_strcmp((const char[]){"ab"}, "ab") == 0, "");
_Static_assert(__builtin_strcmp(u8"ab", "ab") == 0, "");
_Static_assert(__builtin_strncmp("abc", "abd", 2) == 0, "");
_Static_assert(__builtin_strncmp("ab", "abc", 100) == -1, "");
_Static_assert(__builtin_strncmp(0, 0, 0) == 0, "");
_Static_assert(__builtin_memcmp("a\0b", "a\0c", 3) == -1, "");
_Static_assert(__builtin_memcmp((const unsigned char[]){1, 2}, 
               (const signed char[]){1, 3}, 2) == -1, "");
_Static_assert(__builtin_clz(0) == 0, "");
_Static_assert(__builtin_signbit(1.0) == 0, "");
_Static_assert(__builtin_isless(1.0, 2.0) == 1, "");
_Static_assert(__builtin_isnan(dg) == 0, "");
_Static_assert(__builtin_fpclassify(0, 1, g, 3, 4, 1.0) == 2, "");
_Static_assert(__builtin_fpclassify(1 / 0, 1, g, 3, 4, 1.0) == 2, "");
_Static_assert(__builtin_expect(g, 1 / 0) == 1, "");
_Static_assert(__builtin_memcmp("ab", "ab", 4) == 0, "");
_Static_assert(__builtin_memcmp(ci, ci, 4) == 0, "");
_Static_assert(__builtin_memcmp(&st, &st, 2) == 0, "");
_Static_assert(__builtin_strcmp((const char *)0, "a") == 0, "");
_Static_assert(__builtin_strcmp(gc, "a") == 0, "");
_Static_assert(__builtin_strcmp(cc + 3, "b") == 0, "");
_Static_assert(__builtin_strcmp("ab" + 4, "b") == 0, "");
_Static_assert(__builtin_strncmp("ab", "ab", g) == 0, "");
_Static_assert(__builtin_strcmp((const char *)ci, "ab") == 0, "");
_Static_assert(__builtin_strcmp((char[]){"ab"}, "ab") == 0, "");
_Static_assert(__builtin_strcmp(L"a", "a") == 0, "");
int a1[__builtin_strcmp("a", "b") + 2];
int a2[(int)__builtin_fabs(-2.0)];
static int s1 = __builtin_ctz(0);
static double s2 = __builtin_fmin(1.0, dg);
static double s3 = __builtin_copysign(1.0, -0.0);
_Static_assert(__builtin_eh_return_data_regno(0) == 0, "");
_Static_assert(__builtin_eh_return_data_regno(1) == 1, "");
_Static_assert(__builtin_eh_return_data_regno(2) == -1, "");
_Static_assert(__builtin_eh_return_data_regno(-1) == -1, "");
static int s4 = __builtin_eh_return_data_regno(0);

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:59:39: warning: adding 'int' to a string does not append to the string
// CHECK-NEXT: {{.*}}.c:59:39: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:69:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:70:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:71:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:72:32: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:73:43: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:74:47: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:75:33: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:76:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:77:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:77:16: note: constant evaluation of '__builtin_memcmp' between arrays of types 'const int' and 'const int' is not supported; only arrays of narrow character types can be compared
// CHECK-NEXT: {{.*}}.c:78:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:78:16: note: constant evaluation of '__builtin_memcmp' between arrays of types 'const struct (unnamed struct at {{.*}}.c:11:14)' and 'const struct (unnamed struct at {{.*}}.c:11:14)' is not supported; only arrays of narrow character types can be compared
// CHECK-NEXT: {{.*}}.c:79:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:79:16: note: read of dereferenced null pointer is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:80:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:81:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:82:38: warning: adding 'int' to a string does not append to the string
// CHECK-NEXT: {{.*}}.c:82:38: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:82:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:82:38: note: cannot refer to element 4 of array of 3 elements in a constant expression
// CHECK-NEXT: {{.*}}.c:83:46: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:84:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:84:33: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:85:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:85:16: note: subexpression not valid in a constant expression
// CHECK-NEXT: {{.*}}.c:85:33: note: declared here
// CHECK-NEXT: {{.*}}.c:86:33: warning: incompatible pointer types passing 'int[2]' to parameter of type 'const char *'
// CHECK-NEXT: {{.*}}.c:86:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:86:33: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:88:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:89:17: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:90:20: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{^}}== --target=aarch64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:59:39: warning: adding 'int' to a string does not append to the string
// CHECK-NEXT: {{.*}}.c:59:39: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:69:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:70:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:71:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:72:32: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:73:43: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:74:47: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:75:33: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:76:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:77:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:77:16: note: constant evaluation of '__builtin_memcmp' between arrays of types 'const int' and 'const int' is not supported; only arrays of narrow character types can be compared
// CHECK-NEXT: {{.*}}.c:78:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:78:16: note: constant evaluation of '__builtin_memcmp' between arrays of types 'const struct (unnamed struct at {{.*}}.c:11:14)' and 'const struct (unnamed struct at {{.*}}.c:11:14)' is not supported; only arrays of narrow character types can be compared
// CHECK-NEXT: {{.*}}.c:79:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:79:16: note: read of dereferenced null pointer is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:80:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:81:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:82:38: warning: adding 'int' to a string does not append to the string
// CHECK-NEXT: {{.*}}.c:82:38: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:82:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:82:38: note: cannot refer to element 4 of array of 3 elements in a constant expression
// CHECK-NEXT: {{.*}}.c:83:46: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:84:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:84:33: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:85:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:85:16: note: subexpression not valid in a constant expression
// CHECK-NEXT: {{.*}}.c:85:33: note: declared here
// CHECK-NEXT: {{.*}}.c:86:33: warning: incompatible pointer types passing 'unsigned int[2]' to parameter of type 'const char *'
// CHECK-NEXT: {{.*}}.c:86:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:86:33: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:88:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:89:17: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:90:20: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:59:39: warning: adding 'int' to a string does not append to the string
// CHECK-NEXT: {{.*}}.c:59:39: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:69:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:70:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:71:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:72:32: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:73:43: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:74:47: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:75:33: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:76:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:77:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:77:16: note: constant evaluation of '__builtin_memcmp' between arrays of types 'const int' and 'const int' is not supported; only arrays of narrow character types can be compared
// CHECK-NEXT: {{.*}}.c:78:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:78:16: note: constant evaluation of '__builtin_memcmp' between arrays of types 'const struct (unnamed struct at {{.*}}.c:11:14)' and 'const struct (unnamed struct at {{.*}}.c:11:14)' is not supported; only arrays of narrow character types can be compared
// CHECK-NEXT: {{.*}}.c:79:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:79:16: note: read of dereferenced null pointer is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:80:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:81:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:82:38: warning: adding 'int' to a string does not append to the string
// CHECK-NEXT: {{.*}}.c:82:38: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:82:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:82:38: note: cannot refer to element 4 of array of 3 elements in a constant expression
// CHECK-NEXT: {{.*}}.c:83:46: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:84:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:84:33: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:85:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:85:16: note: subexpression not valid in a constant expression
// CHECK-NEXT: {{.*}}.c:85:33: note: declared here
// CHECK-NEXT: {{.*}}.c:86:33: warning: incompatible pointer types passing 'int[2]' to parameter of type 'const char *'
// CHECK-NEXT: {{.*}}.c:86:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:86:33: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:88:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:89:17: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:90:20: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{^}}== --target=x86_64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:59:39: warning: adding 'int' to a string does not append to the string
// CHECK-NEXT: {{.*}}.c:59:39: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:69:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:70:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:71:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:72:32: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:73:43: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:74:47: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:75:33: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:76:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:77:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:77:16: note: constant evaluation of '__builtin_memcmp' between arrays of types 'const int' and 'const int' is not supported; only arrays of narrow character types can be compared
// CHECK-NEXT: {{.*}}.c:78:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:78:16: note: constant evaluation of '__builtin_memcmp' between arrays of types 'const struct (unnamed struct at {{.*}}.c:11:14)' and 'const struct (unnamed struct at {{.*}}.c:11:14)' is not supported; only arrays of narrow character types can be compared
// CHECK-NEXT: {{.*}}.c:79:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:79:16: note: read of dereferenced null pointer is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:80:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:81:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:82:38: warning: adding 'int' to a string does not append to the string
// CHECK-NEXT: {{.*}}.c:82:38: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:82:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:82:38: note: cannot refer to element 4 of array of 3 elements in a constant expression
// CHECK-NEXT: {{.*}}.c:83:46: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:84:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:84:33: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:85:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:85:16: note: subexpression not valid in a constant expression
// CHECK-NEXT: {{.*}}.c:85:33: note: declared here
// CHECK-NEXT: {{.*}}.c:86:33: warning: incompatible pointer types passing 'int[2]' to parameter of type 'const char *'
// CHECK-NEXT: {{.*}}.c:86:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:86:33: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:88:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:89:17: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:90:20: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:47:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:48:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:49:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:50:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:51:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:52:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:53:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:54:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:59:39: warning: adding 'int' to a string does not append to the string
// CHECK-NEXT: {{.*}}.c:59:39: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:69:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:70:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:71:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:72:32: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:73:43: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:74:47: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:75:33: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:76:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:77:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:77:16: note: constant evaluation of '__builtin_memcmp' between arrays of types 'const int' and 'const int' is not supported; only arrays of narrow character types can be compared
// CHECK-NEXT: {{.*}}.c:78:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:78:16: note: constant evaluation of '__builtin_memcmp' between arrays of types 'const struct (unnamed struct at {{.*}}.c:11:14)' and 'const struct (unnamed struct at {{.*}}.c:11:14)' is not supported; only arrays of narrow character types can be compared
// CHECK-NEXT: {{.*}}.c:79:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:79:16: note: read of dereferenced null pointer is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:80:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:81:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:82:38: warning: adding 'int' to a string does not append to the string
// CHECK-NEXT: {{.*}}.c:82:38: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:82:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:82:38: note: cannot refer to element 4 of array of 3 elements in a constant expression
// CHECK-NEXT: {{.*}}.c:83:46: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:84:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:84:33: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:85:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:85:16: note: subexpression not valid in a constant expression
// CHECK-NEXT: {{.*}}.c:85:33: note: declared here
// CHECK-NEXT: {{.*}}.c:86:33: warning: incompatible pointer types passing 'int[2]' to parameter of type 'const char *'
// CHECK-NEXT: {{.*}}.c:86:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:86:33: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:88:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:89:17: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:90:20: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{^}}END{{$}}
