# Extensions table: Clang 18 against subc at HEAD (73c35a4)

Measured 2026-12-22 with Ubuntu clang 18.1.3 (`clang -std=c11 -fsyntax-only`) and `cmake-build-debug/src/subc -fsyntax-only`, both with `--target=x86_64-linux-gnu`; every case was run again with `--target=arm64-apple-macos`.

Method:
- Modes: default; `-pedantic`; `-pedantic-errors`; `__extension__ ` written before the declaration (or expression) holding the construct, with `-pedantic` (`n/a`: not tried, no place for it in that form); the whole case in a header found through `-isystem`, included by `<...>`, with `-pedantic`.
- Cells: `W`, `E`, `N` = warning, error, note; the letter refers to the "text and flag" column; then line:column (`no-loc`: printed without a location). `-` = no diagnostic. In the system header column the positions are in the header.
- MATCH: severity, text, line, column, notes, order and success/failure of the exit status are all equal in every mode. subc prints no `[-W...]` flag on any diagnostic, so flags are not part of the comparison. Fix-its, carets and source lines were not compared.

319 cases, 28 with a mismatch.

## Mismatches

- **#49** `register long r __asm__("rsp");` (default, -pedantic, -pedantic-errors, __extension__, system header): Clang: silent. subc: error 1:15: illegal storage class on file-scoped variable. The output is not the same in every mode; see the table row.
- **#50** `__asm__("nop");` (default, -pedantic, -pedantic-errors, __extension__, system header): Clang: silent. subc: error 1:1: expected identifier or '('. The output is not the same in every mode; see the table row.
- **#51** `__asm("");` (default, -pedantic, -pedantic-errors, __extension__, system header): Clang: silent. subc: error 1:1: expected identifier or '('. The output is not the same in every mode; see the table row.
- **#77** `__thread int x;` (default, -pedantic, -pedantic-errors, __extension__, system header): Clang: silent. subc: error 1:1: unknown type name '__thread'. The output is not the same in every mode; see the table row.
- **#78** `__auto_type x = 1;` (default, -pedantic, -pedantic-errors, __extension__, system header): Clang: silent. subc: error 1:1: unknown type name '__auto_type'. The output is not the same in every mode; see the table row.
- **#80** `int x = 0b111;` (-pedantic, -pedantic-errors): Clang: warning 1:9: binary integer literals are a GNU extension. subc: silent. The output is not the same in every mode; see the table row.
- **#81** `int x = 0B1u;` (-pedantic, -pedantic-errors): Clang: warning 1:9: binary integer literals are a GNU extension. subc: silent. The output is not the same in every mode; see the table row.
- **#82** `unsigned long long x = 0b1ULL;` (-pedantic, -pedantic-errors): Clang: warning 1:24: binary integer literals are a GNU extension. subc: silent. The output is not the same in every mode; see the table row.
- **#83** `#if 0b1 ⏎ int x; ⏎ #endif` (-pedantic, -pedantic-errors, __extension__): Clang: warning 1:5: binary integer literals are a GNU extension. subc: silent. The output is not the same in every mode; see the table row.
- **#84** `#define M 0b11 ⏎ int x = M;` (-pedantic, -pedantic-errors): Clang: warning 2:9: binary integer literals are a GNU extension; note 1:11: expanded from macro 'M'. subc: silent. The output is not the same in every mode; see the table row.
- **#144** `enum E { A = 0x100000000 }; ⏎ _Static_assert(_Generic(A, long: 1, unsigned long: 2, default: 0) == 1, "");` (default, -pedantic, -pedantic-errors, __extension__, system header): Clang: error 2:16: static assertion failed due to requirement '_Generic(A, long: 1, unsigned long: 2, default: 0) == 1'. subc: error 2:16: static assertion failed due to requirement '_Generic(A, long: 1, unsigned long: 2, default: 0) == 1': ; note 2:67: expression evaluates to '2 == 1'. The output is not the same in every mode; see the table row.
- **#188** `__fp16 x;` (default, -pedantic, -pedantic-errors, __extension__, system header): Clang: silent. subc: error 1:1: unknown type name '__fp16'. The output is not the same in every mode; see the table row.
- **#189** `__float128 x;` (default, -pedantic, -pedantic-errors, __extension__, system header): Clang: silent. subc: error 1:1: unknown type name '__float128'. The output is not the same in every mode; see the table row.
- **#190** `double x = 1.0q;` (default, -pedantic, -pedantic-errors, __extension__, system header): Clang: silent. subc: error 1:12: invalid floating-point constant. The output is not the same in every mode; see the table row.
- **#191** `double x = 1.0i;` (default, -pedantic, -pedantic-errors, __extension__, system header): Clang: silent. subc: error 1:12: invalid floating-point constant. The output is not the same in every mode; see the table row.
- **#202** `#pragma pack(1)` (system header): Clang: warning 1:10: the current #pragma pack alignment value is modified in the included file; note 1:9: previous '#pragma pack' directive that modifies alignment is here. subc: silent.
- **#209** `_Complex unsigned long x;` (-pedantic, -pedantic-errors, system header): Clang: warning (no location): complex integer types are a GNU extension. subc: silent. The output is not the same in every mode; see the table row.
- **#211** `_Complex long x;` (-pedantic, -pedantic-errors, system header): Clang: warning (no location): complex integer types are a GNU extension. subc: silent. The output is not the same in every mode; see the table row.
- **#212** `__complex__ double x;` (default, -pedantic, -pedantic-errors, __extension__, system header): Clang: silent. subc: error 1:1: unknown type name '__complex__'. The output is not the same in every mode; see the table row.
- **#213** `_Complex double z = ~(_Complex double){1};` (default, -pedantic, -pedantic-errors, __extension__, system header): Clang: silent. subc: error 1:21: initializer element is not a compile-time constant. The output is not the same in every mode; see the table row.
- **#214** `int x = sizeof(__real__ 1);` (default, -pedantic, -pedantic-errors, __extension__, system header): Clang: silent. subc: error 1:16: use of undeclared identifier '__real__'. The output is not the same in every mode; see the table row.
- **#215** `_Complex double x = 1.0iF;` (default, -pedantic, -pedantic-errors, __extension__, system header): Clang: silent. subc: error 1:21: invalid floating-point constant. The output is not the same in every mode; see the table row.
- **#219** `struct T { int n; int a[4]; }; ⏎ static const int i = 1; ⏎ int x[__builtin_offsetof(struct T, a[i])];` (default, -pedantic, -pedantic-errors, __extension__): Clang: silent. subc: warning 3:5: variable length array folded to constant array as an extension. The output is not the same in every mode; see the table row.
- **#279** `int x$y;` (default, -pedantic, -pedantic-errors, __extension__, system header): Clang: silent. subc: error 1:6: stray '$' in program; error 1:6: expected ';' after top level declarator. The output is not the same in every mode; see the table row.
- **#280** `int * _Nonnull p;` (default, -pedantic, -pedantic-errors, __extension__, system header): Clang: silent. subc: error 1:15: expected ';' after top level declarator. The output is not the same in every mode; see the table row.
- **#281** `int * _Nullable p;` (default, -pedantic, -pedantic-errors, __extension__, system header): Clang: silent. subc: error 1:16: expected ';' after top level declarator. The output is not the same in every mode; see the table row.
- **#301** `__private_extern__ int x;` (default, -pedantic, -pedantic-errors, __extension__, system header): Clang: warning 1:24: use of __private_extern__ on a declaration may not produce external symbol private to the linkage unit and is deprecated; note 1:24: use __attribute__((visibility("hidden"))) attribute instead. subc: error 1:1: unknown type name '__private_extern__'. The output is not the same in every mode; see the table row.
- **#302** `int * _Null_unspecified p;` (default, -pedantic, -pedantic-errors, __extension__, system header): Clang: silent. subc: error 1:24: expected ';' after top level declarator. The output is not the same in every mode; see the table row.

Notes on the list:
- #202 is `-Wpragma-pack`, a pragma warning and not an extension.
- #49, #77, #189 on `arm64-apple-macos`: Clang rejects these too, with other texts (`unknown register name 'rsp' in asm`, `thread-local storage is not supported for the current target`, `__float128 is not supported on this target`); subc prints what it prints on Linux.
- Constructs inside function bodies are not covered: subc at HEAD skips bodies.
- #144 differs only in a note that subc adds after the failed assertion; it is not an extension diagnostic (the case probes the type of an enumeration constant beyond `int`).
- #209, #211: Clang prints the warning with no source location, so it also appears when the declaration is in a system header.

## Table

### attributes

| # | case | Clang default | -pedantic | -pedantic-errors | under `__extension__` (-pedantic) | system header (-pedantic) | text and flag | subc at HEAD |
|---|---|---|---|---|---|---|---|---|
| 1 | `__attribute__((unused)) int x;` | - | - | - | - | - | - | MATCH |
| 2 | `static __attribute__((unused)) int x;` | - | - | - | - | - | - | MATCH |
| 3 | `int __attribute__((unused)) x;` | - | - | - | - | - | - | MATCH |
| 4 | `int * __attribute__((unused)) x;` | - | - | - | - | - | - | MATCH |
| 5 | `int (__attribute__((unused)) *x)(void);` | - | - | - | - | - | - | MATCH |
| 6 | `int x __attribute__((unused));` | - | - | - | - | - | - | MATCH |
| 7 | `int x __attribute__((unused)) = 1;` | - | - | - | - | - | - | MATCH |
| 8 | `int x, __attribute__((unused)) y;` | - | - | - | - | - | - | MATCH |
| 9 | `struct __attribute__((packed)) S { char c; int i; };` | - | - | - | - | - | - | MATCH |
| 10 | `struct S { char c; int i; } __attribute__((packed));` | - | - | - | - | - | - | MATCH |
| 11 | `union __attribute__((packed)) U { char c; int i; };` | - | - | - | - | - | - | MATCH |
| 12 | `union U { char c; int i; } __attribute__((packed));` | - | - | - | - | - | - | MATCH |
| 13 | `enum __attribute__((packed)) E { A };` | - | - | - | - | - | - | MATCH |
| 14 | `enum E { A } __attribute__((packed));` | - | - | - | - | - | - | MATCH |
| 15 | `struct S { __attribute__((aligned(8))) int i; };` | - | - | - | - | - | - | MATCH |
| 16 | `struct S { int __attribute__((aligned(8))) i; };` | - | - | - | - | - | - | MATCH |
| 17 | `struct S { int i __attribute__((aligned(8))); };` | - | - | - | - | - | - | MATCH |
| 18 | `struct S { int i : 3 __attribute__((packed)); };` | - | - | - | - | - | - | MATCH |
| 19 | `enum { A __attribute__((unused)) = 1 };` | - | - | - | - | - | - | MATCH |
| 20 | `void f(__attribute__((unused)) int a);` | - | - | - | - | - | - | MATCH |
| 21 | `void f(int a __attribute__((unused)));` | - | - | - | - | - | - | MATCH |
| 22 | `void f(int * __attribute__((unused)) a);` | - | - | - | - | - | - | MATCH |
| 23 | `int x = sizeof(int __attribute__((unused)) *);` | W(a) 1:35 | W(a) 1:35 | W(a) 1:35 | W(a) 1:49 | - | (a) 'unused' attribute ignored when parsing type `[-Wignored-attributes]` | MATCH |
| 24 | `int x = sizeof(__attribute__((unused)) int);` | W(a) 1:31 | W(a) 1:31 | W(a) 1:31 | W(a) 1:45 | - | (a) 'unused' attribute ignored when parsing type `[-Wignored-attributes]` | MATCH |
| 25 | `int x = sizeof((int __attribute__((aligned(8))))1);` | W(a) 1:36 | W(a) 1:36 | W(a) 1:36 | W(a) 1:50 | - | (a) 'aligned' attribute ignored when parsing type `[-Wignored-attributes]` | MATCH |
| 26 | `__attribute__((unused)) static void f(void) {}` | - | - | - | - | - | - | MATCH |
| 27 | `static void __attribute__((unused)) f(void) {}` | - | - | - | - | - | - | MATCH |
| 28 | `static void f(void) __attribute__((unused)) {}` | W(a) 1:36 | W(a) 1:36 | W(a) 1:36 | W(a) 1:50 | - | (a) GCC does not allow 'unused' attribute in this position on a function definition `[-Wgcc-compat]` | MATCH |
| 29 | `void (*x)(void) __attribute__((noreturn));` | - | - | - | - | - | - | MATCH |
| 30 | `struct __attribute__((unused)) S;` | - | - | - | - | - | - | MATCH |
| 31 | `typedef int T __attribute__((aligned(8)));` | - | - | - | - | - | - | MATCH |
| 32 | `typedef __attribute__((aligned(8))) int T;` | - | - | - | - | - | - | MATCH |
| 33 | `int x[2] __attribute__((aligned(16)));` | - | - | - | - | - | - | MATCH |
| 34 | `__attribute__((unused));` | - | W(a) 1:24 | E(a) 1:24 | W(b) 1:15 | - | (a) extra ';' outside of a function `[-Wextra-semi]`<br>(b) declaration does not declare anything `[-Wmissing-declarations]` | MATCH |
| 35 | `int x __attribute__((no_such_attribute));` | W(a) 1:22 | W(a) 1:22 | W(a) 1:22 | W(a) 1:36 | - | (a) unknown attribute 'no_such_attribute' ignored `[-Wunknown-attributes]` | MATCH |
| 36 | `int x __attribute__((noreturn));` | W(a) 1:22 | W(a) 1:22 | W(a) 1:22 | W(a) 1:36 | - | (a) 'noreturn' only applies to function types; type here is 'int' `[-Wignored-attributes]` | MATCH |
| 37 | `__attribute__((unused)) struct S { int a; };` | W(a) 1:16 | W(a) 1:16 | W(a) 1:16 | W(a) 1:30 | - | (a) attribute 'unused' is ignored, place it after "struct" to apply attribute to type declaration `[-Wignored-attributes]` | MATCH |
| 38 | `int x __attribute((unused));` | - | - | - | - | - | - | MATCH |
| 39 | `int x __attribute__(());` | - | - | - | - | - | - | MATCH |
| 40 | `enum __attribute__((packed)) E;` | - | W(a) 1:30 | E(a) 1:30 | - | - | (a) ISO C forbids forward references to 'enum' types `[-Wpedantic]` | MATCH |

