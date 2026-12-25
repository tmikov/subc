/// \file test_parse_atomic.c
/// Expressions, initializers and constants over objects of every kind of atomic type: whatever
/// is reported about them, nothing crashes and the declarations after them are made.
///
/// Each expression of a table is used, for each type, in each place of another table: as an
/// unevaluated operand, as an initializer of several types and where a constant is needed.
/// Constant objects are initialized in every form, valid or not, and read in constants. The
/// combinations with the objects and the targets take turns from type to type, so that all of them
/// occur but not all for every type.

#include "ParserFixture.h"
#include "test_common.h"

#include <string.h>

/// The number of elements of an array.
#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

/// What a template's names in braces stand for.
typedef struct Names {
  /// `{T}`: the type.
  const char *type;
  /// `{x}`: an object of that type, or another expression.
  const char *object;
  /// `{e}`: the whole expression, or the whole initializer.
  const char *expr;
  /// `{n}`: a number, different for each use of a template, or that of a constant object.
  unsigned number;
  /// `{r}`: the number of a read of a constant object.
  unsigned read;
} Names;

/// The declarations before the uses. The names with `At` are arrays, so pointers, of the type.
static const char kPrelude[] =
    "struct S { int a, b[2]; _Atomic int m; unsigned bits : 3; };\n"
    "union U { int i; float f; _Atomic(long) m; };\n"
    "enum E { E0, E1 };\n"
    "typedef int Aligned __attribute__((aligned(16)));\n"
    "typedef int (*Function)(int);\n"
    "typedef _Atomic(int) *ToAtomic;\n"
    "typedef int (*ToArray)[3];\n"
    "typedef int Array[3];\n"
    "extern int n; extern struct S s; extern _Complex float z; extern __builtin_va_list list;\n"
    "int f(int, ...);\n"
    "int *g(int *);\n"
    "void take(struct S, union U, int *, double, _Atomic int, _Atomic(int *));\n"
    "struct Fixed { const int a; struct { const _Atomic(int) m; } b[2]; };\n"
    "typedef union { {T} m; long i; } Either __attribute__((transparent_union));\n"
    "int either(Either), overloaded({T}) __attribute__((overloadable));\n"
    "int overloaded(struct S *) __attribute__((overloadable));\n"
    "extern {T} x, at[3];\n"
    "extern const {T} c;\n"
    "extern {T} same({T}), old();\n";

/// The types: scalars, pointers, structures, unions, an enumeration, complex and floating
/// types, incomplete types, and types that cannot be atomic.
static const char *const kTypes[] = {
    "_Atomic(_Bool)",
    "_Atomic(char)",
    "_Atomic(int)",
    "_Atomic(unsigned long)",
    "_Atomic(__int128)",
    "_Atomic(Aligned)",
    "_Atomic(float)",
    "_Atomic(long double)",
    "_Atomic(_Float16)",
    "_Atomic(_Complex double)",
    "_Atomic(_Complex int)",
    "_Atomic(enum E)",
    "_Atomic(int *)",
    "_Atomic(void *)",
    "_Atomic(const struct Fixed *)",
    "_Atomic(Function)",
    "_Atomic(ToAtomic)",
    "_Atomic(ToArray)",
    "_Atomic(struct S)",
    "_Atomic(union U)",
    "_Atomic(struct Fixed)",
    "_Atomic(struct F)",
    "_Atomic(__builtin_va_list)",
    "_Atomic(void)",
    "_Atomic(Array)",
};

/// The places an expression is used in.
static const char *const kPlaces[] = {
    "extern __typeof__({e}) t{n};\n",
    "int size{n} = sizeof({e});\n",
    "__typeof__({e}) own{n} = ({e});\n",
    "int value{n} = ({e});\n",
    "double real{n} = ({e});\n",
    "int *pointer{n} = ({e});\n",
    "_Bool truth{n} = ({e});\n",
    "struct S record{n} = ({e});\n",
    "{T} atomic{n} = ({e});\n",
    "char bound{n}[({e})];\n",
    "struct { int field : ({e}); } bits{n};\n",
    "enum { constant{n} = ({e}) };\n",
    "_Static_assert(({e}), \"\");\n",
    "int evaluated{n} = __builtin_choose_expr(1, 1, {e});\n",
    "int discarded{n} = ((void)({e}), 1);\n",
};

