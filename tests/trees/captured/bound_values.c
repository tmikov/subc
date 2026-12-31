// An array in each function, whose bound is no constant expression. A test puts numbers there into
// Clang's output, and has for each whether what subc's dump tells of the names in it confirms them.
const int outer = 3;
static const int hidden = 9;
extern const int later;
enum { LESS = -2 };
enum { WIDE = 4294967295u };

// The initializer is the value.
void int_object(void) { const int k = 3; int a[k * 2]; }
void unsigned_object(void) { const unsigned u = 3u; int a[u + 1]; }
void static_object(void) { static const int s = 3; int a[s]; }
void of_the_file(void) { int a[outer]; }
void enumerator(void) { enum { FOUR = 4 }; int a[outer + FOUR]; }
void comma(void) { int a[(outer, 2)]; }

// It is converted.
void char_object(void) { const char c = 300; int a[c]; }
void unsigned_char_object(void) { const unsigned char c = 260; int a[c + 1]; }
void bool_object(void) { const _Bool b = 5; int a[b]; }
void floating_initializer(void) { const int k = 3.7; int a[k]; }
void long_object(void) { const long l = 3; int a[l]; }
void initializer_in_braces(void) { const char c = {300}; int a[c]; }
void enumeration_object(void) { const enum { SIX = 6 } e = SIX; int a[e]; }

// It, or what is computed with it, is not in the range in which every type of C has it.
void wrapped_sum(void) { const unsigned k = 4294967295u; int a[k + 2]; }
void wrapped_product(void) { const unsigned k = 2147483649u; int a[k * 2]; }
void wrapped_in_between(void) { const unsigned u = 3u; int a[u - 4 + 5]; }
void wide_enumerator(void) { const int k = 3; int a[k + WIDE]; }
void negative_enumerator(void) { const int k = 3; int a[k + LESS]; }

// It is not read.
void volatile_object(void) { const volatile int v = 3; int a[v]; }
void no_initializer(void) { int a[later]; }
void changing_object(void) { int n = 3; int a[n]; }

// Another declaration has the name too, or the name is that of a parameter.
void inner_block(void) { { const int outer = 5; int a[outer]; } }
void after_a_block(void) { { const int outer = 5; } int a[outer]; }
void two_blocks(void) { { const int k = 5; } { const int k = 6; int a[k]; } }
void declared_again(void) { extern const int outer; int a[outer]; }
void its_own_name(void) { int outer[outer]; }
void parameter(int outer) { int a[outer]; }
void type_of_parameter(int outer, int (*)[outer]);
void type_of_pointer(void) { void (*f)(int outer, int (*)[outer]); }
void typedef_name(void) { typedef char hidden; int a[(hidden)+2 + outer]; }

// The expression is not read.
void cast(void) { int a[(char)300 + outer]; }
void size(void) { int a[sizeof(int) + outer]; }
void choice(void) { int a[outer ? 2 : outer]; }
void shift(void) { int a[1 << outer]; }
void division(void) { int a[-7 / outer + 4]; }