### asm labels

| # | case | Clang default | -pedantic | -pedantic-errors | under `__extension__` (-pedantic) | system header (-pedantic) | text and flag | subc at HEAD |
|---|---|---|---|---|---|---|---|---|
| 41 | `int f(void) __asm("x");` | - | - | - | - | - | - | MATCH |
| 42 | `int f(void) __asm__("x");` | - | - | - | - | - | - | MATCH |
| 43 | `extern int v __asm("x");` | - | - | - | - | - | - | MATCH |
| 44 | `extern int v __asm__("_" "x") __attribute__((unused));` | - | - | - | - | - | - | MATCH |
| 45 | `int f(void) __asm("x") __attribute__((unused));` | - | - | - | - | - | - | MATCH |
| 46 | `int f(void) __attribute__((unused)) __asm("x");` | - | - | - | - | - | - | MATCH |
| 47 | `typedef int T __asm("x");` | - | - | - | - | - | - | MATCH |
| 48 | `int f(void) asm("x");` | E(a) 1:13 | E(a) 1:13 | E(a) 1:13 | E(a) 1:27 | E(a) 1:13 | (a) expected function body after function declarator | MATCH |
| 49 | `register long r __asm__("rsp");` | - | - | - | - | - | - | **default, -pedantic, -pedantic-errors, system header**: Clang silent / subc error 1:15: illegal storage class on file-scoped variable<br>**__extension__**: Clang silent / subc error 1:29: illegal storage class on file-scoped variable<br>Darwin (arm64): Clang differs from Linux (default, -pedantic, -pedantic-errors, __extension__, system header): error 1:25: unknown register name 'rsp' in asm; subc there: error 1:15: illegal storage class on file-scoped variable |
| 50 | `__asm__("nop");` | - | - | - | - | - | - | **default, -pedantic, -pedantic-errors, system header**: Clang silent / subc error 1:1: expected identifier or '('<br>**__extension__**: Clang silent / subc error 1:15: expected identifier or '(' |
| 51 | `__asm("");` | - | - | - | - | - | - | **default, -pedantic, -pedantic-errors, system header**: Clang silent / subc error 1:1: expected identifier or '('<br>**__extension__**: Clang silent / subc error 1:15: expected identifier or '(' |

### alternative keywords

| # | case | Clang default | -pedantic | -pedantic-errors | under `__extension__` (-pedantic) | system header (-pedantic) | text and flag | subc at HEAD |
|---|---|---|---|---|---|---|---|---|
| 52 | `static __inline int f(void) { return 0; }` | - | - | - | - | - | - | MATCH |
| 53 | `static __inline__ int f(void) { return 0; }` | - | - | - | - | - | - | MATCH |
| 54 | `extern int * __restrict p;` | - | - | - | - | - | - | MATCH |
| 55 | `extern int * __restrict__ p;` | - | - | - | - | - | - | MATCH |
| 56 | `__extension__ typedef int T;` | - | - | - | n/a | - | - | MATCH |
| 57 | `struct S { __extension__ union { int a; long b; }; };` | - | - | - | n/a | - | - | MATCH |
| 58 | `int x = __extension__ 1;` | - | - | - | n/a | - | - | MATCH |
| 59 | `__extension__ __extension__ int x;` | - | - | - | n/a | - | - | MATCH |
| 60 | `__const int x = 1;` | - | - | - | - | - | - | MATCH |
| 61 | `__signed char x;` | - | - | - | - | - | - | MATCH |
| 62 | `__signed__ char x;` | - | - | - | - | - | - | MATCH |
| 63 | `__volatile int x;` | - | - | - | - | - | - | MATCH |
| 64 | `__volatile__ int x;` | - | - | - | - | - | - | MATCH |
| 65 | `__typeof__(int) x;` | - | - | - | - | - | - | MATCH |
| 66 | `int y; ⏎ __typeof__(y) x;` | - | - | - | - | - | - | MATCH |
| 67 | `__typeof(int) x;` | - | - | - | - | - | - | MATCH |
| 68 | `typeof(int) x;` | E(a) 1:13 | E(a) 1:13 | E(a) 1:13 | E(a) 1:27 | E(a) 1:13 | (a) expected function body after function declarator | MATCH |
| 69 | `int x = __alignof__(int);` | - | - | - | - | - | - | MATCH |
| 70 | `int x = __alignof(int);` | - | - | - | - | - | - | MATCH |
| 71 | `int y; ⏎ int x = __alignof__(y);` | - | - | - | - | - | - | MATCH |
| 72 | `int y; ⏎ int x = __alignof__ y;` | - | - | - | - | - | - | MATCH |
| 73 | `int y; ⏎ int x = _Alignof(y);` | W(a) 2:9 | W(a) 2:9 | E(a) 2:9 | W(a) 2:23 | - | (a) '_Alignof' applied to an expression is a GNU extension `[-Wgnu-alignof-expression]` | MATCH |
| 74 | `int y; ⏎ int x = _Alignof y;` | W(a) 2:9 | W(a) 2:9 | E(a) 2:9 | W(a) 2:23 | - | (a) '_Alignof' applied to an expression is a GNU extension `[-Wgnu-alignof-expression]` | MATCH |
| 75 | `int x = _Alignof(1);` | W(a) 1:9 | W(a) 1:9 | E(a) 1:9 | W(a) 1:23 | - | (a) '_Alignof' applied to an expression is a GNU extension `[-Wgnu-alignof-expression]` | MATCH |
| 76 | `int x = _Alignof(int);` | - | - | - | - | - | - | MATCH |
| 77 | `__thread int x;` | - | - | - | - | - | - | **default, -pedantic, -pedantic-errors, system header**: Clang silent / subc error 1:1: unknown type name '__thread'<br>**__extension__**: Clang silent / subc error 1:15: unknown type name '__thread'<br>Darwin (arm64): Clang differs from Linux (default, -pedantic, -pedantic-errors, __extension__, system header): error 1:1: thread-local storage is not supported for the current target; subc there: error 1:1: unknown type name '__thread' |
| 78 | `__auto_type x = 1;` | - | W(a) 1:1 | E(a) 1:1 | - | - | (a) '__auto_type' is a GNU extension `[-Wgnu-auto-type]` | **default, system header**: Clang silent / subc error 1:1: unknown type name '__auto_type'<br>**-pedantic**: Clang warning 1:1: '__auto_type' is a GNU extension / subc error 1:1: unknown type name '__auto_type'<br>**-pedantic-errors**: Clang error 1:1: '__auto_type' is a GNU extension / subc error 1:1: unknown type name '__auto_type'<br>**__extension__**: Clang silent / subc error 1:15: unknown type name '__auto_type' |
| 79 | `_Noreturn void f(void);` | - | - | - | - | - | - | MATCH |

### binary constants

| # | case | Clang default | -pedantic | -pedantic-errors | under `__extension__` (-pedantic) | system header (-pedantic) | text and flag | subc at HEAD |
|---|---|---|---|---|---|---|---|---|
| 80 | `int x = 0b111;` | - | W(a) 1:9 | E(a) 1:9 | - | - | (a) binary integer literals are a GNU extension `[-Wgnu-binary-literal]` | **-pedantic**: Clang warning 1:9: binary integer literals are a GNU extension / subc silent<br>**-pedantic-errors**: Clang error 1:9: binary integer literals are a GNU extension / subc silent |
| 81 | `int x = 0B1u;` | - | W(a) 1:9 | E(a) 1:9 | - | - | (a) binary integer literals are a GNU extension `[-Wgnu-binary-literal]` | **-pedantic**: Clang warning 1:9: binary integer literals are a GNU extension / subc silent<br>**-pedantic-errors**: Clang error 1:9: binary integer literals are a GNU extension / subc silent |
| 82 | `unsigned long long x = 0b1ULL;` | - | W(a) 1:24 | E(a) 1:24 | - | - | (a) binary integer literals are a GNU extension `[-Wgnu-binary-literal]` | **-pedantic**: Clang warning 1:24: binary integer literals are a GNU extension / subc silent<br>**-pedantic-errors**: Clang error 1:24: binary integer literals are a GNU extension / subc silent |
| 83 | `#if 0b1 ⏎ int x; ⏎ #endif` | - | W(a) 1:5 | E(a) 1:5 | W(a) 1:5 | - | (a) binary integer literals are a GNU extension `[-Wgnu-binary-literal]` | **-pedantic, __extension__**: Clang warning 1:5: binary integer literals are a GNU extension / subc silent<br>**-pedantic-errors**: Clang error 1:5: binary integer literals are a GNU extension / subc silent |
| 84 | `#define M 0b11 ⏎ int x = M;` | - | W(a) 2:9, N(b) 1:11 | E(a) 2:9, N(b) 1:11 | - | - | (a) binary integer literals are a GNU extension `[-Wgnu-binary-literal]`<br>(b) expanded from macro 'M' | **-pedantic**: Clang warning 2:9: binary integer literals are a GNU extension; note 1:11: expanded from macro 'M' / subc silent<br>**-pedantic-errors**: Clang error 2:9: binary integer literals are a GNU extension; note 1:11: expanded from macro 'M' / subc silent |

### zero-length arrays