/// The expressions of one object, each used in every place, half of them on each target of a type.
static const char *const kExprs[] = {
    // Unary and postfix operators.
    "{x}",
    "+{x}",
    "-{x}",
    "~{x}",
    "!{x}",
    "&{x}",
    "*{x}",
    "*&{x}",
    "{x}++",
    "{x}--",
    "++{x}",
    "--{x}",
    "__real__ {x}",
    "__imag__ {x}",
    "__extension__ {x}",
    "{x}[0]",
    "{x}[n]",
    "0[{x}]",
    "at[{x}]",
    "{x}.a",
    "{x}.b[1]",
    "{x}.bits",
    "{x}.m",
    "{x}.i",
    "{x}.none",
    "at->a",
    "at->f",
    "&{x}.a",
    "&at->b[1]",
    "{x}->a",
    "{x}(1)",
    "{x}()",
    "at",
    "*at",
    "at + 1",
    "at - 1",
    "at - at",
    "&at[1]",
    "&at[1] - &at[0]",
    "at == &{x}",
    "at < &at[2]",
    // Conditional operators and comma.
    "{x} ? 1 : 2",
    "{x} ? {x} : {x}",
    "{x} ? {x} : 0",
    "{x} ?: 1",
    "n ? {x} : (void)0",
    "({x}, 1)",
    "((void)0, {x}).a",
    "{x} ?: {x}",
    "1 ?: {x}",
    "({x} = {x}) ? 1 : 2",
    "({x} = {x}).a",
    "({x} += 1) - {x}",
    "!{x} == 2",
    "{x} & 1 == 2",
    "{x} < 1 < 2",
    "sizeof({x}) / sizeof({x}[0])",
    // Updates of members, of elements and through pointers.
    "{x}.a = 1",
    "{x}.a++",
    "{x}.m += 1",
    "{x}.bits = 9",
    "at->a -= 1",
    "at->m--",
    "++at->bits",
    "at[1] = at[0]",
    "at[1] *= 2",
    "*at = same(*at)",
    // Casts.
    "(char){x}",
    "(_Bool){x}",
    "(unsigned long){x}",
    "(float){x}",
    "(_Complex float){x}",
    "(_Complex long){x}",
    "(__int128){x}",
    "(enum E){x}",
    "(void *){x}",
    "(int (*)(int)){x}",
    "(struct S){x}",
    "(union U){x}",
    "(void){x}",
    "(_Atomic(int)){x}",
    "(_Atomic(int *)){x}",
    "(_Atomic(struct S)){x}",
    "(_Atomic(float)){x}",
    "({T}){x}",
    "({T})1",
    "({T})2.5",
    "({T})(void *)0",
    "({T})&n",
    "({T})s",
    "(int)({T})3",
    // Operators on types and the keyword builtins.
    "sizeof({T})",
    "sizeof {x}",
    "sizeof at",
    "_Alignof({T})",
    "_Alignof {x}",
    "_Generic({x}, {T}: 1, default: 2)",
    "_Generic(at, {T} *: 1, const {T} *: 2, default: 3)",
    "_Generic({x}, int: 1, _Atomic(int): 2, float: 3, int *: 4, default: 5)",
    "_Generic(1, default: {x})",
    "__builtin_types_compatible_p({T}, __typeof__({x}))",
    "__builtin_choose_expr(1, {x}, 2)",
    "__builtin_choose_expr({x}, 1, 2)",
    "__builtin_offsetof({T}, a)",
    "__builtin_offsetof({T}, b[1])",
    "__builtin_offsetof({T}, m)",
    "__builtin_offsetof(struct S, b[{x}])",
    "__builtin_offsetof(struct { char h; {T} t; }, t)",
    "__builtin_offsetof(struct { char h; {T} t; }, t.a)",
    "__builtin_va_arg(list, {T})",
    "__builtin_va_arg({x}, int)",
    // Builtin functions.
    "__builtin_constant_p({x})",
    "__builtin_expect({x}, 1)",
    "__builtin_popcount({x})",
    "__builtin_bswap32({x})",
    "__builtin_fabs({x})",
    "__builtin_isnan({x})",
    "__builtin_isless({x}, 1.0)",
    "__builtin_classify_type({x})",
    "__builtin_object_size({x}, 0)",
    "__builtin_object_size(&{x}, 0)",
    "__builtin_add_overflow({x}, 1, &{x})",
    "__builtin_add_overflow(1, 1, at)",
    "__builtin_is_aligned({x}, 4)",
    "__builtin_align_up(at, 16)",
    "__builtin_align_down({x}, {x})",
    "__builtin_memcpy(at, at, sizeof({T}))",
    "__builtin_strlen({x})",
    "__builtin_complex({x}, {x})",
    "__atomic_load_n(at, 5)",
    "__atomic_store_n(at, {x}, 5)",
    "__atomic_exchange_n(at, 1, 5)",
    "__atomic_fetch_add(at, 1, 5)",
    "__atomic_compare_exchange(at, at, at, 0, 5, 5)",
    "__atomic_always_lock_free(sizeof({T}), at)",
    "__atomic_test_and_set(at, {x})",
    "__sync_fetch_and_add(at, 1)",
    "__sync_lock_release(at)",
    "__c11_atomic_init(at, {x})",
    "__c11_atomic_load(at, 5)",
    "__c11_atomic_store(at, {x}, 5)",
    "__c11_atomic_fetch_add(at, 1, 5)",
    "__c11_atomic_compare_exchange_strong(at, at, {x}, 5, 5)",
    "__c11_atomic_is_lock_free(sizeof({T}))",
    // Calls.
    "f({x})",
    "f(1, {x})",
    "g({x})",
    "g(at)",
    "take({x}, {x}, {x}, {x}, {x}, {x})",
    "same({x})",
    "same(1)",
    "same(&n)",
    "same({x}).a",
    "same({x}).m + 1",
    "same({x}).a = 1",
    "same({x}) = 1",
    "same({x})++",
    "same({x}) + same({x})",
    "same({x})()",
    "same({x})->a",
    "same({x})[1]",
    "_Generic(same({x}), {T}: 1, int: 2, default: 3)",
    "either({x})",
    "either(1)",
    "either((void *)0)",
    "overloaded({x})",
    "overloaded(at)",
    "overloaded(&s)",
    "overloaded(s)",
    "*same({x})",
    "&same({x})",
    "old({x})",
    "undeclared({x})",
    // Compound literals.
    "({T}){1}",
    "({T}){{x}}",
    "({T}){1}.a",
    "&({T}){0}",
    "(struct S){{x}, {{x}}}",
    "(int[2]){{x}, {x}}[0]",
};