| # | case | Clang default | -pedantic | -pedantic-errors | under `__extension__` (-pedantic) | system header (-pedantic) | text and flag | subc at HEAD |
|---|---|---|---|---|---|---|---|---|
| 85 | `struct S { int n; int a[0]; };` | - | W(a) 1:25 | E(a) 1:25 | - | - | (a) zero size arrays are an extension `[-Wzero-length-array]` | MATCH |
| 86 | `struct S { int a[0]; int n; };` | - | W(a) 1:18 | E(a) 1:18 | - | - | (a) zero size arrays are an extension `[-Wzero-length-array]` | MATCH |
| 87 | `struct S { int a[0]; };` | - | W(a) 1:18 | E(a) 1:18 | - | - | (a) zero size arrays are an extension `[-Wzero-length-array]` | MATCH |
| 88 | `int a[0];` | - | W(a) 1:7 | E(a) 1:7 | - | - | (a) zero size arrays are an extension `[-Wzero-length-array]` | MATCH |
| 89 | `extern int a[0];` | - | W(a) 1:14 | E(a) 1:14 | - | - | (a) zero size arrays are an extension `[-Wzero-length-array]` | MATCH |
| 90 | `typedef int T[0];` | - | W(a) 1:15 | E(a) 1:15 | - | - | (a) zero size arrays are an extension `[-Wzero-length-array]` | MATCH |
| 91 | `int a[0][3];` | - | W(a) 1:7 | E(a) 1:7 | - | - | (a) zero size arrays are an extension `[-Wzero-length-array]` | MATCH |
| 92 | `int a[3][0];` | - | W(a) 1:10 | E(a) 1:10 | - | - | (a) zero size arrays are an extension `[-Wzero-length-array]` | MATCH |
| 93 | `void f(int a[0]);` | - | W(a) 1:14 | E(a) 1:14 | - | - | (a) zero size arrays are an extension `[-Wzero-length-array]` | MATCH |
| 94 | `int x = sizeof(int[0]);` | - | W(a) 1:20 | E(a) 1:20 | - | - | (a) zero size arrays are an extension `[-Wzero-length-array]` | MATCH |
| 95 | `int a[0] = {1};` | W(b) 1:13 | W(a) 1:7, W(b) 1:13 | E(a) 1:7, E(b) 1:13 | W(b) 1:27 | - | (a) zero size arrays are an extension `[-Wzero-length-array]`<br>(b) excess elements in array initializer `[-Wexcess-initializers]` | MATCH |
| 96 | `int a[0] = {};` | - | W(a) 1:7, W(b) 1:12 | E(a) 1:7, E(b) 1:12 | - | - | (a) zero size arrays are an extension `[-Wzero-length-array]`<br>(b) use of an empty initializer is a C23 extension `[-Wc23-extensions]` | MATCH |
| 97 | `int a[] = {};` | - | W(a) 1:11, W(b) 1:11 | E(a) 1:11, E(b) 1:11 | - | - | (a) use of an empty initializer is a C23 extension `[-Wc23-extensions]`<br>(b) zero size arrays are an extension `[-Wzero-length-array]` | MATCH |
| 98 | `char s[0] = "";` | - | W(a) 1:8 | E(a) 1:8 | - | - | (a) zero size arrays are an extension `[-Wzero-length-array]` | MATCH |

### empty structures and unions

| # | case | Clang default | -pedantic | -pedantic-errors | under `__extension__` (-pedantic) | system header (-pedantic) | text and flag | subc at HEAD |
|---|---|---|---|---|---|---|---|---|
| 99 | `struct E {};` | - | W(a) 1:1 | E(a) 1:1 | - | - | (a) empty struct is a GNU extension `[-Wgnu-empty-struct]` | MATCH |
| 100 | `union E {};` | - | W(a) 1:1 | E(a) 1:1 | - | - | (a) empty union is a GNU extension `[-Wgnu-empty-struct]` | MATCH |
| 101 | `struct E {} x;` | - | W(a) 1:1 | E(a) 1:1 | - | - | (a) empty struct is a GNU extension `[-Wgnu-empty-struct]` | MATCH |
| 102 | `struct S { int a; struct {} e; };` | - | W(a) 1:19 | E(a) 1:19 | - | - | (a) empty struct is a GNU extension `[-Wgnu-empty-struct]` | MATCH |
| 103 | `struct E { int : 3; };` | - | W(a) 1:1 | E(a) 1:1 | - | - | (a) struct without named members is a GNU extension `[-Wgnu-empty-struct]` | MATCH |
| 104 | `union E { int : 0; };` | - | W(a) 1:1 | E(a) 1:1 | - | - | (a) union without named members is a GNU extension `[-Wgnu-empty-struct]` | MATCH |
| 105 | `struct E { ; };` | - | W(a) 1:12, W(b) 1:1 | E(a) 1:12, E(b) 1:1 | - | - | (a) extra ';' inside a struct `[-Wextra-semi]`<br>(b) empty struct is a GNU extension `[-Wgnu-empty-struct]` | MATCH |
| 106 | `struct E {}; ⏎ int x = sizeof(struct E);` | - | W(a) 1:1 | E(a) 1:1 | - | - | (a) empty struct is a GNU extension `[-Wgnu-empty-struct]` | MATCH |
| 107 | `struct E { _Static_assert(1, ""); };` | - | W(a) 1:1 | E(a) 1:1 | - | - | (a) empty struct is a GNU extension `[-Wgnu-empty-struct]` | MATCH |
| 108 | `struct S { int a;; };` | - | W(a) 1:18 | E(a) 1:18 | W(a) 1:32 | - | (a) extra ';' inside a struct `[-Wextra-semi]` | MATCH |
| 109 | `struct S { ; int a; };` | - | W(a) 1:12 | E(a) 1:12 | E(b) 1:26 | - | (a) extra ';' inside a struct `[-Wextra-semi]`<br>(b) type name requires a specifier or qualifier | MATCH |
| 110 | `struct S { int a };` | W(a) 1:17 | W(a) 1:17 | E(b) 1:17 | W(a) 1:31 | - | (a) expected ';' at end of declaration list<br>(b) expected ';' at end of declaration list `[-Werror]` | MATCH |

### flexible array members

| # | case | Clang default | -pedantic | -pedantic-errors | under `__extension__` (-pedantic) | system header (-pedantic) | text and flag | subc at HEAD |
|---|---|---|---|---|---|---|---|---|
| 111 | `struct F { int n; int a[]; }; ⏎ struct S { int x; struct F f; };` | - | W(a) 2:28 | E(a) 2:28 | W(a) 2:42 | - | (a) 'f' may not be nested in a struct due to flexible array member `[-Wflexible-array-extensions]` | MATCH |
| 112 | `struct F { int n; int a[]; }; ⏎ struct S { struct F f; int x; };` | W(a) 2:21 | W(a) 2:21 | E(a) 2:21 | W(a) 2:35 | - | (a) field 'f' with variable sized type 'struct F' not at the end of a struct or class is a GNU extension `[-Wgnu-variable-sized-type-not-at-end]` | MATCH |
| 113 | `struct F { int n; int a[]; }; ⏎ struct F a[2];` | - | W(a) 2:11 | E(a) 2:11 | - | - | (a) 'struct F' may not be used as an array element due to flexible array member `[-Wflexible-array-extensions]` | MATCH |
| 114 | `struct F { int n; int a[]; }; ⏎ extern struct F a[];` | - | W(a) 2:18 | E(a) 2:18 | - | - | (a) 'struct F' may not be used as an array element due to flexible array member `[-Wflexible-array-extensions]` | MATCH |
| 115 | `struct F { int n; int a[]; }; ⏎ typedef struct F T[2];` | - | W(a) 2:19 | E(a) 2:19 | - | - | (a) 'struct F' may not be used as an array element due to flexible array member `[-Wflexible-array-extensions]` | MATCH |
| 116 | `struct F { int n; int a[]; }; ⏎ union U { struct F f; int x; };` | - | - | - | - | - | - | MATCH |
| 117 | `struct F { int n; int a[]; }; ⏎ union U { struct F f; int x; }; ⏎ struct S { union U u; int y; };` | W(a) 3:20 | W(a) 3:20 | E(a) 3:20 | W(a) 3:34 | - | (a) field 'u' with variable sized type 'union U' not at the end of a struct or class is a GNU extension `[-Wgnu-variable-sized-type-not-at-end]` | MATCH |
| 118 | `struct F { int n; int a[]; }; ⏎ union U { struct F f; int x; }; ⏎ union U a[2];` | - | W(a) 3:10 | E(a) 3:10 | - | - | (a) 'union U' may not be used as an array element due to flexible array member `[-Wflexible-array-extensions]` | MATCH |
| 119 | `struct F { int n; int a[]; }; ⏎ struct S { struct F f; }; ⏎ struct T { struct S s; int y; };` | W(b) 3:21 | W(a) 2:21, W(b) 3:21 | E(a) 2:21, E(b) 3:21 | W(a) 2:21, W(b) 3:35 | - | (a) 'f' may not be nested in a struct due to flexible array member `[-Wflexible-array-extensions]`<br>(b) field 's' with variable sized type 'struct S' not at the end of a struct or class is a GNU extension `[-Wgnu-variable-sized-type-not-at-end]` | MATCH |
| 120 | `union U { int n; int a[]; };` | E(a) 1:22 | E(a) 1:22 | E(a) 1:22 | E(a) 1:36 | E(a) 1:22 | (a) flexible array member 'a' in a union is not allowed | MATCH |
| 121 | `struct S { int a[]; };` | E(a) 1:16 | E(a) 1:16 | E(a) 1:16 | E(a) 1:30 | E(a) 1:16 | (a) flexible array member 'a' not allowed in otherwise empty struct | MATCH |
| 122 | `struct S { int : 3; int a[]; };` | E(a) 1:25 | E(a) 1:25 | E(a) 1:25 | E(a) 1:39 | E(a) 1:25 | (a) flexible array member 'a' not allowed in otherwise empty struct | MATCH |
| 123 | `union U { int a[]; };` | E(a) 1:15 | E(a) 1:15 | E(a) 1:15 | E(a) 1:29 | E(a) 1:15 | (a) flexible array member 'a' in a union is not allowed | MATCH |
| 124 | `struct S { int a[]; int n; };` | E(a) 1:16, N(b) 1:25 | E(a) 1:16, N(b) 1:25 | E(a) 1:16, N(b) 1:25 | E(a) 1:30, N(b) 1:39 | E(a) 1:16, N(b) 1:25 | (a) flexible array member 'a' with type 'int[]' is not at the end of struct<br>(b) next field declaration is here | MATCH |
| 125 | `struct S { int n; int a[]; }; ⏎ struct S s = {1, {2, 3}};` | - | W(a) 2:18, N(b) 1:23 | E(a) 2:18, N(b) 1:23 | - | - | (a) flexible array initialization is a GNU extension `[-Wgnu-flexible-array-initializer]`<br>(b) initialized flexible array member 'a' is here | MATCH |
| 126 | `struct S { int n; int a[]; }; ⏎ struct S s = {1, {}};` | - | W(a) 2:18, W(b) 2:18, N(c) 1:23, W(d) 2:18 | E(a) 2:18, E(b) 2:18, N(c) 1:23, E(d) 2:18 | - | - | (a) use of an empty initializer is a C23 extension `[-Wc23-extensions]`<br>(b) flexible array initialization is a GNU extension `[-Wgnu-flexible-array-initializer]`<br>(c) initialized flexible array member 'a' is here<br>(d) zero size arrays are an extension `[-Wzero-length-array]` | MATCH |
| 127 | `struct S { int n; int a[]; }; ⏎ struct S s = {1, 2, 3};` | - | W(a) 2:18, N(b) 1:23 | E(a) 2:18, N(b) 1:23 | - | - | (a) flexible array initialization is a GNU extension `[-Wgnu-flexible-array-initializer]`<br>(b) initialized flexible array member 'a' is here | MATCH |
| 128 | `struct S { int n; int a[]; }; ⏎ struct S s = {.a = {2}};` | - | W(a) 2:20, N(b) 1:23 | E(a) 2:20, N(b) 1:23 | - | - | (a) flexible array initialization is a GNU extension `[-Wgnu-flexible-array-initializer]`<br>(b) initialized flexible array member 'a' is here | MATCH |
| 129 | `struct S { int n; char a[]; }; ⏎ struct S s = {1, "ab"};` | - | W(a) 2:18, N(b) 1:24 | E(a) 2:18, N(b) 1:24 | - | - | (a) flexible array initialization is a GNU extension `[-Wgnu-flexible-array-initializer]`<br>(b) initialized flexible array member 'a' is here | MATCH |
| 130 | `struct F { int n; int a[]; }; ⏎ struct S { struct F f; }; ⏎ struct S s = {{1, {2}}};` | E(b) 3:19, N(c) 1:23 | W(a) 2:21, E(b) 3:19, N(c) 1:23 | E(a) 2:21, E(b) 3:19, N(c) 1:23 | W(a) 2:21, E(b) 3:33, N(c) 1:23 | E(b) 3:19, N(c) 1:23 | (a) 'f' may not be nested in a struct due to flexible array member `[-Wflexible-array-extensions]`<br>(b) initialization of flexible array member is not allowed<br>(c) initialized flexible array member 'a' is here | MATCH |
| 131 | `struct S { int n; int a[]; }; ⏎ int x = sizeof(struct S);` | - | - | - | - | - | - | MATCH |