/// The binary operators, each used with each of the operands on both sides, in some places.
static const char *const kOperators[] = {
    "*",  "/",   "%",   "+",  "-",  "<<", ">>",    "<",     ">=", "==", "!=",
    "&",  "|",   "^",   "&&", "||", ",",  "=",     "*=",    "/=", "%=", "+=",
    "-=", "<<=", ">>=", "&=", "|=", "^=", "? 1 :", "? n :", "?:",
};

/// The other operands of the binary operators.
static const char *const kOperands[] =
    {"1", "0", "2.5", "n", "x", "c", "&n", "(void *)0", "f", "s", "z", "at", "same", "E1"};

/// The atomic builtins, each called with each of the lists of arguments, in some places.
static const char *const kBuiltins[] = {
    "__c11_atomic_load",
    "__c11_atomic_store",
    "__c11_atomic_init",
    "__c11_atomic_exchange",
    "__c11_atomic_compare_exchange_strong",
    "__c11_atomic_compare_exchange_weak",
    "__c11_atomic_fetch_add",
    "__c11_atomic_fetch_sub",
    "__c11_atomic_fetch_and",
    "__c11_atomic_fetch_nand",
    "__c11_atomic_fetch_max",
    "__c11_atomic_is_lock_free",
    "__c11_atomic_thread_fence",
    "__atomic_load_n",
    "__atomic_load",
    "__atomic_store_n",
    "__atomic_store",
    "__atomic_exchange_n",
    "__atomic_exchange",
    "__atomic_compare_exchange_n",
    "__atomic_compare_exchange",
    "__atomic_fetch_add",
    "__atomic_sub_fetch",
    "__atomic_fetch_min",
    "__atomic_xor_fetch",
    "__atomic_test_and_set",
    "__atomic_clear",
    "__atomic_is_lock_free",
    "__atomic_always_lock_free",
    "__sync_fetch_and_add",
    "__sync_fetch_and_nand",
    "__sync_sub_and_fetch_8",
    "__sync_val_compare_and_swap",
    "__sync_bool_compare_and_swap",
    "__sync_lock_test_and_set",
    "__sync_lock_release",
    "__sync_swap",
    "__sync_synchronize",
};

/// The arguments of the atomic builtins, right and wrong in number and in kind.
static const char *const kArguments[] = {
    "",
    "at",
    "at, 5",
    "at, {x}",
    "at, {x}, 5",
    "at, at, 9",
    "at, at, at, {x}",
    "at, at, {x}, 5, n",
    "&at[1], (void *)0, {x}, 0, 5, 3",
    "at, at, at, 1, 2, 3, 4",
    "&c, &c, 1, {x}, 3",
    "{x}, {x}, {x}",
    "(__typeof__(at[0]) *)0, 0, -1",
    "s, same, overloaded, z, __atomic_load_n",
};

/// The declarations with initializers and constants of the type.
static const char *const kDeclarations[] = {
    "{T} a{n} = {};\n",
    "{T} a{n} = 0;\n",
    "{T} a{n} = 1;\n",
    "{T} a{n} = 0.5;\n",
    "{T} a{n} = -1000;\n",
    "{T} a{n} = {1};\n",
    "{T} a{n} = {{1}, 2};\n",
    "{T} a{n} = {{{1}}};\n",
    "{T} a{n} = {1, {2, 3}, 4, 5};\n",
    "{T} a{n} = \"abc\";\n",
    "{T} a{n} = {\"abc\"};\n",
    "{T} a{n} = {.a = 1, .b[1] = 2, .m = 3};\n",
    "{T} a{n} = {.i = 1};\n",
    "{T} a{n} = {[0] = 1};\n",
    "{T} a{n} = {a: 1};\n",
    "{T} a{n} = &n;\n",
    "{T} a{n} = &a{n};\n",
    "{T} a{n} = f;\n",
    "{T} a{n} = x;\n",
    "{T} a{n} = {x};\n",
    "{T} a{n} = {x, x};\n",
    "{T} a{n} = s;\n",
    "{T} a{n} = z;\n",
    "{T} a{n} = (_Complex double)1;\n",
    "{T} a{n} = (void *)0;\n",
    "{T} a{n} = ({T}){1};\n",
    "{T} a{n} = {({T}){1}};\n",
    "{T} a{n} = (struct S){1, {2, 3}, 4, 5};\n",
    "{T} a{n} = (union U){1};\n",
    "{T} *a{n} = &({T}){0};\n",
    "{T} *a{n} = &({T}){1, 2, 3};\n",
    "{T} *a{n} = at + 1;\n",
    "{T} *a{n} = &x;\n",
    "int *a{n} = &x;\n",
    "int *a{n} = (int *)&x;\n",
    "{T} a{n}[2] = {1, 2};\n",
    "{T} a{n}[] = {{1}, {2, 3}, x};\n",
    "{T} a{n}[] = {1, 2, 3, [7] = 4};\n",
    "{T} a{n}[4] = {[0 ... 2] = 1, [1] = x};\n",
    "{T} a{n}[4] = \"abc\";\n",
    "{T} a{n}[] = \"abc\";\n",
    "{T} a{n}[] = L\"abc\";\n",
    "{T} a{n}[2][2] = {1, 2, 3, 4};\n",
    "const {T} a{n} = {1}; int b{n} = a{n}; _Static_assert(a{n}, \"\");\n",
    "struct { char c; {T} m, a[2]; } a{n} = {1, 2, 3, 4};\n",
    "struct { char c; {T} m, a[2]; } a{n} = {1, {2}, {{3}, x}};\n",
    "struct { char c; {T} m, a[2]; } a{n} = {.m = 1, .a[1] = 2, .m.a = 3};\n",
    "struct { char c; {T} m, a[2]; } a{n} = {.m = {1}, .m.b[0] = 2, .m = 3};\n",
    "union { {T} m; int i; } a{n} = {1}, b{n} = {.m = x}, c{n} = {.i = 1, .m = 2};\n",
    "int a{n} = ({T}){1};\n",
    "int a{n}[({T})3];\n",
    "int a{n}[(int)({T})3];\n",
    "{T} a{n}[({T})3];\n",
    "enum { a{n} = ({T})2 };\n",
    "struct { {T} m : 3; } a{n};\n",
    "_Alignas(({T})8) int a{n};\n",
    "_Alignas({T}) char a{n};\n",
    "int a{n} __attribute__((aligned(({T})8)));\n",
    "_Static_assert(({T}){1}, \"\");\n",
    "_Static_assert(({T})1 == 1, \"\");\n",
    "_Static_assert(sizeof({T}[({T})2]), \"\");\n",
    "int a{n}({T} p, int v[p], int w[({T})2]);\n",
    "__typeof__(x) a{n} = 1;\n",
    "__typeof__(x = 1) a{n};\n",
};