### enumeration constants

| # | case | Clang default | -pedantic | -pedantic-errors | under `__extension__` (-pedantic) | system header (-pedantic) | text and flag | subc at HEAD |
|---|---|---|---|---|---|---|---|---|
| 132 | `enum E { A = 0x100000000 };` | - | W(a) 1:10 | E(a) 1:10 | - | - | (a) ISO C restricts enumerator values to range of 'int' (4294967296 is too large) `[-Wpedantic]` | MATCH |
| 133 | `enum E { A = 2147483648 };` | - | W(a) 1:10 | E(a) 1:10 | - | - | (a) ISO C restricts enumerator values to range of 'int' (2147483648 is too large) `[-Wpedantic]` | MATCH |
| 134 | `enum E { A = -2147483649 };` | - | W(a) 1:10 | E(a) 1:10 | - | - | (a) ISO C restricts enumerator values to range of 'int' (-2147483649 is too small) `[-Wpedantic]` | MATCH |
| 135 | `enum E { A = 0x80000000 };` | - | W(a) 1:10 | E(a) 1:10 | - | - | (a) ISO C restricts enumerator values to range of 'int' (2147483648 is too large) `[-Wpedantic]` | MATCH |
| 136 | `enum E { A = 0xffffffffU };` | - | W(a) 1:10 | E(a) 1:10 | - | - | (a) ISO C restricts enumerator values to range of 'int' (4294967295 is too large) `[-Wpedantic]` | MATCH |
| 137 | `enum E { A = 0xffffffffffffffffULL };` | - | W(a) 1:10 | E(a) 1:10 | - | - | (a) ISO C restricts enumerator values to range of 'int' (18446744073709551615 is too large) `[-Wpedantic]` | MATCH |
| 138 | `enum E { A = 2147483647, B };` | W(a) 1:26 | W(a) 1:26 | W(a) 1:26 | W(a) 1:40 | - | (a) overflow in enumeration value | MATCH |
| 139 | `enum E { A = 0xffffffffU, B };` | W(b) 1:27 | W(a) 1:10, W(b) 1:27 | E(a) 1:10, W(b) 1:27 | W(b) 1:41 | - | (a) ISO C restricts enumerator values to range of 'int' (4294967295 is too large) `[-Wpedantic]`<br>(b) overflow in enumeration value | MATCH |
| 140 | `enum E { A = 0x7fffffffffffffffL, B };` | W(b) 1:35 | W(a) 1:10, W(b) 1:35 | E(a) 1:10, E(b) 1:35 | W(b) 1:49 | - | (a) ISO C restricts enumerator values to range of 'int' (9223372036854775807 is too large) `[-Wpedantic]`<br>(b) incremented enumerator value 9223372036854775808 is not representable in the largest integer type `[-Wenum-too-large]` | MATCH |
| 141 | `enum E { A = 0xffffffffffffffffULL, B };` | W(b) 1:37 | W(a) 1:10, W(b) 1:37 | E(a) 1:10, E(b) 1:37 | W(b) 1:51 | - | (a) ISO C restricts enumerator values to range of 'int' (18446744073709551615 is too large) `[-Wpedantic]`<br>(b) incremented enumerator value 18446744073709551616 is not representable in the largest integer type `[-Wenum-too-large]` | MATCH |
| 142 | `enum E { A = -1, B = 0xffffffffffffffffULL };` | W(b) 1:6 | W(a) 1:18, W(b) 1:6 | E(a) 1:18, E(b) 1:6 | W(b) 1:20 | - | (a) ISO C restricts enumerator values to range of 'int' (18446744073709551615 is too large) `[-Wpedantic]`<br>(b) enumeration values exceed range of largest integer `[-Wenum-too-large]` | MATCH |
| 143 | `enum E { A = 0x100000000 }; ⏎ int s = sizeof(enum E) + sizeof(A);` | - | W(a) 1:10 | E(a) 1:10 | - | - | (a) ISO C restricts enumerator values to range of 'int' (4294967296 is too large) `[-Wpedantic]` | MATCH |
| 144 | `enum E { A = 0x100000000 }; ⏎ _Static_assert(_Generic(A, long: 1, unsigned long: 2, default: 0) == 1, "");` | E(b) 2:16 | W(a) 1:10, E(b) 2:16 | E(a) 1:10, E(b) 2:16 | W(a) 1:10, E(b) 2:30 | E(b) 2:16 | (a) ISO C restricts enumerator values to range of 'int' (4294967296 is too large) `[-Wpedantic]`<br>(b) static assertion failed due to requirement '_Generic(A, long: 1, unsigned long: 2, default: 0) == 1':  | **default, system header**: Clang error 2:16: static assertion failed due to requirement '_Generic(A, long: 1, unsigned long: 2, default: 0) == 1':  / subc error 2:16: static assertion failed due to requirement '_Generic(A, long: 1, unsigned long: 2, default: 0) == 1': ; note 2:67: expression evaluates to '2 == 1'<br>**-pedantic**: Clang warning 1:10: ISO C restricts enumerator values to range of 'int' (4294967296 is too large); error 2:16: static assertion failed due to requirement '_Generic(A, long: 1, unsigned long: 2, default: 0) == 1':  / subc warning 1:10: ISO C restricts enumerator values to range of 'int' (4294967296 is too large); error 2:16: static assertion failed due to requirement '_Generic(A, long: 1, unsigned long: 2, default: 0) == 1': ; note 2:67: expression evaluates to '2 == 1'<br>**-pedantic-errors**: Clang error 1:10: ISO C restricts enumerator values to range of 'int' (4294967296 is too large); error 2:16: static assertion failed due to requirement '_Generic(A, long: 1, unsigned long: 2, default: 0) == 1':  / subc error 1:10: ISO C restricts enumerator values to range of 'int' (4294967296 is too large); error 2:16: static assertion failed due to requirement '_Generic(A, long: 1, unsigned long: 2, default: 0) == 1': ; note 2:67: expression evaluates to '2 == 1'<br>**__extension__**: Clang warning 1:10: ISO C restricts enumerator values to range of 'int' (4294967296 is too large); error 2:30: static assertion failed due to requirement '_Generic(A, long: 1, unsigned long: 2, default: 0) == 1':  / subc warning 1:10: ISO C restricts enumerator values to range of 'int' (4294967296 is too large); error 2:30: static assertion failed due to requirement '_Generic(A, long: 1, unsigned long: 2, default: 0) == 1': ; note 2:81: expression evaluates to '2 == 1' |
| 145 | `enum E { A = 1, B = 0x100000000 };` | - | W(a) 1:17 | E(a) 1:17 | E(b) 1:17 | - | (a) ISO C restricts enumerator values to range of 'int' (4294967296 is too large) `[-Wpedantic]`<br>(b) expected identifier | MATCH |

### GNU folding

| # | case | Clang default | -pedantic | -pedantic-errors | under `__extension__` (-pedantic) | system header (-pedantic) | text and flag | subc at HEAD |
|---|---|---|---|---|---|---|---|---|
| 146 | `struct T { int a; int m; }; ⏎ int a[(unsigned long)&((struct T *)0)->m];` | W(a) 2:5 | W(a) 2:5 | E(a) 2:5 | W(a) 2:19 | - | (a) variable length array folded to constant array as an extension `[-Wgnu-folding-constant]` | MATCH |
| 147 | `struct T { int a; int m; }; ⏎ enum { A = (unsigned long)&((struct T *)0)->m };` | - | W(a) 2:12, N(b) 2:12 | E(a) 2:12, N(b) 2:12 | - | - | (a) expression is not an integer constant expression; folding it to a constant is a GNU extension `[-Wgnu-folding-constant]`<br>(b) this conversion is not allowed in a constant expression | MATCH |
| 148 | `struct T { int a; int m; }; ⏎ unsigned long x = (unsigned long)&((struct T *)0)->m;` | - | - | - | - | - | - | MATCH |
| 149 | `struct T { int a; int m; }; ⏎ struct S { int b : (unsigned long)&((struct T *)0)->m; };` | - | W(a) 2:20, N(b) 2:20 | E(a) 2:20, N(b) 2:20 | - | - | (a) expression is not an integer constant expression; folding it to a constant is a GNU extension `[-Wgnu-folding-constant]`<br>(b) this conversion is not allowed in a constant expression | MATCH |
| 150 | `struct T { int a; int m; }; ⏎ _Static_assert((unsigned long)&((struct T *)0)->m == 4, "");` | - | W(a) 2:16, N(b) 2:16 | E(a) 2:16, N(b) 2:16 | - | - | (a) expression is not an integer constant expression; folding it to a constant is a GNU extension `[-Wgnu-folding-constant]`<br>(b) this conversion is not allowed in a constant expression | MATCH |
| 151 | `struct T { int a; int m; }; ⏎ struct S { int a[(unsigned long)&((struct T *)0)->m]; };` | W(a) 2:16 | W(a) 2:16 | E(a) 2:16 | W(a) 2:30 | - | (a) variable length array folded to constant array as an extension `[-Wgnu-folding-constant]` | MATCH |
| 152 | `struct T { int a; int m; }; ⏎ _Alignas((unsigned long)&((struct T *)0)->m) int x;` | E(a) 2:10, N(b) 2:10 | E(a) 2:10, N(b) 2:10 | E(a) 2:10, N(b) 2:10 | E(a) 2:24, N(b) 2:24 | E(a) 2:10, N(b) 2:10 | (a) 'aligned' attribute requires integer constant<br>(b) this conversion is not allowed in a constant expression | MATCH |
| 153 | `struct T { int a; int m; }; ⏎ typedef int A[(unsigned long)&((struct T *)0)->m];` | W(a) 2:13 | W(a) 2:13 | E(a) 2:13 | W(a) 2:27 | - | (a) variable length array folded to constant array as an extension `[-Wgnu-folding-constant]` | MATCH |
| 154 | `int a[(int)4.0];` | - | - | - | - | - | - | MATCH |
| 155 | `int a[(int)(2.0 + 2.0)];` | W(a) 1:5 | W(a) 1:5 | E(a) 1:5 | W(a) 1:19 | - | (a) variable length array folded to constant array as an extension `[-Wgnu-folding-constant]` | MATCH |
| 156 | `enum { A = (int)(2.0 * 2) };` | - | W(a) 1:12 | E(a) 1:12 | - | - | (a) expression is not an integer constant expression; folding it to a constant is a GNU extension `[-Wgnu-folding-constant]` | MATCH |
| 157 | `static const int n = 4; ⏎ int a[n];` | W(a) 2:5 | W(a) 2:5 | E(a) 2:5 | W(a) 2:19 | - | (a) variable length array folded to constant array as an extension `[-Wgnu-folding-constant]` | MATCH |
| 158 | `static const int n = 4; ⏎ enum { A = n };` | - | W(a) 2:12 | E(a) 2:12 | - | - | (a) expression is not an integer constant expression; folding it to a constant is a GNU extension `[-Wgnu-folding-constant]` | MATCH |
| 159 | `static const int n = 4; ⏎ struct S { int a[n]; };` | W(a) 2:16 | W(a) 2:16 | E(a) 2:16 | W(a) 2:30 | - | (a) variable length array folded to constant array as an extension `[-Wgnu-folding-constant]` | MATCH |
| 160 | `int a[__builtin_strlen("abc")];` | - | - | - | - | - | - | MATCH |