/// The constant objects, each initialized by every initializer and read in every place.
static const char *const kConstants[] = {
    "const {T} k{n} = {e};\n",
    "const {T} k{n}[3] = {e};\n",
    "const {T} k{n}[] = {e};\n",
    "const {T} k{n}[2][2] = {e};\n",
    "const struct { char c; {T} m, a[2]; } k{n} = {e};\n",
    "const union { {T} m; int i; } k{n} = {e};\n",
    "const _Atomic(struct { {T} m; int i; }) k{n} = {e};\n",
};

/// The initializers of the constant objects.
static const char *const kInitializers[] = {
    "{}",
    "{0}",
    "{{}}",
    "{{{}}, {}}",
    "1",
    "&n",
    "(void *)0",
    "{1, 2, 3, 4}",
    "{{1}, {2, 3}, 4}",
    "{&n, (char *)0, 1.5}",
    "\"ab\"",
    "{\"ab\"}",
    "{\"ab\", {\"c\"}}",
    "x",
    "c",
    "{c, x}",
    "({T}){1}",
    "{({T}){1}, ({T}){}}",
    "(struct S){1, {2, 3}, 4, 5}",
    "{(struct S){1, {2, 3}, 4, 5}, (union U){6}}",
    "{[0] = (struct S){1}, [0].b[1] = 2}",
    "{[0 ... 1] = (struct S){1}, [0].m = 2, [1] = {3}}",
    "{[0 ... 1] = {1, 2}, [1].a = 3, [0] = 4}",
    "{[1][0] = 1, [0 ... 1][1] = {2}}",
    "{.m = 1, .a = {2, 3}}",
    "{.m = (struct S){1}, .m.a = 2, .m.b = {3}, .a[1] = 4}",
    "{.i = 1}",
    "{.i = 1, .m = {2}}",
    "{.m.m = 1, .m.i = 2}",
    "({T}[]){1, 2, 3}",
    "{[2] = undeclared, 1}",
};

/// The reads of the constant object `k{n}`.
static const char *const kReads[] = {
    "int i{n}_{r} = k{n};\n",
    "const {T} t{n}_{r} = k{n};\n",
    "const __typeof__(k{n}) *p{n}_{r} = &k{n};\n",
    "_Static_assert(k{n}, \"\"); _Static_assert(k{n} == 1, \"\");\n",
    "int z{n}[k{n}];\n",
    "int i{n}_{r} = k{n}[1];\n",
    "const {T} t{n}_{r} = k{n}[1]; const struct S s{n} = k{n}[0], u{n}[2] = {k{n}[1], s{n}};\n",
    "int i{n}_{r} = u{n}[0].a + s{n}.b[1] + s{n}.m;\n",
    "_Static_assert(k{n}[1], \"\"); _Static_assert(k{n}[5] == 1, \"\");\n",
    "const {T} t{n}_{r} = k{n}[1][0]; double d{n}_{r} = k{n}[0][1];\n",
    "enum { e{n} = k{n}[0], f{n} = k{n}[1][1] };\n",
    "int i{n}_{r} = k{n}.m; const {T} t{n}_{r} = k{n}.m; const struct S v{n} = k{n}.m;\n",
    "int i{n}_{r} = k{n}.i; int j{n}_{r} = v{n}.a; _Static_assert(v{n}.b[0], \"\");\n",
    "int i{n}_{r} = k{n}.a[1]; const {T} t{n}_{r} = k{n}.a[0]; int *p{n}_{r} = k{n}.a[1];\n",
    "_Static_assert(k{n}.m, \"\"); _Static_assert(k{n}.a[0] == 1 || k{n}.i, \"\");\n",
    "int i{n}_{r} = __builtin_strcmp((const char *)k{n}, \"ab\");\n",
    "int i{n}_{r} = __builtin_memcmp(k{n}, k{n}, 2) + __builtin_strlen((char *)&k{n}.m);\n",
    "int i{n}_{r} = *(const int *)&k{n}; const struct S w{n} = *(const struct S *)k{n};\n",
    "int i{n}_{r} = __builtin_constant_p(k{n}) + __builtin_constant_p(k{n}[1]);\n",
    "_Static_assert(!k{n} + __builtin_isnan(k{n}[0]) + __builtin_popcount(k{n}.m), \"\");\n",
};