### designators and initializers

| # | case | Clang default | -pedantic | -pedantic-errors | under `__extension__` (-pedantic) | system header (-pedantic) | text and flag | subc at HEAD |
|---|---|---|---|---|---|---|---|---|
| 161 | `int a[3] = { [0 ... 2] = 1 };` | - | W(a) 1:17 | E(a) 1:17 | - | - | (a) use of GNU array range extension `[-Wgnu-designator]` | MATCH |
| 162 | `struct S { int a[3]; }; ⏎ struct S s = { .a[0 ... 1] = 1 };` | - | W(a) 2:21 | E(a) 2:21 | - | - | (a) use of GNU array range extension `[-Wgnu-designator]` | MATCH |
| 163 | `struct S { int a; }; ⏎ struct S s = { a: 1 };` | W(a) 2:16 | W(a) 2:16 | E(a) 2:16 | W(a) 2:30 | - | (a) use of GNU old-style field designator extension `[-Wgnu-designator]` | MATCH |
| 164 | `int a[3] = { [1] 1 };` | W(a) 1:18 | W(a) 1:18 | E(a) 1:18 | W(a) 1:32 | - | (a) use of GNU 'missing =' extension in designator `[-Wgnu-designator]` | MATCH |
| 165 | `int a[3] = {};` | - | W(a) 1:12 | E(a) 1:12 | - | - | (a) use of an empty initializer is a C23 extension `[-Wc23-extensions]` | MATCH |
| 166 | `int x = {};` | - | W(a) 1:9 | E(a) 1:9 | - | - | (a) use of an empty initializer is a C23 extension `[-Wc23-extensions]` | MATCH |
| 167 | `int x = {1};` | - | - | - | - | - | - | MATCH |
| 168 | `int x = {{1}};` | W(a) 1:10 | W(a) 1:10 | E(a) 1:10 | W(a) 1:24 | - | (a) too many braces around scalar initializer `[-Wmany-braces-around-scalar-init]` | MATCH |
| 169 | `int a[1] = {1, 2};` | W(a) 1:16 | W(a) 1:16 | E(a) 1:16 | W(a) 1:30 | - | (a) excess elements in array initializer `[-Wexcess-initializers]` | MATCH |
| 170 | `char s[2] = "abc";` | W(a) 1:13 | W(a) 1:13 | E(a) 1:13 | W(a) 1:27 | - | (a) initializer-string for char array is too long `[-Wexcess-initializers]` | MATCH |
| 171 | `char s[3] = "abc";` | - | - | - | - | - | - | MATCH |
| 172 | `_Complex double z = {1.0, 2.0};` | - | W(a) 1:21 | E(a) 1:21 | - | - | (a) complex initialization specifying real and imaginary components is an extension `[-Wcomplex-component-init]` | MATCH |
| 173 | `int *p = (int[]){1, 2};` | - | - | - | - | - | - | MATCH |
| 174 | `struct S { int a; }; ⏎ struct S s = (struct S){1};` | - | - | - | - | - | - | MATCH |
| 175 | `int a[] = (int[]){1, 2};` | - | W(a) 1:5 | E(a) 1:5 | - | - | (a) initialization of an array of type 'int[]' from a compound literal of type 'int[2]' is a GNU extension `[-Wgnu-compound-literal-initializer]` | MATCH |
| 176 | `struct S { struct { int a; int b; }; int c; }; ⏎ struct S s = { .b = 1 };` | - | - | - | - | - | - | MATCH |
| 177 | `struct S { int a; int b; }; ⏎ struct S s = { .a = 1, .a = 2 };` | W(a) 2:29, N(b) 2:21 | W(a) 2:29, N(b) 2:21 | W(a) 2:29, N(b) 2:21 | W(a) 2:43, N(b) 2:35 | - | (a) initializer overrides prior initialization of this subobject `[-Winitializer-overrides]`<br>(b) previous initialization is here | MATCH |

### conditional with omitted operand

| # | case | Clang default | -pedantic | -pedantic-errors | under `__extension__` (-pedantic) | system header (-pedantic) | text and flag | subc at HEAD |
|---|---|---|---|---|---|---|---|---|
| 178 | `int x = 1 ?: 2;` | - | W(a) 1:12 | E(a) 1:12 | - | - | (a) use of GNU ?: conditional expression extension, omitting middle operand `[-Wgnu-conditional-omitted-operand]` | MATCH |
| 179 | `int x = (0 ?: 2);` | - | W(a) 1:13 | E(a) 1:13 | - | - | (a) use of GNU ?: conditional expression extension, omitting middle operand `[-Wgnu-conditional-omitted-operand]` | MATCH |

### __int128 and floating types

| # | case | Clang default | -pedantic | -pedantic-errors | under `__extension__` (-pedantic) | system header (-pedantic) | text and flag | subc at HEAD |
|---|---|---|---|---|---|---|---|---|
| 180 | `__int128 x;` | - | - | - | - | - | - | MATCH |
| 181 | `unsigned __int128 x;` | - | - | - | - | - | - | MATCH |
| 182 | `__int128_t x;` | - | - | - | - | - | - | MATCH |
| 183 | `__uint128_t x;` | - | - | - | - | - | - | MATCH |
| 184 | `int x = sizeof((__int128)1 << 100);` | - | - | - | - | - | - | MATCH |
| 185 | `_Float16 x;` | - | - | - | - | - | - | MATCH |
| 186 | `_Float16 x = 1.5f16;` | - | - | - | - | - | - | MATCH |
| 187 | `double x = 1.5f16;` | - | - | - | - | - | - | MATCH |
| 188 | `__fp16 x;` | - | - | - | - | - | - | **default, -pedantic, -pedantic-errors, system header**: Clang silent / subc error 1:1: unknown type name '__fp16'<br>**__extension__**: Clang silent / subc error 1:15: unknown type name '__fp16' |
| 189 | `__float128 x;` | - | - | - | - | - | - | **default, -pedantic, -pedantic-errors, system header**: Clang silent / subc error 1:1: unknown type name '__float128'<br>**__extension__**: Clang silent / subc error 1:15: unknown type name '__float128'<br>Darwin (arm64): Clang differs from Linux (default, -pedantic, -pedantic-errors, __extension__, system header): error 1:1: __float128 is not supported on this target; subc there: error 1:1: unknown type name '__float128' |
| 190 | `double x = 1.0q;` | - | - | - | - | - | - | **default, -pedantic, -pedantic-errors, system header**: Clang silent / subc error 1:12: invalid floating-point constant<br>**__extension__**: Clang silent / subc error 1:26: invalid floating-point constant |
| 191 | `double x = 1.0i;` | - | W(a) 1:12 | E(a) 1:12 | - | - | (a) imaginary constants are a GNU extension `[-Wgnu-imaginary-constant]` | **default, system header**: Clang silent / subc error 1:12: invalid floating-point constant<br>**-pedantic**: Clang warning 1:12: imaginary constants are a GNU extension / subc error 1:12: invalid floating-point constant<br>**-pedantic-errors**: Clang error 1:12: imaginary constants are a GNU extension / subc error 1:12: invalid floating-point constant<br>**__extension__**: Clang silent / subc error 1:26: invalid floating-point constant |
| 192 | `long long x = 1LL;` | - | - | - | - | - | - | MATCH |
| 193 | `double x = 0x1p3;` | - | - | - | - | - | - | MATCH |

### extra ; and empty translation unit

| # | case | Clang default | -pedantic | -pedantic-errors | under `__extension__` (-pedantic) | system header (-pedantic) | text and flag | subc at HEAD |
|---|---|---|---|---|---|---|---|---|
| 194 | `int x; ⏎ ;` | - | W(a) 2:1 | E(a) 2:1 | n/a | - | (a) extra ';' outside of a function `[-Wextra-semi]` | MATCH |
| 195 | `int x;;` | - | W(a) 1:7 | E(a) 1:7 | n/a | - | (a) extra ';' outside of a function `[-Wextra-semi]` | MATCH |
| 196 | `; ⏎ int x;` | - | W(a) 1:1 | E(a) 1:1 | n/a | - | (a) extra ';' outside of a function `[-Wextra-semi]` | MATCH |
| 197 | `void f(void) {};` | - | W(a) 1:16 | E(a) 1:16 | n/a | - | (a) extra ';' outside of a function `[-Wextra-semi]` | MATCH |
| 198 | `int x; ⏎ ;` | - | W(a) 2:1 | E(a) 2:1 | - | - | (a) extra ';' outside of a function `[-Wextra-semi]` | MATCH |
| 199 | (empty file) | - | W(a) 1:1 | E(a) 1:1 | n/a | W(a) 1:18 | (a) ISO C requires a translation unit to contain at least one declaration `[-Wempty-translation-unit]` | MATCH |
| 200 | `#define X 1` | - | W(a) 1:12 | E(a) 1:12 | n/a | W(a) 1:18 | (a) ISO C requires a translation unit to contain at least one declaration `[-Wempty-translation-unit]` | MATCH |
| 201 | `;` | - | W(a) 1:1 | E(a) 1:1 | n/a | - | (a) extra ';' outside of a function `[-Wextra-semi]` | MATCH |
| 202 | `#pragma pack(1)` | - | - | - | n/a | W(a) 1:10, N(b) 1:9 | (a) the current #pragma pack alignment value is modified in the included file `[-Wpragma-pack]`<br>(b) previous '#pragma pack' directive that modifies alignment is here | **system header**: Clang warning 1:10: the current #pragma pack alignment value is modified in the included file; note 1:9: previous '#pragma pack' directive that modifies alignment is here / subc silent |

### _Static_assert

| # | case | Clang default | -pedantic | -pedantic-errors | under `__extension__` (-pedantic) | system header (-pedantic) | text and flag | subc at HEAD |
|---|---|---|---|---|---|---|---|---|
| 203 | `_Static_assert(1);` | W(a) 1:17 | W(a) 1:17 | E(a) 1:17 | W(a) 1:31 | - | (a) '_Static_assert' with no message is a C23 extension `[-Wc23-extensions]` | MATCH |
| 204 | `struct S { _Static_assert(1); int a; };` | W(a) 1:28 | W(a) 1:28 | E(a) 1:28 | E(b) 1:26, E(c) 1:26, E(d) 1:25 | - | (a) '_Static_assert' with no message is a C23 extension `[-Wc23-extensions]`<br>(b) type name requires a specifier or qualifier<br>(c) expected member name or ';' after declaration specifiers<br>(d) expected ';' at end of declaration list | MATCH |
| 205 | `_Static_assert(1, L"x");` | W(a) 1:19 | W(a) 1:19 | W(a) 1:19 | W(a) 1:33 | - | (a) encoding prefix 'L' on an unevaluated string literal has no effect `[-Winvalid-unevaluated-string]` | MATCH |
| 206 | `_Static_assert(0);` | W(a) 1:17, E(b) 1:16 | W(a) 1:17, E(b) 1:16 | E(a) 1:17, E(b) 1:16 | W(a) 1:31, E(b) 1:30 | E(b) 1:16 | (a) '_Static_assert' with no message is a C23 extension `[-Wc23-extensions]`<br>(b) static assertion failed | MATCH |

### _Complex