/// Append \p template to \p out with its names in braces replaced; other braces are kept.
///
/// \param out Receives the text.
/// \param template The template.
/// \param names What the names stand for.
static void expand(StringBuffer *out, const char *template, const Names *names) {
  for (const char *p = template; *p; ++p) {
    const char *text = NULL;
    char number[16];
    if (p[0] == '{' && p[1] && p[2] == '}') {
      switch (p[1]) {
      case 'T':
        text = names->type;
        break;
      case 'x':
        text = names->object;
        break;
      case 'e':
        text = names->expr;
        break;
      case 'n':
        snprintf(number, sizeof(number), "%u", names->number);
        text = number;
        break;
      case 'r':
        snprintf(number, sizeof(number), "%u", names->read);
        text = number;
        break;
      default:
        break;
      }
    }
    if (text) {
      StringBuffer_append(out, text);
      p += 2;
    } else {
      StringBuffer_pushBack(out, *p);
    }
  }
}

/// Append \p expr in each of the places from \p first on.
///
/// \param out Receives the text.
/// \param names What the names stand for but for the expression; the number is counted on.
/// \param expr The expression.
/// \param first The index of the first place.
/// \param step The distance to the next one.
static void useIn(StringBuffer *out, Names *names, const char *expr, size_t first, size_t step) {
  names->expr = expr;
  for (size_t i = first; i < COUNT(kPlaces); i += step) {
    ++names->number;
    expand(out, kPlaces[i], names);
  }
}

/// Append the uses of every expression of the tables for one type.
///
/// \param out Receives the text.
/// \param type The type.
/// \param turn What to choose where the uses take turns: the two targets of a type have
///   consecutive numbers, and so have two types on one target.
static void appendUses(StringBuffer *out, const char *type, size_t turn) {
  Names names = {.type = type, .object = "x"};
  expand(out, kPrelude, &names);
  StringBuffer expr;
  StringBuffer_init(&expr);
  static const char *const objects[] = {"x", "c", "(*at)"};
  // Each expression in every second place, the others on the other target of the type, with the
  // objects in turn; the next type on the target has the other places.
  for (size_t i = 0; i < COUNT(kExprs); ++i) {
    for (size_t place = (i + turn) % 2; place < COUNT(kPlaces); place += 2) {
      names.object = objects[(i + turn + place) / 2 % COUNT(objects)];
      StringBuffer_clear(&expr);
      expand(&expr, kExprs[i], &names);
      useIn(out, &names, expr.data, place, COUNT(kPlaces));
    }
  }
  names.object = "x";
  // Each pair in a sixth of the places, the next ones for the next pair and on the other target.
  size_t first = turn;
  for (size_t i = 0; i < COUNT(kOperators); ++i) {
    for (size_t j = 0; j < COUNT(kOperands); ++j) {
      for (int swapped = 0; swapped < 2; ++swapped) {
        StringBuffer_clear(&expr);
        StringBuffer_append(&expr, swapped ? kOperands[j] : "x");
        StringBuffer_pushBack(&expr, ' ');
        StringBuffer_append(&expr, kOperators[i]);
        StringBuffer_pushBack(&expr, ' ');
        StringBuffer_append(&expr, swapped ? "x" : kOperands[j]);
        useIn(out, &names, expr.data, first++ % 6, 6);
      }
    }
  }
  // Each call in one of the places, the next one for the next call and on the other target.
  first = turn;
  for (size_t i = 0; i < COUNT(kBuiltins); ++i) {
    for (size_t j = 0; j < COUNT(kArguments); ++j) {
      StringBuffer_clear(&expr);
      StringBuffer_append(&expr, kBuiltins[i]);
      StringBuffer_pushBack(&expr, '(');
      expand(&expr, kArguments[j], &names);
      StringBuffer_pushBack(&expr, ')');
      useIn(out, &names, expr.data, first++ % COUNT(kPlaces), COUNT(kPlaces));
    }
  }
  StringBuffer_done(&expr);
  for (size_t i = 0; i < COUNT(kDeclarations); ++i) {
    ++names.number;
    expand(out, kDeclarations[i], &names);
  }
  StringBuffer_append(out, "int end;\n");
}

/// Append the constant objects of one type and their reads. Each is initialized by every third
/// initializer, by another third on the other target and for the next type. The number that names
/// an object is that of its reads.
///
/// \param out Receives the text.
/// \param type The type.
/// \param turn What to choose where the initializers take turns (see appendUses()).
static void appendConstants(StringBuffer *out, const char *type, size_t turn) {
  Names names = {.type = type, .object = "x"};
  expand(out, kPrelude, &names);
  StringBuffer init;
  StringBuffer_init(&init);
  for (size_t i = 0; i < COUNT(kConstants); ++i) {
    for (size_t j = (i + turn) % 3; j < COUNT(kInitializers); j += 3) {
      ++names.number;
      StringBuffer_clear(&init);
      expand(&init, kInitializers[j], &names);
      names.expr = init.data;
      expand(out, kConstants[i], &names);
      for (size_t k = 0; k < COUNT(kReads); ++k) {
        names.read = (unsigned)k;
        expand(out, kReads[k], &names);
      }
    }
  }
  StringBuffer_done(&init);
  StringBuffer_append(out, "int end;\n");
}

/// Parse \p src on \p target: the last declaration is made.
///
/// \param target The target.
/// \param src The source, some of it invalid.
static void parseToEnd(const char *target, const char *src) {
  ParserFixture f;
  ParserFixture_init(&f, target, src);
  ParserFixture_parse(&f);
  TEST_ASSERT(ParserFixture_lookup(&f, "end"), "the last declaration is made");
  TEST_ASSERT(TestSourceMgr_hasErrors(&f.pp.tsm), "some of it is invalid");
  ParserFixture_done(&f);
}

/// Everything for every type, on a Linux and a macOS target, two types on those of a processor and
/// two on those of the other one.
static void testNoCrash(void) {
  static const char *const targets[2][2] = {
      {"x86_64-linux-gnu", "aarch64-linux-gnu"},
      {"arm64-apple-macos", "x86_64-apple-macos"},
  };
  StringBuffer uses, constants;
  StringBuffer_init(&uses);
  StringBuffer_init(&constants);
  for (size_t i = 0; i < COUNT(kTypes); ++i) {
    for (size_t os = 0; os < 2; ++os) {
      const char *target = targets[os][i / 2 % 2];
      printf("  %s, %s\n", kTypes[i], target);
      fflush(stdout);
      StringBuffer_clear(&uses);
      appendUses(&uses, kTypes[i], i + os);
      parseToEnd(target, uses.data);
      StringBuffer_clear(&constants);
      appendConstants(&constants, kTypes[i], i + os);
      parseToEnd(target, constants.data);
    }
  }
  StringBuffer_done(&constants);
  StringBuffer_done(&uses);
}

/// Each atomic builtin called with no, one and more arguments in a translation unit of its own. In
/// the others an argument read past the last one is an argument of an earlier call, which nothing
/// notices: here there is none.
static void testFirstCall(void) {
  static const char *const arguments[] = {"", "at", "at, 5", "at, 1, 5", "at, at, 5"};
  static const char *const forms[] = {
      "int *at; int a = sizeof(%s(%s)); int end;\n",
      "_Atomic int *at; int a = sizeof(%s(%s)); int end;\n",
      "int *at; int a = %s(%s); int end;\n",
      "_Atomic int *at; int a = %s(%s); int end;\n",
  };
  for (size_t i = 0; i < COUNT(kBuiltins); ++i) {
    for (size_t j = 0; j < COUNT(arguments); ++j) {
      for (size_t k = 0; k < COUNT(forms); ++k) {
        char src[200];
        snprintf(src, sizeof(src), forms[k], kBuiltins[i], arguments[j]);
        ParserFixture f;
        ParserFixture_init(&f, "x86_64-linux-gnu", src);
        ParserFixture_parse(&f);
        TEST_ASSERT(ParserFixture_lookup(&f, "end"), "the last declaration is made");
        ParserFixture_done(&f);
      }
    }
  }
}

int test_parse_atomic_main(void) {
  testNoCrash();
  testFirstCall();
  TEST_PASS();
  return 0;
}