| # | case | Clang default | -pedantic | -pedantic-errors | under `__extension__` (-pedantic) | system header (-pedantic) | text and flag | subc at HEAD |
|---|---|---|---|---|---|---|---|---|
| 207 | `_Complex int x;` | - | W(a) 1:10 | E(a) 1:10 | - | - | (a) complex integer types are a GNU extension `[-Wgnu-complex-integer]` | MATCH |
| 208 | `_Complex char x;` | - | W(a) 1:10 | E(a) 1:10 | - | - | (a) complex integer types are a GNU extension `[-Wgnu-complex-integer]` | MATCH |
| 209 | `_Complex unsigned long x;` | - | W(a) no-loc | E(a) no-loc | - | W(a) no-loc | (a) complex integer types are a GNU extension `[-Wgnu-complex-integer]` | **-pedantic, system header**: Clang warning (no location): complex integer types are a GNU extension / subc silent<br>**-pedantic-errors**: Clang error (no location): complex integer types are a GNU extension / subc silent |
| 210 | `_Complex x;` | W(a) 1:1 | W(a) 1:1 | E(b) 1:1 | W(a) 1:15 | - | (a) plain '_Complex' requires a type specifier; assuming '_Complex double'<br>(b) plain '_Complex' requires a type specifier; assuming '_Complex double' `[-Werror]` | MATCH |
| 211 | `_Complex long x;` | - | W(a) no-loc | E(a) no-loc | - | W(a) no-loc | (a) complex integer types are a GNU extension `[-Wgnu-complex-integer]` | **-pedantic, system header**: Clang warning (no location): complex integer types are a GNU extension / subc silent<br>**-pedantic-errors**: Clang error (no location): complex integer types are a GNU extension / subc silent |
| 212 | `__complex__ double x;` | - | - | - | - | - | - | **default, -pedantic, -pedantic-errors, system header**: Clang silent / subc error 1:1: unknown type name '__complex__'<br>**__extension__**: Clang silent / subc error 1:15: unknown type name '__complex__' |
| 213 | `_Complex double z = ~(_Complex double){1};` | - | W(a) 1:21 | E(a) 1:21 | - | - | (a) ISO C does not support '~' for complex conjugation of '_Complex double' `[-Wpedantic]` | **default, system header**: Clang silent / subc error 1:21: initializer element is not a compile-time constant<br>**-pedantic**: Clang warning 1:21: ISO C does not support '~' for complex conjugation of '_Complex double' / subc warning 1:21: ISO C does not support '~' for complex conjugation of '_Complex double'; error 1:21: initializer element is not a compile-time constant<br>**-pedantic-errors**: Clang error 1:21: ISO C does not support '~' for complex conjugation of '_Complex double' / subc error 1:21: ISO C does not support '~' for complex conjugation of '_Complex double'; error 1:21: initializer element is not a compile-time constant<br>**__extension__**: Clang silent / subc error 1:35: initializer element is not a compile-time constant |
| 214 | `int x = sizeof(__real__ 1);` | - | - | - | - | - | - | **default, -pedantic, -pedantic-errors, system header**: Clang silent / subc error 1:16: use of undeclared identifier '__real__'<br>**__extension__**: Clang silent / subc error 1:30: use of undeclared identifier '__real__' |
| 215 | `_Complex double x = 1.0iF;` | - | W(a) 1:21 | E(a) 1:21 | - | - | (a) imaginary constants are a GNU extension `[-Wgnu-imaginary-constant]` | **default, system header**: Clang silent / subc error 1:21: invalid floating-point constant<br>**-pedantic**: Clang warning 1:21: imaginary constants are a GNU extension / subc error 1:21: invalid floating-point constant<br>**-pedantic-errors**: Clang error 1:21: imaginary constants are a GNU extension / subc error 1:21: invalid floating-point constant<br>**__extension__**: Clang silent / subc error 1:35: invalid floating-point constant |

### offsetof

| # | case | Clang default | -pedantic | -pedantic-errors | under `__extension__` (-pedantic) | system header (-pedantic) | text and flag | subc at HEAD |
|---|---|---|---|---|---|---|---|---|
| 216 | `struct T { int n; int a[4]; }; ⏎ int x = __builtin_offsetof(struct T, a[2]);` | - | - | - | - | - | - | MATCH |
| 217 | `struct T { int n; int a[4]; }; ⏎ int i; ⏎ int x = sizeof(char[__builtin_offsetof(struct T, a[i])]);` | E(a) 3:9 | E(a) 3:9 | E(a) 3:9 | E(a) 3:23 | E(a) 3:9 | (a) initializer element is not a compile-time constant | MATCH |
| 218 | `struct T { int n; int a[4]; }; ⏎ int i; ⏎ int x = __builtin_offsetof(struct T, a[i]);` | E(a) 3:9 | E(a) 3:9 | E(a) 3:9 | E(a) 3:23 | E(a) 3:9 | (a) initializer element is not a compile-time constant | MATCH |
| 219 | `struct T { int n; int a[4]; }; ⏎ static const int i = 1; ⏎ int x[__builtin_offsetof(struct T, a[i])];` | - | - | - | - | - | - | **default, -pedantic**: Clang silent / subc warning 3:5: variable length array folded to constant array as an extension<br>**-pedantic-errors**: Clang silent / subc error 3:5: variable length array folded to constant array as an extension<br>**__extension__**: Clang silent / subc warning 3:19: variable length array folded to constant array as an extension |
| 220 | `int x = __builtin_offsetof(struct U { int a; int b; }, b);` | - | W(a) 1:35 | E(a) 1:35 | - | - | (a) defining a type within '__builtin_offsetof' is a Clang extension `[-Wgnu-offsetof-extensions]` | MATCH |
| 221 | `struct T { int n; int a[4]; }; ⏎ int x = __builtin_offsetof(struct T, a[10]);` | - | - | - | - | - | - | MATCH |

### anonymous members

| # | case | Clang default | -pedantic | -pedantic-errors | under `__extension__` (-pedantic) | system header (-pedantic) | text and flag | subc at HEAD |
|---|---|---|---|---|---|---|---|---|
| 222 | `struct S { struct { int a; }; union { int b; long c; }; };` | - | - | - | - | - | - | MATCH |
| 223 | `struct T { int a; }; ⏎ struct S { struct T; int b; };` | W(a) 2:12 | W(a) 2:12 | E(a) 2:12 | W(a) 2:26 | - | (a) declaration does not declare anything `[-Wmissing-declarations]` | MATCH |
| 224 | `struct S { struct T { int a; }; int b; };` | W(a) 1:12 | W(a) 1:12 | E(a) 1:12 | W(a) 1:26 | - | (a) declaration does not declare anything `[-Wmissing-declarations]` | MATCH |
| 225 | `typedef struct { int a; } T; ⏎ struct S { T; int b; };` | W(a) 2:12 | W(a) 2:12 | E(a) 2:12 | W(a) 2:26 | - | (a) declaration does not declare anything `[-Wmissing-declarations]` | MATCH |

### redeclarations and tags

| # | case | Clang default | -pedantic | -pedantic-errors | under `__extension__` (-pedantic) | system header (-pedantic) | text and flag | subc at HEAD |
|---|---|---|---|---|---|---|---|---|
| 226 | `typedef int T; ⏎ typedef int T;` | - | - | - | - | - | - | MATCH |
| 227 | `enum E;` | - | W(a) 1:6 | E(a) 1:6 | - | - | (a) ISO C forbids forward references to 'enum' types `[-Wpedantic]` | MATCH |
| 228 | `enum E *p;` | - | W(a) 1:6 | E(a) 1:6 | - | - | (a) ISO C forbids forward references to 'enum' types `[-Wpedantic]` | MATCH |
| 229 | `enum E { A }; ⏎ enum E;` | - | W(a) 2:6, N(b) 1:6 | E(a) 2:6, N(b) 1:6 | - | - | (a) redeclaration of already-defined enum 'E' is a GNU extension `[-Wgnu-redeclared-enum]`<br>(b) previous definition is here | MATCH |
| 230 | `enum E : int { A };` | - | W(a) 1:8 | E(a) 1:8 | - | - | (a) enumeration types with a fixed underlying type are a Clang extension `[-Wfixed-enum-extension]` | MATCH |
| 231 | `typedef unsigned long u64; ⏎ enum E : u64 { A };` | - | W(a) 2:8 | E(a) 2:8 | - | - | (a) enumeration types with a fixed underlying type are a Clang extension `[-Wfixed-enum-extension]` | MATCH |
| 232 | `enum E : int;` | - | W(a) 1:8 | E(a) 1:8 | - | - | (a) enumeration types with a fixed underlying type are a Clang extension `[-Wfixed-enum-extension]` | MATCH |
| 233 | `enum E : int x;` | E(b) 1:8 | W(a) 1:8, E(b) 1:8 | E(a) 1:8, E(b) 1:8 | E(b) 1:22 | - | (a) enumeration types with a fixed underlying type are a Clang extension `[-Wfixed-enum-extension]`<br>(b) non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators? `[-Welaborated-enum-base]` | MATCH |
| 234 | `enum { A, };` | - | - | - | - | - | - | MATCH |
| 235 | `int;` | W(a) 1:1 | W(a) 1:1 | E(a) 1:1 | W(a) 1:15 | - | (a) declaration does not declare anything `[-Wmissing-declarations]` | MATCH |
| 236 | `typedef int;` | W(a) 1:1 | W(a) 1:1 | E(a) 1:1 | W(a) 1:15 | - | (a) typedef requires a name `[-Wmissing-declarations]` | MATCH |
| 237 | `static struct S { int a; };` | W(a) 1:1 | W(a) 1:1 | W(a) 1:1 | W(a) 1:15 | - | (a) 'static' ignored on this declaration `[-Wmissing-declarations]` | MATCH |
| 238 | `const struct S { int a; };` | W(a) 1:1 | W(a) 1:1 | W(a) 1:1 | W(a) 1:15 | - | (a) 'const' ignored on this declaration `[-Wmissing-declarations]` | MATCH |

### void and function pointer arithmetic

| # | case | Clang default | -pedantic | -pedantic-errors | under `__extension__` (-pedantic) | system header (-pedantic) | text and flag | subc at HEAD |
|---|---|---|---|---|---|---|---|---|
| 239 | `extern char c; ⏎ void *p = (void *)&c + 1;` | - | W(a) 2:22 | E(a) 2:22 | - | - | (a) arithmetic on a pointer to void is a GNU extension `[-Wgnu-pointer-arith]` | MATCH |
| 240 | `extern char c; ⏎ void *p = (void *)&c - 1;` | - | W(a) 2:22 | E(a) 2:22 | - | - | (a) arithmetic on a pointer to void is a GNU extension `[-Wgnu-pointer-arith]` | MATCH |
| 241 | `extern char c[2]; ⏎ long p = (void *)&c[1] - (void *)&c[0];` | - | W(a) 2:24 | E(a) 2:24 | - | - | (a) arithmetic on pointers to void is a GNU extension `[-Wgnu-pointer-arith]` | MATCH |
| 242 | `void f(void); ⏎ void *p = (void *)0; int x = sizeof(f + 1);` | - | W(a) 2:39 | E(a) 2:39 | W(a) 2:53 | - | (a) arithmetic on a pointer to the function type 'void (void)' is a GNU extension `[-Wgnu-pointer-arith]` | MATCH |
| 243 | `void *v; ⏎ int x = sizeof(&v[1]);` | - | W(a) 2:18, W(b) 2:16 | E(a) 2:18, E(b) 2:16 | - | - | (a) subscript of a pointer to void is a GNU extension `[-Wgnu-pointer-arith]`<br>(b) ISO C forbids taking the address of an expression of type 'void' `[-Wpedantic]` | MATCH |
| 244 | `void *v; ⏎ int x = sizeof(v++);` | W(b) 2:15 | W(a) 2:17, W(b) 2:15 | E(a) 2:17, W(b) 2:15 | W(b) 2:29 | - | (a) arithmetic on a pointer to void is a GNU extension `[-Wgnu-pointer-arith]`<br>(b) expression with side effects has no effect in an unevaluated context `[-Wunevaluated-expression]` | MATCH |
| 245 | `int x = sizeof(void);` | - | W(a) 1:9 | E(a) 1:9 | - | - | (a) invalid application of 'sizeof' to a void type `[-Wpointer-arith]` | MATCH |
| 246 | `int x = _Alignof(void);` | - | W(a) 1:9 | E(a) 1:9 | - | - | (a) invalid application of 'alignof' to a void type `[-Wpointer-arith]` | MATCH |
| 247 | `void f(void); ⏎ int x = sizeof(f);` | - | W(a) 2:15 | E(a) 2:15 | - | - | (a) invalid application of 'sizeof' to a function type `[-Wpointer-arith]` | MATCH |
| 248 | `void f(void); ⏎ int x = __alignof__(f);` | - | W(a) 2:20 | E(a) 2:20 | - | - | (a) invalid application of '__alignof' to a function type `[-Wpointer-arith]` | MATCH |
| 249 | `int x = sizeof(int(void));` | - | W(a) 1:9 | E(a) 1:9 | - | - | (a) invalid application of 'sizeof' to a function type `[-Wpointer-arith]` | MATCH |
| 250 | `void *v; ⏎ int x = sizeof(&*v);` | - | - | - | - | - | - | MATCH |
| 251 | `void *v; ⏎ int x = sizeof((*v, 1));` | - | - | - | - | - | - | MATCH |
| 252 | `extern void v; ⏎ void *p = &v;` | - | W(a) 2:11 | E(a) 2:11 | - | - | (a) ISO C forbids taking the address of an expression of type 'void' `[-Wpedantic]` | MATCH |
| 253 | `char *p = (char *)0 + 4;` | - | W(a) 1:21 | E(a) 1:21 | - | - | (a) arithmetic on a null pointer treated as a cast from integer to pointer is a GNU extension `[-Wgnu-null-pointer-arithmetic]` | MATCH |

### casts

| # | case | Clang default | -pedantic | -pedantic-errors | under `__extension__` (-pedantic) | system header (-pedantic) | text and flag | subc at HEAD |
|---|---|---|---|---|---|---|---|---|
| 254 | `union U { int a; float f; }; ⏎ int x = sizeof((union U)1);` | - | W(a) 2:16 | E(a) 2:16 | - | - | (a) cast to union type is a GNU extension `[-Wgnu-union-cast]` | MATCH |
| 255 | `struct S { int a; } s; ⏎ int x = sizeof((struct S)s);` | - | W(a) 2:16 | E(a) 2:16 | - | - | (a) C99 forbids casting nonscalar type 'struct S' to the same type `[-Wpedantic]` | MATCH |
| 256 | `union U { int a; float f; } u; ⏎ int x = sizeof((union U)u);` | - | W(a) 2:16 | E(a) 2:16 | - | - | (a) C99 forbids casting nonscalar type 'union U' to the same type `[-Wpedantic]` | MATCH |

### statement expressions, Generic, builtins

| # | case | Clang default | -pedantic | -pedantic-errors | under `__extension__` (-pedantic) | system header (-pedantic) | text and flag | subc at HEAD |
|---|---|---|---|---|---|---|---|---|
| 257 | `int x = ({ 1; });` | E(b) 1:9 | W(a) 1:10, E(b) 1:9 | E(a) 1:10, E(b) 1:9 | E(b) 1:23 | E(b) 1:9 | (a) use of GNU statement expression extension `[-Wgnu-statement-expression]`<br>(b) statement expression not allowed at file scope | MATCH |
| 258 | `int x = sizeof(({ 1; }));` | E(b) 1:16 | W(a) 1:17, E(b) 1:16 | E(a) 1:17, E(b) 1:16 | E(b) 1:30 | E(b) 1:16 | (a) use of GNU statement expression extension `[-Wgnu-statement-expression]`<br>(b) statement expression not allowed at file scope | MATCH |
| 259 | `int x = _Generic(int, int: 1, default: 2);` | - | W(a) 1:18 | E(a) 1:18 | - | - | (a) passing a type argument as the first operand to '_Generic' is a Clang extension `[-Wgeneric-type-extension]` | MATCH |
| 260 | `int x = __builtin_types_compatible_p(int, long);` | - | - | - | - | - | - | MATCH |
| 261 | `int x = __builtin_choose_expr(1, 2, 3);` | - | - | - | - | - | - | MATCH |
| 262 | `int x = sizeof(f());` | E(a) 1:16 | E(a) 1:16 | E(a) 1:16 | E(a) 1:30 | - | (a) call to undeclared function 'f'; ISO C99 and later do not support implicit function declarations `[-Wimplicit-function-declaration]` | MATCH |
| 263 | `int x = __builtin_nosuch(1);` | E(a) 1:9, E(b) 1:9 | E(a) 1:9, E(b) 1:9 | E(a) 1:9, E(b) 1:9 | E(a) 1:23, E(b) 1:23 | E(b) 1:9 | (a) use of unknown builtin '__builtin_nosuch' `[-Wimplicit-function-declaration]`<br>(b) initializer element is not a compile-time constant | MATCH |
| 264 | `const char *p = __func__;` | W(a) 1:17 | W(a) 1:17 | W(a) 1:17 | W(a) 1:31 | - | (a) predefined identifier is only valid inside function `[-Wpredefined-identifier-outside-function]` | MATCH |
| 265 | `const char *p = __PRETTY_FUNCTION__;` | W(a) 1:17 | W(a) 1:17 | W(a) 1:17 | W(a) 1:31 | - | (a) predefined identifier is only valid inside function `[-Wpredefined-identifier-outside-function]` | MATCH |

### other declaration extensions

| # | case | Clang default | -pedantic | -pedantic-errors | under `__extension__` (-pedantic) | system header (-pedantic) | text and flag | subc at HEAD |
|---|---|---|---|---|---|---|---|---|
| 266 | `static static int x;` | W(a) 1:8 | W(a) 1:8 | E(a) 1:8 | W(a) 1:22 | - | (a) duplicate 'static' declaration specifier `[-Wduplicate-decl-specifier]` | MATCH |
| 267 | `signed signed x;` | W(a) 1:8 | W(a) 1:8 | E(a) 1:8 | W(a) 1:22 | - | (a) duplicate 'signed' declaration specifier `[-Wduplicate-decl-specifier]` | MATCH |
| 268 | `const const int x;` | W(a) 1:7 | W(a) 1:7 | W(a) 1:7 | W(a) 1:21 | - | (a) duplicate 'const' declaration specifier `[-Wduplicate-decl-specifier]` | MATCH |
| 269 | `x = 1;` | E(a) 1:1 | E(a) 1:1 | E(a) 1:1 | E(a) 1:15 | - | (a) type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int `[-Wimplicit-int]` | MATCH |
| 270 | `f(void);` | E(a) 1:1 | E(a) 1:1 | E(a) 1:1 | E(a) 1:15 | - | (a) type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int `[-Wimplicit-int]` | MATCH |
| 271 | `void f();` | - | W(a) 1:7 | E(a) 1:7 | - | - | (a) a function declaration without a prototype is deprecated in all versions of C `[-Wstrict-prototypes]` | MATCH |
| 272 | `void f(...);` | E(a) 1:8 | E(a) 1:8 | E(a) 1:8 | E(a) 1:22 | E(a) 1:8 | (a) ISO C requires a named parameter before '...' | MATCH |
| 273 | `void f(int) {}` | W(a) 1:11 | W(a) 1:11 | E(a) 1:11 | W(a) 1:25 | - | (a) omitting the parameter name in a function definition is a C23 extension `[-Wc23-extensions]` | MATCH |
| 274 | `const void f(void) {}` | W(a) 1:13 | W(a) 1:13 | E(a) 1:13 | W(a) 1:27 | - | (a) function cannot return qualified void type 'const void' `[-Wqualified-void-return-type]` | MATCH |
| 275 | `void f(int a[static 3]);` | - | - | - | - | - | - | MATCH |
| 276 | `_Noreturn int main(void);` | W(a) 1:1, N(b) 1:1 | W(a) 1:1, N(b) 1:1 | E(a) 1:1, N(b) 1:1 | W(a) 1:15, N(b) 1:15 | - | (a) 'main' is not allowed to be declared _Noreturn `[-Wmain]`<br>(b) remove '_Noreturn' | MATCH |
| 277 | `int main(int c, ...);` | W(a) 1:5, W(b) 1:5 | W(a) 1:5, W(b) 1:5 | E(a) 1:5, W(b) 1:5 | W(a) 1:19, W(b) 1:19 | - | (a) 'main' is not allowed to be declared variadic `[-Wmain]`<br>(b) only one parameter on 'main' declaration `[-Wmain]` | MATCH |
| 278 | `static struct S s; ⏎ struct S { int a; };` | W(a) 1:17, N(b) 1:15 | W(a) 1:17, N(b) 1:15 | E(a) 1:17, N(b) 1:15 | W(a) 1:31, N(b) 1:29 | - | (a) tentative definition of variable with internal linkage has incomplete non-array type 'struct S' `[-Wtentative-definition-incomplete-type]`<br>(b) forward declaration of 'struct S' | MATCH |
| 279 | `int x$y;` | - | W(a) 1:6 | E(a) 1:6 | - | - | (a) '$' in identifier `[-Wdollar-in-identifier-extension]` | **default, system header**: Clang silent / subc error 1:6: stray '$' in program; error 1:6: expected ';' after top level declarator<br>**-pedantic**: Clang warning 1:6: '$' in identifier / subc error 1:6: stray '$' in program; error 1:6: expected ';' after top level declarator<br>**-pedantic-errors**: Clang error 1:6: '$' in identifier / subc error 1:6: stray '$' in program; error 1:6: expected ';' after top level declarator<br>**__extension__**: Clang silent / subc error 1:20: stray '$' in program; error 1:20: expected ';' after top level declarator |
| 280 | `int * _Nonnull p;` | - | W(a) 1:7 | E(a) 1:7 | - | - | (a) type nullability specifier '_Nonnull' is a Clang extension `[-Wnullability-extension]` | **default, system header**: Clang silent / subc error 1:15: expected ';' after top level declarator<br>**-pedantic**: Clang warning 1:7: type nullability specifier '_Nonnull' is a Clang extension / subc error 1:15: expected ';' after top level declarator<br>**-pedantic-errors**: Clang error 1:7: type nullability specifier '_Nonnull' is a Clang extension / subc error 1:15: expected ';' after top level declarator<br>**__extension__**: Clang silent / subc error 1:29: expected ';' after top level declarator |
| 281 | `int * _Nullable p;` | - | W(a) 1:7 | E(a) 1:7 | - | - | (a) type nullability specifier '_Nullable' is a Clang extension `[-Wnullability-extension]` | **default, system header**: Clang silent / subc error 1:16: expected ';' after top level declarator<br>**-pedantic**: Clang warning 1:7: type nullability specifier '_Nullable' is a Clang extension / subc error 1:16: expected ';' after top level declarator<br>**-pedantic-errors**: Clang error 1:7: type nullability specifier '_Nullable' is a Clang extension / subc error 1:16: expected ';' after top level declarator<br>**__extension__**: Clang silent / subc error 1:30: expected ';' after top level declarator |
| 282 | `struct S { char c : 3; long long l : 3; };` | - | - | - | - | - | - | MATCH |

### conversion and comparison extensions

| # | case | Clang default | -pedantic | -pedantic-errors | under `__extension__` (-pedantic) | system header (-pedantic) | text and flag | subc at HEAD |
|---|---|---|---|---|---|---|---|---|
| 283 | `extern long l; ⏎ int *p = &l;` | W(a) 2:6 | W(a) 2:6 | E(a) 2:6 | W(a) 2:20 | - | (a) incompatible pointer types initializing 'int *' with an expression of type 'long *' `[-Wincompatible-pointer-types]` | MATCH |
| 284 | `extern const int ci; ⏎ int *p = &ci;` | W(a) 2:6 | W(a) 2:6 | E(a) 2:6 | W(a) 2:20 | - | (a) initializing 'int *' with an expression of type 'const int *' discards qualifiers `[-Wincompatible-pointer-types-discards-qualifiers]` | MATCH |
| 285 | `extern const int *cp; ⏎ int **p = &cp;` | W(a) 2:7 | W(a) 2:7 | E(a) 2:7 | W(a) 2:21 | - | (a) initializing 'int **' with an expression of type 'const int **' discards qualifiers in nested pointer types `[-Wincompatible-pointer-types-discards-qualifiers]` | MATCH |
| 286 | `extern unsigned u; ⏎ int *p = &u;` | W(a) 2:6 | W(a) 2:6 | E(a) 2:6 | W(a) 2:20 | - | (a) initializing 'int *' with an expression of type 'unsigned int *' converts between pointers to integer types with different sign `[-Wpointer-sign]` | MATCH |
| 287 | `void f(void); ⏎ void *p = f;` | - | W(a) 2:7 | E(a) 2:7 | - | - | (a) initializing 'void *' with an expression of type 'void (void)' converts between void pointer and function pointer `[-Wpedantic]` | MATCH |
| 288 | `extern void *v; ⏎ void (*p)(void) = (void *)0; ⏎ int x = sizeof(p = v);` | W(b) 3:15 | W(a) 3:18, W(b) 3:15 | E(a) 3:18, W(b) 3:15 | W(a) 3:18, W(b) 3:15 | - | (a) assigning to 'void (*)(void)' from 'void *' converts between void pointer and function pointer `[-Wpedantic]`<br>(b) expression with side effects has no effect in an unevaluated context `[-Wunevaluated-expression]` | MATCH |
| 289 | `int *p = 1;` | E(a) 1:6 | E(a) 1:6 | E(a) 1:6 | E(a) 1:20 | - | (a) incompatible integer to pointer conversion initializing 'int *' with an expression of type 'int' `[-Wint-conversion]` | MATCH |
| 290 | `extern int i; ⏎ long x = (long)&i; int y = sizeof(y = &i);` | E(a) 2:37, W(b) 2:34 | E(a) 2:37, W(b) 2:34 | E(a) 2:37, W(b) 2:34 | E(a) 2:51, W(b) 2:48 | - | (a) incompatible pointer to integer conversion assigning to 'int' from 'int *'; remove & `[-Wint-conversion]`<br>(b) expression with side effects has no effect in an unevaluated context `[-Wunevaluated-expression]` | MATCH |
| 291 | `void f(int); ⏎ void (*p)(void) = f;` | E(a) 2:8 | E(a) 2:8 | E(a) 2:8 | E(a) 2:22 | - | (a) incompatible function pointer types initializing 'void (*)(void)' with an expression of type 'void (int)' `[-Wincompatible-function-pointer-types]` | MATCH |
| 292 | `extern int i; extern long l; ⏎ int x = sizeof(&i == &l);` | W(a) 2:19 | W(a) 2:19 | E(a) 2:19 | W(a) 2:33 | - | (a) comparison of distinct pointer types ('int *' and 'long *') `[-Wcompare-distinct-pointer-types]` | MATCH |
| 293 | `extern int i; ⏎ int x = sizeof(&i == 1);` | W(a) 2:19 | W(a) 2:19 | E(a) 2:19 | W(a) 2:33 | - | (a) comparison between pointer and integer ('int *' and 'int') `[-Wpointer-integer-compare]` | MATCH |
| 294 | `extern int i; ⏎ int x = sizeof(&i < 1);` | W(a) 2:19 | W(a) 2:19 | E(b) 2:19 | W(a) 2:33 | - | (a) ordered comparison between pointer and integer ('int *' and 'int')<br>(b) ordered comparison between pointer and integer ('int *' and 'int') `[-Werror]` | MATCH |
| 295 | `extern int i; ⏎ int x = sizeof(&i < 0);` | - | W(a) 2:19 | E(a) 2:19 | - | - | (a) ordered comparison between pointer and zero ('int *' and 'int') is an extension `[-Wpedantic]` | MATCH |
| 296 | `void f(void); void g(void); ⏎ int x = sizeof(f < g);` | W(a) 2:18 | W(a) 2:18 | E(a) 2:18 | W(a) 2:32 | - | (a) ordered comparison of function pointers ('void (*)(void)' and 'void (*)(void)') `[-Wordered-compare-function-pointers]` | MATCH |
| 297 | `void f(void); extern void *v; ⏎ int x = sizeof(f == v);` | - | W(a) 2:18 | E(a) 2:18 | - | - | (a) equality comparison between function pointer and void pointer ('void (*)(void)' and 'void *') `[-Wpedantic]` | MATCH |
| 298 | `extern int *i; extern long *l; ⏎ int x = sizeof(1 ? i : l);` | W(a) 2:18 | W(a) 2:18 | E(a) 2:18 | W(a) 2:32 | - | (a) pointer type mismatch ('int *' and 'long *') `[-Wpointer-type-mismatch]` | MATCH |
| 299 | `extern int *i; ⏎ int x = sizeof(1 ? i : 1);` | W(a) 2:18 | W(a) 2:18 | E(a) 2:18 | W(a) 2:32 | - | (a) pointer/integer type mismatch in conditional expression ('int *' and 'int') `[-Wconditional-type-mismatch]` | MATCH |
| 300 | `int x = sizeof(1 ? (void)0 : 1);` | - | W(a) 1:20, W(b) 1:15 | E(a) 1:20, E(b) 1:15 | - | - | (a) C99 forbids conditional expressions with only one void side `[-Wpedantic]`<br>(b) invalid application of 'sizeof' to a void type `[-Wpointer-arith]` | MATCH |

### further forms used by the system headers, and __extension__ before an expression

| # | case | Clang default | -pedantic | -pedantic-errors | under `__extension__` (-pedantic) | system header (-pedantic) | text and flag | subc at HEAD |
|---|---|---|---|---|---|---|---|---|
| 301 | `__private_extern__ int x;` | W(a) 1:24, N(b) 1:24 | W(a) 1:24, N(b) 1:24 | W(a) 1:24, N(b) 1:24 | W(a) 1:38, N(b) 1:38 | - | (a) use of __private_extern__ on a declaration may not produce external symbol private to the linkage unit and is deprecated `[-Wprivate-extern]`<br>(b) use __attribute__((visibility("hidden"))) attribute instead | **default, -pedantic, -pedantic-errors**: Clang warning 1:24: use of __private_extern__ on a declaration may not produce external symbol private to the linkage unit and is deprecated; note 1:24: use __attribute__((visibility("hidden"))) attribute instead / subc error 1:1: unknown type name '__private_extern__'<br>**__extension__**: Clang warning 1:38: use of __private_extern__ on a declaration may not produce external symbol private to the linkage unit and is deprecated; note 1:38: use __attribute__((visibility("hidden"))) attribute instead / subc error 1:15: unknown type name '__private_extern__'<br>**system header**: Clang silent / subc error 1:1: unknown type name '__private_extern__' |
| 302 | `int * _Null_unspecified p;` | - | W(a) 1:7 | E(a) 1:7 | - | - | (a) type nullability specifier '_Null_unspecified' is a Clang extension `[-Wnullability-extension]` | **default, system header**: Clang silent / subc error 1:24: expected ';' after top level declarator<br>**-pedantic**: Clang warning 1:7: type nullability specifier '_Null_unspecified' is a Clang extension / subc error 1:24: expected ';' after top level declarator<br>**-pedantic-errors**: Clang error 1:7: type nullability specifier '_Null_unspecified' is a Clang extension / subc error 1:24: expected ';' after top level declarator<br>**__extension__**: Clang silent / subc error 1:38: expected ';' after top level declarator |
| 303 | `void __attribute__((overloadable)) f(...);` | - | - | - | - | - | - | MATCH |
| 304 | `int __attribute__((overloadable)) f(int); ⏎ int __attribute__((overloadable)) f(long);` | - | - | - | - | - | - | MATCH |
| 305 | `typedef union { int *p; long *q; } U __attribute__((__transparent_union__));` | - | - | - | - | - | - | MATCH |
| 306 | `typedef int T __attribute__((__mode__(__QI__)));` | - | - | - | - | - | - | MATCH |
| 307 | `int x = __extension__ 0b111;` | - | - | - | n/a | - | - | MATCH |
| 308 | `int x = __extension__ (1 ?: 2);` | - | - | - | n/a | - | - | MATCH |
| 309 | `int y; int x = __extension__ _Alignof(y);` | W(a) 1:30 | W(a) 1:30 | E(a) 1:30 | n/a | - | (a) '_Alignof' applied to an expression is a GNU extension `[-Wgnu-alignof-expression]` | MATCH |
| 310 | `int x = __extension__ sizeof(void);` | - | - | - | n/a | - | - | MATCH |
| 311 | `int x = __extension__ sizeof(int[0]);` | - | - | - | n/a | - | - | MATCH |
| 312 | `extern char c; void *p = __extension__ ((void *)&c + 1);` | - | - | - | n/a | - | - | MATCH |
| 313 | `int x = __extension__ ({ 1; });` | E(a) 1:23 | E(a) 1:23 | E(a) 1:23 | n/a | E(a) 1:23 | (a) statement expression not allowed at file scope | MATCH |
| 314 | `struct T { int a; int m; }; ⏎ enum { A = __extension__ (unsigned long)&((struct T *)0)->m };` | - | W(a) 2:12, N(b) 2:26 | E(a) 2:12, N(b) 2:26 | n/a | - | (a) expression is not an integer constant expression; folding it to a constant is a GNU extension `[-Wgnu-folding-constant]`<br>(b) this conversion is not allowed in a constant expression | MATCH |
| 315 | `struct S { int a; }; __extension__ struct S s = { a: 1 };` | W(a) 1:51 | W(a) 1:51 | E(a) 1:51 | n/a | - | (a) use of GNU old-style field designator extension `[-Wgnu-designator]` | MATCH |

### indirection on void and complex integer operators

| # | case | Clang default | -pedantic | -pedantic-errors | under `__extension__` (-pedantic) | system header (-pedantic) | text and flag | subc at HEAD |
|---|---|---|---|---|---|---|---|---|
| 316 | `extern void *v; ⏎ void *p = &*v;` | E(a) 2:11 | E(a) 2:11 | E(a) 2:11 | E(a) 2:25 | E(a) 2:11 | (a) initializer element is not a compile-time constant | MATCH |
| 317 | `extern void *v; ⏎ int x = sizeof((*v));` | - | W(a) 2:15 | E(a) 2:15 | - | - | (a) invalid application of 'sizeof' to a void type `[-Wpointer-arith]` | MATCH |
| 318 | `extern _Complex int z; ⏎ int x = sizeof(++z);` | W(c) 2:15 | W(a) 1:17, W(b) 2:16, W(c) 2:15 | E(a) 1:17, E(b) 2:16, W(c) 2:15 | W(a) 1:17, W(c) 2:29 | - | (a) complex integer types are a GNU extension `[-Wgnu-complex-integer]`<br>(b) ISO C does not support '++'/'--' on complex integer type '_Complex int' `[-Wpedantic]`<br>(c) expression with side effects has no effect in an unevaluated context `[-Wunevaluated-expression]` | MATCH |
| 319 | `extern _Complex int z; ⏎ int x = sizeof(~z);` | - | W(a) 1:17, W(b) 2:16 | E(a) 1:17, E(b) 2:16 | W(a) 1:17 | - | (a) complex integer types are a GNU extension `[-Wgnu-complex-integer]`<br>(b) ISO C does not support '~' for complex conjugation of '_Complex int' `[-Wpedantic]` | MATCH |

## Where the headers spell the forms added to the list

Files matching `grep -rlwE`, C++ headers left out. A match can be in a comment, an untaken `#if` branch, a macro body or a function body, so a count is not a count of uses that reach the parser. Linux: `/usr/include/*.h`, `linux`, `asm-generic`, `x86_64-linux-gnu`. macOS: a local copy of `MacOSX26.5.sdk/usr/include`.

| spelling | Linux files | macOS files |
|---|---|---|
| `__private_extern__` | 0 | 1 |
| `__thread` | 0 | 1 |
| `_Thread_local` | 1 | 1 |
| `__typeof__` | 3 | 7 |
| `__typeof` | 8 | 2 |
| `__auto_type` | 0 | 2 |
| `__fp16` | 0 | 1 |
| `__float128` | 2 | 0 |
| `_Float16` | 5 | 13 |
| `__int128` | 2 | 0 |
| `__uint128_t` | 0 | 1 |
| `__complex__` | 1 | 0 |
| `__real__` | 1 | 0 |
| `_Nonnull` | 0 | 29 |
| `_Nullable` | 0 | 60 |
| `_Null_unspecified` | 0 | 4 |
| `__builtin_types_compatible_p` | 4 | 3 |
| `__builtin_choose_expr` | 1 | 1 |
| `__asm__` | 8 | 10 |
| `__alignof__` | 3 | 0 |
